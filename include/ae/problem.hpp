#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <vector>

template <typename T> using VECTOR = std::vector<T>;
template <typename T> using MATRIZ = std::vector<std::vector<T>>;
template <typename T> using TENSOR = std::vector<std::vector<std::vector<T>>>;

// Modelo de datos separable: se valida completo antes de publicar sus valores.
struct ProblemInstance {
    int N = 0, M = 0, K = 0, maxP = 0, depot = 0;
    double maxR = std::numeric_limits<double>::infinity();
    double maxQ = 0.0;
    VECTOR<double> D, vehicleCapacity;
    VECTOR<int> MCC, vehicleClass, nodeIds;
    MATRIZ<double> S, d, q;
};

// Interfaz de parámetros histórica conservada (C++17 inline evita ODR).
namespace ProblemParams {
    inline int N = 0, M = 0, K = 0, maxP = 0, depot = 0;
    inline double maxR = std::numeric_limits<double>::infinity(), maxQ = 0.0;
    inline VECTOR<double> D, vehicleCapacity;
    inline VECTOR<int> MCC, vehicleClass, nodeIds;
    inline MATRIZ<double> S, d, q;

    void apply(const ProblemInstance& problem);
    ProblemInstance snapshot();
    void validate(const ProblemInstance& problem);

    inline double capacity(int vehicle) {
        const double own = vehicle < static_cast<int>(vehicleCapacity.size())
            ? vehicleCapacity[vehicle] : maxQ;
        return own <= 0.0 ? std::numeric_limits<double>::infinity() : own;
    }
    inline bool edge_allowed(int from, int to) {
        constexpr double eps = 1e-9;
        return maxR <= 0.0 || !std::isfinite(maxR) || d[from][to] <= maxR + eps;
    }
    inline bool base_allowed(int node) {
        return std::find(MCC.begin(), MCC.end(), node) != MCC.end() ||
            (MCC.empty() && node == depot);
    }
}

namespace GeneticParams {
    inline int A = 0, B = 0, C = 0, D = 0, E = 0, F = 0;
    inline double G = 0.0;
    inline int patience = 0; // 0: ejecutar todas las generaciones
    inline std::mt19937 rng{};
}
