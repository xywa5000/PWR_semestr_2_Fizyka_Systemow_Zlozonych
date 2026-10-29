# Symulacja Monte Carlo Perkolacji Krawędziowej (Bond Percolation)

Projekt zaliczeniowy z przedmiotu **Fizyka Systemów Złożonych** (PWR, semestr 2).

Wysokowydajna implementacja w języku C++ (C++17) symulacji perkolacji krawędziowej (*bond percolation*) na sieciach dwuwymiarowych z wykorzystaniem metody rozprzestrzeniania się pożaru (*The Burning Method* / algorytm BFS). Symulator w pełni obsługuje 4 geometrie sieci: heksagonalną (plaster miodu), kwadratową, trójkątną oraz sieć z sąsiedztwem Moore'a, wyznaczając przejścia fazowe i porównując je ze ścisłymi rozwiązaniami analitycznymi.

---

## 1. Wstęp Teoretyczny i Porównanie z Perkolacją Węzłów

W perkolacji krawędziowej wszystkie węzły sieci istnieją stale, a losowemu obsadzeniu podlegają łączące je wiązania (krawędzie):
- Krawędź jest **otwarta** (przewodząca) z prawdopodobieństwem $p$.
- Krawędź jest **zamknięta** (brak połączenia) z prawdopodobieństwem $1 - p$.

| Cecha | Perkolacja Węzłów (*Site Percolation*) | Perkolacja Krawędziowa (*Bond Percolation*) |
| :--- | :--- | :--- |
| **Element losowy** | Węzły sieci obsadzane z prawdopodobieństwem $p$ | Krawędzie (wiązania) otwierane z prawdopodobieństwem $p$ |
| **Stan węzłów** | Puste ($0$) lub obsadzone ($-1$) | Wszystkie węzły istnieją stale w sieci |
| **Warunek przewodzenia fali** | Sąsiadujący węzeł musi być obsadzony | Krawędź łącząca węzły musi być otwarta |
| **Próg $p_c$ (siatka kwadratowa)** | $p_c \approx 0.592746$ (numeryczny) | **$p_c = 0.500000$ (ścisły analityczny)** |
| **Relacja progów** | Zawsze zachodzi nierówność: | **$p_c^{\text{bond}} \le p_c^{\text{site}}$** dla dowolnej sieci |

---

## 2. Geometrie Sieci i Teoretyczne Progi Krytyczne

Program implementuje 4 różne typy siatek 2D, konfigurowane parametrem `grid_type`:

| Typ siatki (`grid_type`) | Koordynacja ($z$) | Próg krytyczny $p_c^{\text{bond}}$ | Wartość numeryczna | Źródło i charakterystyka |
| :--- | :---: | :---: | :---: | :--- |
| **Plaster miodu (`honeycomb` / `3`)** | $3$ | **$1 - 2\sin(\frac{\pi}{18})$** | **$\approx 0.652704$** | **Ścisły analityczny** (Sykes & Essam 1964). Rzutowanie brickwall; krawędzie pionowe aktywne, gdy $(r + c) \pmod 2 == 0$. |
| **Kwadratowa (`square` / `4`)** | $4$ | **$\frac{1}{2}$** | **$0.500000$** | **Ścisły analityczny**. Samosprzężoność sieci kwadratowej (Sykes & Essam 1964, Kesten 1980). Typ domyślny. |
| **Trójkątna (`triangular` / `6`)** | $6$ | **$2\sin(\frac{\pi}{18})$** | **$\approx 0.347296$** | **Ścisły analityczny** (Sykes & Essam 1964). Dualna do sieci plastra miodu ($p_c^{\text{tri}} + p_c^{\text{hex}} = 1$). Siatka kwadratowa + przekątna Down-Right. |
| **Sąsiedztwo Moore'a (`moore` / `8`)** | $8$ | — | **$\approx 0.252000$** | Przybliżenie numeryczne. Siatka kwadratowa + obie przekątne (Down-Right oraz Down-Left). |

```
    HONEYCOMB (z = 3)                 SQUARE (z = 4)
    (r+c)%2==0:
         (r-1,c)                         (r-1,c)
            |                               |
 (r,c-1)---(r,c)---(r,c+1)       (r,c-1)---(r,c)---(r,c+1)
                                            |
                                         (r+1,c)

    TRIANGULAR (z = 6)                MOORE (z = 8)
  (r-1,c-1) (r-1,c)               (r-1,c-1) (r-1,c) (r-1,c+1)
          \    |                          \    |    /
   (r,c-1)---(r,c)---(r,c+1)       (r,c-1)---(r,c)---(r,c+1)
               |    \                     /    |    \
            (r+1,c) (r+1,c+1)     (r+1,c-1) (r+1,c) (r+1,c+1)
```

---

## 3. Metoda Rozprzestrzeniania się Pożaru (*The Burning Method*)

1. **Inicjalizacja**:
   - Każde wiązanie w sieci jest niezależnie otwierane z prawdopodobieństwem $p$ (`BondState::OPEN = 1`) lub zamykane (`BondState::CLOSED = 0`).
   - W sieci honeycomb nieistniejące krawędzie pionowe otrzymują flagę `BondState::INACTIVE = -1`.
   - Wszystkie węzły w górnym wierszu ($r = 0$) zostają podpalone w turze $t = 1$ (`NodeFireState::FIRE_START = 1`).
2. **Propagacja fali (BFS)**:
   - Z każdego węzła płonącego w turze $t$ ogień próbuje dotrzeć do sąsiadów wyznaczonych przez geometrię sieci.
   - Ogień przeskakuje na sąsiada $v$ wtedy i tylko wtedy, gdy **łącząca krawędź jest otwarta (`1`)**, a węzeł $v$ **nie był dotąd objęty pożarem (`UNBURNED = 0`)**.
   - Węzeł $v$ otrzymuje etykietę $t + 1$ i staje się częścią nowego frontu.
3. **Kryterium perkolacji**:
   - Perkolacja (sukces) zachodzi, jeśli ogień dotrze do co najmniej jednego węzła w dolnym wierszu ($r = H - 1$).
4. **Zakończenie**:
   - Algorytm kończy działanie, gdy front pożaru staje się pusty.

---

## 4. Reprezentacja Danych w Pamięci

Dla maksymalnej wydajności procesora (cache locality) i braku alokacji dynamicznych w pętli symulacji zastosowano wydzielone, jednowymiarowe bufory pamięci:

- **Węzły (`nodes_`)**: bufor `std::vector<int>` o rozmiarze $W \cdot H$.
  * `0` (`UNBURNED`): węzeł nieobjęty pożarem
  * `1` (`FIRE_START`): źródło ognia w wierszu $r = 0$
  * `2, 3, ...`: tura dotarcia ognia
- **Krawędzie poziome (`h_bonds_`)**: bufor `std::vector<int8_t>` o rozmiarze $H \times (W - 1)$.
  * Wiązanie $(r, c) \leftrightarrow (r, c + 1)$.
- **Krawędzie pionowe (`v_bonds_`)**: bufor `std::vector<int8_t>` o rozmiarze $(H - 1) \times W$.
  * Wiązanie $(r, c) \leftrightarrow (r + 1, c)$. Dla honeycomb naprzemiennie `INACTIVE = -1`.
- **Krawędzie ukośne Down-Right (`d1_bonds_`)**: bufor `std::vector<int8_t>` o rozmiarze $(H - 1) \times (W - 1)$ dla `TRIANGULAR` i `MOORE`.
  * Wiązanie $(r, c) \leftrightarrow (r + 1, c + 1)$.
- **Krawędzie ukośne Down-Left (`d2_bonds_`)**: bufor `std::vector<int8_t>` o rozmiarze $(H - 1) \times (W - 1)$ dla `MOORE`.
  * Wiązanie $(r, c + 1) \leftrightarrow (r + 1, c)$.

---

## 5. Architektura Projektu

```
bond_percolation/
├── include/
│   ├── BondGrid.h       # Model sieci krawedziowej (wezly, wiazania H, V, D1, D2)
│   ├── Config.h         # Parser parametrow INI, sweepy (start:stop:krok), stale pc
│   ├── Simulation.h     # Silnik fali ognia BFS wzdluz otwartych krawedzi
│   └── OutputManager.h  # Strumieniowy eksport CSV i pelnych zrzutow geometrii sieci
├── src/
│   ├── BondGrid.cpp     # Generacja krawedzi (Bernoulli), relacje sasiedztwa
│   ├── Config.cpp       # Walidacja wejscia i zarzadzanie punktami pomiarowymi
│   ├── Simulation.cpp   # Wykonywanie rund Monte Carlo i zbieranie metryk
│   ├── OutputManager.cpp# Zapis summary.csv, percolation_summary.csv i grid_*.txt
│   └── main.cpp         # Punkt wejsciowy CLI, obsluga sweepu i pasek postepu
├── config.txt           # Domyslna konfiguracja symulacji
├── config_quick.txt     # Szybka konfiguracja testowa
├── Makefile             # Skrypt kompilacji pod g++ C++17 (-O3)
├── visualize.py         # Skrypt renderowania geometrii sieci i wykresow (Python)
└── README.md
```

---

## 6. Kompilacja i Uruchomienie (WSL / Linux)

### Kompilacja:
```bash
cd bond_percolation
make
```

### Uruchomienie:
```bash
# Uruchomienie z domyslnym config.txt:
./bond_percolation_sim config.txt
# Lub przez Makefile:
make run

# Szybki test:
./bond_percolation_sim config_quick.txt
# Lub przez Makefile:
make run_quick
```

### Wykresy i analizy przez Makefile:
```bash
# Glowny zestaw wykresow z najnowszego folderu:
make plot

# Pelny zestaw wykresow i mapy geometrii krawedziowej:
make plot_all
```

### Dodatkowe cele Makefile:
* `make debug` – kompilacja z flagami debugera (`-g -O0`)
* `make clean` – usunięcie plików obiektowych `.o` i pliku wykonywalnego
* `make distclean` – usunięcie plików kompilacji i folderów `output_*`
* `make help` – wyświetla listę dostępnych komend

---

## 7. Konfiguracja (`config.txt`)

```ini
# =====================================================================
# Plik konfiguracyjny symulacji perkolacji krawedziowej (Bond Percolation)
# =====================================================================

# 1. Wymiary siatki w wezlach (stala lub sweep: start : stop : krok)
width = 100
height = 100

# 2. Prawdopodobienstwo otwarcia krawedzi (p)
probability_p = 0.35 : 0.65 : 0.05

# 3. Liczba powtorzen Monte Carlo dla KAZDEGO punktu pomiarowego
num_rounds = 500

# 4. Zarzadzanie folderami wyjsciowymi
use_timestamp_dir = true
output_base_dir = output

# 5. Flagi zapisu pelnych stanow sieci
save_all_grids = false
save_first_success = true
save_first_failure = true
save_grid_interval = 0

# 6. Typ siatki (geometria sasiedztwa):
#   3 (lub honeycomb)  - siatka plastra miodu (3 sasiadow, pc_bond ~ 0.652704)
#   4 (lub square)     - siatka kwadratowa (4 sasiadow, pc_bond = 0.500000) [domyslna]
#   6 (lub triangular) - siatka trojkatna (6 sasiadow, pc_bond ~ 0.347296)
#   8 (lub moore)      - sasiedztwo Moore'a (8 sasiadow, pc_bond ~ 0.252000)
grid_type = 4

# 7. Ziarno losowosci generatora (0 = sprzetowe)
random_seed = 0
```

---

## 8. Format i Struktura Danych Wyjściowych

Każde uruchomienie generuje katalog `output_<YYYY-MM-DD_HH-MM-SS>`:

```
output_2026-10-21_15-30-38/
├── percolation_summary.csv # Zbiorcze punkty pomiarowe krzywej perkolacji
├── summary.csv             # Szczegolowe wyniki ze wszystkich rund
├── config_used.txt         # Kopia uzytej konfiguracji
├── grids/                  # Selektywne zrzuty stanow sieci
└── plots/                  # Wygenerowane wykresy i mapy 2D
```

### `percolation_summary.csv` (Zagregowane Punkty Pomiarowe)
```csv
Width,Height,Grid_Type,Neighbors,Probability_p,Rounds,Percolation_Probability,Std_Error,Avg_Spread_Time,Avg_Spread_Time_Succ,Avg_Spread_Time_Fail,Avg_Burned_Nodes,Avg_Burned_Fraction,Avg_Open_Bonds,Avg_Burned_Bonds
100,100,4,4,0.3500,500,0.00000,0.00000,10.20,0.00,10.20,38.4,0.0038,6930.5,41.2
100,100,4,4,0.5000,500,0.50400,0.02236,128.40,135.20,121.50,4210.1,0.4210,9901.2,4680.1
100,100,4,4,0.6500,500,1.00000,0.00000,92.10,92.10,0.00,8850.3,0.8850,12869.8,9412.0
```

### `summary.csv` (Wyniki Każdej Indywidualnej Rundy)
```csv
Width,Height,Grid_Type,Neighbors,Probability_p,Round_ID,Success,Spread_Time,Percolation_Time,Burned_Nodes,Total_Nodes,Open_Bonds,Total_Bonds,Burned_Bonds
100,100,4,4,0.3500,1,0,11,0,34,10000,6921,19800,37
...
```

### Format Pliku Zrzutu Sieci (`grids/grid_*.txt`)
Zawiera nagłówek metadanych oraz rozłączne sekcje macierzy opisujące węzły i krawędzie:
```txt
# Round_ID: 1
# Success: 1
# Spread_Time: 125
# Percolation_Time: 125
# Burned_Nodes: 4320
# Total_Nodes: 10000
# Open_Bonds: 9912
# Total_Bonds: 19800
# Burned_Bonds: 4710
# Width: 100
# Height: 100
# Probability_p: 0.5000
# Grid_Type: square
# Neighbors: 4
# SECTION: NODES
1 1 1 0 0 ...
# SECTION: HORIZONTAL_BONDS
1 0 1 1 ...
# SECTION: VERTICAL_BONDS
0 1 0 0 ...
# SECTION: DIAGONAL1_BONDS (obecne tylko dla TRIANGULAR i MOORE)
...
# SECTION: DIAGONAL2_BONDS (obecne tylko dla MOORE)
...
```

---

## 9. Wizualizacja Wyników (Python)

Skrypt `visualize.py` obsługuje zaawansowaną wizualizację analityczną i geometryczną:

1. **`percolation_curve_P_vs_p.png`**: Krzywa przejścia fazowego $P(p)$ ze słupkami błędów oraz pionową linią ścisłego analitycznego progu perkolacji dla wybranej geometrii ($p_c = 0.500000$ dla kwadratowej, $0.652704$ dla plastra miodu, $0.347296$ dla trójkątnej).
2. **`spread_time_vs_p.png`**: Średni czas przejścia ognia z maksimum w punkcie $p_c$ (krytyczne spowolnienie).
3. **`nodes_and_bonds_fraction_vs_p.png`**: Ułamki spalonych węzłów i krawędzi.
4. **`sweep_dashboard.png`**: Panel analityczny łączący wszystkie metryki.
5. **Renderowanie 2D sieci krawędziowej (`matplotlib.collections.LineCollection`)**:
   - Krawędzie zamknięte (jasnoszare linie)
   - Krawędzie otwarte niespalone (ciemnoniebieskie linie)
   - Krawędzie przewodzące pożar (linie kolorowane czasem tury ognia w colormap `plasma`)
   - Źródła ognia na górnej krawędzi ($r = 0$).

```bash
# Instalacja zaleznosci:
pip install matplotlib numpy

# 1. Automatyczna analiza i wykresy dla najnowszego badania:
python3 visualize.py --all
# Lub przez Makefile:
make plot_all

# 2. Wizualizacja geometrii konkretnej sieci:
python3 visualize.py --grid grids/grid_W100_H100_p0.5000_round_1.txt

# 3. Analiza wybranego folderu archiwalnego:
python3 visualize.py --dir output_2026-10-21_15-30-38 --all
```
