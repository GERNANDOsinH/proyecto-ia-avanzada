#include "ae/problem.hpp"

#include <stdexcept>
#include <string>
#include <unordered_set>

namespace {
void nonnegative(double v, const char* field, bool allow_infinity = false) {
    if (std::isnan(v) || v < 0.0 || (!allow_infinity && !std::isfinite(v)))
        throw std::invalid_argument(std::string("Dato invalido: ") + field);
}
}

void ProblemParams::validate(const ProblemInstance& p) {
    if (p.N <= 0 || p.M <= 0 || p.K < 0 || p.maxP < 0 || p.maxP > p.N ||
        p.depot < 0 || p.depot >= p.N)
        throw std::invalid_argument("Dimensiones, deposito o maxP invalidos");
    nonnegative(p.maxQ, "maxQ");
    nonnegative(p.maxR, "maxR", true);
    if (p.D.size() != static_cast<std::size_t>(p.M) ||
        p.S.size() != static_cast<std::size_t>(p.N) ||
        p.d.size() != static_cast<std::size_t>(p.N) ||
        p.q.size() != static_cast<std::size_t>(p.N))
        throw std::invalid_argument("Dimensiones de matrices incorrectas");
    if (!p.vehicleCapacity.empty() && p.vehicleCapacity.size() != static_cast<std::size_t>(p.K))
        throw std::invalid_argument("Capacidades por vehiculo incompletas");
    if (!p.vehicleClass.empty() && p.vehicleClass.size() != static_cast<std::size_t>(p.K))
        throw std::invalid_argument("Clases de vehiculo incompletas");
    if (!p.nodeIds.empty() && p.nodeIds.size() != static_cast<std::size_t>(p.N))
        throw std::invalid_argument("Identificadores de nodos incompletos");
    for (double value : p.D) nonnegative(value, "D");
    for (double value : p.vehicleCapacity) nonnegative(value, "Q[k]");
    for (int i = 0; i < p.N; ++i) {
        if (p.S[i].size() != static_cast<std::size_t>(p.M) ||
            p.q[i].size() != static_cast<std::size_t>(p.M) ||
            p.d[i].size() != static_cast<std::size_t>(p.N))
            throw std::invalid_argument("Dimensiones de fila incorrectas");
        for (double v : p.S[i]) nonnegative(v, "S");
        for (double v : p.q[i]) nonnegative(v, "q");
        for (double v : p.d[i]) nonnegative(v, "d");
        if (std::abs(p.d[i][i]) > 1e-9)
            throw std::invalid_argument("La diagonal de d debe ser cero");
    }
    std::unordered_set<int> centers;
    for (int c : p.MCC)
        if (c < 0 || c >= p.N || !centers.insert(c).second)
            throw std::invalid_argument("Centro candidato invalido o repetido");
    std::unordered_set<int> ids;
    for (int id : p.nodeIds)
        if (!ids.insert(id).second)
            throw std::invalid_argument("Identificador de nodo repetido");
}

void ProblemParams::apply(const ProblemInstance& p) {
    validate(p);
    ProblemInstance next = p; // Todas las asignaciones potencialmente fallidas antes del commit.
    if (next.vehicleCapacity.empty()) next.vehicleCapacity.assign(next.K, next.maxQ);
    N = next.N; M = next.M; K = next.K; maxP = next.maxP;
    depot = next.depot; maxR = next.maxR; maxQ = next.maxQ;
    D.swap(next.D); MCC.swap(next.MCC); S.swap(next.S); d.swap(next.d);
    q.swap(next.q); vehicleCapacity.swap(next.vehicleCapacity);
    vehicleClass.swap(next.vehicleClass); nodeIds.swap(next.nodeIds);
}

ProblemInstance ProblemParams::snapshot() {
    ProblemInstance p;
    p.N=N; p.M=M; p.K=K; p.maxP=maxP; p.depot=depot;
    p.maxR=maxR; p.maxQ=maxQ; p.D=D; p.MCC=MCC;
    p.S=S; p.d=d; p.q=q; p.vehicleCapacity=vehicleCapacity;
    p.vehicleClass=vehicleClass; p.nodeIds=nodeIds;
    return p;
}
