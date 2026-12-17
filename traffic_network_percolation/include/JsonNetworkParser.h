#ifndef JSON_NETWORK_PARSER_H
#define JSON_NETWORK_PARSER_H

#include <string>
#include <vector>

/**
 * @file JsonNetworkParser.h
 * @brief Lekki parser JSON dla pliku wroclaw_simulation_network.json (bez zewnetrznych bibliotek).
 */

struct RawNode {
    std::string id;
    std::string type;
    bool has_traffic_lights = false;
    double lon = 0.0;
    double lat = 0.0;
};

struct RawEdge {
    std::string id;
    std::string from_node;
    std::string to_node;
    std::string name;
    std::string highway;
    double speed_limit_kmh = 50.0;
    double total_length_m = 0.0;
    double part_a_length_m = 0.0;
    int part_a_lanes = 1;
    double part_b_length_m = 0.0;
    int part_b_lanes = 1;
    double start_lon = 0.0;
    double start_lat = 0.0;
    double end_lon = 0.0;
    double end_lat = 0.0;
};

struct RawNetworkData {
    std::string network_name;
    std::vector<RawNode> nodes;
    std::vector<RawEdge> edges;
};

class JsonNetworkParser {
public:
    static bool parseFile(const std::string& filepath, RawNetworkData& outData, std::string& errorMsg);
};

#endif // JSON_NETWORK_PARSER_H
