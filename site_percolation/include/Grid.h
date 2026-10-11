#ifndef GRID_H
#define GRID_H

#include <vector>
#include <random>
#include <utility>

namespace CellState {
    constexpr int HEALTHY_TREE = -1;  ///< Zdrowe drzewo (nieobjęte pożarem)
    constexpr int EMPTY        =  0;  ///< Pusta komórka (brak drzewa)
    constexpr int FIRE_START   =  1;  ///< Drzewo na górnej krawędzi (start pożaru w turze 1)
}

/**
 * @brief Reprezentacja współrzędnych komórki w siatce (wiersz, kolumna).
 */
struct CellCoord {
    int r; ///< Wiersz (0 <= r < height)
    int c; ///< Kolumna (0 <= c < width)
};

/**
 * @brief Model dwuwymiarowej siatki dla perkolacji węzłów z metodą Burning Method.
 * Przechowuje stany komórek w ciągłym wektorze 1D dla optymalnej wydajności pamięci podręcznej.
 */
class Grid {
public:
    /**
     * @brief Konstruktor tworzący siatkę o zadanych wymiarach.
     * @param width Szerokość (liczba kolumn, n).
     * @param height Wysokość (liczba wierszy, m).
     */
    Grid(int width, int height);

    /**
     * @brief Inicjalizuje stan siatki zgodnie z prawdopodobieństwem p oraz podpala górną krawędź.
     * Komórki z prawdopodobieństwem p stają się zdrowymi drzewami (-1), a z 1-p są puste (0).
     * Następnie każde drzewo w górnym wierszu (r = 0) zostaje podpalone (otrzymuje wartość 1).
     * @param probability_p Prawdopodobieństwo zajęcia komórki przez drzewo.
     * @param rng Referencja do generatora liczb pseudolosowych.
     * @return Liczba podpalonych drzew w wierszu startowym (r = 0).
     */
    int initialize(double probability_p, std::mt19937& rng);

    /**
     * @brief Zwraca szerokość siatki (liczbę kolumn).
     */
    int getWidth() const { return width_; }

    /**
     * @brief Zwraca wysokość siatki (liczbę wierszy).
     */
    int getHeight() const { return height_; }

    /**
     * @brief Sprawdza, czy współrzędne (r, c) mieszczą się w granicach siatki.
     */
    inline bool isValid(int r, int c) const {
        return (r >= 0 && r < height_ && c >= 0 && c < width_);
    }

    /**
     * @brief Pobiera stan komórki o współrzędnych (r, c).
     */
    inline int getCell(int r, int c) const {
        return cells_[r * width_ + c];
    }

    /**
     * @brief Ustawia stan komórki o współrzędnych (r, c).
     */
    inline void setCell(int r, int c, int val) {
        cells_[r * width_ + c] = val;
    }

    /**
     * @brief Pobiera sąsiadów von Neumanna (góra, dół, lewo, prawo) dla zadanej komórki.
     * Zwraca wyłącznie sąsiadów leżących wewnątrz siatki.
     * @param r Wiersz komórki.
     * @param c Kolumna komórki.
     * @param outNeighbors Wektor wyjściowy, do którego dopisywane są współrzędne sąsiadów.
     */
    void getVonNeumannNeighbors(int r, int c, std::vector<CellCoord>& outNeighbors) const;

    /**
     * @brief Zlicza liczbę wszystkich drzew wygenerowanych na siatce (spalone + zdrowe).
     */
    int countTotalTrees() const;

    /**
     * @brief Zlicza liczbę spalonych drzew (komórki o wartości >= 1).
     */
    int countBurnedTrees() const;

    /**
     * @brief Zlicza liczbę zdrowych, niespalonych drzew (komórki o wartości == -1).
     */
    int countHealthyTrees() const;

    /**
     * @brief Czyści zawartość siatki (wszystkie komórki ustawiane na 0).
     */
    void clear();

    /**
     * @brief Zwraca bezpośredni dostęp do wektora komórek (np. do szybkiego zapisu).
     */
    const std::vector<int>& getRawData() const { return cells_; }

private:
    int width_;
    int height_;
    std::vector<int> cells_;
};

#endif // GRID_H
