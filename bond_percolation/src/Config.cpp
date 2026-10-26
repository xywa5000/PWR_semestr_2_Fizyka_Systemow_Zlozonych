#include "Config.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <cmath>
#include <filesystem>

namespace fs = std::filesystem;

Config::Config() {
    initializeRunPaths();
}

std::string Config::generateTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t now_c = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
#if defined(_WIN32)
    localtime_s(&tm_buf, &now_c);
#else
    localtime_r(&now_c, &tm_buf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%d_%H-%M-%S");
    return oss.str();
}

void Config::initializeRunPaths() {
    if (run_timestamp.empty()) {
        run_timestamp = generateTimestamp();
    }

    if (use_timestamp_dir) {
        run_output_dir = output_base_dir + "_" + run_timestamp;
    } else {
        run_output_dir = output_base_dir;
    }

    summary_file_path = run_output_dir + "/" + detailed_summary_filename;
    aggregated_file_path = run_output_dir + "/" + aggregated_summary_filename;
    grid_output_dir = run_output_dir + "/" + grid_subfolder;
}

std::string Config::trim(const std::string& str) {
    size_t start = 0;
    while (start < str.size() && std::isspace(static_cast<unsigned char>(str[start]))) {
        start++;
    }
    if (start == str.size()) {
        return "";
    }
    size_t end = str.size() - 1;
    while (end > start && std::isspace(static_cast<unsigned char>(str[end]))) {
        end--;
    }
    return str.substr(start, end - start + 1);
}

bool Config::parseBool(const std::string& str) {
    std::string s = str;
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return std::tolower(c);
    });
    return (s == "true" || s == "1" || s == "yes" || s == "y" || s == "tak" || s == "t");
}

std::vector<double> Config::parseDoubleRange(const std::string& str) {
    std::vector<double> result;
    std::string s = trim(str);
    if (s.empty()) return result;

    std::vector<std::string> tokens;
    std::stringstream ss(s);
    std::string token;
    while (std::getline(ss, token, ':')) {
        std::string t = trim(token);
        if (!t.empty()) {
            tokens.push_back(t);
        }
    }

    if (tokens.size() == 1) {
        result.push_back(std::stod(tokens[0]));
        return result;
    }

    if (tokens.size() == 2) {
        double start = std::stod(tokens[0]);
        double stop = std::stod(tokens[1]);
        double step = (stop >= start) ? 0.05 : -0.05;
        int count = static_cast<int>(std::round(std::abs(stop - start) / std::abs(step))) + 1;
        for (int i = 0; i < count; ++i) {
            double v = start + i * step;
            if ((step > 0 && v > stop + 1e-9) || (step < 0 && v < stop - 1e-9)) break;
            v = std::round(v * 1e6) / 1e6;
            result.push_back(v);
        }
        return result;
    }

    if (tokens.size() >= 3) {
        double t1 = std::stod(tokens[0]);
        double t2 = std::stod(tokens[1]);
        double t3 = std::stod(tokens[2]);

        double start = t1;
        double stop = t2;
        double step = t3;

        // Jesli podano start : krok : stop (np. 0.35 : 0.05 : 0.65)
        if (t3 > t2 && t2 > 0.0 && t2 < (t3 - t1)) {
            start = t1;
            step = t2;
            stop = t3;
        }

        if (step <= 0.0 || start > stop) {
            result.push_back(start);
            return result;
        }

        int count = static_cast<int>(std::round((stop - start) / step)) + 1;
        for (int i = 0; i < count; ++i) {
            double v = start + i * step;
            if (v > stop + 1e-9) break;
            v = std::round(v * 1e6) / 1e6;
            result.push_back(v);
        }
        return result;
    }

    return result;
}

std::vector<int> Config::parseIntRange(const std::string& str) {
    std::vector<int> result;
    std::string s = trim(str);
    if (s.empty()) return result;

    std::vector<std::string> tokens;
    std::stringstream ss(s);
    std::string token;
    while (std::getline(ss, token, ':')) {
        std::string t = trim(token);
        if (!t.empty()) {
            tokens.push_back(t);
        }
    }

    if (tokens.size() == 1) {
        result.push_back(std::stoi(tokens[0]));
        return result;
    }

    if (tokens.size() == 2) {
        int start = std::stoi(tokens[0]);
        int stop = std::stoi(tokens[1]);
        int step = (stop >= start) ? 1 : -1;
        for (int v = start; (step > 0 ? v <= stop : v >= stop); v += step) {
            result.push_back(v);
        }
        return result;
    }

    if (tokens.size() >= 3) {
        int t1 = std::stoi(tokens[0]);
        int t2 = std::stoi(tokens[1]);
        int t3 = std::stoi(tokens[2]);

        int start = t1;
        int stop = t2;
        int step = t3;

        // Jesli podano start : krok : stop
        if (t3 > t2 && t2 > 0 && t2 < (t3 - t1)) {
            start = t1;
            step = t2;
            stop = t3;
        }

        if (step <= 0 || start > stop) {
            result.push_back(start);
            return result;
        }

        for (int v = start; v <= stop; v += step) {
            result.push_back(v);
        }
        return result;
    }

    return result;
}

bool Config::loadFromFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[Config] Blad: Nie udalo sie otworzyc pliku konfiguracyjnego: " << filepath << std::endl;
        return false;
    }

    std::string line;
    int lineNumber = 0;
    bool explicitSize = false;

    while (std::getline(file, line)) {
        lineNumber++;

        size_t commentPos = line.find_first_of("#;");
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
        }

        line = trim(line);
        if (line.empty()) {
            continue;
        }

        size_t eqPos = line.find('=');
        if (eqPos == std::string::npos) {
            std::cerr << "[Config] Ostrzezenie: Ignorowanie niepoprawnej linii " << lineNumber 
                      << " (brak znaku '='): \"" << line << "\"" << std::endl;
            continue;
        }

        std::string key = trim(line.substr(0, eqPos));
        std::string val = trim(line.substr(eqPos + 1));

        try {
            if (key == "grid_type" || key == "grid" || key == "lattice" || key == "lattice_type" || 
                key == "neighbors" || key == "neighborhood" || key == "coordination_number") {
                grid_type_str = val;
                std::string lowerVal = val;
                std::transform(lowerVal.begin(), lowerVal.end(), lowerVal.begin(), [](unsigned char c) {
                    return std::tolower(c);
                });
                if (lowerVal == "3" || lowerVal == "honeycomb" || lowerVal == "hexagonal" || lowerVal == "hex") {
                    grid_type = GridType::HONEYCOMB;
                } else if (lowerVal == "4" || lowerVal == "square" || lowerVal == "von_neumann" || lowerVal == "neumann") {
                    grid_type = GridType::SQUARE;
                } else if (lowerVal == "6" || lowerVal == "triangular" || lowerVal == "triangle" || lowerVal == "tri") {
                    grid_type = GridType::TRIANGULAR;
                } else if (lowerVal == "8" || lowerVal == "moore" || lowerVal == "8_neighbors" || lowerVal == "eight") {
                    grid_type = GridType::MOORE;
                } else {
                    std::cerr << "[Config] Ostrzezenie: Nieznany typ siatki: \"" << val 
                              << "\", przyjmuje domyslna siatke kwadratowa (4 sasiadow).\n";
                    grid_type = GridType::SQUARE;
                }
            } else if (key == "grid_size" || key == "size" || key == "L") {
                width_str = val;
                height_str = val;
                width_values = parseIntRange(val);
                height_values = width_values;
                square_grid = true;
                explicitSize = true;
            } else if (key == "width") {
                width_str = val;
                width_values = parseIntRange(val);
            } else if (key == "height") {
                height_str = val;
                height_values = parseIntRange(val);
            } else if (key == "square_grid") {
                square_grid = parseBool(val);
            } else if (key == "probability_p" || key == "p") {
                probability_p_str = val;
                p_values = parseDoubleRange(val);
            } else if (key == "num_rounds" || key == "rounds") {
                num_rounds = std::stoi(val);
            } else if (key == "output_base_dir" || key == "output_dir") {
                output_base_dir = val;
            } else if (key == "use_timestamp_dir") {
                use_timestamp_dir = parseBool(val);
            } else if (key == "summary_filename") {
                detailed_summary_filename = val;
            } else if (key == "aggregated_filename") {
                aggregated_summary_filename = val;
            } else if (key == "grid_subfolder") {
                grid_subfolder = val;
            } else if (key == "save_all_grids") {
                save_all_grids = parseBool(val);
            } else if (key == "save_first_success") {
                save_first_success = parseBool(val);
            } else if (key == "save_first_failure") {
                save_first_failure = parseBool(val);
            } else if (key == "save_grid_interval") {
                save_grid_interval = std::stoi(val);
            } else if (key == "random_seed" || key == "seed") {
                random_seed = static_cast<unsigned int>(std::stoul(val));
            } else {
                std::cerr << "[Config] Ostrzezenie: Nieznana opcja: \"" << key << "\"" << std::endl;
            }
        } catch (const std::exception& e) {
            std::cerr << "[Config] Blad parsowania wartosci dla klucza '" << key 
                      << "' w linii " << lineNumber << ": " << e.what() << std::endl;
            return false;
        }
    }

    if (!explicitSize && square_grid && width_values.size() == height_values.size()) {
        // Zgodnosc rozmiarow przy square_grid
    }

    initializeRunPaths();
    return true;
}

std::vector<ExperimentPoint> Config::generateExperimentPoints() const {
    std::vector<ExperimentPoint> points;
    int pointId = 1;

    if (square_grid && width_values.size() == height_values.size()) {
        for (size_t i = 0; i < width_values.size(); ++i) {
            int w = width_values[i];
            int h = height_values[i];
            for (double p : p_values) {
                points.push_back({pointId++, w, h, p});
            }
        }
    } else {
        for (int w : width_values) {
            for (int h : height_values) {
                for (double p : p_values) {
                    points.push_back({pointId++, w, h, p});
                }
            }
        }
    }

    return points;
}

bool Config::isSweep() const {
    return (p_values.size() > 1 || width_values.size() > 1 || height_values.size() > 1);
}

bool Config::validate(std::string& errorMessage) const {
    if (width_values.empty()) {
        errorMessage = "Brak poprawnych wartosci dla szerokosci (width).";
        return false;
    }
    for (int w : width_values) {
        if (w <= 0) {
            errorMessage = "Szerokosc (width) musi byc wieksza niz 0.";
            return false;
        }
    }

    if (height_values.empty()) {
        errorMessage = "Brak poprawnych wartosci dla wysokosci (height).";
        return false;
    }
    for (int h : height_values) {
        if (h <= 0) {
            errorMessage = "Wysokosc (height) musi byc wieksza niz 0.";
            return false;
        }
    }

    if (p_values.empty()) {
        errorMessage = "Brak poprawnych wartosci dla prawdopodobienstwa (probability_p).";
        return false;
    }
    for (double p : p_values) {
        if (p < 0.0 || p > 1.0) {
            errorMessage = "Prawdopodobienstwo p musi byc w przedziale [0.0, 1.0].";
            return false;
        }
    }

    if (num_rounds <= 0) {
        errorMessage = "Liczba rund na punkt (num_rounds) musi byc wieksza niz 0.";
        return false;
    }

    return true;
}

bool Config::validate() const {
    std::string err;
    if (!validate(err)) {
        std::cerr << "[Config] Blad: " << err << std::endl;
        return false;
    }
    return true;
}

void Config::print(std::ostream& os) const {
    auto points = generateExperimentPoints();

    os << "====================================================\n";
    os << "      PARAMETRY SYMULACJI PERKOLACJI KRAWEDZIOWEJ   \n";
    os << "====================================================\n";
    os << " Typ siatki (grid_type)    : " << gridTypeToString(grid_type) 
       << " [z = " << gridTypeToNeighbors(grid_type) << " sasiadow]\n";
    os << " Teoretyczny prog pc (bond): " << std::fixed << std::setprecision(6) << getTheoreticalBondPc(grid_type) << "\n";
    os << " Zakres szerokosci (W)     : " << width_str 
       << " -> [" << width_values.size() << " wartosci]\n";
    os << " Zakres wysokosci (H)      : " << height_str 
       << " -> [" << height_values.size() << " wartosci]\n";
    os << " Zakres p (probability_p)  : " << probability_p_str 
       << " -> [" << p_values.size() << " wartosci]\n";
    os << " Tryb siatki kwadratowej   : " << (square_grid ? "TAK (W = H)" : "NIE") << "\n";
    os << " Liczba punktow pomiaru    : " << points.size() << "\n";
    os << " Liczba rund na punkt      : " << num_rounds << "\n";
    os << " Laczna liczba symulacji   : " << (points.size() * num_rounds) << "\n";
    os << " Ziarno RNG (random_seed)  : " << (random_seed == 0 ? "losowe (hardware/dev)" : std::to_string(random_seed)) << "\n";
    os << " Katalog uruchomienia (Run): " << run_output_dir << "\n";
    os << " Plik szczegolowy (CSV)    : " << summary_file_path << "\n";
    os << " Plik z krzywymi (CSV)     : " << aggregated_file_path << "\n";
    os << " Katalog zrzutow siatek    : " << grid_output_dir << "\n";
    os << " Zapis z timestampem       : " << (use_timestamp_dir ? "TAK" : "NIE") << "\n";
    os << " Zapis siatek (1. sukces)  : " << (save_first_success ? "TAK" : "NIE") << "\n";
    os << " Zapis siatek (1. porazka) : " << (save_first_failure ? "TAK" : "NIE") << "\n";
    os << " Interwal zapisu siatek    : " << (save_grid_interval > 0 ? ("co " + std::to_string(save_grid_interval) + " rund") : "wylaczony") << "\n";
    os << "====================================================\n";
}

bool Config::setupOutputDirectories() {
    try {
        fs::path runDir(run_output_dir);
        if (!runDir.empty()) {
            fs::create_directories(runDir);
        }
        fs::path gridDir(grid_output_dir);
        if (!gridDir.empty()) {
            fs::create_directories(gridDir);
        }
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[Config] Blad tworzenia katalogow: " << e.what() << std::endl;
        return false;
    }
}
