# Fizyka Systemów Złożonych - PWR (Semestr 2)

Repozytorium projektów z przedmiotu Fizyka Systemów Złożonych na Politechnice Wrocławskiej.

## Projekty:
- [`site_percolation`](site_percolation/): Symulacja Monte Carlo perkolacji węzłów na siatce 2D metodą rozprzestrzeniania się pożaru (*The Burning Method*). Próg numeryczny $p_c \approx 0.592746$.
- [`bond_percolation`](bond_percolation/): Symulacja Monte Carlo perkolacji krawędziowej na siatce 2D metodą rozprzestrzeniania się pożaru (*The Burning Method*). Ścisły próg analityczny $p_c = 0.500000$.

### Szybki start:
```bash
# Perkolacja węzłów:
make site
make site_run

# Perkolacja krawędziowa:
make bond
make bond_run
```
Szczegółowa dokumentacja znajduje się w katalogach poszczególnych modułów:
- [`site_percolation/README.md`](site_percolation/README.md)
- [`bond_percolation/README.md`](bond_percolation/README.md)