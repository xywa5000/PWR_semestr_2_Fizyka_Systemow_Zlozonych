#ifndef OUTPUT_MANAGER_H
#define OUTPUT_MANAGER_H

#include "Config.h"
#include "BondGrid.h"
#include "Simulation.h"
#include <fstream>
#include <string>

/**
 * @file OutputManager.h
 * @brief Modul zarzadzania zapisem wynikow symulacji perkolacji krawedziowej do plikow CSV i zrzutow sieci.
 */

/**
 * @brief Statystyki zagregowane dla danego punktu pomiarowego (W, H, p).
 */
struct AggregatedResult {
    int point_id = 1;
    int width = 100;
    int height = 100;
    double p = 0.50;
    int total_rounds = 0;
    int successful_rounds = 0;
    double percolation_probability = 0.0;
    double std_error = 0.0;
    double avg_spread_time = 0.0;
    double avg_spread_time_succ = 0.0;
    double avg_spread_time_fail = 0.0;
    double avg_burned_nodes = 0.0;
    double avg_burned_nodes_fraction = 0.0;
    double avg_open_bonds = 0.0;
    double avg_burned_bonds = 0.0;
};

/**
 * @brief Klasa odpowiedzialna za strumieniowy zapis danych symulacji do plikow.
 */
class OutputManager {
public:
    explicit OutputManager(const Config& config);
    ~OutputManager();

    /**
     * @brief Inicjalizuje pliki wyjsciowe CSV (naglowki kolumn) i katalogi.
     */
    bool initialize();

    /**
     * @brief Resetuje flagi zapisu pierwszej udanej/nieudanej proby dla nowego punktu pomiarowego.
     */
    void resetPointGridFlags();

    /**
     * @brief Zapisuje wynik pojedynczej rundy do summary.csv.
     */
    void recordDetailedResult(int width, int height, double p, const SimulationResult& result);

    /**
     * @brief Zapisuje zagregowany wynik punktu pomiarowego do percolation_summary.csv.
     */
    void recordAggregatedResult(const AggregatedResult& agg);

    /**
     * @brief Warunkowo zapisuje zrzut sieci (wezly i krawedzie) wedlug ustawionych flag w konfiguracji.
     */
    bool maybeSaveGrid(int width, int height, double p, const SimulationResult& result, const BondGrid& grid);

    /**
     * @brief Bezposredni zapis pelnego stanu sieci (wezly + krawedzie H i V) do pliku tekstowego.
     */
    bool saveBondGrid(int width, int height, double p, int round_id, const SimulationResult& result, const BondGrid& grid);

    /**
     * @brief Zamyka i zrzuca bufory plikow.
     */
    void close();

private:
    const Config& config_;
    std::ofstream detailedFile_;
    std::ofstream aggregatedFile_;
    bool savedFirstSuccessForPoint_ = false;
    bool savedFirstFailureForPoint_ = false;
    int totalSavedGrids_ = 0;
};

#endif // OUTPUT_MANAGER_H
