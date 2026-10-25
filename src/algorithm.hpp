#pragma once

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include "utils.hpp"


// Función para leer la instancia con formato CPLEX-like
void read_instance(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "No se pudo abrir el archivo: " << filepath << std::endl;
        return;
    }

    std::string line, token, eq; // Declaramos 'eq' aquí para usarla en todo el bucle
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        iss >> token;

        // Ignorar prefijos "set" o "param"
        if (token == "set" || token == "param") {
            iss >> token;
        }

        if (token == "Nodes:") {
            iss >> eq; // Consume el "="
            std::string node;
            ProblemParams::N = 0;
            while (iss >> node && node != ";") {
                ProblemParams::N++;
            }
        } 
        else if (token == "I:") {
            // Lógica para granjas (excluye depósito)
        }
        else if (token == "C:") {
            iss >> eq; // Consume el "="
            std::string loc;
            while (iss >> loc && loc != ";") {
                ProblemParams::MCC.push_back(std::stoi(loc));
            }
        }
        else if (token == "MC:") {
            iss >> eq >> ProblemParams::maxP; // 'eq' ya está definido
        }
        else if (token == "K:") {
            iss >> eq; // Consume el "="
            std::string truck;
            ProblemParams::K = 0;
            while (iss >> truck && truck != ";") {
                ProblemParams::K++;
            }
        }
        else if (token == "Q:") {
            // Lógica para capacidad de camiones
        }
        else if (token == "MT:") {
            // Lógica para máximo de camiones pequeños
        }
        else if (token == "P:") {
            iss >> eq; // Consume el "="
            // Leer demandas
        }
        else if (token == "qu:") {
            iss >> eq; // Consume el "="
            ProblemParams::q.assign(ProblemParams::N, VECTOR<double>(3, 0.0));
            // Leer producción
        }
        else if (token == "cap:") {
            iss >> eq; // Consume el "="
            ProblemParams::S.assign(ProblemParams::N, VECTOR<double>(3, 0.0));
            // Leer capacidades de MCC
        }
        else if (token == "c") {
            // Leer matriz de distancias
            std::string header; 
            std::getline(file, header); // Ignora la fila de IDs
            ProblemParams::d.assign(ProblemParams::N, VECTOR<double>(ProblemParams::N, 0.0));
            
            for (int i = 0; i < ProblemParams::N; ++i) {
                std::getline(file, line);
                std::istringstream row_iss(line);
                std::string row_id;
                row_iss >> row_id;
                for (int j = 0; j < ProblemParams::N; ++j) {
                    row_iss >> ProblemParams::d[i][j];
                }
            }
        }
    }
    file.close();
}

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
        solution generar_solucion_GRASP(double alpha = 0.3) {
            solution sol;
            int N = ProblemParams::N;
            int M = ProblemParams::M;
            int K = ProblemParams::K;

            sol.y.assign(N, 0);
            sol.w.assign(K, -1);
            sol.ruta.assign(K, VECTOR<int>(N, -1));
            sol.z.assign(N, VECTOR<int>(M, -1));
            sol.f.assign(K, MATRIZ<double>(N, VECTOR<double>(N, 0.0)));

            // 1. Selección aleatoria-voraz de Centros de Acopio (MCC)
            VECTOR<int> candidatos_mcc = ProblemParams::MCC;
            std::shuffle(candidatos_mcc.begin(), candidatos_mcc.end(), GeneticParams::rng);
            int num_mcc = std::min(ProblemParams::maxP, static_cast<int>(candidatos_mcc.size()));
            
            VECTOR<int> mcc_activos;
            MATRIZ<double> cap_restante = ProblemParams::S;

            for (int i = 0; i < num_mcc; ++i) {
                int mcc_idx = candidatos_mcc[i];
                sol.y[mcc_idx] = 1;
                mcc_activos.push_back(mcc_idx);
            }
            // Respaldo: si no hay MCC en la lista, usar el depósito (índice 0)
            if (mcc_activos.empty()) {
                sol.y[0] = 1;
                mcc_activos.push_back(0);
            }

            // 2. Construcción de rutas por tipo de leche usando RCL (Restricted Candidate List)
            int k_actual = 0;
            for (int m = 0; m < M; ++m) {
                VECTOR<int> granjas_pendientes;
                for (int i = 1; i < N; ++i) { // 0 es el depósito
                    if (ProblemParams::q[i][m] > 0) {
                        granjas_pendientes.push_back(i);
                    }
                }

                while (!granjas_pendientes.empty() && k_actual < K) {
                    int k = k_actual++;
                    sol.w[k] = m;

                    // Elegir centro de acopio o depósito como base del camión k
                    int base = mcc_activos[k % mcc_activos.size()];
                    int actual = base;
                    double carga_actual = 0.0;

                    while (!granjas_pendientes.empty()) {
                        // Filtrar granjas factibles por capacidad del camión y distancia máxima
                        struct Candidato { int nodo; double dist; };
                        VECTOR<Candidato> factibles;
                        double c_min = std::numeric_limits<double>::max();
                        double c_max = -1.0;

                        for (int g : granjas_pendientes) {
                            double prod = ProblemParams::q[g][m];
                            double dist = ProblemParams::d[actual][g];
                            bool cabe_camion = (ProblemParams::maxQ <= 0) || (carga_actual + prod <= ProblemParams::maxQ);
                            bool alcanza_rango = (ProblemParams::maxR <= 0) || (dist <= ProblemParams::maxR);

                            if (cabe_camion && alcanza_rango) {
                                factibles.push_back({g, dist});
                                if (dist < c_min) c_min = dist;
                                if (dist > c_max) c_max = dist;
                            }
                        }

                        if (factibles.empty()) break; // Cerrar ruta si no caben más granjas

                        // Construir la Lista Restringida de Candidatos (RCL)
                        double umbral = c_min + alpha * (c_max - c_min);
                        VECTOR<int> RCL;
                        for (const auto& cand : factibles) {
                            if (cand.dist <= umbral) {
                                RCL.push_back(cand.nodo);
                            }
                        }

                        // Seleccionar aleatoriamente un nodo de la RCL
                        std::uniform_int_distribution<int> dist_rcl(0, RCL.size() - 1);
                        int siguiente = RCL[dist_rcl(GeneticParams::rng)];

                        // Actualizar variables de decisión en la solución
                        double prod = ProblemParams::q[siguiente][m];
                        sol.ruta[k][actual] = siguiente;
                        sol.z[siguiente][m] = base;
                        sol.f[k][actual][siguiente] = carga_actual + prod;
                        
                        carga_actual += prod;
                        if (cap_restante[base][m] >= prod) {
                            cap_restante[base][m] -= prod;
                        }
                        actual = siguiente;

                        granjas_pendientes.erase(
                            std::remove(granjas_pendientes.begin(), granjas_pendientes.end(), siguiente),
                            granjas_pendientes.end()
                        );
                    }

                    // Cerrar el circuito regresando a la base si el vehículo se movió
                    if (actual != base) {
                        sol.ruta[k][actual] = base;
                        sol.f[k][actual][base] = carga_actual;
                    }
                }
            }

            sol.costo = EvalFuntion(sol);
            return sol;
        }
        void realizar_cruces() {
            // Lógica cruces.
        }
        void realizar_mutacion() {
            // Lógica mutación.
        }
    public:
        Island() { }
        void init_grasp(int pop_size, double alpha = 0.3) {
            poblacion.clear();
            poblacion.reserve(pop_size);
            for (int i = 0; i < pop_size; ++i) {
                poblacion.push_back(generar_solucion_GRASP(alpha));
            }
            evaluar_poblacion();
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
        IslandEA() {
            islands.resize(GeneticParams::A);
            for (int i = 0; i < GeneticParams::A; ++i) {
                // Variamos ligeramente alpha entre islas (0.15 a 0.45) para mayor diversidad inicial
                double alpha = 0.15 + (0.30 * (i % 4) / 3.0);
                islands[i].init_grasp(GeneticParams::B, alpha);
            }
        }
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
