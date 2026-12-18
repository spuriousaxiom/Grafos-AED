#include "AlgoritmosGrafos.h"

#include <iostream>
#include <queue>

// =========================================================================
// Métodos de CierreComprimido
// =========================================================================

bool CierreComprimido::esAlcanzableReflexiva(int u, int v) const {
    return T_GR[componente[u]][componente[v]] != 0;
}

bool CierreComprimido::esAlcanzableEstricta(int u, int v) const {
    // Corolario 1:
    // - Si u != v, coincide con T_{G_R}[pi(u), pi(v)].
    // - Si u == v, existe camino de longitud >= 1 si y solo si |C_{pi(u)}| >= 2
    //   o existe el autobucle <u, u> en G.
    if (u != v) {
        return T_GR[componente[u]][componente[v]] != 0;
    }
    return (tamanoCFC[componente[u]] >= 2) || (tieneAutobucle[u] != 0);
}

std::size_t CierreComprimido::memoriaBytesReflexiva() const {
    // Matriz T_GR (k x k bytes) + proyección pi (n enteros)
    return static_cast<std::size_t>(k) * static_cast<std::size_t>(k) * sizeof(unsigned char)
         + static_cast<std::size_t>(n) * sizeof(int);
}

std::size_t CierreComprimido::memoriaBytesEstricta() const {
    // Estructura reflexiva + tamaños de CFC (k enteros) + marcas de autobucle (n bytes)
    return memoriaBytesReflexiva()
         + static_cast<std::size_t>(k) * sizeof(int)
         + static_cast<std::size_t>(n) * sizeof(unsigned char);
}

std::size_t memoriaMatrizBytes(int n) {
    return static_cast<std::size_t>(n) * static_cast<std::size_t>(n) * sizeof(unsigned char);
}

// =========================================================================
// Funciones auxiliares internas (recorridos BPP y núcleo de Warshall)
// =========================================================================

namespace {

// Primera BPP: recorre G y guarda los vértices en el orden en que terminan (npost).
void bppOrdenPosterior(const GrafoDirigido& G,
                       int u,
                       std::vector<unsigned char>& visitado,
                       std::vector<int>& ordenPost) {
    visitado[u] = 1;
    for (int v : G.adyacentes(u)) {
        if (!visitado[v]) {
            bppOrdenPosterior(G, v, visitado, ordenPost);
        }
    }
    ordenPost.push_back(u);
}

// Segunda BPP: recorre el grafo invertido G' y agrupa todos los vértices de una CFC.
void bppAsignarCFC(const GrafoDirigido& Ginv,
                   int u,
                   int idCFC,
                   std::vector<int>& componente,
                   std::vector<int>& nodosCFC) {
    componente[u] = idCFC;
    nodosCFC.push_back(u);
    for (int v : Ginv.adyacentes(u)) {
        if (componente[v] == -1) {
            bppAsignarCFC(Ginv, v, idCFC, componente, nodosCFC);
        }
    }
}

// BPP recursiva para ordenación topológica con detección de ciclos (3 estados):
//   0 = no visitado
//   1 = activo (llamada abierta en la pila de recursión) -> arco de retroceso = ciclo
//   2 = finalizado (ya tiene asignado su npost)
void bppTopologico(const GrafoDirigido& H,
                   int u,
                   std::vector<unsigned char>& estado,
                   std::vector<int>& npost,
                   int& tiempoPost,
                   bool& hayCiclo,
                   long long& operaciones) {
    estado[u] = 1;
    for (int v : H.adyacentes(u)) {
        operaciones++; // Exploración de arista
        if (estado[v] == 0) {
            bppTopologico(H, v, estado, npost, tiempoPost, hayCiclo, operaciones);
            if (hayCiclo) return;
        } else if (estado[v] == 1) {
            hayCiclo = true;
            return;
        }
    }
    estado[u] = 2;
    tiempoPost++;
    npost[u] = tiempoPost;
    operaciones++; // Asignación de npost
}

// BPP auxiliar para marcar todos los vértices alcanzables en >= 1 pasos
void bppAlcanzables(const GrafoDirigido& G,
                    int u,
                    std::vector<unsigned char>& filaAlcanzable) {
    filaAlcanzable[u] = 1;
    for (int v : G.adyacentes(u)) {
        if (!filaAlcanzable[v]) {
            bppAlcanzables(G, v, filaAlcanzable);
        }
    }
}

// Algoritmo de Warshall clásico (fiel al esquema visto en clase, O(m^3))
void aplicarWarshall(MatrizBool& A) {
    int m = static_cast<int>(A.size());
    for (int k = 0; k < m; ++k) {
        for (int i = 0; i < m; ++i) {
            for (int j = 0; j < m; ++j) {
                A[i][j] = A[i][j] || (A[i][k] && A[k][j]);
            }
        }
    }
}

} // namespace anónimo

// =========================================================================
// 1. Componentes Fuertemente Conexas (doble BPP) y construcción de G_R
// =========================================================================

ResultadoCFC calcularCFCyGrafoReducido(const GrafoDirigido& G) {
    int n = G.numVertices();
    ResultadoCFC res;
    res.k = 0;
    res.componente.assign(n, -1);

    // Paso 1: Primera BPP sobre G para obtener los vértices ordenados por npost
    std::vector<unsigned char> visitado(n, 0);
    std::vector<int> ordenPost;
    ordenPost.reserve(n);

    for (int u = 0; u < n; ++u) {
        if (!visitado[u]) {
            bppOrdenPosterior(G, u, visitado, ordenPost);
        }
    }

    // Paso 2: Construir el grafo invertido G'
    GrafoDirigido Ginv = G.invertir();

    // Paso 3: Segunda BPP sobre G' recorriendo los nodos de mayor a menor npost
    for (int i = n - 1; i >= 0; --i) {
        int u = ordenPost[i];
        if (res.componente[u] == -1) {
            std::vector<int> nodosCFC;
            bppAsignarCFC(Ginv, u, res.k, res.componente, nodosCFC);
            res.nodosPorCFC.push_back(nodosCFC);
            res.k++;
        }
    }

    // Paso 4: Construir G_R sin autobucles ni aristas paralelas en O(n + a).
    // Para evitar reiniciar un vector booleano en cada iteración, marcamos con
    // el índice de la componente origen cu: si ultimaMarca[cv] == cu, la arista
    // <cu, cv> ya fue añadida.
    res.grafoReducido = GrafoDirigido(res.k);
    std::vector<int> ultimaMarca(res.k, -1);

    for (int cu = 0; cu < res.k; ++cu) {
        for (int u : res.nodosPorCFC[cu]) {
            for (int v : G.adyacentes(u)) {
                int cv = res.componente[v];
                if (cu != cv && ultimaMarca[cv] != cu) {
                    ultimaMarca[cv] = cu;
                    res.grafoReducido.agregarArista(cu, cv);
                }
            }
        }
    }

    return res;
}

// =========================================================================
// 2. Ordenación topológica (3 variantes)
// =========================================================================

ResultadoOrdenTop ordenTopologicoKahnLineal(const GrafoDirigido& H) {
    int k = H.numVertices();
    ResultadoOrdenTop res;
    res.esAciclico = true;
    res.ntop.assign(k, 0);
    res.orden.reserve(k);
    res.operaciones = 0;

    // 1. Calcular los grados de entrada
    std::vector<int> gradoEnt(k, 0);
    for (int u = 0; u < k; ++u) {
        for (int v : H.adyacentes(u)) {
            gradoEnt[v]++;
            res.operaciones++;
        }
    }

    std::vector<unsigned char> visitado(k, 0);

    // 2. En cada paso, buscar linealmente un vértice no visitado con grado de entrada 0
    for (int paso = 1; paso <= k; ++paso) {
        int elegido = -1;
        for (int v = 0; v < k; ++v) {
            res.operaciones++; // Comparación de búsqueda lineal
            if (!visitado[v] && gradoEnt[v] == 0) {
                elegido = v;
                break;
            }
        }

        if (elegido == -1) {
            res.esAciclico = false; // Existe un ciclo
            return res;
        }

        visitado[elegido] = 1;
        res.ntop[elegido] = paso;
        res.orden.push_back(elegido);

        // 3. Decrementar el grado de entrada de sus adyacentes
        for (int w : H.adyacentes(elegido)) {
            gradoEnt[w]--;
            res.operaciones++;
        }
    }

    return res;
}

ResultadoOrdenTop ordenTopologicoKahnCola(const GrafoDirigido& H) {
    int k = H.numVertices();
    ResultadoOrdenTop res;
    res.esAciclico = true;
    res.ntop.assign(k, 0);
    res.orden.reserve(k);
    res.operaciones = 0;

    // 1. Calcular los grados de entrada
    std::vector<int> gradoEnt(k, 0);
    for (int u = 0; u < k; ++u) {
        for (int v : H.adyacentes(u)) {
            gradoEnt[v]++;
            res.operaciones++;
        }
    }

    // 2. Encolar los vértices que ya tienen grado de entrada 0
    std::queue<int> cola;
    for (int v = 0; v < k; ++v) {
        res.operaciones++;
        if (gradoEnt[v] == 0) {
            cola.push(v);
        }
    }

    // 3. Extraer de la cola y actualizar los grados de entrada de los adyacentes
    int paso = 0;
    while (!cola.empty()) {
        int v = cola.front();
        cola.pop();
        paso++;
        res.ntop[v] = paso;
        res.orden.push_back(v);
        res.operaciones++;

        for (int w : H.adyacentes(v)) {
            gradoEnt[w]--;
            res.operaciones++;
            if (gradoEnt[w] == 0) {
                cola.push(w);
            }
        }
    }

    if (paso < k) {
        res.esAciclico = false;
    }

    return res;
}

ResultadoOrdenTop ordenTopologicoBPP(const GrafoDirigido& H) {
    int k = H.numVertices();
    ResultadoOrdenTop res;
    res.esAciclico = true;
    res.ntop.assign(k, 0);
    res.orden.assign(k, -1);
    res.operaciones = 0;

    std::vector<unsigned char> estado(k, 0);
    std::vector<int> npost(k, 0);
    int tiempoPost = 0;
    bool hayCiclo = false;

    for (int u = 0; u < k; ++u) {
        res.operaciones++;
        if (estado[u] == 0) {
            bppTopologico(H, u, estado, npost, tiempoPost, hayCiclo, res.operaciones);
            if (hayCiclo) {
                res.esAciclico = false;
                res.orden.clear();
                return res;
            }
        }
    }

    // Proposición 2.ii: ntop[v] = k + 1 - npost[v]
    for (int v = 0; v < k; ++v) {
        res.ntop[v] = k + 1 - npost[v];
        res.orden[res.ntop[v] - 1] = v;
        res.operaciones++;
    }

    return res;
}

bool esOrdenTopologicoValido(const GrafoDirigido& H, const ResultadoOrdenTop& res) {
    int k = H.numVertices();
    if (!res.esAciclico || static_cast<int>(res.orden.size()) != k) {
        return false;
    }

    // Comprobar que ntop es una biyección sobre {1, ..., k}
    std::vector<unsigned char> usado(k + 1, 0);
    for (int v = 0; v < k; ++v) {
        int pos = res.ntop[v];
        if (pos < 1 || pos > k || usado[pos]) {
            return false;
        }
        usado[pos] = 1;
    }

    // Comprobar que toda arista <u, v> cumple ntop[u] < ntop[v]
    for (int u = 0; u < k; ++u) {
        for (int v : H.adyacentes(u)) {
            if (res.ntop[u] >= res.ntop[v]) {
                return false;
            }
        }
    }

    return true;
}

// =========================================================================
// 3. Cierre transitivo (4 algoritmos)
// =========================================================================

MatrizBool cierreTransitivoWarshall(const GrafoDirigido& G) {
    MatrizBool T = G.obtenerMatrizAdyacencia();
    aplicarWarshall(T);
    return T;
}

MatrizBool cierreTransitivoNBPP(const GrafoDirigido& G) {
    int n = G.numVertices();
    MatrizBool T(n, std::vector<unsigned char>(n, 0));

    // Para calcular el cierre estricto T_G^+ (caminos de longitud >= 1),
    // iniciamos la BPP de cada origen u a partir de sus adyacentes directos.
    // Así T[u][u] solo se activa si u pertenece a un ciclo o tiene autobucle.
    for (int u = 0; u < n; ++u) {
        for (int w : G.adyacentes(u)) {
            if (!T[u][w]) {
                bppAlcanzables(G, w, T[u]);
            }
        }
    }

    return T;
}

CierreComprimido cierreTransitivoCondensacionWarshall(const GrafoDirigido& G) {
    int n = G.numVertices();
    ResultadoCFC cfc = calcularCFCyGrafoReducido(G);

    CierreComprimido comp;
    comp.n = n;
    comp.k = cfc.k;
    comp.componente = cfc.componente;
    comp.tamanoCFC.resize(cfc.k);
    for (int i = 0; i < cfc.k; ++i) {
        comp.tamanoCFC[i] = static_cast<int>(cfc.nodosPorCFC[i].size());
    }
    comp.tieneAutobucle.assign(n, 0);
    for (int u = 0; u < n; ++u) {
        if (G.tieneAutobucle(u)) {
            comp.tieneAutobucle[u] = 1;
        }
    }

    // Aplicamos Warshall sobre G_R y activamos la diagonal para obtener T_{G_R} reflexivo
    comp.T_GR = cfc.grafoReducido.obtenerMatrizAdyacencia();
    aplicarWarshall(comp.T_GR);
    for (int i = 0; i < comp.k; ++i) {
        comp.T_GR[i][i] = 1;
    }

    return comp;
}

CierreComprimido cierreTransitivoCondensacionPropagacion(const GrafoDirigido& G) {
    int n = G.numVertices();
    ResultadoCFC cfc = calcularCFCyGrafoReducido(G);

    CierreComprimido comp;
    comp.n = n;
    comp.k = cfc.k;
    comp.componente = cfc.componente;
    comp.tamanoCFC.resize(cfc.k);
    for (int i = 0; i < cfc.k; ++i) {
        comp.tamanoCFC[i] = static_cast<int>(cfc.nodosPorCFC[i].size());
    }
    comp.tieneAutobucle.assign(n, 0);
    for (int u = 0; u < n; ++u) {
        if (G.tieneAutobucle(u)) {
            comp.tieneAutobucle[u] = 1;
        }
    }

    // Obtenemos un orden topológico de G_R
    ResultadoOrdenTop top = ordenTopologicoKahnCola(cfc.grafoReducido);

    // Corolario 2: propagación booleana en orden topológico inverso
    // R(u) = {u} U (unión de R(v) para toda arista <u, v> de G_R)
    comp.T_GR.assign(comp.k, std::vector<unsigned char>(comp.k, 0));

    for (int idx = comp.k - 1; idx >= 0; --idx) {
        int u = top.orden[idx];
        comp.T_GR[u][u] = 1;
        for (int v : cfc.grafoReducido.adyacentes(u)) {
            for (int j = 0; j < comp.k; ++j) {
                comp.T_GR[u][j] |= comp.T_GR[v][j];
            }
        }
    }

    return comp;
}

// =========================================================================
// 4. Verificación automática de corrección
// =========================================================================

bool verificarCierreTransitivo(const GrafoDirigido& G, bool mostrarDetalle) {
    int n = G.numVertices();
    MatrizBool tWarshall = cierreTransitivoWarshall(G);
    MatrizBool tNBPP = cierreTransitivoNBPP(G);
    CierreComprimido cWarshall = cierreTransitivoCondensacionWarshall(G);
    CierreComprimido cProp = cierreTransitivoCondensacionPropagacion(G);

    for (int u = 0; u < n; ++u) {
        for (int v = 0; v < n; ++v) {
            bool w = (tWarshall[u][v] != 0);
            bool b = (tNBPP[u][v] != 0);
            bool cw = cWarshall.esAlcanzableEstricta(u, v);
            bool cp = cProp.esAlcanzableEstricta(u, v);

            if (w != b || w != cw || w != cp) {
                if (mostrarDetalle) {
                    std::cerr << "Discrepancia en (" << u << ", " << v << "): "
                              << "Warshall=" << w << ", nBPP=" << b
                              << ", CondWarshall=" << cw << ", CondProp=" << cp << "\n";
                }
                return false;
            }
        }
    }
    return true;
}

bool verificarFormaTriangularPorBloques(const GrafoDirigido& G) {
    // Proposición 3: tras ordenar topológicamente las CFC, ninguna arista <u, v>
    // de G puede ir de una componente posterior a una anterior (no hay bloques bajo la diagonal).
    ResultadoCFC cfc = calcularCFCyGrafoReducido(G);
    ResultadoOrdenTop top = ordenTopologicoKahnCola(cfc.grafoReducido);
    if (!esOrdenTopologicoValido(cfc.grafoReducido, top)) {
        return false;
    }

    int n = G.numVertices();
    for (int u = 0; u < n; ++u) {
        int posU = top.ntop[cfc.componente[u]];
        for (int v : G.adyacentes(u)) {
            int posV = top.ntop[cfc.componente[v]];
            if (posU > posV) {
                return false;
            }
        }
    }
    return true;
}
