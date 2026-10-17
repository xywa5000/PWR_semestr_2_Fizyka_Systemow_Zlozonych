#include "BondGrid.h"
#include <iostream>

// ==============================================================================
// SZKIELET MODULU BondGrid (Perkolacja Krawedziowa)
// Implementacja zostanie uzupelniona w kolejnym etapie.
// ==============================================================================

BondGrid::BondGrid(int width, int height)
    : width_(width), height_(height), open_bonds_count_(0) {
    // TODO: Zaalokowac pamiec:
    // - nodes_: rozmiar width * height, zainicjalizowany NodeFireState::UNBURNED
    // - h_bonds_: rozmiar height * (width - 1), zainicjalizowany BondState::CLOSED
    // - v_bonds_: rozmiar (height - 1) * width, zainicjalizowany BondState::CLOSED
}

int BondGrid::initialize(double probability_p, std::mt19937& rng) {
    (void)probability_p;
    (void)rng;
    // TODO:
    // 1. Zresetowac stany wezlow do UNBURNED.
    // 2. Wylosowac stan kazdej krawedzi poziomej (h_bonds) z uzyciem std::bernoulli_distribution(p).
    // 3. Wylosowac stan kazdej krawedzi pionowej (v_bonds) z uzyciem std::bernoulli_distribution(p).
    // 4. Podpalic wszystkie wezly w gornym wierszu r = 0 (przypisac FIRE_START).
    // 5. Zwrocic liczbe otwartych wiazan.
    return 0;
}

int BondGrid::getNodeState(int r, int c) const {
    (void)r;
    (void)c;
    // TODO: Zwrocic stan wezla pod indeksem nodeIndex(r, c)
    return NodeFireState::UNBURNED;
}

void BondGrid::setNodeState(int r, int c, int state) {
    (void)r;
    (void)c;
    (void)state;
    // TODO: Ustawic stan wezla pod indeksem nodeIndex(r, c)
}

int8_t BondGrid::getHorizontalBond(int r, int c) const {
    (void)r;
    (void)c;
    // TODO: Zwrocic stan krawedzi poziomej miedzy (r, c) a (r, c + 1)
    return BondState::CLOSED;
}

int8_t BondGrid::getVerticalBond(int r, int c) const {
    (void)r;
    (void)c;
    // TODO: Zwrocic stan krawedzi pionowej miedzy (r, c) a (r + 1, c)
    return BondState::CLOSED;
}

std::vector<NeighborInfo> BondGrid::getNeighbors(int r, int c) const {
    (void)r;
    (void)c;
    std::vector<NeighborInfo> neighbors;
    // TODO: Sprawdzic 4 kierunki (gora, dol, lewo, prawo):
    // - Dla kazdego sprawdzic granice siatki
    // - Odczytac stan odpowiedniej krawedzi (h_bond lub v_bond)
    // - Dodac do wektora neighbors
    return neighbors;
}

int BondGrid::getTotalBondsCount() const {
    // 2*W*H - W - H dla sieci z otwartymi brzegami
    return height_ * (width_ - 1) + (height_ - 1) * width_;
}

void BondGrid::resetNodeStates() {
    // TODO: Wypelnic wektor nodes_ wartoscia NodeFireState::UNBURNED
}
