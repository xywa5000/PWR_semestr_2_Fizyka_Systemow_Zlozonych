#ifndef TRAFFIC_NETWORK_H
#define TRAFFIC_NETWORK_H

#include "Config.h"
#include "JsonNetworkParser.h"
#include <string>
#include <unordered_map>
#include <vector>

/**
 * @file TrafficNetwork.h
 * @brief Reprezentacja grafu skierowanego sieci drogowej oraz danych predkosci w czasie.
 */

struct RoadNode {
    int idx = -1;
    std::string id;
    std::string type;
    bool has_traffic_lights = false;
    double lon = 0.0;
    double lat = 0.0;
};

struct RoadEdge {
    int idx = -1;
    std::string id;
    int from_idx = -1;
    int to_idx = -1;
    std::string name;
    std::string highway;
    double speed_limit_kmh = 50.0;
    double total_length_m = 0.0;
    double capacity_vehicles = 1.0;
    double vmax_percentile95_kmh = 50.0;
    double vmax_effective_kmh = 50.0;
    double start_lon = 0.0;
    double start_lat = 0.0;
    double end_lon = 0.0;
    double end_lat = 0.0;
};

struct TimeBucket {
    double start_sec = 0.0;
    double end_sec = 0.0;
    std::vector<int> edge_indices;      ///< Indeksy krawedzi obecnych w tym oknie czasowym w CSV
    std::vector<double> r_values;       ///< Odpowiadajace im wartosci r_ij(t)
    int observed_edges = 0;
    int zero_exit_edges = 0;
    int jammed_zero_exit_edges = 0;
};

class TrafficNetwork {
public:
    bool buildFromFiles(const Config& config, std::string& errorMsg);

    int numNodes() const { return static_cast<int>(nodes_.size()); }
    int numEdges() const { return static_cast<int>(edges_.size()); }
    int numBuckets() const { return static_cast<int>(buckets_.size()); }

    const std::vector<RoadNode>& nodes() const { return nodes_; }
    const std::vector<RoadEdge>& edges() const { return edges_; }
    const std::vector<TimeBucket>& buckets() const { return buckets_; }

    /**
     * @brief Wypelnia pelny wektor r_ij(t) (rozmiar numEdges()) dla wybranego okna czasowego.
     * Krawedzie nieobecne w CSV w danym oknie maja ruch swobodny (r_ij = 1.0).
     */
    void fillEdgeRatiosForBucket(int bucketIdx, std::vector<double>& outRatios) const;

private:
    std::vector<RoadNode> nodes_;
    std::vector<RoadEdge> edges_;
    std::unordered_map<std::string, int> nodeIdToIdx_;
    std::unordered_map<std::string, int> edgeIdToIdx_;
    std::vector<TimeBucket> buckets_;
};

#endif // TRAFFIC_NETWORK_H
