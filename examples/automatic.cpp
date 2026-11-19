#include "algorithm.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace fs = std::filesystem;

namespace {

// La carpeta se interpreta desde el directorio donde se ejecuta ae_demo.
const fs::path INSTANCES_DIR = "instances";
const fs::path RESULTS_DIR   = "resultados";

// Enter mantiene el valor indicado; no acepta texto sobrante.
template <typename T, typename Validator>
T solicitar(const std::string& nombre, T defecto, Validator valido) {
    while (true) {
        std::cout << nombre << " [" << defecto << "]: ";
        std::string entrada;
        if (!std::getline(std::cin, entrada))
            throw std::runtime_error("No se pudo leer la entrada de la terminal");
        if (entrada.find_first_not_of(" \t\r\n") == std::string::npos)
            return defecto;

        std::istringstream in(entrada);
        T valor{};
        in >> std::ws;
        if ((in >> valor) && (in >> std::ws).eof() &&
            !(std::is_unsigned<T>::value && entrada.find('-') != std::string::npos) &&
            valido(valor)) {
            return valor;
        }
        std::cout << "  Valor invalido. Intenta otra vez.\n";
    }
}

struct Config {
    unsigned semilla = 42U;
    int logEvery = 100;
};

Config configurar() {
    using namespace GeneticParams;
    std::cout << "\n=== PARAMETROS PARA TODAS LAS INSTANCIAS ===\n"
              << "Presiona Enter para conservar el valor entre corchetes.\n"
              << "C = 10000 por defecto; paciencia = 0 ejecuta todas las generaciones.\n\n";

    A = solicitar<int>("A - Islas", 4, [](int x) { return x >= 1; });
    B = solicitar<int>("B - Poblacion por isla", 20, [](int x) { return x >= 2; });
    C = solicitar<int>("C - Maximo de generaciones", 10000,
                       [](int x) { return x >= 1; });
    D = solicitar<int>("D - Intervalo de migracion (0 = desactivar)", 10,
                       [](int x) { return x >= 0; });
    E = solicitar<int>("E - Migrantes por isla", 2,
                       [](int x) { return x >= 0 && x <= GeneticParams::B; });
    F = solicitar<int>("F - Penalizacion por demanda faltante", 1000,
                       [](int x) { return x >= 0; });
    G = solicitar<double>("G - Probabilidad de mutacion", 0.25,
                          [](double x) { return std::isfinite(x) && x >= 0.0 && x <= 1.0; });
    patience = solicitar<int>("Paciencia (0 = sin parada anticipada)", 0,
                              [](int x) { return x >= 0; });
    Config c;
    c.semilla = solicitar<unsigned>("Semilla (se reinicia en cada instancia)", 42U,
                                    [](unsigned) { return true; });
    c.logEvery = solicitar<int>("Registrar convergencia cada N generaciones (0 = desactivar)",
                               100, [](int x) { return x >= 0; });
    return c;
}

std::vector<fs::path> buscarInstancias() {
    if (!fs::is_directory(INSTANCES_DIR))
        throw std::runtime_error("No existe la carpeta instances/ en el directorio actual: " +
                                 fs::current_path().string());

    std::vector<fs::path> archivos;
    for (const auto& entry : fs::directory_iterator(INSTANCES_DIR)) {
        if (!entry.is_regular_file()) continue;
        std::string extension = entry.path().extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (extension == ".mccp" || extension == ".txt" ||
            extension == ".dat" || extension == ".inst") {
            archivos.push_back(fs::absolute(entry.path()));
        }
    }
    std::sort(archivos.begin(), archivos.end());
    return archivos;
}

void escribirParametros(std::ostream& out, const Config& config) {
    using namespace GeneticParams;
    out << "=== Parametros compartidos ===\n"
        << "A (islas): " << A << '\n'
        << "B (poblacion por isla): " << B << '\n'
        << "C (generaciones maximas): " << C << '\n'
        << "D (intervalo de migracion): " << D << '\n'
        << "E (migrantes): " << E << '\n'
        << "F (penalizacion demanda): " << F << '\n'
        << "G (probabilidad mutacion): " << G << '\n'
        << "patience: " << patience << '\n'
        << "semilla: " << config.semilla << '\n'
        << "registro cada: " << config.logEvery << " generaciones\n\n";
}

// run(logEvery) escribe en un nombre fijo: convergencia.txt.
// Se ejecuta en un directorio temporal privado, para no sobrescribir archivos
// del usuario, y se incorpora su contenido al UNICO resultado de la instancia.
class DirectorioTemporal {
public:
    DirectorioTemporal() {
        const auto marca = std::chrono::steady_clock::now().time_since_epoch().count();
        for (int intento = 0; intento < 100; ++intento) {
            ruta_ = fs::temp_directory_path() /
                ("ae_convergencia_" + std::to_string(marca) + "_" + std::to_string(intento));
            if (fs::create_directory(ruta_)) return;
        }
        throw std::runtime_error("No se pudo crear directorio temporal para convergencia");
    }
    ~DirectorioTemporal() {
        std::error_code ec;
        fs::remove_all(ruta_, ec);
    }
    const fs::path& ruta() const { return ruta_; }
    DirectorioTemporal(const DirectorioTemporal&) = delete;
    DirectorioTemporal& operator=(const DirectorioTemporal&) = delete;
private:
    fs::path ruta_;
};

class CambiarDirectorio {
public:
    explicit CambiarDirectorio(const fs::path& nuevo) : anterior_(fs::current_path()) {
        fs::current_path(nuevo);
    }
    ~CambiarDirectorio() {
        std::error_code ec;
        fs::current_path(anterior_, ec);
    }
    CambiarDirectorio(const CambiarDirectorio&) = delete;
    CambiarDirectorio& operator=(const CambiarDirectorio&) = delete;
private:
    fs::path anterior_;
};

std::string ejecutarYCapturarConvergencia(IslandEA& algoritmo, int logEvery) {
    if (logEvery == 0) {
        algoritmo.run();
        return {};
    }
    DirectorioTemporal temporal;
    {
        CambiarDirectorio cwd(temporal.ruta());
        algoritmo.run(logEvery);
    }
    std::ifstream log(temporal.ruta() / "convergencia.txt");
    if (!log) throw std::runtime_error("El algoritmo no genero convergencia.txt");
    std::ostringstream texto;
    texto << log.rdbuf();
    if (log.bad()) throw std::runtime_error("Error leyendo el archivo de convergencia");
    return texto.str();
}

int idNodo(int indice) {
    return indice >= 0 && indice < static_cast<int>(ProblemParams::nodeIds.size())
        ? ProblemParams::nodeIds[indice] : indice;
}

void escribirRutas(std::ostream& out, const solution& mejor) {
    out << "\n=== Centros abiertos ===\n";
    bool hayCentros = false;
    for (int i = 0; i < static_cast<int>(mejor.y.size()); ++i) {
        if (mejor.y[i] == 1) {
            out << idNodo(i) << ' ';
            hayCentros = true;
        }
    }
    if (!hayCentros) out << "(ninguno)";
    out << "\n\n=== Rutas por vehiculo ===\n";

    for (int k = 0; k < static_cast<int>(mejor.w.size()); ++k) {
        const int tipo = mejor.w[k];
        const int base = mejor.b[k];
        if (tipo == -1) continue;
        out << "Vehiculo " << k + 1 << " | leche " << tipo + 1
            << " | centro " << idNodo(base) << " | recorrido: ";
        if (base < 0 || base >= ProblemParams::N ||
            tipo < 0 || tipo >= ProblemParams::M) {
            out << "INCONSISTENTE\n";
            continue;
        }
        int actual = base;
        double carga = 0.0;
        double distancia = 0.0;
        out << idNodo(actual);
        bool cerro = false;
        for (int paso = 0; paso < ProblemParams::N; ++paso) {
            const int siguiente = mejor.ruta[k][actual];
            if (siguiente < 0 || siguiente >= ProblemParams::N) break;
            out << " -> " << idNodo(siguiente);
            distancia += ProblemParams::d[actual][siguiente];
            if (siguiente == base) { cerro = true; break; }
            carga += ProblemParams::q[siguiente][tipo];
            actual = siguiente;
        }
        if (!cerro) out << " [RUTA INCOMPLETA]";
        out << " | carga " << carga << " | distancia " << distancia << '\n';
    }
}

void escribirEvaluacion(std::ostream& out, const Evaluation& e, const solution& mejor,
                        double segundos) {
    out << std::fixed << std::setprecision(6);
    out << "=== Resultado ===\n"
        << "Estado: " << (e.feasible ? "FACTIBLE" : "NO FACTIBLE") << '\n'
        << "Costo total: " << e.total() << '\n'
        << "Costo transporte: " << e.transportCost << '\n'
        << "Penalizacion demanda: " << e.demandPenalty << '\n'
        << "Tiempo de ejecucion (segundos): " << segundos << '\n';

    out << "\n=== Demanda por tipo ===\n";
    for (int m = 0; m < ProblemParams::M; ++m) {
        const double demanda = ProblemParams::D[m];
        const double atendida = e.delivered[m];
        out << "Tipo " << m + 1 << ": " << atendida << " / " << demanda
            << " | faltante: " << std::max(0.0, demanda - atendida) << '\n';
    }
    if (!e.violations.empty()) {
        out << "\n=== Violaciones ===\n";
        for (const auto& error : e.violations) out << "- " << error << '\n';
    }
    escribirRutas(out, mejor);
}

} // namespace

int main() {
    try {
        std::cout << "======================================\n"
                  << " ALGORITMO EVOLUTIVO - LOTE DE INSTANCIAS\n"
                  << "======================================\n";

        // Se identifican todas las instancias ANTES de pedir los parametros.
        const auto instancias = buscarInstancias();
        if (instancias.empty()) {
            std::cerr << "No se encontraron instancias .mccp, .txt, .dat o .inst en instances/\n";
            return 1;
        }
        std::cout << "Encontradas " << instancias.size() << " instancias:\n";
        for (const auto& instancia : instancias)
            std::cout << "  - " << instancia.filename().string() << '\n';

        const Config config = configurar();
        fs::create_directories(RESULTS_DIR);
        const fs::path carpetaSalida = fs::absolute(RESULTS_DIR);

        std::size_t correctas = 0;
        std::size_t errores = 0;
        for (std::size_t i = 0; i < instancias.size(); ++i) {
            const fs::path& archivo = instancias[i];
            // Se preserva la extension para evitar colisiones (ej.: 19.txt y 19.mccp).
            const fs::path salida = carpetaSalida /
                (archivo.filename().string() + ".resultado.txt");

            std::cout << "\n[" << i + 1 << '/' << instancias.size() << "] "
                      << archivo.filename().string() << " ... " << std::flush;
            std::ofstream out(salida, std::ios::trunc);
            if (!out) {
                std::cerr << "ERROR: no se pudo crear " << salida << '\n';
                ++errores;
                continue;
            }
            out << "Instancia: " << archivo.filename().string() << '\n'
                << "Archivo de entrada: " << archivo.string() << "\n\n";
            escribirParametros(out, config);

            const auto inicio = std::chrono::steady_clock::now();
            try {
                if (read_instance(archivo.string()) != 0)
                    throw std::runtime_error("No se pudo leer o validar la instancia");

                // MISMO ajuste y MISMA semilla para cada instancia (corridas independientes).
                GeneticParams::rng.seed(config.semilla);
                IslandEA algoritmo;
                const std::string convergencia =
                    ejecutarYCapturarConvergencia(algoritmo, config.logEvery);

                const solution mejor = algoritmo.getGlobalBest();
                const Evaluation e = evaluate_solution(mejor, true);
                const auto fin = std::chrono::steady_clock::now();
                const double segundos =
                    std::chrono::duration<double>(fin - inicio).count();
                escribirEvaluacion(out, e, mejor, segundos);

                if (config.logEvery > 0) {
                    out << "\n=== Convergencia (generacion mejor_costo tiempo_segundos) ===\n";
                    out << convergencia;
                }
                if (!out) throw std::runtime_error("Error escribiendo el archivo de resultados");
                if (e.feasible) {
                    ++correctas;
                    std::cout << "OK | costo=" << e.total() << " | "
                              << std::fixed << std::setprecision(2) << segundos << " s\n";
                } else {
                    ++errores;
                    std::cout << "SIN SOLUCION FACTIBLE\n";
                }
            } catch (const std::exception& e) {
                ++errores;
                out << "\nEstado: ERROR\nDetalle: " << e.what() << '\n';
                std::cout << "ERROR: " << e.what() << '\n';
            }
        }

        std::cout << "\n=== RESUMEN DEL LOTE ===\n"
                  << "Instancias procesadas: " << instancias.size() << '\n'
                  << "Soluciones factibles: " << correctas << '\n'
                  << "Errores/no factibles: " << errores << '\n'
                  << "Resultados en: " << carpetaSalida << '\n';
        return errores == 0 ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << "Error general: " << e.what() << '\n';
        return 1;
    }
}
