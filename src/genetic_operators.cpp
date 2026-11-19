#include "ae/genetic_operators.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace {
int randint(std::mt19937& rng, int min, int max) {
    return std::uniform_int_distribution<int>(min, max)(rng);
}
struct Job {
    int node, milk;
    std::size_t priority;
};

bool try_one_change(routing::State& state, std::mt19937& rng, int kind) {
    std::vector<int> nonempty;
    for (int k = 0; k < static_cast<int>(state.routes.size()); ++k)
        if (!state.routes[k].clients.empty()) nonempty.push_back(k);
    if (kind == 0) { // 2-opt dentro de una ruta
        std::vector<int> options;
        for (int k : nonempty)
            if (state.routes[k].clients.size() >= 2) options.push_back(k);
        if (options.empty()) return false;
        auto& clients = state.routes[options[randint(rng, 0, options.size()-1)]].clients;
        int i = randint(rng, 0, clients.size()-2);
        int j = randint(rng, i+1, clients.size()-1);
        std::reverse(clients.begin() + i, clients.begin() + j + 1);
        return true;
    }
    if (kind == 1) { // Intercambiar clientes del mismo tipo de leche
        if (nonempty.empty()) return false;
        int a = nonempty[randint(rng, 0, nonempty.size()-1)];
        std::vector<int> possible;
        for (int k : nonempty)
            if (state.routes[k].type == state.routes[a].type &&
                (k != a || state.routes[k].clients.size() >= 2)) possible.push_back(k);
        if (possible.empty()) return false;
        int b = possible[randint(rng, 0, possible.size()-1)];
        auto& first = state.routes[a].clients;
        auto& second = state.routes[b].clients;
        int i = randint(rng, 0, first.size()-1);
        int j = randint(rng, 0, second.size()-1);
        if (a == b && i == j) j = (j + 1) % second.size();
        std::swap(first[i], second[j]);
        return true;
    }
    if (kind == 2) { // Relocate, en otra ruta compatible o en la misma
        if (nonempty.empty()) return false;
        int a = nonempty[randint(rng, 0, nonempty.size()-1)];
        const int milk = state.routes[a].type;
        std::vector<int> targets;
        for (int k = 0; k < static_cast<int>(state.routes.size()); ++k)
            if (state.routes[k].type == milk &&
                (k != a || state.routes[k].clients.size() >= 2)) targets.push_back(k);
        if (targets.empty()) return false;
        const int b = targets[randint(rng, 0, targets.size()-1)];
        auto& from = state.routes[a].clients;
        const int i = randint(rng, 0, from.size()-1);
        const int client = from[i];
        from.erase(from.begin() + i);
        auto& to = state.routes[b].clients;
        int j = randint(rng, 0, to.size());
        to.insert(to.begin() + j, client);
        return true;
    }
    if (kind == 3) { // Cambiar base a un centro abierto o al deposito
        if (nonempty.empty()) return false;
        const int k = nonempty[randint(rng, 0, nonempty.size()-1)];
        auto& route = state.routes[k];
        std::vector<int> alternatives;
        for (int base : routing::available_bases(state))
            if (base != route.base) alternatives.push_back(base);
        if (alternatives.empty()) return false;
        route.base = alternatives[randint(rng, 0, alternatives.size()-1)];
        return true;
    }
    if (kind == 4) { // Sustituir un centro abierto por otro candidato.
        if (state.activeCenters.empty()) return false;
        std::vector<int> alternatives = ProblemParams::MCC;
        alternatives.erase(std::remove_if(alternatives.begin(), alternatives.end(),
            [&](int candidate) {
                return candidate == ProblemParams::depot ||
                    std::find(state.activeCenters.begin(), state.activeCenters.end(), candidate)
                    != state.activeCenters.end();
            }), alternatives.end());
        if (alternatives.empty()) return false;
        const int index = randint(rng, 0, state.activeCenters.size()-1);
        const int oldCenter = state.activeCenters[index];
        const int newCenter = alternatives[randint(rng, 0, alternatives.size()-1)];
        state.activeCenters[index] = newCenter;
        for (auto& route : state.routes)
            if (route.base == oldCenter) route.base = newCenter;
        return true;
    }
    if (kind == 5) { // Incorporar cliente no atendido (si mejora fitness)
        auto stats = routing::summarize(state);
        std::vector<std::pair<int,int>> unused;
        for (int m = 0; m < ProblemParams::M; ++m)
            for (int n = 0; n < ProblemParams::N; ++n)
                if (ProblemParams::q[n][m] > 0 && !stats.served[n][m])
                    unused.emplace_back(n, m);
        std::shuffle(unused.begin(), unused.end(), rng);
        for (auto [node, milk] : unused)
            if (routing::insert_best(state, stats, node, milk, rng, true)) return true;
    }
    return false;
}
}

solution genetic::crossover(const solution& first, const solution& second, std::mt19937& rng) {
    routing::State state = routing::extract(first);
    const routing::State reference = routing::extract(second);
    MATRIZ<std::size_t> order(ProblemParams::N, VECTOR<std::size_t>(
        ProblemParams::M, std::numeric_limits<std::size_t>::max()));
    std::size_t n = 0;
    for (const auto& route : reference.routes)
        for (int node : route.clients) order[node][route.type] = n++;

    struct Positioned {int vehicle; int index; int node; int milk;};
    std::vector<Positioned> jobs;
    for (int k = 0; k < static_cast<int>(state.routes.size()); ++k) {
        const auto& route = state.routes[k];
        for (int i = 0; i < static_cast<int>(route.clients.size()); ++i)
            jobs.push_back({k, i, route.clients[i], route.type});
    }
    if (!jobs.empty()) {
        std::shuffle(jobs.begin(), jobs.end(), rng);
        const int maximum = std::max<int>(1, (jobs.size() + 2) / 3);
        const int destroyCount = randint(rng, 1, maximum);
        std::vector<Positioned> removed(jobs.begin(), jobs.begin() + destroyCount);
        std::vector<VECTOR<bool>> erase(state.routes.size());
        for (int k = 0; k < static_cast<int>(state.routes.size()); ++k)
            erase[k].assign(state.routes[k].clients.size(), false);
        for (const auto& j : removed) erase[j.vehicle][j.index] = true;
        for (int k = 0; k < static_cast<int>(state.routes.size()); ++k) {
            std::vector<int> kept;
            for (int i = 0; i < static_cast<int>(state.routes[k].clients.size()); ++i)
                if (!erase[k][i]) kept.push_back(state.routes[k].clients[i]);
            state.routes[k].clients = std::move(kept);
        }
        std::stable_sort(removed.begin(), removed.end(), [&](const Positioned& a, const Positioned& b) {
            return order[a.node][a.milk] < order[b.node][b.milk];
        });
        auto stats = routing::summarize(state);
        for (const auto& job : removed)
            routing::insert_best(state, stats, job.node, job.milk, rng, true);
        routing::repair_unserved(state, stats, rng);
    }
    solution offspring = routing::build(state);
    // Evita devolver un individuo no factible si la reparacion no lo logra.
    return std::isfinite(offspring.costo) ? offspring : first;
}

std::optional<solution> genetic::mutate(const solution& parent, std::mt19937& rng) {
    for (int attempt = 0; attempt < 16; ++attempt) {
        routing::State state = routing::extract(parent);
        const int kind = randint(rng, 0, 5);
        if (!try_one_change(state, rng, kind)) continue;
        solution candidate;
        try {
            candidate = routing::build(state);
        } catch (const std::invalid_argument&) { // Propuesta invalida: rechazar, no interrumpir EA.
            continue;
        }
        if (std::isfinite(candidate.costo) &&
            (candidate.ruta != parent.ruta || candidate.b != parent.b ||
             candidate.w != parent.w || candidate.z != parent.z))
            return candidate;
    }
    return std::nullopt;
}
