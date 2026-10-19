# Symulacja Monte Carlo Perkolacji Krawędziowej (Bond Percolation)

Projekt zaliczeniowy z przedmiotu **Fizyka Systemów Złożonych** (PWR, semestr 2).

Katalog zawiera szkielet architektury symulatora perkolacji krawędziowej (*bond percolation*) na dwuwymiarowej sieci kwadratowej z wykorzystaniem algorytmu rozprzestrzeniania się pożaru (*The Burning Method* / przeszukiwanie wszerz BFS).

---

## 1. Wstęp Teoretyczny i Porównanie Modeli

W fizyce statystycznej perkolacja jest podstawowym modelem przejść fazowych drugiego rodzaju (geometrycznych przejść fazowych).

| Cecha | Perkolacja Węzłów (*Site Percolation*) | Perkolacja Krawędziowa (*Bond Percolation*) |
| :--- | :--- | :--- |
| **Element losowy** | Węzły (drzewa) obsadzane z prawdopodobieństwem $p$ | Krawędzie (wiązania) otwarte z prawdopodobieństwem $p$ |
| **Stan węzłów** | Puste ($0$) lub zajęte ($-1$) | Wszystkie węzły istnieją stale w sieci |
| **Próg perkolacji $p_c$ (siatka 2D)** | $p_c \approx 0.592746$ (wartość numeryczna) | **$p_c = \frac{1}{2} = 0.500000$ (rozwiązanie ścisłe / analityczne)** |
| **Liczba elementów dla sieci $W \times H$** | $W \cdot H$ węzłów | $2WH - W - H$ krawędzi (przy brzegach otwartych) |
| **Warunek połączenia sąsiadów** | Oba węzły muszą być zajęte | Krawędź łącząca węzły musi być otwarta |

### Ścisły próg krytyczny: $p_c = 0.5$
Dla siatki kwadratowej 2D perkolacja krawędziowa posiada własność samosprzężoności (*self-duality*). Zgodnie z twierdzeniem Sykesa i Essama (1964) oraz rygorystycznym dowodem Kestena (1980), próg perkolacji wynosi dokładnie:
$$p_c = 0.5$$

* Dla $p < 0.5$: klastry połączonych krawędzi są skończone; prawdopodobieństwo przejścia z góry na dół dąży do zera wraz ze wzrostem rozmiaru układu.
* Dla $p > 0.5$: pojawia się nieskończony klaster krawędzi łączący przeciwległe brzegi sieci z prawdopodobieństwem dążącym do 1.

---

## 2. Metoda Rozprzestrzeniania się Pożaru (*The Burning Method*)

Algorytm pożaru dla sieci krawędziowej przebiega następująco:
1. **Inicjalizacja sieci krawędzi**:
   - Każda krawędź pozioma i pionowa jest niezależnie otwierana z prawdopodobieństwem $p$ (wartość `1`) lub zamykana z prawdopodobieństwem $1 - p$ (wartość `0`).
   - Wszystkie węzły w górnym wierszu ($r = 0$) zostają podpalone w turze $t = 1$.
2. **Kolejne tury $t = 1, 2, 3, \dots$**:
   - Z każdego węzła płonącego w turze $t$ ogień próbuje przejść do jego 4 sąsiadów (góra, dół, lewo, prawo).
   - Ogień przeskakuje na sąsiada $v$ **tylko wtedy, gdy łącząca krawędź jest otwarta (`1`) oraz węzeł $v$ nie był wcześniej objęty pożarem**.
   - Węzeł $v$ otrzymuje etykietę tury dotarcia ognia $t + 1$ i trafia do nowego frontu fali pożaru.
3. **Kryterium sukcesu (perkolacji)**:
   - Zdarzenie perkolacji zachodzi, jeśli ogień dotrze do co najmniej jednego węzła w dolnym wierszu ($r = H - 1$).
4. **Zakończenie procesu**:
   - Fala BFS kończy się, gdy front pożaru staje się pusty (brak nowych dostępnych węzłów przez otwarte wiązania).

---

## 3. Reprezentacja Danych w Pamięci

Dla zachowania maksymalnej wydajności cache procesora i eliminacji narzutu alokacji dynamicznych:

### Węzły (`nodes_`)
Ciągły wektor `std::vector<int>` o rozmiarze $W \cdot H$:
- `0` (`UNBURNED`): węzeł nieobjęty pożarem
- `1` (`FIRE_START`): źródło ognia w wierszu $r = 0$
- `2, 3, 4, ...`: tura dotarcia ognia do danego węzła

### Krawędzie poziome (`h_bonds_`)
Ciągły wektor `std::vector<int8_t>` o rozmiarze $H \times (W - 1)$:
- Reprezentuje wiązanie między węzłem $(r, c)$ a $(r, c + 1)$.
- `0` (`CLOSED`): brak wiązania (przerwa)
- `1` (`OPEN`): aktywne wiązanie przewodzące

### Krawędzie pionowe (`v_bonds_`)
Ciągły wektor `std::vector<int8_t>` o rozmiarze $(H - 1) \times W$:
- Reprezentuje wiązanie między węzłem $(r, c)$ a $(r + 1, c)$.
- `0` (`CLOSED`): brak wiązania
- `1` (`OPEN`): aktywne wiązanie przewodzące

---

## 4. Architektura Szkieletu Projektu

```
bond_percolation/
├── include/
│   ├── BondGrid.h       # Model sieci krawedziowej 2D (wezly, wiazania H i V, sasiedztwo)
│   ├── Config.h         # Wczytywanie konfiguracji, walidacja i generowanie serii pomiarowych
│   ├── Simulation.h     # Silnik fali pozaru (BFS) wzdluz otwartych krawedzi
│   └── OutputManager.h  # Strumieniowy zapis CSV oraz selektywne zrzuty stanow sieci
├── src/
│   ├── BondGrid.cpp     # Szkielet implementacji sieci krawedziowej (metody z TODO)
│   ├── Config.cpp       # Szkielet parsera plikow konfiguracyjnych
│   ├── Simulation.cpp   # Szkielet petli Monte Carlo i logiki fali ognia
│   ├── OutputManager.cpp# Szkielet zapisu summary.csv, percolation_summary.csv i zrzutow
│   └── main.cpp         # Punkt wejscia CLI, zarzadzanie sweepem parametrow
├── config.txt           # Domyslna konfiguracja symulacji (sweep wokol pc = 0.50)
├── config_quick.txt     # Szybka konfiguracja do testow
├── Makefile             # Skrypt kompilacji pod g++ C++17 (flagi -O3, -Wall, itp.)
├── visualize.py         # Szkielet skryptu Python do wykresow P(p) i geometrii sieci
└── README.md            # Niniejszy dokument
```

---

## 5. Kompilacja i Uruchomienie Szkieletu

Kompilacja odbywa się przy użyciu standardowego kompilatora `g++` (C++17):

```bash
cd bond_percolation
make
```

### Uruchomienie:
```bash
# Uruchomienie z domyslnym plikiem konfiguracyjnym:
./bond_percolation_sim config.txt

# Lub za posrednictwem Makefile:
make run

# Szybki test:
make run_quick
```

---

## 6. Plan Wdrożenia (Roadmap)

- [x] **Etap 1: Szkielet projektu**
  - Struktura katalogów (`include`, `src`).
  - Definicje interfejsów klasowych (`BondGrid`, `Config`, `Simulation`, `OutputManager`).
  - Pliki konfiguracyjne (`config.txt`, `config_quick.txt`) wokół $p_c = 0.50$.
  - Makefile i szkielet narzędzia wizualizacji.
- [x] **Etap 2: Implementacja struktur danych i generatora**
  - Inicjalizacja `BondGrid` rozkładem Bernoulliego dla krawędzi poziomych i pionowych.
  - Szybkie odpytywanie o stan krawędzi i sąsiadów (`getVonNeumannOpenNeighbors`).
- [x] **Etap 3: Implementacja algorytmu The Burning Method dla krawędzi**
  - Kolejka frontu fali ognia (BFS).
  - Wykrywanie perkolacji ($r = H - 1$) i zbieranie metryk czasowych.
- [x] **Etap 4: Eksport danych i wizualizacja w Pythonie**
  - Zapis formatu sieci krawędziowej z sekcjami `NODES`, `HORIZONTAL_BONDS`, `VERTICAL_BONDS` do plików `.txt`.
  - Wizualizacja geometrii sieci krawędziowej za pomocą `matplotlib.collections.LineCollection`.
  - Wykresy $P(p)$, czasu propagacji i porównanie ze ścisłą analityczną wartością $p_c = 0.50$.
