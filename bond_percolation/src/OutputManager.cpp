#include "OutputManager.h"
#include <iostream>

// ==============================================================================
// SZKIELET MODULU OutputManager (Perkolacja Krawedziowa)
// Implementacja zostanie uzupelniona w kolejnym etapie.
// ==============================================================================

OutputManager::OutputManager(const Config& config)
    : config_(config) {
}

OutputManager::~OutputManager() {
    close();
}

bool OutputManager::initialize() {
    // TODO:
    // 1. Utworzyc naglowki pliku summary.csv:
    //    "Width,Height,Probability_p,Round_ID,Success,Spread_Time,Percolation_Time,Burned_Nodes,Total_Nodes,Open_Bonds,Total_Bonds,Burned_Bonds\n"
    // 2. Utworzyc naglowki pliku percolation_summary.csv:
    //    "Point_ID,Width,Height,Probability_p,Total_Rounds,Successful_Rounds,Percolation_Probability,Std_Error,Avg_Spread_Time,Avg_Spread_Time_Succ,Avg_Spread_Time_Fail,Avg_Burned_Nodes,Avg_Burned_Fraction,Avg_Open_Bonds\n"
    return true;
}

void OutputManager::resetPointGridFlags() {
    savedFirstSuccessForPoint_ = false;
    savedFirstFailureForPoint_ = false;
}

void OutputManager::recordDetailedResult(int width, int height, double p, const SimulationResult& result) {
    (void)width;
    (void)height;
    (void)p;
    (void)result;
    // TODO: Strumieniowy dopis rekordu pojedynczej proby do summary.csv
}

void OutputManager::recordAggregatedResult(const AggregatedResult& agg) {
    (void)agg;
    // TODO: Dopisanie zagregowanych statystyk punktu do percolation_summary.csv
}

bool OutputManager::maybeSaveGrid(int width, int height, double p, const SimulationResult& result, const BondGrid& grid) {
    (void)width;
    (void)height;
    (void)p;
    (void)result;
    (void)grid;
    // TODO: Sprawdzic flagi save_first_success, save_first_failure, save_all_grids
    // i wywolac saveBondGrid jesli warunek spelniony.
    return false;
}

bool OutputManager::saveBondGrid(int width, int height, double p, int round_id, const SimulationResult& result, const BondGrid& grid) {
    (void)width;
    (void)height;
    (void)p;
    (void)round_id;
    (void)result;
    (void)grid;
    // TODO:
    // Zapisac do pliku tekstowego w folderze grids/:
    // - Metadane (W, H, p, round_id, success, spread_time)
    // - Macierz stanow wezlow (rozmiar H x W)
    // - Macierz krawedzi poziomych H-bonds (rozmiar H x (W-1))
    // - Macierz krawedzi pionowych V-bonds (rozmiar (H-1) x W)
    return true;
}

void OutputManager::close() {
    if (detailedFile_.is_open()) detailedFile_.close();
    if (aggregatedFile_.is_open()) aggregatedFile_.close();
}
