# NAPIERDALATOR Eltronus™

> 🇬🇧 **ENGLISH:** free death metal guitar amp, VST3 plugin + standalone program for Windows 10/11 (64-bit). The plugin has English, Hungarian and Russian versions (Menu > "Language / skin"), a modern skin, a pedalboard with 27 stompboxes (overdrive, distortion, fuzz, Swedish saw, octaver, harmonizer, flanger, phaser, tape echo, reverbs and more) a limiter and, since 1.5, a **drum machine** (step grid, plays MIDI files, built-in kits or your own VST3 drum plugin). **[DOWNLOAD the ZIP](https://github.com/strzygaTV/eltronus/releases/download/v3.0.2/NAPIERDALATOR_Eltronus_3.0.2.zip)**, unpack it and read `README_EN.txt`.

**Symulator wzmacniacza i paczki gitarowej do death metalu, z pedalboardem i automatem perkusyjnym (dodatek: magnetofon): wtyczka VST3 + osobny program (Windows 10/11, 64-bit).**
**WERSJA 3.0.2** – okno otwiera się ze skórką za każdym razem, bez trzasków w trakcie grania, pełny eksport od pierwszej sekundy; nowa fotorealistyczna skórka, mikrofony przesuwane myszką, zestaw SOCZYSTY i dwie nowe kostki, po audycie bezpieczeństwa ([AUDYT.txt](zrodla/dystrybucja/AUDYT.txt)). Bezpłatny, otwarty kod (GNU GPL 3).

by **Ron Cyanide / FEKALIA DIABŁA** · zrobione w Polsce 🇵🇱

## ⬇️ [POBIERZ: NAPIERDALATOR_Eltronus_3.0.2.zip](https://github.com/strzygaTV/eltronus/releases/download/v3.0.2/NAPIERDALATOR_Eltronus_3.0.2.zip)

Suma kontrolna SHA-256 pliku ZIP: `2bcf7444428babc295d059d383c615de4d8c468ea1fd8ecacc2731196777aef9`

Gotowe do użycia, niczego nie trzeba kompilować.

## ☕ [Postaw mi kawę: buycoffee.to/strzygatv](https://buycoffee.to/strzygatv)

Podoba Ci się ta wtyczka? Postaw mi kawę. Będę bardzo wdzięczny, bo każda kawa pomaga mi w dalszym rozwoju wtyczki. To dobrowolne, program jest i zostanie darmowy.

**English:** do you like this plugin? [Buy me a coffee](https://buycoffee.to/strzygatv). I will be very grateful, every coffee helps me develop it further. It is voluntary, the program is free and will stay free.

![Ron Cyanide – ekran powitalny](ekran_powitalny.png)

![NAPIERDALATOR – Eltronus](zrzut_okna.png)

![Moduł ROOM – piec w pomieszczeniu](zrzut_room.png)

![Automat perkusyjny](zrzut_perkusji.png)

![Korektor i analizator](zrzut_korektora.png)

![Tryb BAS](zrzut_basu.png)

![Pedalboard](zrzut_pedalboard.png)

![Bramka szumów](zrzut_bramki.png)

![Modern skin, English version](zrzut_nowoczesna_en.png)

## Jedyne oryginalne źródło

**Oryginalny program pobierzesz tylko stąd, z tej strony na GitHubie** (link powyżej). Plik z innego miejsca albo od innej osoby mógł zostać przez kogoś zmieniony i autor za niego nie odpowiada. Jeśli masz plik skądinąd, porównaj jego sumę SHA-256 z podaną wyżej. Gdy się różni, to nie jest oryginał.

**English:** the only official source of this program is this GitHub page. A file from anywhere else may have been altered; compare its SHA-256 with the one above.

## Jak zainstalować

Najpierw rozpakuj cały plik ZIP (prawy przycisk myszy, „Wyodrębnij wszystkie”).

**Wtyczka VST3** (Reaper, Cubase, FL Studio, Ableton, Studio One itd.)
1. Kliknij dwa razy `ZAINSTALUJ_WTYCZKE.bat` i zgódź się na uprawnienia administratora. Plik kopiuje wtyczkę do `C:\Program Files\Common Files\VST3`.
2. W swoim programie muzycznym (Reaper, Cubase, FL Studio…) przeskanuj wtyczki. Szukaj nazwy **NAPIERDALATOR**.

**Osobny program** (nic więcej nie trzeba)
1. Uruchom `Osobny program\NAPIERDALATOR Eltronus.exe`. Nic nie trzeba instalować.
2. Kliknij przycisk „Ustawienia dźwięku…” u góry okna i wybierz swój interfejs audio (wejście z gitarą i wyjście na słuchawki albo głośniki).
3. Gitara gra od razu. Używaj słuchawek albo monitorów, nie głośników laptopa obok mikrofonu.

Windows może pokazać niebieskie okno „System Windows ochronił ten komputer”, bo program nie ma płatnego podpisu cyfrowego. Kliknij „Więcej informacji”, a potem „Uruchom mimo to”.

## Co jest w środku

- 7 modeli wzmacniacza, w tym Eltronus (tranzystor, PRL), Buzzsaw (szwedzka piła), Brutal Death i NOKAUT.
- Gałki: Gain, Bass, Mid, Treble, Presence, Poziom, Bramka, Tight. Boost przed piecem.
- Kolumna i mikrofony: 12 kolumn (w tym 3 deathmetalowe), 2 mikrofony z miksem, pozycja mikrofonu na membranie, odległość, rezonans kolumny, low cut, high cut, wykres na żywo. Można wczytać własny plik IR (WAV).
- 58 gotowych brzmień: 9 „BAS” (gitara basowa), 14 „STYL” (mięsisty death metal), 8 „NOKAUT”, 6 „STONER”, „STAY BRUTAL”, „SOCZYSTY ZESTAW” i 19 klasycznych. Własne presety: Zapisz / Usuń.
- Tryb BAS: przycisk „Tryb: GITARA / BAS” u góry przełącza wzmacniacz na basowy. Wpinasz gitarę basową tak jak gitarę, bez oktawera. 6 głów basowych, 8 paczek, przester, blend, kompresor, korektor, bramka.
- Stroik pod niskie stroje (H, A, dropy, 7 strun, bas 4 i 5 strun) z wyciszeniem na czas strojenia.
- Bramka szumów z pełnymi ustawieniami (przycisk „Bramka”), na zły, szumiący sprzęt: próg, redukcja, atak, podtrzymanie, zanikanie, histereza, filtr przydźwięku sieci 50/60 Hz, odszumianie góry, „Naucz się szumu”, 6 gotowych ustawień.
- Korektor i analizator widma w osobnym oknie: złap punkt na krzywej i przesuń (góra/dół = głośność pasma, lewo/prawo = częstotliwość, kółko myszy = szerokość, dwuklik = wyzeruj, prawy przycisk = rodzaj pasma).
- **Automat perkusyjny** (przycisk „Perkusja”, od 1.5): siatka do wyklikania rytmu (15 bębnów i blach, do 4 taktów, akcenty, swing, „ludzka ręka”), gotowe rytmy, wczytywanie plików MIDI i granie ich w kółko, zamiana MIDI na siatkę, zapis siatki jako MIDI. 7 wbudowanych zestawów bębnów albo własna wtyczka perkusyjna w formacie VST3. We wtyczce automat może iść równo z tempem programu muzycznego.
- Wszystkie gałki da się automatyzować w programie muzycznym.

## Nazwa

**NAPIERDALATOR™** jest znakiem towarowym autora (Ron Cyanide / FEKALIA DIABŁA) i pozostaje jego własnością, sam i w każdej nazwie programu, także „NAPIERDALATOR™ Eltronus”. Otwarta licencja kodu nie daje praw do tej nazwy.

## Kto jest kto

- Pomysł, koncepcja, brzmienia, nazwy, testy: **Ron Cyanide / FEKALIA DIABŁA**.
- Kod został wygenerowany przy pomocy sztucznej inteligencji (Claude) według poleceń i uwag autora.
- Program i wtyczka są dalej rozwijane. Będą kolejne wersje.

## Dedykacja

**Przede wszystkim dedykuję ten program Sękaczowi – mojemu zajebistemu druhowi i przyjacielowi. Trzymaj się, Bracie, mam nadzieję, że się jeszcze spotkamy. Spotkamy się po tamtej stronie.**

Ukłon i hołd dla wszystkich ziomali ze starej ekipy z parku z lat 90.
Pamięci tych, co odeszli: **Sękacz, Praezy, Marek, Brzoza** – R.I.P.
I dla wszystkich innych, których zapomniałem – tych, co są, i tych, co już odeszli. **Ave Ziomy!**

Specjalne pozdrowienia dla: Kurczak Niszczyciel, Death Reich, Imprecation, Saligia, Torment Christ, Innocent Cry, Xedryles, Beerhead. Salut!

## Podoba się?

Zaobserwuj **FEKALIA DIABŁA** na Facebooku – to najlepsze podziękowanie: https://www.facebook.com/share/1BoDjJRAUF/
Tam też zgłaszaj pomysły.

☕ Jestem bardzo wdzięczny za każdą kawę, pomaga mi rozwijać tę wtyczkę: https://buycoffee.to/strzygatv

## Zgłaszanie błędów

Program niczego nie wysyła sam. Jeśli się wysypie, przy następnym uruchomieniu pokaże okno z kodem błędu (np. `E100-1A2B3C4D`) i krótkim raportem technicznym: wersja programu, system, rodzaj błędu, ostatnie wiersze dziennika. W raporcie nie ma Twoich plików, nagrań ani nazwy użytkownika. Możesz wtedy kliknąć „Otwórz zgłoszenie” (otworzy się [formularz na GitHubie](https://github.com/strzygaTV/eltronus/issues), zgłoszenie jest publiczne i wysyłasz je sam) albo „Kopiuj” i wkleić raport autorowi. Możesz też nic nie robić.

## Nowe wersje i internet

Przy pierwszym uruchomieniu program pyta, co ma robić z nowymi wersjami:

- **Tak, aktualizuj** – program sam pobiera nową wersję z tej strony, sprawdza jej sumę kontrolną i podmienia swój plik. Nowa wersja działa po ponownym uruchomieniu. Wtyczka w chronionym folderze Windows potrzebuje zgody administratora, więc program pokaże wtedy przycisk „Zainstaluj”.
- **Tylko powiadamiaj** – program tylko powie, że jest nowa wersja, i pokaże przycisk „Pobierz”.
- **Nie** – program w ogóle nie łączy się z internetem.

Program niczego o Tobie nie wysyła. GitHub widzi przy pobieraniu adres IP komputera, jak każda strona w internecie. Wybór zmienisz pod przyciskiem „Język / wygląd”. Sama aktualizacja działa od wersji 1.5.3; starsze wersje trzeba raz pobrać ręcznie.

## Historia wersji

- **3.0.2** (2.01.2027) – same poprawki, bez nowych funkcji: okno wtyczki otwiera się ze skórką za każdym razem (w niektórych programach drugie otwarcie pokazywało systemowe okno z suwakami); koniec trzasków w trakcie grania przy bramce PRO, modelach .nam, gałkach BAS i ROOM, magnetofonie, własnych efektach VST3, obejściu wtyczki i wczytywaniu projektu; eksport zaraz po otwarciu projektu ma perkusję, efekty i magnetofon od pierwszej sekundy; nagranie na magnetofonie do 15 minut, bez obcinania szczytów; tabulatura stroi (stare zabrzmią trochę wyżej, bo grały za nisko) i nie gubi pierwszej nuty w pętli. Gitara i bas przy stałych ustawieniach brzmią tak samo jak w 3.0.1. Test na Windows przy budowaniu: 623 OK, 0 błędów. Sprawdzone pomiarami, nie odsłuchem.
- **3.0.1** (30.12.2026) – same poprawki, bez nowych funkcji: koniec trzasków w trakcie grania przy zmianie wzmacniacza, kolumny (także „bez kolumny” i własnej impulsówki), paczki basowej, rodzaju kostki i kolejności kostek, przy kręceniu gałkami kostek i przy skoku gałki HIGH CUT; kostka włączona ponownie w ciszy nie oddaje dawnego echa i nie stuka. Brzmienie poza tym takie samo jak w 3.0. Test na Windows przy budowaniu: 585 OK, 0 błędów. Sprawdzone pomiarami, nie odsłuchem.
- **3.0** (29.12.2026) – nowa fotorealistyczna skórka analogowa (własny render 3D: głośniki z membranami, metalowe gałki z podświetloną skalą, wskaźnik mocy, lampka PIK, mikrofony i obudowy kostek); mikrofony przesuwa się myszką przy paczce: w bok, bliżej i dalej, każdy osobno, a prawy przycisk odstawia je na miejsce; nowy zestaw SOCZYSTY (brytyjska głowa z grubym środkiem, ciężka kolumna 4x12 i gotowe brzmienie „SOCZYSTY ZESTAW”); dwie nowe kostki: STREFA METALU 2 (gęsty przester z przestrajanym środkiem, tryb klasyczny i ciasny) i MGŁAWICA (butikowy phaser stereo na 4, 6 albo 8 filtrach). Poprawki: magnetofon nie traci nagrania po nieudanym zapisie projektu, przełączanie trybu BAS i modelowania bez trzasku, bezpieczniejsze wczytywanie tabulatur, nieucięte napisy po węgiersku i rosyjsku. Stare projekty brzmią jak dotąd. Uwaga: jeśli Twój program muzyczny automatyzuje wybór wzmacniacza albo kolumny, sprawdź te ścieżki, bo listy są dłuższe. Brzmienie sprawdzone pomiarami, nie odsłuchem.
- **2.6.1** (28.12.2026) – duże poprawki po przeglądzie całego programu, bez nowych funkcji: LIMITER ścisza zamiast obcinać, HARMONIZER stroi także w akordach, ROOM prawie nie zmienia głośności i w ciszy nie obciąża procesora, korektor brzmi tak samo przy 48, 96 i 192 kHz, mniej trzasków przy kręceniu gałkami, magnetofon nie gubi nagrań, A/B nie wyłącza perkusji. Stare projekty z LIMITEREM, HARMONIZEREM albo ROOM zabrzmią inaczej, a korektor przy 96 i 192 kHz zagra jak przy 48. Sprawdzone pomiarami, nie odsłuchem. Test na Windows przy budowaniu: 540 OK.
- **2.6.0** (26.12.2026) – nowa gałka LAMPA: brud rozgrzanego pieca lampowego przy prawie tej samej głośności. W oknie lampa za metalową siatką świeci tym jaśniej, im wyżej ustawisz gałkę. Na zerze dźwięk jest taki jak dotąd, stare projekty mają zero. Nie działa w trybie BAS ani z modelem .nam. Sprawdzone pomiarami, nie odsłuchem. Test na Windows przy budowaniu: 495 OK.
- **2.5.0** (25.12.2026) – nowe modelowanie wzmacniacza, kolumn i przesterów, dobrane przez porównanie z pomiarami prawdziwego sprzętu (nie odsłuchem); poprawione kostki OVERDRIVE, DISTORTION i SZWEDZKA PIŁA. Stare projekty i własne presety brzmią jak dawniej; wybór: Opcje > „Nowe modelowanie wzmacniacza i kolumn”. Test na Windows przy budowaniu: 483 OK.
- **2.4.0** (25.12.2026) – dziesięć gotowych zestawów kostek na start (stoner, death metal, szwedzka piła, doom, metal, czysta solówka, blues, ambient, psychodelia, rockowy crunch) w liście „Łańcuchy kostek…”. Test na Windows przy budowaniu: 433 OK.
- **2.3.1** (24.12.2026) – skalowanie okien: okno wtyczki dopasowuje się do ekranu (np. Windows 150%) i można je zmieniać myszką; mniejsze okna też się mieszczą. Test na Windows przy budowaniu: 431 OK.
- **2.3.0** (24.12.2026) – Bramka PRO (druga, zaawansowana bramka szumów: wyprzedzenie, ekspander, filtry detektora, nauka progu), przycisk A/B do porównania dwóch ustawień oraz zestawy kostek w pedalboardzie (zapis i wczytanie własnych łańcuchów). Test na Windows przy budowaniu: 426 OK.
- **2.1.1** (24.12.2026) – poprawka niezawodności: bezpieczniejszy wybór zestawu perkusji, pogłosu i paczki, zapora na błędne próbki dźwięku na wyjściu, okienka komunikatów nie wstrzymują programu. Test na Windows przy budowaniu: 411 OK.
- **2.1.0** (22.12.2026) – nowy moduł ROOM: piec w prawdziwym pomieszczeniu. Trójwymiarowy pokój z kolumną, głośnikami i mikrofonami, sześć modułów z suwakami, 22 gotowe ustawienia, pogłos płytowy i sprężynowy. Domyślnie wyłączony, dotychczasowe brzmienia bez zmian.
- **2.0.2** (20.12.2026) – nowa ikona programu: na tabliczce kolumny napis „eltronus”. Brzmienie i reszta bez zmian.
- **2.0.1** (19.12.2026) – poprawka wczytywania modeli .nam (błąd „No config parser registered") i czytelniejsze komunikaty o nieznanych formatach modeli.
- **2.0.0** (19.12.2026) – nowa duża wersja: opcjonalna lokalna SI (modele .nam zamiast przedwzmacniacza), domyślnie wyłączona; liczy wszystko na Twoim komputerze i niczego nie wysyła (jedyne połączenie to sprawdzanie aktualizacji, GitHub widzi wtedy adres IP; można je wyłączyć).
- **1.7.8** (19.12.2026) – przycisk MUTE: jedno kliknięcie wycisza całe wyjście (wtyczka i osobny program).
- **1.7.7** (19.12.2026) – echo, chorus i flanger bliżej fizyki: górne tony nie tracą blasku przy każdej powtórce (interpolacja sześcienna).
- **1.7.6** (19.12.2026) – druga, butikowa skórka wszystkich kostek pedalboardu (przycisk „Kostki: normalne / butikowe”).
- **1.7.5** (19.12.2026) – pogłos pomieszczeń bliżej fizyki (górne tony nie wygasają już za szybko) oraz 6 nowych brzmień STONER (nieodsłuchane).
- **1.7.4** (18.12.2026) – porządek w nazwach: „NAPIERDALATOR Eltronus™” (znak ™ przy Eltronus), magnetofon to dodatek, nie główna funkcja.
- **1.7.3** (18.12.2026) – kostka DISTORTION PLUS: mięsistsze brzmienie do death metalu (więcej ciała w niskim środku, wyraźniejszy „warkot”, spokojniejsza góra).
- **1.7.2** (18.12.2026) – w oknie „O wtyczce” na pierwszym miejscu podziękowania dla najbliższych.
- **1.7.1** (18.12.2026) – magnetofon (dodatek) ma skórkę analogową: magnetofon szpulowy z kręcącymi się szpulami i taśmą, dwa wskaźniki wychyłowe VU, metalowe klawisze, gałki głośności i panoramy, drewniany pasek. Skórka nowoczesna zostaje płaska.
- **1.7.0** (18.12.2026) – MAGNETOFON (DODATEK): przycisk MAGNETOFON u góry otwiera prosty magnetofon (ścieżki gitara, bas, perkusja i dowolna; nagrywanie z wtyczki, przycinanie, wycinanie, podział, ściszanie, normalizacja, cofnij, wczytanie pliku, eksport do WAV, samoczynny zapis projektu). Menu w lewym górnym rogu nazywa się „Opcje” (EN Options, HU Beállítások, RU Настройки).
- **1.6.15** (17.12.2026) – szlif brzmienia i poprawki: kostki przesterowe liczone 4 razy gęściej (mniej cyfrowego „piasku”, to samo brzmienie przy 44,1–192 kHz), tryb BAS przy 96/192 kHz nie traci dołu, uszkodzony plik .txt z tabulaturą nie wywala już programu.
- **1.6.14** (16.12.2026) – wczytywanie i granie tabulatur (tekst .txt i Guitar Pro .gp3/.gp4/.gp5/.gpx/.gp), tabulatury perkusji do automatu, nowa kostka WAH pod pedał ekspresji, nowy ekran powitalny.
- **1.6.13** (15.12.2026) – nowe języki: węgierski (Magyar) i rosyjski (Русский); przy pierwszym starcie program sam wybiera język systemu.
- **1.6.12** (15.12.2026) – aktualizacja pobiera paczkę ze strony wydania na GitHubie, „Otwórz stronę” prowadzi prosto do najnowszego wydania.
- **1.6.11** (14.12.2026) – w oknie nowej wersji przycisk „Zainstaluj teraz”: program sam pobiera nową wersję, sprawdza sumę kontrolną i podmienia plik.
- **1.6.10** (14.12.2026) – poprawki słów w opisach (CZYTAJ, AUDYT). Program działa tak samo jak 1.6.9.
- **1.6.9** (14.12.2026) – **wtyczki VST3 na pedalboardzie**: kafel „+ Wtyczka VST3” wkłada efekt innej firmy; dwa miejsca przed wzmacniaczem i dwa za nim, „Otwórz okno”, stopa = włącz / wyłącz, × = zdejmij; ustawienia zapisują się z projektem. Tylko efekty VST3 (nie instrumenty, nie VST2). Wtyczka z projektu z innego komputera nie wczyta się sama, dopóki sam jej nie wybierzesz na swoim komputerze.
- **1.6.8** (14.12.2026) – **mikrofony przy kolumnie**: kliknij głośnik na obrazku kolumny, żeby postawić przy nim mikrofon (do 4), albo środek, żeby postawić mikrofon centralny; każde ustawienie jest liczone osobno, głośność wyrównana (pomiary: POMIARY_MIKROFONOW.txt w paczce). **Dwie nowe kostki** w stylu czarnych kostek z lat 90.: DISTORTION PLUS i FLANGER 90. **Porządki w oknie**: góra w dwóch blokach, rozwijane „Menu”, duże przyciski „Postaw kawę autorowi” i „Zaobserwuj na Facebooku”, okno w kolorach granatowo-czarnych. **Nowy ekran powitalny** w klimacie rzymskiego cesarstwa.
- **1.6.7** (13.12.2026) – **szlif symulacji**: to samo brzmienie ma tę samą barwę przy 44,1/48, 88,2/96 i 176,4/192 kHz (wcześniej przy 96 i 192 kHz góra wychodziła o 2–3 dB jaśniejsza). Ugięcie zasilacza reaguje w tym samym czasie przy każdej częstotliwości. Przy 44,1 i 48 kHz brzmienia bez zmian.
- **1.6.6** (13.12.2026) – **nowy ekran powitalny**: gotycki krój napisu, księżyc nad sceną, mgła, ciemniejszy klimat. Brzmienia bez zmian.
- **1.6.5** (13.12.2026) – przycisk **„Postaw kawę”** (otwiera buycoffee.to/strzygatv w przeglądarce). Dobrowolne, program jest i zostanie darmowy. Brzmienia bez zmian.
- **1.6.4** (13.12.2026) – **nowe, opisowe nazwy brzmień** (np. „Sprzęt: brytyjski crunch lampowy”, „STYL: czołg”). Same brzmienia bez zmian, kolejność na liście ta sama.
- **1.6.3** (12.12.2026) – **stroik z wyborem wzorca stroju:** A = 440 Hz, 432 Hz i inne (415, 430, 435, 438, 442, 444, 446), wybór jest zapamiętywany. Wszystkie stroje sprawdzone nuta po nucie.
- **1.6.2** (12.12.2026) – dopisek „Jedyne oryginalne źródło”. Nowy ekran powitalny: kartka ze zdjęciem wypalona jak wyjęta z ognia, popiół, w tle koncert. Brzmienia bez zmian.
- **1.6.1** (11.12.2026) – **szlif brzmień.** Wszystkie brzmienia gitarowe wyrównane głośnością (przełączanie presetów nie skacze głośnością), bramka szumów ucisza przerwy w trzech brzmieniach (brytyjski crunch, brytyjska lampa 100 W, Unitros), żadne brzmienie nie przesterowuje wyjścia. Charakter brzmień bez zmian.
- **1.6.0** (11.12.2026) – **nowa nazwa: NAPIERDALATOR™ Eltronus.** Nowe napisy na wzmacniaczu i kolumnie, nowa nazwa pliku programu i paczki. Ustawienia i własne presety przenoszą się same. Brzmienia bez zmian.
- **1.5.3** (11.12.2026) – autoaktualizacja (tylko za zgodą), własny znak „UNITROS ELTRUS” na wzmacniaczu i kolumnie.
- **1.5.2** (11.12.2026) – zdjęcie autora bez ramki: wygląda jak podarta, zniszczona kartka z ksero.
- **1.5.1** (11.12.2026) – ekran powitalny widać pełne 5 sekund, portret autora także w oknie „O wtyczce / prawa” i w zgłoszeniu błędu, sprawdzanie nowej wersji przez internet (tylko za zgodą).
- **1.5.0** (11.12.2026) – **automat perkusyjny** (siatka, pliki MIDI, wbudowane bębny albo własna wtyczka VST3), zgłaszanie błędów z kodem, ekran powitalny. Wzmacniacz i brzmienia bez zmian.
- **1.0.0** (11.12.2026) – **wersja stabilna po audycie bezpieczeństwa.** Naprawiony błąd pamięci przy wczytywaniu uszkodzonego projektu, plik IR z projektu z innego komputera nie może wskazywać adresu w sieci, za długi plik IR jest przycinany, zepsute liczby w projekcie zamieniają się na domyślne. Zabezpieczenia Windows (CFG, ASLR, DEP). Brzmienia bez zmian.
- **0.9.16 BETA** (10.12.2026) – porządki w nazwach i opisach: wzmacniacz jest w pełni samodzielnym programem i wtyczką.
- **0.9.15 BETA** (10.12.2026) – osobny program obsługuje ASIO (sterownik karty, najmniejsze opóźnienie); automat próbuje go jako pierwszego, potem ASIO4ALL / FlexASIO, potem zwykłe tryby Windows. Licencja GNU GPL 3 i otwarty kod (folder `zrodla`). Nowa ikona.
- **0.9.14 BETA** (10.12.2026) – osobny program: tryb bezpieczny po awarii przy otwieraniu karty, automat ustawia wejście i wyjście na tym samym interfejsie, dziennik błędów w pliku (Ustawienia dźwięku > Pokaż dziennik błędów).
- **0.9.13 BETA** (10.12.2026) – osobny program: „Ustawienia dźwięku” ma opcję „Ustaw kartę automatycznie” (próbuje kolejnych sterowników Windows i buforów, a przy błędzie pokazuje odpowiedź sterownika).
- **0.9.12 BETA** (10.12.2026) – 16 nowych kostek w pedalboardzie: Strefa metalu, Distortion, Korektor 7 pasm, Tłumik szumów, Oktawer, Blues Drive, Fuzz, Auto-wah, Smyczek, Harmonizer, Flanger, Phaser, Tremolo, Super Chorus, Vibrato, Echo taśmowe. Kostki dokłada się przyciskiem „+”, zdejmuje „×”.
- **0.9.11 BETA** (10.12.2026) – Pedalboard: kompresor, overdrive, szwedzka piła, chorus, delay, pogłos (studio nagraniowe, płyta lat 70, sprężyna, hala, katedra, sala prób), echo cyfrowe / taśmowe lat 70 / slapback, limiter na końcu toru. Nowe brzmienie i kolumna STAY BRUTAL. Nazwa NAPIERDALATOR™.
- **0.9.10 BETA** (10.12.2026) – wersja angielska i polska do wyboru oraz druga, nowoczesna skórka (przycisk „Język / wygląd”); w paczce README_EN.txt.
- **0.9.9 BETA** (10.12.2026) – osobny program: poprawka awarii przy zmianie urządzenia dźwiękowego; w pliku CZYTAJ porady, gdy Windows nie chce otworzyć karty.
- **0.9.8 BETA** (10.12.2026) – porządna bramka szumów w osobnym oknie: filtr przydźwięku 50/60 Hz, odszumianie góry, nauka szumu.
- **0.9.7 BETA** (10.12.2026) – szlif: gałki bez trzasków przy kręceniu, przełączanie gitara/bas bez trzasku, czystszy przester basowy, mniejsze zużycie procesora.
- **0.9.6 BETA** (10.12.2026) – tryb BAS do prawdziwej gitary basowej (bez oktawera) i 9 brzmień basowych.
- **0.9.5 BETA** (10.12.2026) – stroik pod niskie stroje.
- **0.9.4 BETA** (10.12.2026) – nowe okno „Korektor i analizator…”: żywe widmo dźwięku i korektor 8-pasmowy z punktami przesuwanymi myszką.
- **0.9.3 BETA** (10.12.2026) – 14 nowych mięsistych brzmień death metalowych. Razem 41 brzmień.
- **0.9.2 BETA** (10.12.2026) – szlif brzmień: czystszy przester (mniej cyfrowych „śmieci”), nowa bramka szumów (cisza w pauzach, nie reaguje na przydźwięk 50 Hz), wyrównana głośność presetów.
- **0.9.1 BETA** (10.12.2026) – wygląd jak prawdziwy Eltronus (czarny panel, kolumna z tabliczką, działający miernik), przycisk „Ustawienia dźwięku…” w osobnym programie, gitara słyszalna od razu, nowa dedykacja.
- **0.9.0 BETA** (09.12.2026) – pierwsze publiczne wydanie.

Numer wersji widać w oknie programu, u góry po prawej.

## Prawa i licencja

© Ron Cyanide / FEKALIA DIABŁA. Program jest bezpłatny i ma otwarty kod na licencji **GNU GPL w wersji 3** ([LICENSE](LICENSE)) z warunkami dodatkowymi autora ([LICENCJA_WARUNKI_DODATKOWE.txt](LICENCJA_WARUNKI_DODATKOWE.txt)). Wolno go używać, kopiować, zmieniać i rozdawać dalej na warunkach tej licencji. Warunki autora, które obowiązują każdego:

1. Autor (Ron Cyanide / FEKALIA DIABŁA) i link do jego strony muszą zostać w kodzie, w opisie i w oknie „O wtyczce / prawa”.
2. Zmieniona wersja musi być wyraźnie oznaczona jako zmieniona: kto i kiedy.
3. Nazwa i znak towarowy NAPIERDALATOR™ nie są objęte licencją. Zmienioną wersję trzeba wydać pod inną nazwą.

Kod źródłowy wtyczki i osobnego programu jest w folderze [zrodla](zrodla). Program jest udostępniany „tak jak jest”, bez gwarancji.

**English:** free and open source under the GNU GPL version 3 with the author's additional terms (attribution must be kept, modified versions must be marked and released under a different name, no rights to the NAPIERDALATOR™ name and mark). Source code: folder [zrodla](zrodla).

Zbudowano na JUCE (licencja AGPL 3). ASIO is a trademark and software of Steinberg Media Technologies GmbH. VST is a registered trademark of Steinberg Media Technologies GmbH.

Kolumny i mikrofony to model matematyczny, a nie pomiary prawdziwego sprzętu. Nazwy „57” i „421” oraz opisy brzmień („brytyjski”, „amerykański”, „szwedzki”) mówią tylko o stylu. Wygląd nawiązuje do polskiego wzmacniacza Eltronus jako hołd; grafika jest narysowana od zera (render komputerowy), to nie są zdjęcia. Znak „UNITROS ELTRUS” na obudowie jest własny, zmyślony; program nie jest powiązany z żadnym producentem sprzętu. Zbudowano na bibliotece JUCE 8. VST jest znakiem towarowym Steinberg Media Technologies GmbH.
