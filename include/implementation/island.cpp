#include "ae/island.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

Island::Island() : rng(GeneticParams::rng()) {}

void Island::ordenar_poblacion() {
    std::sort(poblacion.begin(), poblacion.end(), [](const solution& a, const solution& b) {
        return a.costo < b.costo;
    });
}

int Island::torneo(int participants) {
    const int n = static_cast<int>(poblacion.size());
    int best = std::uniform_int_distribution<int>(0, n-1)(rng);
    for (int i = 1; i < participants; ++i) {
        const int other = std::uniform_int_distribution<int>(0, n-1)(rng);
        if (poblacion[other].costo < poblacion[best].costo) best = other;
    }
    return best;
}

void Island::init_grasp(int pop_size, double alpha) {
    if (pop_size <= 0) throw std::invalid_argument("Poblacion debe ser positiva");
    poblacion.clear();
    poblacion.reserve(pop_size);
    for (int i = 0; i < pop_size; ++i)
        poblacion.push_back(grasp::generate(rng, alpha));
    ordenar_poblacion();
}

void Island::cruzar() {
    if (poblacion.size() < 2) return;
    VECTOR<solution> next;
    next.reserve(poblacion.size());
    next.push_back(poblacion.front()); // Elitismo: no mutar el mejor anterior.
    while (next.size() < poblacion.size()) {
        const auto& first = poblacion[torneo()];
        const auto& second = poblacion[torneo()];
        next.push_back(genetic::crossover(first, second, rng));
    }
    poblacion = std::move(next);
}

void Island::mutar() {
    const double p = GeneticParams::G;
    if (p <= 0.0) return;
    std::bernoulli_distribution shouldMutate(std::min(1.0, p));
    for (std::size_t i = 1; i < poblacion.size(); ++i) {
        if (!shouldMutate(rng)) continue;
        auto mutated = genetic::mutate(poblacion[i], rng);
        if (mutated) poblacion[i] = std::move(*mutated);
    }
}

void Island::iteration() {
    cruzar();
    mutar();
    ordenar_poblacion(); // Los operadores evaluaron cada individuo al construirlo.
}

void Island::importar(const VECTOR<solution>& immigrants) {
    for (const auto& migrant : immigrants) {
        if (poblacion.empty() || !std::isfinite(migrant.costo)) continue;
        // No importa al mismo individuo repetidas veces ni una solucion ya presente.
        bool duplicate = false;
        for (const auto& resident : poblacion)
            if (migrant.y == resident.y && migrant.w == resident.w &&
                migrant.b == resident.b && migrant.ruta == resident.ruta) {
                duplicate = true; break;
            }
        if (duplicate) continue;
        if (migrant.costo < poblacion.back().costo) {
            poblacion.back() = migrant;
            ordenar_poblacion();
        }
    }
}

VECTOR<solution> Island::exportar(int count) const {
    const int limit = std::min(std::max(0, count), static_cast<int>(poblacion.size()));
    return VECTOR<solution>(poblacion.begin(), poblacion.begin()+limit);
}

const solution& Island::getBest() const {
    if (poblacion.empty()) throw std::logic_error("Isla sin poblacion");
    return poblacion.front();
}
