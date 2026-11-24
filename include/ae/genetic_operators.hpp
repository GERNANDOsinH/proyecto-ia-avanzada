#pragma once
#include "grasp.hpp"
#include <optional>
#include <random>

namespace genetic {
    solution crossover(const solution& first, const solution& second, std::mt19937& rng);
    std::optional<solution> mutate(const solution& parent, std::mt19937& rng);
}
