#include "ae/instance_parser.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
std::string read_text(const std::string& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("No se pudo abrir " + path);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}
std::string section(const std::string& text, const std::string& tag) {
    std::smatch match;
    const std::regex re("(?:^|[;\\r\\n])\\s*(?:set\\s+|param\\s+)?" + tag + "\\s*:=");
    if (!std::regex_search(text, match, re))
        throw std::runtime_error("Falta seccion: " + tag);
    const auto begin = static_cast<std::size_t>(match.position() + match.length());
    const auto end = text.find(';', begin);
    if (end == std::string::npos)
        throw std::runtime_error("Seccion sin cierre: " + tag);
    return text.substr(begin, end - begin);
}
std::vector<std::vector<std::string>> rows(const std::string& text) {
    std::istringstream input(text);
    std::vector<std::vector<std::string>> result;
    for (std::string line; std::getline(input, line);) {
        std::istringstream words(line);
        std::vector<std::string> tokens;
        for (std::string token; words >> token; ) tokens.push_back(token);
        if (!tokens.empty()) result.push_back(std::move(tokens));
    }
    return result;
}
int integer(const std::string& token) {
    std::size_t pos = 0;
    const int value = std::stoi(token, &pos);
    if (pos != token.size()) throw std::runtime_error("Entero invalido: " + token);
    return value;
}
double number(const std::string& token) {
    std::size_t pos = 0;
    const double value = std::stod(token, &pos);
    if (pos != token.size() || !std::isfinite(value) || value < 0.0)
        throw std::runtime_error("Numero invalido: " + token);
    return value;
}
std::vector<int> integers(const std::string& text) {
    std::istringstream input(text);
    std::vector<int> result;
    for (std::string token; input >> token; ) result.push_back(integer(token));
    return result;
}
template<typename T> T read_value(std::istream& in, const char* field) {
    T value{};
    if (!(in >> value)) throw std::runtime_error(std::string("Falta dato: ") + field);
    return value;
}
int publish(const std::string& path, bool structured) {
    try {
        auto instance = structured ? parse_instance_structured(path) : parse_instance_numeric(path);
        ProblemParams::apply(instance); // commit atomico desde el punto de vista de validacion
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error leyendo instancia '" << path << "': " << e.what() << '\n';
        return -1;
    }
}
}

ProblemInstance parse_instance_numeric(const std::string& path) {
    std::istringstream in(read_text(path));
    ProblemInstance p;
    p.N = read_value<int>(in, "N");
    p.M = read_value<int>(in, "M");
    p.K = read_value<int>(in, "K");
    p.maxQ = read_value<double>(in, "maxQ");
    p.maxP = read_value<int>(in, "maxP");
    p.maxR = read_value<double>(in, "maxR");
    if (p.N <= 0 || p.M <= 0 || p.K < 0 || p.N > 100000 || p.M > 10000)
        throw std::runtime_error("Dimensiones invalidas en formato numerico");
    p.D.resize(p.M);
    for (double& v : p.D) v = read_value<double>(in, "D[m]");
    const int count = read_value<int>(in, "MCC.size");
    if (count < 0 || count > p.N) throw std::runtime_error("Tamano MCC invalido");
    p.MCC.resize(count);
    for (int& c : p.MCC) c = read_value<int>(in, "MCC");
    p.S.assign(p.N, VECTOR<double>(p.M));
    p.d.assign(p.N, VECTOR<double>(p.N));
    p.q.assign(p.N, VECTOR<double>(p.M));
    for (auto& row : p.S) for (double& v : row) v = read_value<double>(in, "S");
    for (auto& row : p.d) for (double& v : row) v = read_value<double>(in, "d");
    for (auto& row : p.q) for (double& v : row) v = read_value<double>(in, "q");
    std::string excess;
    if (in >> excess) throw std::runtime_error("Datos excedentes en formato numerico");
    p.vehicleCapacity.assign(p.K, p.maxQ);
    for (int i = 0; i < p.N; ++i) p.nodeIds.push_back(i);
    ProblemParams::validate(p);
    return p;
}

ProblemInstance parse_instance_structured(const std::string& path) {
    const std::string text = read_text(path);
    ProblemInstance p;
    auto nodes = integers(section(text, "(?:Nodos|Nodes)"));
    const auto farms = integers(section(text, "I"));
    const auto centers = integers(section(text, "C"));
    const auto vehicles = integers(section(text, "K"));
    const auto maxCenters = integers(section(text, "MC"));
    const auto mt = integers(section(text, "MT"));
    if (nodes.empty() || maxCenters.size() != 1 || mt.size() != 1 ||
        maxCenters[0] < 0 || mt[0] < 0)
        throw std::runtime_error("Nodos, MC o MT invalidos");

    const std::set<int> farmSet(farms.begin(), farms.end());
    const std::set<int> centerSet(centers.begin(), centers.end());
    const std::set<int> vehicleSet(vehicles.begin(), vehicles.end());
    if (farmSet.size() != farms.size() || centerSet.size() != centers.size() ||
        vehicleSet.size() != vehicles.size())
        throw std::runtime_error("Identificadores repetidos");
    std::vector<int> depotCandidates;
    for (int n : nodes) if (!farmSet.count(n) && !centerSet.count(n)) depotCandidates.push_back(n);
    if (depotCandidates.size() != 1) throw std::runtime_error("Se requiere un deposito unico");
    const int depotId = depotCandidates[0];
    // Garantiza el indice 0 en memoria independientemente del identificador del archivo.
    auto it = std::find(nodes.begin(), nodes.end(), depotId);
    if (it == nodes.end()) throw std::runtime_error("Deposito desconocido");
    std::rotate(nodes.begin(), it, it + 1);
    std::map<int, int> index;
    for (std::size_t i = 0; i < nodes.size(); ++i)
        if (!index.emplace(nodes[i], static_cast<int>(i)).second)
            throw std::runtime_error("Nodo repetido");
    for (int n : farms) if (!index.count(n) || centerSet.count(n))
        throw std::runtime_error("Granja invalida");
    for (int n : centers) if (!index.count(n))
        throw std::runtime_error("Centro invalido");

    p.N = static_cast<int>(nodes.size());
    p.M = 3; // El formato original especifica tres calidades 1,2,3.
    p.K = static_cast<int>(vehicles.size());
    p.maxP = maxCenters[0];
    p.depot = 0;
    p.maxR = std::numeric_limits<double>::infinity(); // No hay maxR en este formato.
    p.nodeIds = nodes;
    for (int c : centers) p.MCC.push_back(index.at(c));
    p.q.assign(p.N, VECTOR<double>(p.M, 0.0));
    p.S.assign(p.N, VECTOR<double>(p.M, 0.0));
    p.d.assign(p.N, VECTOR<double>(p.N, 0.0));
    std::set<int> readFarms;
    bool depotSeen = false;
    VECTOR<double> totals(p.M, 0.0);
    for (const auto& row : rows(section(text, "qu"))) {
        if (row.size() != 2 && row.size() != 3)
            throw std::runtime_error("Fila qu invalida");
        const int id = integer(row[0]);
        const double amount = number(row[1]);
        if (id == depotId) {
            if (depotSeen || row.size() != 2 || amount != 0.0)
                throw std::runtime_error("Produccion invalida del deposito");
            depotSeen = true;
            continue;
        }
        if (row.size() != 3 || !farmSet.count(id) || amount <= 0.0 ||
            !readFarms.insert(id).second)
            throw std::runtime_error("Fila de granja invalida o duplicada");
        const int quality = integer(row[2]);
        if (quality < 1 || quality > p.M) throw std::runtime_error("Calidad invalida");
        p.q[index.at(id)][quality - 1] = amount;
        totals[quality - 1] += amount;
    }
    if (!depotSeen || readFarms.size() != farms.size())
        throw std::runtime_error("Produccion incompleta");
    const auto demands = rows(section(text, "P"));
    std::vector<std::string> demandValues;
    for (const auto& row : demands)
        demandValues.insert(demandValues.end(), row.begin(), row.end());
    if (demandValues.size() != static_cast<std::size_t>(p.M))
        throw std::runtime_error("Demanda P incompleta");
    for (int m = 0; m < p.M; ++m) {
        const double demand = number(demandValues[m]);
        if (std::abs(demand - totals[m]) > 1e-6)
            throw std::runtime_error("P no coincide con produccion de calidad");
        p.D.push_back(demand);
    }

    std::set<int> readCenters;
    for (const auto& row : rows(section(text, "cap"))) {
        if (row.size() != 4) throw std::runtime_error("Fila cap invalida");
        const int id = integer(row[0]);
        if (!centerSet.count(id)) throw std::runtime_error("Capacidad de centro desconocido");
        readCenters.insert(id);
        bool hasCapacity = false;
        for (int m = 0; m < p.M; ++m) {
            const double cap = number(row[m + 1]);
            p.S[index.at(id)][m] += cap;
            hasCapacity = hasCapacity || cap > 0;
        }
        if (!hasCapacity) throw std::runtime_error("Centro sin capacidad");
    }
    if (readCenters != centerSet) throw std::runtime_error("Capacidades de centros incompletas");

    std::map<int, std::pair<double,int>> vehicleInfo;
    for (const auto& row : rows(section(text, "Q"))) {
        if (row.size() != 3) throw std::runtime_error("Fila Q invalida");
        const int id = integer(row[0]);
        const double capacity = number(row[1]);
        const int kind = integer(row[2]);
        if (!vehicleSet.count(id) || capacity <= 0.0 || (kind != 1 && kind != 2) ||
            !vehicleInfo.emplace(id, std::make_pair(capacity, kind)).second)
            throw std::runtime_error("Vehiculo invalido en Q");
    }
    if (vehicleInfo.size() != vehicles.size()) throw std::runtime_error("Flota incompleta");
    for (int id : vehicles) {
        p.vehicleCapacity.push_back(vehicleInfo.at(id).first);
        p.vehicleClass.push_back(vehicleInfo.at(id).second);
        p.maxQ = std::max(p.maxQ, vehicleInfo.at(id).first);
    }

    auto start = text.find("param c[");
    if (start == std::string::npos) start = text.find("param c [");
    if (start == std::string::npos) throw std::runtime_error("Falta matriz c");
    const auto colon = text.find(':', start);
    const auto assignment = colon == std::string::npos ? std::string::npos : text.find(":=", colon);
    const auto end = assignment == std::string::npos ? std::string::npos : text.find(';', assignment);
    if (colon == std::string::npos || assignment == std::string::npos || end == std::string::npos)
        throw std::runtime_error("Matriz c incompleta");
    const auto columns = integers(text.substr(colon + 1, assignment - colon - 1));
    if (columns.size() != nodes.size() || std::set<int>(columns.begin(), columns.end()) !=
        std::set<int>(nodes.begin(), nodes.end()))
        throw std::runtime_error("Columnas de c invalidas");
    std::istringstream matrix(text.substr(assignment + 2, end - assignment - 2));
    std::set<int> visitedRows;
    for (int row = 0; row < p.N; ++row) {
        const int id = read_value<int>(matrix, "id fila c");
        if (!index.count(id) || !visitedRows.insert(id).second)
            throw std::runtime_error("Fila c repetida/desconocida");
        for (int col : columns) {
            const std::string value = read_value<std::string>(matrix, "distancia c");
            p.d[index.at(id)][index.at(col)] = number(value);
        }
    }
    std::string extra;
    if (matrix >> extra) throw std::runtime_error("Valores excedentes en c");
    ProblemParams::validate(p);
    return p;
}

int read_instance_numeric(const std::string& path) { return publish(path, false); }
int read_instance_structured(const std::string& path) { return publish(path, true); }
int read_instance(const std::string& path) {
    try {
        const auto text = read_text(path);
        const auto first = text.find_first_not_of(" \t\r\n");
        if (first == std::string::npos) throw std::runtime_error("Instancia vacia");
        const bool numeric = (text[first] >= '0' && text[first] <= '9') || text[first] == '-';
        return publish(path, !numeric);
    } catch (const std::exception& e) {
        std::cerr << "Error leyendo instancia '" << path << "': " << e.what() << '\n';
        return -1;
    }
}
