#include <iostream>
#include <string>
#include <vector>
#include "Config.h"
#include "BondGrid.h"
#include "Simulation.h"
#include "OutputManager.h"

// ==============================================================================
// SZKIELET PUNKTU WEJSCIA (main.cpp - Perkolacja Krawedziowa)
// ==============================================================================

int main(int argc, char* argv[]) {
    std::cout << "============================================================\n";
    std::cout << "  Symulacja Monte Carlo: Perkolacja Krawedziowa (Bond Perc)\n";
    std::cout << "  Metoda Rozprzestrzeniania sie Pozaru (The Burning Method)\n";
    std::cout << "  Teoretyczny prog krytyczny pc = 0.500000 (dokladny)\n";
    std::cout << "============================================================\n\n";

    std::string configFile = "config.txt";
    if (argc > 1) {
        configFile = argv[1];
    }

    // 1. Inicjalizacja konfiguracji
    Config config;
    if (!config.loadFromFile(configFile)) {
        std::cerr << "[BLAD] Nie udalo sie wczytac konfiguracji z pliku: " << configFile << "\n";
        return 1;
    }

    if (!config.validate()) {
        std::cerr << "[BLAD] Blad walidacji parametrow konfiguracji.\n";
        return 1;
    }

    config.print();

    // 2. Przygotowanie struktury katalogow wyjsciowych
    if (!config.setupOutputDirectories()) {
        std::cerr << "[BLAD] Nie udalo sie utworzyc katalogow wyjsciowych.\n";
        return 1;
    }

    // 3. Menedzer zapisu wynikow
    OutputManager output(config);
    if (!output.initialize()) {
        std::cerr << "[BLAD] Nie udalo sie zainicjalizowac plikow wyjsciowych CSV.\n";
        return 1;
    }

    // 4. Silnik symulacji
    Simulation simulation(config);

    // 5. Generowanie punktow pomiarowych (parameter sweep)
    std::vector<ExperimentPoint> points = config.generateExperimentPoints();
    std::cout << "[INFO] Liczba punktow pomiarowych w serii: " << points.size() << "\n\n";

    // 6. Glowna petla eksperymentu
    for (const auto& pt : points) {
        std::cout << ">>> Badanie punktu #" << pt.point_id 
                  << ": W=" << pt.width << ", H=" << pt.height 
                  << ", p=" << pt.p << " (" << config.num_rounds << " rund)...\n";

        output.resetPointGridFlags();
        BondGrid grid(pt.width, pt.height);

        // Petla powtorzen Monte Carlo dla danego punktu pomiarowego
        for (int round = 1; round <= config.num_rounds; ++round) {
            SimulationResult result = simulation.runRound(round, grid, pt.p);
            output.recordDetailedResult(pt.width, pt.height, pt.p, result);
            output.maybeSaveGrid(pt.width, pt.height, pt.p, result, grid);
        }

        // Zapis zagregowanych statystyk punktu
        AggregatedResult agg;
        agg.point_id = pt.point_id;
        agg.width = pt.width;
        agg.height = pt.height;
        agg.p = pt.p;
        agg.total_rounds = config.num_rounds;
        output.recordAggregatedResult(agg);
    }

    output.close();
    std::cout << "\n[SUKCES] Symulacja zakonczona pomyslnie.\n";
    return 0;
}
