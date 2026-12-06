#!/usr/bin/env bash
# Testy poprawnosci wersji MPI, na wzor scripts/check.sh. Osobny skrypt, bo
# check.sh uruchamia tez bubble_omp, a MPI nie musi byc u wszystkich.
# Program sam konczy sie bledem przy niezerowym residuum, a tutaj dodatkowo
# sprawdzamy, ze wykonuje dokladnie tyle faz co bubble_seq.
#
# Uzycie: make bubble_seq bubble_mpi && ./scripts/check_mpi.sh
set -euo pipefail
cd "$(dirname "$0")/.."

# Test sprawdza tylko poprawnosc, wiec procesow moze byc wiecej niz rdzeni.
MPIRUN=${MPIRUN:-mpirun --oversubscribe}

phases() { cut -d, -f5; }

for n in 1 2 3 4 5 16 1000 1001 20000; do
    for seed in 1 7 2026; do
        expected=$(./bubble_seq "$n" "$seed" | phases)
        for p in 1 2 3 4 6 8; do
            got=$($MPIRUN -np "$p" ./bubble_mpi "$n" "$seed" | phases)
            if [ "$got" != "$expected" ]; then
                echo "BLAD: n=$n seed=$seed p=$p: faz $got zamiast $expected" >&2
                exit 1
            fi
        done
    done
done
echo "OK: wersja MPI poprawna, liczby faz zgodne z bubble_seq"
