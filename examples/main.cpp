
#include "algorithm.hpp"

#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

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

        if (!std::getline(std::cin, entrada)) {
            throw std::runtime_error(
                "Entrada finalizada inesperadamente"
            );
        }

        if (entrada.empty()) {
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

// Solicita la ruta de la instancia.
std::string solicitarInstancia() {
    while (true) {
        std::cout << "Ruta del archivo de instancia: ";

        std::string ruta;

        if (!std::getline(std::cin, ruta)) {
            throw std::runtime_error(
                "No se ingreso una instancia"
            );
        }

        if (!ruta.empty()) {
            return ruta;
        }

        std::cout << "La ruta no puede estar vacia.\n";
    }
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
        2,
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
    unsigned int seed,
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
    std::cout << "Semilla:              " << seed << '\n';
    std::cout << "Registro cada:        " << logEvery << '\n';
}

} // namespace

int main() {
    try {
        std::cout << "================================\n";
        std::cout << " ALGORITMO EVOLUTIVO POR ISLAS\n";
        std::cout << "================================\n\n";

        // 1. Solicitar instancia.
        const std::string instancia = solicitarInstancia();

        // 2. Leer instancia.
        if (read_instance(instancia) != 0) {
            std::cerr << "Error al cargar la instancia.\n";
            return 1;
        }

        // 3. Configurar parametros geneticos.
        configurarParametros();

        // 4. Configurar semilla.
        const unsigned int seed = solicitar<unsigned int>(
            "Semilla aleatoria",
            42U,
            [](unsigned int) { return true; }
        );

        GeneticParams::rng.seed(seed);

        // 5. Configurar registro de convergencia.
        const int logEvery = solicitar<int>(
            "Registrar convergencia cada N generaciones (0 = desactivar)",
            10,
            [](int x) { return x >= 0; }
        );

        // 6. Mostrar configuracion.
        mostrarConfiguracion(seed, logEvery);

        std::cout << "\nIniciando algoritmo...\n\n";

        // 7. Inicializar algoritmo evolutivo.
        IslandEA algoritmo;

        // 8. Ejecutar.
        if (logEvery == 0) {
            algoritmo.run();
        } else {
            algoritmo.run(logEvery);
        }

        // 9. Recuperar mejor solucion.
        const solution mejor = algoritmo.getGlobalBest();

        // 10. Evaluar resultado.
        const Evaluation resultado =
            evaluate_solution(mejor, true);

        // 11. Mostrar resultados.
        std::cout << "\n================================\n";
        std::cout << " RESULTADOS\n";
        std::cout << "================================\n";

        std::cout << "Costo total: "
                  << resultado.total() << '\n';

        std::cout << "Costo transporte: "
                  << resultado.transportCost << '\n';

        std::cout << "Penalizacion demanda: "
                  << resultado.demandPenalty << '\n';

        std::cout << "Factible: "
                  << (resultado.feasible ? "Si" : "No")
                  << '\n';

        std::cout << "\nDemanda recolectada:\n";

        for (int m = 0; m < ProblemParams::M; ++m) {
            std::cout << "Tipo " << (m + 1)
                      << ": " << resultado.delivered[m]
                      << " / " << ProblemParams::D[m]
                      << '\n';
        }

        std::cout << "\nEjecucion finalizada.\n";

        return resultado.feasible ? 0 : 1;

    } catch (const std::exception& e) {
        std::cerr << "\nError: " << e.what() << '\n';
        return 1;
    }
}
