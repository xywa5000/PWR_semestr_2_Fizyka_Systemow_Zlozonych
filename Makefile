# Glowny Makefile repozytorium projektow Fizyki Systemow Zlozonych
# Deleguje wywolania do poszczegolnych symulatorow

.PHONY: all clean distclean help site site_run site_clean site_plot bond bond_run bond_clean bond_plot traffic traffic_run traffic_test traffic_plot traffic_clean

all: site bond traffic

site:
	$(MAKE) -C site_percolation all

site_run:
	$(MAKE) -C site_percolation run

site_plot:
	$(MAKE) -C site_percolation plot

site_clean:
	$(MAKE) -C site_percolation clean

bond:
	$(MAKE) -C bond_percolation all

bond_run:
	$(MAKE) -C bond_percolation run

bond_plot:
	$(MAKE) -C bond_percolation plot

bond_clean:
	$(MAKE) -C bond_percolation clean

traffic:
	$(MAKE) -C traffic_network_percolation all

traffic_run:
	$(MAKE) -C traffic_network_percolation run

traffic_test:
	$(MAKE) -C traffic_network_percolation test

traffic_plot:
	$(MAKE) -C traffic_network_percolation plot

traffic_clean:
	$(MAKE) -C traffic_network_percolation clean

clean:
	$(MAKE) -C site_percolation clean
	$(MAKE) -C bond_percolation clean
	$(MAKE) -C traffic_network_percolation clean

distclean:
	$(MAKE) -C site_percolation distclean
	$(MAKE) -C bond_percolation distclean
	$(MAKE) -C traffic_network_percolation distclean

help:
	@echo "Dostepne cele w glownym repozytorium:"
	@echo "  make               - Kompiluje wszystkie projekty (site, bond, traffic)"
	@echo "  make site          - Kompiluje perkolacje wezlow"
	@echo "  make site_run      - Uruchamia perkolacje wezlow"
	@echo "  make site_plot     - Rysuje wykresy perkolacji wezlow"
	@echo "  make bond          - Kompiluje perkolacje krawedziowa"
	@echo "  make bond_run      - Uruchamia perkolacje krawedziowa"
	@echo "  make bond_plot     - Rysuje wykresy i mapy perkolacji krawedziowej"
	@echo "  make traffic       - Kompiluje symulator perkolacji sieci drogowej"
	@echo "  make traffic_run   - Uruchamia analize perkolacji sieci drogowej"
	@echo "  make traffic_test  - Uruchamia testy weryfikacyjne sieci drogowej"
	@echo "  make traffic_plot  - Rysuje wykresy i mape waskich gardel"
	@echo "  make clean         - Czysci pliki kompilacji we wszystkich projektach"
	@echo "  make distclean     - Czysci pliki kompilacji i foldery z wynikami"
