# Glowny Makefile repozytorium projektow Fizyki Systemow Zlozonych
# Deleguje wywolania do poszczegolnych symulatorow

.PHONY: all clean distclean help site site_run site_clean bond bond_run bond_clean

all: site bond

site:
	$(MAKE) -C site_percolation all

site_run:
	$(MAKE) -C site_percolation run

site_clean:
	$(MAKE) -C site_percolation clean

bond:
	$(MAKE) -C bond_percolation all

bond_run:
	$(MAKE) -C bond_percolation run

bond_clean:
	$(MAKE) -C bond_percolation clean

clean:
	$(MAKE) -C site_percolation clean
	$(MAKE) -C bond_percolation clean

distclean:
	$(MAKE) -C site_percolation distclean
	$(MAKE) -C bond_percolation distclean

help:
	@echo "Dostepne cele w glownym repozytorium:"
	@echo "  make               - Kompiluje oba projekty (site_percolation i bond_percolation)"
	@echo "  make site          - Kompiluje perkolacje wezlow"
	@echo "  make site_run      - Uruchamia perkolacje wezlow"
	@echo "  make bond          - Kompiluje perkolacje krawedziowa"
	@echo "  make bond_run      - Uruchamia perkolacje krawedziowa"
	@echo "  make clean         - Czysci pliki kompilacji w obu projektach"
	@echo "  make distclean     - Czysci pliki kompilacji i foldery z wynikami"
