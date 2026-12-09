#include <chrono>
#include <cmath>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>

static void mostrar_uso(const char *programa) {
    std::cerr << "Uso: " << programa << " [N] [semilla]\n"
              << "  N       Número de muestras (default: 100000000)\n"
              << "  semilla Semilla para rand() (default: -123456789)\n";
}

int main(int argc, char *argv[]) {
    long long N = 100000000LL;
    int64_t semilla_base = -123456789;

    if (argc > 1) {
        char *fin = nullptr;
        errno = 0;
        N = std::strtoll(argv[1], &fin, 10);
        if (errno == ERANGE || fin == argv[1] || *fin != '\0' || N <= 0) {
            mostrar_uso(argv[0]);
            return 1;
        }
    }
    if (argc > 2) {
        char *fin = nullptr;
        errno = 0;
        semilla_base = std::strtoll(argv[2], &fin, 10);
        if (errno == ERANGE || fin == argv[2] || *fin != '\0') {
            mostrar_uso(argv[0]);
            return 1;
        }
    }
    if (argc > 3) {
        mostrar_uso(argv[0]);
        return 1;
    }

    std::srand(static_cast<unsigned int>(semilla_base));

    long long dentro = 0;
    const auto inicio = std::chrono::steady_clock::now();

    for (long long i = 0; i < N; ++i) {
        const double x = static_cast<double>(std::rand()) / RAND_MAX;
        const double y = static_cast<double>(std::rand()) / RAND_MAX;
        if (x * x + y * y <= 1.0) {
            ++dentro;
        }
    }

    const auto fin = std::chrono::steady_clock::now();
    const double tiempo = std::chrono::duration<double>(fin - inicio).count();
    const double pi_estimado =
        4.0 * static_cast<double>(dentro) / static_cast<double>(N);
    const double pi_real = std::acos(-1.0);
    const double error = std::abs(pi_estimado - pi_real);
    const double muestras_por_segundo = static_cast<double>(N) / tiempo;

    std::cout << std::fixed << std::setprecision(10);
    std::cout << "Modo: secuencial (sin hilos)\n";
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
