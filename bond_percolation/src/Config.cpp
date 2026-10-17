#include "Config.h"
#include <iostream>

// ==============================================================================
// SZKIELET MODULU Config (Perkolacja Krawedziowa)
// Implementacja zostanie uzupelniona w kolejnym etapie.
// ==============================================================================

bool Config::loadFromFile(const std::string& filename) {
    (void)filename;
    // TODO:
    // 1. Otworzyc plik konfiguracyjny (format klucz = wartosc).
    // 2. Sparsowac linie ignorujac komentarze (#).
    // 3. Wczytac pola: width, height, probability_p, num_rounds, output_base_dir, itp.
    // 4. Sparsowac zakresy dla p, width, height.
    std::cout << "[Config] (Szkielet) Ladowanie konfiguracji z: " << filename << "\n";
    return true;
}

bool Config::validate() const {
    // TODO:
    // 1. Sprawdzic czy width > 0 i height > 0.
    // 2. Sprawdzic czy p miesci sie w [0.0, 1.0].
    // 3. Sprawdzic czy num_rounds > 0.
    return true;
}

std::vector<ExperimentPoint> Config::generateExperimentPoints() const {
    std::vector<ExperimentPoint> points;
    // TODO: Wygenerowac iloczyn kartezjanski dla p_values, width_values, height_values.
    ExperimentPoint pt;
    pt.point_id = 1;
    pt.width = 100;
    pt.height = 100;
    pt.p = 0.50;
    points.push_back(pt);
    return points;
}

void Config::print(std::ostream& os) const {
    os << "========================================\n";
    os << " Konfiguracja Symulacji (Bond Percolation)\n";
    os << "========================================\n";
    os << " (Szkielet konfiguracji gotowy do wdrozenia)\n";
}

bool Config::setupOutputDirectories() {
    // TODO: Utworzyc katalogi wyjsciowe (output_<timestamp>/grids, itp.)
    return true;
}

std::vector<double> Config::parseRange(const std::string& str) const {
    (void)str;
    // TODO: Obsluga formatu start : stop : krok
    return {0.50};
}

std::vector<int> Config::parseIntRange(const std::string& str) const {
    (void)str;
    // TODO: Obsluga formatu start : stop : krok dla liczb calkowitych
    return {100};
}
