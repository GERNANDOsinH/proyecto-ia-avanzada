#!/bin/bash

set -e

# Parámetros de ejecución
INSTANCIA="instances/472-12.mccp"
ISLAS=4
POBLACION=20
GENERACIONES=1000
INTERVALO=10
MIGRANTES=2
MUTACION=0.1
PATIENCE=30
LOG_EVERY=50
TIME=10

# Conjunto de semillas
SEMILLAS=({1..50})

mkdir -p resultados/experiment-execution

# Ejecutar algoritmo
for seed in "${SEMILLAS[@]}"; do

    OUTPUT="resultados_472-12-${seed}"

    echo "Ejecutando semilla: $seed"

    ./build/algorithm "$INSTANCIA" "$OUTPUT" \
        "$seed" \
        "$ISLAS" \
        "$POBLACION" \
        "$GENERACIONES" \
        "$INTERVALO" \
        "$MIGRANTES" \
        "$MUTACION" \
        "$PATIENCE" \
        "$LOG_EVERY" \
        "$TIME"

    mv "resultados/${OUTPUT}.csv" "resultados/experiment-execution/"

done

echo "Experimento 1 finalizado"