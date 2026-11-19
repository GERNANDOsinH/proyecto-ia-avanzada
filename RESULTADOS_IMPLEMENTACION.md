# Estado del plan de acción

## Matriz de cambios (basada en los archivos originales)

| # | Área/funcción original | Estado | Implementación |
|---|---|---|---|
| 1 | `read_instance` | Completado | `src/instance_parser.cpp`: dos parsers y selector de formato; depósito normalizado |
| 2 | `EvalFuntion` | Completado para las restricciones conocidas | `src/evaluation.cpp`: costo desglosado y factibilidad |
| 3 | `mutar` | Completado | `src/genetic_operators.cpp`: mutaciones semánticas con validación |
| 4 | `generar_solucion_GRASP` | Completado | `src/grasp.cpp`: RCL, capacidades y bases válidas |
| 5 | `cruzar` | Completado | `src/genetic_operators.cpp`: destrucción y reparación |
| 6 | `evaluar_insercion` | Completado | `src/routing.cpp`: cálculo del delta sin clonar el recorrido |
| 7 | `costo_y_factibilidad` | Completado | `src/routing.cpp` + `src/evaluation.cpp`: inserción incremental y validación final |
| 8 | `extraer_rutas` | Completado | `src/routing.cpp`: base explícita `b[k]`, recorrido lineal |
| 9 | `evaluar_poblacion` | Completado | `src/island.cpp`: evalúa al construir/modificar y ordena caché de costos |
| 10 | `importar` / `exportar` | Completado | `src/island.cpp`: evita duplicados e importación innecesaria |
| 11 | `getBest` / `getGlobalBest` | Completado | Retorno de referencia en isla y una copia en resultado global |
| 12 | `IslandEA::run` | Completado | `src/island_ea.cpp`: un único motor `run_impl` |
| 13 | `ejecutar_generacion` | Completado | OpenMP opcional con generadores por isla |
| 14 | `InstanceParserHelpers` | Completado | Parser temporal validado; datos globales publicados tras validar |

## Verificaciones realizadas

- Compilación C++17 en GCC 14.2 (Debug y Release).
- Pruebas unitarias y de integración con OpenMP desactivado: **aprobadas**.
- Las mismas pruebas con OpenMP activo y `OMP_NUM_THREADS=4`: **aprobadas**.
- Pruebas con AddressSanitizer + UndefinedBehaviorSanitizer: **aprobadas**.
- Prueba de estrés: 20 semillas, migraciones, mutaciones en todos los individuos no elitistas, capacidades de vehículos distintas: **aprobada**.
- Demo numérico (semilla 42): costo 36, transporte 36, demanda faltante 0, solución factible.
- Demo estructurado (semilla 42): costo 60, transporte 60, demanda faltante 0, solución factible.
- Microbenchmark de 100.000 inserciones (ruta de 128 clientes) en un entorno local: aprox. **40× de aceleración del cálculo de inserción**, no del algoritmo completo. Medición variable por máquina y compilador.

## Decisiones explícitas

- Sin una formulación de flujo, `solution::f` se conserva, pero no se calcula.
- `MT` y las clases de vehículo no se usan para introducir restricciones nuevas que no estén especificadas en el código fuente.
- Se conservan los nombres de interfaces públicas, aunque los objetos `solution` construidos manualmente deben proporcionar `b[k]` y ahora se enlaza una biblioteca compilada.
- Una ruta estructuralmente inválida tiene costo infinito. La demanda faltante es penalizable mediante el peso `F`.
- Las pruebas y los ejemplos utilizan **instancias sintéticas**. No se atribuye ninguna mejora de calidad o tiempo global respecto del algoritmo antiguo porque el código original no compila como está y faltan instancias reales de referencia.

## Pendiente para validación científica

1. Determinar las restricciones del flujo `f` y la relevancia de `MT` y de los tipos de vehículo según el modelo matemático real.
2. Ejecutar sobre las instancias de investigación y reportar calidad, desviación, tiempos, memoria y consistencia entre semillas.
3. Establecer una línea base reparada del algoritmo original antes de publicar speedups de ejecución end-to-end.
