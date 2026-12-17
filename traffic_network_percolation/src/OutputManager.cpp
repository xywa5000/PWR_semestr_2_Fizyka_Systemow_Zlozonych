#include "OutputManager.h"

#include <algorithm>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <numeric>

namespace fs = std::filesystem;

namespace {

std::string csvEscape(const std::string& s) {
    if (s.find(',') == std::string::npos && s.find('"') == std::string::npos) {
        return s;
    }
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\"\"";
        else out += c;
    }
    out += "\"";
    return out;
}

} // namespace

OutputManager::OutputManager(const Config& config) : config_(config) {}

bool OutputManager::initialize() {
    std::error_code ec;
    fs::create_directories(config_.run_output_dir, ec);
    if (ec) {
        std::cerr << "[BLAD] Nie mozna utworzyc katalogu wyjsciowego: "
                  << config_.run_output_dir << " (" << ec.message() << ")\n";
        return false;
    }
    fs::create_directories(config_.run_output_dir + "/plots", ec);

    qc_file_.open(config_.qc_timeseries_path);
    if (!qc_file_.is_open()) {
        std::cerr << "[BLAD] Nie mozna otworzyc pliku: " << config_.qc_timeseries_path << "\n";
        return false;
    }
    qc_file_ << "bucket_start_sec,bucket_end_sec,q_c,gcc_at_qc,sgcc_at_qc,gcc_below_qc,"
                "candidate_edges,bottlenecks_count,mean_r_ij,congested_edges_lt_0_5\n";

    if (config_.save_phase_transitions) {
        phase_file_.open(config_.phase_transitions_path);
        if (!phase_file_.is_open()) {
            std::cerr << "[BLAD] Nie mozna otworzyc pliku: " << config_.phase_transitions_path << "\n";
            return false;
        }
        phase_file_ << "bucket_start_sec,q,gcc_size,sgcc_size,active_edges,num_scc\n";
    }

    bottlenecks_file_.open(config_.bottlenecks_path);
    if (!bottlenecks_file_.is_open()) {
        std::cerr << "[BLAD] Nie mozna otworzyc pliku: " << config_.bottlenecks_path << "\n";
        return false;
    }
    bottlenecks_file_ << "bucket_start_sec,q_c,edge_id,r_ij,delta_gcc_remove,delta_gcc_restore,bridges_distinct_scc\n";

    // Zapisz wskaznik na ostatnie uruchomienie (analogicznie do site/bond percolation)
    std::ofstream latestFile("latest_run.txt");
    if (latestFile.is_open()) {
        latestFile << config_.run_output_dir << "\n";
    }

    return true;
}

bool OutputManager::writeEdgeVmax(const TrafficNetwork& network) {
    std::ofstream out(config_.edge_vmax_path);
    if (!out.is_open()) {
        return false;
    }
    out << "edge_id,from_node,to_node,highway,name,speed_limit_kmh,vmax_percentile95_kmh,"
           "vmax_effective_kmh,total_length_m,start_lon,start_lat,end_lon,end_lat\n";
    out << std::fixed << std::setprecision(4);
    const auto& nodes = network.nodes();
    for (const auto& e : network.edges()) {
        out << csvEscape(e.id) << ","
            << csvEscape(nodes[e.from_idx].id) << ","
            << csvEscape(nodes[e.to_idx].id) << ","
            << csvEscape(e.highway) << ","
            << csvEscape(e.name) << ","
            << e.speed_limit_kmh << ","
            << e.vmax_percentile95_kmh << ","
            << e.vmax_effective_kmh << ","
            << e.total_length_m << ","
            << std::setprecision(7)
            << e.start_lon << "," << e.start_lat << ","
            << e.end_lon << "," << e.end_lat
            << std::setprecision(4) << "\n";
    }
    return true;
}

bool OutputManager::recordTimestampAnalysis(const TimestampAnalysis& analysis, const TrafficNetwork& network) {
    qc_file_ << std::fixed << std::setprecision(1)
             << analysis.bucket_start_sec << ","
             << analysis.bucket_end_sec << ","
             << std::setprecision(4) << analysis.q_c << ","
             << analysis.gcc_at_qc << ","
             << analysis.sgcc_at_qc << ","
             << analysis.gcc_below_qc << ","
             << analysis.candidate_edges_count << ","
             << analysis.bottlenecks.size() << ","
             << analysis.mean_r_ij << ","
             << analysis.congested_edges_count << "\n";

    if (config_.save_phase_transitions && phase_file_.is_open()) {
        phase_file_ << std::fixed;
        for (const auto& pt : analysis.phase_curve) {
            phase_file_ << std::setprecision(1) << analysis.bucket_start_sec << ","
                        << std::setprecision(4) << pt.q << ","
                        << pt.gcc_size << ","
                        << pt.sgcc_size << ","
                        << pt.active_edges << ","
                        << pt.num_scc << "\n";
        }
    }

    if (bottlenecks_file_.is_open()) {
        const auto& edges = network.edges();
        bottlenecks_file_ << std::fixed;
        for (const auto& bn : analysis.bottlenecks) {
            bottlenecks_file_ << std::setprecision(1) << analysis.bucket_start_sec << ","
                              << std::setprecision(4) << analysis.q_c << ","
                              << csvEscape(edges[bn.edge_idx].id) << ","
                              << bn.r_ij << ","
                              << bn.delta_gcc_remove << ","
                              << bn.delta_gcc_restore << ","
                              << (bn.bridges_distinct_scc_at_qc ? 1 : 0) << "\n";
        }
    }

    return true;
}

bool OutputManager::writeBottleneckSummary(const TrafficNetwork& network,
                                           const std::vector<int>& occurrenceCount,
                                           const std::vector<long long>& totalDeltaGccRemove,
                                           const std::vector<long long>& totalDeltaGccRestore,
                                           const std::vector<double>& sumRAtBottleneck,
                                           int totalBuckets) {
    std::vector<int> order;
    for (int i = 0; i < network.numEdges(); ++i) {
        if (occurrenceCount[i] > 0) {
            order.push_back(i);
        }
    }

    std::sort(order.begin(), order.end(), [&](int a, int b) {
        if (occurrenceCount[a] != occurrenceCount[b]) {
            return occurrenceCount[a] > occurrenceCount[b];
        }
        return totalDeltaGccRemove[a] > totalDeltaGccRemove[b];
    });

    std::ofstream out(config_.bottleneck_summary_path);
    if (!out.is_open()) {
        return false;
    }
    out << "rank,edge_id,name,highway,occurrence_count,occurrence_fraction,"
           "mean_delta_gcc_remove,mean_delta_gcc_restore,mean_r_ij_at_bottleneck,"
           "speed_limit_kmh,vmax_effective_kmh,start_lon,start_lat,end_lon,end_lat\n";
    out << std::fixed;
    const auto& edges = network.edges();
    for (size_t rank = 0; rank < order.size(); ++rank) {
        int idx = order[rank];
        const auto& e = edges[idx];
        int cnt = occurrenceCount[idx];
        double frac = (totalBuckets > 0) ? (static_cast<double>(cnt) / totalBuckets) : 0.0;
        double meanRem = static_cast<double>(totalDeltaGccRemove[idx]) / cnt;
        double meanRes = static_cast<double>(totalDeltaGccRestore[idx]) / cnt;
        double meanR = sumRAtBottleneck[idx] / cnt;

        out << (rank + 1) << ","
            << csvEscape(e.id) << ","
            << csvEscape(e.name) << ","
            << csvEscape(e.highway) << ","
            << cnt << ","
            << std::setprecision(4) << frac << ","
            << std::setprecision(2) << meanRem << ","
            << meanRes << ","
            << std::setprecision(4) << meanR << ","
            << std::setprecision(1) << e.speed_limit_kmh << ","
            << std::setprecision(2) << e.vmax_effective_kmh << ","
            << std::setprecision(7) << e.start_lon << ","
            << e.start_lat << ","
            << e.end_lon << ","
            << e.end_lat << "\n";
    }
    return true;
}

bool OutputManager::finalize() {
    if (qc_file_.is_open()) qc_file_.close();
    if (phase_file_.is_open()) phase_file_.close();
    if (bottlenecks_file_.is_open()) bottlenecks_file_.close();
    return true;
}
