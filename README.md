# PORR, zadanie 17: równoległe sortowanie bąbelkowe

Podział pracy i wspólne zasady: [PODZIAL_PRACY.md](PODZIAL_PRACY.md).

Dokumentacja etapu I projektu: [SPRAWOZDANIE_I.md](SPRAWOZDANIE_I.md).

```sh
make                        # bubble_seq, bubble_omp
make check                  # testy poprawności
./bubble_seq 100000         # n [seed] [classic]
./bubble_omp 100000 4       # n p [seed]
./bubble_proc 100000 4      # n p [seed]
./scripts/benchmark_omp.sh  # pomiary do results/omp.csv
./scripts/benchmark_proc.sh # pomiary do results/proc.csv
./scripts/analyze.py        # generowanie tabel i wykresów na podstawie pomiarów
```
