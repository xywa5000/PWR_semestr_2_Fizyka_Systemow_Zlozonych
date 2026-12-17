#include "TrafficNetwork.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_set>

namespace {

struct RawObservation {
    int bucket_idx;
    int edge_idx;
    int exited_vehicles;
    double occ_sum;
    double travel_time_sec;
    double speed_kmh;
};

double computePercentile95(std::vector<double>& vals) {
    if (vals.empty()) return 0.0;
    std::sort(vals.begin(), vals.end());
    if (vals.size() == 1) return vals[0];
    double pos = 0.95 * static_cast<double>(vals.size() - 1);
    size_t lo = static_cast<size_t>(std::floor(pos));
    size_t hi = static_cast<size_t>(std::ceil(pos));
    double frac = pos - static_cast<double>(lo);
    return vals[lo] * (1.0 - frac) + vals[hi] * frac;
}

} // namespace

bool TrafficNetwork::buildFromFiles(const Config& config, std::string& errorMsg) {
    RawNetworkData rawNet;
    std::cout << "[INFO] Wczytywanie grafu sieci drogowej: " << config.network_json_path << " ...\n";
    if (!JsonNetworkParser::parseFile(config.network_json_path, rawNet, errorMsg)) {
        return false;
    }

    // Zmapuj surowe wezly dla szybkiego dostepu do metadanych
    std::unordered_map<std::string, RawNode> rawNodeMap;
    rawNodeMap.reserve(rawNet.nodes.size());
    for (const auto& rn : rawNet.nodes) {
        rawNodeMap[rn.id] = rn;
    }

    // Wybierz krawedzie spelniajace kryterium filtrowania i dodaj incydentne wezly
    std::vector<const RawEdge*> keptEdges;
    keptEdges.reserve(rawNet.edges.size());
    std::unordered_set<std::string> usedNodeIds;
    usedNodeIds.reserve(rawNet.nodes.size());

    for (const auto& re : rawNet.edges) {
        if (config.exclude_connectors && re.highway == "connector") {
            continue;
        }
        keptEdges.push_back(&re);
        usedNodeIds.insert(re.from_node);
        usedNodeIds.insert(re.to_node);
    }

    nodes_.clear();
    nodeIdToIdx_.clear();
    for (const auto& rn : rawNet.nodes) {
        if (usedNodeIds.find(rn.id) == usedNodeIds.end()) {
            continue;
        }
        int idx = static_cast<int>(nodes_.size());
        RoadNode node;
        node.idx = idx;
        node.id = rn.id;
        node.type = rn.type;
        node.has_traffic_lights = rn.has_traffic_lights;
        node.lon = rn.lon;
        node.lat = rn.lat;
        nodeIdToIdx_[node.id] = idx;
        nodes_.push_back(std::move(node));
    }

    // Dodaj ewentualne wezly wystepujace w krawedziach, gdyby brakowalo ich w tablicy nodes
    for (const auto* re : keptEdges) {
        for (const std::string& nid : {re->from_node, re->to_node}) {
            if (nodeIdToIdx_.find(nid) == nodeIdToIdx_.end()) {
                int idx = static_cast<int>(nodes_.size());
                RoadNode node;
                node.idx = idx;
                node.id = nid;
                auto it = rawNodeMap.find(nid);
                if (it != rawNodeMap.end()) {
                    node.type = it->second.type;
                    node.has_traffic_lights = it->second.has_traffic_lights;
                    node.lon = it->second.lon;
                    node.lat = it->second.lat;
                }
                nodeIdToIdx_[nid] = idx;
                nodes_.push_back(std::move(node));
            }
        }
    }

    edges_.clear();
    edgeIdToIdx_.clear();
    edges_.reserve(keptEdges.size());
    for (const auto* re : keptEdges) {
        int idx = static_cast<int>(edges_.size());
        RoadEdge edge;
        edge.idx = idx;
        edge.id = re->id;
        edge.from_idx = nodeIdToIdx_[re->from_node];
        edge.to_idx = nodeIdToIdx_[re->to_node];
        edge.name = re->name;
        edge.highway = re->highway;
        edge.speed_limit_kmh = (re->speed_limit_kmh > 0.0) ? re->speed_limit_kmh : 50.0;
        edge.total_length_m = re->total_length_m;

        double laneMeters = re->part_a_length_m * std::max(1, re->part_a_lanes)
                          + re->part_b_length_m * std::max(1, re->part_b_lanes);
        if (laneMeters <= 0.0) {
            laneMeters = re->total_length_m;
        }
        edge.capacity_vehicles = std::max(1.0, laneMeters / config.vehicle_length_m);
        edge.vmax_percentile95_kmh = edge.speed_limit_kmh;
        edge.vmax_effective_kmh = edge.speed_limit_kmh;
        edge.start_lon = re->start_lon;
        edge.start_lat = re->start_lat;
        edge.end_lon = re->end_lon;
        edge.end_lat = re->end_lat;

        edgeIdToIdx_[edge.id] = idx;
        edges_.push_back(std::move(edge));
    }

    std::cout << "[INFO] Siec zaladowana: " << nodes_.size() << " wezlow, "
              << edges_.size() << " krawedzi (exclude_connectors="
              << (config.exclude_connectors ? "true" : "false") << ").\n";

    // Wczytanie pliku CSV z metrykami ruchu
    std::cout << "[INFO] Wczytywanie metryk ruchu: " << config.metrics_csv_path << " ...\n";
    std::ifstream csvFile(config.metrics_csv_path);
    if (!csvFile.is_open()) {
        errorMsg = "Nie mozna otworzyc pliku CSV: " + config.metrics_csv_path;
        return false;
    }

    // Powiekszenie bufora strumienia przyspiesza czytanie pliku ~120 MB
    std::vector<char> ioBuf(1 << 20);
    csvFile.rdbuf()->pubsetbuf(ioBuf.data(), static_cast<std::streamsize>(ioBuf.size()));

    std::string line;
    if (!std::getline(csvFile, line)) {
        errorMsg = "Plik CSV jest pusty.";
        return false;
    }

    buckets_.clear();
    std::unordered_map<double, int> bucketStartToIdx;
    std::vector<RawObservation> observations;
    observations.reserve(1300000);
    std::vector<std::vector<double>> positiveSpeeds(edges_.size());

    while (std::getline(csvFile, line)) {
        if (line.empty()) continue;
        if (!line.empty() && line.back() == '\r') line.pop_back();

        // Kolumny:
        // 0: timestamp_bucket_start_sec
        // 1: timestamp_bucket_end_sec
        // 2: edge_id
        // 3: exited_vehicles
        // 4: flow_vph
        // 5: mean_part_a_occupancy
        // 6: mean_part_b_occupancy
        // 7: mean_travel_time_sec
        const char* p = line.c_str();
        char* next = nullptr;

        double tStart = std::strtod(p, &next);
        if (*next != ',') continue;
        p = next + 1;

        double tEnd = std::strtod(p, &next);
        if (*next != ',') continue;
        p = next + 1;

        const char* eidStart = p;
        while (*p && *p != ',') ++p;
        if (*p != ',') continue;
        std::string eid(eidStart, static_cast<size_t>(p - eidStart));
        ++p;

        auto edgeIt = edgeIdToIdx_.find(eid);
        if (edgeIt == edgeIdToIdx_.end()) {
            continue;
        }
        int eIdx = edgeIt->second;

        long exited = std::strtol(p, &next, 10);
        if (*next != ',') continue;
        p = next + 1;

        // Pomin flow_vph
        while (*p && *p != ',') ++p;
        if (*p != ',') continue;
        ++p;

        double occA = std::strtod(p, &next);
        if (*next != ',') continue;
        p = next + 1;

        double occB = std::strtod(p, &next);
        if (*next != ',') continue;
        p = next + 1;

        double travelTime = std::strtod(p, &next);

        int bIdx = -1;
        auto bIt = bucketStartToIdx.find(tStart);
        if (bIt == bucketStartToIdx.end()) {
            bIdx = static_cast<int>(buckets_.size());
            bucketStartToIdx[tStart] = bIdx;
            TimeBucket tb;
            tb.start_sec = tStart;
            tb.end_sec = tEnd;
            buckets_.push_back(std::move(tb));
        } else {
            bIdx = bIt->second;
        }

        double speedKmh = 0.0;
        if (travelTime > 0.0 && exited > 0) {
            speedKmh = (edges_[eIdx].total_length_m / travelTime) * 3.6;
            positiveSpeeds[eIdx].push_back(speedKmh);
        }

        observations.push_back(RawObservation{
            bIdx, eIdx, static_cast<int>(exited), occA + occB, travelTime, speedKmh
        });
    }

    if (buckets_.empty()) {
        errorMsg = "Nie znaleziono zadnych dopasowanych obserwacji w pliku CSV.";
        return false;
    }

    // Wyznacz 95. percentyl predkosci oraz efektywne v_max dla kazdej krawedzi
    for (size_t eIdx = 0; eIdx < edges_.size(); ++eIdx) {
        if (!positiveSpeeds[eIdx].empty()) {
            edges_[eIdx].vmax_percentile95_kmh = computePercentile95(positiveSpeeds[eIdx]);
        } else {
            edges_[eIdx].vmax_percentile95_kmh = edges_[eIdx].speed_limit_kmh;
        }

        if (edges_[eIdx].vmax_percentile95_kmh <= 0.0) {
            edges_[eIdx].vmax_percentile95_kmh = edges_[eIdx].speed_limit_kmh;
        }

        if (config.vmax_mode == VmaxMode::PERCENTILE_95) {
            edges_[eIdx].vmax_effective_kmh = edges_[eIdx].vmax_percentile95_kmh;
        } else {
            edges_[eIdx].vmax_effective_kmh = edges_[eIdx].speed_limit_kmh;
        }
    }

    // Oblicz r_ij(t) dla wszystkich obserwacji
    for (const auto& obs : observations) {
        TimeBucket& tb = buckets_[obs.bucket_idx];
        const RoadEdge& edge = edges_[obs.edge_idx];
        tb.observed_edges++;

        double r = 1.0;
        if (obs.travel_time_sec > 0.0 && obs.exited_vehicles > 0) {
            r = obs.speed_kmh / edge.vmax_effective_kmh;
        } else {
            tb.zero_exit_edges++;
            double densityRatio = obs.occ_sum / edge.capacity_vehicles;
            if (densityRatio >= config.jam_density_threshold) {
                r = 0.0;
                tb.jammed_zero_exit_edges++;
            } else {
                r = 1.0;
            }
        }

        if (r < 0.0) r = 0.0;
        if (config.clamp_r_to_one && r > 1.0) r = 1.0;

        tb.edge_indices.push_back(obs.edge_idx);
        tb.r_values.push_back(r);
    }

    // Posortuj okna czasowe chronologicznie
    std::sort(buckets_.begin(), buckets_.end(),
              [](const TimeBucket& a, const TimeBucket& b) {
                  return a.start_sec < b.start_sec;
              });

    std::cout << "[INFO] Wczytano " << observations.size() << " obserwacji w "
              << buckets_.size() << " oknach czasowych.\n";
    return true;
}

void TrafficNetwork::fillEdgeRatiosForBucket(int bucketIdx, std::vector<double>& outRatios) const {
    outRatios.assign(edges_.size(), 1.0);
    const TimeBucket& tb = buckets_[bucketIdx];
    for (size_t i = 0; i < tb.edge_indices.size(); ++i) {
        outRatios[tb.edge_indices[i]] = tb.r_values[i];
    }
}
