#ifndef SIMULATION_H
#define SIMULATION_H

#include "Config.h"
#include "BondGrid.h"
#include <random>

/**
 * @file Simulation.h
 * @brief Silnik symulacji Monte Carlo perkolacji krawedziowej z wykorzystaniem algorytmu fali (Burning Method / BFS).
 */

/**
 * @brief Wyniki pojedynczej rundy symulacji perkolacji krawedziowej.
 */
struct SimulationResult {
    int round_id = 0;              ///< Identyfikator rundy (od 1 do num_rounds)
    bool success = false;          ///< Czy ogien dotarl do dolnego wiersza (r = height - 1)
    int spread_time = 0;           ///< Calkowity czas trwania rozprzestrzeniania (liczba tur BFS)
    int percolation_time = 0;      ///< Tura pierwszego osiagniecia dna (0 jesli porazka)
    int burned_nodes = 0;          ///< Liczba wezlow objetych pozarem
    int total_nodes = 0;           ///< Calkowita liczba wezlow (W * H)
    int open_bonds = 0;            ///< Liczba wylosowanych otwartych krawedzi w probie
    int total_bonds = 0;           ///< Calkowita liczba wszystkich krawedzi w sieci
    int burned_bonds = 0;          ///< Liczba krawedzi przewodzacych uzytych przez fale pozaru
};

/**
 * @brief Klasa zarzadzajaca przebiegiem symulacji pojedynczych rund Monte Carlo
 * dla perkolacji krawedziowej z uzyciem algorytmu The Burning Method.
 */
class Simulation {
public:
    /**
     * @brief Konstruktor klasy symulacji.
     * @param config Konfiguracja symulacji.
     */
    explicit Simulation(const Config& config);

    /**
     * @brief Przeprowadza pojedyncza runde Monte Carlo:
     * 1. Losuje stany krawedzi z prawdopodobienstwem p w obiekcie BondGrid.
     * 2. Podpala wezly w gornym wierszu (r = 0) w turze t = 1.
     * 3. Przeprowadza fale BFS - ogien przechodzi tylko przez OTWARTE krawedzie do niepodpalonych wezlow.
     * 4. Sprawdza warunek sukcesu perkolacji (czy podpalono dowolny wezel w dolnym wierszu).
     * 5. Zbiera metryki (czas trwania, rozmiar klastra wezlow i krawedzi).
     *
     * @param round_id Numer biezacej rundy.
     * @param grid Obiekt sieci krawedziowej.
     * @param probability_p Prawdopodobienstwo otwarcia krawedzi.
     * @return Zestaw statystyk w strukturze SimulationResult.
     */
    SimulationResult runRound(int round_id, BondGrid& grid, double probability_p = -1.0);

    /**
     * @brief Zwraca referencje do generatora liczb pseudolosowych.
     */
    std::mt19937& getRNG() { return rng_; }

private:
    const Config& config_;
    std::mt19937 rng_;
};

#endif // SIMULATION_H
