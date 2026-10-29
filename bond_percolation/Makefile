# ==============================================================================
# Makefile dla symulacji Monte Carlo perkolacji krawedziowej (Bond Percolation)
# Kompatybilny z Linux / WSL oraz kompilatorem g++ (C++17)
# ==============================================================================

CXX      := g++
CXXFLAGS := -std=c++17 -O3 -Wall -Wextra -pedantic -Iinclude
LDFLAGS  := 

# Katalogi
SRCDIR   := src
INCDIR   := include
OBJDIR   := obj
OUTDIR   := output

# Pliki zrodlowe i obiektowe
SRCS     := $(wildcard $(SRCDIR)/*.cpp)
OBJS     := $(patsubst $(SRCDIR)/%.cpp, $(OBJDIR)/%.o, $(SRCS))
TARGET   := bond_percolation_sim

# Cele pomocnicze
.PHONY: all clean distclean run run_quick plot plot_all debug help

all: $(TARGET)

$(TARGET): $(OBJS)
	@echo "[LINK] Konsolidacja programu: $@"
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)
	@echo "[DONE] Kompilacja zakonczona sukcesem: ./$@"

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(OBJDIR)
	@echo "[CXX]  Kompilacja: $<"
	$(CXX) $(CXXFLAGS) -c $< -o $@

debug: CXXFLAGS := -std=c++17 -g -O0 -Wall -Wextra -pedantic -Iinclude
debug: clean $(TARGET)

run: $(TARGET)
	@echo "[RUN] Uruchamianie symulacji krawedziowej z config.txt..."
	./$(TARGET) config.txt

run_quick: $(TARGET)
	@echo "[RUN] Uruchamianie szybkiego testu z config_quick.txt..."
	./$(TARGET) config_quick.txt

plot:
	@echo "[PLOT] Generowanie wykresow i map sieci..."
	python3 visualize.py

plot_all:
	@echo "[PLOT] Generowanie wszystkich wykresow i pelnej galerii siatek..."
	python3 visualize.py --all

clean:
	@echo "[CLEAN] Usuwanie plikow obiektowych i programu..."
	rm -rf $(OBJDIR) $(TARGET)

distclean: clean
	@echo "[DISTCLEAN] Usuwanie katalogow wyjsciowych z danymi oraz znacznikow..."
	rm -rf $(OUTDIR) output_* latest_run.txt output_latest

help:
	@echo "Dostepne cele Makefile (bond_percolation):"
	@echo "  make            - Kompiluje projekt w trybie zoptymalizowanym (-O3)"
	@echo "  make run        - Kompiluje i uruchamia z domyslnym config.txt"
	@echo "  make run_quick  - Kompiluje i uruchamia z szybkim config_quick.txt"
	@echo "  make plot       - Generuje wykresy analityczne dla najnowszego uruchomienia"
	@echo "  make plot_all   - Generuje komplet wykresow i wszystkie mapy siatek"
	@echo "  make debug      - Kompiluje z symbolami debugowania (-g -O0)"
	@echo "  make clean      - Usuwa pliki .o i binarke"
	@echo "  make distclean  - Usuwa pliki .o, binarke oraz wygenerowane katalogi output/"
	@echo "  make help       - Wyswietla te pomoc"
