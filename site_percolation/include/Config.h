#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <iostream>

/**
 * @brief Struktura i klasa zarządzająca konfiguracją symulacji Monte Carlo.
 * Odpowiada za wczytanie, walidację oraz przechowywanie parametrów wejściowych.
 */
class Config {
public:
    // Wymiary siatki
    int width = 100;                // Szerokość siatki (liczba kolumn, n)
    int height = 100;              // Wysokość siatki (liczba wierszy, m)

    // Parametry perkolacji i Monte Carlo
    double probability_p = 0.5927; // Prawdopodobieństwo zajęcia węzła przez drzewo (p)
    int num_rounds = 1000;         // Liczba powtórzeń symulacji Monte Carlo

    // Zarządzanie katalogami i ścieżkami wyjściowymi
    std::string output_base_dir = "output";               // Bazowy przedrostek folderu wyjściowego (np. output)
    bool use_timestamp_dir = true;                         // Czy generować unikalny folder output_<data> dla każdego uruchomienia
    std::string run_timestamp = "";                        // Znacznik czasu bieżącego uruchomienia (np. 2026-10-13_21-15-30)
    std::string run_output_dir = "";                       // Rzeczywisty folder bieżącego uruchomienia (np. output_2026-10-13_21-15-30)
    std::string summary_filename = "summary.csv";          // Nazwa pliku podsumowującego
    std::string grid_subfolder = "grids";                  // Podfolder na zrzuty siatek

    std::string summary_file_path = "";                    // Pełna ścieżka do pliku podsumowującego
    std::string grid_output_dir = "";                      // Pełna ścieżka do katalogu zrzutów siatek

    // Flagi sterujące zapisem siatek
    bool save_all_grids = false;       // Czy zapisywać siatki ze wszystkich rund
    bool save_first_success = true;    // Czy zapisać siatkę pierwszej udanej perkolacji
    bool save_first_failure = true;    // Czy zapisać siatkę pierwszej nieudanej próby
    int save_grid_interval = 0;        // Zapisuj co K-tą rundę (0 = wyłączone)

    // Generator liczb losowych
    unsigned int random_seed = 0;      // 0 = generowanie losowego ziarna sprzętowego

    /**
     * @brief Konstruktor domyślny.
     */
    Config();

    /**
     * @brief Wczytuje konfigurację z pliku tekstowego w formacie klucz=wartość / INI.
     * @param filepath Ścieżka do pliku konfiguracyjnego.
     * @return true w przypadku sukcesu, false w przypadku błędu.
     */
    bool loadFromFile(const std::string& filepath);

    /**
     * @brief Inicjalizuje ścieżki wyjściowe (tworzy znacznik czasu i folder output_<data>).
     */
    void initializeRunPaths();

    /**
     * @brief Sprawdza poprawność wczytanych parametrów.
     * @param errorMessage Referencja do ciągu znaków, w którym zostanie zapisany opis błędu.
     * @return true jeśli parametry są poprawne, false w przeciwnym razie.
     */
    bool validate(std::string& errorMessage) const;

    /**
     * @brief Wyświetla aktualną konfigurację na strumieniu wyjściowym.
     * @param os Strumień wyjściowy (np. std::cout).
     */
    void print(std::ostream& os = std::cout) const;

    /**
     * @brief Generuje znacznik czasu w formacie YYYY-MM-DD_HH-MM-SS.
     */
    static std::string generateTimestamp();

private:
    static std::string trim(const std::string& str);
    static bool parseBool(const std::string& str);
};

#endif // CONFIG_H
