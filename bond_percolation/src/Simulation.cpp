#include "Simulation.h"
#include <iostream>

// ==============================================================================
// SZKIELET MODULU Simulation (Perkolacja Krawedziowa)
// Implementacja zostanie uzupelniona w kolejnym etapie.
// ==============================================================================

Simulation::Simulation(const Config& config)
    : config_(config) {
    if (config_.random_seed != 0) {
        rng_.seed(config_.random_seed);
    } else {
        std::random_device rd;
        rng_.seed(rd());
    }
}

SimulationResult Simulation::runRound(int round_id, BondGrid& grid, double probability_p) {
    (void)probability_p;
    SimulationResult res;
    res.round_id = round_id;
    res.total_nodes = grid.getWidth() * grid.getHeight();
    res.total_bonds = grid.getTotalBondsCount();

    // TODO:
    // 1. Inicjalizacja sieci BondGrid dla zadanego prawdopodobienstwa p.
    // 2. Utworzenie kolejki BFS (front ognia) zawierajacej wezly startowe z r = 0.
    // 3. Glowna petla The Burning Method:
    //    Dopoki front ognia nie jest pusty:
    //      - Dla kazdego wezla u z biezacej tury t:
    //        - Przejrzyj sasiadow v polaczonych OTWARTA krawedzia.
    //        - Jesli sasiad v jest niepodpalony (UNBURNED):
    //            - Oznacz v czasem t + 1
    //            - Dodaj v do nastepnego frontu
    //            - Jesli v.r == height - 1, oznacz res.success = true oraz zapamietaj percolation_time.
    // 4. Zebranie metryk koncowych (spread_time, burned_nodes, burned_bonds).

    return res;
}
