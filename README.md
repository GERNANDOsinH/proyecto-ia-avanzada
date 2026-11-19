# Algoritmo evolutivo por islas para recolección de leche (C++17)

## Compilación

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

```bash
./build/ae_demo
```