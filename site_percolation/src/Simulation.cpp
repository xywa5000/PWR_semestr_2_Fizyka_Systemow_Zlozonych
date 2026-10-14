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

SimulationResult Simulation::runRound(int round_id, Grid& grid, double probability_p) {
    SimulationResult result;
    result.round_id = round_id;

    double p = (probability_p >= 0.0) ? probability_p : 
        (config_.p_values.empty() ? 0.5927 : config_.p_values[0]);

    // 1. Inicjalizacja siatki i podpalenie górnej krawędzi (r = 0)
    int initialFireCount = grid.initialize(p, rng_);
    result.total_trees = grid.countTotalTrees();

    // Jeśli na górnej krawędzi nie pojawiło się żadne drzewo, pożar nie wybucha
    if (initialFireCount == 0) {
        result.success = false;
        result.spread_time = 0;
        result.percolation_time = 0;
        result.burned_trees = 0;
        return result;
    }

    const int height = grid.getHeight();
    const int width = grid.getWidth();

    // 2. Przygotowanie frontu pożaru dla tury 1
    std::vector<CellCoord> currentFrontier;
    currentFrontier.reserve(width);

    bool reachedBottom = false;
    int percolationTime = 0;

    for (int c = 0; c < width; ++c) {
        if (grid.getCell(0, c) == CellState::FIRE_START) {
            currentFrontier.push_back({0, c});
            if (height == 1) {
                reachedBottom = true;
                percolationTime = 1;
            }
        }
    }

    int currentTurn = 1;
    int burnedTrees = static_cast<int>(currentFrontier.size());

    std::vector<CellCoord> nextFrontier;
    std::vector<CellCoord> neighbors;
    neighbors.reserve(4);

    // 3. Rozprzestrzenianie się ognia (The Burning Method / BFS)
    while (!currentFrontier.empty()) {
        nextFrontier.clear();

        for (const auto& cell : currentFrontier) {
            grid.getVonNeumannNeighbors(cell.r, cell.c, neighbors);

            for (const auto& nb : neighbors) {
                if (grid.getCell(nb.r, nb.c) == CellState::HEALTHY_TREE) {
                    grid.setCell(nb.r, nb.c, currentTurn + 1);
                    nextFrontier.push_back(nb);
                    burnedTrees++;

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

    // 4. Zebranie wyników
    result.success = reachedBottom;
    result.spread_time = currentTurn;
    result.percolation_time = percolationTime;
    result.burned_trees = burnedTrees;

    return result;
}
