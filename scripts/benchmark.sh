#!/usr/bin/env bash
# Pomiary do sprawozdania: wyniki trafiaja do results/omp.csv.
# Najwiekszy rozmiar jest dobrany tak, by bubble_seq trwal ponizej 2 minut.
set -euo pipefail
cd "$(dirname "$0")/.."

SIZES="100000 200000 380000"
CLASSIC_SIZES="100000 200000"  # dla 380000 wariant klasyczny przekracza 2 minuty
THREADS="1 2 3 4 6 8"
REPEATS=5
OUT=results/omp.csv

export OMP_WAIT_POLICY=active

mkdir -p results
echo "version,n,p,seed,iterations,seconds,residual" > "$OUT"

for n in $CLASSIC_SIZES; do
    ./bubble_seq "$n" 2026 classic >> "$OUT"
done
for rep in $(seq "$REPEATS"); do
    for n in $SIZES; do
        ./bubble_seq "$n" >> "$OUT"
        for p in $THREADS; do
            ./bubble_omp "$n" "$p" >> "$OUT"
        done
    done
done
