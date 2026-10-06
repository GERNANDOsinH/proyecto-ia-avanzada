#include "algorithm.hpp"
#include <iostream>
#include <algorithm>
#include <vector>
#include <random>

// Implementación de Island

Island::Island(int id, EAParams A, PParams B)
    : island_id(id), algorithm_config(A), problem_config(B)
{
    // Inicialización de individuos.
}

Island::Island(int id, EAParams A, PParams B, unsigned int seed)
    : island_id(id), algorithm_config(A), problem_config(B)
{
    rng.seed(seed);
    // Inicialización de individuos.
}

void Island::evaluar_poblacion() {
    for (auto& sol : poblacion) {
        // Lógica función objetivo
    }
    std::sort(poblacion.begin(), poblacion.end(), [](const Solution& a, const Solution& b) {
        return a.costo < b.costo; 
    });
}

void Island::realizar_cruces() {
    // Lógica cruces.
}

void Island::realizar_mutacion() {
    // Lógica mutación.
}

void Island::iteration() {
    realizar_cruces();
    realizar_mutacion();
    evaluar_poblacion();
}

void Island::importar(const VECTOR<Solution>& immigrants) {
    int target_idx = poblacion.size() - 1;
    for (const auto& immigrant : immigrants) {
        if (target_idx >= 0) {
            poblacion[target_idx] = immigrant;
            target_idx--;
        }
    }
}

VECTOR<Solution> Island::exportar(int count) const {
    VECTOR<Solution> emigrants;
    for (int i = 0; i < count && i < poblacion.size(); ++i) {
        emigrants.push_back(poblacion[i]);
    }
    return emigrants;
}

Solution Island::getBest() const {
    return poblacion.front();
}

// Implementación Algoritmo Evolutivo de Islas.

IslandEA::IslandEA(EAParams A, PParams B)
    : config(A), p_config(B) {
    for (int i = 0; i < config.A; ++i) {
        islands.emplace_back(i, config, p_config);
    }
}

IslandEA::IslandEA(EAParams A, PParams B, unsigned int seed)
    : config(A), p_config(B) {
    for (int i = 0; i < config.A; ++i) {
        islands.emplace_back(i, config, p_config, seed);
    }
}

void IslandEA::run() {
    for (int gen = 1; gen <= config.C; ++gen) {
        // 1. Evolución paralela (ideal para paralelizar con hilos)
        for (auto& island : islands)
            island.iteration();

        // 2. Fase de Migración Inter-islas
        if (gen % config.D == 0)
            migrar();
    }
}

void IslandEA::run(int interval) {
    for (int gen = 1; gen <= config.C; ++gen) {
        // 1. Evolución paralela (ideal para paralelizar con hilos)
        for (auto& island : islands)
            island.iteration();

        // 2. Fase de Migración Inter-islas
        if (gen % config.D == 0)
            migrar();
    }
}

Solution IslandEA::getGlobalBest() const {
    Solution global_best = islands[0].getBest();
    for (const auto& island : islands) {
        if (island.getBest().costo < global_best.costo) {
            global_best = island.getBest();
        }
    }
    return global_best;
}