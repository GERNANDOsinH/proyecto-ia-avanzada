#pragma once
#include "genetic_operators.hpp"
#include <random>

class Island {
protected:
    VECTOR<solution> poblacion;
    std::mt19937 rng;
    void ordenar_poblacion();
    int torneo(int participants = 3);
    void cruzar();
    void mutar();
public:
    Island();
    void init_grasp(int pop_size, double alpha = 0.3);
    void iteration();
    void importar(const VECTOR<solution>& immigrants);
    VECTOR<solution> exportar(int count) const;
    const solution& getBest() const;
    const VECTOR<solution>& getPopulation() const { return poblacion; }
};
