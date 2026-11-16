#include <iostream>
#include "algorithm.hpp"
#include "utils.hpp"

using namespace std;

int main() {
    string path;

    cout << "Ingrese la ruta de la instancia: ";
    if (!(cin >> path))
        return 1;

    if (read_instance(path) != 0)
        return 1;

    cout << "Ingrese el tamaño de la población: ";
    if (!(cin >> GeneticParams::B) || GeneticParams::B <= 0) {
        cerr << "El tamaño de la población debe ser mayor que cero." << endl;
        return 1;
    }

    cout << "Ingrese el número máximo de generaciones: ";
    if (!(cin >> GeneticParams::C) || GeneticParams::C < 0) {
        cerr << "El número de generaciones no puede ser negativo." << endl;
        return 1;
    }

    cout << "Ingrese la penalización por no satisfacer la demanda: ";
    if (!(cin >> GeneticParams::F))
        return 1;

    cout << "Ingrese la probabilidad de mutación: ";
    if (!(cin >> GeneticParams::G) || GeneticParams::G < 0.0 || GeneticParams::G > 1.0) {
        cerr << "La probabilidad de mutación debe estar entre 0 y 1." << endl;
        return 1;
    }

    Island algoritmo;
    algoritmo.init_grasp(GeneticParams::B);
    for (int generacion = 0; generacion < GeneticParams::C; ++generacion)
        algoritmo.iteration();

    cout << "Mejor costo encontrado: " << algoritmo.getBest().costo << endl;
}