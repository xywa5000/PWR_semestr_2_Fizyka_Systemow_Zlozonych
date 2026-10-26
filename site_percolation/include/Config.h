#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <vector>
#include <iostream>

/**
 * @brief Typ siatki (liczba sąsiadów dla węzła wewnętrznego).
 */
enum class GridType {
    HONEYCOMB  = 3,   ///< Siatka heksagonalna / plaster miodu (3 sąsiadów)
    SQUARE     = 4,   ///< Siatka kwadratowa / von Neumann (4 sąsiadów, domyślnie)
    TRIANGULAR = 6,   ///< Siatka trójkątna (6 sąsiadów)
    MOORE      = 8    ///< Siatka kwadratowa z sąsiedztwem Moore'a (8 sąsiadów)
};

inline std::string gridTypeToString(GridType t) {
    switch (t) {
        case GridType::HONEYCOMB:  return "honeycomb (3 sąsiadów)";
        case GridType::SQUARE:     return "square (4 sąsiadów)";
        case GridType::TRIANGULAR: return "triangular (6 sąsiadów)";
        case GridType::MOORE:      return "moore (8 sąsiadów)";
        default:                   return "unknown";
    }
}

inline std::string gridTypeToShortName(GridType t) {
    switch (t) {
        case GridType::HONEYCOMB:  return "honeycomb";
        case GridType::SQUARE:     return "square";
        case GridType::TRIANGULAR: return "triangular";
        case GridType::MOORE:      return "moore";
        default:                   return "square";
    }
}

inline int gridTypeToNeighbors(GridType t) {
    return static_cast<int>(t);
}

inline double getTheoreticalSitePc(GridType t) {
    switch (t) {
        case GridType::HONEYCOMB:  return 0.6962;
        case GridType::SQUARE:     return 0.592746;
        case GridType::TRIANGULAR: return 0.500000;
        case GridType::MOORE:      return 0.407253;
        default:                   return 0.592746;
    }
}

/**
 * @brief Pojedynczy punkt w przestrzeni parametrów (kombinacja W, H, p).
 */
struct ExperimentPoint {
    int point_id = 1;      ///< Identyfikator punktu pomiarowego
    int width = 100;       ///< Szerokość siatki
    int height = 100;      ///< Wysokość siatki
    double p = 0.5927;     ///< Prawdopodobieństwo zajęcia komórki
};

/**
 * @brief Struktura i klasa zarządzająca konfiguracją symulacji Monte Carlo.
 * Obsługuje zarówno pojedyncze wartości, jak i zakresy parametrów (format: start : stop : krok).
 */
class Config {
public:
    // Typ siatki
    GridType grid_type = GridType::SQUARE;
    std::string grid_type_str = "4";

    // Reprezentacja łańcuchowa parametrów (wartość lub "start : stop : krok")
    std::string width_str = "100";
    std::string height_str = "100";
    std::string probability_p_str = "0.4 : 0.8 : 0.05";

    // Wygenerowane listy wartości dla każdego z parametrów
    std::vector<int> width_values = {100};
    std::vector<int> height_values = {100};
    std::vector<double> p_values = {0.5927};

    // Czy siatka ma być kwadratowa (gdy rozmiary zmieniają się współbieżnie W = H)
    bool square_grid = false;

    // Liczba powtórzeń Monte Carlo dla KAŻDEGO punktu pomiarowego
    int num_rounds = 500;

    // Zarządzanie katalogami i ścieżkami wyjściowymi
    std::string output_base_dir = "output";               // Bazowy przedrostek folderu wyjściowego
    bool use_timestamp_dir = true;                         // Czy tworzyć unikalny folder output_<data>
    std::string run_timestamp = "";                        // Znacznik czasu uruchomienia
    std::string run_output_dir = "";                       // Rzeczywisty folder bieżącego uruchomienia
    std::string detailed_summary_filename = "summary.csv"; // Szczegółowe wyniki wszystkich rund
    std::string aggregated_summary_filename = "percolation_summary.csv"; // Zagregowane punkty pomiarowe
    std::string grid_subfolder = "grids";                  // Podfolder na zrzuty siatek

    std::string summary_file_path = "";                    // Pełna ścieżka do summary.csv
    std::string aggregated_file_path = "";                 // Pełna ścieżka do percolation_summary.csv
    std::string grid_output_dir = "";                      // Pełna ścieżka do katalogu zrzutów siatek

    // Flagi sterujące zapisem siatek
    bool save_all_grids = false;       // Czy zapisywać siatki ze wszystkich rund
    bool save_first_success = true;    // Czy zapisać siatkę pierwszej udanej perkolacji w danym punkcie
    bool save_first_failure = true;    // Czy zapisać siatkę pierwszej nieudanej próby w danym punkcie
    int save_grid_interval = 0;        // Zapisuj co K-tą rundę (0 = wyłączone)

    // Generator liczb losowych
    unsigned int random_seed = 0;      // 0 = generowanie losowego ziarna sprzętowego

    /**
     * @brief Konstruktor domyślny.
     */
    Config();

    /**
     * @brief Wczytuje konfigurację z pliku tekstowego.
     */
    bool loadFromFile(const std::string& filepath);

    /**
     * @brief Inicjalizuje ścieżki wyjściowe (tworzy znacznik czasu i folder output_<data>).
     */
    void initializeRunPaths();

    /**
     * @brief Generuje listę wszystkich kombinacji punktów pomiarowych (W, H, p).
     */
    std::vector<ExperimentPoint> generateExperimentPoints() const;

    /**
     * @brief Zwraca true, jeśli zdefiniowano zakres (więcej niż 1 punkt pomiarowy).
     */
    bool isSweep() const;

    /**
     * @brief Sprawdza poprawność parametrów.
     */
    bool validate(std::string& errorMessage) const;

    /**
     * @brief Wyświetla aktualną konfigurację na strumieniu wyjściowym.
     */
    void print(std::ostream& os = std::cout) const;

    /**
     * @brief Generuje znacznik czasu w formacie YYYY-MM-DD_HH-MM-SS.
     */
    static std::string generateTimestamp();

    /**
     * @brief Parsuje ciąg znaków w formacie "start : stop : krok" lub "wartosc" na wektor liczb double.
     */
    static std::vector<double> parseDoubleRange(const std::string& str);

    /**
     * @brief Parsuje ciąg znaków w formacie "start : stop : krok" lub "wartosc" na wektor liczb int.
     */
    static std::vector<int> parseIntRange(const std::string& str);

private:
    static std::string trim(const std::string& str);
    static bool parseBool(const std::string& str);
};

#endif // CONFIG_H
