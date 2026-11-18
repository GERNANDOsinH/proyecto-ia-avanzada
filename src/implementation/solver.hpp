#pragma once
#include <bits/stdc++.h>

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

struct Island {
    VECTOR<solution> poblacion;
    std::mt19937 rng;

    solution init(double alpha = 0.3);
    void evalFunction();
    void cruzar();
    void mutar();
    void iteration();
    void importar(const VECTOR<solution>& immigrants);
    VECTOR<solution> exportar(int count) const;
    solution getBest() const;
};

class IslandAlgorithm {
    protected:
        VECTOR<Island> islas;
        void migrar();
        void iteration(int gen);
    public:
        IslandAlgorithm();
        void run();
        void run(int step);
        solution getBest() const;
};