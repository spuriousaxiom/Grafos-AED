#ifndef _GRAFO_DIRIGIDO_
#define _GRAFO_DIRIGIDO_

#include <list>
#include <string>
#include <vector>

// Representación de una matriz booleana (0 = falso, 1 = cierto).
// Usamos unsigned char (1 byte por casilla) en lugar de vector<bool>
// para que el código sea directo, rápido y el cálculo de memoria exacto.
using MatrizBool = std::vector<std::vector<unsigned char>>;

class GrafoDirigido {
private:
    int n;                              // Número de vértices (0 .. n-1)
    int numAristas;                     // Número total de aristas dirigidas
    std::vector<std::list<int>> ady;    // Listas de adyacencia (aristas salientes)

public:
    // Construye un digrafo vacío con numVertices vértices (0 .. n-1).
    explicit GrafoDirigido(int numVertices = 0);

    // Consultas básicas
    int numVertices() const;
    int obtenerNumAristas() const;
    const std::list<int>& adyacentes(int u) const;
    int gradoSalida(int u) const;
    bool tieneAutobucle(int u) const;

    // Inserción de aristas
    // agregarArista inserta directamente (útil si ya sabemos que no es paralela).
    void agregarArista(int u, int v);
    // agregarAristaSinDuplicados evita aristas paralelas comprobando ady[u].
    bool agregarAristaSinDuplicados(int u, int v);

    // Operaciones estructurales
    std::vector<int> calcularGradosEntrada() const;
    MatrizBool obtenerMatrizAdyacencia() const;
    GrafoDirigido invertir() const;
    GrafoDirigido subgrafoInducido(int m) const;

    // Carga determinista desde ficheros de texto plano (formato SNAP)
    static bool cargarDesdeFichero(const std::string& rutaAristas,
                                   int nFijo,
                                   GrafoDirigido& grafoSalida);
    static bool cargarDepartamentos(const std::string& rutaDept,
                                    std::vector<int>& departamentos);
};

#endif
