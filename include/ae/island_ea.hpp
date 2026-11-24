#pragma once
#include "island.hpp"
#include <iosfwd>
#include <chrono>
#include <optional>

class IslandEA {
protected:
    VECTOR<Island> islands;
    void migrar();
    void ejecutar_generacion(int generation);
    void run_impl(int logEvery, std::ostream* log,
                  std::optional<std::chrono::duration<double>> maxTime = std::nullopt);
    const solution& best_ref() const;
public:
    IslandEA();
    void run();
    void run(int step); // Escribe convergencia.txt cada step generaciones.
    void run(int step, std::ostream& log);
    // Ejecutar por tiempo, sin limite de generaciones ni paciencia.
    void run(std::chrono::duration<double> maxTime);
    void run(std::chrono::duration<double> maxTime, int step, std::ostream& log);
    solution getGlobalBest() const;
    const VECTOR<Island>& getIslands() const { return islands; }
};
