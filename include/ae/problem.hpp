#pragma once

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <vector>

template <typename T> using VECTOR = std::vector<T>;
template <typename T> using MATRIZ = std::vector<std::vector<T>>;
template <typename T> using TENSOR = std::vector<std::vector<std::vector<T>>>;

template <typename T> constexpr T INF() noexcept {
    return std::numeric_limits<T>::infinity();
}



// Estructura para validar que la información es entregada de forma válida.
struct ProblemInstance {
    int N = 0; // Número de nodos.
    int M = 0; // Número de tipos de leche.
    int K = 0; // Número de vehiculos disponible.
    int maxP = 0; // Número máximo de centros de acopio que se pueden instalar.
    int depot = 0; // Indice en el que se encuentra el deposito.
    double maxR = INF<double>(); // Distancia máxima que se puede recorrer entre 2 puntos.
    double maxQ = 0.0; // Capacidad máxima que puede transportar un vehiculo.
    VECTOR<double> D; // Demanda mínima de leche de cada calidad en el deposito central.
    VECTOR<double> vehicleCapacity; // Capacidad de cada vehiculo.
    VECTOR<int> MCC; // Centros donde se pueden instalar centros de acopio.
    VECTOR<int> vehicleClass; // Tipo de cada vehiculo.
    VECTOR<int> nodeIds; // IDs de cada nodo.
    MATRIZ<double> S; // Capacidad máxima de los centros de acopio de cada tipo de leche.
    MATRIZ<double> d; // Distancia entre par de nodos.
    MATRIZ<double> q; // Producción de cada tipo de leche en cada nodo de producción.
};

// Interfaz de parámetros histórica conservada.
namespace ProblemParams {
    inline int N = 0, M = 0, K = 0, maxP = 0, depot = 0;
    inline double maxR = INF<double>(), maxQ = 0.0;
    inline VECTOR<double> D, vehicleCapacity;
    inline VECTOR<int> MCC, vehicleClass, nodeIds;
    inline MATRIZ<double> S, d, q;

    void apply(const ProblemInstance& problem);
    ProblemInstance snapshot();
    void validate(const ProblemInstance& problem);

    inline double capacity(int vehicle) {
        const double own = vehicle < static_cast<int>(vehicleCapacity.size())
            ? vehicleCapacity[vehicle] : maxQ;
        return own <= 0.0 ? INF<double>() : own;
    }
    inline bool edge_allowed(int from, int to) {
        constexpr double eps = 1e-9;
        return maxR <= 0.0 || !std::isfinite(maxR) || d[from][to] <= maxR + eps;
    }
    inline bool base_allowed(int node) {
        return node == depot || std::find(MCC.begin(), MCC.end(), node) != MCC.end();
    }
}

namespace GeneticParams {
    inline int A = 0; // Número de islas.
    inline int B = 0; // Número de individuos por isla.
    inline int C = 0; // Número de generaciones maximas.
    inline int D = 0; // Intervalo de migración.
    inline int E = 0; // Número de individuos migrantes
    inline int F = 0; // Penalización demanda faltante.
    inline double G = 0.0; // Probabilidad de mutación.
    inline int patience = 0; // Número de iteraciones máximas sin mejora que se permiten (0: Se realizan todas las itearaciones).
    inline std::mt19937 rng{};
}
