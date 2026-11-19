#pragma once

#include "ae/problem.hpp"
#include <limits>

struct solution {
    double costo = std::numeric_limits<double>::infinity();
    VECTOR<int> y;       // y[i]: centro abierto
    VECTOR<int> w;       // w[k]: tipo transportado (-1 si no se usa)
    MATRIZ<int> ruta;    // ruta[k][i]: siguiente nodo (-1 si no hay arco)
    MATRIZ<int> z;       // z[i][m]: base del vehiculo que recoge (i,m)
    TENSOR<double> f;    // Reservado para un modelo de flujo posterior; no participa en el costo
    VECTOR<int> b;       // b[k]: base explicita del vehiculo (-1 si no se usa)
};

inline solution empty_solution() {
    solution s;
    s.y.assign(ProblemParams::N, 0);
    s.w.assign(ProblemParams::K, -1);
    s.b.assign(ProblemParams::K, -1);
    s.ruta.assign(ProblemParams::K, VECTOR<int>(ProblemParams::N, -1));
    s.z.assign(ProblemParams::N, VECTOR<int>(ProblemParams::M, -1));
    return s;
}
