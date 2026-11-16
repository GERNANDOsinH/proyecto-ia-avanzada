#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <cmath>
#include <string>
#include <sys/stat.h> // Para crear directorios si es necesario

// Definiciones de tipos del entorno original (utils.hpp)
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
    double maxQ;      // Capacidad de carga máxima de los vehiculos.
    double maxR;      // Distancia máxima entre dos nodos que puede recorrer un vehiculo.
    VECTOR<double> D; // Demanda de cada tipo de leche.
    VECTOR<int> MCC;  // Indices de los nodos que pueden ser centros de acopio.
    MATRIZ<double> S; // Capacidad máxima de almacenar de cada centro de acopio. 
    MATRIZ<double> d; // Distancia entre cada nodo.
    MATRIZ<double> q; // Producción de cada tipo de leche en cada nodo, 0 no lo produce.
};

/**
 * Genera automáticamente una instancia con n nodos y la almacena en ProblemParams.
 */
void generar_instancia(int N, unsigned int seed) {
    std::mt19937 rng(seed);
    
    ProblemParams::N = N;
    ProblemParams::M = std::max(2, N / 5);    // Tipos de leche proporcionales a N
    ProblemParams::K = std::max(1, N / 3);    // Vehículos proporcionales a N
    ProblemParams::maxQ = 500.0;              // Capacidad máxima de carga
    ProblemParams::maxP = std::max(1, N / 4); // Máximo centros de acopio a instalar
    ProblemParams::maxR = 150.0;              // Distancia máxima de recorrido

    int M = ProblemParams::M;

    // Generar coordenadas 2D para calcular distancias euclidianas realistas
    VECTOR<double> coord_x(N);
    VECTOR<double> coord_y(N);
    std::uniform_real_distribution<double> dist_Coord(0.0, 200.0);

    for (int i = 0; i < N; ++i) {
        coord_x[i] = dist_Coord(rng);
        coord_y[i] = dist_Coord(rng);
    }

    // Matriz de distancias d[N][N]
    ProblemParams::d.assign(N, VECTOR<double>(N, 0.0));
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            if (i != j) {
                double dx = coord_x[i] - coord_x[j];
                double dy = coord_y[i] - coord_y[j];
                ProblemParams::d[i][j] = std::sqrt(dx * dx + dy * dy);
            }
        }
    }

    // Demandas D[M]
    std::uniform_real_distribution<double> dist_Demand(50.0, 300.0);
    ProblemParams::D.resize(M);
    for (int m = 0; m < M; ++m) {
        ProblemParams::D[m] = dist_Demand(rng);
    }

    // Producción q[N][M]
    std::uniform_real_distribution<double> dist_Prod(0.0, 100.0);
    std::bernoulli_distribution dist_HasProd(0.6); 
    ProblemParams::q.assign(N, VECTOR<double>(M, 0.0));
    for (int i = 0; i < N; ++i) {
        for (int m = 0; m < M; ++m) {
            if (dist_HasProd(rng)) {
                ProblemParams::q[i][m] = dist_Prod(rng);
            }
        }
    }

    // Nodos candidatos a Centro de Acopio (MCC) y su capacidad S[N][M]
    ProblemParams::MCC.clear();
    ProblemParams::S.assign(N, VECTOR<double>(M, 0.0));
    std::bernoulli_distribution dist_IsMCC(0.5); 
    std::uniform_real_distribution<double> dist_Cap(100.0, 500.0);

    for (int i = 0; i < N; ++i) {
        if (dist_IsMCC(rng)) {
            ProblemParams::MCC.push_back(i);
            for (int m = 0; m < M; ++m) {
                ProblemParams::S[i][m] = dist_Cap(rng);
            }
        }
    }
}

/**
 * Guarda automáticamente el estado actual de ProblemParams en el archivo especificado.
 */
void guardar_instancia(const std::string& filepath) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        std::cerr << "Error al abrir el archivo para guardar: " << filepath << std::endl;
        return;
    }

    // Guardar escalares principales
    out << ProblemParams::N << " " << ProblemParams::M << " " << ProblemParams::K << "\n";
    out << ProblemParams::maxQ << " " << ProblemParams::maxP << " " << ProblemParams::maxR << " " << "\n";

    // Demandas
    for (double d : ProblemParams::D) out << d << " ";
    out << "\n";

    // Nodos MCC
    out << ProblemParams::MCC.size() << "\n";
    for (int id : ProblemParams::MCC) out << id << " ";
    out << "\n";

    // Capacidades S [N x M]
    for (int i = 0; i < ProblemParams::N; ++i) {
        for (int m = 0; m < ProblemParams::M; ++m) {
            out << ProblemParams::S[i][m] << " ";
        }
        out << "\n";
    }

    // Distancias d [N x N]
    for (int i = 0; i < ProblemParams::N; ++i) {
        for (int j = 0; j < ProblemParams::N; ++j) {
            out << ProblemParams::d[i][j] << " ";
        }
        out << "\n";
    }

    // Producción q [N x M]
    for (int i = 0; i < ProblemParams::N; ++i) {
        for (int m = 0; m < ProblemParams::M; ++m) {
            out << ProblemParams::q[i][m] << " ";
        }
        out << "\n";
    }

    out.close();
}

int main() {
    int n_instancias = 5;  // Cantidad de instancias a generar (n)
    int n_nodos = 25;      // Cantidad de nodos (n) por instancia

    std::cout << "=== INICIANDO GENERACIÓN AUTOMÁTICA DE INSTANCIAS ===" << std::endl;

    for (int i = 1; i <= n_instancias; ++i) {
        // 1. Generar la instancia en memoria (ProblemParams)
        unsigned int semilla = 100 + i * 15;
        generar_instancia(n_nodos, semilla);

        // 2. Construir la ruta/nombre del archivo de manera automática
        std::string nombre_archivo = "instancia_N" + std::to_string(n_nodos) + "_id" + std::to_string(i) + ".txt";

        // 3. Guardar automáticamente en el disco
        guardar_instancia(nombre_archivo);
        std::cout << "[Guardado Automático] -> " << nombre_archivo << std::endl;
    }

    std::cout << "\n¡Todas las instancias han sido generadas y guardadas con éxito!" << std::endl;
    return 0;
}