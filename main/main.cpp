#include "algorithm.hpp"
#include "ae/routing.hpp"

#include <iostream>
#include <string>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <stdexcept>
#include <chrono>

namespace fs = std::filesystem;

const fs::path carpetaResultados = "resultados";

int main(int argc, char* argv[]) {

    if (argc != 13 && argc != 14) {
        std::cerr << "Uso: " << argv[0]
                  << " instancia output seed A B C D E F G patience logEvery [segundos]\n";
        return 1;
    }

    try {
        std::string instancia = argv[1];
        std::string output = argv[2];

        // Cargar instancia.
        if (read_instance(instancia) == -1) {
            std::cerr << "Error al leer la instancia\n";
            return 1;
        }

        // Configurar parámetros genéticos.
        const auto seed = std::stoul(argv[3]);
        GeneticParams::rng.seed(seed);

        GeneticParams::A = std::stoi(argv[4]);
        GeneticParams::B = std::stoi(argv[5]);
        GeneticParams::C = std::stoi(argv[6]);
        GeneticParams::D = std::stoi(argv[7]);
        GeneticParams::E = std::stoi(argv[8]);
        GeneticParams::F = std::stoi(argv[9]);
        GeneticParams::G = std::stod(argv[10]);
        GeneticParams::patience = std::stoi(argv[11]);

        const int logEvery = std::stoi(argv[12]);

        if (logEvery <= 0) {
            throw std::invalid_argument(
                "logEvery debe ser mayor que cero"
            );
        }

        // Crear carpeta de resultados.
        fs::create_directories(carpetaResultados);

        // Construir ruta del archivo CSV.
        fs::path nombreArchivo = fs::path(output).filename();

        if (nombreArchivo.extension() != ".csv") {
            nombreArchivo += ".csv";
        }

        fs::path rutaSalida =
            carpetaResultados / nombreArchivo;

        // Inicializar algoritmo.
        IslandEA algoritmo;

        // Almacenar las capturas temporalmente.
        std::stringstream capturas;

        // Ejecutar algoritmo y registrar convergencia.
        if (argc == 14) {
            const auto tiempo = std::chrono::duration<double>(std::stod(argv[13]));
            algoritmo.run(tiempo, logEvery, capturas);
        } else {
            algoritmo.run(logEvery, capturas);
        }

        // Crear archivo CSV.
        std::ofstream archivo(rutaSalida);

        if (!archivo.is_open()) {
            throw std::runtime_error(
                "No se pudo crear el archivo CSV"
            );
        }

        archivo << "Tiempo(ms),Iteracion,Funcion Objetivo\n";
        archivo << std::setprecision(17);

        // Descartar encabezado original del registro.
        std::string encabezado;
        std::getline(capturas, encabezado);

        int iteracion;
        double mejorCosto;
        double tiempoSegundos;

        // Convertir las capturas al formato CSV.
        while (capturas >> iteracion
                        >> mejorCosto
                        >> tiempoSegundos) {

            archivo << tiempoSegundos * 1000.0 << ","
                    << iteracion << ","
                    << mejorCosto << "\n";
        }

        archivo.close();

        if (!archivo) {
            throw std::runtime_error(
                "Error al escribir el archivo CSV"
            );
        }

        std::cout << "Mejor resultado: "
                  << algoritmo.getGlobalBest().costo
                  << "\n";

        std::cout << "Resultados guardados en: "
                  << rutaSalida << "\n";

        return 0;

    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
    std::cout << GeneticParams::A;
}