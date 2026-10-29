# Symulacja Monte Carlo Perkolacji Węzłów (The Burning Method)

Projekt zaliczeniowy z przedmiotu **Fizyka Systemów Złożonych** (PWR, semestr 2).

Implementacja w języku C++ (C++17) wysokowydajnej symulacji perkolacji węzłów (*site percolation*) na siatkach dwuwymiarowych z wykorzystaniem algorytmu rozprzestrzeniania się pożaru (*The Burning Method* / algorytm fali BFS). Program obsługuje 4 różne geometrie sieci: heksagonalną (plaster miodu), kwadratową, trójkątną oraz kwadratową z sąsiedztwem Moore'a.

---

## 1. Wstęp Teoretyczny i Typy Siatek (Geometrie)

Perkolacja węzłów na sieci 2D polega na losowym obsadzaniu węzłów (drzew) z prawdopodobieństwem $p$. Węzeł jest pusty z prawdopodobieństwem $1 - p$. Ogień startuje z górnego brzegu ($r = 0$). Zjawisko perkolacji (sukces) zachodzi, gdy powstały klaster połączonych węzłów pozwala fali pożaru dotrzeć do przeciwległego, dolnego brzegu ($r = H - 1$).

Wartość progowa prawdopodobieństwa $p_c$ (próg perkolacji) zależy ściśle od geometrii sieci oraz liczby koordynacyjnej $z$ (liczby sąsiadów węzła):

| Typ siatki (`grid_type`) | Liczba sąsiadów ($z$) | Próg krytyczny $p_c$ | Charakter progu | Opis geometrii i połączeń |
| :--- | :---: | :---: | :---: | :--- |
| **Plaster miodu (`honeycomb` / `3`)** | $3$ | **$\approx 0.696200$** | Numeryczny | Rzutowanie typu *brickwall* (mur z cegieł). Krawędzie poziome obecne dla każdego węzła, krawędzie pionowe występują naprzemiennie: tylko gdy $(r + c) \pmod 2 == 0$. |
| **Kwadratowa (`square` / `4`)** | $4$ | **$\approx 0.592746$** | Numeryczny | Klasyczne sąsiedztwo von Neumanna (4 kierunki: góra, dół, lewo, prawo). Domyślny typ siatki. |
| **Trójkątna (`triangular` / `6`)** | $6$ | **$0.500000$** | **Ścisły analityczny** ($p_c = 1/2$) | Siatka kwadratowa uzupełniona o przekątną Down-Right / Up-Left ($(r, c) \leftrightarrow (r+1, c+1)$). Samosprzężona w perkolacji węzłów (Sykes & Essam 1964). |
| **Sąsiedztwo Moore'a (`moore` / `8`)** | $8$ | **$\approx 0.407253$** | Numeryczny | Siatka kwadratowa z obydwoma przekątnymi: Down-Right oraz Down-Left ($(r, c+1) \leftrightarrow (r+1, c)$). Zgodna z relacją $p_c \approx 1 - p_c^{\text{square}}$. |

```
    HONEYCOMB (z = 3)               SQUARE (z = 4)
    (r+c)%2==0:                     (von Neumann)
        (r-1,c)                         (r-1,c)
           |                               |
(r,c-1)---(r,c)---(r,c+1)       (r,c-1)---(r,c)---(r,c+1)
                                           |
                                        (r+1,c)

    TRIANGULAR (z = 6)              MOORE (z = 8)
    (Square + 1 przekątna)          (Square + 2 przekątne)
  (r-1,c-1) (r-1,c)               (r-1,c-1) (r-1,c) (r-1,c+1)
          \    |                          \    |    /
   (r,c-1)---(r,c)---(r,c+1)       (r,c-1)---(r,c)---(r,c+1)
               |    \                     /    |    \
            (r+1,c) (r+1,c+1)     (r+1,c-1) (r+1,c) (r+1,c+1)
```

### Metoda Rozprzestrzeniania się Pożaru (*The Burning Method*)
1. Siatka jest generowana losowo rozkładem Bernoulliego z prawdopodobieństwem $p$.
2. Drzewa na górnej krawędzi ($r = 0$) zostają podpalone w turze $t = 1$ (front fali).
3. W każdej kolejnej turze $t$ ogień z aktualnego frontu przeskakuje na sąsiadujące (zgodnie z wybraną geometrią $z$) zdrowe komórki, oznaczając je numerem tury $t + 1$.
4. Perkolacja (sukces) zachodzi, jeśli ogień dotrze do jakiejkolwiek komórki w dolnym wierszu siatki ($r = H - 1$).
5. Proces kończy się, gdy front pożaru stanie się pusty (brak kolejnych drzew w zasięgu).

---

## 2. Reprezentacja Stanu Komórek

Komórki w pamięci przyjmują wartości całkowitoliczbowe (`int`):

| Wartość | Znaczenie |
| :---: | :--- |
| **`0`** | **Pusta komórka** (brak drzewa, prawdopodobieństwo $1 - p$) |
| **`-1`** | **Zdrowe drzewo** (drzewo nieobjęte pożarem przed zakończeniem rundy) |
| **`1`** | **Źródło pożaru** (drzewo na górnej krawędzi podpalone w turze 1) |
| **`2, 3, 4, ...`** | **Tura dotarcia ognia** (drzewo spalone w turze $t$) |

---

## 3. Architektura Modułowa

```
site_percolation/
├── include/
│   ├── Config.h         # Parser pliku konfiguracyjnego (INI), obsluga geometrii i zakresow
│   ├── Grid.h           # Bufor 1D planszy 2D, pobieranie sasiadow dla 4 typow geometrii
│   ├── Simulation.h     # Silnik fali ognia (BFS), detekcja perkolacji, statystyki rundy
│   └── OutputManager.h  # Strumieniowy zapis summary.csv, percolation_summary.csv i zrzutow
├── src/
│   ├── Config.cpp
│   ├── Grid.cpp
│   ├── Simulation.cpp
│   ├── OutputManager.cpp
│   └── main.cpp         # Punkt wejscia, petla Monte Carlo, pasek postepu, agregacja
├── config.txt           # Domyslna konfiguracja symulacji
├── config_quick.txt     # Szybka konfiguracja do testow
├── Makefile             # Skrypt kompilacji pod g++ C++17 (-O3)
├── visualize.py         # Skrypt analizy i wizualizacji (matplotlib, numpy)
└── README.md
```

### Opis Modułów

1. **`Config` (`Config.h` / `Config.cpp`)**:
   - Odczytuje konfigurację klucz-wartość (INI).
   - Obsługuje pojedyncze wartości oraz sweep parametrów w formacie `start : stop : krok`.
   - Obsługuje parametr `grid_type` rozpoznający nazwy (`honeycomb`, `square`, `triangular`, `moore`) oraz cyfry (`3`, `4`, `6`, `8`).

2. **`Grid` (`Grid.h` / `Grid.cpp`)**:
   - Reprezentuje siatkę 2D w pojedynczym buforze `std::vector<int>` (maksymalna lokalność pamięci podręcznej CPU).
   - Metoda `getNeighbors(r, c, outNeighbors)` dynamicznie wyznacza sąsiadów zgodnie z ustawioną geometrią `GridType`.
   - Obsługuje szybkie zerowanie i inicjalizację z wykorzystaniem generatora Bernoulliego `std::bernoulli_distribution`.

3. **`Simulation` (`Simulation.h` / `Simulation.cpp`)**:
   - Realizuje iteracyjną falę pożaru w oparciu o wektory frontu BFS (`currentFrontier`, `nextFrontier`) bez alokacji w pętli.
   - Zbiera metryki: `success` (czy ogień dotarł do $r = H - 1$), `spread_time` (całkowity czas pożaru), `percolation_time` (czas osiągnięcia dna) oraz `burned_trees` (rozmiar klastra).

4. **`OutputManager` (`OutputManager.h` / `OutputManager.cpp`)**:
   - **Plik zagregowany (`percolation_summary.csv`)**: Zawiera punkty krzywej $P(p)$, błędy standardowe oraz średnie czasy i frakcje spaleń z uwzględnieniem kolumn `Grid_Type` i `Neighbors`.
   - **Plik szczegółowy (`summary.csv`)**: Zapisuje wyniki każdej indywidualnej rundy Monte Carlo.
   - **Zrzuty siatek (`grids/grid_*.txt`)**: Zapisuje macierz tury dotarcia ognia wraz z nagłówkiem metadanych.

5. **`main.cpp`**:
   - Koordynuje wielopunktowy eksperyment Monte Carlo, renderuje pasek postępu CLI i podsumowanie w konsoli.

---

## 4. Kompilacja i Uruchomienie (WSL / Linux)

Projekt wymaga kompilatora `g++` ze wsparciem standardu C++17.

### Kompilacja:
```bash
cd site_percolation
make
```

### Uruchomienie:
```bash
# Uruchomienie z domyslnym plikiem config.txt:
./percolation_sim config.txt
# Lub przez Makefile:
make run

# Szybki test:
./percolation_sim config_quick.txt
# Lub przez Makefile:
make run_quick
```

### Wykresy i wizualizacje przez Makefile:
```bash
# Wygenerowanie glownych wykresow z najnowszego folderu wynikow:
make plot

# Wygenerowanie wszystkich wykresow i map siatek:
make plot_all
```

### Dodatkowe cele Makefile:
* `make debug` – kompilacja z symbolami debugowania (`-g -O0`)
* `make clean` – usunięcie plików obiektowych `.o` i pliku wykonywalnego
* `make distclean` – usunięcie plików kompilacji, folderów `output_*` i symlinków
* `make help` – wyświetla listę dostępnych komend

---

## 5. Konfiguracja (`config.txt`)

```ini
# =====================================================================
# Plik konfiguracyjny symulacji perkolacji wezlow (The Burning Method)
# =====================================================================

# 1. Typ geometrii siatki (liczba sasiadow wezla):
#   3 (lub honeycomb)  - siatka heksagonalna / plaster miodu (3 sasiadow, pc ~ 0.6962)
#   4 (lub square)     - siatka kwadratowa / von Neumann (4 sasiadow, pc ~ 0.5927 - domyslnie)
#   6 (lub triangular) - siatka trojkatna (6 sasiadow, pc = 0.5000)
#   8 (lub moore)      - siatka kwadratowa z sasiedztwem Moore'a (8 sasiadow, pc ~ 0.4073)
grid_type = 4

# 2. Wymiary siatki w wezlach (stala wartosc lub sweep: start : stop : krok)
width = 100
height = 100

# 3. Prawdopodobienstwo zajecia wezla przez drzewo (p)
# Format zakresu: start : stop : krok bada pelne przejscie fazowe
probability_p = 0.40 : 0.80 : 0.05

# 4. Liczba powtorzen Monte Carlo dla KAZDEGO punktu pomiarowego
num_rounds = 500

# 5. Zarzadzanie folderami wyjsciowymi
use_timestamp_dir = true
output_base_dir = output

# 6. Flagi zapisu pelnych map siatek
save_all_grids = false
save_first_success = true
save_first_failure = true
save_grid_interval = 0

# 7. Ziarno losowosci (0 = losowe sprzetowe z std::random_device)
random_seed = 0
```

---

## 6. Format i Struktura Danych Wyjściowych

Każde uruchomienie tworzy unikalny katalog `output_<YYYY-MM-DD_HH-MM-SS>` (z symlinkiem `output_latest`):

```
output_2026-10-21_15-34-35/
├── percolation_summary.csv # Zagregowane punkty pomiarowe (krzywa P(p), bledy, srednie)
├── summary.csv             # Szczegolowe wyniki ze wszystkich poszczegolnych rund
├── config_used.txt         # Dokladna kopia parametrow uzytych w tym przebiegu
├── grids/                  # Selektywne zrzuty siatek
└── plots/                  # Wykresy wygenerowane przez visualize.py
```

### `percolation_summary.csv` (Krzywa Perkolacji i Metryki Zbiorcze)
```csv
Width,Height,Grid_Type,Neighbors,Probability_p,Rounds,Percolation_Probability,Std_Error,Avg_Spread_Time,Avg_Spread_Time_Succ,Avg_Spread_Time_Fail,Avg_Burned_Trees,Avg_Burned_Fraction
100,100,4,4,0.4000,500,0.00000,0.00000,14.20,0.00,14.20,52.1,0.0052
100,100,4,4,0.5500,500,0.12400,0.01474,96.40,118.20,93.30,1420.5,0.1421
100,100,4,4,0.6000,500,0.58200,0.02206,145.80,152.10,137.00,3412.0,0.3412
100,100,4,4,0.8000,500,1.00000,0.00000,98.10,98.10,0.00,7910.4,0.7910
```

### `summary.csv` (Wyniki Pojedynczych Rund)
```csv
Width,Height,Grid_Type,Neighbors,Probability_p,Round_ID,Success,Spread_Time,Burned_Trees
100,100,4,4,0.4000,1,0,12,45
100,100,4,4,0.4000,2,0,18,78
...
```

### Format Pliku Zrzutu Siatki (`grids/grid_W100_H100_p0.5500_round_1.txt`)
Zawiera blok metadanych z prefiksem `#` oraz macierz stanów $H \times W$:
```txt
# Round_ID: 1
# Success: 1
# Spread_Time: 118
# Percolation_Time: 118
# Burned_Trees: 1450
# Total_Trees: 5498
# Width: 100
# Height: 100
# Probability_p: 0.5500
# Grid_Type: square
# Neighbors: 4
1 1 0 -1 0 1 1 0 ...
2 2 0 -1 0 2 0 0 ...
...
```

---

## 7. Wizualizacja Wyników (Python)

Skrypt `visualize.py` automatycznie odczytuje kolumny `Grid_Type` i `Neighbors` z danych wyjściowych, dobierając właściwy teoretyczny próg perkolacji $p_c$:

1. **`percolation_curve_P_vs_p.png`**: Sigmoidalna krzywa prawdopodobieństwa perkolacji $P(p)$ ze słupkami błędów standardowych oraz teoretyczną linią pionową $p_c$ odpowiadającą danej geometrii.
2. **`spread_time_vs_p.png`**: Wykres średniego czasu trwania pożaru obrazujący krytyczne spowolnienie (*critical slowing down*).
3. **`burned_fraction_vs_p.png`**: Zależność ułamka spalonych węzłów od $p$ (wzrost masy klastra).
4. **`sweep_dashboard.png`**: Zbiorczy panel analityczny.
5. **Mapy siatek (`grids/*.png`)**: Wizualizacja rozprzestrzeniania się pożaru z mapą kolorów `plasma`.

```bash
# Wymagane pakiety:
pip install matplotlib numpy

# 1. Automatyczna analiza i wykresy dla ostatniego przebiegu:
python3 visualize.py --all
# Lub przez Makefile:
make plot_all

# 2. Wizualizacja wybranej siatki:
python3 visualize.py --grid grids/grid_W100_H100_p0.5500_round_1.txt

# 3. Wizualizacja archiwalnego eksperymentu:
python3 visualize.py --dir output_2026-10-21_15-34-35 --all
```
