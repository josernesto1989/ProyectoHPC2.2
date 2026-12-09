#include "ran2.hpp"

// Implementación reentrante del generador ran2 (Numerical Recipes).
// Modificación principal respecto a la versión clásica: todo el estado
// (idum, idum2, iy, iv) vive en Ran2Estado, eliminando variables estáticas.
// Esto permite que cada hilo de OpenMP tenga su propio estado independiente.

namespace {
constexpr int64_t IM1 = 2147483563;                  // Módulo del generador 1
constexpr int64_t IM2 = 2147483399;                  // Módulo del generador 2
constexpr double AM = 1.0 / static_cast<double>(IM1);
constexpr int64_t IMM1 = IM1 - 1;
constexpr int64_t IA1 = 40014;
constexpr int64_t IA2 = 40692;
constexpr int64_t IQ1 = 53668;
constexpr int64_t IQ2 = 52774;
constexpr int64_t IR1 = 12211;
constexpr int64_t IR2 = 3791;
constexpr int NTAB = 32;
constexpr int64_t NDIV = 1 + IMM1 / NTAB;
constexpr double EPS = 1.2e-7;                       // Evita retorno 0.0
constexpr double RNMX = 1.0 - EPS;                   // Evita retorno 1.0
}

void ran2_inicializar(Ran2Estado *estado, int64_t semilla) {
    if (semilla == 0) {
        semilla = 1;
    } else if (semilla < 0) {
        semilla = -semilla;
    }

    estado->idum = semilla;
    estado->idum2 = semilla;
    estado->iy = 0;

    // Carga inicial de la tabla de barajado, realizando 8 calentamientos.
    for (int j = NTAB + 7; j >= 0; --j) {
        int64_t k = estado->idum / IQ1;
        estado->idum = IA1 * (estado->idum - k * IQ1) - k * IR1;
        if (estado->idum < 0) {
            estado->idum += IM1;
        }
        if (j < NTAB) {
            estado->iv[j] = estado->idum;
        }
    }
    estado->iy = estado->iv[0];
}

double ran2_siguiente(Ran2Estado *estado) {
    // Generador congruencial lineal 1 (Schrage).
    int64_t k = estado->idum / IQ1;
    estado->idum = IA1 * (estado->idum - k * IQ1) - k * IR1;
    if (estado->idum < 0) {
        estado->idum += IM1;
    }

    // Generador congruencial lineal 2 (Schrage).
    k = estado->idum2 / IQ2;
    estado->idum2 = IA2 * (estado->idum2 - k * IQ2) - k * IR2;
    if (estado->idum2 < 0) {
        estado->idum2 += IM2;
    }

    // Barajado Bays-Durham: usa iy previo para seleccionar posición en iv.
    int j = static_cast<int>(estado->iy / NDIV);
    estado->iy = estado->iv[j] - estado->idum2;
    estado->iv[j] = estado->idum;
    if (estado->iy < 1) {
        estado->iy += IMM1;
    }

    // ran2 clásico almacena el resultado intermedio en float.
    float temp = static_cast<float>(AM * static_cast<double>(estado->iy));
    if (temp > RNMX) {
        return static_cast<float>(RNMX);
    }
    return temp;
}
