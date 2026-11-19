#include "algorithm.hpp"
#include "ae/routing.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
constexpr unsigned int cantidadSemillas = 30;
const fs::path carpetaInstancias = "instances";
const fs::path carpetaResultados = "resultados/ejecuciones";

// Lee un valor desde la terminal.
// Enter conserva el valor predeterminado.
// Repite la pregunta si el valor es incorrecto.
template <typename T, typename Validator>
T solicitar(
    const std::string& nombre,
    T valorDefecto,
    Validator validar
) {
    while (true) {
        std::cout << nombre
                  << " [" << valorDefecto << "]: ";

        std::string entrada;

        if (!std::getline(std::cin, entrada) ||
            entrada.find_first_not_of(" \t\r") == std::string::npos) {
            return valorDefecto;
        }

        std::istringstream stream(entrada);
        T valor{};
        std::string sobrante;

        if ((stream >> valor) &&
            !(stream >> sobrante) &&
            validar(valor)) {
            return valor;
        }

        std::cout << "Valor invalido. Intenta nuevamente.\n";
    }
}

std::vector<fs::path> solicitarInstancias() {
    std::cout << "Ruta o nombre de la instancia [Enter = todas en instances]: ";
    std::string entrada;
    std::getline(std::cin, entrada);
    const auto inicio = entrada.find_first_not_of(" \t\r");
    if (inicio != std::string::npos) {
        fs::path ruta = entrada.substr(inicio, entrada.find_last_not_of(" \t\r") - inicio + 1);
        if (!ruta.has_parent_path() && !fs::exists(ruta)) {
            ruta = carpetaInstancias / ruta;
        }
        return {ruta};
    }

    std::vector<fs::path> instancias;
    for (const auto& archivo : fs::directory_iterator(carpetaInstancias)) {
        if (archivo.is_regular_file()) {
            instancias.push_back(archivo.path());
        }
    }
    if (instancias.empty()) {
        throw std::runtime_error("No se encontraron archivos en " + carpetaInstancias.string());
    }
    std::sort(instancias.begin(), instancias.end());
    return instancias;
}

// Configura los parametros geneticos.
void configurarParametros() {
    using namespace GeneticParams;

    std::cout << "\n================================\n";
    std::cout << " CONFIGURACION DEL ALGORITMO\n";
    std::cout << "================================\n";
    std::cout << "Presiona Enter para usar el valor\n";
    std::cout << "que aparece entre corchetes.\n\n";

    A = solicitar<int>(
        "A - Numero de islas",
        4,
        [](int x) { return x >= 1; }
    );

    B = solicitar<int>(
        "B - Individuos por isla",
        20,
        [](int x) { return x >= 2; }
    );

    C = solicitar<int>(
        "C - Generaciones maximas",
        100,
        [](int x) { return x >= 1; }
    );

    D = solicitar<int>(
        "D - Intervalo de migracion",
        10,
        [](int x) { return x >= 1; }
    );

    E = solicitar<int>(
        "E - Individuos migrantes",
        std::min(2, B),
        [](int x) {
            return x >= 0 && x <= GeneticParams::B;
        }
    );

    F = solicitar<int>(
        "F - Penalizacion por demanda faltante",
        1000,
        [](int x) { return x >= 0; }
    );

    G = solicitar<double>(
        "G - Probabilidad de mutacion (0 a 1)",
        0.25,
        [](double x) {
            return std::isfinite(x) &&
                   x >= 0.0 && x <= 1.0;
        }
    );

    patience = solicitar<int>(
        "Generaciones sin mejora (0 = desactivar)",
        30,
        [](int x) { return x >= 0; }
    );
}

// Muestra los parametros seleccionados.
void mostrarConfiguracion(
    unsigned int semillaInicial,
    int logEvery
) {
    using namespace GeneticParams;

    std::cout << "\n================================\n";
    std::cout << " RESUMEN DE CONFIGURACION\n";
    std::cout << "================================\n";

    std::cout << "Islas:                " << A << '\n';
    std::cout << "Poblacion por isla:   " << B << '\n';
    std::cout << "Generaciones:         " << C << '\n';
    std::cout << "Intervalo migracion:  " << D << '\n';
    std::cout << "Migrantes:            " << E << '\n';
    std::cout << "Penalizacion:         " << F << '\n';
    std::cout << "Probabilidad mutacion:" << G << '\n';
    std::cout << "Paciencia:            " << patience << '\n';
    std::cout << "Semillas:             " << semillaInicial << " a "
              << semillaInicial + (cantidadSemillas - 1) << '\n';
    std::cout << "Registro cada:        " << logEvery << '\n';
}

void escribirResultado(std::ostream& salida, const Evaluation& resultado) {
    salida << "\nRESULTADOS\n"
           << "Costo total: " << resultado.total() << '\n'
           << "Costo transporte: " << resultado.transportCost << '\n'
           << "Penalizacion demanda: " << resultado.demandPenalty << '\n'
           << "Factible: " << (resultado.feasible ? "Si" : "No") << '\n'
           << "\nDemanda recolectada:\n";
    for (int m = 0; m < ProblemParams::M; ++m) {
        salida << "Tipo " << (m + 1) << ": " << resultado.delivered[m]
               << " / " << ProblemParams::D[m] << '\n';
    }
}

void escribirSolucion(std::ostream& salida, const solution& mejor) {
    const auto estado = routing::extract(mejor);
    const auto& nodos = ProblemParams::nodeIds;
    salida << "\nSOLUCION\nCentros de acopio instalados:";
    if (estado.activeCenters.empty()) {
        salida << " Ninguno";
    }
    for (int centro : estado.activeCenters) {
        salida << ' ' << nodos.at(centro);
    }

    salida << "\nRutas de los vehiculos:\n";
    for (std::size_t k = 0; k < estado.routes.size(); ++k) {
        const auto& ruta = estado.routes[k];
        salida << "Vehiculo " << (k + 1) << ": ";
        if (ruta.clients.empty()) {
            salida << "Sin uso\n";
            continue;
        }
        const int base = nodos.at(ruta.base);
        salida << "tipo " << (ruta.type + 1) << ", "
               << (ruta.base == ProblemParams::depot ? "deposito " : "centro ")
               << base << " | " << base;
        for (int cliente : ruta.clients) {
            salida << " -> " << nodos.at(cliente);
        }
        salida << " -> " << base << '\n';
    }
}

bool ejecutarInstancia(const fs::path& instancia, const fs::path& destino,
                       unsigned int semillaInicial, int logEvery) {
    if (read_instance(instancia.string()) != 0) {
        return false;
    }

    std::ofstream salida(destino);
    if (!salida) {
        throw std::runtime_error("No se pudo crear " + destino.string());
    }
    salida << std::setprecision(12) << "Instancia: " << instancia.filename().string() << '\n';
    std::cout << "\nEjecutando " << instancia.filename().string()
              << " con " << cantidadSemillas << " semillas..." << std::endl;

    bool todasFactibles = true;
    for (unsigned int i = 0; i < cantidadSemillas; ++i) {
        const unsigned int semilla = semillaInicial + i;
        GeneticParams::rng.seed(semilla);
        salida << "\n================================\nSemilla: " << semilla << '\n';
        IslandEA algoritmo;
        if (logEvery == 0) {
            algoritmo.run();
        } else {
            algoritmo.run(logEvery, salida);
        }
        const solution mejor = algoritmo.getGlobalBest();
        const Evaluation resultado = evaluate_solution(mejor);
        escribirResultado(salida, resultado);
        escribirSolucion(salida, mejor);
        salida.flush();
        if (!salida) {
            throw std::runtime_error("Error escribiendo " + destino.string());
        }
        todasFactibles = todasFactibles && resultado.feasible;
    }

    salida.close();
    if (!salida) {
        throw std::runtime_error("Error cerrando " + destino.string());
    }
    std::cout << "Resultados guardados en " << destino.string() << '\n';
    return todasFactibles;
}

} // namespace

int main() {
    try {
        std::cout << "================================\n";
        std::cout << " ALGORITMO EVOLUTIVO POR ISLAS\n";
        std::cout << "================================\n\n";

        const auto instancias = solicitarInstancias();
        configurarParametros();

        const auto semillaInicial = static_cast<unsigned int>(solicitar<long long>(
            "Primera semilla del conjunto",
            42,
            [](long long semilla) {
                return semilla >= 0 &&
                       semilla <= std::numeric_limits<unsigned int>::max() - (cantidadSemillas - 1);
            }
        ));

        const int logEvery = solicitar<int>(
            "Registrar convergencia cada N generaciones (0 = desactivar)",
            10,
            [](int x) { return x >= 0; }
        );

        mostrarConfiguracion(semillaInicial, logEvery);
        fs::create_directories(carpetaResultados);

        std::set<fs::path> destinos;
        bool exito = true;
        for (const auto& instancia : instancias) {
            const auto nombre = instancia.stem().string();
            auto destino = carpetaResultados / (nombre + ".txt");
            for (int sufijo = 2; !destinos.insert(destino).second; ++sufijo) {
                destino = carpetaResultados / (nombre + "_" + std::to_string(sufijo) + ".txt");
            }
            try {
                if (!ejecutarInstancia(instancia, destino, semillaInicial, logEvery)) {
                    exito = false;
                }
            } catch (const std::exception& e) {
                std::cerr << "Error en " << instancia.string() << ": " << e.what() << '\n';
                exito = false;
            }
        }

        std::cout << "\nEjecucion finalizada.\n";

        return exito ? 0 : 1;

    } catch (const std::exception& e) {
        std::cerr << "\nError: " << e.what() << '\n';
        return 1;
    }
}
