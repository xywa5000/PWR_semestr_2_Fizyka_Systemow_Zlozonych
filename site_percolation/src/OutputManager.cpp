#include "OutputManager.h"
#include <filesystem>
#include <iostream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

OutputManager::OutputManager(const Config& config)
    : config_(config) {}

OutputManager::~OutputManager() {
    close();
}

bool OutputManager::initialize() {
    try {
        fs::path runDir(config_.run_output_dir);
        if (!runDir.empty()) {
            fs::create_directories(runDir);
        }

        fs::path gridDir(config_.grid_output_dir);
        if (!gridDir.empty()) {
            fs::create_directories(gridDir);
        }

        // 1. Otwarcie pliku ze szczegółowymi wynikami wszystkich rund
        detailedFile_.open(config_.summary_file_path, std::ios::out | std::ios::trunc);
        if (!detailedFile_.is_open()) {
            std::cerr << "[OutputManager] Blad: Nie mozna utworzyc pliku szczegolowego: " 
                      << config_.summary_file_path << std::endl;
            return false;
        }
        detailedFile_ << "Width,Height,Grid_Type,Neighbors,Probability_p,Round_ID,Success,Spread_Time,Burned_Trees\n";

        // 2. Otwarcie pliku z zagregowaną krzywą perkolacji
        aggregatedFile_.open(config_.aggregated_file_path, std::ios::out | std::ios::trunc);
        if (!aggregatedFile_.is_open()) {
            std::cerr << "[OutputManager] Blad: Nie mozna utworzyc pliku zagregowanego: " 
                      << config_.aggregated_file_path << std::endl;
            return false;
        }
        aggregatedFile_ << "Width,Height,Grid_Type,Neighbors,Probability_p,Rounds,Percolation_Probability,Std_Error,"
                        << "Avg_Spread_Time,Avg_Spread_Time_Succ,Avg_Spread_Time_Fail,"
                        << "Avg_Burned_Trees,Avg_Burned_Fraction\n";

        // 3. Zapis kopii konfiguracji do katalogu uruchomienia
        std::ofstream configSnapshot(runDir / "config_used.txt");
        if (configSnapshot.is_open()) {
            config_.print(configSnapshot);
        }

        // 4. Aktualizacja latest_run.txt i symlinka
        std::ofstream latestRunFile("latest_run.txt");
        if (latestRunFile.is_open()) {
            latestRunFile << config_.run_output_dir << "\n";
        }

        std::error_code ec;
        fs::remove("output_latest", ec);
        fs::create_directory_symlink(config_.run_output_dir, "output_latest", ec);

        return true;
    } catch (const std::exception& e) {
        std::cerr << "[OutputManager] Wyjatek podczas inicjalizacji katalogow: " 
                  << e.what() << std::endl;
        return false;
    }
}

void OutputManager::resetPointGridFlags() {
    savedFirstSuccessForPoint_ = false;
    savedFirstFailureForPoint_ = false;
}

void OutputManager::recordDetailedResult(int width, int height, double p, const SimulationResult& result) {
    if (detailedFile_.is_open()) {
        detailedFile_ << width << ","
                      << height << ","
                      << gridTypeToShortName(config_.grid_type) << ","
                      << gridTypeToNeighbors(config_.grid_type) << ","
                      << std::fixed << std::setprecision(4) << p << ","
                      << result.round_id << ","
                      << (result.success ? 1 : 0) << ","
                      << result.spread_time << ","
                      << result.burned_trees << "\n";
    }
}

void OutputManager::recordAggregatedResult(const AggregatedResult& agg) {
    if (aggregatedFile_.is_open()) {
        aggregatedFile_ << agg.width << ","
                        << agg.height << ","
                        << gridTypeToShortName(config_.grid_type) << ","
                        << gridTypeToNeighbors(config_.grid_type) << ","
                        << std::fixed << std::setprecision(4) << agg.p << ","
                        << agg.total_rounds << ","
                        << std::setprecision(5) << agg.percolation_probability << ","
                        << std::setprecision(5) << agg.std_error << ","
                        << std::setprecision(2) << agg.avg_spread_time << ","
                        << std::setprecision(2) << agg.avg_spread_time_succ << ","
                        << std::setprecision(2) << agg.avg_spread_time_fail << ","
                        << std::setprecision(1) << agg.avg_burned_trees << ","
                        << std::setprecision(4) << agg.avg_burned_fraction << "\n";
        aggregatedFile_.flush();
    }
}

bool OutputManager::maybeSaveGrid(int width, int height, double p, const SimulationResult& result, const Grid& grid) {
    bool shouldSave = false;

    if (config_.save_all_grids) {
        shouldSave = true;
    } else {
        if (config_.save_first_success && result.success && !savedFirstSuccessForPoint_) {
            shouldSave = true;
            savedFirstSuccessForPoint_ = true;
        }
        if (config_.save_first_failure && !result.success && !savedFirstFailureForPoint_) {
            shouldSave = true;
            savedFirstFailureForPoint_ = true;
        }
        if (config_.save_grid_interval > 0 && (result.round_id % config_.save_grid_interval == 0)) {
            shouldSave = true;
        }
    }

    if (shouldSave) {
        return saveGrid(width, height, p, result.round_id, result, grid);
    }

    return false;
}

bool OutputManager::saveGrid(int width, int height, double p, int round_id, const SimulationResult& result, const Grid& grid) {
    try {
        fs::path dir(config_.grid_output_dir);

        std::ostringstream filename;
        filename << "grid_W" << width << "_H" << height 
                 << "_p" << std::fixed << std::setprecision(4) << p 
                 << "_round_" << round_id << ".txt";

        fs::path filePath = dir / filename.str();

        std::ofstream outFile(filePath);
        if (!outFile.is_open()) {
            std::cerr << "[OutputManager] Blad podczas otwierania pliku zrzutu siatki: " 
                      << filePath << std::endl;
            return false;
        }

        // Metadane w nagłówku
        outFile << "# Round_ID: " << round_id << "\n";
        outFile << "# Success: " << (result.success ? 1 : 0) << "\n";
        outFile << "# Spread_Time: " << result.spread_time << "\n";
        outFile << "# Percolation_Time: " << result.percolation_time << "\n";
        outFile << "# Burned_Trees: " << result.burned_trees << "\n";
        outFile << "# Total_Trees: " << result.total_trees << "\n";
        outFile << "# Width: " << width << "\n";
        outFile << "# Height: " << height << "\n";
        outFile << "# Probability_p: " << std::fixed << std::setprecision(4) << p << "\n";
        outFile << "# Grid_Type: " << gridTypeToShortName(grid.getGridType()) << "\n";
        outFile << "# Neighbors: " << gridTypeToNeighbors(grid.getGridType()) << "\n";

        // Zapis stanu komórek
        const int h = grid.getHeight();
        const int w = grid.getWidth();

        for (int r = 0; r < h; ++r) {
            for (int c = 0; c < w; ++c) {
                outFile << grid.getCell(r, c) << (c + 1 < w ? " " : "\n");
            }
        }

        totalSavedGrids_++;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[OutputManager] Wyjatek podczas zapisu siatki: " << e.what() << std::endl;
        return false;
    }
}

void OutputManager::close() {
    if (detailedFile_.is_open()) {
        detailedFile_.flush();
        detailedFile_.close();
    }
    if (aggregatedFile_.is_open()) {
        aggregatedFile_.flush();
        aggregatedFile_.close();
    }
}
