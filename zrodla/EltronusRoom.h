// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// 2.1.0: modul ROOM w torze wzmacniacza (stereo, za kostkami, przed korektorem i limiterem). Silnik: EltronusRoomDSP.h, okno: EltronusRoomUI.h.
// Zmiana geometrii (wymiary, material, ustawienie) jest liczona poza watkiem dzwieku w drugim egzemplarzu silnika, ktory najpierw po cichu nabiera ogona,
// a potem plynnie przejmuje granie - dlatego przesuwanie suwakow nie trzeszczy.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "EltronusRoomDSP.h"
#include "EltronusLang.h"

namespace eltroom
{
using namespace juce;
struct Spec { const char* id; const char* name; const char* lab; float lo, hi, mid; int kind; };          // kind: 0 liczba, 1 wybor; lab = krotki podpis suwaka
enum Fmt { fNone, fMetre, fMs, fHz, fPct, fMul, fDeg, fPos };
static const Spec kSpecs[nr::pCount] = {
    { "roomType",  "Room: Typ",                      "",             0,     2,      0,     1 }, { "roomW",    "Room: Szerokość pokoju",   "SZEROKOŚĆ",    1.5f, 80,    9,     0 },
    { "roomL",     "Room: Długość pokoju",           "DŁUGOŚĆ",      1.5f,  120,    12,    0 }, { "roomH",    "Room: Wysokość pokoju",    "WYSOKOŚĆ",     1.8f, 50,    5,     0 },
    { "roomFloor", "Room: Podłoga",                  "",             0,     9,      0,     1 }, { "roomCeil", "Room: Sufit",              "",             0,    9,     0,     1 },
    { "roomWall",  "Room: Ściany",                   "",             0,     9,      0,     1 }, { "roomSrcX", "Room: Kolumna lewo-prawo", "LEWO PRAWO",   0.05f, 0.95f, 0.5f, 0 },
    { "roomSrcY",  "Room: Kolumna przód-tył",        "PRZÓD TYŁ",    0.05f, 0.95f,  0.3f,  0 }, { "roomMicD", "Room: Odległość mikrofonów", "ODLEGŁ. MIKR.", 0.2f, 20,  2.5f, 0 },
    { "roomMicSp", "Room: Rozstaw mikrofonów",       "ROZSTAW MIKR.", 0,    3,      0.6f,  0 }, { "roomSrcW", "Room: Rozstaw głośników", "ROZSTAW GŁOŚN.", 0,   3,     0.6f,  0 },
    { "roomPre",   "Room: Pre-delay",                "PRE-DELAY",    0,     250,    25,    0 }, { "roomDecay", "Room: Czas pogłosu",      "CZAS",         0.25f, 4,    1,     0 },
    { "roomEr",    "Room: Wczesne odbicia",          "ODBICIA",      0,     2,      1,     0 }, { "roomTail", "Room: Ogon pogłosu",       "OGON",         0,    2,     1,     0 },
    { "roomDamp",  "Room: Tłumienie góry",           "TŁUMIENIE",    0.3f,  3,      1,     0 }, { "roomMod",  "Room: Modulacja",          "MODUL.",       0,    1,     0.3f,  0 },
    { "roomLow",   "Room: Obcięcie dołu",            "DÓŁ OD",       20,    1000,   150,   0 }, { "roomHigh", "Room: Obcięcie góry",      "GÓRA DO",      1000, 20000, 6000,  0 },
    { "roomGate",  "Room: Brama",                    "",             0,     1,      0,     1 }, { "roomHold", "Room: Brama - trzymanie",  "TRZYMAJ",      20,   600,   200,   0 },
    { "roomRel",   "Room: Brama - zanik",            "ZANIK",        5,     300,    60,    0 }, { "roomMix",  "Room: Miks",               "MIKS",         0,    1,     0.5f,  0 },
    { "roomWidth", "Room: Szerokość stereo",         "STEREO",       0,     2,      1,     0 }, { "roomMicA", "Room: Kąt mikrofonów",     "KĄT MIKR.",    -180, 180,   0,     0 } };
static const char* kTips[nr::pCount] = {
    "", "Szerokość pomieszczenia w metrach. Większy pokój = późniejsze odbicia i dłuższy pogłos.", "Długość pomieszczenia w metrach.", "Wysokość pomieszczenia w metrach.", "", "", "",
    "Gdzie stoi kolumna: od lewej do prawej ściany. Możesz ją też przeciągnąć myszką na rysunku.", "Gdzie stoi kolumna: od przedniej do tylnej ściany. Możesz ją też przeciągnąć myszką na rysunku.",
    "Jak daleko od kolumny stoi para mikrofonów pokojowych. Dalej = więcej pokoju.", "Odstęp między lewym i prawym mikrofonem. Szerzej = szersze stereo.", "Odstęp między lewym i prawym głośnikiem (źródłem dźwięku).",
    "Przerwa przed pogłosem. Kilkanaście milisekund oddziela gitarę od pokoju i zostawia ją z przodu.", "Mnożnik czasu pogłosu. 1,00 = tyle, ile wynika z wymiarów i materiałów.", "Głośność pierwszych odbić od ścian, podłogi i sufitu.",
    "Głośność gęstego ogona pogłosu.", "Jak mocno materiały pochłaniają wysokie tony. Więcej = ciemniejszy pogłos.", "Lekki ruch w ogonie pogłosu, jak chorus. Małe wartości usuwają metaliczny nalot.",
    "Obcina dół w samym pogłosie. Przy niskich strojach podnieś, żeby pokój nie dudnił.", "Obcina górę w samym pogłosie.", "", "Jak długo brama trzyma pogłos po uderzeniu.", "Jak szybko brama urywa pogłos.",
    "Proporcja: 0% = sama gitara, 50% = po równo, 100% = sam pokój. Głośność całości zostaje podobna.", "Szerokość stereo pogłosu. 0 = mono, 1,00 = naturalnie, 2,00 = bardzo szeroko.", "Kąt mikrofonów względem środka pokoju. Możesz je też przeciągnąć myszką na rysunku." };
static inline Fmt fmtOf (int i)
{
    using namespace nr;
    switch (i) { case pW: case pL: case pH: case pMicD: case pMicSp: case pSrcW: return fMetre; case pPre: case pHold: case pRel: return fMs; case pLow: case pHigh: return fHz;
                 case pEr: case pTail: case pMod: case pMix: return fPct; case pDecay: case pDamp: case pWidth: return fMul; case pMicA: return fDeg; case pSrcX: case pSrcY: return fPos; default: return fNone; }
}
static inline String text (int i, float v)
{
    switch (fmtOf (i)) { case fMetre: return String (v, v < 9.995f && i != nr::pW && i != nr::pL && i != nr::pH ? 2 : 1) + " m"; case fMs: return String (roundToInt (v)) + " ms"; case fHz: return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (roundToInt (v)) + " Hz";
                         case fPct: case fPos: return String (roundToInt (v * 100.0f)) + "%"; case fMul: return String::fromUTF8 ("\xc3\x97") + String (v, 2); case fDeg: return String (roundToInt (v)) + String::fromUTF8 ("\xc2\xb0"); default: return String (v, 2); }
}
static inline float parse (int i, const String& t)
{
    const float v = t.retainCharacters ("0123456789.,-").replaceCharacter (',', '.').getFloatValue();
    switch (fmtOf (i)) { case fHz: return t.containsIgnoreCase ("k") ? v * 1000.0f : v; case fPct: case fPos: return v * 0.01f; default: return v; }
}
static inline void addParams (AudioProcessorValueTreeState::ParameterLayout& l)
{
    l.add (std::make_unique<AudioParameterBool> (ParameterID { "roomOn", 1 }, eltlang::tr ("Room: Włączony"), false));
    for (int i = 0; i < nr::pCount; ++i)
    {
        const auto& s = kSpecs[i]; const float def = nr::kPresets[0].v[i];
        if (s.kind == 1)
        {
            StringArray n; if (i == nr::pType) n = { eltlang::tr ("Pokój"), eltlang::tr ("Płyta"), eltlang::tr ("Sprężyna") }; else if (i == nr::pGate) n = { eltlang::tr ("Wyłączona"), eltlang::tr ("Włączona") };
            else for (auto* m : nr::kMatNames) n.add (eltlang::tr (m));
            l.add (std::make_unique<AudioParameterChoice> (ParameterID { s.id, 1 }, eltlang::tr (s.name), n, (int) def));
        }
        else
        {
            NormalisableRange<float> r (s.lo, s.hi); if (s.mid > s.lo && s.mid < s.hi && i != nr::pMicA && i != nr::pSrcX && i != nr::pSrcY) r.setSkewForCentre (s.mid);
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { s.id, 1 }, eltlang::tr (s.name), r, def,
                AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float v, int) { return text (i, v); }).withValueFromStringFunction ([i] (const String& t) { return parse (i, t); })));
        }
    }
}

class Room
{
public:
    std::atomic<float> level { 0.0f };                                              // szczyt wejscia modulu (dla animacji w oknie)

    // ids: identyfikatory parametrow (domyslnie roomType, roomW...); onId = nullptr: modul bez wlacznika (zawsze gra, np. jako samodzielny efekt)
    void attach (AudioProcessorValueTreeState& s, const char* const* ids = nullptr, const char* onId = "roomOn")
    { st = &s; on = onId != nullptr ? s.getRawParameterValue (onId) : nullptr; for (int i = 0; i < nr::pCount; ++i) { id[i] = ids != nullptr ? ids[i] : kSpecs[i].id; raw[i] = s.getRawParameterValue (id[i]); } }
    bool hasSwitch() const { return on != nullptr; }
    bool isOn() const { return on == nullptr || on->load() > 0.5f; }
    bool levelComp = true;                                                          // patrz nr::RoomDSP::levelComp (ustawiac przed prepare)
    void now (float* p) const
    {
        for (int i = 0; i < nr::pCount; ++i) { const float v = raw[i]->load (std::memory_order_relaxed); p[i] = std::isfinite (v) ? jlimit (kSpecs[i].lo, kSpecs[i].hi, v) : nr::kPresets[0].v[i]; }
    }
    void set (int i, float v) { if (auto* p = st->getParameter (id[i])) { const float n = p->convertTo0to1 (jlimit (kSpecs[i].lo, kSpecs[i].hi, v)); if (std::abs (n - p->getValue()) > 1.0e-7f) p->setValueNotifyingHost (n); } }
    void setOn (bool b) { if (on == nullptr) return; if (auto* p = st->getParameter ("roomOn")) p->setValueNotifyingHost (b ? 1.0f : 0.0f); }
    void applyPreset (int k) { if (k < 0 || k >= nr::kNumPresets) return; for (int i = 0; i < nr::pCount; ++i) set (i, nr::kPresets[k].v[i]); setOn (true); }
    int matchPreset() const                                                        // ktory gotowy pokoj jest ustawiony (-1 = wlasne ustawienia)
    {
        float p[nr::pCount]; now (p);
        for (int k = 0; k < nr::kNumPresets; ++k) { bool ok = true; for (int i = 0; i < nr::pCount && ok; ++i) ok = std::abs (p[i] - nr::kPresets[k].v[i]) <= 1.0e-3f * jmax (1.0f, std::abs (p[i])); if (ok) return k; }
        return -1;
    }
    double tailSeconds() const { if (! isOn()) return 0.0; float p[nr::pCount]; now (p); nr::Info i; nr::roomInfo (p, i); return jmin (30.0, (double) jmax (i.rt[0], i.rt[1]) + p[nr::pPre] * 0.001); }

    void prepare (double sr)                                                       // wywolywane, gdy dzwiek stoi
    {
        const SpinLock::ScopedLockType sl (lock); fs = sr; for (auto& e : d) { e.levelComp = levelComp; e.prepare (sr); }
        active = 0; stage = 0; running = false; stale = false; g = 0.0f; primeN = 0; fadeN = 0; instant = on == nullptr; rebuildActive(); ready = true;
    }
    void reset() { const SpinLock::ScopedLockType sl (lock); if (! ready) return; for (auto& e : d) e.reset(); stage = 0; primeN = fadeN = 0; running = false; stale = false; instant = on == nullptr; }      // czysci ogon
    // Watek okna (ok. 20 razy na sekunde): przelicza geometrie po zmianie suwakow.
    void service()
    {
        const ScopedTryLock only (svc); if (! only.isLocked()) return;             // eksport i zegar okna naraz: liczy tylko jeden
        if (! ready || raw[0] == nullptr) return; float p[nr::pCount]; now (p);
        if (! running.load())
        {
            if (! stale.load() && sameGeo (p, built[active])) return;
            const SpinLock::ScopedLockType sl (lock); if (running.load()) return;
            for (auto& e : d) e.reset(); stage = 0; rebuildActive(); stale = false; return;
        }
        if (stage.load (std::memory_order_acquire) != 0) return; const int a = active.load(); if (sameGeo (p, built[a])) return;
        const int b = 1 - a; std::memcpy (built[b], p, sizeof (p)); d[b].reset(); d[b].setParams (p); d[b].build(); stage.store (1, std::memory_order_release);
    }
    void process (float* l, float* r, int n, bool offline)
    {
        if (! ready || raw[0] == nullptr || n <= 0) return; const bool want = isOn();
        if (offline) service();                                                    // eksport do pliku: zmiany (automatyka) od razu, bez czekania na zegar okna
        if (! running.load (std::memory_order_relaxed))
        {
            if (! want) return; const SpinLock::ScopedTryLockType tl (lock); if (! tl.isLocked() || stale.load()) return; running = true; g = instant ? 1.0f : 0.0f; if (! instant && levelComp) d[active].fadeInput(); instant = false;
        }
        for (int o = 0; o < n; o += kMax) if (running.load (std::memory_order_relaxed)) part (l + o, r != nullptr ? r + o : nullptr, jmin (kMax, n - o), want);
    }
    void park() { g = 0.0f; primeN = fadeN = 0; stage = 0; stale = true; running = false; }      // watek dzwieku: wtyczka obejscia, dawny ogon ma nie wrocic (wyczysci go service)
    bool busy() const { return stage.load() != 0; }

private:
    static constexpr int kMax = 512;
    static bool sameGeo (const float* a, const float* b)
    {
        using namespace nr; for (int i : { (int) pType, (int) pW, (int) pL, (int) pH, (int) pFloor, (int) pCeil, (int) pWall, (int) pSrcX, (int) pSrcY, (int) pMicD, (int) pMicSp, (int) pSrcW, (int) pPre, (int) pDecay, (int) pDamp, (int) pMicA })
            if (std::abs (a[i] - b[i]) > 1.0e-6f) return false;
        return true;
    }
    void rebuildActive() { if (raw[0] == nullptr) return; const int a = active; now (built[a]); d[a].setParams (built[a]); d[a].build(); }
    void run (int k, const float* live, float* l, float* r, int n)                 // geometria z chwili przeliczenia, reszta suwakow na zywo
    {
        float p[nr::pCount]; std::memcpy (p, built[k], sizeof (p));
        for (int i : { (int) nr::pEr, (int) nr::pTail, (int) nr::pMod, (int) nr::pLow, (int) nr::pHigh, (int) nr::pGate, (int) nr::pHold, (int) nr::pRel, (int) nr::pMix, (int) nr::pWidth }) p[i] = live[i];
        d[k].setParams (p); d[k].process (l, r, n);
    }
    void part (float* l, float* r, int n, bool want)
    {
        float live[nr::pCount]; now (live); float dl[kMax], dr[kMax], al[kMax], ar[kMax], bl[kMax], br[kMax]; float pk = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float x = std::isfinite (l[i]) ? jlimit (-8.0f, 8.0f, l[i]) : 0.0f, y = r == nullptr ? x : (std::isfinite (r[i]) ? jlimit (-8.0f, 8.0f, r[i]) : 0.0f);
            dl[i] = al[i] = x; dr[i] = ar[i] = y; pk = jmax (pk, std::abs (x), std::abs (y));
        }
        if (pk > level.load (std::memory_order_relaxed)) level.store (pk, std::memory_order_relaxed);
        const int a = active.load (std::memory_order_relaxed); run (a, live, al, ar, n);
        if (stage.load (std::memory_order_acquire) == 1)
        {
            const int b = 1 - a; if (primeN == 0 && fadeN == 0) { primeN = (int) (fs * jlimit (0.08, 0.35, 0.05 + 0.25 * (double) d[b].info().rt[1])); fadeLen = fadeN = (int) (fs * 0.09); }
            FloatVectorOperations::copy (bl, dl, n); FloatVectorOperations::copy (br, dr, n); run (b, live, bl, br, n);
            for (int i = 0; i < n; ++i)
            {
                if (primeN > 0) { --primeN; continue; } if (fadeN > 0) --fadeN;
                const float t = 1.0f - (float) fadeN / (float) fadeLen; al[i] += t * (bl[i] - al[i]); ar[i] += t * (br[i] - ar[i]);
            }
            if (primeN == 0 && fadeN == 0) { active = b; stage.store (0, std::memory_order_release); }
        }
        const float tg = want ? 1.0f : 0.0f, step = 1.0f / (0.03f * (float) fs); float chk = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            g = g < tg ? jmin (tg, g + step) : jmax (tg, g - step); const float x = dl[i] + g * (al[i] - dl[i]), y = dr[i] + g * (ar[i] - dr[i]); chk += x + y;
            if (r != nullptr) { l[i] = x; r[i] = y; } else l[i] = 0.5f * (x + y);
        }
        if (! std::isfinite (chk)) { FloatVectorOperations::copy (l, dl, n); if (r != nullptr) FloatVectorOperations::copy (r, dr, n); g = 0.0f; }
        if (g <= 0.0f && (! want || ! std::isfinite (chk))) { primeN = fadeN = 0; stage = 0; stale = true; running = false; }      // wylaczony: ogon zostanie wyczyszczony przed nastepnym wlaczeniem
    }

    AudioProcessorValueTreeState* st = nullptr; const char* id[nr::pCount] {}; bool instant = false; std::atomic<float>* raw[nr::pCount] {}; std::atomic<float>* on = nullptr;
    nr::RoomDSP d[2]; float built[2][nr::pCount] {}; std::atomic<int> active { 0 }, stage { 0 }; std::atomic<bool> running { false }, stale { false }, ready { false };
    SpinLock lock; CriticalSection svc; double fs = 48000.0; float g = 0.0f; int primeN = 0, fadeN = 0, fadeLen = 1;
};
} // namespace eltroom
