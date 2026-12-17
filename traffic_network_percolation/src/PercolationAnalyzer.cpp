#include "PercolationAnalyzer.h"

#include <algorithm>
#include <cmath>

PercolationAnalyzer::PercolationAnalyzer(const TrafficNetwork& network, const Config& config)
    : network_(network), config_(config) {
    const int n = network_.numNodes();
    const int m = network_.numEdges();

    head_.assign(n, -1);
    to_.assign(m, -1);
    next_.assign(m, -1);
    dfn_.assign(n, -1);
    low_.assign(n, 0);
    comp_id_.assign(n, -1);
    on_stack_.assign(n, 0);
    tarjan_stack_.reserve(n);
    call_stack_.reserve(n);
    comp_sizes_.reserve(n);

    r_values_.assign(m, 1.0);
    edge_active_.assign(m, 0);
}

void PercolationAnalyzer::buildAdjacencyFromActiveEdges() {
    const auto& edges = network_.edges();
    std::fill(head_.begin(), head_.end(), -1);
    const int m = static_cast<int>(edges.size());
    for (int i = 0; i < m; ++i) {
        if (!edge_active_[i]) continue;
        int u = edges[i].from_idx;
        int v = edges[i].to_idx;
        to_[i] = v;
        next_[i] = head_[u];
        head_[u] = i;
    }
}

SCCResult PercolationAnalyzer::computeSCCFromActiveEdges() {
    buildAdjacencyFromActiveEdges();

    const int n = network_.numNodes();
    std::fill(dfn_.begin(), dfn_.end(), -1);
    std::fill(on_stack_.begin(), on_stack_.end(), 0);
    comp_sizes_.clear();
    tarjan_stack_.clear();
    call_stack_.clear();

    int timer = 0;
    int numComps = 0;

    for (int s = 0; s < n; ++s) {
        if (dfn_[s] != -1) continue;

        dfn_[s] = low_[s] = timer++;
        on_stack_[s] = 1;
        tarjan_stack_.push_back(s);
        call_stack_.push_back(Frame{s, head_[s]});

        while (!call_stack_.empty()) {
            int u = call_stack_.back().u;
            int e = call_stack_.back().edge_ptr;

            if (e != -1) {
                call_stack_.back().edge_ptr = next_[e];
                int v = to_[e];
                if (dfn_[v] == -1) {
                    dfn_[v] = low_[v] = timer++;
                    on_stack_[v] = 1;
                    tarjan_stack_.push_back(v);
                    call_stack_.push_back(Frame{v, head_[v]});
                } else if (on_stack_[v]) {
                    if (dfn_[v] < low_[u]) {
                        low_[u] = dfn_[v];
                    }
                }
            } else {
                call_stack_.pop_back();
                if (!call_stack_.empty()) {
                    int parent = call_stack_.back().u;
                    if (low_[u] < low_[parent]) {
                        low_[parent] = low_[u];
                    }
                }
                if (low_[u] == dfn_[u]) {
                    int cid = numComps++;
                    int csize = 0;
                    while (true) {
                        int w = tarjan_stack_.back();
                        tarjan_stack_.pop_back();
                        on_stack_[w] = 0;
                        comp_id_[w] = cid;
                        ++csize;
                        if (w == u) break;
                    }
                    comp_sizes_.push_back(csize);
                }
            }
        }
    }

    SCCResult res;
    res.num_components = numComps;
    for (int cid = 0; cid < numComps; ++cid) {
        int sz = comp_sizes_[cid];
        if (sz > res.gcc_size) {
            res.sgcc_size = res.gcc_size;
            res.sgcc_comp_id = res.gcc_comp_id;
            res.gcc_size = sz;
            res.gcc_comp_id = cid;
        } else if (sz > res.sgcc_size) {
            res.sgcc_size = sz;
            res.sgcc_comp_id = cid;
        }
    }
    return res;
}

TimestampAnalysis PercolationAnalyzer::analyzeBucket(int bucketIdx) {
    const auto& bucket = network_.buckets()[bucketIdx];
    const auto& edges = network_.edges();
    const int m = network_.numEdges();

    TimestampAnalysis out;
    out.bucket_start_sec = bucket.start_sec;
    out.bucket_end_sec = bucket.end_sec;

    network_.fillEdgeRatiosForBucket(bucketIdx, r_values_);

    double rSum = 0.0;
    int congestedCount = 0;
    for (int i = 0; i < m; ++i) {
        rSum += r_values_[i];
        if (r_values_[i] < 0.5) {
            ++congestedCount;
        }
    }
    out.mean_r_ij = (m > 0) ? (rSum / static_cast<double>(m)) : 1.0;
    out.congested_edges_count = congestedCount;

    // FAZA 1: Przeszukanie po q = 0.0, dq, ..., 1.0
    const int numSteps = static_cast<int>(std::floor(1.0 / config_.dq + 1e-9));
    int maxSgcc = -1;
    double bestQc = 0.0;
    int gccAtQc = 0;
    int sgccAtQc = 0;

    out.phase_curve.reserve(static_cast<size_t>(numSteps + 1));

    for (int step = 0; step <= numSteps; ++step) {
        double q = std::min(1.0, static_cast<double>(step) * config_.dq);
        int activeCount = 0;
        for (int i = 0; i < m; ++i) {
            uint8_t act = (r_values_[i] >= q) ? 1 : 0;
            edge_active_[i] = act;
            activeCount += act;
        }

        SCCResult scc = computeSCCFromActiveEdges();
        out.phase_curve.push_back(PhasePoint{
            q, scc.gcc_size, scc.sgcc_size, activeCount, scc.num_components
        });

        if (scc.sgcc_size > maxSgcc) {
            maxSgcc = scc.sgcc_size;
            bestQc = q;
            gccAtQc = scc.gcc_size;
            sgccAtQc = scc.sgcc_size;
        }
    }

    out.q_c = bestQc;
    out.gcc_at_qc = gccAtQc;
    out.sgcc_at_qc = sgccAtQc;

    // FAZA 2: Identyfikacja waskich gardel w otoczeniu progu krytycznego q_c
    if (bestQc <= 0.0 || sgccAtQc <= 1) {
        out.gcc_below_qc = gccAtQc;
        return out;
    }

    double qBelow = std::max(0.0, bestQc - config_.dq);

    // 2a. Zbuduj G_{q_c} i zapamietaj przynaleznosc wezlow do SCC w punkcie q_c
    for (int i = 0; i < m; ++i) {
        edge_active_[i] = (r_values_[i] >= bestQc) ? 1 : 0;
    }
    computeSCCFromActiveEdges();
    std::vector<int> compAtQc = comp_id_;

    // Zidentyfikuj kandydatow z przedzialu [q_c - dq, q_c)
    std::vector<int> candidates;
    for (int i = 0; i < m; ++i) {
        if (r_values_[i] >= qBelow && r_values_[i] < bestQc) {
            candidates.push_back(i);
        }
    }
    out.candidate_edges_count = static_cast<int>(candidates.size());
    if (candidates.empty()) {
        out.gcc_below_qc = gccAtQc;
        return out;
    }

    // Test 1: przywracanie pojedynczej krawedzi do G_{q_c}
    std::vector<int> restoreGain(candidates.size(), 0);
    std::vector<uint8_t> bridgesDistinct(candidates.size(), 0);
    for (size_t k = 0; k < candidates.size(); ++k) {
        int eIdx = candidates[k];
        int u = edges[eIdx].from_idx;
        int v = edges[eIdx].to_idx;
        if (compAtQc[u] != compAtQc[v]) {
            bridgesDistinct[k] = 1;
            edge_active_[eIdx] = 1;
            SCCResult resRestore = computeSCCFromActiveEdges();
            edge_active_[eIdx] = 0;
            restoreGain[k] = std::max(0, resRestore.gcc_size - gccAtQc);
        }
    }

    // 2b. Test 2: usuwanie pojedynczej krawedzi ze stanu tuz ponizej krytycznosci G_{q_c - dq}
    // Pozwala wykryc pary przeciwleglych drog skierowanych tworzacych most w SCC (Fig. 3A-B).
    for (int i = 0; i < m; ++i) {
        edge_active_[i] = (r_values_[i] >= qBelow) ? 1 : 0;
    }
    SCCResult sccBelow = computeSCCFromActiveEdges();
    out.gcc_below_qc = sccBelow.gcc_size;
    std::vector<int> compBelow = comp_id_;

    const int minSignificantDrop = std::max(
        2, static_cast<int>(std::ceil(config_.bottleneck_min_ratio * static_cast<double>(sgccAtQc)))
    );

    for (size_t k = 0; k < candidates.size(); ++k) {
        int eIdx = candidates[k];
        int u = edges[eIdx].from_idx;
        int v = edges[eIdx].to_idx;
        int removeDrop = 0;

        if (compBelow[u] == sccBelow.gcc_comp_id && compBelow[v] == sccBelow.gcc_comp_id) {
            edge_active_[eIdx] = 0;
            SCCResult resRemove = computeSCCFromActiveEdges();
            edge_active_[eIdx] = 1;
            removeDrop = std::max(0, sccBelow.gcc_size - resRemove.gcc_size);
        }

        if (std::max(removeDrop, restoreGain[k]) >= minSignificantDrop) {
            out.bottlenecks.push_back(BottleneckRecord{
                eIdx,
                r_values_[eIdx],
                removeDrop,
                restoreGain[k],
                bridgesDistinct[k] != 0
            });
        }
    }

    std::sort(out.bottlenecks.begin(), out.bottlenecks.end(),
              [](const BottleneckRecord& a, const BottleneckRecord& b) {
                  int impactA = std::max(a.delta_gcc_remove, a.delta_gcc_restore);
                  int impactB = std::max(b.delta_gcc_remove, b.delta_gcc_restore);
                  if (impactA != impactB) return impactA > impactB;
                  return a.r_ij < b.r_ij;
              });

    return out;
}
