#include "ae/routing.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

int main() {
    constexpr int N = 256;
    ProblemInstance problem;
    problem.N=N; problem.M=1; problem.K=1; problem.maxP=1;
    problem.MCC={0}; problem.D={0};
    problem.d.assign(N, VECTOR<double>(N, 0.0));
    problem.S.assign(N, VECTOR<double>(1, N));
    problem.q.assign(N, VECTOR<double>(1, 1));
    for (int i=0; i<N; ++i)
        for (int j=0; j<N; ++j)
            problem.d[i][j] = i==j ? 0.0 :
                std::hypot(static_cast<double>(i-j), static_cast<double>((i*17+j*13)%11));
    ProblemParams::apply(problem);
    routing::Route route;
    route.base = 0; route.type = 0;
    for (int i=1; i<=128; ++i) route.clients.push_back(i);
    const double original = routing::route_distance(route);
    const int repetitions = 100000;
    double naiveSum=0.0, fastSum=0.0;
    auto start = std::chrono::steady_clock::now();
    for (int i=0; i<repetitions; ++i) {
        const int client = 129+i%100;
        const int pos = (i*37)%129;
        auto copy = route;
        copy.clients.insert(copy.clients.begin()+pos, client);
        naiveSum += routing::route_distance(copy) - original;
    }
    const double naiveTime = std::chrono::duration<double>(
        std::chrono::steady_clock::now()-start).count();
    start = std::chrono::steady_clock::now();
    for (int i=0; i<repetitions; ++i) {
        const int client = 129+i%100;
        const int pos = (i*37)%129;
        fastSum += routing::insertion_delta(route, client, pos);
    }
    const double fastTime = std::chrono::duration<double>(
        std::chrono::steady_clock::now()-start).count();
    if (std::abs(naiveSum-fastSum) > 1e-6) {
        std::cerr << "Las evaluaciones no coinciden: " << naiveSum << " vs " << fastSum << '\n';
        return 1;
    }
    std::cout << std::fixed << std::setprecision(5)
              << "Intentos: " << repetitions << "\n"
              << "Naive (segundos): " << naiveTime << "\n"
              << "Incremental (segundos): " << fastTime << "\n"
              << "Aceleracion microbenchmark: " << naiveTime/fastTime << "x\n";
}
