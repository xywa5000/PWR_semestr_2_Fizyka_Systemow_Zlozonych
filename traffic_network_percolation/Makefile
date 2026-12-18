# ==============================================================================
# Makefile dla symulatora perkolacji dynamicznych sieci ruchu drogowego
# Kompatybilny z Linux / WSL / MSYS2 oraz kompilatorem g++ (C++17)
# ==============================================================================

CXX      := g++
CXXFLAGS := -std=c++17 -O3 -Wall -Wextra -pedantic -Iinclude
LDFLAGS  :=

SRCDIR   := src
INCDIR   := include
OBJDIR   := obj
OUTDIR   := output
PYTHON   := $(shell if [ -x .venv/bin/python ]; then echo .venv/bin/python; elif [ -x .venv/Scripts/python.exe ]; then echo .venv/Scripts/python.exe; else echo python3; fi)

SRCS     := $(wildcard $(SRCDIR)/*.cpp)
OBJS     := $(patsubst $(SRCDIR)/%.cpp, $(OBJDIR)/%.o, $(SRCS))
TARGET   := traffic_percolation_sim

CORE_OBJS := $(filter-out $(OBJDIR)/main.o, $(OBJS))
TEST_BIN  := tests/test_percolation

.PHONY: all clean distclean run run_p95 run_limit run_quick test plot animate debug help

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
	@echo "[RUN] Uruchamianie analizy perkolacji z config.txt..."
	./$(TARGET) config.txt

run_p95: $(TARGET)
	@echo "[RUN] Uruchamianie analizy z v_max = 95. percentyl..."
	./$(TARGET) config.txt --vmax-mode percentile95

run_limit: $(TARGET)
	@echo "[RUN] Uruchamianie analizy z v_max = speed_limit..."
	./$(TARGET) config.txt --vmax-mode speed_limit

run_quick: $(TARGET)
	@echo "[RUN] Uruchamianie szybkiego testu z config_quick.txt..."
	./$(TARGET) config_quick.txt

$(TEST_BIN): $(CORE_OBJS) tests/test_percolation.cpp
	@echo "[TEST] Kompilacja testow weryfikacyjnych..."
	$(CXX) $(CXXFLAGS) $(CORE_OBJS) tests/test_percolation.cpp -o $@ $(LDFLAGS)

test: $(TEST_BIN)
	@echo "[TEST] Uruchamianie testow weryfikacyjnych..."
	./$(TEST_BIN)

plot:
	@echo "[PLOT] Generowanie wykresow i mapy sieci..."
	$(PYTHON) plotting/visualize.py

animate:
	@echo "[ANIMATE] Generowanie animacji GIF sieci drogowej..."
	$(PYTHON) plotting/animate.py

clean:
	@echo "[CLEAN] Usuwanie plikow obiektowych i programu..."
	rm -rf $(OBJDIR) $(TARGET) $(TARGET).exe $(TEST_BIN) $(TEST_BIN).exe

distclean: clean
	@echo "[DISTCLEAN] Usuwanie katalogow wyjsciowych z danymi oraz znacznikow..."
	rm -rf $(OUTDIR) output_* latest_run.txt

help:
	@echo "Dostepne cele Makefile (traffic_network_percolation):"
	@echo "  make            - Kompiluje projekt w trybie zoptymalizowanym (-O3)"
	@echo "  make run        - Kompiluje i uruchamia analize wedlug config.txt"
	@echo "  make run_p95    - Uruchamia analize w trybie v_max = 95. percentyl"
	@echo "  make run_limit  - Uruchamia analize w trybie v_max = speed_limit z JSON"
	@echo "  make run_quick  - Szybki test (30 timestampow)"
	@echo "  make test       - Kompiluje i uruchamia testy weryfikacyjne (tests/)"
	@echo "  make plot       - Generuje wykresy i wizualizacje przestrzenne (plotting/visualize.py)"
	@echo "  make debug      - Kompiluje z symbolami debugowania (-g -O0)"
	@echo "  make clean      - Usuwa pliki .o i binarke"
	@echo "  make distclean  - Usuwa pliki .o, binarke oraz katalogi wynikowe"
