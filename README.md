# PORR, zadanie 17: równoległe sortowanie bąbelkowe

Podział pracy i wspólne zasady: [PODZIAL_PRACY.md](PODZIAL_PRACY.md).

```sh
make                       # bubble_seq, bubble_omp
make check                 # testy poprawności
./bubble_seq 100000        # n [seed] [classic]
./bubble_omp 100000 4      # n p [seed]
./scripts/benchmark.sh     # pomiary do results/omp.csv (ok. 40 min)
./scripts/analyze.py results/omp.csv omp
```
