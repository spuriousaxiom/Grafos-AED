#ifndef _EXPERIMENTOS_H_
#define _EXPERIMENTOS_H_

#include "GrafoDirigido.h"
#include <string>
#include <vector>

// Ejecuta pruebas automáticas de verificación (CFC, cierre, bloques, orden topológico)
bool ejecutarBateriaPruebas();

// Experimento A: Kahn lineal vs Kahn con cola vs BPP (npost) en GDA
void ejecutarExperimentoA(const GrafoDirigido* grafoReal,
                          const std::string& rutaCSV);

// Experimento B1: Cierre transitivo sobre subgrafos inducidos de Email-Eu-core
void ejecutarExperimentoB1(const GrafoDirigido& grafoReal,
                           const std::string& rutaCSV);

// Experimento B2: Análisis de sensibilidad frente a la razón k/n (n = 1000 fijo)
void ejecutarExperimentoB2(const std::string& rutaCSV);

// Experimento C: Lectura estructural de Email-Eu-core y relación con los 42 departamentos
void ejecutarExperimentoC(const GrafoDirigido& grafoReal,
                          const std::vector<int>& departamentos,
                          const std::string& rutaCSVResumen,
                          const std::string& rutaCSVDepartamentos);

#endif
