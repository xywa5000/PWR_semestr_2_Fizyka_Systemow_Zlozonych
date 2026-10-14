#ifndef SIMULATION_H
#define SIMULATION_H

#include "Config.h"
#include "Grid.h"
#include <random>

/**
 * @brief Struktura przechowująca wynik pojedynczej iteracji Monte Carlo.
 */
struct SimulationResult {
    int round_id = 0;          ///< Identyfikator rundy (od 1 do num_rounds)
    bool success = false;      ///< Czy ogień dotarł do dolnego wiersza (sukces perkolacji)
    int spread_time = 0;       ///< Całkowity czas (liczba tur) trwania pożaru
    int percolation_time = 0;  ///< Tura, w której ogień po raz pierwszy dotarł do dna (0 jeśli porażka)
    int burned_trees = 0;      ///< Liczba spalonych drzew (rozmiar spalonego klastra)
    int total_trees = 0;       ///< Liczba wszystkich drzew na siatce w danej próbie
};

/**
 * @brief Klasa zarządzająca przebiegiem symulacji pojedynczych rund Monte Carlo
 * z wykorzystaniem algorytmu fali pożaru (The Burning Method / BFS).
 */
class Simulation {
public:
    /**
     * @brief Konstruktor klasy symulacji.
     * @param config Konfiguracja symulacji.
     */
    explicit Simulation(const Config& config);

    /**
     * @brief Przeprowadza pojedynczą rundę symulacji:
     * 1. Inicjalizuje siatkę z prawdopodobieństwem p i podpala drzewa w wierszu r = 0.
     * 2. Wykonuje propagację fali ognia krok po kroku (BFS) do wygaśnięcia.
     * 3. Weryfikuje warunek perkolacji (czy ogień osiągnął dół siatki).
     * @param round_id Numer identyfikacyjny bieżącej rundy.
     * @param grid Referencja do obiektu siatki.
     * @param probability_p Prawdopodobieństwo zajęcia węzła (-1.0 oznacza pobranie domyślnego z config).
     * @return Wynik symulacji w strukturze SimulationResult.
     */
    SimulationResult runRound(int round_id, Grid& grid, double probability_p = -1.0);

    /**
     * @brief Zwraca referencję do wewnętrznego generatora liczb losowych.
     */
    std::mt19937& getRNG() { return rng_; }

private:
    const Config& config_;
    std::mt19937 rng_;
};

#endif // SIMULATION_H
