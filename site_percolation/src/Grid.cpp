#include "Grid.h"
#include <algorithm>

Grid::Grid(int width, int height, GridType grid_type)
    : width_(width), height_(height), grid_type_(grid_type), cells_(width * height, CellState::EMPTY) {}

int Grid::initialize(double probability_p, std::mt19937& rng) {
    std::bernoulli_distribution dist(probability_p);
    const size_t totalCells = static_cast<size_t>(width_) * height_;

    // 1. Losowe obsadzenie siatki drzewami: -1 (zdrowe drzewo) lub 0 (puste)
    for (size_t i = 0; i < totalCells; ++i) {
        cells_[i] = dist(rng) ? CellState::HEALTHY_TREE : CellState::EMPTY;
    }

    // 2. Automatyczne podpalenie drzew na górnej krawędzi (wiersz r = 0)
    int fireSources = 0;
    for (int c = 0; c < width_; ++c) {
        if (cells_[c] == CellState::HEALTHY_TREE) {
            cells_[c] = CellState::FIRE_START;
            fireSources++;
        }
    }

    return fireSources;
}

void Grid::getNeighbors(int r, int c, std::vector<CellCoord>& outNeighbors) const {
    outNeighbors.clear();

    // 1. Sąsiedzi poziomi (lewo, prawo) - obecni we wszystkich siatkach (3, 4, 6, 8)
    if (c > 0) {
        outNeighbors.push_back({r, c - 1});
    }
    if (c + 1 < width_) {
        outNeighbors.push_back({r, c + 1});
    }

    // 2. Sąsiedzi pionowi
    if (grid_type_ == GridType::HONEYCOMB) {
        // Heksagonalna (brickwall): naprzemienne krawędzie pionowe
        if ((r + c) % 2 == 0) {
            if (r + 1 < height_) {
                outNeighbors.push_back({r + 1, c});
            }
        } else {
            if (r > 0) {
                outNeighbors.push_back({r - 1, c});
            }
        }
    } else {
        // SQUARE, TRIANGULAR, MOORE: góra i dół
        if (r > 0) {
            outNeighbors.push_back({r - 1, c});
        }
        if (r + 1 < height_) {
            outNeighbors.push_back({r + 1, c});
        }
    }

    // 3. Sąsiedzi ukośni dla TRIANGULAR i MOORE
    if (grid_type_ == GridType::TRIANGULAR || grid_type_ == GridType::MOORE) {
        // Przekątna Down-Right: (r + 1, c + 1)
        if (r + 1 < height_ && c + 1 < width_) {
            outNeighbors.push_back({r + 1, c + 1});
        }
        // Przekątna Up-Left: (r - 1, c - 1)
        if (r > 0 && c > 0) {
            outNeighbors.push_back({r - 1, c - 1});
        }
    }

    // 4. Druga para przekątnych dla MOORE (8 sąsiadów)
    if (grid_type_ == GridType::MOORE) {
        // Przekątna Down-Left: (r + 1, c - 1)
        if (r + 1 < height_ && c > 0) {
            outNeighbors.push_back({r + 1, c - 1});
        }
        // Przekątna Up-Right: (r - 1, c + 1)
        if (r > 0 && c + 1 < width_) {
            outNeighbors.push_back({r - 1, c + 1});
        }
    }
}

void Grid::getVonNeumannNeighbors(int r, int c, std::vector<CellCoord>& outNeighbors) const {
    outNeighbors.clear();

    // Góra
    if (r > 0) {
        outNeighbors.push_back({r - 1, c});
    }
    // Dół
    if (r + 1 < height_) {
        outNeighbors.push_back({r + 1, c});
    }
    // Lewo
    if (c > 0) {
        outNeighbors.push_back({r, c - 1});
    }
    // Prawo
    if (c + 1 < width_) {
        outNeighbors.push_back({r, c + 1});
    }
}

int Grid::countTotalTrees() const {
    int count = 0;
    for (int val : cells_) {
        if (val != CellState::EMPTY) {
            count++;
        }
    }
    return count;
}

int Grid::countBurnedTrees() const {
    int count = 0;
    for (int val : cells_) {
        if (val >= CellState::FIRE_START) {
            count++;
        }
    }
    return count;
}

int Grid::countHealthyTrees() const {
    int count = 0;
    for (int val : cells_) {
        if (val == CellState::HEALTHY_TREE) {
            count++;
        }
    }
    return count;
}

void Grid::clear() {
    std::fill(cells_.begin(), cells_.end(), CellState::EMPTY);
}
