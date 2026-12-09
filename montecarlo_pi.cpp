#include "ran2.hpp"

#include <omp.h>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <vector>

// Calcula una semilla determinista por hilo.
// ran2_inicializar normaliza la semilla (0 o positiva se vuelve negativa),
// por lo que aquí solo garantizamos variación entre hilos.
static int64_t semilla_para_hilo(int64_t semilla_base, int hilo) {
    int64_t semilla = semilla_base - static_cast<int64_t>(hilo) * 104729LL;
    if (semilla == 0) {
        semilla = -1 - hilo;
    }
    return semilla;
}

static void mostrar_uso(const char *programa) {
    std::cerr << "Uso: " << programa << " [N] [semilla_base]\n"
              << "  N            Número de muestras (default: 100000000)\n"
              << "  semilla_base Semilla base para ran2 (default: -123456789)\n";
}

int main(int argc, char *argv[]) {
    // Parámetros por defecto.
    long long N = 100000000000LL;
    int64_t semilla_base = -123456789;

    if (argc > 1) {
        char *fin = nullptr;
        N = std::strtoll(argv[1], &fin, 10);
        if (fin == argv[1] || N <= 0) {
            mostrar_uso(argv[0]);
            return 1;
        }
    }
    if (argc > 2) {
        char *fin = nullptr;
        semilla_base = std::strtoll(argv[2], &fin, 10);
        if (fin == argv[2]) {
            mostrar_uso(argv[0]);
            return 1;
        }
    }
    if (argc > 3) {
        mostrar_uso(argv[0]);
        return 1;
    }

    // Se crea un estado ran2 independiente por hilo.
    // Esto evita condiciones de carrera: a diferencia de rand(), ran2_siguiente
    // no usa estado global/estático, solo el estado recibido por puntero.
    int max_hilos = omp_get_max_threads();
    std::vector<Ran2Estado> estados(static_cast<size_t>(max_hilos));
    for (int t = 0; t < max_hilos; ++t) {
        ran2_inicializar(&estados[static_cast<size_t>(t)],
                         semilla_para_hilo(semilla_base, t));
    }

    long long dentro = 0;
    double t0 = omp_get_wtime();

    #pragma omp parallel reduction(+:dentro)
    {
        int tid = omp_get_thread_num();
        Ran2Estado *estado = &estados[static_cast<size_t>(tid)];

        // Cada hilo genera sus propios puntos (x, y) con su estado ran2.
        #pragma omp for
        for (long long i = 0; i < N; ++i) {
            double x = ran2_siguiente(estado);
            double y = ran2_siguiente(estado);
            if (x * x + y * y <= 1.0) {
                ++dentro;
            }
        }
    }

    double t1 = omp_get_wtime();
    double tiempo = t1 - t0;
    double pi_estimado = 4.0 * static_cast<double>(dentro) / static_cast<double>(N);
    const double pi_real = std::acos(-1.0);
    double error = std::abs(pi_estimado - pi_real);
    double muestras_por_segundo = static_cast<double>(N) / tiempo;
    int hilos_usados = omp_get_max_threads();
    #pragma omp parallel
    {
        #pragma omp master
        hilos_usados = omp_get_num_threads();
    }

    std::cout << std::fixed << std::setprecision(10);
    std::cout << "Hilos: " << hilos_usados << "\n";
    std::cout << "Muestras: " << N << "\n";
    std::cout << "Semilla base: " << semilla_base << "\n";
    std::cout << "Pi estimado: " << pi_estimado << "\n";
    std::cout << "Error absoluto: " << error << "\n";
    std::cout << std::setprecision(6);
    std::cout << "Tiempo (s): " << tiempo << "\n";
    std::cout << std::setprecision(2);
    std::cout << "Muestras/s: " << muestras_por_segundo << "\n";

    return 0;
}
