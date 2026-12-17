#ifndef TRAFFIC_CONFIG_H
#define TRAFFIC_CONFIG_H

#include <iostream>
#include <string>

/**
 * @file Config.h
 * @brief Konfiguracja symulatora perkolacji dynamicznych sieci ruchu drogowego.
 */

enum class VmaxMode {
    PERCENTILE_95,  ///< 95. percentyl predkosci danej drogi z calego okresu pomiarowego (Li et al. 2015)
    SPEED_LIMIT     ///< Limit predkosci z definicji grafu (speed_limit_kmh w pliku JSON)
};

inline std::string vmaxModeToString(VmaxMode mode) {
    switch (mode) {
        case VmaxMode::PERCENTILE_95: return "percentile95";
        case VmaxMode::SPEED_LIMIT:   return "speed_limit";
        default:                      return "percentile95";
    }
}

class Config {
public:
    Config() = default;

    // Sciezki wejsciowe
    std::string network_json_path = "data/wroclaw_simulation_network.json";
    std::string metrics_csv_path  = "data/edge_metrics.csv";

    // Parametry modelu perkolacji
    VmaxMode vmax_mode = VmaxMode::PERCENTILE_95;
    double dq = 0.01;                      ///< Krok parametru progowego q in [0, 1]
    bool exclude_connectors = true;        ///< Czy odfiltrowac krawedzie typu 'connector' (centroidy)
    bool clamp_r_to_one = true;            ///< Czy przycinac r_ij > 1.0 (np. dla 95. percentyla) do 1.0
    double jam_density_threshold = 0.35;   ///< Prog gestosci przy exited_vehicles == 0 uznawany za zator
    double vehicle_length_m = 7.0;         ///< Efektywna dlugosc pojazdu [m] do oceny gestosci zajetosci
    double bottleneck_min_ratio = 0.5;     ///< Minimalny udzial SGCC(q_c) w spadku GCC dla waskiego gardla

    // Filtrowanie przedzialow czasowych (-1 oznacza brak limitu)
    int max_timestamps = -1;               ///< Limit liczby okien czasowych do analizy (-1 = wszystkie)

    // Katalogi i pliki wyjsciowe
    std::string output_base_dir = "output";
    bool use_timestamp_dir = true;
    std::string run_timestamp = "";
    std::string run_output_dir = "";

    std::string qc_timeseries_filename = "qc_timeseries.csv";
    std::string phase_transitions_filename = "phase_transitions.csv";
    std::string bottlenecks_filename = "bottlenecks.csv";
    std::string bottleneck_summary_filename = "bottleneck_summary.csv";
    std::string edge_vmax_filename = "edge_vmax.csv";

    std::string qc_timeseries_path = "";
    std::string phase_transitions_path = "";
    std::string bottlenecks_path = "";
    std::string bottleneck_summary_path = "";
    std::string edge_vmax_path = "";

    bool save_phase_transitions = true;

    bool loadFromFile(const std::string& filepath);
    bool parseCommandLine(int argc, char* argv[], std::string& configPathOut, bool& showHelpOut);
    void initializeRunPaths();
    bool validate(std::string& errorMsg) const;
    void print(std::ostream& os) const;
};

#endif // TRAFFIC_CONFIG_H
