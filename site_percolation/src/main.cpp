#include "Config.h"
#include "Grid.h"
#include "Simulation.h"
#include "OutputManager.h"

#include <iostream>
#include <iomanip>
#include <chrono>
#include <cmath>
#include <string>
#include <algorithm>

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
    std::cout << "    SYMULACJA MONTE CARLO PERKOLACJI WEZLOW (2D)        \n";
    std::cout << "       Metoda rozprzestrzeniania ognia (The Burning)   \n";
    std::cout << "========================================================\n\n";

    // 1. Wczytanie i walidacja konfiguracji
    Config config;
    std::cout << "[INFO] Wczytywanie konfiguracji z pliku: " << configPath << " ...\n";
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
        std::cerr << "[BLAD] Nie powiodla sie inicjalizacja modulow wyjscia (pliki/katalogi).\n";
        return 1;
    }

    // 3. Przygotowanie symulacji oraz siatki
    Simulation simulation(config);
    Grid grid(config.width, config.height);

    std::cout << "\n[INFO] Rozpoczynanie obliczen Monte Carlo (" << config.num_rounds << " rund)...\n";

    auto startTime = std::chrono::high_resolution_clock::now();

    // Akumulatory statystyczne
    long long totalSuccessful = 0;
    long long totalSpreadTime = 0;
    long long totalSpreadTimeSuccess = 0;
    long long totalSpreadTimeFailure = 0;
    long long totalBurnedTrees = 0;
    long long totalTrees = 0;

    const int progressStep = std::max(1, config.num_rounds / 100);

    // 4. Glowna petla Monte Carlo
    for (int round = 1; round <= config.num_rounds; ++round) {
        SimulationResult result = simulation.runRound(round, grid);

        // Zapis do CSV
        outputManager.recordResult(result);

        // Warunkowy zrzut siatki
        outputManager.maybeSaveGrid(result, grid);

        // Aktualizacja statystyk
        if (result.success) {
            totalSuccessful++;
            totalSpreadTimeSuccess += result.spread_time;
        } else {
            totalSpreadTimeFailure += result.spread_time;
        }
        totalSpreadTime += result.spread_time;
        totalBurnedTrees += result.burned_trees;
        totalTrees += result.total_trees;

        // Wskaznik postepu
        if (round % progressStep == 0 || round == config.num_rounds) {
            double percent = (100.0 * round) / config.num_rounds;
            std::cout << "\r[POSTEP] Runda " << round << "/" << config.num_rounds
                      << " (" << std::fixed << std::setprecision(1) << percent << "%) "
                      << "| Sukcesy: " << totalSuccessful << std::flush;
        }
    }
    std::cout << "\n";

    auto endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsedSeconds = endTime - startTime;

    // Zamkniecie plikow wyjsciowych
    outputManager.close();

    // 5. Prezentacja wynikow koncowych
    double percolationProb = static_cast<double>(totalSuccessful) / config.num_rounds;
    // Standard error of proportion: sqrt(p * (1 - p) / N)
    double stdError = std::sqrt(percolationProb * (1.0 - percolationProb) / config.num_rounds);

    double avgSpreadTime = static_cast<double>(totalSpreadTime) / config.num_rounds;
    double avgSpreadTimeSucc = (totalSuccessful > 0) ? 
        (static_cast<double>(totalSpreadTimeSuccess) / totalSuccessful) : 0.0;
    double avgSpreadTimeFail = (config.num_rounds - totalSuccessful > 0) ? 
        (static_cast<double>(totalSpreadTimeFailure) / (config.num_rounds - totalSuccessful)) : 0.0;

    double avgBurnedTrees = static_cast<double>(totalBurnedTrees) / config.num_rounds;
    double avgBurnedFraction = (totalTrees > 0) ? 
        (static_cast<double>(totalBurnedTrees) / totalTrees) : 0.0;

    std::cout << "\n========================================================\n";
    std::cout << "                 PODSUMOWANIE WYNIKOW                   \n";
    std::cout << "========================================================\n";
    std::cout << " Wykonanych rund Monte Carlo     : " << config.num_rounds << "\n";
    std::cout << " Udanych prob perkolacji         : " << totalSuccessful << "\n";
    std::cout << " Nieudanych prob                 : " << (config.num_rounds - totalSuccessful) << "\n";
    std::cout << " Prawdopodobienstwo perkolacji P : " 
              << std::fixed << std::setprecision(5) << percolationProb 
              << " +/- " << std::setprecision(5) << stdError << "\n";
    std::cout << "--------------------------------------------------------\n";
    std::cout << " Sredni czas pozaru (wszystkie)  : " << std::fixed << std::setprecision(2) << avgSpreadTime << " tur\n";
    std::cout << " Sredni czas (udane perkolacje)  : " << std::fixed << std::setprecision(2) << avgSpreadTimeSucc << " tur\n";
    std::cout << " Sredni czas (nieudane proby)    : " << std::fixed << std::setprecision(2) << avgSpreadTimeFail << " tur\n";
    std::cout << " Srednia liczba spalonych drzew  : " << std::fixed << std::setprecision(1) << avgBurnedTrees << "\n";
    std::cout << " Sredni ulamek spalonych drzew   : " << std::fixed << std::setprecision(4) << (avgBurnedFraction * 100.0) << " %\n";
    std::cout << "--------------------------------------------------------\n";
    std::cout << " Czas trwania obliczen           : " << std::fixed << std::setprecision(3) << elapsedSeconds.count() << " s\n";
    std::cout << " Wydajnosc (przepustowosc)       : " 
              << std::fixed << std::setprecision(1) 
              << (config.num_rounds / elapsedSeconds.count()) << " rund/s\n";
    std::cout << " Katalog uruchomienia (Run)      : " << config.run_output_dir << "/\n";
    std::cout << " Plik ze szczegolami rund        : " << config.summary_file_path << "\n";
    std::cout << " Zrzuty siatek zapisane w        : " << config.grid_output_dir << "/\n";
    std::cout << "========================================================\n\n";

    return 0;
}
