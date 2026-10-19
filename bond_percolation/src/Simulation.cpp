#include "Simulation.h"
#include <vector>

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
    SimulationResult result;
    result.round_id = round_id;

    double p = (probability_p >= 0.0) ? probability_p : 
        (config_.p_values.empty() ? 0.50 : config_.p_values[0]);

    // 1. Inicjalizacja sieci i podpalenie wezlow w r = 0
    grid.initialize(p, rng_);

    const int height = grid.getHeight();
    const int width = grid.getWidth();

    result.total_nodes = width * height;
    result.total_bonds = grid.getTotalBondsCount();
    result.open_bonds = grid.getOpenBondsCount();

    if (height <= 0 || width <= 0) {
        return result;
    }

    // 2. Przygotowanie poczatkowego frontu ognia (wszystkie wezly z wiersza r = 0)
    std::vector<NodeCoord> currentFrontier;
    currentFrontier.reserve(width);

    bool reachedBottom = (height == 1);
    int percolationTime = (height == 1) ? 1 : 0;

    for (int c = 0; c < width; ++c) {
        currentFrontier.push_back({0, c});
    }

    int currentTurn = 1;
    int burnedNodes = width;
    int burnedBonds = 0;

    std::vector<NodeCoord> nextFrontier;
    std::vector<NodeCoord> neighbors;
    neighbors.reserve(4);

    // 3. Rozprzestrzenianie sie fali ognia (BFS wzdluz otwartych krawedzi)
    while (!currentFrontier.empty()) {
        nextFrontier.clear();

        for (const auto& u : currentFrontier) {
            grid.getVonNeumannOpenNeighbors(u.r, u.c, neighbors);

            for (const auto& nb : neighbors) {
                if (grid.getNodeState(nb.r, nb.c) == NodeFireState::UNBURNED) {
                    grid.setNodeState(nb.r, nb.c, currentTurn + 1);
                    nextFrontier.push_back(nb);
                    burnedNodes++;
                    burnedBonds++;

                    if (nb.r == height - 1 && !reachedBottom) {
                        reachedBottom = true;
                        percolationTime = currentTurn + 1;
                    }
                }
            }
        }

        if (nextFrontier.empty()) {
            break;
        }

        currentFrontier = std::move(nextFrontier);
        currentTurn++;
    }

    // 4. Zebranie metryk koncowych
    result.success = reachedBottom;
    result.spread_time = currentTurn;
    result.percolation_time = percolationTime;
    result.burned_nodes = burnedNodes;
    result.burned_bonds = burnedBonds;

    return result;
}
