# PORR, zadanie 17 – część II-A: sortowanie bąbelkowe w MPI

Część II-A (Osoba 3) · pomiary: 6 XII 2026

Cztery procesy skracają sortowanie dla n = 300000 z 94,9 s do 33,6 s (przyspieszenie 2,83). Dwa procesy dają przyspieszenie około 2,0 dla każdego n, a cztery 2,8–3,1.

## Opis wersji MPI

Wersja `mpi` (plik `src/bubble_mpi.c`) wykonuje ten sam algorytm co `bubble_sort_oddeven()` z `bubble_seq.c`, więc na tych samych danych kończy po tej samej liczbie faz. Proces 0 generuje dane przez `generate_data()` i rozsyła bloki przez `MPI_Scatterv`. Na końcu zbiera je przez `MPI_Gatherv` i sprawdza residuum przez `residual_norm()`.

- **Podział na bloki.** Blok procesu r zaczyna się od indeksu `pair_start(0, n, r, p)`, czyli tak samo jak podział par w wersji OpenMP. Każdy blok zaczyna się od parzystego indeksu, więc w fazie parzystej wszystkie pary leżą wewnątrz bloków.
- **Pary wewnętrzne.** Każdy proces wykonuje swoją część fazy przez `bubble_phase()`. Parzystość fazy dotyczy indeksów globalnych, więc pierwsza para w bloku to `(lo + faza) % 2`, gdzie lo to początek bloku.
- **Para na granicy.** W fazie nieparzystej para złożona z ostatniego elementu bloku r i pierwszego elementu bloku r+1 jest rozdzielona między procesy. Sąsiedzi wymieniają te elementy przez dwa wywołania `MPI_Sendrecv` (przesunięcie w prawo i w lewo), które przebiegają równocześnie na wszystkich granicach. Obaj porównują parę przez `exchange_pair()`, więc podejmują tę samą decyzję: lewy zostawia mniejszy element, prawy większy.
- **Norma.** Wkład zamiany na granicy (2d²) dolicza tylko lewy sąsiad, więc każda zamiana jest policzona dokładnie raz. Sumy lokalne łączy `MPI_Allreduce` w każdej fazie. Każdy proces dostaje tę samą normę i wywołuje `cauchy_update()`, więc wszystkie kończą w tej samej fazie.
- **Komunikacja na fazę.** W fazie parzystej jest tylko `MPI_Allreduce`. W nieparzystej dochodzą dwa `MPI_Sendrecv` z jedną liczbą `double` na każdej granicy. Rozmiar komunikatów nie zależy od n, ale liczba faz rośnie z n: dla n = 300000 to 299665 wywołań `MPI_Allreduce`.
- **Pomiar czasu.** Proces 0 mierzy `wall_time()` od bariery przed `MPI_Scatterv` do końca `MPI_Gatherv`, więc czas obejmuje rozesłanie i zebranie danych. Generowanie danych i sprawdzanie residuum są poza pomiarem, tak jak w pozostałych wersjach.

Gdy n < 2p, część bloków jest pusta. Takie procesy biorą udział tylko w `MPI_Allreduce`, a sąsiadem na granicy jest najbliższy proces z niepustym blokiem.

## Poprawność

Wersja MPI sortuje poprawnie: we wszystkich testach i pomiarach residuum wynosi 0, a liczba faz jest równa liczbie faz `bubble_seq`.

- **Test zgodności.** Skrypt `scripts/check_mpi.sh` uruchamia `bubble_mpi` dla n = 1, 2, 3, 4, 5, 16, 1000, 1001, 20000, seedów 1, 7, 2026 i p = 1, 2, 3, 4, 6, 8, a potem porównuje liczbę faz z `bubble_seq`. Obejmuje to przypadki n < 2p z pustymi blokami. Test przechodzi na macOS (Open MPI 5.0.11) i na Ubuntu 24.04 (Open MPI 4.1.6).
- **Pomiary.** Wszystkie 60 uruchomień `mpi` w pomiarach dało residuum 0 oraz 99686, 199639 i 299665 faz dla n = 100000, 200000 i 300000, tyle samo co `bubble_seq`.
- **Czułość testu.** Wersja z celowo wyłączoną wymianą na granicach bloków kończy z residuum 21,47 (n = 1000, p = 3), więc błąd w obsłudze granic jest wykrywany.

## Środowisko i metoda pomiarów

Pomiary wykonano na laptopie MacBook Pro, nie na komputerze pomiarowym z części I-A, więc czasy bezwzględne nie są porównywalne z wynikami OpenMP. Przyspieszenia liczono względem `bubble_seq` zmierzonego na tym samym komputerze (zasada 5).

- **Procesor.** Intel Core i5-8257U: 4 rdzenie i 8 wątków, 1,4 GHz bazowo i do 3,9 GHz w trybie turbo, 6 MB pamięci podręcznej, TDP 15 W ([Intel][intel]).
- **Oprogramowanie.** macOS, Open MPI 5.0.11 (pakiet `openmpi` z PyPI), systemowy kompilator Apple clang. `bubble_seq` zbudowano przez `make`, a `bubble_mpi` przez `mpicc` z tymi samymi flagami co w `Makefile`, łącznie z wyrównaniem pętli.
- **Rozmiary.** n = 100000, 200000 i 300000. `bubble_seq` dla n = 380000 trwał na tym komputerze 159,9 s, więc zgodnie z zasadą 4 największe n zmniejszono do 300000 (94,9 s).
- **Liczba procesów.** p = 1, 2, 3, 4, czyli do liczby rdzeni fizycznych. Więcej procesów wymagałoby dzielenia rdzeni między procesy, a takie czasy nie mówią nic o skalowaniu.
- **Powtórzenia.** Skrypt `scripts/benchmark_mpi.sh` wykonał 5 serii; w każdej dla każdego n najpierw `bubble_seq`, potem `bubble_mpi` dla p = 1–4. Wersję klasyczną zmierzono raz dla n = 100000 i 200000. Do tabeli bierze się najkrótszy z 5 czasów (`scripts/analyze.py`), bo zakłócenia mogą pomiar tylko wydłużyć.
- **Warunki.** Laptop podłączony do zasilania, uśpienie zablokowane przez `caffeinate -i`, bez innej pracy w trakcie pomiarów.

## Wyniki

Najkrótsze czasy T(n, p) z 5 pomiarów i przyspieszenia S(n, p) = T(n, 1) / T(n, p), gdzie T(n, 1) to czas `bubble_seq`:

| p | T(n=100000) [s] | S(n=100000) | T(n=200000) [s] | S(n=200000) | T(n=300000) [s] | S(n=300000) |
|---|---|---|---|---|---|---|
| seq | 10,02 | 1,00 | 41,66 | 1,00 | 94,89 | 1,00 |
| 1 | 9,92 | 1,01 | 41,40 | 1,01 | 94,66 | 1,00 |
| 2 | 4,94 | 2,03 | 20,69 | 2,01 | 47,98 | 1,98 |
| 3 | 3,89 | 2,58 | 16,70 | 2,49 | 38,29 | 2,48 |
| 4 | 3,22 | 3,12 | 14,97 | 2,78 | 33,59 | 2,83 |

![Przyspieszenie wersji MPI względem bubble_seq](results/mpi_przyspieszenie.png)

| n | T klasyczny [s] | T bazowy [s] | klasyczny / bazowy |
|---|---|---|---|
| 100000 | 13,37 | 10,02 | 1,33 |
| 200000 | 52,03 | 41,66 | 1,25 |

Wersja klasyczna trwa 1,33 i 1,25 raza dłużej niż bazowa odd-even. Na komputerze pomiarowym z części I-A ten stosunek wynosił 3,14–3,33, więc zależy od procesora i kompilatora.

Surowe wyniki: `results/mpi.csv`. Tabela i wykres pochodzą z `scripts/analyze.py results/mpi.csv mpi`; na wykresie oś X ma podpis „Liczba procesów p” zamiast „Liczba wątków p”.

## Omówienie wyników

Dwa procesy dają przyspieszenie około 2,0 dla każdego n, a cztery tylko 2,8–3,1. Strata przy p = 3 i 4 rośnie z n, więc wynika najpewniej z wolniejszych obliczeń przy zajętych wszystkich rdzeniach, a nie z komunikacji.

Koszt komunikacji szacuje strata czasu na fazę, czyli nadwyżka czasu ponad idealny podział pracy, podzielona przez liczbę faz F(n):

```
L(n, p) = (T(n, p) − T(n, 1) / p) / F(n)
```

- **p = 1.** `bubble_mpi` z jednym procesem jest tak samo szybki jak `bubble_seq` (S = 1,00–1,01). Narzut MPI przy jednym procesie jest pomijalny, bo obie wersje wykonują ten sam kod `bubble_phase()`.
- **p = 2.** S = 2,03, 2,01 i 1,98, czyli praktycznie idealnie. L wynosi od −1 do 2 µs na fazę, przy 100–317 µs obliczeń `bubble_seq` na fazę. Komunikacja w jednej fazie (`MPI_Allreduce` i dwa `MPI_Sendrecv`) kosztuje więc najwyżej kilka mikrosekund, bo procesy na jednym komputerze wymieniają dane przez pamięć współdzieloną.
- **p = 3 i 4.** Efektywność S/p spada do 83% (p = 3) i 70–78% (p = 4). Dla p = 4 strata L wynosi 7, 23 i 33 µs na fazę przy n = 100000, 200000 i 300000. Komunikaty mają stały rozmiar, więc ich koszt nie może rosnąć z n: rośnie czas samych obliczeń.
- **Prawdopodobna przyczyna.** Procesor ma limit mocy 15 W, a przy długotrwałym obciążeniu jego wydajność ogranicza moc i chłodzenie ([Notebookcheck][notebookcheck]). Przy 1–2 aktywnych rdzeniach taktowanie turbo zostaje wysokie, przy 4 musi spaść. Najkrótsze uruchomienie (n = 100000, p = 4, 3,2 s) ma najwyższą efektywność (78%), co pasuje do krótkiego okna wyższego turbo. Drugi czynnik: przy p = 4 zajęte są wszystkie rdzenie, więc każde wywłaszczenie jednego procesu przez system wstrzymuje wszystkie przy najbliższym `MPI_Allreduce`. Taktowanie w trakcie pomiaru można sprawdzić poleceniem `sudo powermetrics --samplers cpu_power`.
- **Brak efektów pamięci podręcznej.** Czas `bubble_seq` rośnie tu niemal dokładnie z kwadratem n (2,0–2,1 ns na porównanie pary dla każdego n), więc obliczenia ogranicza procesor, a nie pamięć. Podział tablicy na mniejsze bloki nie daje tu więc zysku z pamięci podręcznej, który mógłby podnosić przyspieszenie powyżej p.
- **Odstające pomiary.** Dwa uruchomienia `mpi` z p = 1 dla n = 300000 trwały 156,9 s i 147,7 s zamiast około 95 s, a jedno dla n = 100000 trwało 15,6 s zamiast 9,9 s. To zakłócenia z zewnątrz programu, które usuwa wybór najkrótszego czasu. Poza tymi seriami mediana z 5 pomiarów jest dłuższa od minimum o 0,2–4,1%.

## Możliwe usprawnienia

Komunikacja kosztuje na tym komputerze najwyżej kilka mikrosekund na fazę, więc obie zmiany dałyby wyraźny zysk dopiero przy małym n albo na kilku komputerach połączonych siecią.

- **Rzadsze sprawdzanie normy.** `MPI_Allreduce` co k faz zamiast w każdej fazie, tak jak paczki faz w wersji GPU, zmniejsza liczbę synchronizacji k razy. Liczba faz zaokrągla się wtedy w górę do wielokrotności k, więc test zgodności z `bubble_seq` trzeba by zmienić.
- **Nakładanie wymiany na obliczenia.** `MPI_Isend` i `MPI_Irecv` dla elementów granicznych, potem `bubble_phase()` na parach wewnętrznych i na końcu `MPI_Waitall`. Czas przesyłania ukrywa się wtedy za obliczeniami.

## Pliki i uruchamianie

Wersja MPI to trzy nowe pliki; kod wspólny (`common.h`, `common.c`) i pozostałe wersje są bez zmian.

| Plik | Zawartość |
|---|---|
| `src/bubble_mpi.c` | wersja MPI |
| `scripts/check_mpi.sh` | test poprawności: residuum i liczba faz zgodna z `bubble_seq` dla p = 1–8 |
| `scripts/benchmark_mpi.sh` | pomiary do `results/mpi.csv` razem z wierszami `seq` i `classic` |
| `results/mpi.csv`, `results/mpi_tabela.md`, `results/mpi_przyspieszenie.png` | wyniki z tego sprawozdania |

```sh
make bubble_seq
mpicc -O2 -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -falign-functions=64 -falign-loops=64 src/bubble_mpi.c src/common.c -o bubble_mpi -lm
mpirun -np 4 ./bubble_mpi 100000      # n [seed]
./scripts/check_mpi.sh
SIZES="100000 200000 300000" PROCS="1 2 3 4" ./scripts/benchmark_mpi.sh
./scripts/analyze.py results/mpi.csv mpi
```

## Źródła

- [Intel Core i5-8257U – specyfikacja (Intel)][intel]
- [Intel Core i5-8257U – opis i testy (Notebookcheck)][notebookcheck]

[intel]: https://www.intel.com/content/www/us/en/products/sku/191067/intel-core-i58257u-processor-6m-cache-up-to-3-90-ghz/specifications.html
[notebookcheck]: https://www.notebookcheck.net/Intel-Core-i5-8257U-Processor.427734.0.html
