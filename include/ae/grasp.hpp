#pragma once
#include "routing.hpp"
#include <random>

namespace grasp {
    solution generate(std::mt19937& rng, double alpha = 0.3);
}
