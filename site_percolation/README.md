# Symulacja Monte Carlo Perkolacji Węzłów (The Burning Method)

Projekt zaliczeniowy z przedmiotu **Fizyka Systemów Złożonych** (PWR, semestr 2).

Implementacja w języku C++ symulacji perkolacji węzłów (*site percolation*) na dwuwymiarowej siatce kwadratowej przy użyciu metody rozprzestrzeniania się pożaru (*The Burning Method* / algorytm fali BFS).

---

## 1. Wstęp Teoretyczny

Perkolacja węzłów na siatce kwadratowej 2D polega na losowym obsadzaniu węzłów (drzew) z prawdopodobieństwem $p$. Węzeł jest wolny (pusty) z prawdopodobieństwem $1 - p$.

Dla nieskończonej siatki 2D próg perkolacji wynosi:
$$p_c \approx 0.592746$$

* Dla $p < p_c$: klastry połączonych węzłów są skończone; prawdopodobieństwo przejścia pożaru z góry na dół dąży do 0 dla dużych siatek.
* Dla $p > p_c$: istnieje nieskończony klaster perkolacyjny; pożar z prawdopodobieństwem bliskim 1 dociera z górnej krawędzi na dolną.

### Metoda Rozprzestrzeniania się Pożaru (*The Burning Method*)
1. Siatka jest generowana losowo z prawdopodobieństwem $p$.
2. Drzewa na górnej krawędzi ($r = 0$) zostają podpalone w turze $t = 1$.
3. W każdej turze $t$ ogień z aktualnie płonących komórek przeskakuje na sąsiadujące (sąsiedztwo von Neumanna: góra, dół, lewo, prawo) zdrowe drzewa, oznaczając je numerem tury $t + 1$.
4. Zdarzenie perkolacji (sukces) zachodzi, jeśli ogień dotrze do jakiejkolwiek komórki w dolnym wierszu siatki ($r = height - 1$).
5. Proces trwa do momentu wygaśnięcia ognia (brak nowych drzew w zasięgu).

---

## 2. Reprezentacja Stanu Komórek

Zgodnie z konwencją algorytmu *The Burning Method*, komórki przyjmują wartości całkowitoliczbowe (`int`):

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
│   ├── Config.h         # Wczytywanie i walidacja parametrow z pliku
│   ├── Grid.h           # Model planszy 2D (ciagly wektor 1D, sasiedztwo von Neumanna)
│   ├── Simulation.h     # Logika fali pozaru (BFS), warunek sukcesu, statystyki rundy
│   └── OutputManager.h  # Strumieniowy zapis CSV i selektywny zrzut siatek
├── src/
│   ├── Config.cpp
│   ├── Grid.cpp
│   ├── Simulation.cpp
│   ├── OutputManager.cpp
│   └── main.cpp         # Punkt wejscia, petla Monte Carlo, metryki koncowe
├── config.txt           # Domyslna konfiguracja symulacji
├── config_quick.txt     # Szybka konfiguracja do testow
├── Makefile             # Skrypt budowania pod WSL / Linux (g++)
├── visualize.py         # Skrypt w Pythonie do wykresow i wizualizacji map
└── README.md
```

### Opis Modułów

1. **`Config` (`Config.h` / `Config.cpp`)**:
   - Odczytuje konfigurację w czytelnym formacie klucz-wartość (INI).
   - Waliduje wymiary siatki, prawdopodobieństwo $p \in [0, 1]$, liczbę rund oraz ścieżki wyjściowe.

2. **`Grid` (`Grid.h` / `Grid.cpp`)**:
   - Reprezentuje siatkę 2D w pojedynczym buforze `std::vector<int>` (maksymalna wydajność cache CPU).
   - Obsługuje inicjalizację generatora Bernoulliego i podpalenie wiersza $r = 0$.
   - Zapewnia szybkie pobieranie sąsiadów von Neumanna bez alokacji dynamicznych w pętli.

3. **`Simulation` (`Simulation.h` / `Simulation.cpp`)**:
   - Wykonuje iteracyjną falę pożaru (kolejka frontu BFS).
   - Śledzi `spread_time` (całkowity czas pożaru), `percolation_time` (czas dotarcia do dna) oraz `burned_trees` (rozmiar klastra).

4. **`OutputManager` (`OutputManager.h` / `OutputManager.cpp`)**:
   - **Plik zbiorczy (`summary.csv`)**: Ciągły zapis $O(1)$ pamięci RAM dla milionów prób w formacie `Round_ID,Success,Spread_Time,Burned_Trees`.
   - **Selektywne zrzuty siatek (`grid_round_X.txt`)**: Zapisuje pełne macierze tylko dla wybranych prób (pierwszy sukces, pierwsza porażka, co $K$ rund), co zapobiega zatykaniu dysku.

5. **`main.cpp`**:
   - Koordynuje odczyt konfiguracji, uruchomienie symulacji oraz wyświetla estetyczny pasek postępu i raport statystyczny.

---

## 4. Kompilacja i Uruchomienie (WSL / Linux)

Projekt kompiluje się przy użyciu standardowego kompilatora `g++` wspierającego C++17.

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
# Lub:
make run_quick
```

### Dodatkowe cele Makefile:
* `make debug` – kompilacja z flagami debugowania (`-g -O0`)
* `make clean` – usunięcie plików obiektowych i pliku wykonywalnego
* `make distclean` – usunięcie plików obiektowych, programu oraz wygenerowanych danych w `output/`

---

## 5. Konfiguracja (`config.txt`)

Przykładowy plik konfiguracyjny:
```ini
# Wymiary siatki (pojedyncza wartosc lub zakres start : stop : krok)
width = 100
height = 100
# Mozna tez zdefiniowac siatki kwadratowe L x L:
# grid_size = 50 : 150 : 50

# Prawdopodobienstwo obsadzenia komorki (zakres do badania przejscia fazowego)
probability_p = 0.40 : 0.80 : 0.05

# Liczba rund Monte Carlo dla KAZDEGO punktu pomiarowego
num_rounds = 500

# 4. Zarzadzanie folderami wyjsciowymi
# use_timestamp_dir: czy tworzyc unikalny folder output_<data> (np. output_2026-10-13_21-15-30)
# zapobiega to nadpisywaniu wynikow z poprzednich uruchomien
use_timestamp_dir = true
output_base_dir = output

# 5. Flagi zapisu pelnych siatek
save_all_grids = false
save_first_success = true
save_first_failure = true
save_grid_interval = 0

# 6. Ziarno losowosci (0 = losowe sprzetowe)
random_seed = 0
```

---

## 6. Format i Struktura Danych Wyjściowych

Każde uruchomienie programu generuje niezależny katalog z datą i godziną: `output_<YYYY-MM-DD_HH-MM-SS>`, zawierający:

```
output_2026-10-13_21-15-30/
├── percolation_summary.csv # Zagregowane punkty pomiarowe (krzywa P(p), bledy, srednie czasy)
├── summary.csv             # Szczegolowe wyniki ze wszystkich poszczegolnych rund
├── config_used.txt         # Kopia parametrow uzytych w tym konkretnym uruchomieniu
├── grids/                  # Selektywne zrzuty siatek (np. grid_W100_H100_p0.5500_round_1.txt)
└── plots/                  # Wykresy wygenerowane przez visualize.py
```

### `percolation_summary.csv` (Plik Makro – Krzywa Perkolacji)
Gotowa tabela punktów pomiarowych do natychmiastowego wykreślenia krzywej przejścia fazowego:
```csv
Width,Height,Probability_p,Rounds,Percolation_Probability,Std_Error,Avg_Spread_Time,Avg_Spread_Time_Succ,Avg_Spread_Time_Fail,Avg_Burned_Trees,Avg_Burned_Fraction
100,100,0.4000,500,0.00000,0.00000,14.20,0.00,14.20,52.1,0.0052
100,100,0.5500,500,0.12400,0.01474,96.40,118.20,93.30,1420.5,0.1421
100,100,0.6000,500,0.58200,0.02206,145.80,152.10,137.00,3412.0,0.3412
100,100,0.8000,500,1.00000,0.00000,98.10,98.10,0.00,7910.4,0.7910
```

### `summary.csv` (Plik Mikro – Szczegóły Każdej Rundy)
```csv
Width,Height,Probability_p,Round_ID,Success,Spread_Time,Burned_Trees
100,100,0.4000,1,0,12,45
100,100,0.4000,2,0,18,78
...
```

---

## 7. Wizualizacja Wyników (Python)

Skrypt `visualize.py` automatycznie wykrywa serie pomiarowe (zakresy wartości) i generuje:
1. **`percolation_curve_P_vs_p.png`**: Sigmoidalna krzywa przejścia fazowego $P(p)$ ze słupkami błędów standardowych oraz teoretycznym progiem krytycznym $p_c \approx 0.592746$. Przy wielu rozmiarach $L$ krzywe przecinają się w punkcie krytycznym (*finite-size scaling*).
2. **`spread_time_vs_p.png`**: Wykres średniego czasu trwania pożaru pokazujący zjawisko spowolnienia krytycznego (ostre maksimum w pobliżu $p_c$).
3. **`burned_fraction_vs_p.png`**: Wykres średniego ułamka spalonych komórek w funkcji $p$ (wzrost masy klastra perkolacyjnego).
4. **`sweep_dashboard.png`**: Zestawienie 3 powyższych wykresów na jednym wspólnym panelu.
5. **Mapy siatek**: Wizualizacja frontów ognia w plikach `.png`.

```bash
# Instalacja bibliotek (jesli potrzebne):
pip install matplotlib numpy

# 1. Automatyczne wygenerowanie wszystkich wykresow i krzywych dla ostatniego runa:
python3 visualize.py --all

# 2. Wizualizacja konkretnej siatki:
python3 visualize.py --grid 1

# 3. Wizualizacja wybranego archiwalnego eksperymentu:
python3 visualize.py --dir output_2026-10-13_21-15-30 --all
```
