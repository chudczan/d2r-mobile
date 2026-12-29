# Android fork: Mali, sterowniki i polski

Gałąź bazuje na v2.3.8. Nie zawiera danych gry, wygenerowanych grafik, shaderów ani sterownika PanVK.

## Zmiany

- Zachowano wybór sterownika systemowego lub importowanego ZIP przed startem Vulkan. Biblioteki ARM64 są ładowane przez Volk i libadrenotools z prywatnego katalogu aplikacji.
- Usunięto startowy wybór profilu grafiki i narzucane przez niego DM_3D_SCALE / DM_ANDROID_RES. Ustawienia grafiki pozostają w opcjach gry.
- Naprawiono skalę 3D dla gry 1.0.35. Adres globalnego renderera był tłumaczony przez DA(), ale przesunięcia jego pól pozostawały z 1.0.34. W 1.0.35 skala jest pod +0x66bc, cele 3D pod +0xee98, a rozmiar wyjścia pod +0xeea8. Stare odczyty powodowały brak zmiany skali. Pola 1.0.34 pozostają obsługiwane.
- Menu języków portu zawiera English i Polski; zapisane identyfikatory lang=1 / lang=6 zachowano dla zgodności z poprzednią wersją. Pozostałe języki w oryginalnych danych gry nie są usuwane.
- Polski tekst oryginalnej gry i dubbing plPL korzystają z lokalnych plików użytkownika. Głosy wymagają 10-00000001.data i 10-00000002.data, w przeciwnym razie używany jest angielski. Część dodatków portu nadal ma angielskie teksty.
- Atlas HUD uwzględnia polskie litery. Launcher Androida ma zasoby English/Polski i nazwę D2R Mobile PL.
- Kolejki bez timestampValidBits nie przerywają startu. Po synchronizacji GPU raport licznika korzysta wtedy z zegara CPU. Tryb awaryjny może spowalniać i nie zapewnia pomiaru czasu GPU.
- Log startowy jest również dostępny obok data w diagnostics/boot-test.log. Przed publicznym udostępnieniem sprawdź ścieżki i dane urządzenia.

## Instalacja i dane

Standardowy applicationId to com.xiaoboluo.d2r. Kolejne APK podpisane tym samym własnym kluczem można instalować jako aktualizację. APK autora ma inny podpis i nie można go bezpośrednio nadpisać; migracja wymaga kopii danych i usunięcia poprzedniej aplikacji. Nie publikuj klucza podpisującego.

Pełną paczkę android wygeneruj z tej gałęzi i własnych ExeFS/RomFS, a następnie skopiuj do Download/S2X/D2R Mobile/android. Podstawowe archiwa w sąsiednim data pozostają; do polskiego dubbingu dochodzą dwa archiwa 10. Używaj zgodnego APK i paczki: oryginalny APK odrzuca kontrakt zmienionego interfejsu. Opcjonalny pakiet porównawczy pl.chudczan.d2rtest importuje z android-test i ma oddzielne zapisy.

## Sprawdzone na T Tablet, Mali-G57 MC2, Android 15

- Kompilacja APK, kontrola ARMv8.0, test układu EN/PL i testy zasobów Androida przeszły.
- Test test_renderer_scale_layout.py z własnym main 1.0.35 potwierdził pola renderera na podstawie instrukcji oryginalnej funkcji zmiany rozdzielczości. Nie zapisuje bajtów gry w repozytorium.
- Na urządzeniu potwierdzono skalę 0.60, cele 3D 1080×607 i wyjście 1800×1012. Przed poprawką telemetria pozostawała przy 1.00. Rozgrywka i polski interfejs są widoczne po migracji zapisów.
- Sterownik systemowy przeszedł poprzedni abort i wyświetla 3D. FristOneRR PanVK 4.0.1 ładuje się, ale w tej próbie wyświetlał GUI bez 3D również po gfx-native-bc=0. PanVK faux123 universal v2.0.0 wyświetla scenę 3D i działa z padem. Wynik jednej wersji PanVK nie rozstrzyga o pozostałych.
- Starszy pomiar miał około 11 ms CPU przygotowania komend i 206 ms GPU. Nie jest to kontrolowane porównanie wydajności przed/po poprawce. Nie obiecujemy konkretnego FPS; płynność wymaga dalszych pomiarów w tej samej scenie.
- Osobna próba dotyku spowodowała SIGSEGV w dm_ui_mouse_pump / kodzie gry. Ten błąd nie został naprawiony; sprawdzona ścieżka używa pada.

Gałąź pozostaje robocza; nie ma gwarancji zgodności z innymi urządzeniami ani sterownikami.

## Odroczone raporty na sterowniku bez timestampów

Kolejka z timestampValidBits=0 może teraz odraczać raporty zegara CPU do zakończenia slotu GPU, zamiast czekać przy każdym raporcie. Publikacja zachowuje kolejność raportów, a rzeczywiste prefiksy zapytań widoczności pozostają zachowane. Zegar hosta jest próbkowany przy publikacji po zakończeniu GPU, więc daje zgrubną obserwację zakończenia, nie czas GPU ani dokładne odstępy między punktami pomiarowymi. Ścieżka sprzętowych timestampów nie zmieniła się.

Ukryty znacznik gfx-host-report-sync=1 przywraca poprzedni konserwatywny wariant. Do kontrolowanego testu w jednej sesji służą istniejące gfx-ab-toggle (okres w sekundach) i gfx-ab-target=hostreports. Usuń te znaczniki po próbie. Nie są to opcje wymagane do zwykłego uruchamiania.

Test host_report_regression.py wyodrębnia rzeczywisty kod raportów i generuje regresję CPU do kompilacji C++17. Na ARM64 tabletu przeszły: oczekiwanie na wcześniejszy raport mimo późniejszego zakończenia slotu, kolejność i monotoniczność publikacji zegara hosta, rzeczywiste sumy zapytań widoczności, zachowanie starej epoki do zakończenia raportów oraz maskowanie i konwersja sprzętowego zegara. Uzupełniają go bramki źródłowe i test kolejności zdarzeń; nie zastępują próby renderowania na GPU.

Na T Tablet / systemowym Vulkan 1.3.278 przeprowadzono A/B co 20 sekund w jednej sesji wyboru postaci, przy skali 0.60. Odrzucono okna mieszające obie fazy i ładowanie. Stary wariant: 3 czyste okna po 60 klatek, mediana 6.06 FPS. Odroczony: 8 okien, mediana 10.71 FPS (około 77% więcej). Liczba przebiegów pozostała 56, a wywołań rysowania około 1075. Dodatkowe synchronizacje raportów spadły z 4 na klatkę do 0, liczba zgłoszeń kolejki z 4 do 1. Po usunięciu znaczników A/B i restarcie użytkownik uruchomił zapisaną postać; w obserwowanej rozgrywce log pokazywał około 11–12 FPS bez dodatkowych synchronizacji. Nie jest to kontrolowany benchmark tej samej sceny rozgrywki przed/po zmianie ani obietnica stałego FPS.

Krótka próba walki w Siedlisku Zła po wyłączeniu A/B i restarcie: kolejne okna 60 klatek 11.31 / 13.38 / 12.22 FPS, sterownik systemowy, skala 0.60, dodatkowe synchronizacje raportów 0, jedna para zgłoszenia/oczekiwania na klatkę. Użytkownik potwierdził wyraźnie lepszą responsywność sterowania. Nie jest to pełny test stabilności ani kontrolowane porównanie walki przed/po zmianie.

## Próba pomijania odczytu starej zawartości obrazu

Sprawdzono istniejący gfx-noload=1 z A/B co 20 sekund na tym samym ekranie wyboru postaci, systemowym sterowniku i skali 0.60. Poprawka odroczonych raportów była włączona w obu fazach. Test nvn_cover (14 przypadków) i produkcyjnego analizatora faktów shaderów przeszedł na ARM64. W fazie aktywnej pomijano odczyt starego koloru w 12 przebiegach na klatkę.

Wyłączone: 3 czyste okna po 60 klatek, mediana 10.70 FPS. Włączone: 6 okien, mediana 10.70 FPS. Brak potwierdzonego zysku. Po próbie przywrócono poprzednie znaczniki (brak gfx-noload / gfx-ab-toggle / gfx-ab-target) i uruchomiono ponownie sterownik systemowy. Optymalizacja pozostaje wyłączona, a poprawka raportów pozostaje aktywna. To nie jest twierdzenie o wyniku na innych urządzeniach lub scenach.

## Diagnostyczne pominięcie zapytań widoczności

Na systemowym sterowniku i skali 0.60, na ekranie wyboru postaci, sprawdzono istniejący A/B target occ. Normalne liczenie: 7 czystych okien po 60 klatek, mediana 10.54 FPS. Pominięte zapytania: 5 okien, mediana 10.21 FPS. Zapytania na klatkę 47 → 0; odczyty wyników w tej scenie pozostawały zerowe. Nie potwierdzono poprawy. To diagnostyka kosztu, nie poprawka semantycznie równoważna dla gry, która odczytuje wyniki. Po próbie przywrócono normalne liczenie, usunięto znaczniki A/B i uruchomiono ponownie sterownik systemowy.
