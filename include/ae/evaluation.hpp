#pragma once

#include "solution.hpp"
#include <string>
#include <limits>

struct Evaluation {
    double transportCost = 0.0;
    double demandPenalty = 0.0;
    bool feasible = true;
    VECTOR<double> delivered;
    VECTOR<std::string> violations;

    double total() const {
        return feasible ? transportCost + demandPenalty
            : std::numeric_limits<double>::infinity();
    }
};

// Las restricciones del modelo de rutas son duras; la demanda no atendida es penalizable.
Evaluation evaluate_solution(const solution& s, bool collectViolations = false);
inline double EvalFuntion(const solution& s) { return evaluate_solution(s).total(); }
