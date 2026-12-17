# Fizyka Systemów Złożonych – PWR (Semestr 2)

Repozytorium projektów i symulacji numerycznych z przedmiotu **Fizyka Systemów Złożonych** na Politechnice Wrocławskiej (Wydział Podstawowych Problemów Techniki / studia magisterskie).

---

## 1. Moduły Projektu

1. [**`site_percolation/`**](site_percolation/):
   - Symulacja Monte Carlo **perkolacji węzłów** (*site percolation*) metodą rozprzestrzeniania się pożaru (*The Burning Method* / algorytm przeszukiwania wszerz BFS).
   - Wsparcie dla 4 typów geometrii sieci 2D.
   - Detekcja klastra perkolacyjnego, czasu przejścia fali ognia (*critical slowing down*) oraz frakcji spalonych węzłów.
   - Szczegółowa dokumentacja: [`site_percolation/README.md`](site_percolation/README.md).

2. [**`bond_percolation/`**](bond_percolation/):
   - Symulacja Monte Carlo **perkolacji krawędziowej** (*bond percolation*) metodą rozprzestrzeniania się pożaru (*The Burning Method* / BFS wzdłuż otwartych wiązań).
   - Pełna obsługa 4 geometrii sieci (wiązania poziome, pionowe oraz ukośne).
   - Wyznaczanie ścisłych analitycznych progów krytycznych wynikających z samosprzężoności i transformacji gwiazda-trójkąt.
   - Szczegółowa dokumentacja: [`bond_percolation/README.md`](bond_percolation/README.md).

3. [**`traffic_network_percolation/`**](traffic_network_percolation/):
   - Moduł badawczy dotyczący **perkolacji w dynamicznych sieciach ruchu drogowego** z ewoluującymi wąskimi gardłami (*evolving critical bottlenecks*).
   - Oparty na publikacji naukowej: *D. Li, B. Fu, Y. Wang, G. Lu, Y. Berezin, H. E. Stanley, S. Havlin, PNAS 2015* ([plik PDF artykułu](traffic_network_percolation/source_article/li-et-al-2014-percolation-transition-in-dynamical-traffic-network-with-evolving-critical-bottlenecks.pdf)).
   - Szczegółowa dokumentacja: [`traffic_network_percolation/README.md`](traffic_network_percolation/README.md).

---

## 2. Geometrie Siatek i Teoretyczne Progi Krytyczne

Oba symulatory (`site_percolation` oraz `bond_percolation`) pozwalają na wybór geometrii sieci w pliku konfiguracyjnym za pomocą parametru `grid_type`:

| Nazwa siatki | Wartości `grid_type` | Koordynacja ($z$) | Próg perkolacji węzłów $p_c^{\text{site}}$ | Próg perkolacji krawędzi $p_c^{\text{bond}}$ | Własności geometryczne i analityczne |
| :--- | :---: | :---: | :---: | :---: | :--- |
| **Plaster miodu** (*honeycomb*) | `3`, `honeycomb`, `hex` | $3$ | $\approx 0.696200$ *(numeryczny)* | **$1 - 2\sin(\frac{\pi}{18}) \approx 0.652704$** *(analityczny)* | Rzutowanie brickwall. Krawędzie poziome obecne stale, krawędzie pionowe aktywne, gdy $(r + c) \pmod 2 == 0$. |
| **Kwadratowa** (*square*) | `4`, `square` *(domyślna)* | $4$ | $\approx 0.592746$ *(numeryczny)* | **$\frac{1}{2} = 0.500000$** *(ścisły analityczny)* | Standardowe sąsiedztwo von Neumanna (4 kierunki). Samosprzężona w perkolacji krawędziowej (Sykes & Essam 1964, Kesten 1980). |
| **Trójkątna** (*triangular*) | `6`, `triangular`, `tri` | $6$ | **$\frac{1}{2} = 0.500000$** *(ścisły analityczny)* | **$2\sin(\frac{\pi}{18}) \approx 0.347296$** *(analityczny)* | Samosprzężona w perkolacji węzłów ($p_c^{\text{site}} = 0.5$). W perkolacji krawędziowej dualna do plastra miodu ($p_c^{\text{tri}} + p_c^{\text{hex}} = 1$). Siatka kwadratowa + przekątna Down-Right. |
| **Sąsiedztwo Moore'a** (*moore*) | `8`, `moore`, `eight` | $8$ | $\approx 0.407253$ *(numeryczny)* | $\approx 0.252000$ *(przybliżenie numeryczne)* | Siatka kwadratowa + obie przekątne (Down-Right oraz Down-Left). Spełnia relację $p_c^{\text{site}} \approx 1 - p_c^{\text{square, site}}$. |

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

> [!NOTE]
> Dla każdej sieci zachodzi uniwersalna nierówność: **$p_c^{\text{bond}} \le p_c^{\text{site}}$**. Ponadto wzrost liczby sąsiadów $z$ obniża próg perkolacji, ponieważ ułatwia znalezienie ścieżki przewodzącej przez sieć.

---

## 3. Porównanie Modeli Perkolacji

| Cecha | Perkolacja Węzłów (*Site*) | Perkolacja Krawędziowa (*Bond*) |
| :--- | :--- | :--- |
| **Losowy element sieci** | Węzły (drzewa) obsadzane z prawdopodobieństwem $p$ | Krawędzie (wiązania) otwierane z prawdopodobieństwem $p$ |
| **Stan węzłów** | Puste (`0`) lub obsadzone (`-1`) | Wszystkie węzły sieci istnieją stale |
| **Propagacja pożaru** | Ogień przeskakuje na sąsiadujące zdrowe drzewo | Ogień przeskakuje przez otwartą krawędź na nieobjęty węzeł |
| **Warunek sukcesu** | Ogień dociera z wiersza $r = 0$ do wiersza $r = H - 1$ | Ogień dociera z wiersza $r = 0$ do wiersza $r = H - 1$ |
| **Złożoność pamięciowa** | Pojedynczy bufor węzłów: $W \cdot H$ | Bufor węzłów + dedykowane bufory krawędzi (H, V, D1, D2) |

---

## 4. Szybki Start i Zarządzanie z Poziomu Głównego Makefile

Główny `Makefile` w korzeniu repozytorium koordynuje kompilację, symulację i wizualizację obu modułów:

```bash
# 1. Kompilacja obu projektow (optymalizacja -O3, standard C++17):
make

# 2. Perkolacja wezlow (Site Percolation):
make site          # Kompilacja samego site_percolation
make site_run      # Uruchomienie symulacji wedlug config.txt
make site_plot     # Wygenerowanie wykresow i map z ostatniego przebiegu
make site_clean    # Czyszczenie plikow kompilacji w site_percolation

# 3. Perkolacja krawedziowa (Bond Percolation):
make bond          # Kompilacja samego bond_percolation
make bond_run      # Uruchomienie symulacji wedlug config.txt
make bond_plot     # Wygenerowanie wykresow i map sieci krawedziowej
make bond_clean    # Czyszczenie plikow kompilacji w bond_percolation

# 4. Globalne czyszczenie:
make clean         # Usuwa pliki .o oraz pliki wykonywalne w obu projektach
make distclean     # Usuwa pliki binarne oraz foldery z wynikami (output_*)
```

---

## 5. Struktura Repozytorium

```
.
├── Makefile                      # Glowny Makefile koordynujacy cale repozytorium
├── README.md                     # Glowna dokumentacja repozytorium
├── site_percolation/             # Modul perkolacji wezlow
│   ├── include/                  # Naglowki C++: Config.h, Grid.h, Simulation.h, OutputManager.h
│   ├── src/                      # Zrodla C++: Config.cpp, Grid.cpp, Simulation.cpp, OutputManager.cpp, main.cpp
│   ├── config.txt                # Domyslna konfiguracja symulacji wezlow
│   ├── config_quick.txt          # Szybka konfiguracja do testow
│   ├── Makefile                  # Makefile modulu site_percolation
│   ├── visualize.py              # Skrypt wizualizacji i analizy (Python)
│   └── README.md                 # Dokumentacja perkolacji wezlow
├── bond_percolation/             # Modul perkolacji krawedziowej
│   ├── include/                  # Naglowki C++: BondGrid.h, Config.h, Simulation.h, OutputManager.h
│   ├── src/                      # Zrodla C++: BondGrid.cpp, Config.cpp, Simulation.cpp, OutputManager.cpp, main.cpp
│   ├── config.txt                # Domyslna konfiguracja symulacji krawedziowej
│   ├── config_quick.txt          # Szybka konfiguracja do testow
│   ├── Makefile                  # Makefile modulu bond_percolation
│   ├── visualize.py              # Skrypt wizualizacji sieci i krawedzi (Python)
│   └── README.md                 # Dokumentacja perkolacji krawedziowej
└── traffic_network_percolation/  # Modul perkolacji w sieciach ruchu drogowego
    ├── source_article/           # Publikacja zrodlowa (PNAS 2015 / arXiv:1406.5015)
    ├── data/                     # Pliki zrodlowe i dane wejsciowe (JSON + CSV)
    ├── include/                  # Naglowki C++17 (Config, JsonNetworkParser, TrafficNetwork, PercolationAnalyzer, OutputManager)
    ├── src/                      # Zrodla C++17 symulatora
    ├── plotting/                 # Skrypty rysujace wykresy i mape Wroclawia (visualize.py)
    ├── config.txt                # Konfiguracja domyslna symulacji
    ├── Makefile                  # Makefile modulu traffic_network_percolation
    └── README.md                 # Dokumentacja metodologii i wynikow
```

---

## 6. Wymagania Środowiskowe

- **Kompilator C++**: `g++` lub `clang++` ze wsparciem standardu C++17 (użycie `<filesystem>`, `constexpr`, `std::bernoulli_distribution`).
- **Narzędzie do budowania**: GNU `make`.
- **Python**: Python 3.8+ z bibliotekami:
  ```bash
  pip install matplotlib numpy pandas
  ```
- **System operacyjny**: Linux, macOS lub Windows z podsystemem WSL / środowiskiem MinGW/MSYS2.
