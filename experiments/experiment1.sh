#!/bin/bash

set -e

# Instancias
INSTANCIAS=(
    "instances/472-0.mccp"
    "instances/472-1.mccp"
    "instances/472-3.mccp"
    "instances/472-4.mccp"
    "instances/LRRP-23A1.mccp"
)

# Parámetros de ejecución
ISLAS=4
POBLACION=20
GENERACIONES=1000
INTERVALO=10
MIGRANTES=2
PENALIZACION=1000
MUTACION=0.1
PATIENCE=30
LOG_EVERY=10
TIME=5

# Conjunto de semillas
SEMILLAS=({1..25})

# Directorio base
DIRECTORIO="resultados/experiment-execution"

# Recorrer instancias
for INSTANCIA in "${INSTANCIAS[@]}"; do

    NOMBRE=$(basename "$INSTANCIA" .mccp)
    DESTINO="$DIRECTORIO/$NOMBRE"

    mkdir -p "$DESTINO"

    echo "Ejecutando instancia: $NOMBRE"

    # Recorrer semillas
    for seed in "${SEMILLAS[@]}"; do

        OUTPUT="resultados_${NOMBRE}-${seed}"

        echo "Instancia: $NOMBRE | Semilla: $seed"

        ./build/algorithm "$INSTANCIA" "$OUTPUT" \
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

        mv "resultados/${OUTPUT}.csv" "$DESTINO/"

    done

    echo "Instancia $NOMBRE finalizada"

done

echo "Experimento 1 finalizado"