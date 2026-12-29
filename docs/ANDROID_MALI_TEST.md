# Android: test Mali, PanVK i języka polskiego

Ta gałąź jest eksperymentalna i bazuje na v2.3.8. Nie zawiera danych gry ani sterownika PanVK.

## Co zmieniono

- Kolejki Vulkan z timestampValidBits = 0 nie zamykają już gry. Raport licznika powstaje po synchronizacji wcześniejszej pracy GPU, z czasem monotonicznym CPU. Odczyty próbek przesłonięcia pozostają rzeczywistymi wynikami GPU. Ten tryb jest wolniejszy i nie daje pomiarów czasu GPU.
- Przy starcie można wybrać sterownik systemowy lub zaimportować ZIP zgodny z metadanymi adrenotools (meta.json, libraryName, biblioteki Android ARM64). Import trafia do prywatnego katalogu aplikacji. Błąd ładowania jest zgłaszany zamiast cichej zmiany sterownika.
- PanVK działa przez Volk i libadrenotools; systemowy sterownik pozostaje na miejscu. Biblioteki pomocnicze są wypakowywane z APK zgodnie z wymaganiami libadrenotools.
- Polski jest rozpoznawany jako plPL (numer 6), pojawia się w menu języków i korzysta z oryginalnych tekstów gry. Głosy wymagają archiwów 10-00000001.data i 10-00000002.data; przy ich braku zostają angielskie.
- Polski launcher i ustawienia portu są przetłumaczone. Część dodatkowych trybów, grafik napisów i podpowiedzi nadal używa angielskiego; pełna lokalizacja dodatków nie jest zakończona.
- Log startowy jest również zapisywany obok folderu data, w diagnostics/boot-test.log. Zawiera lokalne ścieżki i dane diagnostyczne urządzenia; sprawdź go przed publicznym udostępnieniem.

## Instalacja testowa

Buduj z -PdmAppId=pl.chudczan.d2rtest, aby zainstalować osobną aplikację obok wydania autora. Jej zapisy są oddzielne. Nie odinstalowuj starej aplikacji w celu instalacji testu.

Poprawka liczników i wybór sterownika korzystają z istniejącej paczki v2.3.8. Zmiany polskiego interfejsu wymagają nowego folderu android wygenerowanego z tej gałęzi. Podstawowe archiwa w data pozostają; do dubbingu dodaj dwa archiwa 10. Używaj zaktualizowanej paczki tylko ze zgodnym testowym APK: oryginalny APK odrzuci zmieniony kontrakt interfejsu.

Sterownik importuje się z oryginalnego ZIP-a pobranego od jego autora. W testach użyto FristOneRR PanVK 4.0.1. Wyboru dokonuje się przed uruchomieniem gry; zmiana wymaga ponownego uruchomienia aplikacji.

## Dotychczasowa walidacja

- Zbudowano APK z samą poprawką, z importem sterownika oraz z polskim interfejsem.
- Kontrola instrukcji ARMv8.0 przeszła.
- Test układu siedmiu języków, testy zasobów Androida i zgodność wygenerowanej tabeli tekstów przeszły.
- Natywne testy języków uruchomione przez ADB na T-Mobile T Tablet (Mali-G57 MC2, Android 15) przeszły.
- Poprawka sterownika systemowego przeszła poprzedni abort. Potwierdzono poprawną scenę 3D na ekranie wyboru postaci przy sterowaniu padem. W osobnej próbie dotyku wystąpił SIGSEGV w dm_ui_mouse_pump / kodzie gry; tego błędu nie naprawiono. Pełna rozgrywka jest nadal testowana.
- Zaimportowany FristOneRR 4.0.1 załadował się na tablecie; log potwierdził inną wersję sterownika i działające znaczniki czasu GPU. Dźwięk, GUI i pad działały, ale scena 3D pozostawała czarna. Próba gfx-native-bc = 0 potwierdziła dekodowanie tekstur przez aplikację i również nie przywróciła 3D. Ten wynik dotyczy FristOneRR 4.0.1. Inny sterownik, PanVK faux123 universal v2.0.0 (Mesa 26.3.0-devel), uruchomił scenę 3D i rozgrywkę z padem. Nie potwierdzono poprawy płynności: w próbie terenowej log pokazał około 7–9 FPS.

- Dodano wybór rozdzielczości 540p / 720p / 1080p przed startem. Na tablecie profil 540p daje wyjście 904×540. Żądana skala 3D 0.60 nie została potwierdzona: telemetria silnika nadal podaje 1.00. Profil nie jest gwarancją wzrostu FPS.
- Ustawiono Language=6 i VoiceLanguage=6 oraz dołożono archiwa polskiego dubbingu. Odsłuch dialogów wymaga potwierdzenia przez testującego. Poprawiono pokrycie polskich liter w atlasie HUD.
- Testowy pakiet importuje z android-test, standardowy nadal z android. Aktualizacja testu zachowuje prywatne zapisy i zaimportowany sterownik.

Gałąź pozostaje robocza. Nie ma gwarancji zgodności z innymi sterownikami ani modelami Mali.
