#include "ae/evaluation.hpp"

#include <cmath>

Evaluation evaluate_solution(const solution& s, bool explain) {
    constexpr double eps = 1e-9;
    Evaluation e;

    const int N = ProblemParams::N;
    const int M = ProblemParams::M;
    const int K = ProblemParams::K;

    e.delivered.assign(M, 0.0); // Se inicializa la solución con 0 entrega

    // Función lambda, detecta si es factible y de ser posible almacena el motivo.
    auto fail = [&](const char* why) {
        e.feasible = false;
        if (explain) e.violations.emplace_back(why);
    };

    // Verifica que las dimensiones sean válidas
    if (N <= 0 || M <= 0 || K < 0 || static_cast<int>(s.y.size()) != N ||
        static_cast<int>(s.w.size()) != K || static_cast<int>(s.b.size()) != K ||
        static_cast<int>(s.ruta.size()) != K || static_cast<int>(s.z.size()) != N) {
        fail("Dimensiones de solucion invalidas");
        return e;
    }
    for (int k = 0; k < K; ++k)
        if (static_cast<int>(s.ruta[k].size()) != N) {
            fail("Dimension de ruta invalida"); return e;
        }
    for (int i = 0; i < N; ++i)
        if (static_cast<int>(s.z[i].size()) != M) {
            fail("Dimension de asignaciones invalida"); return e;
        }
    
    // Acá termina la comprobación de dimensiones.
    
    int centers = 0;
    for (int i = 0; i < N; ++i) {
        if (s.y[i] != 0 && s.y[i] != 1) fail("y no es binaria");
        // El deposito siempre esta disponible, incluso si una solucion anterior lo marca en y.
        if (s.y[i] == 1 && i != ProblemParams::depot) {
            ++centers;
            if (!ProblemParams::base_allowed(i)) fail("Centro abierto fuera de MCC");
        }
    }
    if (centers > ProblemParams::maxP) fail("Se excedio maxP");

    MATRIZ<int> visits(N, VECTOR<int>(M, 0));
    MATRIZ<double> storage(N, VECTOR<double>(M, 0.0));
    for (int k = 0; k < K; ++k) {
        const int milk = s.w[k], base = s.b[k];
        bool hasEdges = false;
        // Verifica que se va a nodos dentro del dominio.
        for (int next : s.ruta[k]) {
            if (next < -1 || next >= N) fail("Arco fuera de rango");
            if (next != -1) hasEdges = true;
        }
        if (milk == -1 && base == -1 && !hasEdges) continue;
        // Verifica que un vehiculo transporta un tipo de leche inválida.
        if (milk < 0 || milk >= M || base < 0 || base >= N || !hasEdges) {
            fail("Vehiculo inactivo o base/tipo incoherente");
            continue;
        }
        const bool direct = base == ProblemParams::depot;
        
        // Verifica que una ruta no use un centro de acopio que no este abierto.
        if (!direct && s.y[base] != 1) fail("Ruta usa un centro no abierto");

        VECTOR<bool> seen(N, false);
        int current = base;
        double load = 0.0;
        bool closed = false;
        for (int step = 0; step < N; ++step) {
            if (seen[current]) { fail("Ciclo irregular"); break; }
            seen[current] = true;
            int next = s.ruta[k][current];
            if (next < 0 || next >= N) { fail("Ruta no cerrada"); break; }
            e.transportCost += ProblemParams::d[current][next]; // Se agrega a la función objetivo el coste por usar una ruta.
            if (!ProblemParams::edge_allowed(current, next)) fail("Arco excede maxR"); // Detección movimiento inválido.
            if (next == base) {
                if (current == base) fail("Ruta vacia con bucle propio"); // Detección la ruta dejo de avanzar.
                closed = true;
                break;
            }
            // Se detecta que el vehiculo volvio prematuramente al deposito.
            if (next == ProblemParams::depot && next != base) {
                fail("Ruta pasa por el deposito como cliente");
                break;
            }
            if (next == base || seen[next]) { fail("Nodo repetido en ruta"); break; } // Detección nodo repetido en la ruta.
            const double amount = ProblemParams::q[next][milk];
            if (amount <= eps) fail("Cliente sin produccion del tipo indicado");
            if (++visits[next][milk] != 1) fail("Recoleccion duplicada de cliente/tipo");
            if (s.z[next][milk] != base) fail("Asignacion z incompatible con base");
            load += amount;
            current = next;
        }
        if (!closed) fail("Ruta no retorna a su base");
        for (int i = 0; i < N; ++i)
            if (s.ruta[k][i] != -1 && !seen[i])
                fail("Arcos huerfanos fuera del circuito principal");
        if (load > ProblemParams::capacity(k) + eps)
            fail("Capacidad del vehiculo excedida");
        if (closed) {
            if (direct) {
                // La leche llega al depósito central.
                e.delivered[milk] += load;
            } else {
                // La leche queda almacenada en el centro de acopio.
                storage[base][milk] += load;
            }
        }
    }
    for (int i = 0; i < N; ++i) {
        for (int m = 0; m < M; ++m) {
            if (s.z[i][m] != -1 && visits[i][m] != 1)
                fail("Asignacion z sin recoleccion");
            if (storage[i][m] > ProblemParams::S[i][m] + eps)
                fail("Capacidad de centro excedida");
        }
    }
    for (int m = 0; m < M; ++m) {
        const double missing = std::max(0.0, ProblemParams::D[m] - e.delivered[m]);
        e.demandPenalty += GeneticParams::F * missing;
    }
    return e;
}
