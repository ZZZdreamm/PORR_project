# PORR, zadanie 17: podział pracy

Sortowanie bąbelkowe w C, zespół 4-osobowy. Zgodnie z zasadą 3 każda osoba odpowiada za jedno narzędzie.

| Część | Osoba | Narzędzie | Termin | Stan |
|---|---|---|---|---|
| I-A | Osoba 1 | wersja sekwencyjna, kod wspólny, **wątki (OpenMP)** | 8 XII 2026 | gotowe |
| I-B | Osoba 2 | **procesy współbieżne** (`fork` + pamięć dzielona) | 8 XII 2026 | gotowe |
| II-A | Osoba 3 | **przesyłanie komunikatów (MPI)** | 12 I 2027 | do zrobienia |
| II-B | Osoba 4 | **GPGPU (OpenCL)** | 12 I 2027 | do zrobienia |

Sprawozdanie po każdym etapie obejmuje obie części tego etapu, więc obie osoby przygotowują je razem. Każda dostarcza opis swojej wersji, tabelę i wykres.

## Wspólna podstawa (obowiązuje wszystkich)

Wszystkie wersje wywodzą się z funkcji `bubble_sort_oddeven()` w [src/bubble_seq.c](src/bubble_seq.c) (zasada 6). Jest to sortowanie bąbelkowe odd-even (*brick sort*): fazy naprzemiennie porównują pary `(0,1), (2,3), ...` oraz `(1,2), (3,4), ...`. Pary w jednej fazie są rozłączne, więc można je przetwarzać równolegle. Klasyczne sortowanie bąbelkowe tego nie umożliwia, bo każdy krok zależy od poprzedniego.

Każda wersja musi:

1. Korzystać z `generate_data()`, `residual_norm()` i `report_result()` z [src/common.h](src/common.h). Dzięki temu wszyscy sortują identyczne dane i tak samo sprawdzają wynik. Wersje na CPU wykonują fazy przez `bubble_phase()`, a pary dzielą przez `pair_start()`. Nie wolno kopiować tej pętli do własnego pliku ani usuwać flag wyrównania z `Makefile`: ten sam kod pod innym adresem działał u nas nawet o 15% szybciej lub wolniej, co fałszowało przyspieszenia.
2. Stosować kryterium Cauchy'ego: koniec po `CAUCHY_CALM_PHASES` kolejnych fazach z normą różnicy nie większą niż `CAUCHY_EPS` (zasada 7). Służy do tego `cauchy_update()`.
3. Wypisywać wynik przez `report_result()`, czyli wiersz CSV `version,n,p,seed,iterations,seconds,residual`. Mierzony jest sam czas sortowania, bez generowania danych i sprawdzania wyniku.
4. Działać dla tych samych rozmiarów co w [scripts/benchmark.sh](scripts/benchmark.sh): n = 100000, 200000, 380000. Dla n = 380000 wersja sekwencyjna trwa poniżej 2 minut na komputerze pomiarowym. Jeśli pomiary odbywają się na innej maszynie, trzeba na niej powtórzyć pomiar `bubble_seq` i w razie potrzeby zmniejszyć n.
5. Liczyć przyspieszenie względem czasu `bubble_seq`, a nie własnej wersji z p = 1. Tabelę i wykres tworzy `scripts/analyze.py <plik.csv> <wersja>`. Plik CSV musi zawierać też wiersze `seq` i `classic` z tej samej maszyny.
6. Dawać tę samą liczbę faz co `bubble_seq` dla każdego p. To najprostszy test poprawności, a nową wersję wystarczy dopisać do [scripts/check.sh](scripts/check.sh).

Kod jest proceduralny, bez obiektów (zasada 2). Zmiany w `common.h` i `common.c` trzeba uzgadniać z całym zespołem, bo wpływają na wszystkie wyniki.

## I-A: sekwencyjna + OpenMP (Osoba 1)

Gotowe: [src/bubble_seq.c](src/bubble_seq.c), [src/bubble_omp.c](src/bubble_omp.c), [src/common.c](src/common.c), skrypty i wyniki w [results/](results/). Opis do sprawozdania: część A w [SPRAWOZDANIE_I.md](SPRAWOZDANIE_I.md).

## I-B: procesy współbieżne (Osoba 2)

Plik: `src/bubble_proc.c`, wersja `proc`. Gotowe: [src/bubble_proc.c](src/bubble_proc.c), wyniki w [results/](results/). Opis do sprawozdania: część B w [SPRAWOZDANIE_I.md](SPRAWOZDANIE_I.md).

- Tablica i zmienne sterujące w pamięci dzielonej: `mmap` z `MAP_SHARED | MAP_ANONYMOUS`, tworzona przed `fork()`.
- Synchronizacja faz: bariera cykliczna z `pthread_mutex_t` i `pthread_cond_t`, oba z atrybutem `PTHREAD_PROCESS_SHARED` (równoważnik `pthread_barrier_t PTHREAD_PROCESS_SHARED`, który nie jest dostępny na macOS).
- Podział par po równo między `p` procesów przez `pair_start()`, tak samo jak w OpenMP. Każdy proces wywołuje w każdej fazie `bubble_phase()` na swoim zakresie.
- Norma: każdy proces wpisuje swoją sumę do osobnego pola `norm_slot_t` (wypchanego do 64 B, żeby uniknąć false sharing), a po barierze 1 proces 0 je sumuje.
- Schemat dwóch barier na fazę identyczny jak w OpenMP.

Wyniki: wersja procesowa nie przyśpiesza obliczeń — koszt barier PTHREAD_PROCESS_SHARED (futex przez jądro, ~67–600 µs/barierę) dominuje nad pracą obliczeniową przy O(n) fazach. Jedynym przypadkiem S > 1 jest p = 2, n = 380000 (S = 1,16). Szczegółowa analiza i wnioski końcowe etapu I w [SPRAWOZDANIE_I.md](SPRAWOZDANIE_I.md).

## II-A: MPI (Osoba 3)

Plik: `src/bubble_mpi.c`, wersja `mpi`. Na razie `mpicc` nie jest zainstalowane; pakiet Ubuntu to `libopenmpi-dev`.

- Dane generuje proces 0 i rozsyła bloki przez `MPI_Scatterv`.
- W każdej fazie blok przetwarza swoje pary wewnętrzne przez `bubble_phase()`, a parę na granicy bloków obsługują dwaj sąsiedzi: wymieniają jeden element przez `MPI_Sendrecv` i każdy zostawia u siebie właściwy.
- Parzystość fazy dotyczy globalnych indeksów, więc pierwszy indeks pary w bloku zależy od przesunięcia bloku.
- Wymiana granicy odpowiada zamianie pary, więc musi wnosić do normy `2d²` dokładnie raz, czyli u jednego z sąsiadów.
- Norma: `MPI_Allreduce` co fazę. To dwa komunikaty na fazę razy około n faz, więc ten koszt warto zmierzyć i opisać.
- Na końcu `MPI_Gatherv` do procesu 0 i tam sprawdzenie residuum.

## II-B: GPGPU (Osoba 4)

Plik: `src/bubble_opencl.c` plus jądro `.cl`, wersja `opencl`. OpenCL działa na kartach różnych producentów. Jeśli Osoba 4 ma kartę NVIDIA, CUDA też jest dopuszczalna.

- Jądro wykonuje jedną fazę: każdy work-item porównuje i ewentualnie zamienia jedną parę, tak jak `exchange_pair()`.
- Zwracanie normy co fazę wymagałoby odczytu z GPU około n razy. Lepiej uruchamiać paczki faz i sprawdzać normę po każdej paczce: ostatnie dwie fazy paczki muszą spełnić kryterium. Liczba faz wyniesie wtedy tyle co w `bubble_seq`, zaokrąglone w górę do wielokrotności paczki, co trzeba opisać w sprawozdaniu.
- GPU nie ma „liczby wątków” w sensie zasady 4. Testy dla różnych p można zastąpić różnymi rozmiarami zadania, a wynik podać jako T(n, 1) / T(n, GPU), dodając model karty.
- **Do ustalenia od razu:** czy ktoś z zespołu ma dostęp do GPU. Komputer pomiarowy z I-A go nie ma. Jeśli nikt nie ma, narzędziem zapasowym jest Slurm: tablica zadań sortujących części danych i scalanie wyników.
