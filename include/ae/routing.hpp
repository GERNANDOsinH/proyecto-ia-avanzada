#pragma once

#include "evaluation.hpp"
#include <random>
#include <cstddef>

namespace routing {
struct Route {
    int type = -1;
    int base = -1;
    VECTOR<int> clients;
};
struct State {
    VECTOR<int> activeCenters;
    VECTOR<Route> routes; // Indice de ruta = indice de vehiculo.
};
struct Stats {
    VECTOR<double> vehicleLoad;
    MATRIZ<double> storageUsed;
    MATRIZ<bool> served;
    VECTOR<double> collected;
};

State extract(const solution& s);
solution build(const State& state);
VECTOR<int> available_bases(const State& state);
Stats summarize(const State& state);
double route_distance(const Route& route);
double insertion_delta(const Route& route, int client, std::size_t position);
bool can_insert(const State& state, const Stats& stats, int vehicle,
                int client, std::size_t position);
bool insert_best(State& state, Stats& stats, int client, int milk,
                 std::mt19937& rng, bool requireImprovement = false);
void repair_unserved(State& state, Stats& stats, std::mt19937& rng);
}
