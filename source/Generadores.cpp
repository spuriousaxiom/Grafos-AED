#include "Generadores.h"

#include <set>
#include <vector>

GeneradorAleatorio::GeneradorAleatorio(unsigned long long semilla)
    : estado(semilla == 0 ? 88172645463325252ULL : semilla) {}

unsigned long long GeneradorAleatorio::siguiente() {
    unsigned long long x = estado;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    estado = x;
    return x;
}

int GeneradorAleatorio::enteroEnRango(int limite) {
    if (limite <= 1) return 0;
    return static_cast<int>(siguiente() % static_cast<unsigned long long>(limite));
}

namespace {

// Mezcla aleatoria de un vector mediante el algoritmo de Fisher-Yates
void mezclarVector(std::vector<int>& v, GeneradorAleatorio& rng) {
    int m = static_cast<int>(v.size());
    for (int i = m - 1; i > 0; --i) {
        int j = rng.enteroEnRango(i + 1);
        int tmp = v[i];
        v[i] = v[j];
        v[j] = tmp;
    }
}

} // namespace anónimo

GrafoDirigido generarGDA(int k, int gradoSalidaMedio, unsigned long long semilla) {
    GeneradorAleatorio rng(semilla);
    GrafoDirigido H(k);

    // Permutación aleatoria sigma para evitar sesgos de ordenación secuencial en memoria
    std::vector<int> perm(k);
    for (int i = 0; i < k; ++i) {
        perm[i] = i;
    }
    mezclarVector(perm, rng);

    // Toda arista <perm[i], perm[j]> cumple i < j => el grafo es necesariamente acíclico
    for (int i = 0; i < k - 1; ++i) {
        int disponibles = k - 1 - i;
        int objetivo = (gradoSalidaMedio < disponibles) ? gradoSalidaMedio : disponibles;

        std::set<int> destinosElegidos;
        int intentos = 0;
        int maxIntentos = objetivo * 5 + 5;

        while (static_cast<int>(destinosElegidos.size()) < objetivo && intentos < maxIntentos) {
            int j = i + 1 + rng.enteroEnRango(disponibles);
            destinosElegidos.insert(j);
            intentos++;
        }

        for (int j : destinosElegidos) {
            H.agregarArista(perm[i], perm[j]);
        }
    }

    return H;
}

GrafoDirigido generarDigrafoConCFC(int n,
                                   int k,
                                   int aristasExtraPorNodo,
                                   int gradoSalidaEntreCFC,
                                   unsigned long long semilla) {
    GeneradorAleatorio rng(semilla);
    GrafoDirigido G(n);

    if (k < 1) k = 1;
    if (k > n) k = n;

    // 1. Mezclar los vértices y repartirlos en k bloques disjuntos C_0 .. C_{k-1}
    std::vector<int> perm(n);
    for (int i = 0; i < n; ++i) {
        perm[i] = i;
    }
    mezclarVector(perm, rng);

    std::vector<std::vector<int>> bloques(k);
    int base = n / k;
    int resto = n % k;
    int indice = 0;

    for (int c = 0; c < k; ++c) {
        int tam = base + (c < resto ? 1 : 0);
        bloques[c].reserve(tam);
        for (int t = 0; t < tam; ++t) {
            bloques[c].push_back(perm[indice++]);
        }
    }

    // 2. Dentro de cada bloque con |C_c| >= 2, crear un ciclo dirigido que recorra
    // todos sus nodos (asegurando conectividad fuerte) más aristas internas extra
    for (int c = 0; c < k; ++c) {
        int tam = static_cast<int>(bloques[c].size());
        if (tam >= 2) {
            for (int i = 0; i < tam; ++i) {
                int u = bloques[c][i];
                int v = bloques[c][(i + 1) % tam];
                G.agregarAristaSinDuplicados(u, v);
            }

            if (tam >= 3 && aristasExtraPorNodo > 0) {
                int maxExtra = (tam - 2 < aristasExtraPorNodo) ? (tam - 2) : aristasExtraPorNodo;
                for (int i = 0; i < tam; ++i) {
                    int u = bloques[c][i];
                    for (int e = 0; e < maxExtra; ++e) {
                        int j = rng.enteroEnRango(tam);
                        if (j != i) {
                            G.agregarAristaSinDuplicados(u, bloques[c][j]);
                        }
                    }
                }
            }
        }
    }

    // 3. Entre bloques distintos, añadir aristas únicamente en sentido creciente (c1 < c2)
    // para impedir que se fusionen componentes y garantizar exactamente k CFC
    for (int c1 = 0; c1 < k - 1; ++c1) {
        int bloquesPosteriores = k - 1 - c1;
        int objetivo = (gradoSalidaEntreCFC < bloquesPosteriores) ? gradoSalidaEntreCFC : bloquesPosteriores;

        std::set<int> bloquesDestino;
        int intentos = 0;
        int maxIntentos = objetivo * 5 + 5;

        while (static_cast<int>(bloquesDestino.size()) < objetivo && intentos < maxIntentos) {
            int c2 = c1 + 1 + rng.enteroEnRango(bloquesPosteriores);
            bloquesDestino.insert(c2);
            intentos++;
        }

        for (int c2 : bloquesDestino) {
            int u = bloques[c1][rng.enteroEnRango(static_cast<int>(bloques[c1].size()))];
            int v = bloques[c2][rng.enteroEnRango(static_cast<int>(bloques[c2].size()))];
            G.agregarAristaSinDuplicados(u, v);
        }
    }

    return G;
}
