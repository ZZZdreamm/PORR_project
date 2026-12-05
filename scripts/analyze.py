#!/usr/bin/env python3
"""Liczy przyspieszenia S(n, p) = T(n, 1) / T(n, p) z plikow CSV z pomiarami.

Uzycie:
  scripts/analyze.py                        # przetwarza wszystkie CSV z results/
  scripts/analyze.py results/omp.csv omp    # jeden plik (jak poprzednio)

T(n, 1) to najkrotszy czas bubble_seq, a T(n, p) najkrotszy czas danej wersji:
zaklocenia od systemu moga pomiar tylko wydluzyc.
Wynik: results/<wersja>_tabela.md oraz results/<wersja>_przyspieszenie.png.
"""
import csv
import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

SERIES_COLORS = ["#2a78d6", "#eb6834", "#1baf7a", "#eda100"]
TEXT = "#0b0b0b"
MUTED = "#52514e"
GRID = "#e5e4e0"

XLABELS = {
    "omp":  "Liczba watkow p",
    "proc": "Liczba procesow p",
    "mpi":  "Liczba procesow p",
}
XLABEL_DEFAULT = "p"


def load_best_times(path, version):
    """Zwraca {(n, p): najkrotszy czas} dla podanej wersji."""
    samples = {}
    with open(path, newline="") as f:
        for row in csv.DictReader(f):
            if row["version"] == version:
                key = (int(row["n"]), int(row["p"]))
                samples.setdefault(key, []).append(float(row["seconds"]))
    return {key: min(times) for key, times in samples.items()}


def format_pl(value, digits):
    return f"{value:.{digits}f}".replace(".", ",")


def write_table(path, version, parallel, sequential, classic):
    sizes = sorted(sequential)
    threads = sorted({p for _, p in parallel})
    header = "| p | " + " | ".join(f"T(n={n}) [s] | S(n={n})" for n in sizes) + " |"
    lines = [header, "|" + "---|" * (1 + 2 * len(sizes))]
    lines.append(
        "| seq | "
        + " | ".join(f"{format_pl(sequential[n], 2)} | 1,00" for n in sizes)
        + " |"
    )
    for p in threads:
        cells = []
        for n in sizes:
            t = parallel[(n, p)]
            cells.append(f"{format_pl(t, 2)} | {format_pl(sequential[n] / t, 2)}")
        lines.append(f"| {p} | " + " | ".join(cells) + " |")
    lines.append("")
    lines.append("| n | T klasyczny [s] | T bazowy [s] | klasyczny / bazowy |")
    lines.append("|---|---|---|---|")
    for n in sorted(classic):
        lines.append(
            f"| {n} | {format_pl(classic[n], 2)} | {format_pl(sequential[n], 2)} "
            f"| {format_pl(classic[n] / sequential[n], 2)} |"
        )
    path.write_text("\n".join(lines) + "\n")


def plot_speedup(path, version, parallel, sequential):
    sizes = sorted(sequential)
    threads = sorted({p for _, p in parallel})
    fig, ax = plt.subplots(figsize=(7.5, 5), dpi=160)

    ax.plot(threads, threads, color=MUTED, linewidth=1, linestyle="--", label="idealne S = p")
    for color, n in zip(SERIES_COLORS, sizes):
        speedups = [sequential[n] / parallel[(n, p)] for p in threads]
        ax.plot(threads, speedups, color=color, linewidth=2, marker="o", markersize=6,
                markeredgecolor="white", markeredgewidth=1, label=f"n = {n}")

    ax.set_xlabel(XLABELS.get(version, XLABEL_DEFAULT), color=TEXT)
    ax.set_ylabel("Przyspieszenie S(n, p)", color=TEXT)
    ax.set_xticks(threads)
    ax.set_xlim(left=0.8)
    ax.set_ylim(bottom=0)
    ax.grid(True, color=GRID, linewidth=0.8)
    ax.set_axisbelow(True)
    ax.tick_params(colors=MUTED, length=0)
    for side in ("top", "right", "left", "bottom"):
        ax.spines[side].set_visible(False)
    ax.legend(frameon=False, labelcolor=TEXT)
    fig.tight_layout()
    fig.savefig(path)
    plt.close(fig)


def process(csv_path, version):
    sequential = {n: t for (n, _), t in load_best_times(csv_path, "seq").items()}
    if not sequential:
        print(f"Pomijam {csv_path.name}: brak wierszy 'seq'")
        return
    classic = {n: t for (n, _), t in load_best_times(csv_path, "classic").items()}
    parallel = load_best_times(csv_path, version)
    if not parallel:
        print(f"Pomijam {csv_path.name}: brak wierszy '{version}'")
        return

    table_path = csv_path.parent / f"{version}_tabela.md"
    plot_path  = csv_path.parent / f"{version}_przyspieszenie.png"
    write_table(table_path, version, parallel, sequential, classic)
    plot_speedup(plot_path, version, parallel, sequential)
    print(f"{version}: {table_path.name}, {plot_path.name}")


def main():
    if len(sys.argv) == 1:
        results_dir = Path(__file__).parent.parent / "results"
        csv_files = sorted(results_dir.glob("*.csv"))
        if not csv_files:
            sys.exit("Brak plikow CSV w results/")
        for csv_path in csv_files:
            process(csv_path, csv_path.stem)
    elif len(sys.argv) == 3:
        process(Path(sys.argv[1]), sys.argv[2])
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
