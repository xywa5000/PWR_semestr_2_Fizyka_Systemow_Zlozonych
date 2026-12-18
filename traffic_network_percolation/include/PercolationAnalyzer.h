#ifndef PERCOLATION_ANALYZER_H
#define PERCOLATION_ANALYZER_H

#include "Config.h"
#include "TrafficNetwork.h"
#include <cstdint>
#include <vector>

/**
 * @file PercolationAnalyzer.h
 * @brief Algorytm Tarjana (SCC) oraz identyfikacja progu perkolacji q_c i waskich gardel.
 */

struct PhasePoint {
    double q = 0.0;
    int gcc_size = 0;
    int sgcc_size = 0;
    int active_edges = 0;
    int num_scc = 0;
};

struct BottleneckRecord {
    int edge_idx = -1;
    double r_ij = 0.0;
    int delta_gcc_remove = 0;   ///< Spadek GCC po usunieciu krawedzi z G_{q_c - dq}
    int delta_gcc_restore = 0;  ///< Wzrost GCC po przywroceniu pojedynczej krawedzi do G_{q_c}
    bool bridges_distinct_scc_at_qc = false;
};

struct TimestampAnalysis {
    double bucket_start_sec = 0.0;
    double bucket_end_sec = 0.0;
    double q_c = 0.0;
    int gcc_at_qc = 0;
    int sgcc_at_qc = 0;
    int gcc_below_qc = 0;       ///< GCC dla q = max(0, q_c - dq)
    int candidate_edges_count = 0;
    double mean_r_ij = 1.0;
    int congested_edges_count = 0; ///< Liczba krawedzi z r_ij < 0.5
    std::vector<PhasePoint> phase_curve;
    std::vector<BottleneckRecord> bottlenecks;
};

struct SCCResult {
    int gcc_size = 0;
    int sgcc_size = 0;
    int gcc_comp_id = -1;
    int sgcc_comp_id = -1;
    int num_components = 0;
};

class PercolationAnalyzer {
public:
    PercolationAnalyzer(const TrafficNetwork& network, const Config& config);

    TimestampAnalysis analyzeBucket(int bucketIdx);

private:
    const TrafficNetwork& network_;
    const Config& config_;

    // Prealokowane bufory dla algorytmu Tarjana (brak alokacji w petli)
    std::vector<int> head_;
    std::vector<int> to_;
    std::vector<int> next_;
    std::vector<int> dfn_;
    std::vector<int> low_;
    std::vector<int> comp_id_;
    std::vector<int> comp_sizes_;
    std::vector<uint8_t> on_stack_;
    std::vector<int> tarjan_stack_;

    // Bufory do iteracyjnej wersji Tarjana
    struct Frame {
        int u;
        int edge_ptr;
    };
    std::vector<Frame> call_stack_;

    // Bufory pomocnicze na krawedzie i r_ij
    std::vector<double> r_values_;
    std::vector<uint8_t> edge_active_;

    SCCResult computeSCCFromActiveEdges();
    void buildAdjacencyFromActiveEdges();
};

#endif // PERCOLATION_ANALYZER_H
