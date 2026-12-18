#include "AlgoritmosGrafos.h"
#include "Experimentos.h"
#include "GrafoDirigido.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

void mostrarUso(const char* nombrePrograma) {
    std::cout << "Uso: " << nombrePrograma << " [opcion]\n"
              << "Opciones:\n"
              << "  (sin argumentos)  Ejecuta las pruebas y todos los experimentos (A, B1, B2, C)\n"
              << "  --test            Ejecuta unicamente la bateria de verificacion\n"
              << "  --expA            Ejecuta unicamente el Experimento A (ordenacion topologica)\n"
              << "  --expB1           Ejecuta unicamente el Experimento B1 (cierre en Email-Eu-core)\n"
              << "  --expB2           Ejecuta unicamente el Experimento B2 (sensibilidad k/n)\n"
              << "  --expC            Ejecuta unicamente el Experimento C (estructura y departamentos)\n"
              << "  --help            Muestra esta ayuda\n";
}

} // namespace anónimo

int main(int argc, char* argv[]) {
    std::string modo = "todo";
    if (argc >= 2) {
        modo = argv[1];
    }

    if (modo == "--help" || modo == "-h") {
        mostrarUso(argv[0]);
        return 0;
    }

    // Rutas por defecto del proyecto
    const std::string rutaAristas = "datos/email-Eu-core.txt";
    const std::string rutaDept    = "datos/email-Eu-core-department-labels.txt";

    if (modo == "--test" || modo == "todo") {
        if (!ejecutarBateriaPruebas()) {
            return 1;
        }
        if (modo == "--test") {
            return 0;
        }
    }

    // Cargar dataset real si el experimento elegido lo requiere
    GrafoDirigido grafoReal;
    std::vector<int> departamentos;
    bool realCargado = false;

    if (modo == "todo" || modo == "--expA" || modo == "--expB1" || modo == "--expC") {
        bool deptOk = GrafoDirigido::cargarDepartamentos(rutaDept, departamentos);
        int nFijo = deptOk ? static_cast<int>(departamentos.size()) : 1005;

        if (GrafoDirigido::cargarDesdeFichero(rutaAristas, nFijo, grafoReal)) {
            realCargado = true;
            std::cout << "Dataset real cargado: " << grafoReal.numVertices()
                      << " nodos, " << grafoReal.obtenerNumAristas() << " aristas.\n\n";
        } else {
            std::cout << "Aviso: no se encontraron los ficheros de Email-Eu-core en 'datos/'.\n"
                      << "Coloque 'email-Eu-core.txt' y 'email-Eu-core-department-labels.txt' "
                      << "en la carpeta 'datos/' para ejecutar B1, C y la parte real de A.\n\n";
        }
    }

    if (modo == "todo" || modo == "--expA") {
        ejecutarExperimentoA(realCargado ? &grafoReal : nullptr,
                             "resultados/expA_orden_topologico.csv");
    }

    if (modo == "todo" || modo == "--expB1") {
        if (realCargado) {
            ejecutarExperimentoB1(grafoReal, "resultados/expB1_cierre_real.csv");
        } else {
            std::cerr << "Experimento B1 omitido: falta el dataset Email-Eu-core.\n\n";
        }
    }

    if (modo == "todo" || modo == "--expB2") {
        ejecutarExperimentoB2("resultados/expB2_sensibilidad_kn.csv");
    }

    if (modo == "todo" || modo == "--expC") {
        if (realCargado) {
            ejecutarExperimentoC(grafoReal, departamentos,
                                 "resultados/expC_estructura_cfc.csv",
                                 "resultados/expC_departamentos.csv");
        } else {
            std::cerr << "Experimento C omitido: falta el dataset Email-Eu-core.\n\n";
        }
    }

    return 0;
}
