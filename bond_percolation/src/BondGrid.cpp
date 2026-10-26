#include "BondGrid.h"
#include <algorithm>

BondGrid::BondGrid(int width, int height, GridType grid_type)
    : width_(width),
      height_(height),
      grid_type_(grid_type),
      open_bonds_count_(0),
      nodes_(static_cast<size_t>(width) * height, NodeFireState::UNBURNED),
      h_bonds_(static_cast<size_t>(height) * (width > 1 ? width - 1 : 0), BondState::CLOSED),
      v_bonds_(static_cast<size_t>(height > 1 ? height - 1 : 0) * width, BondState::CLOSED),
      d1_bonds_((grid_type == GridType::TRIANGULAR || grid_type == GridType::MOORE) ?
                static_cast<size_t>(height > 1 ? height - 1 : 0) * (width > 1 ? width - 1 : 0) : 0, BondState::CLOSED),
      d2_bonds_((grid_type == GridType::MOORE) ?
                static_cast<size_t>(height > 1 ? height - 1 : 0) * (width > 1 ? width - 1 : 0) : 0, BondState::CLOSED) {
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
    if (grid_type_ == GridType::HONEYCOMB) {
        // Tylko dla (r + c) % 2 == 0 krawedz istnieje
        for (int r = 0; r < height_ - 1; ++r) {
            for (int c = 0; c < width_; ++c) {
                int idx = vBondIndex(r, c);
                if ((r + c) % 2 == 0) {
                    int8_t state = dist(rng) ? BondState::OPEN : BondState::CLOSED;
                    v_bonds_[idx] = state;
                    if (state == BondState::OPEN) {
                        open_bonds_count_++;
                    }
                } else {
                    v_bonds_[idx] = BondState::INACTIVE;
                }
            }
        }
    } else {
        for (size_t i = 0; i < v_bonds_.size(); ++i) {
            int8_t state = dist(rng) ? BondState::OPEN : BondState::CLOSED;
            v_bonds_[i] = state;
            if (state == BondState::OPEN) {
                open_bonds_count_++;
            }
        }
    }

    // 4. Losowanie krawedzi ukosnych d1 (Down-Right)
    if (grid_type_ == GridType::TRIANGULAR || grid_type_ == GridType::MOORE) {
        for (size_t i = 0; i < d1_bonds_.size(); ++i) {
            int8_t state = dist(rng) ? BondState::OPEN : BondState::CLOSED;
            d1_bonds_[i] = state;
            if (state == BondState::OPEN) {
                open_bonds_count_++;
            }
        }
    }

    // 5. Losowanie krawedzi ukosnych d2 (Down-Left)
    if (grid_type_ == GridType::MOORE) {
        for (size_t i = 0; i < d2_bonds_.size(); ++i) {
            int8_t state = dist(rng) ? BondState::OPEN : BondState::CLOSED;
            d2_bonds_[i] = state;
            if (state == BondState::OPEN) {
                open_bonds_count_++;
            }
        }
    }

    // 6. Podpalenie wezlow na gornej krawedzi sieci (wiersz r = 0)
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

int8_t BondGrid::getDiagonal1Bond(int r, int c) const {
    if (r >= 0 && r < height_ - 1 && c >= 0 && c < width_ - 1 && !d1_bonds_.empty()) {
        return d1_bonds_[d1Index(r, c)];
    }
    return BondState::CLOSED;
}

int8_t BondGrid::getDiagonal2Bond(int r, int c_minus_1) const {
    if (r >= 0 && r < height_ - 1 && c_minus_1 >= 0 && c_minus_1 < width_ - 1 && !d2_bonds_.empty()) {
        return d2_bonds_[d2Index(r, c_minus_1)];
    }
    return BondState::CLOSED;
}

std::vector<NeighborInfo> BondGrid::getNeighbors(int r, int c) const {
    std::vector<NeighborInfo> neighbors;
    neighbors.reserve(static_cast<size_t>(grid_type_));

    // Lewo
    if (c > 0) {
        bool open = (h_bonds_[hBondIndex(r, c - 1)] == BondState::OPEN);
        neighbors.push_back({{r, c - 1}, open});
    }
    // Prawo
    if (c + 1 < width_) {
        bool open = (h_bonds_[hBondIndex(r, c)] == BondState::OPEN);
        neighbors.push_back({{r, c + 1}, open});
    }

    if (grid_type_ == GridType::HONEYCOMB) {
        if ((r + c) % 2 == 0) {
            if (r + 1 < height_) {
                bool open = (v_bonds_[vBondIndex(r, c)] == BondState::OPEN);
                neighbors.push_back({{r + 1, c}, open});
            }
        } else {
            if (r > 0) {
                bool open = (v_bonds_[vBondIndex(r - 1, c)] == BondState::OPEN);
                neighbors.push_back({{r - 1, c}, open});
            }
        }
    } else {
        // Gora
        if (r > 0) {
            bool open = (v_bonds_[vBondIndex(r - 1, c)] == BondState::OPEN);
            neighbors.push_back({{r - 1, c}, open});
        }
        // Dol
        if (r + 1 < height_) {
            bool open = (v_bonds_[vBondIndex(r, c)] == BondState::OPEN);
            neighbors.push_back({{r + 1, c}, open});
        }
    }

    if (grid_type_ == GridType::TRIANGULAR || grid_type_ == GridType::MOORE) {
        if (r + 1 < height_ && c + 1 < width_) {
            bool open = (d1_bonds_[d1Index(r, c)] == BondState::OPEN);
            neighbors.push_back({{r + 1, c + 1}, open});
        }
        if (r > 0 && c > 0) {
            bool open = (d1_bonds_[d1Index(r - 1, c - 1)] == BondState::OPEN);
            neighbors.push_back({{r - 1, c - 1}, open});
        }
    }

    if (grid_type_ == GridType::MOORE) {
        if (r + 1 < height_ && c > 0) {
            bool open = (d2_bonds_[d2Index(r, c - 1)] == BondState::OPEN);
            neighbors.push_back({{r + 1, c - 1}, open});
        }
        if (r > 0 && c + 1 < width_) {
            bool open = (d2_bonds_[d2Index(r - 1, c)] == BondState::OPEN);
            neighbors.push_back({{r - 1, c + 1}, open});
        }
    }

    return neighbors;
}

void BondGrid::getOpenNeighbors(int r, int c, std::vector<NodeCoord>& outNeighbors) const {
    outNeighbors.clear();

    // 1. Krawedzie poziome (lewo, prawo)
    if (c > 0 && h_bonds_[hBondIndex(r, c - 1)] == BondState::OPEN) {
        outNeighbors.push_back({r, c - 1});
    }
    if (c + 1 < width_ && h_bonds_[hBondIndex(r, c)] == BondState::OPEN) {
        outNeighbors.push_back({r, c + 1});
    }

    // 2. Krawedzie pionowe (gora, dol)
    if (grid_type_ == GridType::HONEYCOMB) {
        if ((r + c) % 2 == 0) {
            if (r + 1 < height_ && v_bonds_[vBondIndex(r, c)] == BondState::OPEN) {
                outNeighbors.push_back({r + 1, c});
            }
        } else {
            if (r > 0 && v_bonds_[vBondIndex(r - 1, c)] == BondState::OPEN) {
                outNeighbors.push_back({r - 1, c});
            }
        }
    } else {
        if (r > 0 && v_bonds_[vBondIndex(r - 1, c)] == BondState::OPEN) {
            outNeighbors.push_back({r - 1, c});
        }
        if (r + 1 < height_ && v_bonds_[vBondIndex(r, c)] == BondState::OPEN) {
            outNeighbors.push_back({r + 1, c});
        }
    }

    // 3. Krawedzie ukosne Down-Right dla TRIANGULAR i MOORE
    if (grid_type_ == GridType::TRIANGULAR || grid_type_ == GridType::MOORE) {
        if (r + 1 < height_ && c + 1 < width_ && d1_bonds_[d1Index(r, c)] == BondState::OPEN) {
            outNeighbors.push_back({r + 1, c + 1});
        }
        if (r > 0 && c > 0 && d1_bonds_[d1Index(r - 1, c - 1)] == BondState::OPEN) {
            outNeighbors.push_back({r - 1, c - 1});
        }
    }

    // 4. Krawedzie ukosne Down-Left dla MOORE
    if (grid_type_ == GridType::MOORE) {
        if (r + 1 < height_ && c > 0 && d2_bonds_[d2Index(r, c - 1)] == BondState::OPEN) {
            outNeighbors.push_back({r + 1, c - 1});
        }
        if (r > 0 && c + 1 < width_ && d2_bonds_[d2Index(r - 1, c)] == BondState::OPEN) {
            outNeighbors.push_back({r - 1, c + 1});
        }
    }
}

int BondGrid::getTotalBondsCount() const {
    if (width_ <= 0 || height_ <= 0) return 0;
    int h_count = height_ * (width_ > 1 ? width_ - 1 : 0);
    int v_count = 0;
    if (grid_type_ == GridType::HONEYCOMB) {
        for (int r = 0; r < height_ - 1; ++r) {
            for (int c = 0; c < width_; ++c) {
                if ((r + c) % 2 == 0) {
                    v_count++;
                }
            }
        }
    } else {
        v_count = (height_ > 1 ? height_ - 1 : 0) * width_;
    }
    int d1_count = (grid_type_ == GridType::TRIANGULAR || grid_type_ == GridType::MOORE) ?
                   (height_ > 1 ? height_ - 1 : 0) * (width_ > 1 ? width_ - 1 : 0) : 0;
    int d2_count = (grid_type_ == GridType::MOORE) ?
                   (height_ > 1 ? height_ - 1 : 0) * (width_ > 1 ? width_ - 1 : 0) : 0;

    return h_count + v_count + d1_count + d2_count;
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
