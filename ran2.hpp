#ifndef RAN2_HPP
#define RAN2_HPP

#include <cstdint>

// Estado interno del generador ran2.
// ran2 (Numerical Recipes) combina dos generadores congruenciales lineales
// (L'Ecuyer) con barajado Bays-Durham y salvaguardas adicionales.
// Periodo > 2e18 y valores uniformes en (0, 1).
// El estado consta de 35 enteros de 64 bits: 280 bytes por hilo.
struct Ran2Estado {
    int64_t idum;     // Estado del primer generador / semilla actual
    int64_t idum2;    // Estado del segundo generador
    int64_t iy;       // Valor de salida previo para el barajado
    int64_t iv[32];   // Tabla de barajado Bays-Durham (NTAB = 32)
};

// Inicializa el estado con una semilla dada. Se usa su valor absoluto; para 0,
// se usa 1. idum2 recibe la misma semilla normalizada, como en ran2 clásico.
void ran2_inicializar(Ran2Estado *estado, int64_t semilla);

// Genera el siguiente número pseudoaleatorio uniforme en (0, 1).
// La función es reentrante: solo modifica el estado apuntado por "estado",
// sin usar variables estáticas ni globales mutables.
double ran2_siguiente(Ran2Estado *estado);

#endif // RAN2_HPP
