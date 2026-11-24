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