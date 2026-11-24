#include "ae/routing.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace routing {
State extract(const solution& s) {
    State state;
    for (int i = 0; i < static_cast<int>(s.y.size()); ++i)
        if (s.y[i] == 1 && i != ProblemParams::depot) state.activeCenters.push_back(i);
    state.routes.resize(ProblemParams::K);
    for (int k = 0; k < ProblemParams::K; ++k) {
        auto& route = state.routes[k];
        route.base = s.b.at(k);
        route.type = s.w.at(k);
        if (route.base == -1) continue;
        int current = route.base;
        for (int step = 0; step < ProblemParams::N; ++step) {
            const int next = s.ruta.at(k).at(current);
            if (next == route.base || next < 0) break;
            route.clients.push_back(next);
            current = next;
        }
    }
    return state;
}

solution build(const State& state) {
    if (static_cast<int>(state.routes.size()) != ProblemParams::K)
        throw std::invalid_argument("Cantidad de rutas incorrecta");
    solution s = empty_solution();
    for (int center : state.activeCenters) {
        if (center < 0 || center >= ProblemParams::N)
            throw std::invalid_argument("Centro fuera de rango");
        if (center != ProblemParams::depot) s.y[center] = 1;
    }
    for (int k = 0; k < ProblemParams::K; ++k) {
        const auto& route = state.routes[k];
        if (route.clients.empty()) continue;
        if (route.type < 0 || route.type >= ProblemParams::M ||
            route.base < 0 || route.base >= ProblemParams::N)
            throw std::invalid_argument("Tipo o base invalida en build");
        s.w[k] = route.type;
        s.b[k] = route.base;
        int prev = route.base;
        for (int node : route.clients) {
            if (node < 0 || node >= ProblemParams::N ||
                s.ruta[k][prev] != -1 || s.z[node][route.type] != -1)
                throw std::invalid_argument("Cliente repetido o ruta inconsistente");
            s.ruta[k][prev] = node;
            s.z[node][route.type] = route.base;
            prev = node;
        }
        if (s.ruta[k][prev] != -1)
            throw std::invalid_argument("Ruta no simple");
        s.ruta[k][prev] = route.base;
    }
    s.costo = EvalFuntion(s);
    return s;
}

VECTOR<int> available_bases(const State& state) {
    VECTOR<int> bases = state.activeCenters;
    if (std::find(bases.begin(), bases.end(), ProblemParams::depot) == bases.end())
        bases.push_back(ProblemParams::depot);
    return bases;
}

Stats summarize(const State& state) {
    Stats summary;
    summary.vehicleLoad.assign(ProblemParams::K, 0.0);
    summary.storageUsed.assign(ProblemParams::N, VECTOR<double>(ProblemParams::M, 0.0));
    summary.served.assign(ProblemParams::N, VECTOR<bool>(ProblemParams::M, false));
    summary.collected.assign(ProblemParams::M, 0.0);
    for (int k = 0; k < static_cast<int>(state.routes.size()); ++k) {
        const auto& route = state.routes[k];
        if (route.clients.empty()) continue;
        for (int node : route.clients) {
            const double amount = ProblemParams::q[node][route.type];
            summary.vehicleLoad[k] += amount;
            summary.collected[route.type] += amount;
            summary.served[node][route.type] = true;
        }
        if (route.base != ProblemParams::depot)
            summary.storageUsed[route.base][route.type] += summary.vehicleLoad[k];
    }
    return summary;
}

double route_distance(const Route& route) {
    if (route.clients.empty()) return 0.0;
    int prev = route.base;
    double distance = 0.0;
    for (int client : route.clients) {
        distance += ProblemParams::d[prev][client];
        prev = client;
    }
    return distance + ProblemParams::d[prev][route.base];
}

double insertion_delta(const Route& route, int client, std::size_t pos) {
    if (pos > route.clients.size()) throw std::out_of_range("Posicion de insercion invalida");
    const int a = pos == 0 ? route.base : route.clients[pos - 1];
    const int b = pos == route.clients.size() ? route.base : route.clients[pos];
    return ProblemParams::d[a][client] + ProblemParams::d[client][b] - ProblemParams::d[a][b];
}

bool can_insert(const State& state, const Stats& stats, int k, int client, std::size_t pos) {
    constexpr double eps = 1e-9;
    if (k < 0 || k >= static_cast<int>(state.routes.size()) ||
        client < 0 || client >= ProblemParams::N ||
        client == ProblemParams::depot) return false;
    const auto& route = state.routes[k];
    const int m = route.type, base = route.base;
    const bool direct = base == ProblemParams::depot;
    if (m < 0 || m >= ProblemParams::M || base < 0 || base >= ProblemParams::N ||
        client == base || pos > route.clients.size() ||
        stats.served[client][m]) return false;
    if (!direct && std::find(state.activeCenters.begin(), state.activeCenters.end(), base)
        == state.activeCenters.end()) return false;
    const double amount = ProblemParams::q[client][m];
    if (amount <= eps || stats.vehicleLoad[k] + amount > ProblemParams::capacity(k) + eps ||
        (!direct && stats.storageUsed[base][m] + amount > ProblemParams::S[base][m] + eps))
        return false;
    const int previous = pos == 0 ? base : route.clients[pos - 1];
    const int next = pos == route.clients.size() ? base : route.clients[pos];
    return ProblemParams::edge_allowed(previous, client) &&
        ProblemParams::edge_allowed(client, next);
}

bool insert_best(State& state, Stats& stats, int client, int milk,
                 std::mt19937& rng, bool requireImprovement) {
    constexpr double eps = 1e-9;
    double minDelta = std::numeric_limits<double>::infinity();
    std::pair<int, std::size_t> best{-1, 0};
    std::size_t ties = 0;
    for (int k = 0; k < static_cast<int>(state.routes.size()); ++k) {
        const Route& route = state.routes[k];
        if (route.type != milk) continue;
        for (std::size_t pos = 0; pos <= route.clients.size(); ++pos) {
            if (!can_insert(state, stats, k, client, pos)) continue;
            const double delta = insertion_delta(route, client, pos);
            if (delta < minDelta - eps) {
                minDelta = delta;
                best = {k, pos};
                ties = 1;
            } else if (std::abs(delta - minDelta) <= eps &&
                std::uniform_int_distribution<std::size_t>(1, ++ties)(rng) == 1) {
                best = {k, pos};
            }
        }
    }
    if (best.first < 0) return false;
    if (requireImprovement) {
        const double stillNeeded = std::max(0.0, ProblemParams::D[milk] - stats.collected[milk]);
        const double gain = GeneticParams::F *
            std::min(ProblemParams::q[client][milk], stillNeeded);
        if (minDelta >= gain - eps) return false;
    }
    const int k = best.first;
    const int base = state.routes[k].base;
    const double amount = ProblemParams::q[client][milk];
    state.routes[k].clients.insert(state.routes[k].clients.begin() + best.second, client);
    stats.vehicleLoad[k] += amount;
    if (base != ProblemParams::depot) stats.storageUsed[base][milk] += amount;
    stats.collected[milk] += amount;
    stats.served[client][milk] = true;
    return true;
}

void repair_unserved(State& state, Stats& stats, std::mt19937& rng) {
    std::vector<std::pair<int, int>> missing;
    for (int m = 0; m < ProblemParams::M; ++m)
        for (int node = 0; node < ProblemParams::N; ++node)
            if (ProblemParams::q[node][m] > 0 && !stats.served[node][m])
                missing.emplace_back(node, m);
    std::shuffle(missing.begin(), missing.end(), rng);
    for (const auto& pair : missing)
        insert_best(state, stats, pair.first, pair.second, rng, true);
}
}
