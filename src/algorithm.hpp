#pragma once

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include "utils.hpp"

class Island {
    protected:
        VECTOR<solution> poblacion;
        std::mt19937 rng;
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

            // 1. Selección aleatoria-voraz de Centros de Acopio (MCC)
            VECTOR<int> candidatos_mcc = ProblemParams::MCC;
            std::shuffle(candidatos_mcc.begin(), candidatos_mcc.end(), rng);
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
                        int siguiente = RCL[dist_rcl(rng)];

                        // Actualizar variables de decisión en la solución
                        double prod = ProblemParams::q[siguiente][m];
                        sol.ruta[k][actual] = siguiente;
                        sol.z[siguiente][m] = base;
                        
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
                    }
                }
            }

            sol.costo = EvalFuntion(sol);
            return sol;
        }
        void cruzar() {
            if (poblacion.empty())
                return;

            constexpr double epsilon = 1e-12;
            VECTOR<double> pesos;
            pesos.reserve(poblacion.size());
            for (const auto& individuo : poblacion)
                pesos.push_back(1.0 / std::max(individuo.costo, epsilon));

            std::discrete_distribution<int> seleccionar(pesos.begin(), pesos.end());
            VECTOR<solution> padres;
            const std::size_t cantidad_padres = std::max<std::size_t>(2, (poblacion.size() + 1) / 2);
            for (std::size_t i = 0; i < cantidad_padres; i++)
                padres.push_back(poblacion[seleccionar(rng)]);

            struct Ruta {
                int tipo = -1;
                int base = 0;
                VECTOR<int> clientes;
            };
            struct Trabajo {
                int cliente;
                int tipo;
                int ruta_origen;
                int posicion;
                std::size_t orden_otro_padre;
            };

            auto extraer_rutas = [](const solution& individuo) {
                VECTOR<Ruta> rutas(ProblemParams::K);
                int base_respaldo = 0;
                for (int i = 0; i < static_cast<int>(individuo.y.size()); ++i) {
                    if (individuo.y[i] != 0) {
                        base_respaldo = i;
                        break;
                    }
                }

                for (int k = 0; k < ProblemParams::K &&
                                k < static_cast<int>(individuo.ruta.size()); ++k) {
                    Ruta& ruta = rutas[k];
                    if (k < static_cast<int>(individuo.w.size()))
                        ruta.tipo = individuo.w[k];
                    if (ruta.tipo < 0 || ruta.tipo >= ProblemParams::M)
                        continue;

                    VECTOR<int> bases;
                    for (int i = 0; i < static_cast<int>(individuo.ruta[k].size()); ++i) {
                        if (individuo.ruta[k][i] == -1 || i >= static_cast<int>(individuo.z.size()) ||
                            ruta.tipo >= static_cast<int>(individuo.z[i].size())) {
                            continue;
                        }
                        const int base = individuo.z[i][ruta.tipo];
                        if (base >= 0 && base < ProblemParams::N)
                            bases.push_back(base);
                    }
                    if (!bases.empty()) {
                        std::sort(bases.begin(), bases.end());
                        ruta.base = bases.front();
                        int frecuencia_maxima = 0;
                        for (std::size_t i = 0; i < bases.size();) {
                            std::size_t fin = i + 1;
                            while (fin < bases.size() && bases[fin] == bases[i])
                                ++fin;
                            if (static_cast<int>(fin - i) > frecuencia_maxima) {
                                frecuencia_maxima = fin - i;
                                ruta.base = bases[i];
                            }
                            i = fin;
                        }
                    } else {
                        ruta.base = base_respaldo;
                    }

                    int actual = ruta.base;
                    VECTOR<bool> visitado(individuo.ruta[k].size(), false);
                    for (int paso = 0; paso < static_cast<int>(individuo.ruta[k].size()); ++paso) {
                        if (actual < 0 || actual >= static_cast<int>(individuo.ruta[k].size()) ||
                            visitado[actual]) {
                            break;
                        }
                        visitado[actual] = true;
                        const int siguiente = individuo.ruta[k][actual];
                        if (siguiente < 0 || siguiente >= static_cast<int>(individuo.ruta[k].size()) ||
                            siguiente == ruta.base) {
                            break;
                        }
                        ruta.clientes.push_back(siguiente);
                        actual = siguiente;
                    }
                }
                return rutas;
            };

            auto costo_y_factibilidad = [](const Ruta& ruta, const VECTOR<int>& clientes,
                                           double& costo) {
                double carga = 0.0;
                int actual = ruta.base;
                bool factible = true;
                costo = 0.0;
                for (int cliente : clientes) {
                    if (cliente < 0 || cliente >= ProblemParams::N ||
                        actual < 0 || actual >= ProblemParams::N) {
                        return false;
                    }
                    const double distancia = ProblemParams::d[actual][cliente];
                    if (ProblemParams::maxR > 0.0 && distancia > ProblemParams::maxR)
                        factible = false;
                    costo += distancia;
                    actual = cliente;
                    carga += ProblemParams::q[cliente][ruta.tipo];
                }
                if (!clientes.empty()) {
                    const double regreso = ProblemParams::d[actual][ruta.base];
                    if (ProblemParams::maxR > 0.0 && regreso > ProblemParams::maxR)
                        factible = false;
                    costo += regreso;
                }
                return factible && (ProblemParams::maxQ <= 0.0 || carga <= ProblemParams::maxQ);
            };

            VECTOR<solution> hijos;
            hijos.reserve(poblacion.size());
            std::uniform_int_distribution<std::size_t> seleccionar_padre(0, padres.size() - 1);

            while (hijos.size() < poblacion.size()) {
                const solution& padre1 = padres[seleccionar_padre(rng)];
                const solution& padre2 = padres[seleccionar_padre(rng)];
                solution hijo = padre1;

                VECTOR<Ruta> rutas = extraer_rutas(padre1);
                const VECTOR<Ruta> rutas_padre2 = extraer_rutas(padre2);
                MATRIZ<std::size_t> orden_padre2(
                    ProblemParams::N,
                    VECTOR<std::size_t>(ProblemParams::M, std::numeric_limits<std::size_t>::max()));
                std::size_t orden = 0;
                for (const Ruta& ruta : rutas_padre2) {
                    for (int cliente : ruta.clientes) {
                        if (cliente >= 0 && cliente < ProblemParams::N &&
                            ruta.tipo >= 0 && ruta.tipo < ProblemParams::M) {
                            orden_padre2[cliente][ruta.tipo] = orden++;
                        }
                    }
                }

                VECTOR<Trabajo> trabajos;
                for (int k = 0; k < static_cast<int>(rutas.size()); ++k) {
                    for (int i = 0; i < static_cast<int>(rutas[k].clientes.size()); ++i) {
                        const int cliente = rutas[k].clientes[i];
                        std::size_t orden_cliente = std::numeric_limits<std::size_t>::max();
                        if (cliente >= 0 && cliente < ProblemParams::N &&
                            rutas[k].tipo >= 0 && rutas[k].tipo < ProblemParams::M) {
                            orden_cliente = orden_padre2[cliente][rutas[k].tipo];
                        }
                        trabajos.push_back({cliente, rutas[k].tipo, k, i, orden_cliente});
                    }
                }

                VECTOR<Trabajo> destruidos;
                if (!trabajos.empty()) {
                    const VECTOR<Ruta> rutas_originales = rutas;
                    std::shuffle(trabajos.begin(), trabajos.end(), rng);
                    const std::size_t max_destruidos =
                        std::max<std::size_t>(1, (trabajos.size() + 2) / 3);
                    std::uniform_int_distribution<std::size_t> cantidad_destruccion(
                        1, max_destruidos);
                    const std::size_t cantidad = cantidad_destruccion(rng);
                    destruidos.assign(trabajos.begin(), trabajos.begin() + cantidad);
                    std::stable_sort(destruidos.begin(), destruidos.end(),
                        [](const Trabajo& a, const Trabajo& b) {
                            return a.orden_otro_padre < b.orden_otro_padre;
                        });

                    MATRIZ<bool> destruido_por_ruta(rutas.size());
                    for (int k = 0; k < static_cast<int>(rutas.size()); ++k)
                        destruido_por_ruta[k].assign(rutas_originales[k].clientes.size(), false);
                    for (const Trabajo& trabajo : destruidos)
                        destruido_por_ruta[trabajo.ruta_origen][trabajo.posicion] = true;

                    for (int k = 0; k < static_cast<int>(rutas.size()); ++k) {
                        rutas[k].clientes.clear();
                        for (int i = 0; i < static_cast<int>(rutas_originales[k].clientes.size()); ++i) {
                            if (!destruido_por_ruta[k][i])
                                rutas[k].clientes.push_back(rutas_originales[k].clientes[i]);
                        }
                    }
                }

                const int cantidad_rutas = std::min(
                    ProblemParams::K, static_cast<int>(hijo.ruta.size()));
                for (int k = 0; k < cantidad_rutas; ++k) {
                    std::fill(hijo.ruta[k].begin(), hijo.ruta[k].end(), -1);
                    if (k < static_cast<int>(hijo.w.size()))
                        hijo.w[k] = -1;
                }
                for (auto& asignaciones : hijo.z)
                    std::fill(asignaciones.begin(), asignaciones.end(), -1);

                auto evaluar_insercion = [&](const Ruta& ruta, int cliente,
                                             int posicion, double& costo) {
                    VECTOR<int> clientes = ruta.clientes;
                    clientes.insert(clientes.begin() + posicion, cliente);
                    return costo_y_factibilidad(ruta, clientes, costo);
                };

                for (const Trabajo& trabajo : destruidos) {
                    double mejor_incremento = std::numeric_limits<double>::max();
                    VECTOR<std::pair<int, int>> mejores_inserciones;
                    for (int k = 0; k < cantidad_rutas; ++k) {
                        if (rutas[k].tipo != trabajo.tipo)
                            continue;
                        double costo_actual = 0.0;
                        costo_y_factibilidad(rutas[k], rutas[k].clientes, costo_actual);
                        for (int posicion = 0;
                             posicion <= static_cast<int>(rutas[k].clientes.size()); ++posicion) {
                            double nuevo_costo = 0.0;
                            if (!evaluar_insercion(rutas[k], trabajo.cliente, posicion, nuevo_costo))
                                continue;
                            const double incremento = nuevo_costo - costo_actual;
                            if (incremento < mejor_incremento - epsilon) {
                                mejor_incremento = incremento;
                                mejores_inserciones.assign(1, {k, posicion});
                            } else if (std::abs(incremento - mejor_incremento) <= epsilon) {
                                mejores_inserciones.push_back({k, posicion});
                            }
                        }
                    }

                    if (mejores_inserciones.empty()) {
                        const int k = trabajo.ruta_origen;
                        const int posicion = std::min(
                            trabajo.posicion, static_cast<int>(rutas[k].clientes.size()));
                        rutas[k].clientes.insert(rutas[k].clientes.begin() + posicion,
                                                 trabajo.cliente);
                        continue;
                    }

                    std::uniform_int_distribution<std::size_t> elegir_insercion(
                        0, mejores_inserciones.size() - 1);
                    const auto [k, posicion] =
                        mejores_inserciones[elegir_insercion(rng)];
                    rutas[k].clientes.insert(rutas[k].clientes.begin() + posicion,
                                             trabajo.cliente);
                }

                for (int k = 0; k < cantidad_rutas; ++k) {
                    if (rutas[k].tipo < 0 || rutas[k].tipo >= ProblemParams::M ||
                        rutas[k].base < 0 || rutas[k].base >= ProblemParams::N ||
                        k >= static_cast<int>(hijo.w.size())) {
                        continue;
                    }
                    hijo.w[k] = rutas[k].tipo;
                    int actual = rutas[k].base;
                    for (int cliente : rutas[k].clientes) {
                        if (cliente < 0 || cliente >= ProblemParams::N ||
                            actual >= static_cast<int>(hijo.ruta[k].size())) {
                            continue;
                        }
                        hijo.ruta[k][actual] = cliente;
                        if (cliente < static_cast<int>(hijo.z.size()) &&
                            rutas[k].tipo < static_cast<int>(hijo.z[cliente].size())) {
                            hijo.z[cliente][rutas[k].tipo] = rutas[k].base;
                        }
                        actual = cliente;
                    }
                    if (actual >= 0 && actual < static_cast<int>(hijo.ruta[k].size()))
                        hijo.ruta[k][actual] = rutas[k].base;
                }

                hijo.costo = EvalFuntion(hijo);
                hijos.push_back(std::move(hijo));
            }

            poblacion = std::move(hijos);
        }
        void mutar() {
            if (poblacion.empty() || GeneticParams::G <= 0.0)
                return;

            const double probabilidad = std::min(1.0, GeneticParams::G);
            std::bernoulli_distribution mutar_individuo(probabilidad);
            std::bernoulli_distribution elegir_valor(0.5);

            for (auto& individuo : poblacion) {
                if (!mutar_individuo(rng))
                    continue;

                // Mutar un bloque completo conserva la coherencia básica entre
                // los índices y evita crear valores fuera de rango.
                const int bloque = std::uniform_int_distribution<int>(0, 3)(rng);
                if (bloque == 0 && !individuo.y.empty()) {
                    const int indice = std::uniform_int_distribution<int>(0, individuo.y.size() - 1)(rng);
                    individuo.y[indice] = elegir_valor(rng) ? 1 : 0;
                } else if (bloque == 1 && !individuo.w.empty()) {
                    const int indice = std::uniform_int_distribution<int>(0, individuo.w.size() - 1)(rng);
                    individuo.w[indice] = std::uniform_int_distribution<int>(-1, std::max(0, ProblemParams::M - 1))(rng);
                } else if (bloque == 2 && !individuo.ruta.empty()) {
                    const int k = std::uniform_int_distribution<int>(0, individuo.ruta.size() - 1)(rng);
                    if (!individuo.ruta[k].empty()) {
                        const int i = std::uniform_int_distribution<int>(0, individuo.ruta[k].size() - 1)(rng);
                        individuo.ruta[k][i] = std::uniform_int_distribution<int>(-1, std::max(0, ProblemParams::N - 1))(rng);
                    }
                } else if (bloque == 3 && !individuo.z.empty()) {
                    const int i = std::uniform_int_distribution<int>(0, individuo.z.size() - 1)(rng);
                    if (!individuo.z[i].empty()) {
                        const int m = std::uniform_int_distribution<int>(0, individuo.z[i].size() - 1)(rng);
                        if (ProblemParams::MCC.empty()) {
                            individuo.z[i][m] = -1;
                        } else {
                            const int centro = std::uniform_int_distribution<int>(
                                0, ProblemParams::MCC.size() - 1)(rng);
                            individuo.z[i][m] = elegir_valor(rng)
                                ? ProblemParams::MCC[centro]
                                : -1;
                        }
                    }
                }
                individuo.costo = EvalFuntion(individuo);
            }
        }
    public:
        Island() : rng(GeneticParams::rng()) { }
        void init_grasp(int pop_size, double alpha = 0.3) {
            poblacion.clear();
            poblacion.reserve(pop_size);
            for (int i = 0; i < pop_size; ++i) {
                poblacion.push_back(generar_solucion_GRASP(alpha));
            }
            evaluar_poblacion();
        }
        void iteration() {
            cruzar();
            mutar();
            evaluar_poblacion();
        }
        void importar(const VECTOR<solution>& immigrants) {
            const std::size_t cantidad = std::min(poblacion.size(), immigrants.size());
            for (std::size_t i = 0; i < cantidad; ++i) {
                poblacion[poblacion.size() - 1 - i] = immigrants[i];
            }
            evaluar_poblacion();
        }
        VECTOR<solution> exportar(int count) const {
            VECTOR<solution> emigrants;
            const std::size_t cantidad = std::min(
                poblacion.size(), static_cast<std::size_t>(std::max(0, count)));
            emigrants.reserve(cantidad);
            for (std::size_t i = 0; i < cantidad; ++i) {
                emigrants.push_back(poblacion[i]);
            }
            return emigrants;
        }
        solution getBest() const {
            if (poblacion.empty())
                throw std::logic_error("La isla no tiene una población inicializada.");
            return poblacion.front();
        }
};

class IslandEA {
    protected:
        VECTOR<Island> islands;
        void migrar() {
            if (islands.size() < 2 || GeneticParams::E <= 0)
                return;

            // Topología de anillo (Ring Topology): Isla 0 exporta a Isla 1, Isla 1 a Isla 2...
            MATRIZ<solution> migration_buffer(islands.size());

            // Recopilar emigrantes antes de distribuirlos para evitar migraciones en cascada.
            for (std::size_t i = 0; i < islands.size(); ++i) {
                migration_buffer[i] = islands[i].exportar(GeneticParams::E);
            }

            for (std::size_t i = 0; i < islands.size(); ++i) {
                const std::size_t next_island = (i + 1) % islands.size();
                islands[next_island].importar(migration_buffer[i]);
            }
        }
        void ejecutar_generacion(int gen) {
            #pragma omp parallel for schedule(static)
            for (int i = 0; i < static_cast<int>(islands.size()); ++i)
                islands[i].iteration();

            if (GeneticParams::D > 0 && gen % GeneticParams::D == 0)
                migrar();
        }
    public:
        IslandEA() {
            if (GeneticParams::A <= 0)
                throw std::invalid_argument("El número de islas debe ser mayor que cero.");
            if (GeneticParams::B <= 0)
                throw std::invalid_argument("El tamaño de población debe ser mayor que cero.");
            if (GeneticParams::C < 0 || GeneticParams::D < 0 || GeneticParams::E < 0)
                throw std::invalid_argument(
                    "Las generaciones, el intervalo y el número de migrantes no pueden ser negativos.");

            islands.resize(GeneticParams::A);
            for (int i = 0; i < GeneticParams::A; ++i) {
                // Variamos ligeramente alpha entre islas (0.15 a 0.45) para mayor diversidad inicial
                double alpha = 0.15 + (0.30 * (i % 4) / 3.0);
                islands[i].init_grasp(GeneticParams::B, alpha);
            }
        }
        void run() {
            for (int gen = 1; gen <= GeneticParams::C; ++gen) {
                ejecutar_generacion(gen);
            }
        }
        void run(int step) {
            if (step <= 0)
                throw std::invalid_argument("El intervalo de registro debe ser mayor que cero.");

            std::ofstream output("convergencia.txt");
            if (!output)
                throw std::runtime_error("No se pudo crear el archivo convergencia.txt.");

            output << "generacion mejor_costo tiempo_segundos\n" << std::setprecision(17);
            const auto inicio = std::chrono::steady_clock::now();
            auto registrar = [&](int generacion) {
                const double tiempo = std::chrono::duration<double>(
                    std::chrono::steady_clock::now() - inicio).count();
                output << generacion << ' ' << getGlobalBest().costo << ' ' << tiempo << '\n';
                if (!output)
                    throw std::runtime_error("Error al escribir en convergencia.txt.");
            };

            registrar(0);
            for (int gen = 1; gen <= GeneticParams::C; ++gen) {
                ejecutar_generacion(gen);
                if (gen % step == 0 || gen == GeneticParams::C)
                    registrar(gen);
            }
            output.flush();
            if (!output)
                throw std::runtime_error("Error al guardar convergencia.txt.");
        }
        solution getGlobalBest() const {
            if (islands.empty())
                throw std::logic_error("El algoritmo no tiene islas inicializadas.");

            solution global_best = islands[0].getBest();
            for (std::size_t i = 1; i < islands.size(); ++i) {
                const Island& island = islands[i];
                if (island.getBest().costo < global_best.costo) {
                    global_best = island.getBest();
                }
            }
            return global_best;
        }
};