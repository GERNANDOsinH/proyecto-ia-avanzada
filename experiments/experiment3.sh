#!/bin/bash

set -e

# Parámetros de ejecución
INSTANCIA="472-10.mccp"
ISLAS=4
POBLACION=({20..100..20})
GENERACIONES=1000
INTERVALO=10
MIGRANTES=2
MUTACION=0.1
PATIENCE=30
LOG_EVERY=50

# Conjunto de semillas
SEMILLAS=({1..50})

mkdir -p resultados/experiment-poblation

# Ejecutar algoritmo
for seed in "${SEMILLAS[@]}"; do
    for poblation in "${POBLACION[@]}"; do
        OUTPUT="resultados_472-10-${seed}-${poblation}"

        echo "Ejecutando semilla: $seed"

        ./main "$INSTANCIA" "$OUTPUT" \
            "$seed" \
            "$ISLAS" \
            "$poblation" \
            "$GENERACIONES" \
            "$INTERVALO" \
            "$MIGRANTES" \
            "$MUTACION" \
            "$PATIENCE" \
            "$LOG_EVERY"
        mv "resultados/${OUTPUT}.csv" "resultados/experiment-poblation/"
    done
done

echo "Experimento 3 finalizado"