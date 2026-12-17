#ifndef TRAFFIC_OUTPUT_MANAGER_H
#define TRAFFIC_OUTPUT_MANAGER_H

#include "Config.h"
#include "PercolationAnalyzer.h"
#include "TrafficNetwork.h"
#include <fstream>
#include <vector>

/**
 * @file OutputManager.h
 * @brief Zapis wynikow symulacji perkolacji sieci drogowej do plikow CSV.
 */

class OutputManager {
public:
    explicit OutputManager(const Config& config);

    bool initialize();
    bool writeEdgeVmax(const TrafficNetwork& network);
    bool recordTimestampAnalysis(const TimestampAnalysis& analysis, const TrafficNetwork& network);
    bool writeBottleneckSummary(const TrafficNetwork& network,
                                const std::vector<int>& occurrenceCount,
                                const std::vector<long long>& totalDeltaGccRemove,
                                const std::vector<long long>& totalDeltaGccRestore,
                                const std::vector<double>& sumRAtBottleneck,
                                int totalBuckets);
    bool finalize();

private:
    const Config& config_;
    std::ofstream qc_file_;
    std::ofstream phase_file_;
    std::ofstream bottlenecks_file_;
};

#endif // TRAFFIC_OUTPUT_MANAGER_H
