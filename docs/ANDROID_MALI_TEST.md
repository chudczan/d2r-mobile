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
