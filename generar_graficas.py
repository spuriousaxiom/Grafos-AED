#!/usr/bin/env python3
"""
Generación de gráficas para la Sección 6 a partir de los CSV en resultados/.
Dependencias: biblioteca estándar de Python y matplotlib.
"""

import csv
import math
import os
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.ticker as ticker

DIR_DATOS = "resultados"
DIR_FIGURAS = "figures"

plt.rcParams.update({
    "font.family": "DejaVu Sans",
    "font.size": 10,
    "axes.titlesize": 11,
    "axes.labelsize": 10,
    "legend.fontsize": 8.5,
    "xtick.labelsize": 9,
    "ytick.labelsize": 9,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "axes.grid": True,
    "grid.alpha": 0.30,
    "grid.linestyle": "--",
})


def leer_csv(nombre_fichero):
    ruta = os.path.join(DIR_DATOS, nombre_fichero)
    with open(ruta, mode="r", encoding="utf-8", newline="") as f:
        return list(csv.DictReader(f))


def formato_entero_es(x, _pos=None):
    val = int(round(x))
    if abs(val) >= 10000:
        return f"{val:,}".replace(",", " ")
    return str(val)


def formato_decimal_es(v, _pos=None):
    return f"{v:.2f}".replace(".", ",")


def buscar_cruce_log_y(serie_a, serie_b):
    """Devuelve (x_cruce, y_cruce) en escala log(y) donde serie_a cruza serie_b."""
    for i in range(len(serie_a) - 1):
        x1, ya1 = serie_a[i][0], serie_a[i][1]
        x2, ya2 = serie_a[i + 1][0], serie_a[i + 1][1]
        yb1, yb2 = serie_b[i][1], serie_b[i + 1][1]
        d1 = math.log(ya1) - math.log(yb1)
        d2 = math.log(ya2) - math.log(yb2)
        if d1 * d2 <= 0 and d1 != d2:
            t = -d1 / (d2 - d1)
            xc = x1 + t * (x2 - x1)
            yc = math.exp(math.log(ya1) + t * (math.log(ya2) - math.log(ya1)))
            return xc, yc
    return None


def grafica_exp_a():
    filas = [r for r in leer_csv("expA_orden_topologico.csv")
             if r["escenario"].startswith("GDA_")]
    series = {"Kahn_lineal": [], "Kahn_cola": [], "BPP_npost": []}
    for r in filas:
        series[r["algoritmo"]].append(
            (int(r["k"]), float(r["tiempo_ms"]), int(r["operaciones"]))
        )
    for alg in series:
        series[alg].sort(key=lambda t: t[0])

    estilos = {
        "Kahn_lineal": ("Kahn lineal $O(k^2)$", "#C0392B", "o", "-"),
        "Kahn_cola":   ("Kahn con cola $O(k+a_R)$", "#1F618D", "s", "-"),
        "BPP_npost":   (r"BPP ($\mathrm{npost}$) $O(k+a_R)$", "#1E8449", "^", "--"),
    }

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.5, 4.2))
    for alg, (etq, col, mk, ls) in estilos.items():
        ks = [t[0] for t in series[alg]]
        ts = [t[1] for t in series[alg]]
        ops_m = [t[2] / 1e6 for t in series[alg]]
        ax1.plot(ks, ts, label=etq, color=col, marker=mk, linestyle=ls,
                 linewidth=2.0, markersize=5.5)
        ax2.plot(ks, ops_m, label=etq, color=col, marker=mk, linestyle=ls,
                 linewidth=2.0, markersize=5.5)

    ax1.set_yscale("log")
    ax1.set_title("Tiempo de ejecución (GDA sintéticos)")
    ax1.set_xlabel("Número de vértices $k$")
    ax1.set_ylabel("Tiempo (ms, escala log.)")
    ax1.xaxis.set_major_formatter(ticker.FuncFormatter(formato_entero_es))
    ax1.legend(frameon=True, facecolor="white", framealpha=0.92)

    ax2.set_yscale("log")
    ax2.set_title("Operaciones básicas (GDA sintéticos)")
    ax2.set_xlabel("Número de vértices $k$")
    ax2.set_ylabel("Operaciones (millones, escala log.)")
    ax2.xaxis.set_major_formatter(ticker.FuncFormatter(formato_entero_es))
    ax2.legend(frameon=True, facecolor="white", framealpha=0.92)

    fig.tight_layout()
    fig.savefig(os.path.join(DIR_FIGURAS, "expA_orden_topologico.pdf"),
                bbox_inches="tight")
    plt.close(fig)


def grafica_exp_b1():
    filas = leer_csv("expB1_cierre_real.csv")
    algs = ["Warshall", "n_BPP", "Condensacion_Warshall", "Condensacion_Propagacion"]
    series = {a: [] for a in algs}
    for r in filas:
        series[r["algoritmo"]].append(
            (int(r["n"]), float(r["tiempo_ms"]), float(r["memoria_kb"]))
        )
    for a in series:
        series[a].sort(key=lambda t: t[0])

    estilos = {
        "Warshall":                 ("Warshall $O(n^3)$", "#C0392B", "o", "-"),
        "n_BPP":                    ("$n$-BPP $O(n(n+a))$", "#D68910", "s", "-"),
        "Condensacion_Warshall":    ("Cond. + Warshall ($G_R$)", "#1F618D", "^", "--"),
        "Condensacion_Propagacion": ("Cond. + Propagación ($G_R$)", "#1E8449", "D", "-"),
    }

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.5, 4.2))
    for alg, (etq, col, mk, ls) in estilos.items():
        ns = [t[0] for t in series[alg]]
        ts = [t[1] for t in series[alg]]
        ax1.plot(ns, ts, label=etq, color=col, marker=mk, linestyle=ls,
                 linewidth=2.0, markersize=5.5)

    ns_ticks = [t[0] for t in series["Warshall"]]
    ax1.set_yscale("log")
    ax1.set_title("Tiempo de cálculo en subgrafos $G_m$")
    ax1.set_xlabel("Número de vértices $n$")
    ax1.set_ylabel("Tiempo (ms, escala log.)")
    ax1.set_xticks(ns_ticks)
    ax1.legend(frameon=True, facecolor="white", framealpha=0.92, loc="upper left")

    mem_dir = [t[2] for t in series["Warshall"]]
    mem_cmp = [t[2] for t in series["Condensacion_Propagacion"]]
    ax2.plot(ns_ticks, mem_dir, label="Matriz completa ($n^2$ bytes)",
             color="#C0392B", marker="o", linewidth=2.0, markersize=5.5)
    ax2.plot(ns_ticks, mem_cmp, label=r"Comprimida ($T_{G_R}$ y $\pi$)",
             color="#1E8449", marker="D", linewidth=2.0, markersize=5.5)
    ax2.fill_between(ns_ticks, mem_cmp, mem_dir, color="#1E8449", alpha=0.10,
                     label="Ahorro de memoria")

    ahorro_pct = (1.0 - mem_cmp[-1] / mem_dir[-1]) * 100.0
    factor_mem = mem_dir[-1] / mem_cmp[-1]
    etq_ahorro = f"\u2212{ahorro_pct:.1f} % ({factor_mem:.1f}\u00d7)".replace(".", ",")
    ax2.annotate(
        etq_ahorro,
        xy=(ns_ticks[-1], mem_cmp[-1]),
        xytext=(ns_ticks[-2] - 80, mem_dir[-1] * 0.28),
        arrowprops=dict(arrowstyle="->", color="#1E8449", lw=1.2),
        fontsize=9, fontweight="bold", color="#1E8449",
    )

    ax2.set_title("Memoria de la estructura de consulta")
    ax2.set_xlabel("Número de vértices $n$")
    ax2.set_ylabel("Memoria (KB)")
    ax2.set_xticks(ns_ticks)
    ax2.legend(frameon=True, facecolor="white", framealpha=0.92, loc="upper left")

    fig.tight_layout()
    fig.savefig(os.path.join(DIR_FIGURAS, "expB1_cierre_real.pdf"),
                bbox_inches="tight")
    plt.close(fig)


def grafica_exp_b2():
    filas = leer_csv("expB2_sensibilidad_kn.csv")
    algs = ["Warshall", "n_BPP", "Condensacion_Warshall", "Condensacion_Propagacion"]
    series = {a: [] for a in algs}
    for r in filas:
        series[r["algoritmo"]].append((float(r["ratio_k_n"]), float(r["tiempo_ms"])))
    for a in series:
        series[a].sort(key=lambda t: t[0])

    estilos = {
        "Warshall":                 ("Warshall $O(n^3)$", "#C0392B", "o", "-"),
        "n_BPP":                    ("$n$-BPP $O(n(n+a))$", "#D68910", "s", "-"),
        "Condensacion_Warshall":    ("Cond. + Warshall ($G_R$)", "#1F618D", "^", "--"),
        "Condensacion_Propagacion": ("Cond. + Propagación ($G_R$)", "#1E8449", "D", "-"),
    }

    fig, ax = plt.subplots(figsize=(8.4, 4.6))
    for alg, (etq, col, mk, ls) in estilos.items():
        xs = [t[0] for t in series[alg]]
        ys = [t[1] for t in series[alg]]
        ax.plot(xs, ys, label=etq, color=col, marker=mk, linestyle=ls,
                linewidth=2.0, markersize=6.0)

    cruce_cw = buscar_cruce_log_y(series["Condensacion_Warshall"], series["n_BPP"])
    cruce_cp = buscar_cruce_log_y(series["Condensacion_Propagacion"], series["n_BPP"])

    if cruce_cw is not None:
        xc1, yc1 = cruce_cw
        xc1_txt = f"{xc1:.2f}".replace(".", "{,}")
        ax.scatter([xc1], [yc1], color="#2C3E50", zorder=6, s=55, marker="X")
        ax.axvline(xc1, color="#1F618D", linestyle=":", linewidth=1.2, alpha=0.8)
        ax.annotate(
            f"Cruce Cond.+Warshall vs. $n$-BPP\n($k/n \\approx {xc1_txt}$)",
            xy=(xc1, yc1),
            xytext=(xc1 + 0.08, yc1 * 5.0),
            arrowprops=dict(arrowstyle="->", color="#1F618D", lw=1.1),
            fontsize=8.5, color="#1F618D",
            bbox=dict(boxstyle="round,pad=0.25", fc="white", ec="#1F618D", alpha=0.92),
        )

    if cruce_cp is not None:
        xc2, yc2 = cruce_cp
        xc2_txt = f"{xc2:.2f}".replace(".", "{,}")
        ax.scatter([xc2], [yc2], color="#2C3E50", zorder=6, s=55, marker="X")
        ax.axvline(xc2, color="#1E8449", linestyle=":", linewidth=1.2, alpha=0.8)
        ax.annotate(
            f"Cruce Cond.+Prop. vs. $n$-BPP\n($k/n \\approx {xc2_txt}$)",
            xy=(xc2, yc2),
            xytext=(0.48, 0.38),
            arrowprops=dict(arrowstyle="->", color="#1E8449", lw=1.1),
            fontsize=8.5, color="#1E8449",
            bbox=dict(boxstyle="round,pad=0.25", fc="white", ec="#1E8449", alpha=0.92),
        )

    ax.set_yscale("log")
    ax.set_title("Sensibilidad del tiempo de cierre transitivo frente a $k/n$ ($n = 1000$)")
    ax.set_xlabel("Razón de compresión $k/n$")
    ax.set_ylabel("Tiempo (ms, escala log.)")
    ax.set_xticks([t[0] for t in series["Warshall"]])
    ax.xaxis.set_major_formatter(ticker.FuncFormatter(formato_decimal_es))
    ax.legend(frameon=True, facecolor="white", framealpha=0.92,
              loc="center right", bbox_to_anchor=(0.99, 0.62))

    fig.tight_layout()
    fig.savefig(os.path.join(DIR_FIGURAS, "expB2_sensibilidad_kn.pdf"),
                bbox_inches="tight")
    plt.close(fig)


def grafica_exp_c():
    filas_cfc = leer_csv("expC_estructura_cfc.csv")
    filas_dep = leer_csv("expC_departamentos.csv")

    conteo = {"nucleo_gigante": 0, "receptor_puro": 0, "emisor_puro": 0, "aislado": 0}
    for r in filas_cfc:
        conteo[r["rol"]] += int(r["tamano"])
    total_nodos = sum(conteo.values())

    fig, (ax1, ax2) = plt.subplots(
        1, 2, figsize=(11.0, 4.4), gridspec_kw={"width_ratios": [1.0, 1.35]}
    )

    etiquetas = ["Núcleo gigante\n(1 CFC)", "Receptores\npuros", "Emisores\npuros", "Aislados"]
    valores = [
        conteo["nucleo_gigante"],
        conteo["receptor_puro"],
        conteo["emisor_puro"],
        conteo["aislado"],
    ]
    colores = ["#1F618D", "#5DADE2", "#D68910", "#7F8C8D"]
    barras = ax1.bar(etiquetas, valores, color=colores, width=0.62,
                     edgecolor="#2C3E50", linewidth=0.6)
    for b, val in zip(barras, valores):
        pct = 100.0 * val / total_nodos
        ax1.text(
            b.get_x() + b.get_width() / 2.0, val + 16,
            f"{val}\n({pct:.1f} %)".replace(".", ","),
            ha="center", va="bottom", fontsize=8.5, fontweight="bold",
        )
    ax1.set_ylim(0, max(valores) * 1.18)
    ax1.set_ylabel("Número de vértices")
    ax1.set_title("Distribución de nodos por rol estructural en $G_R$")
    ax1.grid(axis="x", visible=False)

    deps_top = sorted(filas_dep, key=lambda r: int(r["miembros"]), reverse=True)[:12]
    deps_top.reverse()
    ys = [f"Dept. {r['departamento']}" for r in deps_top]
    en_nuc = [int(r["en_nucleo"]) for r in deps_top]
    rec = [int(r["receptores"]) for r in deps_top]
    emi = [int(r["emisores"]) for r in deps_top]
    ais = [int(r["aislados"]) for r in deps_top]

    ax2.barh(ys, en_nuc, color="#1F618D", label="En núcleo gigante")
    ax2.barh(ys, rec, left=en_nuc, color="#5DADE2", label="Receptores puros")
    left_e = [a + b for a, b in zip(en_nuc, rec)]
    ax2.barh(ys, emi, left=left_e, color="#D68910", label="Emisores puros")
    left_a = [a + b for a, b in zip(left_e, emi)]
    ax2.barh(ys, ais, left=left_a, color="#7F8C8D", label="Aislados")

    max_m = max(int(r["miembros"]) for r in deps_top)
    for idx, r in enumerate(deps_top):
        tot = int(r["miembros"])
        pct = float(r["pct_nucleo"])
        ax2.text(tot + 1.5, idx, f"{pct:.1f} %".replace(".", ","),
                 va="center", ha="left", fontsize=8, color="#2C3E50")

    ax2.set_xlim(0, max_m * 1.17)
    ax2.set_xlabel("Miembros del departamento (% integrado en el núcleo)")
    ax2.set_title("Integración en el núcleo (12 departamentos mayores)")
    ax2.grid(axis="y", visible=False)
    ax2.legend(frameon=True, facecolor="white", framealpha=0.92,
               loc="lower right", fontsize=8)

    fig.tight_layout()
    fig.savefig(os.path.join(DIR_FIGURAS, "expC_estructura_email.pdf"),
                bbox_inches="tight")
    plt.close(fig)


def main():
    os.makedirs(DIR_FIGURAS, exist_ok=True)
    grafica_exp_a()
    grafica_exp_b1()
    grafica_exp_b2()
    grafica_exp_c()
    print(f"Gráficas generadas correctamente en '{DIR_FIGURAS}/'.")


if __name__ == "__main__":
    main()
