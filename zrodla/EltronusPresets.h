// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRONUS - gotowe brzmienia. Pierwsze 19 = brzmienia klasyczne
// z mikrofonem "Neutralny". Dalej nowe brzmienia "NOKAUT".
#pragma once
namespace elt
{
struct Preset
{
    const char* name; int model; float gain, bass, mid, treble, presence, level, gate, tight; int cab;
    int mic1 = 0, mic2 = 0; float mix = 0, pos = 5, dist = 0, thump = 5, lowCut = 0, highCut = 10; int boost = 0;
};
static const Preset kPresets[] = {
    { "Szwedzki death metal – piła", 4, 9.5f, 8.5f, 3.0f, 7.5f, 6.0f, 5.1f, 3.0f, 3.5f, 0 },
    { "Angielski death metal – czołg", 2, 8.0f, 6.5f, 6.5f, 5.5f, 5.0f, 4.67f, 3.0f, 6.0f, 0 },
    { "Amerykański death metal – Floryda, ciasno", 3, 8.0f, 5.5f, 3.5f, 6.5f, 6.5f, 5.0f, 4.0f, 7.5f, 0 },
    { "Amerykański death – mrocznie i brudno", 3, 7.5f, 7.5f, 5.5f, 3.5f, 3.0f, 5.13f, 3.0f, 3.0f, 2 },
    { "War metal – surowizna", 4, 10.0f, 3.5f, 6.0f, 8.5f, 8.0f, 4.77f, 3.0f, 7.0f, 1 },
    { "Eltronus – brzmienie Unitrosa (PRL, tranzystor)", 5, 5.5f, 7.0f, 5.0f, 6.5f, 4.0f, 6.07f, 3.0f, 1.0f, 5 },
    { "Death metal – grobowy, jaskiniowy", 3, 8.0f, 7.5f, 4.5f, 4.0f, 3.5f, 5.0f, 3.0f, 3.0f, 6 },
    { "Death metal – szybki i ostry", 2, 9.0f, 6.0f, 5.0f, 6.5f, 6.0f, 4.73f, 3.0f, 6.0f, 0 },
    { "Polski death metal – szybki, precyzyjny", 3, 8.5f, 6.5f, 5.0f, 6.0f, 6.0f, 4.8f, 3.0f, 7.0f, 0 },
    { "Black metal – zimny, cienki", 4, 8.0f, 5.0f, 6.0f, 7.5f, 7.0f, 4.5f, 3.0f, 4.0f, 7 },
    { "Black/speed metal – brudny, lata 80.", 2, 7.0f, 5.0f, 6.5f, 6.5f, 5.0f, 4.6f, 3.0f, 3.0f, 6 },
    { "Sprzęt: brytyjska lampa 100 W, lata 70.", 1, 7.0f, 6.0f, 7.0f, 6.5f, 5.0f, 4.83f, 3.0f, 4.0f, 0 },
    { "Sprzęt: brytyjski high gain, lata 80.", 2, 7.5f, 5.5f, 7.0f, 6.0f, 6.0f, 4.57f, 3.0f, 5.0f, 0 },
    { "Sprzęt: brytyjski high gain, lata 90.", 2, 8.0f, 6.0f, 6.0f, 6.5f, 6.0f, 4.6f, 3.0f, 5.0f, 0 },
    { "Sprzęt: amerykański high gain, lata 90.", 3, 8.5f, 6.0f, 4.5f, 6.5f, 6.5f, 4.87f, 3.0f, 6.0f, 0 },
    { "Sprzęt: amerykański high gain – gruby, nowoczesny", 3, 8.0f, 7.5f, 3.5f, 6.0f, 5.5f, 5.0f, 3.0f, 5.0f, 0 },
    { "Sprzęt: amerykański czysty (combo lampowe)", 0, 3.0f, 5.0f, 4.0f, 6.5f, 5.0f, 8.07f, 1.0f, 2.0f, 1 },
    { "Sprzęt: brytyjski crunch lampowy", 1, 5.0f, 4.0f, 6.0f, 7.0f, 5.5f, 4.87f, 3.0f, 3.0f, 1 },
    { "Sprzęt: szwedzka kostka + brytyjska lampa (piła)", 4, 8.5f, 5.5f, 6.0f, 7.5f, 6.5f, 4.5f, 3.0f, 4.0f, 7 },
    // ---- NOKAUT: nowe brzmienia z nowymi kolumnami i mikrofonami (punkt wyjscia - dostroj gain i bramke do gitary)
    //  name                                                  mdl gain bass mid  treb pres lvl  gate tight cab mic1 mic2 mix  pos  dist thump lc   hc  boost
    { "NOKAUT – Death 4x12, dwa mikrofony (podstawa)",          6, 7.5f, 6.0f, 5.5f, 6.0f, 6.0f, 4.0f, 3.5f, 6.5f, 8,  1,  2, 3.5f, 4.0f, 1.0f, 7.0f, 2.5f, 7.5f, 0 },
    { "NOKAUT – Downtune B/A: dół bez błota",                  6, 7.0f, 5.5f, 6.0f, 5.5f, 5.5f, 4.0f, 4.0f, 8.0f, 8,  1,  2, 3.0f, 4.5f, 0.5f, 6.0f, 3.5f, 7.0f, 0 },
    { "NOKAUT – Szwedzka piła, głośniki 25 W",                4, 9.0f, 7.5f, 4.0f, 7.0f, 6.0f, 4.3f, 3.0f, 4.0f, 9,  1,  4, 2.5f, 3.5f, 2.0f, 6.0f, 2.0f, 8.0f, 0 },
    { "NOKAUT – Floryda: ciasno i do przodu",       3, 8.0f, 6.0f, 4.5f, 6.5f, 6.5f, 4.1f, 4.0f, 7.5f, 10, 1,  2, 4.0f, 4.0f, 1.0f, 6.5f, 3.0f, 7.5f, 2 },
    { "NOKAUT – Brutal / slam: gruby dół, wstęga",             3, 8.5f, 7.0f, 4.5f, 5.5f, 5.0f, 4.6f, 4.5f, 6.0f, 8,  1,  3, 4.5f, 5.5f, 1.5f, 8.0f, 3.0f, 6.5f, 2 },
    { "NOKAUT – Old school UK: środek jak taran",              6, 6.5f, 6.0f, 7.5f, 5.5f, 5.0f, 4.2f, 3.0f, 6.0f, 8,  2,  1, 3.0f, 5.0f, 1.0f, 6.0f, 2.5f, 7.0f, 0 },
    { "NOKAUT – Eltronus + death 4x12 (PRL na sterydach)",   5, 6.0f, 6.5f, 5.5f, 6.0f, 5.0f, 4.7f, 3.0f, 4.0f, 8,  2,  1, 3.0f, 4.5f, 1.0f, 6.5f, 2.5f, 7.5f, 2 },
    { "NOKAUT – War metal: surowo, środek membrany",           4, 10.0f, 4.5f, 6.0f, 7.5f, 7.0f, 3.33f, 3.0f, 7.0f, 7, 1,  0, 0.0f, 2.0f, 0.0f, 5.0f, 2.0f, 8.5f, 0 },
    // ---- STYLE: miesiste brzmienia death metalowe (wlasne interpretacje, nie kopie sprzetu)
    { "STYL: rzeźnia z Florydy", 3, 8.5f, 7.5f, 4.0f, 6.5f, 6.0f, 4.2f, 4.0f, 6.5f, 10, 1, 2, 4.0f, 4.0f, 1.0f, 7.0f, 3.0f, 7.5f, 2 },
    { "STYL: czytelny, środek do przodu", 6, 7.0f, 6.5f, 6.5f, 6.0f, 6.0f, 4.0f, 3.5f, 7.0f, 10, 1, 2, 3.0f, 4.5f, 1.0f, 6.0f, 3.0f, 8.0f, 0 },
    { "STYL: gęsty, ciemny walec", 2, 9.0f, 7.5f, 6.0f, 5.0f, 4.5f, 4.4f, 3.5f, 4.5f, 8, 2, 3, 4.0f, 5.5f, 1.5f, 8.0f, 2.5f, 6.5f, 2 },
    { "STYL: piła z mięsem", 4, 9.5f, 8.0f, 3.5f, 7.5f, 6.0f, 4.3f, 3.0f, 4.0f, 9, 1, 2, 4.0f, 4.0f, 1.5f, 7.0f, 2.0f, 7.5f, 0 },
    { "STYL: piła na maksa", 4, 10.0f, 8.5f, 4.5f, 8.0f, 6.5f, 4.17f, 3.0f, 3.5f, 9, 1, 4, 3.0f, 3.0f, 2.0f, 7.5f, 2.0f, 8.0f, 0 },
    { "STYL: grobowy dół", 4, 9.0f, 7.5f, 3.0f, 7.0f, 5.0f, 4.2f, 3.0f, 3.0f, 8, 2, 3, 3.5f, 5.0f, 1.5f, 6.5f, 3.2f, 6.5f, 0 },
    { "STYL: czołg", 6, 7.5f, 7.0f, 7.0f, 5.0f, 4.5f, 4.1f, 3.0f, 5.5f, 8, 2, 1, 3.5f, 5.5f, 1.0f, 7.5f, 2.5f, 6.5f, 0 },
    { "STYL: brutalny, ciasny", 3, 9.0f, 6.5f, 4.5f, 6.0f, 5.5f, 4.5f, 4.5f, 7.5f, 10, 1, 3, 3.5f, 4.5f, 1.0f, 7.5f, 3.5f, 7.0f, 2 },
    { "STYL: ostry i szybki", 3, 8.5f, 6.5f, 5.0f, 7.0f, 6.5f, 3.9f, 4.0f, 8.0f, 10, 1, 2, 2.5f, 3.5f, 0.5f, 7.0f, 3.5f, 8.0f, 2 },
    { "STYL: melodyjny death, gruby środek", 6, 7.5f, 6.0f, 6.0f, 6.5f, 6.5f, 3.9f, 3.5f, 6.5f, 8, 1, 2, 4.0f, 4.0f, 1.0f, 6.5f, 3.0f, 8.0f, 2 },
    { "STYL: brudny, bagnisty", 2, 8.0f, 8.0f, 6.5f, 5.0f, 4.5f, 4.7f, 3.0f, 3.0f, 6, 2, 3, 5.0f, 6.0f, 2.0f, 8.0f, 2.0f, 6.5f, 0 },
    { "STYL: ciężki death/doom", 4, 8.5f, 7.5f, 6.0f, 6.0f, 5.0f, 3.9f, 3.0f, 4.5f, 8, 2, 1, 3.0f, 5.0f, 1.5f, 8.0f, 2.5f, 7.0f, 0 },
    { "STYL: nisko i potężnie", 3, 8.5f, 7.0f, 4.0f, 6.0f, 6.0f, 4.1f, 4.0f, 6.5f, 8, 1, 2, 4.5f, 4.5f, 1.0f, 7.5f, 3.0f, 7.0f, 2 },
    { "STYL: techniczny, precyzyjny", 6, 8.0f, 6.5f, 5.0f, 6.5f, 6.5f, 4.0f, 4.5f, 8.0f, 10, 1, 2, 3.0f, 4.0f, 0.5f, 7.0f, 3.5f, 8.0f, 2 },
    // ---- STONER: ciezkie, ciepłe, luzne brzmienia (fuzz/lampa lat 70., duzo dolu, ciemna gora, mala bramka, tight nisko) - wlasne interpretacje, nie kopie sprzetu
    { "STONER – gruby fuzzowy walec", 2, 8.0f, 7.5f, 5.5f, 4.5f, 3.5f, 4.9f, 2.0f, 1.5f, 6, 3, 2, 3.5f, 5.0f, 1.5f, 7.0f, 1.5f, 6.5f, 0 },
    { "STONER – lampa lat 70., ciepły crunch", 1, 6.5f, 6.5f, 6.5f, 5.5f, 4.5f, 4.8f, 1.0f, 1.0f, 6, 1, 2, 3.0f, 5.0f, 2.0f, 6.0f, 1.5f, 7.5f, 0 },
    { "STONER – doom, gęsta ściana", 2, 9.0f, 8.5f, 4.5f, 4.0f, 3.0f, 5.1f, 2.5f, 1.0f, 7, 3, 1, 3.5f, 5.0f, 3.0f, 8.0f, 1.5f, 6.0f, 0 },
    { "STONER – psychodeliczny, jaśniejszy fuzz", 1, 8.0f, 5.5f, 6.0f, 6.5f, 5.5f, 4.6f, 1.0f, 1.0f, 7, 4, 1, 4.0f, 4.0f, 2.5f, 5.0f, 2.0f, 8.5f, 0 },
    { "STONER – riff, ciasno i soczyście", 2, 7.5f, 6.5f, 6.0f, 5.5f, 5.0f, 4.4f, 2.5f, 3.5f, 0, 2, 1, 3.0f, 5.0f, 1.5f, 6.5f, 2.5f, 7.5f, 0 },
    { "STONER – solo, pełne i śpiewne", 1, 7.5f, 5.0f, 7.0f, 5.5f, 4.5f, 5.1f, 1.0f, 1.5f, 6, 3, 2, 4.0f, 5.0f, 2.0f, 5.5f, 1.5f, 7.5f, 0 },
    // ---- STAY BRUTAL: najgrubsze brzmienie - ciemny, grobowy walec + uderzenie i czytelnosc NOKAUT-ow, wlasna kolumna
    { "STAY BRUTAL – najgrubsza rzeźnia", 3, 8.8f, 7.5f, 5.0f, 5.5f, 5.0f, 4.4f, 4.0f, 5.5f, 11, 1, 3, 4.5f, 5.0f, 1.5f, 8.5f, 2.5f, 6.5f, 2 },
    // ---- SOCZYSTY ZESTAW (3.0): glowa + kolumna 4x12 z jednego kompletu, od razu gotowe do grania
    { "SOCZYSTY ZESTAW – gruby, mięsisty riff", 7, 7.0f, 6.0f, 6.0f, 5.5f, 5.0f, 3.75f, 2.5f, 3.0f, 12, 1, 2, 4.0f, 4.5f, 1.0f, 6.0f, 2.0f, 7.5f, 0 } };
static const int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
static const int kNumClassicPresets = 19, kStayBrutal = 47, kJuicy = 48;
static const int kNumPresets26 = 48;                                                           // ile bylo brzmien gitarowych do wersji 2.6.1 (za nimi stoja basowe; projekt sprzed 3.0 ma stare numery)
// Poprawka glosnosci (dB) przy nowym modelowaniu, zmierzona (EltronusPomiary --modelowanie): brzmienie ma byc tak glosne, jak przy klasycznym (kilka najostrzej bijacych do ok. 1,5 dB ciszej, zeby szczyty nie przesterowaly wyjscia; Eltronus 4,2 dB i czysty 1,7 dB ciszej, bo przekraczaly 0 dBFS).
static const float kNewGenTrim[] = { 0.2f, -0.2f, -0.2f, -2.9f, -1.7f, -5.3f, 0.0f, -0.2f, -0.1f, 2.0f, 0.3f, 0.4f, -0.1f, -0.1f, -0.1f, -0.5f, -1.7f, -2.5f, 1.9f, -1.0f, -0.8f, -0.5f, -0.1f, -0.8f, 0.1f, -0.4f, -1.2f, -0.9f, -0.4f, 0.3f, -0.4f, -0.8f, 0.9f, 0.0f, -0.5f, -0.1f, -0.8f, 0.7f, 1.2f, -0.6f, -0.6f, 0.6f, -0.4f, -0.1f, -0.0f, -0.4f, 1.5f, -0.8f, 0.0f };
static_assert (sizeof (kNewGenTrim) / sizeof (float) == sizeof (kPresets) / sizeof (kPresets[0]), "kazde brzmienie musi miec swoja poprawke");
static float presetLevel (int i, int gen) { const float v = kPresets[i].level + (gen != 0 ? kNewGenTrim[i] / 3.0f : 0.0f); return v < 0.0f ? 0.0f : v > 10.0f ? 10.0f : v; }      // galka POZIOM: 1 = 3 dB
} // namespace elt
