#ifndef ALGORITHM_HPP
#define ALGORITHM_HPP

#include <vector>
#include <random>

template <typename T>
using VECTOR = std::vector<T>;

template <typename T>
using MATRIZ = std::vector<std::vector<T>>;

struct Solution {
    VECTOR<int> tour;
    VECTOR<int> depots;
    double costo;
    double total_milk_volume;
};

struct EAParams {
    int A;    // Número de Islas.
    int B;    // Población en cada isla.
    int C;    // Número de generaciones máxima.
    int D;    // Intervalo entre migraciones.
    int E;    // Número de individuos que migran.
    double F; // Probabilidad de mutación.
};

struct PParams {
    int num_nodes;         // Número de nodos.
    int num_vehicles;      // Número vehiculos.
    VECTOR<int> capacidad; // Capacidad máxima cada vehiculo.
    MATRIZ<int> initial_q; // Cantidad de cada calidad de leche al inicio en cada nodo.
    MATRIZ<int> distances; // Distancia entre cada nodo.
};

class Island {
    protected:
        int island_id;
        EAParams algorithm_config;
        PParams problem_config;
        VECTOR<Solution> poblacion;

        std::mt19937 rng;

        void evaluar_poblacion();
        void realizar_cruces();
        void realizar_mutacion();
    public:
        Island(int id, EAParams A, PParams B);
        Island(int id, EAParams A, PParams B, unsigned int seed);
        
        void iteration();
        void importar(const VECTOR<Solution>& immigrants);
        VECTOR<Solution> exportar(int count) const;
        Solution getBest() const;

        VECTOR<double> getSnapshot() const;
};

class IslandEA {
    protected:
        EAParams config; // Parámetros del algoritmo.
        PParams p_config;
        VECTOR<Island> islands;

        void migrar();
    public:
        IslandEA(EAParams ea_params, PParams p_params);
        IslandEA(EAParams ea_params, PParams p_params, unsigned int seed);
        void run();
        void run(int interval);
        Solution getGlobalBest() const;
};

#endif