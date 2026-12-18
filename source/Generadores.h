#ifndef _GENERADORES_H_
#define _GENERADORES_H_

#include "GrafoDirigido.h"

// Generador pseudoaleatorio determinista (xorshift64).
// Garantiza que se generen exactamente los mismos grafos en cualquier sistema operativo
// y compilador sin necesidad de bibliotecas adicionales.
class GeneradorAleatorio {
private:
    unsigned long long estado;

public:
    explicit GeneradorAleatorio(unsigned long long semilla = 42ULL);

    unsigned long long siguiente();
    int enteroEnRango(int limite);
};

// Familia 1 (Experimento A): genera un GDA de k vértices con grado de salida medio fijado.
// Garantiza aciclicidad orientando todas las aristas según una permutación aleatoria.
GrafoDirigido generarGDA(int k, int gradoSalidaMedio, unsigned long long semilla);

// Familia 2 (Experimento B2): genera un digrafo de n vértices con EXACTAMENTE k CFC.
// Cada bloque con |C_i| >= 2 contiene un ciclo dirigido completo (más aristas internas),
// y entre bloques distintos solo hay aristas crecientes C_i -> C_j (i < j).
GrafoDirigido generarDigrafoConCFC(int n,
                                   int k,
                                   int aristasExtraPorNodo,
                                   int gradoSalidaEntreCFC,
                                   unsigned long long semilla);

#endif
