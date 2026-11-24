#ifdef NDEBUG
#undef NDEBUG // Ejecutar todas las aserciones incluso en Release.
#endif
#include <cassert>
#include "algorithm.hpp"
#include "ae/routing.hpp"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <chrono>
#include <stdexcept>

namespace {
void numeric_fixture(const std::string& file) {
    const int N=7, M=3;
    MATRIZ<double> production(N, VECTOR<double>(M, 0.0));
    production[3][0]=4; production[4][0]=3;
    production[5][1]=6; production[6][2]=3;
    std::ofstream out(file);
    out << N << " " << M << " 5\n10 2 20\n7 6 3\n2 1 2\n";
    for (int n=0; n<N; ++n) {
        for (int m=0; m<M; ++m)
            out << ((n==1 || n==2) ? 15 : 0) << ' ';
        out << '\n';
    }
    for (int i=0; i<N; ++i) {
        for (int j=0; j<N; ++j) out << std::abs(i-j)*2 << ' ';
        out << '\n';
    }
    for (int i=0; i<N; ++i) {
        for (double amount : production[i]) out << amount << ' ';
        out << '\n';
    }
}
void structured_fixture(const std::string& file) {
    std::ofstream out(file);
    out << "set Nodos := 30 12 10 20;\n"
        << "set I := 30 20;\n"
        << "set C := 10;\n"
        << "set K := 1 2;\n"
        << "param MC := 1;\n"
        << "param MT := 2;\n"
        << "param qu :=\n12 0\n20 4 1\n30 3 2;\n"
        << "param P := 4 3 0;\n"
        << "param cap :=\n10 10 10 10;\n"
        << "param Q :=\n1 6 1\n2 7 2;\n"
        << "param c[*,*] : 30 12 10 20 :=\n"
        << "30 0 18 20 10\n"
        << "12 18 0 2 8\n"
        << "10 20 2 0 10\n"
        << "20 10 8 10 0;\n";
}
void check_population(const IslandEA& ea) {
    for (const auto& island : ea.getIslands())
        for (const auto& candidate : island.getPopulation()) {
            Evaluation e = evaluate_solution(candidate, true);
            if (!e.feasible || std::abs(candidate.costo-e.total()) > 1e-9) {
                for (const auto& v : e.violations) std::cerr << v << '\n';
                assert(false && "Poblacion inconsistente");
            }
        }
}
}

int main() {
    const std::string numeric = "test_numeric_instance.txt";
    const std::string structured = "test_structured_instance.txt";
    numeric_fixture(numeric);
    structured_fixture(structured);
    assert(read_instance(numeric) == 0);
    assert(ProblemParams::N==7 && ProblemParams::M==3 && ProblemParams::depot==0);
    const ProblemInstance before = ProblemParams::snapshot();
    {
        std::ofstream invalid("test_invalid_instance.txt");
        invalid << "7 3 5\n10 2 20\n";
    }
    assert(read_instance("test_invalid_instance.txt") == -1);
    assert(ProblemParams::snapshot().N == before.N);
    assert(ProblemParams::snapshot().q == before.q);

    GeneticParams::rng.seed(42);
    GeneticParams::A = 3; GeneticParams::B = 12; GeneticParams::C = 18;
    GeneticParams::D = 4; GeneticParams::E = 2;
    GeneticParams::G = 0.6; GeneticParams::F = 1000;
    GeneticParams::patience = 0;
    IslandEA ea;
    check_population(ea);
    const double start = ea.getGlobalBest().costo;
    ea.run();
    check_population(ea);
    const auto best = ea.getGlobalBest();
    assert(std::isfinite(best.costo));
    assert(best.costo <= start + 1e-9); // Elitismo intergeneracional.
    const Evaluation evaluated = evaluate_solution(best);
    assert(evaluated.feasible);
    assert(std::abs(evaluated.total() - best.costo) < 1e-9);
    for (int m=0; m<ProblemParams::M; ++m)
        assert(evaluated.delivered[m] >= ProblemParams::D[m] - 1e-9);

    // Ejecucion temporal: incluso con C=0 y paciencia activa.
    GeneticParams::C = 0;
    GeneticParams::patience = 1;
    IslandEA timedEA;
    const double initialTimedCost = timedEA.getGlobalBest().costo;
    std::stringstream zeroLog;
    timedEA.run(std::chrono::milliseconds(0), 1000, zeroLog);
    std::string header;
    std::getline(zeroLog, header);
    int generation;
    double cost, seconds;
    assert(zeroLog >> generation >> cost >> seconds);
    assert(generation == 0 && cost == initialTimedCost);
    assert(!(zeroLog >> generation >> cost >> seconds));
    std::stringstream timedLog;
    const auto timeStart = std::chrono::steady_clock::now();
    timedEA.run(std::chrono::milliseconds(20), 1000, timedLog);
    assert(std::chrono::steady_clock::now() - timeStart >= std::chrono::milliseconds(20));
    std::getline(timedLog, header);
    int lastGeneration = -1;
    double lastTime = -1;
    double lastCost = initialTimedCost;
    while (timedLog >> generation >> cost >> seconds) {
        assert(generation > lastGeneration && seconds >= lastTime);
        lastGeneration = generation;
        lastTime = seconds;
        lastCost = cost;
    }
    assert(lastGeneration > 0);
    assert(lastCost == timedEA.getGlobalBest().costo && lastCost <= initialTimedCost + 1e-9);
    check_population(timedEA);
    bool rejected = false;
    try { timedEA.run(std::chrono::seconds(-1)); }
    catch (const std::invalid_argument&) { rejected = true; }
    assert(rejected);
    timedEA.run(std::chrono::milliseconds(0));
    GeneticParams::C = 18;
    GeneticParams::patience = 0;

    auto invalid = best;
    invalid.y[1] = 2;
    assert(!evaluate_solution(invalid).feasible);
    invalid = best;
    invalid.b[0] = -1;
    if (best.w[0] != -1) assert(!evaluate_solution(invalid).feasible);
    invalid = best;
    invalid.z[3][0] = 123;
    assert(!evaluate_solution(invalid).feasible);
    invalid = best;
    invalid.ruta[0][0] = ProblemParams::N;
    assert(!evaluate_solution(invalid).feasible);

    routing::Route route;
    route.type = 0;
    route.base = 1;
    route.clients = {3,4};
    const double original = routing::route_distance(route);
    for (int pos=0; pos<=static_cast<int>(route.clients.size()); ++pos) {
        routing::Route inserted = route;
        inserted.clients.insert(inserted.clients.begin()+pos, 5);
        const double bruteForceDelta = routing::route_distance(inserted) - original;
        assert(std::abs(bruteForceDelta - routing::insertion_delta(route, 5, pos)) < 1e-9);
    }
    // Validar uso de capacidades individuales y rechazo de exceso.
    auto lowCapacity = ProblemParams::snapshot();
    for (int k=0; k<lowCapacity.K; ++k) lowCapacity.vehicleCapacity[k]=0.1;
    ProblemParams::apply(lowCapacity);
    assert(!evaluate_solution(best).feasible);
    ProblemParams::apply(before);
    auto blockedArc = ProblemParams::snapshot();
    blockedArc.maxR = 0.5; // Rutas con distancia por arco positiva superan el rango.
    ProblemParams::apply(blockedArc);
    assert(!evaluate_solution(best).feasible);
    ProblemParams::apply(before);
    routing::State centerState;
    centerState.activeCenters = {1};
    centerState.routes.resize(ProblemParams::K);
    centerState.routes[0] = {0, 1, {3}};
    const auto viaCenter = routing::build(centerState);
    assert(evaluate_solution(viaCenter).feasible);
    auto blockedCenter = ProblemParams::snapshot();
    for (int i = 0; i < blockedCenter.N; ++i)
        for (int m = 0; m < blockedCenter.M; ++m)
            blockedCenter.S[i][m] = 0.0;
    ProblemParams::apply(blockedCenter);
    assert(!evaluate_solution(viaCenter).feasible);
    ProblemParams::apply(before);

    GeneticParams::rng.seed(456);
    IslandEA reproducible1;
    reproducible1.run();
    const double firstCost = reproducible1.getGlobalBest().costo;
    GeneticParams::rng.seed(456);
    IslandEA reproducible2;
    reproducible2.run();
    assert(firstCost == reproducible2.getGlobalBest().costo);

    assert(read_instance(structured) == 0);
    assert(ProblemParams::nodeIds[0] == 12);
    assert(ProblemParams::depot == 0);
    assert(ProblemParams::N == 4);
    assert(ProblemParams::MCC.size()==1 && ProblemParams::nodeIds[ProblemParams::MCC[0]]==10);
    assert(ProblemParams::vehicleCapacity.size()==2);
    assert(ProblemParams::vehicleCapacity[0]==6 && ProblemParams::vehicleCapacity[1]==7);
    assert(ProblemParams::q[0][0]==0);
    GeneticParams::rng.seed(123);
    GeneticParams::A=2; GeneticParams::B=8; GeneticParams::C=12;
    IslandEA structuredEA;
    structuredEA.run();
    check_population(structuredEA);
    const auto collected = evaluate_solution(structuredEA.getGlobalBest());
    assert(collected.feasible && collected.demandPenalty < 1e-9);

    // Con un solo centro abierto, una mutacion puede mover la ruta entre ambas bases.
    routing::State switchBase;
    const int center = ProblemParams::MCC.front();
    const int producer = std::find(ProblemParams::nodeIds.begin(), ProblemParams::nodeIds.end(), 20)
        - ProblemParams::nodeIds.begin();
    switchBase.activeCenters = {center};
    switchBase.routes.resize(ProblemParams::K);
    switchBase.routes[0] = {0, center, {producer}};
    const auto centerParent = routing::build(switchBase);
    assert(evaluate_solution(centerParent).feasible);
    std::mt19937 mutationRng(123);
    const auto movedToDepot = genetic::mutate(centerParent, mutationRng);
    assert(movedToDepot && movedToDepot->b[0] == ProblemParams::depot);
    const auto movedToCenter = genetic::mutate(*movedToDepot, mutationRng);
    assert(movedToCenter && movedToCenter->b[0] == center);

    // El deposito funciona como base incluso si hay centros candidatos y maxP=0.
    auto noCenter = ProblemParams::snapshot();
    noCenter.maxP = 0;
    ProblemParams::apply(noCenter);
    GeneticParams::rng.seed(123);
    IslandEA directEA;
    directEA.run();
    check_population(directEA);
    const auto directSolution = directEA.getGlobalBest();
    const auto direct = evaluate_solution(directSolution);
    assert(direct.feasible && direct.demandPenalty == 0 && direct.transportCost == 52);
    const auto directState = routing::extract(directSolution);
    assert(directState.activeCenters.empty());
    const int depot = noCenter.depot;
    for (int k = 0; k < noCenter.K; ++k) {
        const auto& r = directState.routes[k];
        assert(r.base == depot && r.clients.size() == 1);
        const int farm = r.clients.front();
        assert(directSolution.ruta[k][depot] == farm && directSolution.ruta[k][farm] == depot);
        assert(directSolution.z[farm][r.type] == depot);
    }
    assert(routing::summarize(directState).storageUsed[depot] == VECTOR<double>(noCenter.M, 0.0));
    assert(routing::build(directState).ruta == directSolution.ruta);

    // Romper solo el arco de retorno deja la ida permitida y la ruta no factible.
    auto noReturn = noCenter;
    const int farm = directState.routes[0].clients.front();
    noReturn.maxR = 18;
    noReturn.d[farm][depot] = 19;
    ProblemParams::apply(noReturn);
    assert(!evaluate_solution(directSolution).feasible);
    routing::State emptyDirect = directState;
    for (auto& r : emptyDirect.routes) r.clients.clear();
    assert(!routing::can_insert(emptyDirect, routing::summarize(emptyDirect), 0, farm, 0));

    auto lowDirectCapacity = noCenter;
    lowDirectCapacity.vehicleCapacity[0] = 1;
    ProblemParams::apply(lowDirectCapacity);
    assert(!evaluate_solution(directSolution).feasible);

    ProblemParams::apply(noCenter);
    auto legacyDepot = directSolution;
    legacyDepot.y[depot] = 1;
    assert(evaluate_solution(legacyDepot).total() == direct.total());

    // Estrés con múltiples semillas, tipos y capacidades heterogéneas.
    ProblemInstance stress;
    stress.N=12; stress.M=3; stress.K=5; stress.maxP=2;
    stress.maxQ=10; stress.maxR=12; stress.depot=0;
    stress.MCC={1,2,3}; stress.D.assign(3, 0);
    stress.vehicleCapacity={7, 9, 5, 7, 10};
    stress.S.assign(stress.N, VECTOR<double>(stress.M, 0));
    stress.d.assign(stress.N, VECTOR<double>(stress.N, 0));
    stress.q.assign(stress.N, VECTOR<double>(stress.M, 0));
    for (int n=1; n<=3; ++n)
        for (int m=0; m<3; ++m) stress.S[n][m]=15;
    for (int i=0; i<stress.N; ++i)
        for (int j=0; j<stress.N; ++j)
            stress.d[i][j] = std::abs(i-j) + (i==j ? 0 : 1);
    for (int n=4; n<stress.N; ++n) {
        const int m=(n-4)%3;
        stress.q[n][m] = 1+(n%3);
        stress.D[m] += stress.q[n][m];
    }
    ProblemParams::apply(stress);
    GeneticParams::A=2; GeneticParams::B=10; GeneticParams::C=12;
    GeneticParams::G=1.0; GeneticParams::D=3; GeneticParams::E=2;
    for (unsigned seed=0; seed<20; ++seed) {
        GeneticParams::rng.seed(seed);
        IslandEA stressEA;
        stressEA.run();
        check_population(stressEA);
    }

    std::remove(numeric.c_str());
    std::remove(structured.c_str());
    std::remove("test_invalid_instance.txt");
    std::cout << "Todas las pruebas pasaron\n";
}
