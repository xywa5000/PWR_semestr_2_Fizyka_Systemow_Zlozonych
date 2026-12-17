#include "Config.h"
#include "OutputManager.h"
#include "PercolationAnalyzer.h"
#include "TrafficNetwork.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

namespace {

void printUsage(const char* progName) {
    std::cout << "Uzycie: " << progName << " [config.txt] [opcje]\n\n"
              << "Opcje:\n"
              << "  -c, --config <plik>         Sciezka do pliku konfiguracji (domyslnie config.txt)\n"
              << "  --vmax-mode <tryb>          Wybor v_max: 'percentile95' (artykul) lub 'speed_limit' (JSON)\n"
              << "  --dq <wartosc>              Krok parametru progowego q (domyslnie 0.01)\n"
              << "  --max-timestamps <N>        Limit analizowanych okien czasowych (-1 = wszystkie)\n"
              << "  --include-connectors        Uwzglednij krawedzie typu 'connector' (centroidy)\n"
              << "  --exclude-connectors        Odfiltruj krawedzie typu 'connector' (domyslnie)\n"
              << "  --no-clamp                  Nie przycinaj r_ij > 1.0 dla 95. percentyla\n"
              << "  --no-phase-curves           Nie zapisuj pelnych krzywych GCC(q)/SGCC(q)\n"
              << "  --output-dir <katalog>      Katalog bazowy wynikow\n"
              << "  --no-timestamp-dir          Zapisz bezposrednio w output-dir\n"
              << "  -h, --help                  Wyswietl te pomoc\n";
}

} // namespace

int main(int argc, char* argv[]) {
    Config config;
    std::string configPath = "config.txt";
    bool showHelp = false;

    if (!config.parseCommandLine(argc, argv, configPath, showHelp)) {
        printUsage(argv[0]);
        return 1;
    }
    if (showHelp) {
        printUsage(argv[0]);
        return 0;
    }

    config.initializeRunPaths();

    std::string errorMsg;
    if (!config.validate(errorMsg)) {
        std::cerr << "[BLAD] Niepoprawna konfiguracja: " << errorMsg << "\n";
        return 1;
    }

    std::cout << "=================================================================\n";
    std::cout << "  PERKOLACJA W DYNAMICZNYCH SIECIACH RUCHU DROGOWEGO (Li et al.) \n";
    std::cout << "  Analiza przejscia fazowego q_c(t) i ewoluujacych waskich gardel\n";
    std::cout << "=================================================================\n\n";
    config.print(std::cout);

    auto t0 = std::chrono::high_resolution_clock::now();

    TrafficNetwork network;
    if (!network.buildFromFiles(config, errorMsg)) {
        std::cerr << "[BLAD] " << errorMsg << "\n";
        return 1;
    }

    OutputManager output(config);
    if (!output.initialize()) {
        return 1;
    }
    output.writeEdgeVmax(network);

    const int totalBuckets = (config.max_timestamps > 0 && config.max_timestamps < network.numBuckets())
                             ? config.max_timestamps
                             : network.numBuckets();

    PercolationAnalyzer analyzer(network, config);

    std::vector<int> occurrenceCount(network.numEdges(), 0);
    std::vector<long long> totalDeltaRemove(network.numEdges(), 0);
    std::vector<long long> totalDeltaRestore(network.numEdges(), 0);
    std::vector<double> sumRAtBottleneck(network.numEdges(), 0.0);

    std::cout << "\n[INFO] Rozpoczynanie analizy " << totalBuckets << " okien czasowych...\n";
    const int progressStep = std::max(1, totalBuckets / 20);
    double sumQc = 0.0;
    long long totalBottleneckEvents = 0;

    for (int bIdx = 0; bIdx < totalBuckets; ++bIdx) {
        TimestampAnalysis res = analyzer.analyzeBucket(bIdx);
        output.recordTimestampAnalysis(res, network);

        sumQc += res.q_c;
        totalBottleneckEvents += static_cast<long long>(res.bottlenecks.size());

        for (const auto& bn : res.bottlenecks) {
            occurrenceCount[bn.edge_idx]++;
            totalDeltaRemove[bn.edge_idx] += bn.delta_gcc_remove;
            totalDeltaRestore[bn.edge_idx] += bn.delta_gcc_restore;
            sumRAtBottleneck[bn.edge_idx] += bn.r_ij;
        }

        if ((bIdx + 1) % progressStep == 0 || (bIdx + 1) == totalBuckets) {
            double pct = (100.0 * (bIdx + 1)) / totalBuckets;
            std::cout << "\r[POSTEP] " << (bIdx + 1) << "/" << totalBuckets
                      << " (" << std::fixed << std::setprecision(0) << pct << "%)"
                      << " | ostatnie q_c = " << std::setprecision(3) << res.q_c
                      << " (GCC=" << res.gcc_at_qc << ", SGCC=" << res.sgcc_at_qc
                      << ", BN=" << res.bottlenecks.size() << ")     " << std::flush;
        }
    }
    std::cout << "\n";

    output.writeBottleneckSummary(network, occurrenceCount, totalDeltaRemove,
                                totalDeltaRestore, sumRAtBottleneck, totalBuckets);
    output.finalize();

    auto t1 = std::chrono::high_resolution_clock::now();
    double elapsedSec = std::chrono::duration<double>(t1 - t0).count();

    int uniqueBottlenecks = 0;
    for (int cnt : occurrenceCount) {
        if (cnt > 0) ++uniqueBottlenecks;
    }

    std::cout << "\n[ZAKONCZONO] Czas calkowity: " << std::fixed << std::setprecision(2)
              << elapsedSec << " s\n";
    std::cout << "  Srednie q_c               : " << std::setprecision(4)
              << (totalBuckets > 0 ? sumQc / totalBuckets : 0.0) << "\n";
    std::cout << "  Wykryte zdarzenia BN      : " << totalBottleneckEvents
              << " (unikalnych krawedzi: " << uniqueBottlenecks << ")\n";
    std::cout << "  Wyniki zapisano w         : " << config.run_output_dir << "\n";

    return 0;
}
