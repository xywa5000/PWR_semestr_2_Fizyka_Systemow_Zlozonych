#include "BondGrid.h"
#include <algorithm>

BondGrid::BondGrid(int width, int height)
    : width_(width),
      height_(height),
      open_bonds_count_(0),
      nodes_(static_cast<size_t>(width) * height, NodeFireState::UNBURNED),
      h_bonds_(static_cast<size_t>(height) * (width > 1 ? width - 1 : 0), BondState::CLOSED),
      v_bonds_(static_cast<size_t>(height > 1 ? height - 1 : 0) * width, BondState::CLOSED) {
}

int BondGrid::initialize(double probability_p, std::mt19937& rng) {
    std::bernoulli_distribution dist(probability_p);

    // 1. Zresetowanie stanow wezlow
    std::fill(nodes_.begin(), nodes_.end(), NodeFireState::UNBURNED);

    open_bonds_count_ = 0;

    // 2. Losowanie krawedzi poziomych (H-bonds)
    for (size_t i = 0; i < h_bonds_.size(); ++i) {
        int8_t state = dist(rng) ? BondState::OPEN : BondState::CLOSED;
        h_bonds_[i] = state;
        if (state == BondState::OPEN) {
            open_bonds_count_++;
        }
    }

    // 3. Losowanie krawedzi pionowych (V-bonds)
    for (size_t i = 0; i < v_bonds_.size(); ++i) {
        int8_t state = dist(rng) ? BondState::OPEN : BondState::CLOSED;
        v_bonds_[i] = state;
        if (state == BondState::OPEN) {
            open_bonds_count_++;
        }
    }

    // 4. Podpalenie wezlow na gornej krawedzi sieci (wiersz r = 0)
    for (int c = 0; c < width_; ++c) {
        nodes_[nodeIndex(0, c)] = NodeFireState::FIRE_START;
    }

    return open_bonds_count_;
}

int BondGrid::getNodeState(int r, int c) const {
    if (!isValidNode(r, c)) return NodeFireState::UNBURNED;
    return nodes_[nodeIndex(r, c)];
}

void BondGrid::setNodeState(int r, int c, int state) {
    if (isValidNode(r, c)) {
        nodes_[nodeIndex(r, c)] = state;
    }
}

int8_t BondGrid::getHorizontalBond(int r, int c) const {
    if (r >= 0 && r < height_ && c >= 0 && c < width_ - 1) {
        return h_bonds_[hBondIndex(r, c)];
    }
    return BondState::CLOSED;
}

int8_t BondGrid::getVerticalBond(int r, int c) const {
    if (r >= 0 && r < height_ - 1 && c >= 0 && c < width_) {
        return v_bonds_[vBondIndex(r, c)];
    }
    return BondState::CLOSED;
}

std::vector<NeighborInfo> BondGrid::getNeighbors(int r, int c) const {
    std::vector<NeighborInfo> neighbors;
    neighbors.reserve(4);

    // Gora (r - 1, c)
    if (r > 0) {
        bool open = (v_bonds_[vBondIndex(r - 1, c)] == BondState::OPEN);
        neighbors.push_back({{r - 1, c}, open});
    }
    // Dol (r + 1, c)
    if (r + 1 < height_) {
        bool open = (v_bonds_[vBondIndex(r, c)] == BondState::OPEN);
        neighbors.push_back({{r + 1, c}, open});
    }
    // Lewo (r, c - 1)
    if (c > 0) {
        bool open = (h_bonds_[hBondIndex(r, c - 1)] == BondState::OPEN);
        neighbors.push_back({{r, c - 1}, open});
    }
    // Prawo (r, c + 1)
    if (c + 1 < width_) {
        bool open = (h_bonds_[hBondIndex(r, c)] == BondState::OPEN);
        neighbors.push_back({{r, c + 1}, open});
    }

    return neighbors;
}

void BondGrid::getVonNeumannOpenNeighbors(int r, int c, std::vector<NodeCoord>& outNeighbors) const {
    outNeighbors.clear();

    // Gora (r - 1, c) polaczona krawedzia pionowa na (r - 1, c)
    if (r > 0 && v_bonds_[vBondIndex(r - 1, c)] == BondState::OPEN) {
        outNeighbors.push_back({r - 1, c});
    }
    // Dol (r + 1, c) polaczona krawedzia pionowa na (r, c)
    if (r + 1 < height_ && v_bonds_[vBondIndex(r, c)] == BondState::OPEN) {
        outNeighbors.push_back({r + 1, c});
    }
    // Lewo (r, c - 1) polaczona krawedzia pozioma na (r, c - 1)
    if (c > 0 && h_bonds_[hBondIndex(r, c - 1)] == BondState::OPEN) {
        outNeighbors.push_back({r, c - 1});
    }
    // Prawo (r, c + 1) polaczona krawedzia pozioma na (r, c)
    if (c + 1 < width_ && h_bonds_[hBondIndex(r, c)] == BondState::OPEN) {
        outNeighbors.push_back({r, c + 1});
    }
}

int BondGrid::getTotalBondsCount() const {
    if (width_ <= 0 || height_ <= 0) return 0;
    return height_ * (width_ - 1) + (height_ - 1) * width_;
}

int BondGrid::countBurnedNodes() const {
    int count = 0;
    for (int state : nodes_) {
        if (state >= NodeFireState::FIRE_START) {
            count++;
        }
    }
    return count;
}

void BondGrid::resetNodeStates() {
    std::fill(nodes_.begin(), nodes_.end(), NodeFireState::UNBURNED);
}
