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
    int N;           // Número de nodos en la red.
    int M;           // Número tipos de leche.
    int K;           // Número de vehiculos.
    int maxQ;        // Capacidad de carga máxima de los vehiculos.
    int maxP;        // Cantidad máxima de centros de acopio instalados.
    int maxR;        // Distancia máxima entre dos nodos que puede recorrer un vehiculo.
    VECTOR<double> D; // Demanda de cada tipo de leche.
    VECTOR<int> MCC; // Indices de los nodos que pueden ser centros de acopio.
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
    TENSOR<double> f; // f[k, i, j] : Leche transportada por el vehiculo k al recorrer el arco (i, j).
};

double EvalFuntion(solution& sol) {
    double ret = 0.0f;
    int j;
    for (int k = 0;k < ProblemParams::K;k++) {
        for (int i = 0;i < ProblemParams::N;i++) {
            j = sol.ruta[k][i];
            if (j != -1)
                ret += ProblemParams::d[i][j];
        }
    }
    return ret;
}

// Función para leer la instancia con formato CPLEX-like
int read_instance(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "No se pudo abrir el archivo: " << filepath << std::endl;
        return 1;
    }

    std::string line, token, eq; // Declaramos 'eq' aquí para usarla en todo el bucle
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::istringstream iss(line);
        iss >> token;

        // Ignorar prefijos "set" o "param"
        if (token == "set" || token == "param") {
            iss >> token;
        }

        if (token == "Nodes:") {
            iss >> eq; // Consume el "="
            std::string node;
            ProblemParams::N = 0;
            while (iss >> node && node != ";") {
                ProblemParams::N++;
            }
        } 
        else if (token == "I:") {
            // Lógica para granjas (excluye depósito)
        }
        else if (token == "C:") {
            iss >> eq; // Consume el "="
            std::string loc;
            while (iss >> loc && loc != ";") {
                ProblemParams::MCC.push_back(std::stoi(loc));
            }
        }
        else if (token == "MC:") {
            iss >> eq >> ProblemParams::maxP; // 'eq' ya está definido
        }
        else if (token == "K:") {
            iss >> eq; // Consume el "="
            std::string truck;
            ProblemParams::K = 0;
            while (iss >> truck && truck != ";") {
                ProblemParams::K++;
            }
        }
        else if (token == "Q:") {
            // Lógica para capacidad de camiones
        }
        else if (token == "MT:") {
            // Lógica para máximo de camiones pequeños
        }
        else if (token == "P:") {
            iss >> eq; // Consume el "="
            // Leer demandas
        }
        else if (token == "qu:") {
            iss >> eq; // Consume el "="
            ProblemParams::q.assign(ProblemParams::N, VECTOR<double>(3, 0.0));
            // Leer producción
        }
        else if (token == "cap:") {
            iss >> eq; // Consume el "="
            ProblemParams::S.assign(ProblemParams::N, VECTOR<double>(3, 0.0));
            // Leer capacidades de MCC
        }
        else if (token == "c") {
            // Leer matriz de distancias
            std::string header; 
            std::getline(file, header); // Ignora la fila de IDs
            ProblemParams::d.assign(ProblemParams::N, VECTOR<double>(ProblemParams::N, 0.0));
            
            for (int i = 0; i < ProblemParams::N; ++i) {
                std::getline(file, line);
                std::istringstream row_iss(line);
                std::string row_id;
                row_iss >> row_id;
                for (int j = 0; j < ProblemParams::N; ++j) {
                    row_iss >> ProblemParams::d[i][j];
                }
            }
        }
    }
    file.close();
    return 0;
}