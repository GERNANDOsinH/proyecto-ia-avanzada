#!/bin/bash

set -e

# Parámetros de ejecución
INSTANCIA="instances/472-12.mccp"
ISLAS=4
POBLACION=20
GENERACIONES=1000
INTERVALO=10
MIGRANTES=2
MUTACION=(0.1 0.2 0.3 0.4 0.5)
PATIENCE=30
LOG_EVERY=50
PENALIZACION=1000
TIME=10

# Conjunto de semillas
SEMILLAS=({1..25})

mkdir -p resultados/experiment-mutate

# Ejecutar algoritmo
for mutate in "${MUTACION[@]}"; do
    mkdir -p resultados/experiment-mutate/$mutate-mutation
    for seed in "${SEMILLAS[@]}"; do
        OUTPUT="resultados_472-12-${seed}-${mutate}"

        echo "Ejecutando semilla: $seed"

        ./build/algorithm "$INSTANCIA" "$OUTPUT" \
            "$seed" \
            "$ISLAS" \
            "$POBLACION" \
            "$GENERACIONES" \
            "$INTERVALO" \
            "$MIGRANTES" \
            "$PENALIZACION" \
            "$mutate" \
            "$PATIENCE" \
            "$LOG_EVERY" \
            "$TIME"
        mv "resultados/${OUTPUT}.csv" "resultados/experiment-mutate/$mutate-mutation/"
    done
done

echo "Experimento 4 finalizado"