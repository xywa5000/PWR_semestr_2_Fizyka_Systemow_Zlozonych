#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <vector>
#include <iostream>

/**
 * @file Config.h
 * @brief Modul zarzadzania konfiguracja symulacji perkolacji krawedziowej (Bond Percolation).
 */

/**
 * @brief Pojedynczy punkt w przestrzeni parametrow (kombinacja W, H, p).
 */
struct ExperimentPoint {
    int point_id = 1;      ///< Identyfikator punktu pomiarowego
    int width = 100;       ///< Szerokosc siatki w wezlach
    int height = 100;      ///< Wysokosc siatki w wezlach
    double p = 0.50;       ///< Prawdopodobienstwo otwarcia wiazania (prog krytyczny pc = 0.5)
};

/**
 * @brief Klasa przechowujaca i parsujaca konfiguracje symulacji.
 * Obsluguje pliki tekstowe klucz-wartosc oraz sweepy parametrow (start : stop : krok).
 */
class Config {
public:
    Config();

    // Reprezentacja lancuchowa parametrow
    std::string width_str = "100";
    std::string height_str = "100";
    std::string probability_p_str = "0.35 : 0.65 : 0.05";

    // Wygenerowane listy wartosci
    std::vector<int> width_values = {100};
    std::vector<int> height_values = {100};
    std::vector<double> p_values = {0.50};

    bool square_grid = false;
    int num_rounds = 500;

    // Sciezki i zarzadzanie katalogami wyjsciowymi
    std::string output_base_dir = "output";
    bool use_timestamp_dir = true;
    std::string run_timestamp = "";
    std::string run_output_dir = "";
    std::string detailed_summary_filename = "summary.csv";
    std::string aggregated_summary_filename = "percolation_summary.csv";
    std::string grid_subfolder = "grids";

    std::string summary_file_path = "";
    std::string aggregated_file_path = "";
    std::string grid_output_dir = "";

    // Flagi sterujace zrzutami sieci
    bool save_all_grids = false;
    bool save_first_success = true;
    bool save_first_failure = true;
    int save_grid_interval = 0;

    // Ziarno losowosci (0 = losowe z urzadzenia losowego)
    unsigned int random_seed = 0;

    /**
     * @brief Inicjalizuje sciezki wyjsciowe dla biezacego uruchomienia.
     */
    void initializeRunPaths();

    /**
     * @brief Wczytuje konfiguracje z podanego pliku INI/txt.
     */
    bool loadFromFile(const std::string& filename);

    /**
     * @brief Waliduje poprawnosc parametrow ze szczegolowym komunikatem bledu.
     */
    bool validate(std::string& errorMessage) const;

    /**
     * @brief Prosta walidacja zwracajaca true/false.
     */
    bool validate() const;

    /**
     * @brief Sprawdza czy konfiguracja definiuje serie pomiarowa (sweep).
     */
    bool isSweep() const;

    /**
     * @brief Generuje kartezjanski zbior wszystkich punktow pomiarowych (sweep).
     */
    std::vector<ExperimentPoint> generateExperimentPoints() const;

    /**
     * @brief Wyswietla podsumowanie konfiguracji w konsoli.
     */
    void print(std::ostream& os = std::cout) const;

    /**
     * @brief Tworzy katalogi wyjsciowe oraz zapisuje plik config_used.txt.
     */
    bool setupOutputDirectories();

    // Funkcje pomocnicze
    static std::string generateTimestamp();
    static std::string trim(const std::string& str);
    static bool parseBool(const std::string& str);
    static std::vector<double> parseDoubleRange(const std::string& str);
    static std::vector<int> parseIntRange(const std::string& str);
};

#endif // CONFIG_H
