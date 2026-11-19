#pragma once
#include "ae/grasp.hpp"
#include <optional>

namespace genetic {
// Destruccion-reparacion con orden de reinsercion heredado del segundo padre.
solution crossover(const solution& first, const solution& second, std::mt19937& rng);
// Operadores sobre rutas (2-opt, swap, relocate, cambio de base, insercion).
// Un resultado nullopt significa que no se encontro una mutacion factible.
// Todas las soluciones emitidas han superado evaluate_solution.
std::optional<solution> mutate(const solution& parent, std::mt19937& rng);
}
