#ifndef _ALGORITMOS_GRAFOS_H_
#define _ALGORITMOS_GRAFOS_H_

#include "GrafoDirigido.h"
#include <cstddef>
#include <vector>

// Resultado de la descomposición en Componentes Fuertemente Conexas (CFC)
struct ResultadoCFC {
    int k;                                     // Número total de CFC
    std::vector<int> componente;               // Proyección canónica pi(u) en {0..k-1}
    std::vector<std::vector<int>> nodosPorCFC; // Vértices pertenecientes a cada CFC
    GrafoDirigido grafoReducido;               // Grafo cociente G_R = (V/~, A_R)
};

// Resultado de una ordenación topológica sobre un GDA
struct ResultadoOrdenTop {
    bool esAciclico;        // false si el grafo contiene algún ciclo
    std::vector<int> ntop;  // Numeración topológica ntop[v] en {1..k}
    std::vector<int> orden; // Vértices en orden topológico: orden[0] .. orden[k-1]
    long long operaciones;  // Contador de operaciones básicas (Experimento A)
};

// Estructura comprimida para responder consultas de alcanzabilidad en O(1)
struct CierreComprimido {
    int n;                                     // Número de vértices de G
    int k;                                     // Número de CFC
    std::vector<int> componente;               // Proyección pi(u)
    std::vector<int> tamanoCFC;                // |C_i| para cada CFC i
    std::vector<unsigned char> tieneAutobucle; // 1 si <u,u> en A, 0 en caso contrario
    MatrizBool T_GR;                           // Cierre reflexivo-transitivo de G_R (k x k)

    // Consulta O(1) de alcanzabilidad reflexiva (camino de longitud >= 0)
    bool esAlcanzableReflexiva(int u, int v) const;

    // Consulta O(1) de alcanzabilidad estricta T_G^+ (Corolario 1, longitud >= 1)
    bool esAlcanzableEstricta(int u, int v) const;

    // Memoria exacta ocupada por la estructura de consulta (en bytes)
    std::size_t memoriaBytesReflexiva() const;
    std::size_t memoriaBytesEstricta() const;
};

// 1. Componentes Fuertemente Conexas (doble BPP) y grafo reducido G_R
ResultadoCFC calcularCFCyGrafoReducido(const GrafoDirigido& G);

// 2. Ordenación topológica (tres implementaciones comparadas en Exp. A)
ResultadoOrdenTop ordenTopologicoKahnLineal(const GrafoDirigido& H);
ResultadoOrdenTop ordenTopologicoKahnCola(const GrafoDirigido& H);
ResultadoOrdenTop ordenTopologicoBPP(const GrafoDirigido& H);
bool esOrdenTopologicoValido(const GrafoDirigido& H, const ResultadoOrdenTop& res);

// 3. Cierre transitivo (cuatro algoritmos comparados en Exp. B1 y B2)
MatrizBool cierreTransitivoWarshall(const GrafoDirigido& G);
MatrizBool cierreTransitivoNBPP(const GrafoDirigido& G);
CierreComprimido cierreTransitivoCondensacionWarshall(const GrafoDirigido& G);
CierreComprimido cierreTransitivoCondensacionPropagacion(const GrafoDirigido& G);

// Memoria ocupada por una matriz booleana n x n (en bytes)
std::size_t memoriaMatrizBytes(int n);

// 4. Verificación automática de corrección
bool verificarCierreTransitivo(const GrafoDirigido& G, bool mostrarDetalle = false);
bool verificarFormaTriangularPorBloques(const GrafoDirigido& G);

#endif
