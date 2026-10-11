#include "OutputManager.h"
#include <filesystem>
#include <iostream>
#include <iomanip>

namespace fs = std::filesystem;

OutputManager::OutputManager(const Config& config)
    : config_(config) {}

OutputManager::~OutputManager() {
    close();
}

bool OutputManager::initialize() {
    try {
        // Tworzenie katalogu dla pliku podsumowania, jeśli nie istnieje
        fs::path summaryPath(config_.summary_file_path);
        if (summaryPath.has_parent_path()) {
            fs::create_directories(summaryPath.parent_path());
        }

        // Tworzenie katalogu na zrzuty siatek
        fs::path gridDir(config_.grid_output_dir);
        if (!gridDir.empty()) {
            fs::create_directories(gridDir);
        }

        // Otwarcie pliku CSV do zapisu podsumowania
        summaryFile_.open(config_.summary_file_path, std::ios::out | std::ios::trunc);
        if (!summaryFile_.is_open()) {
            std::cerr << "[OutputManager] Blad: Nie mozna utworzyc pliku: " 
                      << config_.summary_file_path << std::endl;
            return false;
        }

        // Zapis nagłówka CSV
        summaryFile_ << "Round_ID,Success,Spread_Time,Burned_Trees\n";

        return true;
    } catch (const std::exception& e) {
        std::cerr << "[OutputManager] Wyjatek podczas inicjalizacji katalogow: " 
                  << e.what() << std::endl;
        return false;
    }
}

void OutputManager::recordResult(const SimulationResult& result) {
    if (summaryFile_.is_open()) {
        summaryFile_ << result.round_id << ","
                     << (result.success ? 1 : 0) << ","
                     << result.spread_time << ","
                     << result.burned_trees << "\n";
    }
}

bool OutputManager::maybeSaveGrid(const SimulationResult& result, const Grid& grid) {
    bool shouldSave = false;

    if (config_.save_all_grids) {
        shouldSave = true;
    } else {
        if (config_.save_first_success && result.success && !savedFirstSuccess_) {
            shouldSave = true;
            savedFirstSuccess_ = true;
        }
        if (config_.save_first_failure && !result.success && !savedFirstFailure_) {
            shouldSave = true;
            savedFirstFailure_ = true;
        }
        if (config_.save_grid_interval > 0 && (result.round_id % config_.save_grid_interval == 0)) {
            shouldSave = true;
        }
    }

    if (shouldSave) {
        return saveGrid(result.round_id, result, grid);
    }

    return false;
}

bool OutputManager::saveGrid(int round_id, const SimulationResult& result, const Grid& grid) {
    try {
        fs::path dir(config_.grid_output_dir);
        fs::path filePath = dir / ("grid_round_" + std::to_string(round_id) + ".txt");

        std::ofstream outFile(filePath);
        if (!outFile.is_open()) {
            std::cerr << "[OutputManager] Blad podczas otwierania pliku zrzutu siatki: " 
                      << filePath << std::endl;
            return false;
        }

        // Metadane w komentarzach
        outFile << "# Round_ID: " << round_id << "\n";
        outFile << "# Success: " << (result.success ? 1 : 0) << "\n";
        outFile << "# Spread_Time: " << result.spread_time << "\n";
        outFile << "# Percolation_Time: " << result.percolation_time << "\n";
        outFile << "# Burned_Trees: " << result.burned_trees << "\n";
        outFile << "# Total_Trees: " << result.total_trees << "\n";
        outFile << "# Width: " << grid.getWidth() << "\n";
        outFile << "# Height: " << grid.getHeight() << "\n";
        outFile << "# Probability_p: " << config_.probability_p << "\n";

        // Zapis stanu komórek
        const int height = grid.getHeight();
        const int width = grid.getWidth();

        for (int r = 0; r < height; ++r) {
            for (int c = 0; c < width; ++c) {
                outFile << grid.getCell(r, c) << (c + 1 < width ? " " : "\n");
            }
        }

        savedGridCount_++;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[OutputManager] Wyjatek podczas zapisu siatki: " << e.what() << std::endl;
        return false;
    }
}

void OutputManager::close() {
    if (summaryFile_.is_open()) {
        summaryFile_.flush();
        summaryFile_.close();
    }
}
