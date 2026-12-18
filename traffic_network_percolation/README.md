# Perkolacja w Dynamicznych Sieciach Ruchu Drogowego (Traffic Network Percolation)

Moduł badawczy w ramach przedmiotu **Fizyka Systemów Złożonych** (PWR, semestr 2).

Katalog poświęcony analizie i implementacji zjawiska perkolacji w rzeczywistych i syntetycznych dynamicznych sieciach ruchu drogowego z ewoluującymi wąskimi gardłami (*evolving critical bottlenecks*).

---

## 1. Artykuł Bazowy

Projekt opiera się na publikacji:
> **Daqing Li, Bowen Fu, Yunpeng Wang, Guangquan Lu, Yehiel Berezin, H. Eugene Stanley, Shlomo Havlin**  
> *"Percolation transition in dynamical traffic network with evolving critical bottlenecks"*  
> **PNAS** (Proceedings of the National Academy of Sciences), 2015 / arXiv:1406.5015  
> Plik PDF: [`source_article/li-et-al-2014-percolation-transition-in-dynamical-traffic-network-with-evolving-critical-bottlenecks.pdf`](source_article/li-et-al-2014-percolation-transition-in-dynamical-traffic-network-with-evolving-critical-bottlenecks.pdf)

---

## 2. Istota Zjawiska i Koncepcja Fizyczna

Tradycyjne modele perkolacji (np. standardowa perkolacja węzłów i krawędzi) zakładają losowe i statyczne usuwanie elementów sieci. W sieciach drogowych proces degradacji jest dynamiczny i skorelowany:

1. **Parametr kontrolny $q$ (próg prędkości względnej)**:
   - Każdy segment drogi $ij$ charakteryzuje się aktualną prędkością $v_{ij}$ oraz prędkością swobodną $v_{ij}^{\max}$.
   - Definiuje się prędkość względną: $r_{ij} = \frac{v_{ij}}{v_{ij}^{\max}}$.
   - Segment drogi uznaje się za **funkcjonalny**, jeśli jego prędkość spełnia warunek:
     $$r_{ij} \ge q$$
     gdzie $q \in [0, 1]$ jest parametrem progowym.

2. **Przejście perkolacyjne**:
   - Dla małych $q$ niemal wszystkie drogi są funkcjonalne – istnieje olbrzymi spójny komponent funkcjonalny (*giant functional component*).
   - W miarę wzrostu $q$ funkcjonalna część sieci ulega fragmentacji.
   - W punkcie krytycznym $q_c$ gigantyczny komponent rozpada się na małe, odizolowane klastry (geometryczne przejście fazowe drugiego rodzaju).

3. **Wąskie gardła (*critical bottlenecks*)**:
   - Artykuł wykazuje, że usunięcie niewielkiej liczby kluczowych segmentów drogowych (wąskich gardeł) na wczesnym etapie kongestii drastycznie przyspiesza globalną awarię sieci.

---

## 3. Struktura Katalogów

```text
traffic_network_percolation/
├── source_article/     # Publikacja źródłowa (PDF) i schemat blokowy
├── data/               # Dane wejściowe: wroclaw_simulation_network.json, edge_metrics.csv
├── include/            # Nagłówki C++17: Config.h, JsonNetworkParser.h, TrafficNetwork.h, PercolationAnalyzer.h, OutputManager.h
├── src/                # Źródła C++17: Config.cpp, JsonNetworkParser.cpp, TrafficNetwork.cpp, PercolationAnalyzer.cpp, OutputManager.cpp, main.cpp
├── tests/              # Testy weryfikacyjne modelu na grafie syntetycznym (test_percolation.cpp, fixtures/, README.md)
├── plotting/           # Skrypty wizualizacji w Pythonie: visualize.py, animate.py, interactive_html.py
├── output/             # Podkatalogi wynikowe uruchomień: output/<tryb>_<timestamp>/ (CSV + plots/)
├── config.txt          # Główny plik konfiguracyjny symulacji
├── config_quick.txt    # Szybki profil testowy (30 okien czasowych)
├── Makefile            # Budowanie i uruchamianie modułu
└── README.md           # Dokumentacja modułu
```

---

## 4. Zaimplementowana Metodologia (C++17 + Python)

1. **Model grafowy i filtrowanie sieci (`TrafficNetwork`)**:
   - Wczytuje topologię Wrocławia z `data/wroclaw_simulation_network.json` i (domyślnie, `exclude_connectors = true`) odfiltrowuje wirtualne krawędzie typu `connector` (centroidy), pozostawiając **2443** węzły oraz **5043** realne, skierowane odcinki dróg.
   - Obsługuje dwa tryby prędkości odniesienia $v_{ij}^{\max}$ poprzez parametr `vmax_mode` lub flagę `--vmax-mode`:
     - `percentile95`: 95. percentyl prędkości wyznaczony z danych ruchu dla każdej drogi (zgodnie z Li et al. 2015).
     - `speed_limit`: limit prędkości `speed_limit_kmh` zapisany w pliku JSON.
   - Prędkość chwilowa wyliczana jest jako $v_{ij}(t) = \frac{\text{total\_length\_m}}{\text{mean\_travel\_time\_sec}} \cdot 3.6$. Dla wierszy z `exited_vehicles == 0` (`mean_travel_time_sec == 0.0`) sprawdzany jest stosunek zajętości do pojemności segmentu (`jam_density_threshold = 0.35`): zator daje $r_{ij} = 0.0$, a rzadki ruch lub brak pojazdów — $r_{ij} = 1.0$.

2. **Wyznaczanie $q_c(t)$ i wąskich gardeł (`PercolationAnalyzer`)**:
   - W każdym oknie czasowym (wszystkie **330** jednominutowych okien z `edge_metrics.csv`) uruchamiany jest iteracyjny **algorytm Tarjana** wyznaczania Silnie Spójnych Składowych (`SCC`) dla progów $q \in [0, 1]$ z krokiem `dq = 0.01`.
   - Próg krytyczny $q_c(t)$ wyznaczany jest jako wartość $q$, w której druga największa silnie spójna składowa (`SGCC`) osiąga maksimum.
   - Wąskie gardła (*critical bottlenecks*) w oknie $[q_c - dq, q_c)$ identyfikowane są zarówno przez **przywracanie pojedynczej krawędzi** do $G_{q_c}$ ($\Delta\text{GCC}_{\text{restore}}$), jak i przez **usuwanie krawędzi** ze stanu tuż poniżej krytyczności $G_{q_c - dq}$ ($\Delta\text{GCC}_{\text{remove}}$), co poprawnie wychwytuje także pary skierowanych dróg tworzących dwukierunkowe mosty między `GCC` i `SGCC`.

---

## 5. Kompilacja, Uruchamianie i Wizualizacja

```bash
# Kompilacja (g++ C++17 -O3)
make

# Uruchomienie pelnej analizy dla trybu 95. percentyla (artykul)
./traffic_percolation_sim config.txt --vmax-mode percentile95

# Uruchomienie pelnej analizy dla trybu speed_limit (JSON)
./traffic_percolation_sim config.txt --vmax-mode speed_limit

# Szybki test (pierwsze 30 okien czasowych)
./traffic_percolation_sim config_quick.txt

# Testy weryfikacyjne modelu na sieci syntetycznej (tests/README.md)
make test

# Utworzenie i aktywacja środowiska wirtualnego Python
python3 -m venv .venv
source .venv/bin/activate              # Linux/macOS/WSL
# lub w Windows PowerShell: .venv\Scripts\Activate.ps1

# Instalacja pakietu i zależności Python
pip install -e .

# Generowanie wykresow oraz porownania obu trybow v_max
python3 plotting/visualize.py --compare

# Generowanie interaktywnych animacji HTML5 (pauza, suwak, predkosc, zoom)
python3 plotting/animate.py

# Opcjonalnie rowniez animacje GIF:
python3 plotting/animate.py --format all
```

Wygenerowane pliki wynikowe w podkatalogu `output/<tryb>_<timestamp>/`:
- `qc_timeseries.csv` — przebieg $q_c(t)$, `GCC(q_c)`, `SGCC(q_c)`, średniego $r_{ij}$ i liczby zatorów w czasie,
- `phase_transitions.csv` — pełne krzywe $G(q)$ i $SG(q)$ dla każdego okna czasowego,
- `bottlenecks.csv` — wykryte wąskie gardła w poszczególnych minutach,
- `bottleneck_summary.csv` — ranking odcinków według częstości występowania jako wąskie gardło,
- `edge_vmax.csv` — porównanie `speed_limit_kmh` i wyznaczonego 95. percentyla prędkości dla każdej krawędzi,
- `plots/` — wykresy i animacje pogrupowane tematycznie w podkatalogach:
  - `A_time_evolution/` — `qc_evolution.png`, `mean_r_ij_evolution.png`, `clusters_at_qc_evolution.png`, `congested_edges_evolution.png`, `qc_comparison_vmax.png`,
  - `B_phase_transitions/` — `phase_transition_t45min.png`, `phase_transition_t95min.png`, `phase_transition_t220min.png`,
  - `C_bottlenecks/` — `bottlenecks_zipf.png`, `bottlenecks_top15.png`, `bottlenecks_temporal_evolution.png`, `wroclaw_bottlenecks_map.png`,
  - `D_interactive/` — `network_percolation_evolution.html`, `percolation_sweep.html` (oraz opcjonalnie pliki `.gif` dla `--format all`).

---

## 6. Status Zadań

- [x] **Artykuł źródłowy**: Analiza teoretyczna i przegląd metodologii (`source_article/`).
- [x] **Struktura katalogów**: Foldery `data/`, `include/`, `src/`, `tests/`, `plotting/`, `output*/`.
- [x] **Model sieci drogowej**: Parser JSON/CSV, filtrowanie `connector`, obsługa `percentile95` i `speed_limit`.
- [x] **Symulacja dynamiczna i SCC**: Iteracyjny algorytm Tarjana dla wszystkich 330 okien czasowych.
- [x] **Identyfikacja wąskich gardeł i wizualizacja**: Wykrywanie mostów krytycznych na progu $q_c$ oraz mapa i wykresy ewolucji w czasie.
- [x] **Weryfikacja modelu i testy**: Katalog `tests/` z testami granicznymi, sanity checkami i analizą wpływu parametrów na sieci syntetycznej (`tests/README.md`).
