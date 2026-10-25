#include <iostream>
#include "algorithm.hpp"
#include "utils.hpp"

using namespace std;

int main() {
    string path;

    cout << "Ingrese la ruta de la instancia: ";
    cin >> path;

    if (read_instance(path)) 
        return 1;

    cout << "Ingrese el número de Islas: ";
    cin >> GeneticParams::A;
    cout << "Ingrese el tamaño de población de las islas: ";
    cin >> GeneticParams::B;
    cout << "Ingrese el número de iteraciones máxima: ";
    cin >> GeneticParams::C;
    cout << "Ingrese el intervalo entre migraciones: ";
    cin >> GeneticParams::D;
    cout << "Ingrese el número de individuos que migraran: ";
    cin >> GeneticParams::E;
    cout << "Ingrese la penalización por no satisfacer la demanda: ";
    cin >> GeneticParams::F;
    cout << "Ingrese la probabilidad de mutación: ";
    cin >> GeneticParams::G;

    IslandEA algoritmo;
    algoritmo.run();
}