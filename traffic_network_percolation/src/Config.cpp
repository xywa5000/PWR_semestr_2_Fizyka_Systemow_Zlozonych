#include "Config.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace fs = std::filesystem;

namespace {

std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string toLower(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

bool parseBool(const std::string& val) {
    std::string v = toLower(trim(val));
    return (v == "1" || v == "true" || v == "yes" || v == "tak");
}

bool parseVmaxMode(const std::string& val, VmaxMode& outMode) {
    std::string v = toLower(trim(val));
    if (v == "percentile95" || v == "p95" || v == "article" || v == "95") {
        outMode = VmaxMode::PERCENTILE_95;
        return true;
    }
    if (v == "speed_limit" || v == "limit" || v == "json") {
        outMode = VmaxMode::SPEED_LIMIT;
        return true;
    }
    return false;
}

std::string getCurrentTimestampString() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm tm_now{};
#ifdef _WIN32
    localtime_s(&tm_now, &now_c);
#else
    localtime_r(&now_c, &tm_now);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_now, "%Y-%m-%d_%H-%M-%S");
    return oss.str();
}

} // namespace

bool Config::loadFromFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }

    std::string line;
    int lineNum = 0;
    while (std::getline(file, line)) {
        ++lineNum;
        size_t hashPos = line.find('#');
        if (hashPos != std::string::npos) {
            line = line.substr(0, hashPos);
        }
        line = trim(line);
        if (line.empty()) {
            continue;
        }

        size_t eqPos = line.find('=');
        if (eqPos == std::string::npos) {
            std::cerr << "[OSTRZEZENIE] Pominieto niepoprawna linie " << lineNum
                      << " w pliku konfiguracji: " << line << "\n";
            continue;
        }

        std::string key = toLower(trim(line.substr(0, eqPos)));
        std::string val = trim(line.substr(eqPos + 1));

        if (key == "network_json_path") {
            network_json_path = val;
        } else if (key == "metrics_csv_path") {
            metrics_csv_path = val;
        } else if (key == "vmax_mode") {
            if (!parseVmaxMode(val, vmax_mode)) {
                std::cerr << "[OSTRZEZENIE] Nieznany vmax_mode: " << val << "\n";
            }
        } else if (key == "dq") {
            dq = std::stod(val);
        } else if (key == "exclude_connectors") {
            exclude_connectors = parseBool(val);
        } else if (key == "clamp_r_to_one") {
            clamp_r_to_one = parseBool(val);
        } else if (key == "jam_density_threshold") {
            jam_density_threshold = std::stod(val);
        } else if (key == "vehicle_length_m") {
            vehicle_length_m = std::stod(val);
        } else if (key == "bottleneck_min_ratio") {
            bottleneck_min_ratio = std::stod(val);
        } else if (key == "max_timestamps") {
            max_timestamps = std::stoi(val);
        } else if (key == "output_base_dir") {
            output_base_dir = val;
        } else if (key == "use_timestamp_dir") {
            use_timestamp_dir = parseBool(val);
        } else if (key == "save_phase_transitions") {
            save_phase_transitions = parseBool(val);
        }
    }
    return true;
}

bool Config::parseCommandLine(int argc, char* argv[], std::string& configPathOut, bool& showHelpOut) {
    showHelpOut = false;
    bool configLoaded = false;

    // Pierwszy przebieg: znajdz ewentualny --config lub argument pozycyjny i wczytaj plik
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            showHelpOut = true;
            return true;
        } else if ((arg == "-c" || arg == "--config") && i + 1 < argc) {
            configPathOut = argv[++i];
        } else if (!arg.empty() && arg[0] != '-') {
            configPathOut = arg;
        }
    }

    if (fs::exists(configPathOut)) {
        configLoaded = loadFromFile(configPathOut);
    } else {
        // Jesli nie ma domyslnego config.txt, kontynuuj na ustawieniach domyslnych lub z CLI
        configLoaded = true;
    }

    if (!configLoaded) {
        return false;
    }

    // Drugi przebieg: nadpisz wybrane parametry flagami CLI
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if ((arg == "-c" || arg == "--config") && i + 1 < argc) {
            ++i;
        } else if (arg == "--vmax-mode" && i + 1 < argc) {
            std::string modeStr = argv[++i];
            if (!parseVmaxMode(modeStr, vmax_mode)) {
                std::cerr << "[BLAD] Nieznana wartosc --vmax-mode: " << modeStr
                          << " (dozwolone: percentile95 | speed_limit)\n";
                return false;
            }
        } else if (arg == "--dq" && i + 1 < argc) {
            dq = std::stod(argv[++i]);
        } else if (arg == "--max-timestamps" && i + 1 < argc) {
            max_timestamps = std::stoi(argv[++i]);
        } else if (arg == "--include-connectors") {
            exclude_connectors = false;
        } else if (arg == "--exclude-connectors") {
            exclude_connectors = true;
        } else if (arg == "--no-clamp") {
            clamp_r_to_one = false;
        } else if (arg == "--no-phase-curves") {
            save_phase_transitions = false;
        } else if (arg == "--output-dir" && i + 1 < argc) {
            output_base_dir = argv[++i];
        } else if (arg == "--no-timestamp-dir") {
            use_timestamp_dir = false;
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "[BLAD] Nieznana opcja: " << arg << "\n";
            return false;
        }
    }

    return true;
}

void Config::initializeRunPaths() {
    run_timestamp = getCurrentTimestampString();
    std::string modeTag = vmaxModeToString(vmax_mode);

    if (use_timestamp_dir) {
        run_output_dir = output_base_dir + "/" + modeTag + "_" + run_timestamp;
    } else {
        run_output_dir = output_base_dir;
    }

    qc_timeseries_path     = run_output_dir + "/" + qc_timeseries_filename;
    phase_transitions_path = run_output_dir + "/" + phase_transitions_filename;
    bottlenecks_path       = run_output_dir + "/" + bottlenecks_filename;
    bottleneck_summary_path = run_output_dir + "/" + bottleneck_summary_filename;
    edge_vmax_path         = run_output_dir + "/" + edge_vmax_filename;
}

bool Config::validate(std::string& errorMsg) const {
    if (!fs::exists(network_json_path)) {
        errorMsg = "Brak pliku sieci JSON: " + network_json_path;
        return false;
    }
    if (!fs::exists(metrics_csv_path)) {
        errorMsg = "Brak pliku metryk CSV: " + metrics_csv_path;
        return false;
    }
    if (dq <= 0.0 || dq > 0.5) {
        errorMsg = "Krok dq musi nalezec do przedzialu (0.0, 0.5].";
        return false;
    }
    if (vehicle_length_m <= 0.0) {
        errorMsg = "Dlugosc pojazdu vehicle_length_m musi byc dodatnia.";
        return false;
    }
    if (jam_density_threshold < 0.0 || jam_density_threshold > 1.0) {
        errorMsg = "jam_density_threshold musi nalezec do [0.0, 1.0].";
        return false;
    }
    if (bottleneck_min_ratio <= 0.0 || bottleneck_min_ratio > 1.0) {
        errorMsg = "bottleneck_min_ratio musi nalezec do (0.0, 1.0].";
        return false;
    }
    return true;
}

void Config::print(std::ostream& os) const {
    os << "=== KONFIGURACJA SYMULACJI (TRAFFIC PERCOLATION) ===\n";
    os << "  Plik sieci JSON       : " << network_json_path << "\n";
    os << "  Plik metryk CSV       : " << metrics_csv_path << "\n";
    os << "  Tryb v_max            : " << vmaxModeToString(vmax_mode) << "\n";
    os << "  Krok progowy dq       : " << dq << "\n";
    os << "  Wyklucz 'connector'   : " << (exclude_connectors ? "TAK" : "NIE") << "\n";
    os << "  Przycinaj r_ij <= 1.0 : " << (clamp_r_to_one ? "TAK" : "NIE") << "\n";
    os << "  Prog zatoru (exits=0) : " << jam_density_threshold << "\n";
    os << "  Min. udzial SGCC (BN) : " << bottleneck_min_ratio << "\n";
    os << "  Limit timestampow     : " << (max_timestamps < 0 ? "wszystkie" : std::to_string(max_timestamps)) << "\n";
    os << "  Katalog wyjsciowy     : " << run_output_dir << "\n";
    os << "====================================================\n";
}
