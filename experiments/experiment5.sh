#!/bin/bash

set -e

# Parámetros de ejecución
INSTANCIA="instances/472-12.mccp"
ISLAS=4
POBLACION=20
GENERACIONES=1000
INTERVALO=({10..100..10})
MIGRANTES=2
MUTACION=0.1
PATIENCE=30
PENALIZACION=1000
LOG_EVERY=50
TIME=10

# Conjunto de semillas
SEMILLAS=({1..25})

mkdir -p resultados/experiment-interval

# Ejecutar algoritmo
for interval in "${INTERVALO[@]}"; do
    mkdir -p resultados/experiment-interval/$interval-interval
    for seed in "${SEMILLAS[@]}"; do
        OUTPUT="resultados_472-12-${seed}-${interval}"

        echo "Ejecutando semilla: $seed"

        ./build/algorithm "$INSTANCIA" "$OUTPUT" \
            "$seed" \
            "$ISLAS" \
            "$POBLACION" \
            "$GENERACIONES" \
            "$interval" \
            "$MIGRANTES" \
            "$PENALIZACION" \
            "$MUTACION" \
            "$PATIENCE" \
            "$LOG_EVERY" \
            "$TIME"
        mv "resultados/${OUTPUT}.csv" "resultados/experiment-interval/$interval-interval/"
    done
done

echo "Experimento 5 finalizado"