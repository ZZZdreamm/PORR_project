# Etap I: równoległe sortowanie bąbelkowe — OpenMP i procesy współbieżne

Zadanie 17, język C.

## Algorytm

Klasyczne sortowanie bąbelkowe przenosi element przez całą tablicę, więc każde porównanie zależy od poprzedniego i pętli nie da się bezpośrednio podzielić między wątki. Dlatego wersją bazową jest sortowanie bąbelkowe odd-even (*brick sort*). Fazy naprzemiennie porównują i w razie potrzeby zamieniają pary `(0,1), (2,3), ...` oraz `(1,2), (3,4), ...`. Pary w jednej fazie są rozłączne, a dla ciągu długości n wystarcza n faz, czyli złożoność pozostaje O(n²).

Wszystkie wersje równoległe wywodzą się z tej jednej wersji sekwencyjnej (`bubble_sort_oddeven()`). Klasyczny wariant zaimplementowano tylko do porównania.

**Kryterium Cauchy'ego.** Iteracją k jest jedna faza, a stan x⁽ᵏ⁾ to tablica po tej fazie. Zamiana pary różniącej się o d zmienia dwa elementy o d, więc ‖x⁽ᵏ⁾ − x⁽ᵏ⁻¹⁾‖₂² = Σ 2d². Obliczenia kończą się po dwóch kolejnych fazach z normą nie większą niż ε, bo pojedyncza faza obejmuje tylko połowę par. Przyjęto ε = 0: dodatnia wartość mogłaby zostawić w tablicy pary w złej kolejności.

**Sprawdzenie wyniku.** Po każdym uruchomieniu liczona jest norma residuum ‖y − y_ref‖₂, gdzie y to wynik, a y_ref to te same dane posortowane biblioteczną funkcją `qsort`. Norma jest zerowa tylko wtedy, gdy y jest posortowaną permutacją danych wejściowych.

## Warunki pomiarów

- Komputer: AMD Ryzen 7 5000 series, maszyna wirtualna Ubuntu Desktop 26.10 z 8 vCPU i 4 GB RAM.
- Kompilator: gcc, `-O2 -falign-functions=64 -falign-loops=64`; wersja OpenMP uruchamiana z `OMP_WAIT_POLICY=active`.
- Dane: 3 rozmiary zadania, pseudolosowe liczby rzeczywiste z przedziału [−1, 1), te same dla wszystkich wersji (seed = 2026).
- Rozmiar n = 380000 dobrano tak, by czas wersji sekwencyjnej był bliski zalecanemu limitowi ok. 2 minut.
- Każdy pomiar powtórzono 5 razy i przyjęto najkrótszy czas, bo zakłócenia ze strony systemu mogą pomiar tylko wydłużyć.
- T(n, 1) to czas programu `bubble_seq`, a nie programu danej wersji z p = 1.

---

## Część A: wątki OpenMP

### Zrównoleglenie

Wątki działają w jednym regionie `omp parallel`. W każdej fazie `omp for` z podziałem statycznym przydziela każdemu wątkowi ciągły fragment par, a normę sumuje klauzula `reduction`. Niejawna bariera na końcu pętli zapewnia, że kolejna faza widzi wszystkie zmiany. Następnie `omp single` aktualizuje licznik faz i sprawdza kryterium.

Wersja sekwencyjna i wątkowa wykonują tę samą funkcję `bubble_phase()`, skompilowaną z wymuszonym wyrównaniem pętli. Jest to konieczne: w pierwszej serii pomiarów pętla kompilowana osobno w każdym programie sprawiała, że OpenMP z jednym wątkiem był o ok. 20% szybszy od wersji sekwencyjnej, a sama zmiana adresu tego samego kodu dawała ok. 15% różnicy. Tamte wyniki odrzucono, a przedstawione niżej pochodzą z poprawionej wersji.

### Wyniki

Czasy T(n, p) w sekundach i przyspieszenia S(n, p) = T(n, 1) / T(n, p):

| p | T(n=100000) [s] | S(n=100000) | T(n=200000) [s] | S(n=200000) | T(n=380000) [s] | S(n=380000) |
|---|---|---|---|---|---|---|
| seq | 7,41 | 1,00 | 36,49 | 1,00 | 141,30 | 1,00 |
| 1 | 7,57 | 0,98 | 35,62 | 1,02 | 138,98 | 1,02 |
| 2 | 2,78 | 2,66 | 15,84 | 2,30 | 66,71 | 2,12 |
| 3 | 1,88 | 3,94 | 12,46 | 2,93 | 55,65 | 2,54 |
| 4 | 1,26 | 5,88 | 8,91 | 4,09 | 43,50 | 3,25 |
| 6 | 0,88 | 8,46 | 5,29 | 6,90 | 30,87 | 4,58 |
| 8 | 0,74 | 9,97 | 3,86 | 9,46 | 24,34 | 5,81 |

![Przyspieszenie S(n, p) w funkcji liczby wątków dla trzech rozmiarów zadania](results/omp_przyspieszenie.png)

***Rysunek 1.*** *Przyspieszenie S(n, p) = T(n, 1) / T(n, p) w funkcji liczby wątków p dla trzech rozmiarów zadania. Linia przerywana oznacza przyspieszenie idealne S = p.*

We wszystkich 107 uruchomieniach, łącznie z wariantem klasycznym, norma residuum wyniosła dokładnie 0, a liczba faz wersji odd-even nie zależała od p. Ta sama zgodność faz z wersją sekwencyjną jest sprawdzana w `scripts/check.sh` dla mniejszych n, także przy n mniejszym od p.

Porównanie z klasycznym sortowaniem bąbelkowym (pojedynczy pomiar; dla n = 380000 wariant ten przekracza limit 2 minut, więc go pominięto):

| n | T klasyczny [s] | T bazowy [s] | klasyczny / bazowy |
|---|---|---|---|
| 100000 | 19,69 | 7,41 | 2,66 |
| 200000 | 84,26 | 36,49 | 2,31 |

### Wnioski

Przy p = 8 przyspieszenie wynosi 9,97 dla n = 100000 i 9,46 dla n = 200000, przekraczając liczbę wątków — jest więc nadliniowe. Wyjaśnieniem jest efekt pamięci podręcznej: tablice 800 KB i 1,6 MB przekraczają pojemność L2 na rdzeń (Zen 3: ~512 KB), więc wersja sekwencyjna trafia często do L3. Po podziale na 8 wątków każdy obsługuje stały fragment (~100 KB lub ~200 KB), który mieści się w L2 i pozostaje tam przez wszystkie fazy, bo `pair_start()` dzieli tablicę na ciągłe, nienakładające się przedziały. Pomiaru liczników pamięci podręcznej nie wykonano, więc jest to wyjaśnienie niepotwierdzone bezpośrednio.

Dla n = 380000 przyspieszenie przy p = 8 wynosi 5,81 i jest już podliniowe. Każdy wątek obsługuje ~375 KB, co nadal mieści się w L2, lecz narzut barier OpenMP na każdą z ~380 000 faz staje się odczuwalny: idealny czas T_seq/p = 17,7 s, zmierzony to 24,3 s, a różnica ~6,6 s rozkłada się na ~760 000 przejść przez barierę (~8,7 µs/barierę). Powyżej p = 4 wzrost spowalnia, co jest zgodne z limitem 8 vCPU.

Czas sekwencyjny rośnie szybciej niż n²: dwukrotne zwiększenie n z 100000 do 200000 wydłuża T_seq 4,93×, a nie 4×; wzrost z 200000 do 380000 (stosunek n: 1,9) wydłuża czas 3,87×, a nie 3,61×. Wskazuje to na rosnący udział chybień pamięci podręcznej, spójny z opisanym efektem L2. Algorytm bazowy jest przy tym szybszy od klasycznego ok. 2,3–2,7× przy tej samej złożoności O(n²); stosunek zależy od rozkładu danych i szczegółów kodu maszynowego, dlatego bazą T(n, 1) jest odd-even, a nie wariant klasyczny.

---

## Część B: procesy współbieżne (fork + pamięć dzielona)

### Implementacja

Algorytm jest identyczny z wersją sekwencyjną. Implementacja (`src/bubble_proc.c`) działa na tej samej funkcji `bubble_phase()`.

Przed `fork()` alokowana jest jednorodna pamięć dzielona przez `mmap(MAP_SHARED | MAP_ANONYMOUS)`:

```
[ ctrl_t (bariera + phases + calm) | norm_slot_t × p | double × n ]
```

Każde pole wyrównane do 64-bajtowej granicy linii cache, żeby zapisy do sąsiednich slotów norm nie powodowały false sharing.

Ponieważ `pthread_barrier_t` z atrybutem `PTHREAD_PROCESS_SHARED` nie jest dostępny na macOS, zaimplementowano równoważną barierę cykliczną z `pthread_mutex_t` i `pthread_cond_t`, oba z atrybutem `PTHREAD_PROCESS_SHARED`. Schemat dwóch barier na fazę jest identyczny jak w wersji OpenMP:

1. **Bariera 1** — wszystkie procesy zakończyły fazę; normy cząstkowe gotowe.
2. Proces 0 sumuje normy, inkrementuje `phases`, aktualizuje `calm` przez `cauchy_update()`.
3. **Bariera 2** — pozostałe procesy mogą bezpiecznie odczytać zaktualizowane `phases` i `calm`.

Proces główny wywołuje `fork()` p − 1 razy, a sam pełni rolę procesu 0. Każdy potomek wywołuje `worker()` i kończy się przez `exit(0)`. Po powrocie z `worker()` proces główny zbiera potomki przez `waitpid()`. Czas mierzony jest od przed `fork()` do po `waitpid()`.

### Wyniki

Czasy T(n, p) w sekundach i przyspieszenia S(n, p) = T(n, 1) / T(n, p):

| p | T(n=100000) [s] | S(n=100000) | T(n=200000) [s] | S(n=200000) | T(n=380000) [s] | S(n=380000) |
|---|---|---|---|---|---|---|
| seq | 7,42 | 1,00 | 37,00 | 1,00 | 141,25 | 1,00 |
| 1 | 7,62 | 0,97 | 36,65 | 1,01 | 140,11 | 1,01 |
| 2 | 17,54 | 0,42 | 42,60 | 0,87 | 121,37 | 1,16 |
| 3 | 23,52 | 0,32 | 53,09 | 0,70 | 129,58 | 1,09 |
| 4 | 34,89 | 0,21 | 76,78 | 0,48 | 169,06 | 0,84 |
| 6 | 66,20 | 0,11 | 139,85 | 0,26 | 282,78 | 0,50 |
| 8 | 120,21 | 0,06 | 240,00 | 0,15 | 477,31 | 0,30 |

![Przyspieszenie S(n, p) w funkcji liczby procesów dla trzech rozmiarów zadania](results/proc_przyspieszenie.png)

***Rysunek 2.*** *Przyspieszenie S(n, p) = T(n, 1) / T(n, p) w funkcji liczby procesów p dla trzech rozmiarów zadania. Linia przerywana oznacza przyspieszenie idealne S = p.*

We wszystkich uruchomieniach norma residuum wyniosła dokładnie 0, a liczba faz była identyczna jak w `bubble_seq` i `bubble_omp` dla tych samych n.

Porównanie z klasycznym sortowaniem bąbelkowym (pojedynczy pomiar; dla n = 380000 wariant ten przekracza limit 2 minut, więc go pominięto):

| n | T klasyczny [s] | T bazowy [s] | klasyczny / bazowy |
|---|---|---|---|
| 100000 | 20,01 | 7,42 | 2,70 |
| 200000 | 83,15 | 37,00 | 2,25 |

### Analiza wyników

Dla p = 1 czas procesu ≈ czas sekwencyjny (S ≈ 0,97–1,01), co potwierdza poprawność implementacji i zerowy narzut samej struktury pamięci dzielonej (`mmap`) i obsługi barier przy braku procesów potomnych.

Dla p ≥ 2 wersja procesowa jest wolniejsza od sekwencyjnej — wyjątkami są p = 2 i p = 3 dla n = 380000 (odpowiednio S = 1,16 i S = 1,09). Każda bariera procesowa wymaga futex (wywołanie systemowe jądra), kontekstowego przełączenia i budzenia przez `pthread_cond_broadcast`. Szacowany narzut na jedno przejście przez barierę:

| p | narzut / barierę (est.) |
|---|---|
| 2 | ≈ 67 µs |
| 4 | ≈ 166 µs |
| 8 | ≈ 600 µs |

Narzut rośnie szybciej niż liniowo z p, bo `pthread_mutex_lock` z `PTHREAD_PROCESS_SHARED` wymaga obsługi kolejki oczekujących procesów przez jądro. Łączny narzut synchronizacji dla n = 100000 i p = 8 wynosi ok. 119 s na ≈ 199 000 przejść przez barierę, podczas gdy idealna praca to zaledwie T_seq/p = 0,93 s.

Zrównoleglenie jest korzystne, gdy praca na proces T_seq/p jest większa niż łączny narzut barier. Dla p = 2 szacunkowy narzut wynosi 67 µs × 2 × n_faz; jest on mniejszy niż T_seq/2 dopiero przy n = 380000 (narzut ≈ 51 s, T_seq/2 = 70,6 s). Dla n = 200000 narzut (≈ 27 s) przekracza T_seq/2 = 18,5 s i proc jest wolniejszy (S = 0,87).

Narzut jest stały na barierę, niezależnie od n, więc dla dużego n (wiele faz) suma narzutów rośnie proporcjonalnie do n — podobnie jak praca. Dlatego wykresy dla różnych n są jakościowo podobne, a przewaga sekwencyjna nie znika wraz ze wzrostem n.

### Wnioski

Procesy współbieżne z barierami między procesami nie skalują się dla algorytmów o drobnoziarnistej synchronizacji. Każda bariera procesowa wymaga futexu z wywołaniem systemowym i kontekstowym przełączeniem — wielokrotnie droższym niż bariera OpenMP (spin-wait w wątku, często bez syscall). Algorytm odd-even ma O(n) faz, co dla testowanych rozmiarów oznacza 100 000–380 000 par wywołań barrier_wait; narzut synchronizacji dominuje nad obliczeniami prawie przy każdym p > 1.

Przypadkami realnego przyspieszenia (S > 1) są p = 2 i p = 3 dla n = 380000 (odpowiednio S = 1,16 i S = 1,09): przy wystarczająco dużej pracy na proces koszt barier zostaje pokryty. Dla p ≥ 4 narzut zawsze dominuje. We wszystkich konfiguracjach poprawność jest zachowana: residuum = 0, a liczba faz jest identyczna z wersją sekwencyjną.

---

## Wnioski końcowe etapu I

Obie wersje implementują ten sam algorytm z identycznym podziałem par i kryterium zatrzymania, lecz różnią się mechanizmem synchronizacji faz, co prowadzi do zasadniczo odmiennych wyników wydajnościowych.

| | OpenMP (I-A) | Procesy fork (I-B) |
|---|---|---|
| Mechanizm bariery | spin-wait w wątku (`OMP_WAIT_POLICY=active`) | futex przez jądro (`PTHREAD_PROCESS_SHARED`) |
| Narzut / barierę (est.) | < 1–9 µs (zależy od n i p) | 67–600 µs (zależy od p) |
| Najlepsze S przy p = 8 | **9,97** (n = 100000) | **0,06** (n = 100000) |
| Przypadki S > 1 | wszystkie (n, p) | p ∈ {2, 3} dla n = 380000 |

Koszt synchronizacji decyduje o tym, czy zrównoleglenie przynosi zysk.

Wątki OpenMP dzielą przestrzeń adresową i synchronizują się za pomocą spin-waitu w pamięci wspólnej bez angażowania jądra. Narzut jest na tyle mały, że przy małych n efekt pamięci podręcznej daje przyspieszenie nadliniowe — każdy wątek operuje na kawałku tablicy, który mieści się w L2, podczas gdy wersja sekwencyjna trafia do L3.

Procesy fork ponoszą koszt komunikacji międzyprocesowej przy każdej barierze. Futex wymaga przejścia przez jądro, które planuje, budzi i przełącza procesy. Przy O(n) fazach i 2 barierach na fazę daje to 200 000–760 000 przejść przez jądro, co pochłania wielokrotnie więcej czasu niż same obliczenia sortowania.

Wyniki potwierdzają zasadę omawianą na wykładzie: wątki i procesy różnią się zasadniczo kosztem synchronizacji. Dla algorytmów z gruboziarnistą równoległością — tzn. rzadką synchronizacją i dużą ilością pracy między barierami — procesy mogą być równie efektywne jak wątki. Sortowanie bąbelkowe odd-even, z barierą na każdą z O(n) faz, jest ekstremalnym przykładem drobnoziarnistej synchronizacji, gdzie ta różnica jest szczególnie jaskrawa i mierzalna.
