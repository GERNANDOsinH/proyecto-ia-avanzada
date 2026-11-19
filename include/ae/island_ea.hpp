#pragma once
#include "ae/island.hpp"
#include <iosfwd>

class IslandEA {
protected:
    VECTOR<Island> islands;
    void migrar();
    void ejecutar_generacion(int generation);
    void run_impl(int logEvery, std::ostream* log);
    const solution& best_ref() const;
public:
    IslandEA();
    void run();
    void run(int step); // Escribe convergencia.txt cada step generaciones.
    void run(int step, std::ostream& log);
    solution getGlobalBest() const;
    const VECTOR<Island>& getIslands() const { return islands; }
};
