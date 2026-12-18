# Descomposición en CFC y aceleración del cierre transitivo en grafos dirigidos

Proyecto desarrollado para la actividad del **Tema 4** de la asignatura **Algoritmos y Estructuras de Datos I** (Grado en Ingeniería Informática, Facultad de Informática, Universidad de Murcia — Curso 2026/2027).

**Autores:** Andrés González Sánchez y José Luis Serrano Ware.

---

## Descripción del proyecto

Este repositorio contiene la implementación en C++17, los conjuntos de datos, la batería de pruebas de verificación, los resultados experimentales en formato `.csv` y el script de visualización en Python que respaldan la memoria del trabajo.

El estudio analiza cómo la descomposición en **componentes fuertemente conexas (CFC)** y la construcción del **grafo reducido G<sub>R</sub>** permiten acelerar el cálculo del cierre transitivo y reducir el consumo de memoria de consulta frente a los algoritmos clásicos directos, evaluando además tres variantes de ordenación topológica sobre grafos dirigidos acíclicos (GDA) y estudiando la estructura real de la red de correo institucional **Email-Eu-core**.

### Algoritmos implementados (C++17, solo biblioteca estándar)

- **Descomposición en CFC y construcción de G<sub>R</sub>:** doble BPP sobre G y su grafo invertido G' (algoritmo de R. Tarjan) con eliminación de aristas paralelas en O(n + a).
- **Ordenación topológica sobre GDA:**
  - Algoritmo de Kahn con búsqueda lineal — O(k²).
  - Algoritmo de Kahn con cola FIFO — O(k + a<sub>R</sub>).
  - Ordenación mediante BPP y numeración posterior `npost` — O(k + a<sub>R</sub>).
- **Cierre transitivo estricto (TG⁺):**
  - Algoritmo de Warshall clásico — O(n³), memoria O(n²).
  - n recorridos BPP sobre listas de adyacencia — O(n(n + a)), memoria O(n²).
  - Condensación en G<sub>R</sub> + Warshall sobre G<sub>R</sub> — O(n + a + k³), memoria O(n + k²).
  - Condensación en G<sub>R</sub> + propagación booleana en orden topológico inverso — O(n + a + k(k + a<sub>R</sub>)), memoria O(n + k²).
- **Verificación automática:** comprobación casilla por casilla de la igualdad exacta de TG⁺ entre los cuatro algoritmos (incluidos los autobucles en CFC unitarias), comprobación de la forma triangular superior por bloques y validación de cada orden topológico.

---

## Estructura del repositorio

```text
proyecto_grafos_def/
├── Makefile                                # Compilación, pruebas, experimentos y gráficas
├── README.md                               # Documentación del repositorio
├── generar_graficas.py                     # Script en Python para generar las figuras PDF
├── datos/                                  # Dataset real Email-Eu-core (SNAP)
│   ├── email-Eu-core.txt                   # 1005 vértices, 25 571 aristas dirigidas
│   └── email-Eu-core-department-labels.txt # Etiquetas de los 42 departamentos
├── source/                                 # Código fuente modular en C++17
│   ├── GrafoDirigido.h / .cpp              # Clase GrafoDirigido (listas de adyacencia y carga)
│   ├── AlgoritmosGrafos.h / .cpp           # CFC, G_R, orden topológico, cierre transitivo y tests
│   ├── Generadores.h / .cpp                # Generador xorshift64 determinista y familias sintéticas
│   ├── Experimentos.h / .cpp               # Batería de pruebas y Experimentos A, B1, B2 y C
│   └── main.cpp                            # Punto de entrada y opciones de línea de órdenes
├── resultados/                             # Ficheros CSV exportados por make run
│   ├── expA_orden_topologico.csv
│   ├── expB1_cierre_real.csv
│   ├── expB2_sensibilidad_kn.csv
│   ├── expC_estructura_cfc.csv
│   └── expC_departamentos.csv
└── figures/                                # Gráficas vectoriales PDF generadas desde los CSV
    ├── expA_orden_topologico.pdf
    ├── expB1_cierre_real.pdf
    ├── expB2_sensibilidad_kn.pdf
    └── expC_estructura_email.pdf
```

---

## Requisitos y dependencias

### 1. Para compilar y ejecutar el programa en C++ (obligatorio)

- Compilador `g++` con soporte para C++17 (probado con g++ 15.2.0 en Ubuntu Linux).
- Herramienta `make`.
- No se requiere ninguna librería externa de C++: el proyecto usa exclusivamente la biblioteca estándar (STL).

En Ubuntu / Debian, si no están instalados:

```bash
sudo apt update
sudo apt install -y g++ make
```

### 2. Para regenerar las gráficas en PDF (opcional)

Las figuras ya se incluyen generadas en `figures/`. Solo es necesario instalar estas dependencias si se desea ejecutar `make graficas` para volver a crearlas a partir de los `.csv`:

- `python3` (biblioteca estándar: `csv`, `math`, `os`).
- `matplotlib`.

En Ubuntu / Debian:

```bash
sudo apt update
sudo apt install -y python3 python3-matplotlib
```

---

## Compilación y ejecución

Todas las órdenes deben ejecutarse desde la raíz del repositorio (`proyecto_grafos_def/`).

### Flujo rápido con Makefile

```bash
# 1. Compilar (con -std=c++17 -O2 -Wall -Wextra -Wpedantic) y pasar las pruebas unitarias
make test

# 2. Ejecutar las pruebas y los cuatro experimentos completos (regenera los CSV en resultados/)
make run

# 3. (Opcional) Regenerar las 4 gráficas PDF en figures/ a partir de resultados/
make graficas

# 4. Limpiar ficheros objeto y el ejecutable compilado
make clean
```

### Ejecución selectiva por experimento

Una vez compilado el ejecutable (`make`), también se puede lanzar cada experimento por separado:

```bash
./estudio_grafos --help   # Muestra todas las opciones disponibles
./estudio_grafos --test   # Solo batería de verificación (grafo manual + sintético)
./estudio_grafos --expA   # Solo Experimento A (ordenación topológica en GDA)
./estudio_grafos --expB1  # Solo Experimento B1 (cierre transitivo en Email-Eu-core)
./estudio_grafos --expB2  # Solo Experimento B2 (sensibilidad respecto a k/n, n = 1000)
./estudio_grafos --expC   # Solo Experimento C (estructura de CFC y 42 departamentos)
```

---

## Reproducibilidad y ejemplo de salida

Los generadores sintéticos (`source/Generadores.cpp`) utilizan un generador pseudoaleatorio propio (xorshift64) con semillas fijas y el algoritmo de Fisher–Yates, y los subgrafos de Email-Eu-core se extraen mediante prefijos deterministas de vértices. De este modo, las topologías, el número de operaciones, la memoria de consulta y las verificaciones son idénticos en cualquier máquina (variando únicamente los tiempos medidos según el procesador).

Ejemplo de salida obtenida con `make test`:

```text
=== Bateria de pruebas de verificacion ===
  [Test 1 - Grafo manual 8 nodos] CFC=OK | Cierre=OK | Bloques=OK | OrdenTop=OK | DeteccionCiclo=OK
  [Test 2 - Sintetico n=120, k=30] kExacto=OK | Cierre=OK | Bloques=OK
  -> TODAS LAS PRUEBAS SUPERADAS.
```

### Resumen de resultados de referencia

Resultados al ejecutar `make run` (Intel Core i7-13620H, Ubuntu Linux, g++ 15.2.0 `-O2`):

- **Experimento A** (`expA_orden_topologico.csv`): en k = 10 000 (a<sub>R</sub> = 49 985), Kahn lineal tarda **96,88 ms** (50 104 970 op.), frente a **0,31 ms** de Kahn con cola (119 970 op.) y **0,27 ms** de BPP mediante `npost` (79 985 op.). Todas las ordenaciones verifican `valido=1`.
- **Experimento B1** (`expB1_cierre_real.csv`): en Email-Eu-core completo (n = 1005, k = 203, k/n = 0,2020), Condensación + Propagación calcula el cierre en **1,30 ms** frente a 54,22 ms de n-BPP (**41,9×**) y 696,40 ms de Warshall (**537,6×**), reduciendo la memoria de consulta de 986,35 KB a 45,94 KB (**−95,34 %**). Todos los casos verifican `verificado=1`.
- **Experimento B2** (`expB2_sensibilidad_kn.csv`): con n = 1000 fijo y k/n ∈ {0,10; 0,25; 0,50; 0,75; 1,00}, Condensación + Warshall se cruza con n-BPP entre k/n = 0,10 y 0,25, mientras que Condensación + Propagación mantiene la ventaja hasta k/n ≈ 0,81–0,82. Todos los casos verifican `verificado=1`.
- **Experimento C** (`expC_estructura_cfc.csv` y `expC_departamentos.csv`): la red real presenta un único núcleo gigante de **803 nodos (79,90 %)** y **202 CFC unitarias** periféricas (162 receptores puros, 21 emisores puros y 19 aislados), con un **65,32 %** de aristas interdepartamentales frente a un **34,68 %** intradepartamentales.

---

## Fuente del conjunto de datos real

**Email-Eu-core:** Stanford Network Analysis Project (SNAP).

- Leskovec, J., Kleinberg, J., y Faloutsos, C. (2007). *Graph evolution: Densification and shrinking diameters*. ACM TKDD 1(1).
- Yin, H., Benson, A. R., Leskovec, J., y Gleich, D. F. (2017). *Local higher-order graph clustering*. ACM SIGKDD.
