#ifndef OUTPUT_MANAGER_H
#define OUTPUT_MANAGER_H

#include "Config.h"
#include "Grid.h"
#include "Simulation.h"
#include <fstream>
#include <string>

/**
 * @brief Klasa zarządzająca zapisem wyników symulacji do plików.
 * Optymalizuje zapis dla dużej liczby prób Monte Carlo:
 * - Ciągły strumieniowy zapis podsumowań do pliku CSV (O(1) pamięci RAM, minimalne I/O).
 * - Selektywny zrzut pełnych map siatek (gridów) z numerami tur w celu oszczędności miejsca na dysku.
 */
class OutputManager {
public:
    /**
     * @brief Konstruktor menedżera wyjścia.
     * @param config Obiekt konfiguracji symulacji.
     */
    explicit OutputManager(const Config& config);

    /**
     * @brief Destruktor zamykający otwarte pliki.
     */
    ~OutputManager();

    /**
     * @brief Inicjalizuje katalogi wyjściowe oraz plik podsumowania CSV.
     * Tworzy nagłówek w pliku summary.csv.
     * @return true w przypadku pomyślnej inicjalizacji, false przy błędzie.
     */
    bool initialize();

    /**
     * @brief Dopisuje wynik pojedynczej rundy do pliku summary.csv.
     * Format: Round_ID,Success,Spread_Time,Burned_Trees
     * @param result Wynik rundy.
     */
    void recordResult(const SimulationResult& result);

    /**
     * @brief Warunkowo zapisuje pełną siatkę do pliku tekstowego na podstawie konfiguracji.
     * @param result Wynik bieżącej rundy.
     * @param grid Siatka po zakończeniu rozprzestrzeniania się pożaru.
     * @return true jeśli siatka została zapisana, false w przeciwnym razie.
     */
    bool maybeSaveGrid(const SimulationResult& result, const Grid& grid);

    /**
     * @brief Bezpośredni zapis pełnej siatki do pliku o formacie grid_round_<ID>.txt.
     * @param round_id Numer rundy.
     * @param result Wynik rundy.
     * @param grid Obiekt siatki.
     * @return true jeśli zapis się powiódł, false przy błędzie.
     */
    bool saveGrid(int round_id, const SimulationResult& result, const Grid& grid);

    /**
     * @brief Zamyka plik podsumowania i upewnia się, że dane zostały zapisane na dysku.
     */
    void close();

private:
    const Config& config_;
    std::ofstream summaryFile_;
    bool savedFirstSuccess_ = false;
    bool savedFirstFailure_ = false;
    int savedGridCount_ = 0;
};

#endif // OUTPUT_MANAGER_H
