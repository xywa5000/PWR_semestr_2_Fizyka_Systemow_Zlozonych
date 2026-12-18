# Testy weryfikacyjne modelu perkolacji sieci drogowej (`tests/`)

Katalog zawiera zautomatyzowany zestaw testów weryfikujących poprawność modelu perkolacji w [traffic_network_percolation](../README.md) na małym, w pełni kontrolowanym grafie syntetycznym o wynikach policzonych analitycznie.

Zestaw realizuje trzy wymagane obszary weryfikacji:
1. **Testy graniczne (*boundary tests*)** — zachowanie modelu w stanach skrajnych oraz na prostym przypadku o znanym rozwiązaniu dokładnym.
2. **Sanity checki** — niezmienniki matematyczne krzywych perkolacji i spójność kierunków zmian ze stanem ruchu.
3. **Wpływ jednego parametru (*ceteris paribus*)** — izolowana analiza wrażliwości na kluczowe parametry konfiguracyjne (`vmax_mode`, `dq`, `jam_density_threshold`, `exclude_connectors`).

---

## 1. Struktura katalogu

```text
tests/
├── README.md                                  # Dokumentacja zakresu i założeń testów
├── test_percolation.cpp                       # Zestaw 8 testów automatycznych (C++17)
└── fixtures/
    ├── synthetic_bridge_network.json          # Syntetyczny graf: 2 klastry + most + wirtualny centroid
    └── synthetic_bridge_metrics.csv           # 4 okna czasowe o znanych wartościach r_ij(t)
```

---

## 2. Syntetyczny graf testowy (`fixtures/synthetic_bridge_network.json`)

Sieć składa się z **8 rzeczywistych skrzyżowań** podzielonych na dwa spójne cykle (klastry) po 4 węzły oraz **dwukierunkowego mostu krytycznego** łączącego oba klastry. Dodatkowo zawiera 1 wirtualny węzeł `CENTROID_1` z krawędziami typu `connector`, aby umożliwić testowanie opcji `exclude_connectors`.

```text
      [A4] <─── [A3]                   [B3] ───> [B4]
       │         ▲                      ▲         │
       ▼         │   E_BRIDGE_AB (r=0.472) │      ▼
      [A1] ───> [A2] ═════════════════> [B1] <── [B2]
                 ▲    E_BRIDGE_BA       │
                 └──────────────────────┘
                     (r=0.472 w oknie 1)

  + opcjonalny objazd wirtualny (highway="connector"):
    [A1] <───> [CENTROID_1] <───> [B1]
```

### Parametry odcinków i 4 okna czasowe (`synthetic_bridge_metrics.csv`)

* Odcinki w klastrach (`E_A1_A2`...`E_B4_B1`): długość $100\text{ m}$, `speed_limit_kmh = 50`.
* Most (`E_BRIDGE_AB`, `E_BRIDGE_BA`): długość $118\text{ m}$, `speed_limit_kmh = 60` (celowo wyższy niż osiągane w ruchu swobodnym $50\text{ km/h}$, aby odróżnić tryby `percentile95` i `speed_limit`).
* W oknach `0` i `3` wszystkie krawędzie poruszają się z prędkością $50\text{ km/h}$, dzięki czemu wyznaczony 95. percentyl prędkości dla każdej drogi wynosi dokładnie $v_{ij}^{\max} = 50.0\text{ km/h}$.

| Okno | Czas $[s]$ | Scenariusz ruchu | Wartości $r_{ij}$ (tryb `percentile95`) | Oczekiwany wynik analityczny |
| :--- | :--- | :--- | :--- | :--- |
| **0** | `0–60` | Ruch swobodny (brak korków) | Wszystkie krawędzie: $r_{ij} = 1.0$ | `GCC(q) = 8`, `SGCC(q) = 0` dla całego $q \in [0, 1]$, brak wąskich gardeł |
| **1** | `60–120` | Kongestia na moście | Klastry: $r = 0.90$ ($45\text{ km/h}$)<br>Most: $r = 0.472$ ($23.6\text{ km/h}$) | Rozpad dokładnie na moście przy $q_c = 0.48$ (`GCC`: $8 \to 4$, `SGCC` $= 4$), dokładnie 2 wąskie gardła (`E_BRIDGE_AB`, `E_BRIDGE_BA`) z $\Delta\text{GCC}_{\text{remove}} = 4$ |
| **2** | `120–180` | Całkowity paraliż (`exited = 0`) | Brak wyjazdów, zajętość $0.59\text{–}0.70$ pojemności $\ge 0.35 \Rightarrow r_{ij} = 0.0$ | Przy $q = 0.0$: `GCC = 8`; już przy $q = 0.01$: `GCC = 1`, `num_scc = 8`, $q_c = 0.01$ |
| **3** | `180–240` | Powrót do ruchu swobodnego | Wszystkie krawędzie: $r_{ij} = 1.0$ | Pełna odbudowa spójności (`GCC = 8`), utrzymuje $v_{ij}^{\max,\text{p95}} = 50\text{ km/h}$ |

---

## 3. Opis poszczególnych testów

| Nr | Nazwa testu | Kategoria | Co dokładnie sprawdza |
| :--- | :--- | :--- | :--- |
| **1** | `testBoundaryFreeFlow` | Test graniczny | Brak fałszywych rozpadów i wąskich gardeł przy $r_{ij} = 1.0$; stałe `GCC = 8`, `SGCC = 0`, `num_scc = 1` w całym przedziale $q \in [0, 1]$. |
| **2** | `testBoundaryTotalGridlock` | Test graniczny | Poprawna obsługa `exited_vehicles == 0` przy dużej zajętości ($r_{ij} = 0.0$): przejście z `GCC = 8` przy $q=0$ do pełnej fragmentacji (`GCC = 1`, `num_scc = 8`) przy $q_c = 0.01$. |
| **3** | `testBoundarySyntheticBridgeAndBottlenecks` | Test graniczny (analityczny) | Zgodność numerycznego wyniku Tarjana i detektora wąskich gardeł z wyliczeniem ręcznym w oknie 1: średnie $r_{ij} = 0.8144$, $q_c = 0.48$, rozpad `8 -> 4 + 4` oraz wykrycie pary skierowanych krawędzi mostowych (`E_BRIDGE_AB`, `E_BRIDGE_BA`). |
| **4** | `testSanityInvariantsAcrossBuckets` | Sanity check | Niezmienniki dla wszystkich okien i progów $q$: `active_edges(q)` oraz `GCC(q)` są nierosnące, `num_scc(q)` jest niemalejące, `SGCC <= GCC`, a wzrost zatorów obniża zarówno $\langle r_{ij} \rangle$, jak i $q_c$. |
| **5a** | `testSensitivityVmaxMode` | Wpływ parametru (`vmax_mode`) | Przełączenie z `percentile95` na `speed_limit` (gdzie most ma limit $60\text{ km/h}$ przy $v_{p95}=50\text{ km/h}$) obniża $r_{\text{most}}$ do $0.3933$ i przesuwa próg krytyczny z $q_c = 0.48$ na $q_c = 0.40$. |
| **5b** | `testSensitivityDqResolution` | Wpływ parametru (`dq`) | Badanie zbieżności dla kroków `0.05 -> 0.01 -> 0.005`: wyznaczone $q_c$ zbiega do analitycznego $0.472^+$ (`0.50 -> 0.48 -> 0.475`), a zbiór wąskich gardeł pozostaje niezmienny. |
| **5c** | `testSensitivityJamDensityThreshold` | Wpływ parametru (`jam_density_threshold`) | W oknie 2 (zajętość $0.59\text{–}0.70$) domyślny próg `0.35` poprawnie wykrywa pełny zator ($q_c = 0.01$), natomiast zawyżony próg `0.80` błędnie klasyfikuje stojące pojazdy jako ruch swobodny (`SGCC = 0`). |
| **5d** | `testSensitivityExcludeConnectors` | Wpływ parametru (`exclude_connectors`) | Pozostawienie krawędzi `connector` (`false`) tworzy sztuczny objazd przez `CENTROID_1`, zawyża `GCC(0)` z 8 do 9, przesuwa $q_c$ z $0.48$ na $0.91$ i ukrywa rzeczywiste wąskie gardło mostowe. |

---

## 4. Uruchamianie testów

### Linux / WSL / MSYS2 (przez `Makefile`)
Z poziomu katalogu `traffic_network_percolation/`:

```bash
make test
```

> **Uwaga przy przełączaniu się między Windows (MinGW) a WSL:** jeśli wcześniej kompilowałeś projekt pod Windows (w `obj/` znajdują się pliki `.o` dla Windows) albo w `tests/` została binarka z innego środowiska, uruchom raz `make clean && make test`.

### Windows PowerShell (bezpośrednio przez `g++`)
Z poziomu katalogu `traffic_network_percolation/`:

```powershell
g++ -std=c++17 -O2 -Wall -Wextra -pedantic -Iinclude src/Config.cpp src/JsonNetworkParser.cpp src/TrafficNetwork.cpp src/PercolationAnalyzer.cpp tests/test_percolation.cpp -o tests/test_percolation.exe
.\tests\test_percolation.exe
```
