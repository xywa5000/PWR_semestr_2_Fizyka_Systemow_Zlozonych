#include "Grid.h"
#include <algorithm>

Grid::Grid(int width, int height)
    : width_(width), height_(height), cells_(width * height, CellState::EMPTY) {}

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
