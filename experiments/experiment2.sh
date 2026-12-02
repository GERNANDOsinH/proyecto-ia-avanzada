#!/bin/bash

set -e

# Parámetros de ejecución
INSTANCIA="instances/472-12.mccp"
ISLAS=({4..16..4})
POBLACION=20
GENERACIONES=1000
INTERVALO=10
MIGRANTES=2
PENALIZACION=1000
MUTACION=0.1
PATIENCE=30
LOG_EVERY=50
TIME=10

# Conjunto de semillas
SEMILLAS=({1..25})

mkdir -p resultados/experiment-islands

# Ejecutar algoritmo
for island in "${ISLAS[@]}"; do
    mkdir -p resultados/experiment-islands/$island-islands
    for seed in "${SEMILLAS[@]}"; do
        OUTPUT="resultados_472-12-${seed}-${island}"

        echo "Ejecutando con n° Islas: $island"

        ./build/algorithm "$INSTANCIA" "$OUTPUT" \
            "$seed" \
            "$island" \
            "$POBLACION" \
            "$GENERACIONES" \
            "$INTERVALO" \
            "$MIGRANTES" \
            "$PENALIZACION" \
            "$MUTACION" \
            "$PATIENCE" \
            "$LOG_EVERY" \
            "$TIME"
        mv "resultados/${OUTPUT}.csv" "resultados/experiment-islands/$island-islands"
    done
done

echo "Experimento 2 finalizado"