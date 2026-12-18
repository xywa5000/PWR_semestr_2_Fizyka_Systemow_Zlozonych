#include "Config.h"
#include "PercolationAnalyzer.h"
#include "TrafficNetwork.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::string resolveFixturePath(const std::string& filename) {
    const fs::path fromModuleRoot = fs::path("tests") / "fixtures" / filename;
    if (fs::exists(fromModuleRoot)) {
        return fromModuleRoot.string();
    }
    const fs::path fromTestsDir = fs::path("fixtures") / filename;
    if (fs::exists(fromTestsDir)) {
        return fromTestsDir.string();
    }
    throw std::runtime_error("Nie znaleziono pliku testowego: " + filename);
}

Config makeBaseConfig() {
    Config cfg;
    cfg.network_json_path = resolveFixturePath("synthetic_bridge_network.json");
    cfg.metrics_csv_path = resolveFixturePath("synthetic_bridge_metrics.csv");
    cfg.vmax_mode = VmaxMode::PERCENTILE_95;
    cfg.dq = 0.01;
    cfg.exclude_connectors = true;
    cfg.clamp_r_to_one = true;
    cfg.jam_density_threshold = 0.35;
    cfg.vehicle_length_m = 7.0;
    cfg.bottleneck_min_ratio = 0.5;
    cfg.use_timestamp_dir = false;
    cfg.save_phase_transitions = false;
    return cfg;
}

void buildAndValidateNetwork(const Config& cfg, TrafficNetwork& net) {
    std::string err;
    if (!cfg.validate(err)) {
        throw std::runtime_error("Niepoprawna konfiguracja testowa: " + err);
    }
    if (!net.buildFromFiles(cfg, err)) {
        throw std::runtime_error("Blad ladowania sieci testowej: " + err);
    }
}

void expectTrue(bool cond, const std::string& msg) {
    if (!cond) {
        throw std::runtime_error(msg);
    }
}

void expectEqInt(int actual, int expected, const std::string& label) {
    if (actual != expected) {
        std::ostringstream oss;
        oss << label << ": oczekiwano " << expected << ", otrzymano " << actual;
        throw std::runtime_error(oss.str());
    }
}

void expectNear(double actual, double expected, double tol, const std::string& label) {
    if (std::fabs(actual - expected) > tol) {
        std::ostringstream oss;
        oss << label << ": oczekiwano " << expected << " (+/- " << tol
            << "), otrzymano " << actual;
        throw std::runtime_error(oss.str());
    }
}

bool containsEdgeId(const TrafficNetwork& net,
                    const std::vector<BottleneckRecord>& bottlenecks,
                    const std::string& edgeId) {
    const auto& edges = net.edges();
    for (const auto& rec : bottlenecks) {
        if (rec.edge_idx >= 0 && rec.edge_idx < static_cast<int>(edges.size()) &&
            edges[rec.edge_idx].id == edgeId) {
            return true;
        }
    }
    return false;
}

// -----------------------------------------------------------------------------
// 1. TEST GRANICZNY: brak kongestii (ruch swobodny, r_ij = 1.0 na calej sieci)
// -----------------------------------------------------------------------------
void testBoundaryFreeFlow() {
    Config cfg = makeBaseConfig();
    TrafficNetwork net;
    buildAndValidateNetwork(cfg, net);

    expectEqInt(net.numNodes(), 8, "Liczba wezlow bez konektorow");
    expectEqInt(net.numEdges(), 10, "Liczba krawedzi bez konektorow");
    expectEqInt(net.numBuckets(), 4, "Liczba okien czasowych");

    PercolationAnalyzer analyzer(net, cfg);
    TimestampAnalysis res = analyzer.analyzeBucket(0); // Okno 0: wszystkie krawedzie r_ij = 1.0

    expectNear(res.mean_r_ij, 1.0, 1e-9, "Srednie r_ij w ruchu swobodnym");
    expectEqInt(res.congested_edges_count, 0, "Liczba zakorkowanych krawedzi w ruchu swobodnym");
    expectEqInt(res.sgcc_at_qc, 0, "SGCC w ruchu swobodnym (jeden pelny komponent)");
    expectTrue(res.bottlenecks.empty(), "Brak waskich gardel przy braku rozpadu sieci");

    for (const auto& pt : res.phase_curve) {
        expectEqInt(pt.active_edges, 10, "Wszystkie krawedzie aktywne w calym zakresie q");
        expectEqInt(pt.gcc_size, 8, "GCC stale rowne N=8 w ruchu swobodnym");
        expectEqInt(pt.sgcc_size, 0, "SGCC stale rowne 0 w ruchu swobodnym");
        expectEqInt(pt.num_scc, 1, "Jeden SCC w calym zakresie q");
    }
}

// -----------------------------------------------------------------------------
// 2. TEST GRANICZNY: calkowity paraliz sieci (exited=0 + duza gestosc -> r_ij = 0)
// -----------------------------------------------------------------------------
void testBoundaryTotalGridlock() {
    Config cfg = makeBaseConfig();
    TrafficNetwork net;
    buildAndValidateNetwork(cfg, net);

    PercolationAnalyzer analyzer(net, cfg);
    TimestampAnalysis res = analyzer.analyzeBucket(2); // Okno 2: wszystkie realne krawedzie w zatorze

    expectNear(res.mean_r_ij, 0.0, 1e-9, "Srednie r_ij przy calkowitym paralizu");
    expectEqInt(res.congested_edges_count, 10, "Wszystkie 10 krawedzi w zatorze");
    expectNear(res.q_c, 0.01, 1e-9, "Prog krytyczny q_c przy calkowitym paralizu");
    expectEqInt(res.gcc_at_qc, 1, "GCC przy q_c w paralizu (izolowane wierzcholki)");
    expectEqInt(res.sgcc_at_qc, 1, "SGCC przy q_c w paralizu");

    expectTrue(res.phase_curve.size() >= 2, "Krzywa fazowa ma co najmniej 2 punkty");
    expectEqInt(res.phase_curve[0].gcc_size, 8, "Przy q=0.0 wszystkie krawedzie spelniaja r>=0");
    expectEqInt(res.phase_curve[1].active_edges, 0, "Przy q=0.01 brak aktywnych krawedzi");
    expectEqInt(res.phase_curve[1].num_scc, 8, "Przy q=0.01 kazdy wezel jest osobnym SCC");
}

// -----------------------------------------------------------------------------
// 3. TEST GRANICZNY: syntetyczny graf (2 klastry + most) - weryfikacja q_c i mostow
// -----------------------------------------------------------------------------
void testBoundarySyntheticBridgeAndBottlenecks() {
    Config cfg = makeBaseConfig();
    TrafficNetwork net;
    buildAndValidateNetwork(cfg, net);

    PercolationAnalyzer analyzer(net, cfg);
    TimestampAnalysis res = analyzer.analyzeBucket(1); // Okno 1: klastry r=0.90, most r=0.472

    // 8 krawedzi w klastrach po 0.90 + 2 krawedzie mostowe po 0.472 => mean = 8.144 / 10 = 0.8144
    expectNear(res.mean_r_ij, 0.8144, 1e-6, "Analityczna srednia r_ij w oknie 1");
    expectEqInt(res.congested_edges_count, 2, "Tylko 2 krawedzie mostowe maja r_ij < 0.5");
    expectNear(res.q_c, 0.48, 1e-9, "Analityczny prog krytyczny q_c ponad mostem (0.472 -> 0.48)");
    expectEqInt(res.gcc_below_qc, 8, "GCC tuz ponizej q_c (polaczone klastry)");
    expectEqInt(res.gcc_at_qc, 4, "GCC w punkcie q_c (rozpad na dwa klastry po 4 wezly)");
    expectEqInt(res.sgcc_at_qc, 4, "SGCC w punkcie q_c (drugi klaster ma 4 wezly)");

    expectEqInt(static_cast<int>(res.bottlenecks.size()), 2,
                "Dokladnie 2 krawedzie mostowe zidentyfikowane jako waskie gardla");
    expectTrue(containsEdgeId(net, res.bottlenecks, "E_BRIDGE_AB"), "Wykryto most A->B");
    expectTrue(containsEdgeId(net, res.bottlenecks, "E_BRIDGE_BA"), "Wykryto most B->A");

    for (const auto& bn : res.bottlenecks) {
        expectNear(bn.r_ij, 0.472, 1e-6, "r_ij krawedzi mostowej");
        expectEqInt(bn.delta_gcc_remove, 4, "Usuniecie jednego kierunku mostu z G_{q_c-dq} redukuje GCC o 4");
        expectTrue(bn.bridges_distinct_scc_at_qc, "Most laczy rozlaczne SCC w punkcie q_c");
    }
}

// -----------------------------------------------------------------------------
// 4. SANITY CHECK: monotonicznosc krzywych perkolacji oraz korelacja ze stanem ruchu
// -----------------------------------------------------------------------------
void testSanityInvariantsAcrossBuckets() {
    Config cfg = makeBaseConfig();
    TrafficNetwork net;
    buildAndValidateNetwork(cfg, net);

    PercolationAnalyzer analyzer(net, cfg);
    std::vector<TimestampAnalysis> allResults;
    for (int b = 0; b < net.numBuckets(); ++b) {
        TimestampAnalysis res = analyzer.analyzeBucket(b);
        expectTrue(!res.phase_curve.empty(), "Niepusta krzywa fazowa");

        for (size_t i = 0; i < res.phase_curve.size(); ++i) {
            const auto& cur = res.phase_curve[i];
            expectTrue(cur.gcc_size >= 1 && cur.gcc_size <= net.numNodes(),
                       "GCC w granicach [1, N]");
            expectTrue(cur.sgcc_size >= 0 && cur.sgcc_size <= cur.gcc_size,
                       "SGCC <= GCC");
            expectTrue(cur.num_scc >= 1 && cur.num_scc <= net.numNodes(),
                       "Liczba SCC w granicach [1, N]");

            if (i > 0) {
                const auto& prev = res.phase_curve[i - 1];
                expectTrue(cur.active_edges <= prev.active_edges,
                           "Liczba aktywnych krawedzi musi byc nierosnaca wzgledem q");
                expectTrue(cur.gcc_size <= prev.gcc_size,
                           "GCC(q) musi byc nierosnace wzgledem q");
                expectTrue(cur.num_scc >= prev.num_scc,
                           "Liczba SCC musi byc niemalejaca wzgledem q");
            }
        }
        allResults.push_back(std::move(res));
    }

    // Porzadkowanie miedzy oknami: swobodny (0) > czesciowy korek (1) > calkowity paraliz (2)
    expectTrue(allResults[0].mean_r_ij > allResults[1].mean_r_ij,
               "Spadek sredniego r_ij przy narastaniu kongestii");
    expectTrue(allResults[1].mean_r_ij > allResults[2].mean_r_ij,
               "Dalszy spadek sredniego r_ij w paralizu");
    expectTrue(allResults[1].q_c > allResults[2].q_c,
               "Silniejszy zator obniza prog krytyczny q_c");
}

// -----------------------------------------------------------------------------
// 5. WPLYW JEDNEGO PARAMETRU (ceteris paribus): vmax_mode, dq, jam_density, connectors
// -----------------------------------------------------------------------------
void testSensitivityVmaxMode() {
    Config cfgP95 = makeBaseConfig();
    cfgP95.vmax_mode = VmaxMode::PERCENTILE_95;
    TrafficNetwork netP95;
    buildAndValidateNetwork(cfgP95, netP95);
    TimestampAnalysis resP95 = PercolationAnalyzer(netP95, cfgP95).analyzeBucket(1);

    Config cfgLimit = makeBaseConfig();
    cfgLimit.vmax_mode = VmaxMode::SPEED_LIMIT;
    TrafficNetwork netLimit;
    buildAndValidateNetwork(cfgLimit, netLimit);
    TimestampAnalysis resLimit = PercolationAnalyzer(netLimit, cfgLimit).analyzeBucket(1);

    // Most ma speed_limit=60 km/h przy obserwowanym p95=50 km/h: r spada z 0.472 do 23.6/60=0.3933
    expectNear(resP95.q_c, 0.48, 1e-9, "q_c w trybie percentile95");
    expectNear(resLimit.q_c, 0.40, 1e-9, "q_c w trybie speed_limit");
    expectTrue(resLimit.q_c < resP95.q_c,
               "Tryb speed_limit obniza q_c, gdy ruch swobodny jest wolniejszy od limitu");
}

void testSensitivityDqResolution() {
    const std::vector<double> dqs = {0.05, 0.01, 0.005};
    const std::vector<double> expectedQcs = {0.50, 0.48, 0.475};

    for (size_t i = 0; i < dqs.size(); ++i) {
        Config cfg = makeBaseConfig();
        cfg.dq = dqs[i];
        TrafficNetwork net;
        buildAndValidateNetwork(cfg, net);
        TimestampAnalysis res = PercolationAnalyzer(net, cfg).analyzeBucket(1);

        expectNear(res.q_c, expectedQcs[i], 1e-9,
                   "Zbieznosc q_c przy zmianie kroku dq");
        expectTrue(containsEdgeId(net, res.bottlenecks, "E_BRIDGE_AB") &&
                   containsEdgeId(net, res.bottlenecks, "E_BRIDGE_BA"),
                   "Stabilnosc wykrycia waskich gardel niezaleznie od dq");
    }
}

void testSensitivityJamDensityThreshold() {
    Config cfgStrict = makeBaseConfig();
    cfgStrict.jam_density_threshold = 0.35;
    TrafficNetwork netStrict;
    buildAndValidateNetwork(cfgStrict, netStrict);
    TimestampAnalysis resStrict = PercolationAnalyzer(netStrict, cfgStrict).analyzeBucket(2);

    Config cfgLoose = makeBaseConfig();
    cfgLoose.jam_density_threshold = 0.80;
    TrafficNetwork netLoose;
    buildAndValidateNetwork(cfgLoose, netLoose);
    TimestampAnalysis resLoose = PercolationAnalyzer(netLoose, cfgLoose).analyzeBucket(2);

    // W oknie 2 zajetosc wynosi 0.59-0.70 pojemnosci: prog 0.35 klasyfikuje korek, 0.80 traktuje jako pusta droge
    expectEqInt(resStrict.congested_edges_count, 10, "Prog 0.35 wykrywa 10 zakorkowanych drog");
    expectEqInt(resLoose.congested_edges_count, 0, "Prog 0.80 nie klasyfikuje zadnej drogi jako zator");
    expectNear(resStrict.q_c, 0.01, 1e-9, "Zator przy progu 0.35 daje q_c = 0.01");
    expectEqInt(resLoose.sgcc_at_qc, 0, "Przy progu 0.80 siec blednie pozostaje w pelni spojna");
}

void testSensitivityExcludeConnectors() {
    Config cfgReal = makeBaseConfig();
    cfgReal.exclude_connectors = true;
    TrafficNetwork netReal;
    buildAndValidateNetwork(cfgReal, netReal);
    TimestampAnalysis resReal = PercolationAnalyzer(netReal, cfgReal).analyzeBucket(1);

    Config cfgWithConn = makeBaseConfig();
    cfgWithConn.exclude_connectors = false;
    TrafficNetwork netWithConn;
    buildAndValidateNetwork(cfgWithConn, netWithConn);
    TimestampAnalysis resWithConn = PercolationAnalyzer(netWithConn, cfgWithConn).analyzeBucket(1);

    expectEqInt(netReal.numNodes(), 8, "Bez konektorow: 8 realnych wezlow");
    expectEqInt(netWithConn.numNodes(), 9, "Z konektorami: 9 wezlow (z CENTROID_1)");
    expectNear(resReal.q_c, 0.48, 1e-9, "Bez konektorow rozpad zachodzi na moscie przy q_c=0.48");
    expectNear(resWithConn.q_c, 0.91, 1e-9, "Konektor tworzy wirtualny objazd i przesuwa q_c na 0.91");
    expectTrue(!containsEdgeId(netWithConn, resWithConn.bottlenecks, "E_BRIDGE_AB"),
               "Wirtualny objazd przez centroid ukrywa prawdziwe waskie gardlo mostowe");
}

struct TestCase {
    std::string name;
    void (*fn)();
};

} // namespace

int main() {
    const std::vector<TestCase> tests = {
        {"1. Test graniczny: ruch swobodny (r_ij = 1.0)", testBoundaryFreeFlow},
        {"2. Test graniczny: calkowity paraliz sieci (r_ij = 0.0)", testBoundaryTotalGridlock},
        {"3. Test graniczny: syntetyczny most i waskie gardla", testBoundarySyntheticBridgeAndBottlenecks},
        {"4. Sanity check: monotonicznosc krzywych i spojnosc miedzy oknami", testSanityInvariantsAcrossBuckets},
        {"5a. Wplyw parametru: vmax_mode (percentile95 vs speed_limit)", testSensitivityVmaxMode},
        {"5b. Wplyw parametru: krok progowy dq (0.05 -> 0.01 -> 0.005)", testSensitivityDqResolution},
        {"5c. Wplyw parametru: jam_density_threshold (0.35 vs 0.80)", testSensitivityJamDensityThreshold},
        {"5d. Wplyw parametru: exclude_connectors (true vs false)", testSensitivityExcludeConnectors}
    };

    int passed = 0;
    int failed = 0;

    std::cout << "=== Weryfikacja modelu perkolacji sieci drogowej (testy syntetyczne) ===\n";
    for (const auto& tc : tests) {
        try {
            tc.fn();
            std::cout << "[PASS] " << tc.name << "\n";
            ++passed;
        } catch (const std::exception& ex) {
            std::cout << "[FAIL] " << tc.name << "\n       Przyczyna: " << ex.what() << "\n";
            ++failed;
        }
    }

    std::cout << "--------------------------------------------------------------------------\n";
    std::cout << "Podsumowanie: " << passed << "/" << tests.size() << " testow zaliczonych";
    if (failed > 0) {
        std::cout << " (" << failed << " niepowodzen)";
    }
    std::cout << ".\n";

    return (failed == 0) ? 0 : 1;
}
