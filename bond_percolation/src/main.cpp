#include "Config.h"
#include "BondGrid.h"
#include "Simulation.h"
#include "OutputManager.h"

#include <iostream>
#include <iomanip>
#include <chrono>
#include <cmath>
#include <string>
#include <algorithm>
#include <vector>

void printUsage(const char* progName) {
    std::cout << "Uzycie: " << progName << " [sciezka_do_pliku_konfiguracyjnego]\n"
              << "Domyslnie uzywany plik: config.txt\n"
              << "Przyklad: " << progName << " config.txt\n";
}

int main(int argc, char* argv[]) {
    std::string configPath = "config.txt";

    if (argc > 1) {
        std::string arg = argv[1];
        if (arg == "-h" || arg == "--help") {
            printUsage(argv[0]);
            return 0;
        }
        configPath = arg;
    }

    std::cout << "========================================================\n";
    std::cout << "  SYMULACJA MONTE CARLO PERKOLACJI KRAWEDZIOWEJ (2D)    \n";
    std::cout << "  Metoda rozprzestrzeniania ognia (The Burning Method) \n";
    std::cout << "  Scisly prog analityczny sieci kwadratowej: pc = 0.50 \n";
    std::cout << "========================================================\n\n";

    // 1. Wczytanie i walidacja konfiguracji
    Config config;
    std::cout << "[INFO] Wczytywanie konfiguracji: " << configPath << " ...\n";
    if (!config.loadFromFile(configPath)) {
        std::cerr << "[BLAD] Nie powiodlo sie wczytanie pliku konfiguracji: " << configPath << "\n";
        return 1;
    }

    std::string configError;
    if (!config.validate(configError)) {
        std::cerr << "[BLAD] Niepoprawna konfiguracja: " << configError << "\n";
        return 1;
    }

    config.print(std::cout);

    // 2. Inicjalizacja zarzadzania wyjsciem
    OutputManager outputManager(config);
    if (!outputManager.initialize()) {
        std::cerr << "[BLAD] Nie powiodla sie inicjalizacja plikow wyjsciowych.\n";
        return 1;
    }

    // 3. Generowanie listy punktow pomiarowych (W, H, p)
    std::vector<ExperimentPoint> points = config.generateExperimentPoints();
    const size_t totalPoints = points.size();
    const long long totalRoundsAll = static_cast<long long>(totalPoints) * config.num_rounds;

    std::cout << "\n[INFO] Rozpoczynanie obliczen: " << totalPoints 
              << " punktow x " << config.num_rounds 
              << " rund = " << totalRoundsAll << " symulacji lacznie...\n\n";

    Simulation simulation(config);
    auto startTime = std::chrono::high_resolution_clock::now();

    std::vector<AggregatedResult> allAggResults;
    allAggResults.reserve(totalPoints);

    // 4. Glowna petla eksperymentu po punktach pomiarowych
    for (size_t pIdx = 0; pIdx < totalPoints; ++pIdx) {
        const auto& pt = points[pIdx];
        outputManager.resetPointGridFlags();

        BondGrid grid(pt.width, pt.height, config.grid_type);

        long long pointSuccesses = 0;
        long long pointSpreadTime = 0;
        long long pointSpreadTimeSucc = 0;
        long long pointSpreadTimeFail = 0;
        long long pointBurnedNodes = 0;
        long long pointOpenBonds = 0;
        long long pointBurnedBonds = 0;

        const int progressStep = std::max(1, config.num_rounds / 50);

        for (int round = 1; round <= config.num_rounds; ++round) {
            SimulationResult result = simulation.runRound(round, grid, pt.p);

            // Zapis szczegolowy (pojedyncza runda)
            outputManager.recordDetailedResult(pt.width, pt.height, pt.p, result);

            // Warunkowy zrzut siatki
            outputManager.maybeSaveGrid(pt.width, pt.height, pt.p, result, grid);

            // Akumulacja statystyk
            if (result.success) {
                pointSuccesses++;
                pointSpreadTimeSucc += result.spread_time;
            } else {
                pointSpreadTimeFail += result.spread_time;
            }
            pointSpreadTime += result.spread_time;
            pointBurnedNodes += result.burned_nodes;
            pointOpenBonds += result.open_bonds;
            pointBurnedBonds += result.burned_bonds;

            // Wskaznik postepu w obrebie punktu
            if (round % progressStep == 0 || round == config.num_rounds) {
                double pct = (100.0 * round) / config.num_rounds;
                std::cout << "\r[" << (pIdx + 1) << "/" << totalPoints << "] "
                          << "W=" << pt.width << " H=" << pt.height 
                          << " p=" << std::fixed << std::setprecision(4) << pt.p << " | "
                          << "Runda " << round << "/" << config.num_rounds
                          << " (" << std::fixed << std::setprecision(0) << pct << "%) "
                          << "| P_perc=" << std::setprecision(3) << (static_cast<double>(pointSuccesses) / round)
                          << std::flush;
            }
        }
        std::cout << "\n";

        // Obliczenie statystyk zagregowanych dla biezacego punktu
        AggregatedResult agg;
        agg.point_id = pt.point_id;
        agg.width = pt.width;
        agg.height = pt.height;
        agg.p = pt.p;
        agg.total_rounds = config.num_rounds;
        agg.successful_rounds = static_cast<int>(pointSuccesses);
        agg.percolation_probability = static_cast<double>(pointSuccesses) / config.num_rounds;
        agg.std_error = std::sqrt(agg.percolation_probability * (1.0 - agg.percolation_probability) / config.num_rounds);
        agg.avg_spread_time = static_cast<double>(pointSpreadTime) / config.num_rounds;
        agg.avg_spread_time_succ = (pointSuccesses > 0) ? 
            (static_cast<double>(pointSpreadTimeSucc) / pointSuccesses) : 0.0;
        agg.avg_spread_time_fail = (config.num_rounds - pointSuccesses > 0) ? 
            (static_cast<double>(pointSpreadTimeFail) / (config.num_rounds - pointSuccesses)) : 0.0;
        agg.avg_burned_nodes = static_cast<double>(pointBurnedNodes) / config.num_rounds;
        agg.avg_burned_nodes_fraction = static_cast<double>(pointBurnedNodes) / (static_cast<double>(config.num_rounds) * pt.width * pt.height);
        agg.avg_open_bonds = static_cast<double>(pointOpenBonds) / config.num_rounds;
        agg.avg_burned_bonds = static_cast<double>(pointBurnedBonds) / config.num_rounds;

        // Zapis do pliku zagregowanego (percolation_summary.csv)
        outputManager.recordAggregatedResult(agg);
        allAggResults.push_back(agg);
    }

    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsedSeconds = endTime - startTime;

    outputManager.close();

    // 5. Prezentacja tabeli wynikow
    std::cout << "\n========================================================================================\n";
    std::cout << "                           PODSUMOWANIE PUNKTOW POMIAROWYCH                             \n";
    std::cout << "========================================================================================\n";
    std::cout << std::left 
              << std::setw(6)  << "ID"
              << std::setw(12) << "W x H"
              << std::setw(10) << "p"
              << std::setw(20) << "P_perkolacji +/- SE"
              << std::setw(14) << "Sredni czas"
              << std::setw(16) << "Spalone wezly"
              << std::setw(16) << "Otwarte wiazania"
              << "\n";
    std::cout << "----------------------------------------------------------------------------------------\n";

    for (const auto& agg : allAggResults) {
        std::string dim = std::to_string(agg.width) + "x" + std::to_string(agg.height);
        std::ostringstream pStr;
        pStr << std::fixed << std::setprecision(4) << agg.p;

        std::ostringstream probStr;
        probStr << std::fixed << std::setprecision(4) << agg.percolation_probability 
                << " +/- " << std::setprecision(4) << agg.std_error;

        std::cout << std::left
                  << std::setw(6)  << agg.point_id
                  << std::setw(12) << dim
                  << std::setw(10) << pStr.str()
                  << std::setw(20) << probStr.str()
                  << std::setw(14) << (std::to_string(static_cast<int>(agg.avg_spread_time)) + " tur")
                  << std::setw(16) << (std::to_string(static_cast<int>(agg.avg_burned_nodes)) + " (" + 
                                       std::to_string(static_cast<int>(agg.avg_burned_nodes_fraction * 100)) + "%)")
                  << std::setw(16) << std::to_string(static_cast<int>(agg.avg_open_bonds))
                  << "\n";
    }

    std::cout << "----------------------------------------------------------------------------------------\n";
    std::cout << " Laczny czas obliczen     : " << std::fixed << std::setprecision(3) << elapsedSeconds.count() << " s\n";
    std::cout << " Srednia wydajnosc        : " << std::fixed << std::setprecision(1) 
              << (totalRoundsAll / (elapsedSeconds.count() > 0 ? elapsedSeconds.count() : 1e-6)) << " rund/s\n";
    std::cout << " Plik szczegolowy (CSV)   : " << config.summary_file_path << "\n";
    std::cout << " Plik z krzywymi (CSV)    : " << config.aggregated_file_path << "\n";
    std::cout << " Katalog zrzutow siatek   : " << config.grid_output_dir << "/\n";
    std::cout << " Katalog uruchomienia     : " << config.run_output_dir << "/\n";
    std::cout << "========================================================================================\n\n";

    return 0;
}
