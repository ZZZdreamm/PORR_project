#!/usr/bin/env bash
# Pomiary do sprawozdania: wyniki trafiaja do results/proc.csv.
# Podobnie jak dla omp, najwiekszy rozmiar jest dobrany tak, by bubble_seq trwal ponizej 2 minut.
set -euo pipefail
cd "$(dirname "$0")/.."

SIZES="100000 200000 380000"
CLASSIC_SIZES="100000 200000"
PROCS="1 2 3 4 6 8"
REPEATS=5
OUT=results/proc.csv

mkdir -p results
echo "version,n,p,seed,iterations,seconds,residual" > "$OUT"

for n in $CLASSIC_SIZES; do
    ./bubble_seq "$n" 2026 classic >> "$OUT"
done
for rep in $(seq "$REPEATS"); do
    for n in $SIZES; do
        ./bubble_seq "$n" >> "$OUT"
        for p in $PROCS; do
            ./bubble_proc "$n" "$p" >> "$OUT"
        done
    done
done
