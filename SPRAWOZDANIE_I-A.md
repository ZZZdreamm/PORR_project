# Etap I, część A: wersja sekwencyjna i wątki OpenMP

Zadanie 17, równoległe sortowanie bąbelkowe. Język C.

## Algorytm

Klasyczne sortowanie bąbelkowe przenosi element przez całą tablicę, więc każde porównanie zależy od poprzedniego i pętli nie da się bezpośrednio podzielić między wątki. Dlatego wersją bazową jest sortowanie bąbelkowe odd-even (*brick sort*). Fazy naprzemiennie porównują i w razie potrzeby zamieniają pary `(0,1), (2,3), ...` oraz `(1,2), (3,4), ...`. Pary w jednej fazie są rozłączne, a dla ciągu długości n wystarcza n faz, czyli złożoność pozostaje O(n²).

Wszystkie wersje równoległe wywodzą się z tej jednej wersji sekwencyjnej (`bubble_sort_oddeven()`). Klasyczny wariant zaimplementowano tylko do porównania.

**Kryterium Cauchy'ego.** Iteracją k jest jedna faza, a stan x⁽ᵏ⁾ to tablica po tej fazie. Zamiana pary różniącej się o d zmienia dwa elementy o d, więc ‖x⁽ᵏ⁾ − x⁽ᵏ⁻¹⁾‖₂² = Σ 2d². Obliczenia kończą się po dwóch kolejnych fazach z normą nie większą niż ε, bo pojedyncza faza obejmuje tylko połowę par. Przyjęto ε = 0: dodatnia wartość mogłaby zostawić w tablicy pary w złej kolejności.

**Sprawdzenie wyniku.** Po każdym uruchomieniu liczona jest norma residuum ‖y − y_ref‖₂, gdzie y to wynik, a y_ref to te same dane posortowane biblioteczną funkcją `qsort`. Norma jest zerowa tylko wtedy, gdy y jest posortowaną permutacją danych wejściowych.

## Zrównoleglenie

Wątki działają w jednym regionie `omp parallel`. W każdej fazie `omp for` z podziałem statycznym przydziela każdemu wątkowi ciągły fragment par, a normę sumuje klauzula `reduction`. Niejawna bariera na końcu pętli zapewnia, że kolejna faza widzi wszystkie zmiany. Następnie `omp single` aktualizuje licznik faz i sprawdza kryterium.

Wersja sekwencyjna i wątkowa wykonują tę samą funkcję `bubble_phase()`, skompilowaną z wymuszonym wyrównaniem pętli. Jest to konieczne: w pierwszej serii pomiarów pętla kompilowana osobno w każdym programie sprawiała, że OpenMP z jednym wątkiem był o ok. 20% szybszy od wersji sekwencyjnej, a sama zmiana adresu tego samego kodu dawała ok. 15% różnicy. Tamte wyniki odrzucono, a przedstawione niżej pochodzą z poprawionej wersji.

## Warunki pomiarów

- Komputer: AMD Ryzen 5 7600, maszyna wirtualna WSL2 z 8 procesorami logicznymi, 27 GB RAM. System zgłasza 4 rdzenie po 2 wątki, ale przypisanie procesorów logicznych do fizycznych rdzeni nie jest pod WSL2 znane.
- Kompilator: gcc 13.3, `-O2 -falign-functions=64 -falign-loops=64`, `OMP_WAIT_POLICY=active`.
- Dane: 3 rozmiary zadania, pseudolosowe liczby rzeczywiste z przedziału [−1, 1), te same dla wszystkich wersji.
- Rozmiar n = 380000 dobrano tak, by wersja sekwencyjna trwała poniżej 2 minut (108 s).
- Każdy pomiar powtórzono 5 razy i przyjęto najkrótszy czas, bo zakłócenia ze strony systemu mogą pomiar tylko wydłużyć. Rozrzut powtórzeń był niewielki: poniżej 10% we wszystkich punktach poza jednym (n = 100000, p = 8, ok. 21%).
- T(n, 1) to czas programu `bubble_seq`, a nie programu OpenMP z jednym wątkiem.

## Wyniki

Czasy T(n, p) w sekundach i przyspieszenia S(n, p) = T(n, 1) / T(n, p):

| p | T(100000) | S(100000) | T(200000) | S(200000) | T(380000) | S(380000) |
|---|---|---|---|---|---|---|
| sekw. | 3,48 | 1,00 | 19,21 | 1,00 | 108,02 | 1,00 |
| 1 | 3,55 | 0,98 | 19,73 | 0,97 | 108,16 | 1,00 |
| 2 | 1,84 | 1,89 | 8,21 | 2,34 | 44,17 | 2,45 |
| 3 | 1,36 | 2,56 | 6,19 | 3,10 | 33,33 | 3,24 |
| 4 | 1,25 | 2,79 | 5,21 | 3,68 | 26,76 | 4,04 |
| 6 | 1,03 | 3,37 | 4,26 | 4,51 | 20,23 | 5,34 |
| 8 | 0,92 | 3,78 | 4,18 | 4,59 | 18,60 | 5,81 |

![Przyspieszenie S(n, p) w funkcji liczby wątków dla trzech rozmiarów zadania](results/omp_przyspieszenie.png)

We wszystkich 107 uruchomieniach, łącznie z wariantem klasycznym, norma residuum wyniosła dokładnie 0, a liczba faz wersji odd-even nie zależała od p. Ta sama zgodność faz z wersją sekwencyjną jest sprawdzana w `scripts/check.sh` dla mniejszych n, także przy n mniejszym od p.

Porównanie z klasycznym sortowaniem bąbelkowym (pojedynczy pomiar; dla n = 380000 wariant ten przekracza limit 2 minut, więc go pominięto):

| n | klasyczne [s] | odd-even [s] | stosunek |
|---|---|---|---|
| 100000 | 10,93 | 3,48 | 3,14 |
| 200000 | 63,97 | 19,21 | 3,33 |

## Wnioski

- **Przyspieszenie rośnie z rozmiarem zadania.** Dla p = 8 wynosi 3,78 przy n = 100000 i 5,81 przy n = 380000. Praca na fazę rośnie z n, a narzut synchronizacji na fazę jest stały. Przy n = 100000 i p = 4 czas przekracza T(n, 1) / p o ok. 0,38 s, czyli ok. 3,8 µs na fazę.
- **Dla większych n i p od 2 do 4 przyspieszenie jest równe lub nieco większe od liniowego.** Najbardziej prawdopodobną przyczyną jest pamięć podręczna. Czas sekwencyjny rośnie szybciej niż n²: dwukrotne zwiększenie n z 100000 do 200000 wydłuża go 5,5×, a nie 4×, co wskazuje na spadek wydajności, gdy tablica (0,8 MB przy n = 100000, 1,6 MB przy n = 200000) przestaje się mieścić w L2 o rozmiarze 1 MB na rdzeń. Po podziale na wątki fragmenty znów się do niej zbliżają lub w niej mieszczą. Zgadza się z tym brak tego efektu przy n = 100000, gdzie cała tablica mieści się w L2 już w wersji sekwencyjnej. Pomiaru liczników pamięci podręcznej nie wykonano, więc jest to wyjaśnienie niepotwierdzone bezpośrednio.
- **Powyżej p = 4 wzrost słabnie.** Przy n = 200000 przejście z p = 6 na p = 8 daje już tylko 4,51 → 4,59. Zgodnie z topologią zgłaszaną przez system od p = 5 wątki współdzielą rdzenie fizyczne.
- **Algorytm bazowy jest szybszy od klasycznego około trzykrotnie** przy tej samej złożoności. Szybkość obu zależy jednak silnie od szczegółów kodu maszynowego, co pokazują przytoczone wyżej efekty wyrównania, więc stosunek ten należy traktować orientacyjnie. Przyspieszenia liczone względem wariantu klasycznego byłyby sztucznie zawyżone, dlatego bazą T(n, 1) jest odd-even.
