#include "ae/island_ea.hpp"

#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>

IslandEA::IslandEA() {
    if (GeneticParams::A <= 0 || GeneticParams::B <= 0 || GeneticParams::C < 0 ||
        GeneticParams::D < 0 || GeneticParams::E < 0 || GeneticParams::patience < 0 ||
        !std::isfinite(GeneticParams::G) || GeneticParams::G < 0.0 ||
        GeneticParams::G > 1.0 || GeneticParams::F < 0)
        throw std::invalid_argument("Parametros geneticos invalidos");
    if (ProblemParams::N <= 0) throw std::invalid_argument("Cargar una instancia antes de ejecutar");
    islands.resize(GeneticParams::A);
    for (int i = 0; i < GeneticParams::A; ++i) {
        const double alpha = 0.15 + 0.30 * (i % 4) / 3.0;
        islands[i].init_grasp(GeneticParams::B, alpha);
    }
}

void IslandEA::migrar() {
    if (islands.size() < 2 || GeneticParams::E <= 0) return;
    MATRIZ<solution> buffer(islands.size());
    for (std::size_t i = 0; i < islands.size(); ++i)
        buffer[i] = islands[i].exportar(GeneticParams::E);
    for (std::size_t i = 0; i < islands.size(); ++i)
        islands[(i+1) % islands.size()].importar(buffer[i]);
}

void IslandEA::ejecutar_generacion(int generation) {
#ifdef _OPENMP
#pragma omp parallel for schedule(static)
#endif
    for (int i = 0; i < static_cast<int>(islands.size()); ++i)
        islands[i].iteration();
    if (GeneticParams::D > 0 && generation % GeneticParams::D == 0) migrar();
}

const solution& IslandEA::best_ref() const {
    if (islands.empty()) throw std::logic_error("No hay islas");
    const solution* best = &islands.front().getBest();
    for (std::size_t i = 1; i < islands.size(); ++i) {
        const solution& candidate = islands[i].getBest();
        if (candidate.costo < best->costo) best = &candidate;
    }
    return *best;
}

void IslandEA::run_impl(int logEvery, std::ostream* log) {
    if (log) *log << "generacion mejor_costo tiempo_segundos\n";
    const auto start = std::chrono::steady_clock::now();
    auto record = [&](int generation) {
        if (!log) return;
        const auto time = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - start).count();
        *log << generation << ' ' << best_ref().costo << ' ' << time << '\n';
        if (!*log) throw std::runtime_error("Error escribiendo la convergencia");
    };
    record(0);
    double best = best_ref().costo;
    int stagnant = 0;
    for (int generation = 1; generation <= GeneticParams::C; ++generation) {
        ejecutar_generacion(generation);
        const double current = best_ref().costo;
        if (current < best - 1e-9) { best = current; stagnant = 0; }
        else ++stagnant;
        const bool finishEarly = GeneticParams::patience > 0 &&
            stagnant >= GeneticParams::patience;
        if (logEvery > 0 && (generation % logEvery == 0 ||
            generation == GeneticParams::C || finishEarly)) record(generation);
        if (finishEarly) break;
    }
}

void IslandEA::run() { run_impl(0, nullptr); }
void IslandEA::run(int step) {
    if (step <= 0) throw std::invalid_argument("Paso de registro debe ser positivo");
    std::ofstream log("convergencia.txt");
    if (!log) throw std::runtime_error("No se pudo crear convergencia.txt");
    run(step, log);
    log.close();
    if (!log) throw std::runtime_error("Error cerrando convergencia.txt");
}
void IslandEA::run(int step, std::ostream& log) {
    if (step <= 0) throw std::invalid_argument("Paso de registro debe ser positivo");
    const auto precision = log.precision(17);
    run_impl(step, &log);
    log.precision(precision);
}
solution IslandEA::getGlobalBest() const { return best_ref(); }
