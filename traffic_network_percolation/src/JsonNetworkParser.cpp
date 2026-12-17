#include "JsonNetworkParser.h"

#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace {

class Cursor {
public:
    explicit Cursor(const std::string& src) : s_(src), pos_(0) {}

    void skipWs() {
        while (pos_ < s_.size() && std::isspace(static_cast<unsigned char>(s_[pos_]))) {
            ++pos_;
        }
    }

    char peek() {
        skipWs();
        return pos_ < s_.size() ? s_[pos_] : '\0';
    }

    bool consume(char c) {
        skipWs();
        if (pos_ < s_.size() && s_[pos_] == c) {
            ++pos_;
            return true;
        }
        return false;
    }

    bool parseString(std::string& out) {
        skipWs();
        if (pos_ >= s_.size() || s_[pos_] != '"') {
            return false;
        }
        ++pos_;
        out.clear();
        while (pos_ < s_.size()) {
            char c = s_[pos_++];
            if (c == '"') {
                return true;
            }
            if (c == '\\') {
                if (pos_ >= s_.size()) return false;
                char esc = s_[pos_++];
                switch (esc) {
                    case '"':  out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/':  out.push_back('/'); break;
                    case 'b':  out.push_back('\b'); break;
                    case 'f':  out.push_back('\f'); break;
                    case 'n':  out.push_back('\n'); break;
                    case 'r':  out.push_back('\r'); break;
                    case 't':  out.push_back('\t'); break;
                    case 'u': {
                        if (pos_ + 4 > s_.size()) return false;
                        unsigned int cp = 0;
                        for (int i = 0; i < 4; ++i) {
                            char h = s_[pos_++];
                            cp <<= 4;
                            if (h >= '0' && h <= '9') cp |= static_cast<unsigned int>(h - '0');
                            else if (h >= 'a' && h <= 'f') cp |= static_cast<unsigned int>(h - 'a' + 10);
                            else if (h >= 'A' && h <= 'F') cp |= static_cast<unsigned int>(h - 'A' + 10);
                            else return false;
                        }
                        appendUtf8(cp, out);
                        break;
                    }
                    default: out.push_back(esc); break;
                }
            } else {
                out.push_back(c);
            }
        }
        return false;
    }

    bool parseNumber(double& out) {
        skipWs();
        if (pos_ >= s_.size()) return false;
        const char* start = s_.c_str() + pos_;
        char* endPtr = nullptr;
        out = std::strtod(start, &endPtr);
        if (endPtr == start) return false;
        pos_ = static_cast<size_t>(endPtr - s_.c_str());
        return true;
    }

    bool parseBool(bool& out) {
        skipWs();
        if (s_.compare(pos_, 4, "true") == 0) {
            pos_ += 4;
            out = true;
            return true;
        }
        if (s_.compare(pos_, 5, "false") == 0) {
            pos_ += 5;
            out = false;
            return true;
        }
        return false;
    }

    bool skipValue() {
        char c = peek();
        if (c == '"') {
            std::string dummy;
            return parseString(dummy);
        }
        if (c == '{') {
            consume('{');
            if (peek() == '}') {
                consume('}');
                return true;
            }
            while (true) {
                std::string k;
                if (!parseString(k)) return false;
                if (!consume(':')) return false;
                if (!skipValue()) return false;
                if (consume(',')) continue;
                if (consume('}')) return true;
                return false;
            }
        }
        if (c == '[') {
            consume('[');
            if (peek() == ']') {
                consume(']');
                return true;
            }
            while (true) {
                if (!skipValue()) return false;
                if (consume(',')) continue;
                if (consume(']')) return true;
                return false;
            }
        }
        if (c == 't' || c == 'f') {
            bool b = false;
            return parseBool(b);
        }
        if (s_.compare(pos_, 4, "null") == 0) {
            pos_ += 4;
            return true;
        }
        double d = 0.0;
        return parseNumber(d);
    }

private:
    static void appendUtf8(unsigned int cp, std::string& out) {
        if (cp <= 0x7F) {
            out.push_back(static_cast<char>(cp));
        } else if (cp <= 0x7FF) {
            out.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }

    const std::string& s_;
    size_t pos_;
};

bool parseCoordPair(Cursor& cur, double& lon, double& lat) {
    if (!cur.consume('[')) return false;
    if (!cur.parseNumber(lon)) return false;
    if (!cur.consume(',')) return false;
    if (!cur.parseNumber(lat)) return false;
    while (cur.peek() == ',') {
        cur.consume(',');
        if (!cur.skipValue()) return false;
    }
    return cur.consume(']');
}

bool parseNodeObject(Cursor& cur, RawNode& node) {
    if (!cur.consume('{')) return false;
    if (cur.peek() == '}') {
        cur.consume('}');
        return true;
    }
    while (true) {
        std::string key;
        if (!cur.parseString(key)) return false;
        if (!cur.consume(':')) return false;

        if (key == "id") {
            if (!cur.parseString(node.id)) return false;
        } else if (key == "type") {
            if (!cur.parseString(node.type)) return false;
        } else if (key == "has_traffic_lights") {
            if (!cur.parseBool(node.has_traffic_lights)) return false;
        } else if (key == "coords") {
            if (!parseCoordPair(cur, node.lon, node.lat)) return false;
        } else {
            if (!cur.skipValue()) return false;
        }

        if (cur.consume(',')) continue;
        if (cur.consume('}')) return true;
        return false;
    }
}

bool parseEdgePart(Cursor& cur, double& lengthM, int& lanes) {
    if (!cur.consume('{')) return false;
    if (cur.peek() == '}') {
        cur.consume('}');
        return true;
    }
    while (true) {
        std::string key;
        if (!cur.parseString(key)) return false;
        if (!cur.consume(':')) return false;

        if (key == "length_m") {
            if (!cur.parseNumber(lengthM)) return false;
        } else if (key == "lanes_count") {
            double v = 1.0;
            if (!cur.parseNumber(v)) return false;
            lanes = static_cast<int>(v);
        } else {
            if (!cur.skipValue()) return false;
        }

        if (cur.consume(',')) continue;
        if (cur.consume('}')) return true;
        return false;
    }
}

bool parseEdgeCoords(Cursor& cur, RawEdge& edge) {
    if (!cur.consume('[')) return false;
    if (cur.peek() == ']') {
        cur.consume(']');
        return true;
    }
    bool first = true;
    while (true) {
        double lon = 0.0, lat = 0.0;
        if (!parseCoordPair(cur, lon, lat)) return false;
        if (first) {
            edge.start_lon = lon;
            edge.start_lat = lat;
            first = false;
        }
        edge.end_lon = lon;
        edge.end_lat = lat;

        if (cur.consume(',')) continue;
        if (cur.consume(']')) return true;
        return false;
    }
}

bool parseEdgeObject(Cursor& cur, RawEdge& edge) {
    if (!cur.consume('{')) return false;
    if (cur.peek() == '}') {
        cur.consume('}');
        return true;
    }
    while (true) {
        std::string key;
        if (!cur.parseString(key)) return false;
        if (!cur.consume(':')) return false;

        if (key == "id") {
            if (!cur.parseString(edge.id)) return false;
        } else if (key == "from_node") {
            if (!cur.parseString(edge.from_node)) return false;
        } else if (key == "to_node") {
            if (!cur.parseString(edge.to_node)) return false;
        } else if (key == "name") {
            if (cur.peek() == 'n') {
                if (!cur.skipValue()) return false;
            } else {
                if (!cur.parseString(edge.name)) return false;
            }
        } else if (key == "highway") {
            if (!cur.parseString(edge.highway)) return false;
        } else if (key == "speed_limit_kmh") {
            if (!cur.parseNumber(edge.speed_limit_kmh)) return false;
        } else if (key == "total_length_m") {
            if (!cur.parseNumber(edge.total_length_m)) return false;
        } else if (key == "part_a") {
            if (!parseEdgePart(cur, edge.part_a_length_m, edge.part_a_lanes)) return false;
        } else if (key == "part_b") {
            if (!parseEdgePart(cur, edge.part_b_length_m, edge.part_b_lanes)) return false;
        } else if (key == "coords") {
            if (!parseEdgeCoords(cur, edge)) return false;
        } else {
            if (!cur.skipValue()) return false;
        }

        if (cur.consume(',')) continue;
        if (cur.consume('}')) return true;
        return false;
    }
}

} // namespace

bool JsonNetworkParser::parseFile(const std::string& filepath, RawNetworkData& outData, std::string& errorMsg) {
    std::ifstream ifs(filepath, std::ios::binary);
    if (!ifs.is_open()) {
        errorMsg = "Nie mozna otworzyc pliku JSON: " + filepath;
        return false;
    }

    std::ostringstream oss;
    oss << ifs.rdbuf();
    std::string content = oss.str();

    Cursor cur(content);
    if (!cur.consume('{')) {
        errorMsg = "Niepoprawny format JSON (brak '{' na poczatku).";
        return false;
    }

    if (cur.peek() == '}') {
        cur.consume('}');
        return true;
    }

    while (true) {
        std::string key;
        if (!cur.parseString(key)) {
            errorMsg = "Blad parsowania klucza glownego w JSON.";
            return false;
        }
        if (!cur.consume(':')) {
            errorMsg = "Oczekiwano ':' po kluczu: " + key;
            return false;
        }

        if (key == "metadata") {
            if (!cur.consume('{')) {
                errorMsg = "Niepoprawny obiekt metadata w JSON.";
                return false;
            }
            if (cur.peek() != '}') {
                while (true) {
                    std::string mkey;
                    if (!cur.parseString(mkey)) return false;
                    if (!cur.consume(':')) return false;
                    if (mkey == "network_name") {
                        if (!cur.parseString(outData.network_name)) return false;
                    } else {
                        if (!cur.skipValue()) return false;
                    }
                    if (cur.consume(',')) continue;
                    if (cur.consume('}')) break;
                    errorMsg = "Blad parsowania metadata w JSON.";
                    return false;
                }
            } else {
                cur.consume('}');
            }
        } else if (key == "nodes") {
            if (!cur.consume('[')) {
                errorMsg = "Oczekiwano tablicy nodes w JSON.";
                return false;
            }
            if (cur.peek() != ']') {
                while (true) {
                    RawNode node;
                    if (!parseNodeObject(cur, node)) {
                        errorMsg = "Blad parsowania elementu w nodes.";
                        return false;
                    }
                    outData.nodes.push_back(std::move(node));
                    if (cur.consume(',')) continue;
                    if (cur.consume(']')) break;
                    errorMsg = "Blad skladni tablicy nodes.";
                    return false;
                }
            } else {
                cur.consume(']');
            }
        } else if (key == "edges") {
            if (!cur.consume('[')) {
                errorMsg = "Oczekiwano tablicy edges w JSON.";
                return false;
            }
            if (cur.peek() != ']') {
                while (true) {
                    RawEdge edge;
                    if (!parseEdgeObject(cur, edge)) {
                        errorMsg = "Blad parsowania elementu w edges.";
                        return false;
                    }
                    outData.edges.push_back(std::move(edge));
                    if (cur.consume(',')) continue;
                    if (cur.consume(']')) break;
                    errorMsg = "Blad skladni tablicy edges.";
                    return false;
                }
            } else {
                cur.consume(']');
            }
        } else {
            if (!cur.skipValue()) {
                errorMsg = "Blad pomijania pola: " + key;
                return false;
            }
        }

        if (cur.consume(',')) continue;
        if (cur.consume('}')) break;
        errorMsg = "Nieoczekiwany znak na koncu glownego obiektu JSON.";
        return false;
    }

    return true;
}
