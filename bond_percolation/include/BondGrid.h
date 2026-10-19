#ifndef BOND_GRID_H
#define BOND_GRID_H

#include <vector>
#include <random>
#include <cstdint>

/**
 * @file BondGrid.h
 * @brief Model dwuwymiarowej sieci kwadratowej dla perkolacji krawedziowej (Bond Percolation).
 *
 * W perkolacji krawedziowej wszystkie wezly sieci sa stale obecne.
 * Stanowi losowemu podlegaja krawedzie (wiazania) laczace sasiednie wezly:
 * - Krawedz moze byc OTWARTA (przewodzaca / istniejaca) z prawdopodobienstwem p
 * - Krawedz moze byc ZAMKNIETA (brak wiazania) z prawdopodobienstwem 1 - p
 *
 * Teoretyczny prog perkolacji na sieci kwadratowej 2D wynosi dokladnie:
 *   p_c = 0.5 (rozwiazanie scisle, Sykes & Essam 1964)
 */

namespace BondState {
    constexpr int8_t CLOSED = 0; ///< Krawedz zamknieta / brak wiazania (prawdopodobienstwo 1 - p)
    constexpr int8_t OPEN   = 1; ///< Krawedz otwarta / wiazanie aktywne (prawdopodobienstwo p)
}

namespace NodeFireState {
    constexpr int UNBURNED   = 0; ///< Wezel jeszcze nieobjety pozarem
    constexpr int FIRE_START = 1; ///< Wezel na gornej krawedzi podpalony w turze t = 1
    // Wartosci t >= 2 oznaczaja czas (ture), w ktorej ogien dotarl do wezla wzdluz otwartej krawedzi
}

/**
 * @brief Wspolrzedne wezla na siatce (wiersz, kolumna).
 */
struct NodeCoord {
    int r = 0; ///< Indeks wiersza (0 <= r < height)
    int c = 0; ///< Indeks kolumny (0 <= c < width)
};

/**
 * @brief Struktura reprezentujaca krawedz oraz sasiada.
 */
struct NeighborInfo {
    NodeCoord neighbor; ///< Wspolrzedne sasiada
    bool is_open;       ///< Czy laczace wiazanie jest otwarte
};

/**
 * @brief Model sieci krawedziowej 2D o rozmiarze (width x height) wezlow.
 *
 * Reprezentacja w pamieci:
 * - Wezly: bufor width * height stanow pozaru (NodeFireState)
 * - Krawedzie poziome (H-bonds): bufor height * (width - 1) stanow (BondState)
 * - Krawedzie pionowe   (V-bonds): bufor (height - 1) * width stanow (BondState)
 */
class BondGrid {
public:
    /**
     * @brief Konstruktor sieci o zadanych wymiarach wezlow.
     * @param width Liczba wezlow w poziomie (kolumny).
     * @param height Liczba wezlow w pionie (wiersze).
     */
    BondGrid(int width, int height);

    /**
     * @brief Inicjalizuje stan krawedzi zgodnie z prawdopodobienstwem p oraz podpala wezly w r = 0.
     * @param probability_p Prawdopodobienstwo otwarcia krawedzi.
     * @param rng Generator liczb losowych.
     * @return Liczba otwartych wiazan w calej sieci.
     */
    int initialize(double probability_p, std::mt19937& rng);

    /**
     * @brief Zwraca liczbe kolumn (szerokosc w wezlach).
     */
    int getWidth() const { return width_; }

    /**
     * @brief Zwraca liczbe wierszy (wysokosc w wezlach).
     */
    int getHeight() const { return height_; }

    /**
     * @brief Sprawdza, czy wspolrzedne wezla (r, c) sa w granicach sieci.
     */
    inline bool isValidNode(int r, int c) const {
        return (r >= 0 && r < height_ && c >= 0 && c < width_);
    }

    /**
     * @brief Zwraca stan pozaru wezla (r, c).
     */
    int getNodeState(int r, int c) const;

    /**
     * @brief Ustawia stan pozaru wezla (r, c).
     */
    void setNodeState(int r, int c, int state);

    /**
     * @brief Sprawdza stan krawedzi poziomej miedzy (r, c) a (r, c + 1).
     */
    int8_t getHorizontalBond(int r, int c) const;

    /**
     * @brief Sprawdza stan krawedzi pionowej miedzy (r, c) a (r + 1, c).
     */
    int8_t getVerticalBond(int r, int c) const;

    /**
     * @brief Zwraca liste sasiadow wezla (r, c) wraz z informacja o stanie laczacej krawedzi.
     */
    std::vector<NeighborInfo> getNeighbors(int r, int c) const;

    /**
     * @brief Szybkie pobranie sasiadow polaczonych OTWARTA krawedzia bez alokacji pamieci.
     */
    void getVonNeumannOpenNeighbors(int r, int c, std::vector<NodeCoord>& outNeighbors) const;

    /**
     * @brief Zwraca calkowita liczbe krawedzi w sieci kwadratowej z otwartymi brzegami:
     * total = height * (width - 1) + (height - 1) * width = 2*W*H - W - H.
     */
    int getTotalBondsCount() const;

    /**
     * @brief Zwraca aktualna liczbe otwartych krawedzi.
     */
    int getOpenBondsCount() const { return open_bonds_count_; }

    /**
     * @brief Zwraca liczbe spalonych wezlow (state >= 1).
     */
    int countBurnedNodes() const;

    /**
     * @brief Resetuje stany pozaru wezlow przed kolejna runda.
     */
    void resetNodeStates();

    // Dostep do bezposrednich buforow (np. dla eksportu siatek)
    const std::vector<int>& getNodes() const { return nodes_; }
    const std::vector<int8_t>& getHBonds() const { return h_bonds_; }
    const std::vector<int8_t>& getVBonds() const { return v_bonds_; }

private:
    int width_;
    int height_;
    int open_bonds_count_;

    // Stany pozaru wezlow (rozmiar width * height)
    std::vector<int> nodes_;

    // Krawedzie poziome (rozmiar height * (width - 1))
    std::vector<int8_t> h_bonds_;

    // Krawedzie pionowe (rozmiar (height - 1) * width)
    std::vector<int8_t> v_bonds_;

    // Pomocnicze funkcje indeksowania 1D
    inline int nodeIndex(int r, int c) const { return r * width_ + c; }
    inline int hBondIndex(int r, int c) const { return r * (width_ - 1) + c; }
    inline int vBondIndex(int r, int c) const { return r * width_ + c; }
};

#endif // BOND_GRID_H
