#ifndef ALGORITHM_HPP
#define ALGORITHM_HPP

#include <vector>
#include <random>
#include <algorithm>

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

        void evaluar_poblacion() {
            for (auto& sol : poblacion) {
                // Lógica función objetivo
            }
            std::sort(poblacion.begin(), poblacion.end(), [](const Solution& a, const Solution& b) {
                return a.costo < b.costo; 
            });
        }
        void realizar_cruces() {
            // Lógica cruces.
        }
        void realizar_mutacion() {
            // Lógica mutación.
        }
    public:
        Island(int id, EAParams A, PParams B) 
            : island_id(id), algorithm_config(A), problem_config(B) 
            {
                // Inicialización de individuos.
            }
        Island(int id, EAParams A, PParams B, unsigned int seed)
            : island_id(id), algorithm_config(A), problem_config(B)
        {
            rng.seed(seed);
            // Inicialización de individuos.
        }
        
        void iteration() {
            realizar_cruces();
            realizar_mutacion();
            evaluar_poblacion();
        }
        void importar(const VECTOR<Solution>& immigrants) {
            int target_idx = poblacion.size() - 1;
            for (const auto& immigrant : immigrants) {
                if (target_idx >= 0) {
                    poblacion[target_idx] = immigrant;
                    target_idx--;
                }
            }
        }
        VECTOR<Solution> exportar(int count) const {
            VECTOR<Solution> emigrants;
            for (int i = 0; i < count && i < poblacion.size(); ++i) {
                emigrants.push_back(poblacion[i]);
            }
            return emigrants;
        }
        Solution getBest() const {
            return poblacion.front();
        }
        VECTOR<double> getSnapshot() const;
};

class IslandEA {
    protected:
        EAParams config; // Parámetros del algoritmo.
        PParams p_config;
        VECTOR<Island> islands;

        void migrar() {
            // Topología de anillo (Ring Topology): Isla 0 exporta a Isla 1, Isla 1 a Isla 2...
            MATRIZ<Solution> migration_buffer(config.A);

            // Recopilar emigrantes
            for (int i = 0; i < config.A; ++i) {
                migration_buffer[i] = islands[i].exportar(config.E);
            }

            // Insertar inmigrantes en la isla vecina
            for (int i = 0; i < config.A; ++i) {
                int next_island = (i + 1) % config.A;
                islands[next_island].importar(migration_buffer[i]);
            }
        }
    public:
        IslandEA(EAParams A, PParams B)
            : config(A), p_config(B)
        {
            for (int i = 0; i < config.A; ++i) {
                islands.emplace_back(i, config, p_config);
            }
        }
        IslandEA(EAParams A, PParams B, unsigned int seed)
            : config(A), p_config(B)
        {
            for (int i = 0; i < config.A; ++i) {
                islands.emplace_back(i, config, p_config, seed);
            }
        }
        void run() {
            for (int gen = 1; gen <= config.C; ++gen) {
                // 1. Evolución paralela (ideal para paralelizar con hilos)
                for (auto& island : islands)
                    island.iteration();

                // 2. Fase de Migración Inter-islas
                if (gen % config.D == 0)
                    migrar();
            }
        }
        void run(int interval) {
            for (int gen = 1; gen <= config.C; ++gen) {
                // 1. Evolución paralela (ideal para paralelizar con hilos)
                for (auto& island : islands)
                    island.iteration();

                // 2. Fase de Migración Inter-islas
                if (gen % config.D == 0)
                    migrar();
            }
        }
        Solution getGlobalBest() const {
            Solution global_best = islands[0].getBest();
            for (const auto& island : islands) {
                if (island.getBest().costo < global_best.costo) {
                    global_best = island.getBest();
                }
            }
            return global_best;
        }
};

#endif