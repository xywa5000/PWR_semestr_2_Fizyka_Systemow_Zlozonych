#include "Config.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iomanip>
#include <chrono>
#include <ctime>
#include <filesystem>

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

    summary_file_path = run_output_dir + "/" + summary_filename;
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

bool Config::loadFromFile(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[Config] Blad: Nie udalo sie otworzyc pliku konfiguracyjnego: " << filepath << std::endl;
        return false;
    }

    std::string line;
    int lineNumber = 0;
    bool explicitSummaryPath = false;
    bool explicitGridDir = false;

    while (std::getline(file, line)) {
        lineNumber++;

        // Usuwanie komentarzy (znak # lub ;)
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
            if (key == "width") {
                width = std::stoi(val);
            } else if (key == "height") {
                height = std::stoi(val);
            } else if (key == "probability_p" || key == "p") {
                probability_p = std::stod(val);
            } else if (key == "num_rounds" || key == "rounds") {
                num_rounds = std::stoi(val);
            } else if (key == "output_base_dir" || key == "output_dir") {
                output_base_dir = val;
            } else if (key == "use_timestamp_dir") {
                use_timestamp_dir = parseBool(val);
            } else if (key == "summary_filename") {
                summary_filename = val;
            } else if (key == "grid_subfolder") {
                grid_subfolder = val;
            } else if (key == "summary_file_path" || key == "summary_file") {
                explicitSummaryPath = true;
                std::filesystem::path p(val);
                if (p.has_parent_path()) {
                    output_base_dir = p.parent_path().string();
                }
                summary_filename = p.filename().string();
                summary_file_path = val;
            } else if (key == "grid_output_dir" || key == "grid_dir") {
                explicitGridDir = true;
                std::filesystem::path p(val);
                if (p.has_filename()) {
                    grid_subfolder = p.filename().string();
                }
                grid_output_dir = val;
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

    // Jeśli włączone są katalogi ze znacznikiem czasu (domyślnie),
    // wyznaczamy właściwe ścieżki w folderze output_<data>
    initializeRunPaths();

    if (!use_timestamp_dir) {
        if (explicitSummaryPath) {
            // Zachowaj dokladna sciezke podana bezposrednio w pliku
        }
        if (explicitGridDir) {
            // Zachowaj dokladna sciezke podana bezposrednio w pliku
        }
    }

    return true;
}

bool Config::validate(std::string& errorMessage) const {
    if (width <= 0) {
        errorMessage = "Szerokosc siatki (width) musi byc wieksza niz 0.";
        return false;
    }
    if (height <= 0) {
        errorMessage = "Wysokosc siatki (height) musi byc wieksza niz 0.";
        return false;
    }
    if (probability_p < 0.0 || probability_p > 1.0) {
        errorMessage = "Prawdopodobienstwo zajecia (probability_p) musi byc w przedziale [0.0, 1.0].";
        return false;
    }
    if (num_rounds <= 0) {
        errorMessage = "Liczba rund (num_rounds) musi byc wieksza niz 0.";
        return false;
    }
    if (summary_file_path.empty()) {
        errorMessage = "Sciezka do pliku podsumowujacego (summary_file_path) nie moze byc pusta.";
        return false;
    }
    if (grid_output_dir.empty()) {
        errorMessage = "Katalog zapisu siatek (grid_output_dir) nie moze byc pusty.";
        return false;
    }
    if (save_grid_interval < 0) {
        errorMessage = "Interwal zapisu siatek (save_grid_interval) nie moze byc ujemny.";
        return false;
    }
    return true;
}

void Config::print(std::ostream& os) const {
    os << "====================================================\n";
    os << "           PARAMETRY SYMULACJI MONTE CARLO          \n";
    os << "====================================================\n";
    os << " Wymiary siatki (W x H)    : " << width << " x " << height << "\n";
    os << " Prawdopodobienstwo (p)    : " << std::fixed << std::setprecision(4) << probability_p << "\n";
    os << " Liczba rund Monte Carlo   : " << num_rounds << "\n";
    os << " Ziarno RNG (random_seed)  : " << (random_seed == 0 ? "losowe (hardware/dev)" : std::to_string(random_seed)) << "\n";
    os << " Katalog uruchomienia (Run): " << run_output_dir << "\n";
    os << " Plik podsumowania (CSV)   : " << summary_file_path << "\n";
    os << " Katalog zrzutow siatek    : " << grid_output_dir << "\n";
    os << " Zapis z timestampem       : " << (use_timestamp_dir ? "TAK" : "NIE") << "\n";
    os << " Zapis wszystkich siatek   : " << (save_all_grids ? "TAK" : "NIE") << "\n";
    os << " Zapis 1. sukcesu          : " << (save_first_success ? "TAK" : "NIE") << "\n";
    os << " Zapis 1. porazki          : " << (save_first_failure ? "TAK" : "NIE") << "\n";
    os << " Interwal zapisu siatek    : " << (save_grid_interval > 0 ? ("co " + std::to_string(save_grid_interval) + " rund") : "wylaczony") << "\n";
    os << "====================================================\n";
}
