# Proyecto 2.2: Cálculo de π con Monte Carlo y ran2 reentrante (OpenMP)

## Descripción

Este proyecto estima el valor de π mediante el método de Monte Carlo en C++. Incluye una versión paralela con OpenMP, que utiliza el generador **ran2** reentrante, y una versión secuencial que utiliza `rand()`.

El método genera puntos aleatorios `(x, y)` en el cuadrado unitario `[0,1] x [0,1]` y cuenta cuántos caen dentro del cuarto de círculo unitario `x^2 + y^2 <= 1`. La estimación se obtiene con:

```text
π ≈ 4 * (puntos_dentro / N)
```

## Problema con `rand()` en OpenMP

`rand()` no es reentrante: depende de estado interno compartido/global en la biblioteca C estándar. Si varios hilos lo llaman dentro de una región paralela, pueden aparecer condiciones de carrera, resultados no reproducibles o comportamiento indefinido. Por ello, este proyecto reemplaza `rand()` por una implementación de `ran2` con estado explícito por hilo.

## Algoritmo ran2

La implementación sigue el algoritmo estándar **ran2** (Numerical Recipes):

- Combinación de dos generadores congruenciales lineales (método de L'Ecuyer).
- Barajado Bays-Durham para mejorar la calidad estadística.
- El límite superior `RNMX` evita devolver exactamente `1.0`; como en la
  versión clásica, no se fuerza un límite inferior adicional.
- Periodo muy largo: `> 2 x 10^18`.
- Valores uniformes en `(0, 1)`.

## Modificaciones para reentrancia

La versión clásica de ran2 conserva estado en variables estáticas. Para usarla con OpenMP se aplicaron estas modificaciones:

1. **Estado encapsulado**: se define `Ran2Estado` con los campos `idum`, `idum2`, `iy` e `iv[32]`.
2. **Sin estado global mutable**: no hay variables estáticas ni globales compartidas por el generador.
3. **API reentrante**: `ran2_inicializar(Ran2Estado*, semilla)` y `ran2_siguiente(Ran2Estado*)` operan únicamente sobre el estado recibido. `idum2` se inicializa con la semilla normalizada y el resultado conserva la precisión `float` de la rutina original.
4. **Un estado por hilo**: en `montecarlo_pi.cpp` se crea un `std::vector<Ran2Estado>` con un estado por hilo y cada hilo usa `omp_get_thread_num()` para acceder al suyo.
5. **Semillado determinista por hilo**: cada hilo recibe una semilla derivada de la semilla base, evitando compartir estado y manteniendo reproducibilidad para la misma configuración.

El estado interno consta de 35 enteros de 64 bits, es decir, **280 bytes por hilo**. Esto es adecuado para CPU, aunque relativamente pesado para GPU.

## Estructura del proyecto

```text
proyecto_2.2/
├── CMakeLists.txt      # Configuración de compilación con CMake
├── ran2.hpp            # Definición de Ran2Estado y API del generador
├── ran2.cpp            # Implementación reentrante de ran2
├── montecarlo_pi.cpp   # Cálculo de π con Monte Carlo y OpenMP
├── montecarlo_pi_no_concurrente.cpp # Cálculo secuencial de π con rand()
└── README.md           # Documentación del proyecto
```

## Requisitos

- CMake >= 3.16
- Compilador C++ con soporte C++17
- Soporte OpenMP
  - Linux: `g++` con `-fopenmp`
  - macOS: Apple clang + `libomp` (Homebrew)

## Compilación con CMake

### Linux

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
```

### macOS (Apple clang + libomp)

Instalar libomp si es necesario:

```bash
brew install libomp
```

Configurar y compilar:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target montecarlo_pi -j
```

El `CMakeLists.txt` intenta detectar automáticamente `brew --prefix libomp` y agregarlo a `CMAKE_PREFIX_PATH`.

### Compilar la versión secuencial

En Linux o macOS, configura el proyecto y compila el target `montecarlo_pi_no_concurrente`:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target montecarlo_pi_no_concurrente -j
```

La versión secuencial no usa OpenMP ni `ran2`; usa `rand()` y acepta los mismos argumentos opcionales de cantidad de muestras y semilla.

## Ejecución

Formato:

```bash
./build/montecarlo_pi [N] [semilla_base]
```

Argumentos:

- `N`: número total de muestras. Por defecto: `100000000`.
- `semilla_base`: semilla base para ran2. Por defecto: `-123456789`.

Ejemplo con 4 hilos:

```bash
export OMP_NUM_THREADS=4
./build/montecarlo_pi 100000000 -123456789
```

Ejemplo de escalamiento:

```bash
for h in 1 2 4 8; do
  echo "== OMP_NUM_THREADS=$h =="
  OMP_NUM_THREADS=$h ./build/montecarlo_pi 100000000 -123456789
done
```

## Salida del programa

El programa imprime:

- `Hilos`: número de hilos OpenMP usados.
- `Muestras`: número total de puntos generados.
- `Semilla base`: semilla usada para derivar las semillas por hilo.
- `Pi estimado`: estimación de π.
- `Error absoluto`: `|pi_estimado - pi_real|`, con `pi_real = acos(-1.0)`.
- `Tiempo (s)`: tiempo medido con `omp_get_wtime()`.
- `Muestras/s`: rendimiento aproximado.

## Verificación rápida

Una ejecución pequeña de prueba:

```bash
OMP_NUM_THREADS=2 ./build/montecarlo_pi 1000000 -123456789
```

La estimación debe aproximarse a `3.14159`; el error disminuye al aumentar `N`.

Para ejecutar la versión secuencial:

```bash
./build/montecarlo_pi_no_concurrente 1000000 -123456789
```

## Notas

- Para la misma combinación de `N`, semilla base y número de hilos, el resultado es determinista por el esquema de semillado por hilo.
- `ran2` es más costoso que `rand()`, pero proporciona mejor calidad estadística y un diseño seguro para paralelismo con OpenMP.
- El objetivo del proyecto es mostrar el cálculo de π con Monte Carlo usando un generador ran2 adaptado a un contexto multihilo.
