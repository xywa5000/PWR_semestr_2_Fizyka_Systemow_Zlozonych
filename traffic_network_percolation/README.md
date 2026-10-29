# Perkolacja w Dynamicznych Sieciach Ruchu Drogowego (Traffic Network Percolation)

Moduł badawczy w ramach przedmiotu **Fizyka Systemów Złożonych** (PWR, semestr 2).

Katalog poświęcony analizie i implementacji zjawiska perkolacji w rzeczywistych i syntetycznych dynamicznych sieciach ruchu drogowego z ewoluującymi wąskimi gardłami (*evolving critical bottlenecks*).

---

## 1. Artykuł Bazowy

Projekt opiera się na przełomowej publikacji:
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

## 3. Planowane Zadania i Struktura Projektu

- [x] **Artykuł źródłowy**: Analiza teoretyczna i przegląd metodologii (katalog `source_article/`).
- [ ] **Model sieci drogowej**: Reprezentacja grafowa węzłów (skrzyżowań) i krawędzi (odcinków dróg).
- [ ] **Symulacja dynamiczna**: Implementacja dekompozycji sieci na klastry w zależności od parametru $q$.
- [ ] **Wykrywanie klastra perkolacyjnego**: Algorytm Hoshena-Kopelmana lub BFS/DFS na składowych spójnych.
- [ ] **Identyfikacja wąskich gardeł**: Analiza mostów (*bridges*) oraz centralności krawędziowej (*edge betweenness*).
