# Proyecto IA Avanzada

**Instancias usadas**: https://github.com/elimail/Milk-Collection-Centers-Instances

El programa ejecuta un algoritmo evolutivo de islas con migración en anillo. Las generaciones de las islas se procesan en paralelo con OpenMP. Compílalo con C++17 y soporte OpenMP:

```sh
g++ -std=c++17 -fopenmp src/main.cpp -o algoritmo
./algoritmo
```

OpenMP usa los núcleos disponibles por defecto; puedes limitar el número de hilos con la variable de entorno `OMP_NUM_THREADS`.

Al iniciar, ingresa la ruta de la instancia, el número de islas, el tamaño de población, las generaciones, cada cuántas generaciones registrar la convergencia, el intervalo y la cantidad de individuos que migran, además de los parámetros del algoritmo. Un intervalo de migración igual a `0` desactiva la migración.

El programa guarda `convergencia.txt` en el directorio de ejecución, con una fila inicial y una fila cada `step` generaciones (incluida la última, aunque no coincida con el intervalo). Las columnas son generación, mejor costo global y tiempo transcurrido en segundos.