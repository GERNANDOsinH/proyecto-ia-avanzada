#include <algorithm>

#include "utils.hpp"


class Island {
    protected:
        VECTOR<solution> poblacion;
        
        void evaluar_poblacion() {
            for (auto& sol : poblacion) {
                sol.costo = EvalFuntion(sol);
            }
            std::sort(poblacion.begin(), poblacion.end(), [](const solution& a, const solution& b) {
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
        Island() {
            // Inicialización de individuos.
        }
        
        void iteration() {
            realizar_cruces();
            realizar_mutacion();
            evaluar_poblacion();
        }
        void importar(const VECTOR<solution>& immigrants) {
            int target_idx = poblacion.size() - 1;
            for (const auto& immigrant : immigrants) {
                if (target_idx >= 0) {
                    poblacion[target_idx] = immigrant;
                    target_idx--;
                }
            }
        }
        VECTOR<solution> exportar(int count) const {
            VECTOR<solution> emigrants;
            for (int i = 0; i < count && i < poblacion.size(); ++i) {
                emigrants.push_back(poblacion[i]);
            }
            return emigrants;
        }
        solution getBest() const {
            return poblacion.front();
        }
};

class IslandEA {
    protected:
        VECTOR<Island> islands;

        void migrar() {
            // Topología de anillo (Ring Topology): Isla 0 exporta a Isla 1, Isla 1 a Isla 2...
            MATRIZ<solution> migration_buffer(GeneticParams::A);

            // Recopilar emigrantes
            for (int i = 0; i < GeneticParams::A; ++i) {
                migration_buffer[i] = islands[i].exportar(GeneticParams::E);
            }

            // Insertar inmigrantes en la isla vecina
            for (int i = 0; i < GeneticParams::A; ++i) {
                int next_island = (i + 1) % GeneticParams::A;
                islands[next_island].importar(migration_buffer[i]);
            }
        }
    public:
        IslandEA() {}
        void run() {
            for (int gen = 1; gen <= GeneticParams::C; ++gen) {
                // 1. Evolución paralela (ideal para paralelizar con hilos)
                for (auto& island : islands)
                    island.iteration();

                // 2. Fase de Migración Inter-islas
                if (gen % GeneticParams::D == 0)
                    migrar();
            }
        }
        void run(int interval) {
            for (int gen = 1; gen <= GeneticParams::C; ++gen) {
                // 1. Evolución paralela (ideal para paralelizar con hilos)
                for (auto& island : islands)
                    island.iteration();

                // 2. Fase de Migración Inter-islas
                if (gen % GeneticParams::D == 0)
                    migrar();
            }
        }
        solution getGlobalBest() const {
            solution global_best = islands[0].getBest();
            for (const auto& island : islands) {
                if (island.getBest().costo < global_best.costo) {
                    global_best = island.getBest();
                }
            }
            return global_best;
        }
};
