#!/bin/bash

set -e

# Parámetros de ejecución, valores por defecto.
ISLAS=4
POBLACION=20
GENERACION=1000
INTERVALO=10
MIGRANTES=2
PATIENCE=30
LOG_EVERY=10
PENALIZACION=1000
TIME=10

# Conjunto de instancias.
INSTANCIAS=("instances/472-0.mccp" "instances/472-1.mccp" "instances/472-3.mccp" "instances/472-4.mccp" "instances/LRRP-23A1.mccp")

# Conjunto de semillas
SEMILLAS=({1..5})

mkdir -p resultados/comparative-experiment

for instancia in "${INSTANCIAS[@]}"; do
    for seed in "${SEMILLAS[@]}"; do
        OUTPUT="resultados_${instancia}_${seed}"
        ./build/algorithm "$instancia" "$OUTPUT" \
            "$seed" \
            "$ISLAS" \
            "$POBLACION" \
            "$GENERACIONES" \
            "$INTERVALO" \
            "$MIGRANTES" \
            "$PENALIZACION" \
            "$MUTACION" \
            "$PATIENCE" \
            "$LOG_EVERY" \
            "$TIME"
        mv "resultados/${OUTPUT}.csv" "resultados/comparative-experiment/"
        
        done

    done

echo "Experimento finalizado"