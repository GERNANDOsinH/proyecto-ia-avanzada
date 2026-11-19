#include "ae/grasp.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
std::vector<int> select_centers(std::mt19937& rng, double alpha) {
    std::vector<int> candidates = ProblemParams::MCC;
    candidates.erase(std::remove(candidates.begin(), candidates.end(), ProblemParams::depot),
        candidates.end());
    std::vector<int> chosen;
    for (int count = 0; count < ProblemParams::maxP && !candidates.empty(); ++count) {
        std::vector<double> scores;
        scores.reserve(candidates.size());
        double minScore = std::numeric_limits<double>::infinity();
        double maxScore = -1.0;
        for (int center : candidates) {
            double score = 0.0;
            for (int m = 0; m < ProblemParams::M; ++m) {
                double supply = 0.0, weightedDistance = 0.0;
                for (int client = 0; client < ProblemParams::N; ++client) {
                    const double q = ProblemParams::q[client][m];
                    if (client != ProblemParams::depot && q > 0.0 &&
                        ProblemParams::edge_allowed(center, client) &&
                        ProblemParams::edge_allowed(client, center)) {
                        supply += q;
                        weightedDistance += q * (ProblemParams::d[center][client] +
                            ProblemParams::d[client][center]);
                    }
                }
                const double usable = std::min(ProblemParams::S[center][m], supply);
                if (supply > 0.0) score += usable /
                    (1.0 + weightedDistance / supply);
            }
            scores.push_back(score);
            minScore = std::min(minScore, score);
            maxScore = std::max(maxScore, score);
        }
        const double threshold = maxScore - alpha * (maxScore - minScore);
        std::vector<int> restricted;
        for (std::size_t i = 0; i < scores.size(); ++i)
            if (scores[i] + 1e-9 >= threshold) restricted.push_back(static_cast<int>(i));
        const int pick = restricted[std::uniform_int_distribution<int>(
            0, static_cast<int>(restricted.size()) - 1)(rng)];
        chosen.push_back(candidates[pick]);
        candidates.erase(candidates.begin() + pick);
    }
    return chosen;
}
}

solution grasp::generate(std::mt19937& rng, double alpha) {
    alpha = std::clamp(alpha, 0.0, 1.0);
    routing::State state;
    state.activeCenters = select_centers(rng, alpha);
    state.routes.resize(ProblemParams::K);
    const auto bases = routing::available_bases(state);
    auto stats = routing::summarize(state);

    for (int k = 0; k < ProblemParams::K; ++k) {
        const int M = ProblemParams::M;
        bool started = false;
        // Alternar la primera calidad explorada impide que los primeros tipos consuman la flota.
        for (int offset = 0; offset < M && !started; ++offset) {
            const int m = (k + offset) % M;
            if (stats.collected[m] >= ProblemParams::D[m] - 1e-9) continue;
            int bestBase = -1;
            double bestScore = -1.0;
            double bestStartCost = std::numeric_limits<double>::infinity();
            for (int base : bases) {
                state.routes[k].base = base;
                state.routes[k].type = m;
                double potential = 0.0;
                double startCost = std::numeric_limits<double>::infinity();
                for (int client = 0; client < ProblemParams::N; ++client) {
                    if (routing::can_insert(state, stats, k, client, 0)) {
                        potential += ProblemParams::q[client][m];
                        startCost = std::min(startCost,
                            routing::insertion_delta(state.routes[k], client, 0));
                    }
                }
                if (potential > 0.0 && (potential > bestScore + 1e-9 ||
                    (std::abs(potential - bestScore) <= 1e-9 && startCost < bestStartCost))) {
                    bestBase = base;
                    bestScore = potential;
                    bestStartCost = startCost;
                }
            }
            if (bestBase < 0) continue;
            routing::Route& route = state.routes[k];
            route.base = bestBase;
            route.type = m;
            started = true;
            while (true) {
                struct Candidate {int node; double delta;};
                std::vector<Candidate> eligible;
                double minCost = std::numeric_limits<double>::infinity();
                double maxCost = -std::numeric_limits<double>::infinity();
                for (int client = 0; client < ProblemParams::N; ++client) {
                    if (!routing::can_insert(state, stats, k, client, route.clients.size())) continue;
                    const double delta = routing::insertion_delta(route, client, route.clients.size());
                    eligible.push_back({client, delta});
                    minCost = std::min(minCost, delta);
                    maxCost = std::max(maxCost, delta);
                }
                if (eligible.empty()) break;
                const double threshold = minCost + alpha * (maxCost - minCost);
                std::vector<int> rcl;
                for (const auto& candidate : eligible)
                    if (candidate.delta <= threshold + 1e-9) rcl.push_back(candidate.node);
                const int selected = rcl[std::uniform_int_distribution<int>(
                    0, static_cast<int>(rcl.size()) - 1)(rng)];
                route.clients.push_back(selected);
                const double amount = ProblemParams::q[selected][m];
                stats.vehicleLoad[k] += amount;
                if (bestBase != ProblemParams::depot) stats.storageUsed[bestBase][m] += amount;
                stats.collected[m] += amount;
                stats.served[selected][m] = true;
                if (stats.collected[m] >= ProblemParams::D[m] - 1e-9) break;
            }
        }
        if (!started) state.routes[k] = {};
    }
    return routing::build(state);
}
