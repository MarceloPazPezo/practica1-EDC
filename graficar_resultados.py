#!/usr/bin/env python3
import argparse
import csv
import os
from collections import defaultdict

import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter


def leer_csv_resultados(path_csv):
    """
    Lee resultados.csv generado por:
      ./practica run data 10000 > resultados.csv

    Soporta ambos encabezados:
    - CSV: file,n,structure,size_mb,avg_sum_us,checksum
    - file,n,structure,size_mb,avg_sum_us,checksum
    """
    lineas = []
    with open(path_csv, "r", encoding="utf-8") as f:
        for linea in f:
            s = linea.strip()
            if not s:
                continue
            if s.startswith("CSV:"):
                s = s.replace("CSV:", "", 1).strip()
            lineas.append(s)

    if not lineas:
        raise ValueError(f"Archivo vacio: {path_csv}")

    reader = csv.DictReader(lineas)
    filas = []
    for row in reader:
        try:
            checksum_raw = row.get("checksum", "")
            checksum_val = int(checksum_raw) if checksum_raw not in (None, "") else 0
            filas.append(
                {
                    "file": row["file"],
                    "n": int(row["n"]),
                    "structure": row["structure"],
                    "size_mb": float(row["size_mb"]),
                    "avg_sum_us": float(row["avg_sum_us"]),
                    "checksum": checksum_val,
                }
            )
        except (KeyError, TypeError, ValueError) as e:
            raise ValueError(f"Fila invalida en CSV: {row}") from e

    if not filas:
        raise ValueError(f"No hay filas validas en: {path_csv}")
    return filas


def normalizar_nombre_estructura(nombre):
    if "bit_vector" in nombre:
        return "bit_vector"
    if "rrr_vector" in nombre:
        return "rrr_vector"
    if "sd_vector" in nombre:
        return "sd_vector"
    return nombre


def promediar_por_estructura_y_n(filas):
    """
    Si hay mas de una fila por (estructura, n), promedia size_mb y avg_sum_us.
    """
    acc = defaultdict(lambda: {"size_mb": 0.0, "avg_sum_us": 0.0, "count": 0})
    for r in filas:
        key = (normalizar_nombre_estructura(r["structure"]), r["n"])
        acc[key]["size_mb"] += r["size_mb"]
        acc[key]["avg_sum_us"] += r["avg_sum_us"]
        acc[key]["count"] += 1

    out = []
    for (estructura, n), v in acc.items():
        out.append(
            {
                "structure": estructura,
                "n": n,
                "size_mb": v["size_mb"] / v["count"],
                "avg_sum_us": v["avg_sum_us"] / v["count"],
            }
        )
    return out


def etiquetas_potencias_de_dos(val, _):
    if val <= 0:
        return ""
    e = round(val).bit_length() - 1
    if 2**e == int(round(val)):
        return fr"$2^{{{e}}}$"
    return f"{int(val)}"


def graficar(filas_promedio, out_dir, titulo_extra=""):
    os.makedirs(out_dir, exist_ok=True)

    # Estilo sobrio para informe academico, pensado para ocupar ancho completo.
    plt.rcParams.update(
        {
            "figure.dpi": 140,
            "savefig.dpi": 300,
            "font.size": 12,
            "axes.titlesize": 14,
            "axes.labelsize": 12,
            "legend.fontsize": 11,
            "xtick.labelsize": 11,
            "ytick.labelsize": 11,
            "axes.spines.top": False,
            "axes.spines.right": False,
        }
    )

    orden = ["bit_vector", "rrr_vector", "sd_vector"]
    colores = {
        "bit_vector": "#1f77b4",
        "rrr_vector": "#ff7f0e",
        "sd_vector": "#2ca02c",
    }
    marcadores = {"bit_vector": "o", "rrr_vector": "s", "sd_vector": "D"}
    etiquetas = {
        "bit_vector": "bit_vector",
        "rrr_vector": "rrr_vector",
        "sd_vector": "sd_vector",
    }

    por_estructura = defaultdict(list)
    for r in filas_promedio:
        por_estructura[r["structure"]].append(r)

    for estructura in por_estructura:
        por_estructura[estructura].sort(key=lambda x: x["n"])

    # Eje x compartido para ticks consistentes.
    todos_n = sorted({r["n"] for r in filas_promedio})

    # Grafico 1: tamano.
    fig1, ax1 = plt.subplots(figsize=(9.2, 5.6))
    for estructura in orden:
        if estructura not in por_estructura:
            continue
        datos = por_estructura[estructura]
        xs = [d["n"] for d in datos]
        ys = [d["size_mb"] for d in datos]
        ax1.plot(
            xs,
            ys,
            marker=marcadores.get(estructura, "o"),
            markersize=6.5,
            linewidth=2.4,
            color=colores.get(estructura),
            label=etiquetas.get(estructura, estructura),
        )
    ax1.set_xticks(todos_n)
    ax1.xaxis.set_major_formatter(FuncFormatter(etiquetas_potencias_de_dos))
    ax1.set_xlabel(r"Tamano de entrada $n$")
    ax1.set_ylabel("Tamano total (MB)")
    ax1.set_title("Uso de memoria por estructura" + (f" - {titulo_extra}" if titulo_extra else ""))
    ax1.grid(True, linestyle="--", linewidth=0.7, alpha=0.45)
    ax1.legend(loc="best", frameon=False)
    fig1.tight_layout(pad=1.2)

    out_mem_pdf = os.path.join(out_dir, "grafico_memoria.pdf")
    out_mem_png = os.path.join(out_dir, "grafico_memoria.png")
    out_mem_pgf = os.path.join(out_dir, "grafico_memoria.pgf")
    fig1.savefig(out_mem_pdf, bbox_inches="tight")
    fig1.savefig(out_mem_png, bbox_inches="tight")
    try:
        fig1.savefig(out_mem_pgf, bbox_inches="tight")
    except Exception:
        pass
    plt.close(fig1)

    # Grafico 2: tiempo promedio.
    fig2, ax2 = plt.subplots(figsize=(9.2, 5.6))
    for estructura in orden:
        if estructura not in por_estructura:
            continue
        datos = por_estructura[estructura]
        xs = [d["n"] for d in datos]
        ys = [d["avg_sum_us"] for d in datos]
        ax2.plot(
            xs,
            ys,
            marker=marcadores.get(estructura, "o"),
            markersize=6.5,
            linewidth=2.4,
            color=colores.get(estructura),
            label=etiquetas.get(estructura, estructura),
        )
    ax2.set_xticks(todos_n)
    ax2.xaxis.set_major_formatter(FuncFormatter(etiquetas_potencias_de_dos))
    ax2.set_xlabel(r"Tamano de entrada $n$")
    ax2.set_ylabel(r"Tiempo promedio de $\mathrm{sum}(i)$ ($\mu s$)")
    ax2.set_title("Tiempo de consulta por estructura" + (f" - {titulo_extra}" if titulo_extra else ""))
    ax2.grid(True, linestyle="--", linewidth=0.7, alpha=0.45)
    ax2.legend(loc="best", frameon=False)
    fig2.tight_layout(pad=1.2)

    out_t_pdf = os.path.join(out_dir, "grafico_tiempo.pdf")
    out_t_png = os.path.join(out_dir, "grafico_tiempo.png")
    out_t_pgf = os.path.join(out_dir, "grafico_tiempo.pgf")
    fig2.savefig(out_t_pdf, bbox_inches="tight")
    fig2.savefig(out_t_png, bbox_inches="tight")
    try:
        fig2.savefig(out_t_pgf, bbox_inches="tight")
    except Exception:
        pass
    plt.close(fig2)

    # Snippet para pegar en LaTeX.
    tex_path = os.path.join(out_dir, "figuras_practica.tex")
    with open(tex_path, "w", encoding="utf-8") as f:
        f.write(
            "\\begin{figure}[ht]\\centering\n"
            "\\includegraphics[width=\\linewidth]{grafico_memoria.pdf}\n"
            "\\caption{Uso de memoria (MB) de cada estructura.}\n"
            "\\label{fig:memoria-practica}\n"
            "\\end{figure}\n\n"
            "\\begin{figure}[ht]\\centering\n"
            "\\includegraphics[width=\\linewidth]{grafico_tiempo.pdf}\n"
            "\\caption{Tiempo promedio de consulta $\\mathrm{sum}(i)$ en microsegundos.}\n"
            "\\label{fig:tiempo-practica}\n"
            "\\end{figure}\n"
        )

    print(f"Graficos generados: {out_mem_pdf}, {out_t_pdf}, {out_mem_png}, {out_t_png}")
    print(f"Snippet LaTeX: {tex_path}")


def main():
    parser = argparse.ArgumentParser(description="Graficar resultados de practica.cpp (listos para LaTeX)")
    parser.add_argument("csv", nargs="?", default="resultados.csv", help="Ruta a resultados.csv (por defecto: resultados.csv)")
    parser.add_argument("--out-dir", default=".", help="Carpeta de salida para los graficos")
    parser.add_argument("--titulo", default="", help="Texto extra opcional para titulo")
    args = parser.parse_args()

    filas = leer_csv_resultados(args.csv)
    filas_promedio = promediar_por_estructura_y_n(filas)
    graficar(filas_promedio, args.out_dir, args.titulo)


if __name__ == "__main__":
    main()
