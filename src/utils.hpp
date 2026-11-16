#pragma once

#include <vector>
#include <random>

template <typename T>
using VECTOR = std::vector<T>;

template <typename T>
using MATRIZ = std::vector<std::vector<T>>;

template <typename T>
using TENSOR = std::vector<std::vector<std::vector<T>>>;

namespace ProblemParams {
    int N;            // Número de nodos en la red.
    int M;            // Número tipos de leche.
    int K;            // Número de vehiculos.
    int maxP;         // Cantidad máxima de centros de acopio instalados.
    double maxR;      // Distancia máxima entre dos nodos que puede recorrer un vehiculo.
    double maxQ;      // Capacidad de carga máxima de los vehiculos.
    VECTOR<double> D; // Demanda de cada tipo de leche.
    VECTOR<int> MCC;  // Indices de los nodos que pueden ser centros de acopio.
    MATRIZ<double> S; // Capacidad máxima de almacenar de cada centro de acopio. 
    MATRIZ<double> d; // Distancia entre cada nodo.
    MATRIZ<double> q; // Producción de cada tipo de leche en cada nodo, 0 no lo produce.
};

namespace GeneticParams {
    int A;    // Número de Islas.
    int B;    // Tamaño población en cada isla.
    int C;    // Número de generaciones máxima.
    int D;    // Intervalo entre migraciones.
    int E;    // Número de individuos que migran.
    int F;    // Penalización por no satisfacer la demanda.
    double G; // Probabilidad de mutación.

    std::mt19937 rng; // Semilla para los motores de números aleatorios.
};

struct solution {
    double costo;     // Costo final de la solución.
    VECTOR<int> y;    // Nodos en el que se instala un centro de acopio.
    VECTOR<int> w;    // w[k] tipo de leche que el vehiculo k transportara.
    MATRIZ<int> ruta; // ruta[k, i] : Nodo al que va el vehiculo k desde el nodo i.
    MATRIZ<int> z;    // z[i, m] : Centro de acopio al que envia leche de calidad m el nodo i.
    TENSOR<double> f; // Variable de flujo
};

double EvalFuntion(solution& sol) {
    double ret = 0.0f;
    MATRIZ<bool> recolectado(ProblemParams::N, VECTOR<bool>(ProblemParams::M, false));
    for (int k = 0;k < ProblemParams::K;k++) {
        for (int i = 0;i < ProblemParams::N;i++) {
            const int j = sol.ruta[k][i];
            if (j >= 0 && j < ProblemParams::N)
                ret += ProblemParams::d[i][j];

            if (j >= 0 && j < ProblemParams::N &&
                k < static_cast<int>(sol.w.size()) &&
                sol.w[k] >= 0 && sol.w[k] < ProblemParams::M &&
                j < static_cast<int>(sol.z.size()) &&
                sol.w[k] < static_cast<int>(sol.z[j].size()) &&
                sol.z[j][sol.w[k]] >= 0) {
                recolectado[j][sol.w[k]] = true;
            }
        }
    }

    for (int m = 0; m < ProblemParams::M; ++m) {
        double cantidad_recolectada = 0.0;
        for (int i = 0; i < ProblemParams::N; ++i) {
            if (recolectado[i][m]) {
                cantidad_recolectada += ProblemParams::q[i][m];
            }
        }
        const double faltante = ProblemParams::D[m] - cantidad_recolectada;
        if (faltante > 0.0) {
            ret += GeneticParams::F * faltante;
        }
    }
    return ret;
}

int read_instance(const std::string& filepath) {
    std::ifstream in(filepath);
    if (!in.is_open()) {
        std::cerr << "Error al abrir el archivo para lectura: " << filepath << std::endl;
        return -1;
    }

    in >> ProblemParams::N >> ProblemParams::M >> ProblemParams::K;
    in >> ProblemParams::maxQ >> ProblemParams::maxP >> ProblemParams::maxR;

    int N = ProblemParams::N;
    int M = ProblemParams::M;

    ProblemParams::D.resize(M);
    for (int m = 0; m < M; ++m) {
        in >> ProblemParams::D[m];
    }

    int mcc_size;
    in >> mcc_size;
    ProblemParams::MCC.resize(mcc_size);
    for (int i = 0; i < mcc_size; ++i) {
        in >> ProblemParams::MCC[i];
    }

    ProblemParams::S.assign(N, VECTOR<double>(M));
    for (int i = 0; i < N; ++i) {
        for (int m = 0; m < M; ++m) {
            in >> ProblemParams::S[i][m];
        }
    }

    ProblemParams::d.assign(N, VECTOR<double>(N));
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            in >> ProblemParams::d[i][j];
        }
    }

    ProblemParams::q.assign(N, VECTOR<double>(M));
    for (int i = 0; i < N; ++i) {
        for (int m = 0; m < M; ++m) {
            in >> ProblemParams::q[i][m];
        }
    }

    in.close();
    return 0;
}