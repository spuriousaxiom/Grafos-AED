#include "GrafoDirigido.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

GrafoDirigido::GrafoDirigido(int numVertices)
    : n(numVertices), numAristas(0), ady(numVertices) {}

int GrafoDirigido::numVertices() const {
    return n;
}

int GrafoDirigido::obtenerNumAristas() const {
    return numAristas;
}

const std::list<int>& GrafoDirigido::adyacentes(int u) const {
    return ady[u];
}

int GrafoDirigido::gradoSalida(int u) const {
    return static_cast<int>(ady[u].size());
}

bool GrafoDirigido::tieneAutobucle(int u) const {
    for (int v : ady[u]) {
        if (v == u) {
            return true;
        }
    }
    return false;
}

void GrafoDirigido::agregarArista(int u, int v) {
    if (u < 0 || u >= n || v < 0 || v >= n) {
        return;
    }
    ady[u].push_back(v);
    numAristas++;
}

bool GrafoDirigido::agregarAristaSinDuplicados(int u, int v) {
    if (u < 0 || u >= n || v < 0 || v >= n) {
        return false;
    }
    // Comprobamos si ya existe <u, v> para evitar aristas paralelas
    for (int w : ady[u]) {
        if (w == v) {
            return false;
        }
    }
    ady[u].push_back(v);
    numAristas++;
    return true;
}

std::vector<int> GrafoDirigido::calcularGradosEntrada() const {
    std::vector<int> grados(n, 0);
    for (int u = 0; u < n; ++u) {
        for (int v : ady[u]) {
            grados[v]++;
        }
    }
    return grados;
}

MatrizBool GrafoDirigido::obtenerMatrizAdyacencia() const {
    MatrizBool M(n, std::vector<unsigned char>(n, 0));
    for (int u = 0; u < n; ++u) {
        for (int v : ady[u]) {
            M[u][v] = 1;
        }
    }
    return M;
}

GrafoDirigido GrafoDirigido::invertir() const {
    // Construye G' = (V, A') donde <v, u> pertenece a A' <=> <u, v> pertenece a A
    GrafoDirigido invertido(n);
    for (int u = 0; u < n; ++u) {
        for (int v : ady[u]) {
            invertido.agregarArista(v, u);
        }
    }
    return invertido;
}

GrafoDirigido GrafoDirigido::subgrafoInducido(int m) const {
    // Construye G[{0, 1, ..., m-1}] conservando solo aristas con ambos extremos < m
    if (m > n) {
        m = n;
    }
    GrafoDirigido sub(m);
    for (int u = 0; u < m; ++u) {
        for (int v : ady[u]) {
            if (v < m) {
                sub.agregarArista(u, v);
            }
        }
    }
    return sub;
}

bool GrafoDirigido::cargarDesdeFichero(const std::string& rutaAristas,
                                       int nFijo,
                                       GrafoDirigido& grafoSalida) {
    std::ifstream fichero(rutaAristas);
    if (!fichero.is_open()) {
        std::cerr << "Error: no se pudo abrir el fichero de aristas '"
                  << rutaAristas << "'.\n";
        return false;
    }

    std::vector<std::pair<int, int>> aristas;
    int maxId = -1;
    std::string linea;

    while (std::getline(fichero, linea)) {
        if (linea.empty() || linea[0] == '#') {
            continue; // Ignorar líneas vacías o comentarios de cabecera SNAP
        }
        std::istringstream iss(linea);
        int u, v;
        if (iss >> u >> v) {
            aristas.push_back({u, v});
            if (u > maxId) maxId = u;
            if (v > maxId) maxId = v;
        }
    }

    // Si nFijo > 0 se conserva el total de nodos (incluidos los posibles aislados)
    int numNodos = (nFijo > 0) ? nFijo : (maxId + 1);
    grafoSalida = GrafoDirigido(numNodos);

    // Se conservan los autobucles y se eliminan posibles aristas paralelas
    for (const auto& par : aristas) {
        grafoSalida.agregarAristaSinDuplicados(par.first, par.second);
    }

    return true;
}

bool GrafoDirigido::cargarDepartamentos(const std::string& rutaDept,
                                        std::vector<int>& departamentos) {
    std::ifstream fichero(rutaDept);
    if (!fichero.is_open()) {
        std::cerr << "Error: no se pudo abrir el fichero de departamentos '"
                  << rutaDept << "'.\n";
        return false;
    }

    std::vector<std::pair<int, int>> pares;
    int maxId = -1;
    std::string linea;

    while (std::getline(fichero, linea)) {
        if (linea.empty() || linea[0] == '#') {
            continue;
        }
        std::istringstream iss(linea);
        int u, d;
        if (iss >> u >> d) {
            pares.push_back({u, d});
            if (u > maxId) maxId = u;
        }
    }

    departamentos.assign(maxId + 1, -1);
    for (const auto& par : pares) {
        if (par.first >= 0 && par.first <= maxId) {
            departamentos[par.first] = par.second;
        }
    }

    return true;
}
