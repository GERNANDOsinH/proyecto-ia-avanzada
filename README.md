# Algoritmo evolutivo por islas para recolección de leche (C++17)

## Compilación

Para configurar y compilar el proyecto, ejecutar los siguientes comandos desde el directorio raíz:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=<BUILD_TYPE>
cmake --build build -j$(nproc)
```

Donde `<BUILD_TYPE>` corresponde a uno de los siguientes valores:

| Valor | Descripción |
|---|---|
| `Debug` | Compilación sin optimizaciones y con información de depuración. |
| `Release` | Compilación con optimizaciones de rendimiento (`-O3`). |
| `RelWithDebInfo` | Compilación con optimizaciones (`-O2`) e información de depuración. |
| `MinSizeRel` | Compilación optimizada para reducir el tamaño del ejecutable (`-Os`). |

## Limpiar archivos de compilación

Una vez compilado el código se generara una carpeta build, para limpiarlo debe ingresar el siguiente comando por terminal:

```bash
cmake -E remove_directory build
```

## Ejecución con límite de tiempo

Desde C++: `algoritmo.run(std::chrono::seconds(60));` o
`algoritmo.run(std::chrono::seconds(60), logEvery, capturas);` para registrar convergencia.
También se admiten milisegundos y duraciones fraccionarias.

Desde terminal, se puede añadir un último argumento opcional (segundos):

```bash
./build/algorithm instancia output A B C D E F G patience logEvery [segundos]
```

Ejemplo de ejecución por 60 segundos:

```bash
./build/algorithm instances/472-12.mccp resultado_tiempo 4 20 1000 10 2 1000 0.1 30 50 60
```

El modo temporal ignora los criterios de parada `C` y `patience`, pero
mantiene la migración, el elitismo y el registro por generaciones. El tiempo
se mide desde `run`, después de la inicialización GRASP y antes de escribir el
CSV. Se completa la generación en curso al alcanzar el límite, por lo que
el tiempo efectivo puede exceder el solicitado. Un tiempo de cero registra
solo la población inicial. Sin el argumento opcional, la ejecución conserva
los criterios de parada originales.
