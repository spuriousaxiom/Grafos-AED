#include "Experimentos.h"
#include "AlgoritmosGrafos.h"
#include "Generadores.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>

namespace {

using Reloj = std::chrono::steady_clock;

double milisegundosDesde(const Reloj::time_point& inicio) {
    auto fin = Reloj::now();
    std::chrono::duration<double, std::milli> duracion = fin - inicio;
    return duracion.count();
}

} // namespace anónimo

// =========================================================================
// Batería de pruebas automáticas de corrección
// =========================================================================

bool ejecutarBateriaPruebas() {
    std::cout << "=== Bateria de pruebas de verificacion ===\n";
    bool todoCorrecto = true;

    // 1. Grafo manual de control (8 nodos) que ejercita todos los casos límite:
    //    - CFC de tamaño 3: {0, 1, 2}
    //    - CFC de tamaño 2: {3, 4}
    //    - CFC unitaria con autobucle: {5}
    //    - CFC unitaria sin autobucle: {6}
    //    - Nodo aislado: {7}
    GrafoDirigido gPrueba(8);
    gPrueba.agregarArista(0, 1);
    gPrueba.agregarArista(1, 2);
    gPrueba.agregarArista(2, 0);
    gPrueba.agregarArista(2, 3);
    gPrueba.agregarArista(3, 4);
    gPrueba.agregarArista(4, 3);
    gPrueba.agregarArista(4, 5);
    gPrueba.agregarArista(5, 5); // Autobucle en componente unitaria
    gPrueba.agregarArista(5, 6);

    ResultadoCFC cfc = calcularCFCyGrafoReducido(gPrueba);
    bool okCFC = (cfc.k == 5);
    bool okCierre = verificarCierreTransitivo(gPrueba, true);
    bool okBloques = verificarFormaTriangularPorBloques(gPrueba);

    ResultadoOrdenTop tLin = ordenTopologicoKahnLineal(cfc.grafoReducido);
    ResultadoOrdenTop tCol = ordenTopologicoKahnCola(cfc.grafoReducido);
    ResultadoOrdenTop tBPP = ordenTopologicoBPP(cfc.grafoReducido);
    bool okTop = esOrdenTopologicoValido(cfc.grafoReducido, tLin)
              && esOrdenTopologicoValido(cfc.grafoReducido, tCol)
              && esOrdenTopologicoValido(cfc.grafoReducido, tBPP);

    // Comprobar que las tres variantes detectan ciclos sobre gPrueba
    bool okCiclos = !ordenTopologicoKahnLineal(gPrueba).esAciclico
                 && !ordenTopologicoKahnCola(gPrueba).esAciclico
                 && !ordenTopologicoBPP(gPrueba).esAciclico;

    std::cout << "  [Test 1 - Grafo manual 8 nodos] CFC=" << (okCFC ? "OK" : "FALLO")
              << " | Cierre=" << (okCierre ? "OK" : "FALLO")
              << " | Bloques=" << (okBloques ? "OK" : "FALLO")
              << " | OrdenTop=" << (okTop ? "OK" : "FALLO")
              << " | DeteccionCiclo=" << (okCiclos ? "OK" : "FALLO") << "\n";

    todoCorrecto = todoCorrecto && okCFC && okCierre && okBloques && okTop && okCiclos;

    // 2. Grafo sintético de control (n = 120, k = 30 CFC exactas)
    GrafoDirigido gSint = generarDigrafoConCFC(120, 30, 2, 4, 12345ULL);
    ResultadoCFC cfcSint = calcularCFCyGrafoReducido(gSint);
    bool okSintK = (cfcSint.k == 30);
    bool okSintCierre = verificarCierreTransitivo(gSint, true);
    bool okSintBloques = verificarFormaTriangularPorBloques(gSint);

    std::cout << "  [Test 2 - Sintetico n=120, k=30] kExacto=" << (okSintK ? "OK" : "FALLO")
              << " | Cierre=" << (okSintCierre ? "OK" : "FALLO")
              << " | Bloques=" << (okSintBloques ? "OK" : "FALLO") << "\n";

    todoCorrecto = todoCorrecto && okSintK && okSintCierre && okSintBloques;
    std::cout << (todoCorrecto ? "  -> TODAS LAS PRUEBAS SUPERADAS.\n\n"
                               : "  -> SE DETECTARON ERRORES.\n\n");
    return todoCorrecto;
}

// =========================================================================
// Experimento A: Ordenación topológica (Kahn lineal vs Kahn cola vs BPP)
// =========================================================================

void ejecutarExperimentoA(const GrafoDirigido* grafoReal,
                          const std::string& rutaCSV) {
    std::cout << "=== Experimento A: Ordenacion topologica en GDA ===\n";

    std::ofstream csv(rutaCSV);
    if (!csv.is_open()) {
        std::cerr << "Error: no se pudo crear '" << rutaCSV << "'.\n";
        return;
    }

    csv << "escenario,k,aristas,algoritmo,tiempo_ms,operaciones,valido\n";
    csv << std::fixed << std::setprecision(4);

    auto evaluarGDA = [&](const std::string& nombre, const GrafoDirigido& H, int repeticiones) {
        int k = H.numVertices();
        int a = H.obtenerNumAristas();

        // 1. Kahn con búsqueda lineal
        double sumaLin = 0.0;
        ResultadoOrdenTop resLin;
        for (int r = 0; r < repeticiones; ++r) {
            auto t0 = Reloj::now();
            resLin = ordenTopologicoKahnLineal(H);
            sumaLin += milisegundosDesde(t0);
        }
        bool valLin = esOrdenTopologicoValido(H, resLin);
        double tLin = sumaLin / repeticiones;

        // 2. Kahn con cola
        double sumaCol = 0.0;
        ResultadoOrdenTop resCol;
        for (int r = 0; r < repeticiones; ++r) {
            auto t0 = Reloj::now();
            resCol = ordenTopologicoKahnCola(H);
            sumaCol += milisegundosDesde(t0);
        }
        bool valCol = esOrdenTopologicoValido(H, resCol);
        double tCol = sumaCol / repeticiones;

        // 3. BPP mediante npost
        double sumaBPP = 0.0;
        ResultadoOrdenTop resBPP;
        for (int r = 0; r < repeticiones; ++r) {
            auto t0 = Reloj::now();
            resBPP = ordenTopologicoBPP(H);
            sumaBPP += milisegundosDesde(t0);
        }
        bool valBPP = esOrdenTopologicoValido(H, resBPP);
        double tBPP = sumaBPP / repeticiones;

        csv << nombre << "," << k << "," << a << ",Kahn_lineal," << tLin << "," << resLin.operaciones << "," << valLin << "\n";
        csv << nombre << "," << k << "," << a << ",Kahn_cola,"   << tCol << "," << resCol.operaciones << "," << valCol << "\n";
        csv << nombre << "," << k << "," << a << ",BPP_npost,"   << tBPP << "," << resBPP.operaciones << "," << valBPP << "\n";

        std::cout << "  " << std::left << std::setw(18) << nombre
                  << " k=" << std::setw(6) << k
                  << " a=" << std::setw(6) << a
                  << " | KahnLin=" << std::fixed << std::setprecision(3) << std::setw(7) << tLin << " ms"
                  << " | KahnCola=" << std::setw(6) << tCol << " ms"
                  << " | BPP=" << std::setw(6) << tBPP << " ms\n";
    };

    // Escenario real: G_R de Email-Eu-core
    if (grafoReal != nullptr && grafoReal->numVertices() > 0) {
        ResultadoCFC cfc = calcularCFCyGrafoReducido(*grafoReal);
        evaluarGDA("Email-Eu-core_GR", cfc.grafoReducido, 10);
    }

    // Escenarios sintéticos: Familia 1 de GDAs crecientes (grado de salida medio = 5)
    std::vector<int> tamanos = {500, 1000, 2000, 4000, 8000, 10000};
    const int gradoMedio = 5;
    const unsigned long long semillaBase = 1000ULL;

    for (std::size_t i = 0; i < tamanos.size(); ++i) {
        int k = tamanos[i];
        GrafoDirigido H = generarGDA(k, gradoMedio, semillaBase + i);
        int reps = (k <= 2000) ? 10 : 5;
        evaluarGDA("GDA_" + std::to_string(k), H, reps);
    }

    std::cout << "  -> Resultados exportados en '" << rutaCSV << "'.\n\n";
}

// =========================================================================
// Función auxiliar común para cronometrar los 4 algoritmos de cierre (B1 y B2)
// =========================================================================

namespace {

void evaluarCierreEnGrafo(const GrafoDirigido& G,
                          std::ofstream& csv,
                          bool incluirSpeedup) {
    int n = G.numVertices();
    int a = G.obtenerNumAristas();

    // Obtenemos k y a_R fuera de los cronómetros únicamente para registrar la tabla
    ResultadoCFC infoCFC = calcularCFCyGrafoReducido(G);
    int k = infoCFC.k;
    int aR = infoCFC.grafoReducido.obtenerNumAristas();
    double ratioKN = static_cast<double>(k) / static_cast<double>(n);

    // 1. Warshall clásico sobre G
    auto t0 = Reloj::now();
    MatrizBool tWarshall = cierreTransitivoWarshall(G);
    double msWarshall = milisegundosDesde(t0);
    double memWarshallKB = static_cast<double>(memoriaMatrizBytes(n)) / 1024.0;

    // 2. n recorridos BPP sobre G
    t0 = Reloj::now();
    MatrizBool tNBPP = cierreTransitivoNBPP(G);
    double msNBPP = milisegundosDesde(t0);
    double memNBPPKB = static_cast<double>(memoriaMatrizBytes(n)) / 1024.0;

    // 3. Condensación + Warshall sobre G_R
    t0 = Reloj::now();
    CierreComprimido cWarshall = cierreTransitivoCondensacionWarshall(G);
    double msCondWarshall = milisegundosDesde(t0);
    double memCompKB = static_cast<double>(cWarshall.memoriaBytesEstricta()) / 1024.0;

    // 4. Condensación + propagación en orden topológico inverso sobre G_R
    t0 = Reloj::now();
    CierreComprimido cProp = cierreTransitivoCondensacionPropagacion(G);
    double msCondProp = milisegundosDesde(t0);

    // Verificación exacta casilla por casilla (Corolario 1)
    bool verificado = true;
    for (int u = 0; u < n && verificado; ++u) {
        for (int v = 0; v < n; ++v) {
            bool w = (tWarshall[u][v] != 0);
            if (w != (tNBPP[u][v] != 0) ||
                w != cWarshall.esAlcanzableEstricta(u, v) ||
                w != cProp.esAlcanzableEstricta(u, v)) {
                verificado = false;
                break;
            }
        }
    }

    auto escribirFila = [&](const std::string& nombreAlg, double tiempoMs, double memKB) {
        csv << n << "," << a << "," << k << "," << aR << "," << ratioKN << ","
            << nombreAlg << "," << tiempoMs << "," << memKB;
        if (incluirSpeedup) {
            double spW = (tiempoMs > 0.0) ? (msWarshall / tiempoMs) : 0.0;
            double spB = (tiempoMs > 0.0) ? (msNBPP / tiempoMs) : 0.0;
            csv << "," << spW << "," << spB;
        }
        csv << "," << (verificado ? 1 : 0) << "\n";
    };

    escribirFila("Warshall",                 msWarshall,     memWarshallKB);
    escribirFila("n_BPP",                    msNBPP,         memNBPPKB);
    escribirFila("Condensacion_Warshall",    msCondWarshall, memCompKB);
    escribirFila("Condensacion_Propagacion", msCondProp,     memCompKB);

    std::cout << "  n=" << std::setw(4) << n
              << " k=" << std::setw(4) << k
              << " (k/n=" << std::fixed << std::setprecision(2) << ratioKN << ")"
              << " | Warshall=" << std::setprecision(2) << std::setw(7) << msWarshall << " ms"
              << " | n-BPP=" << std::setw(6) << msNBPP << " ms"
              << " | Cond+W=" << std::setw(7) << msCondWarshall << " ms"
              << " | Cond+Prop=" << std::setw(6) << msCondProp << " ms"
              << " | Mem=" << std::setprecision(1) << memCompKB << "/" << memWarshallKB << " KB"
              << " | OK=" << (verificado ? "SI" : "NO") << "\n";
}

} // namespace anónimo

// =========================================================================
// Experimento B1: Escalabilidad del cierre transitivo en Email-Eu-core
// =========================================================================

void ejecutarExperimentoB1(const GrafoDirigido& grafoReal,
                           const std::string& rutaCSV) {
    std::cout << "=== Experimento B1: Cierre transitivo en subgrafos de Email-Eu-core ===\n";

    std::ofstream csv(rutaCSV);
    if (!csv.is_open()) {
        std::cerr << "Error: no se pudo crear '" << rutaCSV << "'.\n";
        return;
    }

    csv << "n,aristas,k,aristas_GR,ratio_k_n,algoritmo,tiempo_ms,memoria_kb,"
        << "speedup_vs_warshall,speedup_vs_nbpp,verificado\n";
    csv << std::fixed << std::setprecision(4);

    std::vector<int> prefijos = {200, 400, 600, 800, grafoReal.numVertices()};
    for (int m : prefijos) {
        if (m <= grafoReal.numVertices()) {
            GrafoDirigido sub = grafoReal.subgrafoInducido(m);
            evaluarCierreEnGrafo(sub, csv, true);
        }
    }

    std::cout << "  -> Resultados exportados en '" << rutaCSV << "'.\n\n";
}

// =========================================================================
// Experimento B2: Análisis de sensibilidad respecto a k/n (n = 1000 fijo)
// =========================================================================

void ejecutarExperimentoB2(const std::string& rutaCSV) {
    std::cout << "=== Experimento B2: Sensibilidad a la razon k/n (n = 1000) ===\n";

    std::ofstream csv(rutaCSV);
    if (!csv.is_open()) {
        std::cerr << "Error: no se pudo crear '" << rutaCSV << "'.\n";
        return;
    }

    csv << "n,aristas,k,aristas_GR,ratio_k_n,algoritmo,tiempo_ms,memoria_kb,verificado\n";
    csv << std::fixed << std::setprecision(4);

    const int nFijo = 1000;
    std::vector<int> valoresK = {100, 250, 500, 750, 1000};
    const int aristasExtraInternas = 3;
    const int gradoEntreCFC = 5;
    const unsigned long long semillaBase = 2000ULL;

    for (std::size_t i = 0; i < valoresK.size(); ++i) {
        int k = valoresK[i];
        GrafoDirigido G = generarDigrafoConCFC(nFijo, k, aristasExtraInternas,
                                               gradoEntreCFC, semillaBase + i);
        evaluarCierreEnGrafo(G, csv, false);
    }

    std::cout << "  -> Resultados exportados en '" << rutaCSV << "'.\n\n";
}

// =========================================================================
// Experimento C: Lectura estructural de Email-Eu-core y departamentos
// =========================================================================

void ejecutarExperimentoC(const GrafoDirigido& grafoReal,
                          const std::vector<int>& departamentos,
                          const std::string& rutaCSVResumen,
                          const std::string& rutaCSVDepartamentos) {
    std::cout << "=== Experimento C: Estructura de CFC y departamentos en Email-Eu-core ===\n";

    int n = grafoReal.numVertices();
    ResultadoCFC cfc = calcularCFCyGrafoReducido(grafoReal);
    const GrafoDirigido& GR = cfc.grafoReducido;

    // 1. Localizar la CFC gigante (núcleo) y contar tamaños
    int idNucleo = 0;
    int tamNucleo = 0;
    int numCFCUnitarias = 0;
    int numCFCNoTriviales = 0;

    std::vector<int> tamanosCFC(cfc.k);
    for (int i = 0; i < cfc.k; ++i) {
        int t = static_cast<int>(cfc.nodosPorCFC[i].size());
        tamanosCFC[i] = t;
        if (t > tamNucleo) {
            tamNucleo = t;
            idNucleo = i;
        }
        if (t == 1) {
            numCFCUnitarias++;
        } else {
            numCFCNoTriviales++;
        }
    }

    // 2. Clasificación estructural según los grados en el grafo reducido G_R
    std::vector<int> gradoEntGR = GR.calcularGradosEntrada();
    int nodosAisladosGR = 0;
    int emisoresPurosGR = 0;
    int receptoresPurosGR = 0;
    int otrosPeriferia = 0;

    for (int i = 0; i < cfc.k; ++i) {
        if (i == idNucleo) continue;

        int tam = tamanosCFC[i];
        int gEnt = gradoEntGR[i];
        int gSal = GR.gradoSalida(i);

        if (tam == 1) {
            if (gEnt == 0 && gSal == 0) {
                nodosAisladosGR++;
            } else if (gEnt == 0 && gSal > 0) {
                emisoresPurosGR++;
            } else if (gEnt > 0 && gSal == 0) {
                receptoresPurosGR++;
            } else {
                otrosPeriferia++;
            }
        } else {
            otrosPeriferia += tam;
        }
    }

    // 3. Exportar listado de CFC ordenadas de mayor a menor tamaño
    std::vector<int> ordenCFC(cfc.k);
    for (int i = 0; i < cfc.k; ++i) ordenCFC[i] = i;
    std::sort(ordenCFC.begin(), ordenCFC.end(), [&](int a, int b) {
        return tamanosCFC[a] > tamanosCFC[b];
    });

    std::ofstream csvResumen(rutaCSVResumen);
    if (csvResumen.is_open()) {
        csvResumen << "id_cfc,tamano,grado_entrada_GR,grado_salida_GR,rol\n";
        for (int id : ordenCFC) {
            int tam = tamanosCFC[id];
            int gEnt = gradoEntGR[id];
            int gSal = GR.gradoSalida(id);
            std::string rol;
            if (id == idNucleo) {
                rol = "nucleo_gigante";
            } else if (tam > 1) {
                rol = "cfc_no_trivial";
            } else if (gEnt == 0 && gSal == 0) {
                rol = "aislado";
            } else if (gEnt == 0 && gSal > 0) {
                rol = "emisor_puro";
            } else if (gEnt > 0 && gSal == 0) {
                rol = "receptor_puro";
            } else {
                rol = "intermedio_unitario";
            }
            csvResumen << id << "," << tam << "," << gEnt << "," << gSal << "," << rol << "\n";
        }
    }

    // 4. Contraste con los 42 departamentos organizativos
    if (static_cast<int>(departamentos.size()) >= n) {
        int maxDept = -1;
        for (int u = 0; u < n; ++u) {
            if (departamentos[u] > maxDept) maxDept = departamentos[u];
        }
        int numDepts = maxDept + 1;

        std::vector<int> totalPorDept(numDepts, 0);
        std::vector<int> enNucleoPorDept(numDepts, 0);
        std::vector<int> aisladosPorDept(numDepts, 0);
        std::vector<int> emisoresPorDept(numDepts, 0);
        std::vector<int> receptoresPorDept(numDepts, 0);
        std::vector<std::set<int>> cfcsPorDept(numDepts);

        std::vector<int> aristasIntraDept(numDepts, 0);
        std::vector<int> aristasInterDept(numDepts, 0);
        int totalIntra = 0;
        int totalInter = 0;

        for (int u = 0; u < n; ++u) {
            int d = departamentos[u];
            if (d < 0) continue;

            int cu = cfc.componente[u];
            totalPorDept[d]++;
            cfcsPorDept[d].insert(cu);

            if (cu == idNucleo) {
                enNucleoPorDept[d]++;
            } else if (tamanosCFC[cu] == 1) {
                if (gradoEntGR[cu] == 0 && GR.gradoSalida(cu) == 0) {
                    aisladosPorDept[d]++;
                } else if (gradoEntGR[cu] == 0) {
                    emisoresPorDept[d]++;
                } else if (GR.gradoSalida(cu) == 0) {
                    receptoresPorDept[d]++;
                }
            }

            // Comunicación intradepartamental vs interdepartamental (sin autobucles)
            for (int v : grafoReal.adyacentes(u)) {
                if (u == v) continue;
                if (departamentos[v] == d) {
                    aristasIntraDept[d]++;
                    totalIntra++;
                } else {
                    aristasInterDept[d]++;
                    totalInter++;
                }
            }
        }

        std::ofstream csvDept(rutaCSVDepartamentos);
        if (csvDept.is_open()) {
            csvDept << "departamento,miembros,en_nucleo,pct_nucleo,aislados,emisores,"
                    << "receptores,num_cfcs_distintas,aristas_intra,aristas_inter\n";
            csvDept << std::fixed << std::setprecision(2);

            for (int d = 0; d < numDepts; ++d) {
                double pct = (totalPorDept[d] > 0)
                           ? (100.0 * enNucleoPorDept[d] / totalPorDept[d])
                           : 0.0;
                csvDept << d << "," << totalPorDept[d] << "," << enNucleoPorDept[d] << ","
                        << pct << "," << aisladosPorDept[d] << "," << emisoresPorDept[d] << ","
                        << receptoresPorDept[d] << "," << cfcsPorDept[d].size() << ","
                        << aristasIntraDept[d] << "," << aristasInterDept[d] << "\n";
            }
        }

        double pctIntra = (totalIntra + totalInter > 0)
                        ? (100.0 * totalIntra / (totalIntra + totalInter))
                        : 0.0;
        std::cout << "  Aristas (sin autobucles): " << (totalIntra + totalInter)
                  << " | Intradepartamentales: " << totalIntra << " ("
                  << std::fixed << std::setprecision(2) << pctIntra << "%)"
                  << " | Interdepartamentales: " << totalInter << " ("
                  << (100.0 - pctIntra) << "%)\n";
        std::cout << "  -> Detalle por departamento exportado en '" << rutaCSVDepartamentos << "'.\n";
    }

    std::cout << "  Nodos: " << n << " | Aristas: " << grafoReal.obtenerNumAristas()
              << " | CFC (k): " << cfc.k << " (k/n=" << std::fixed << std::setprecision(4)
              << (static_cast<double>(cfc.k) / n) << ")\n";
    std::cout << "  Aristas en G_R: " << GR.obtenerNumAristas()
              << " | CFC gigante: " << tamNucleo << " nodos ("
              << std::setprecision(2) << (100.0 * tamNucleo / n) << "%)\n";
    std::cout << "  CFC no triviales (|C|>=2): " << numCFCNoTriviales
              << " | CFC unitarias: " << numCFCUnitarias << "\n";
    std::cout << "  Periferia en G_R -> Aislados: " << nodosAisladosGR
              << " | Emisores puros: " << emisoresPurosGR
              << " | Receptores puros: " << receptoresPurosGR
              << " | Otros/Intermedios: " << otrosPeriferia << "\n";
    std::cout << "  -> Resumen de CFC exportado en '" << rutaCSVResumen << "'.\n\n";
}
