#ifndef OUTPUT_MANAGER_H
#define OUTPUT_MANAGER_H

#include "Config.h"
#include "Grid.h"
#include "Simulation.h"
#include <fstream>
#include <string>

/**
 * @brief Struktura przechowująca zagregowane statystyki dla danego punktu pomiarowego (W, H, p).
 */
struct AggregatedResult {
    int point_id = 1;
    int width = 100;
    int height = 100;
    double p = 0.5927;
    int total_rounds = 0;
    int successful_rounds = 0;
    double percolation_probability = 0.0;
    double std_error = 0.0;
    double avg_spread_time = 0.0;
    double avg_spread_time_succ = 0.0;
    double avg_spread_time_fail = 0.0;
    double avg_burned_trees = 0.0;
    double avg_burned_fraction = 0.0;
};

/**
 * @brief Klasa zarządzająca zapisem wyników symulacji do plików CSV i plików tekstowych.
 */
class OutputManager {
public:
    explicit OutputManager(const Config& config);
    ~OutputManager();

    /**
     * @brief Inicjalizuje katalogi wyjściowe oraz pliki podsumowań CSV (szczegółowy i zagregowany).
     */
    bool initialize();

    /**
     * @brief Resetuje flagi zapisu pierwszej udanej/nieudanej siatki przed rozpoczęciem nowego punktu pomiarowego.
     */
    void resetPointGridFlags();

    /**
     * @brief Dopisuje wynik pojedynczej rundy do pliku summary.csv.
     * Format: Width,Height,Probability_p,Round_ID,Success,Spread_Time,Burned_Trees
     */
    void recordDetailedResult(int width, int height, double p, const SimulationResult& result);

    /**
     * @brief Dopisuje zagregowane statystyki punktu pomiarowego do percolation_summary.csv.
     */
    void recordAggregatedResult(const AggregatedResult& agg);

    /**
     * @brief Warunkowo zapisuje siatkę do pliku tekstowego.
     */
    bool maybeSaveGrid(int width, int height, double p, const SimulationResult& result, const Grid& grid);

    /**
     * @brief Bezpośredni zapis pełnej siatki do pliku.
     */
    bool saveGrid(int width, int height, double p, int round_id, const SimulationResult& result, const Grid& grid);

    /**
     * @brief Zamyka i spłukuje pliki wyjściowe.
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
