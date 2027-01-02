// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR Bramka PRO - silnik bramki szumow / ekspandera. Czysty C++ (bez JUCE), jeden plik, do wstawienia w dowolny program.
// (c) Ron Cyanide / FEKALIA DIABLA.
// Tor: detektor (kopie sygnalu przez filtr gornoprzepustowy i dolnoprzepustowy, szczyt z obu kanalow) -> decyzja (prog, histereza, podtrzymanie
// albo ekspander ze stosunkiem) -> wygladzanie wzmocnienia w dB (atak / zanikanie) -> sygnal opozniony o "wyprzedzenie" x wzmocnienie.
// Wyprzedzenie: bramka widzi dzwiek wczesniej, niz go przepuszcza, wiec otwiera sie przed atakiem kostki (nie obcina poczatku nuty).
#pragma once
#include <atomic>
#include <cmath>
#include <vector>
#include <algorithm>

namespace ngt
{
enum { pOn, pThr, pRange, pAttack, pHold, pRelease, pHyst, pLook, pHp, pLp, pMode, pRatio, pListen, pOut, pCount };
struct Spec { const char* id; const char* name; float lo, hi, def, step; int kind; };     // kind: 0 liczba, 1 przelacznik, 2 tryb
static const Spec kSpecs[pCount] = {
    { "on", "Włączona", 0, 1, 1, 1, 1 },
    { "thr", "Próg", -80, 0, -50, 0.5f, 0 },
    { "range", "Redukcja", -90, 0, -60, 1, 0 },
    { "attack", "Atak", 0.05f, 50, 0.5f, 0.05f, 0 },
    { "hold", "Podtrzymanie", 0, 500, 40, 1, 0 },
    { "release", "Zanikanie", 5, 2000, 120, 1, 0 },
    { "hyst", "Histereza", 0, 12, 4, 0.5f, 0 },
    { "look", "Wyprzedzenie", 0, 10, 2, 0.1f, 0 },
    { "hp", "Detektor: od", 20, 2000, 100, 1, 0 },
    { "lp", "Detektor: do", 150, 20000, 20000, 10, 0 },
    { "mode", "Tryb", 0, 1, 0, 1, 2 },
    { "ratio", "Stosunek", 1.2f, 10, 2, 0.1f, 0 },
    { "listen", "Odsłuch detektora", 0, 1, 0, 1, 1 },
    { "out", "Głośność wyjścia", -12, 12, 0, 0.1f, 0 } };
static const char* const kModeNames[2] = { "Bramka", "Ekspander" };

struct Preset { const char* name; float thr, range, attack, hold, release, hyst, look, hp, lp, mode, ratio; };
static const Preset kPresets[] = {
    { "Gitara – uniwersalna",                    -50, -60, 0.5f,  40, 120, 4, 2.0f, 100, 20000, 0, 2 },
    { "Gitara hi-gain – ciasne staccato",        -42, -90, 0.2f,  12,  30, 3, 3.0f, 140,  8000, 0, 2 },
    { "Gitara – solo, długie wybrzmiewanie",     -56, -40, 1.0f, 220, 600, 6, 2.0f, 100, 20000, 0, 2 },
    { "Gitara – tylko ścisz szum (naturalnie)",  -48, -24, 2.0f,  80, 300, 0, 2.0f, 110, 20000, 1, 2.0f },
    { "Bas",                                     -48, -50, 1.5f,  80, 200, 5, 3.0f,  40,  5000, 0, 2 },
    { "Wokal – oddechy i szum pomieszczenia",    -45, -18, 3.0f, 150, 350, 0, 5.0f, 120, 12000, 1, 1.8f },
    { "Wokal growl – twarde cięcie",             -40, -50, 1.0f,  90, 160, 5, 4.0f, 150, 10000, 0, 2 },
    { "Stopa",                                   -30, -60, 0.1f,  60, 110, 4, 2.0f,  30,   200, 0, 2 },
    { "Werbel",                                  -28, -40, 0.1f,  80, 160, 5, 2.0f, 150,  8000, 0, 2 },
    { "Tomy",                                    -30, -70, 0.2f, 120, 350, 5, 2.0f,  60,  1500, 0, 2 },
    { "Mikrofon paczki – przydźwięk i szum",     -52, -70, 0.5f,  50, 150, 5, 2.0f, 220, 20000, 0, 2 } };
static const int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
inline void presetToParams (int i, float* p)                                             // wpisuje preset do tablicy parametrow (wlacznik, odsluch i glosnosc bez zmian)
{
    const Preset& q = kPresets[i < 0 ? 0 : (i >= kNumPresets ? kNumPresets - 1 : i)];
    p[pThr] = q.thr; p[pRange] = q.range; p[pAttack] = q.attack; p[pHold] = q.hold; p[pRelease] = q.release; p[pHyst] = q.hyst; p[pLook] = q.look; p[pHp] = q.hp; p[pLp] = q.lp; p[pMode] = q.mode; p[pRatio] = q.ratio;
}

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    void set (bool highpass, double fs, double f)
    {
        f = std::max (10.0, std::min (fs * 0.45, f)); const double w = 2.0 * 3.14159265358979323846 * f / fs, c = std::cos (w), al = std::sin (w) / (2.0 * 0.70710678), a0 = 1.0 + al;
        if (highpass) { b0 = (float) ((1 + c) * 0.5 / a0); b1 = (float) (-(1 + c) / a0); b2 = b0; } else { b0 = (float) ((1 - c) * 0.5 / a0); b1 = (float) ((1 - c) / a0); b2 = b0; }
        a1 = (float) (-2.0 * c / a0); a2 = (float) ((1.0 - al) / a0);
    }
    float run (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
};

class Dsp
{
public:
    static constexpr float kMaxLookMs = 10.0f;
    void prepare (double sampleRate)
    {
        fs = sampleRate > 8000.0 ? sampleRate : 48000.0; dlen = (int) (fs * kMaxLookMs / 1000.0) + 8; dl.assign ((size_t) dlen, 0.0f); dr.assign ((size_t) dlen, 0.0f); lastHp = lastLp = -1.0f; reset();
    }
    void reset()
    {
        std::fill (dl.begin(), dl.end(), 0.0f); std::fill (dr.begin(), dr.end(), 0.0f); wp = 0; env = 0.0f; g = 0.0f; open = true; holdCnt = 0; snap = true; fadeLeft = 0;
        for (auto& f : hp) f.reset(); for (auto& f : lp) f.reset();
    }
    double rate() const { return fs; }
    int latencyFor (float lookMs) const { const float m = lookMs < 0 ? 0 : (lookMs > kMaxLookMs ? kMaxLookMs : lookMs); return (int) std::lround (m * fs / 1000.0); }

    // nauka progu: przez "seconds" slucha samego szumu (muzyk nie gra), potem learnedThr = najglosniejszy szum + zapas
    void startLearn (double seconds = 2.0) { learnDone = false; learning = true; learnReq = std::max (1, (int) (seconds * fs)); }   // bezpieczne z watku okna
    std::atomic<bool> learning { false }, learnDone { false }; std::atomic<int> learnReq { 0 }; std::atomic<float> learnedThr { -50.0f };

    // odczyt dla okna: najwyzszy poziom detektora i najglebsza redukcja od ostatniego odczytu (dB), stan bramki
    std::atomic<float> inPeakDb { -120.0f }, grMinDb { 0.0f }, lastInDb { -120.0f }, lastGrDb { 0.0f }; std::atomic<bool> isOpen { true };

    void process (float* l, float* r, int n, const float* p)
    {
        if (dl.empty()) prepare (fs);
        // Wlaczenie, wylaczenie, odsluch i wyprzedzenie przechodza plynnie (10 ms), glosnosc tez: bez trzasku w trakcie grania. Sama nauka progu nie rusza dzwieku.
        const Way want { p[pOn] >= 0.5f ? (p[pListen] >= 0.5f ? 2 : 1) : 0, std::min (dlen - 1, latencyFor (p[pLook])) }; const float outG = std::pow (10.0f, p[pOut] / 20.0f);
        if (snap) { now = was = want; outSm = outG; fadeLeft = 0; snap = false; }
        if (want.kind == 0 && now.kind == 0 && fadeLeft == 0 && ! learning.load())                                // wylaczona: tylko pamiec wyprzedzenia, zeby wlaczenie nie zaczynalo od ciszy
        {
            now = want; for (int i = 0; i < n; ++i) { dl[(size_t) wp] = l[i]; dr[(size_t) wp] = r[i]; if (++wp >= dlen) wp = 0; } return;
        }
        const int fadeN = std::max (1, (int) (0.010 * fs)); const float outK = 1.0f - (float) std::exp (-1.0 / (0.004 * fs));
        const bool expander = p[pMode] >= 0.5f;
        const float thr = p[pThr], range = std::min (0.0f, p[pRange]), hyst = std::max (0.0f, p[pHyst]), ratio = std::max (1.01f, p[pRatio]);
        if (p[pHp] != lastHp) { lastHp = p[pHp]; for (auto& f : hp) f.set (true, fs, lastHp); }
        if (p[pLp] != lastLp) { lastLp = p[pLp]; for (auto& f : lp) f.set (false, fs, lastLp); }
        const bool useLp = lastLp < 19900.0f;
        { const int rq = learnReq.exchange (0); if (rq > 0) { learnMax = -120.0f; learnLeft = rq; learnSkip = std::min (rq / 2, (int) (0.25 * fs)); } }   // pierwsze 250 ms pomijane: wybrzmienie tego, co grano przed kliknieciem
        const float atk = coef (p[pAttack]), rel = coef (p[pRelease]), envRel = (float) std::exp (-1.0 / (fs * 0.004));       // obwiednia szczytowa: natychmiast w gore, 4 ms w dol
        const int holdN = (int) (std::max (0.0f, p[pHold]) * 0.001f * fs);
        float pk = -120.0f, gr = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const float xl = l[i], xr = r[i]; float sl = hp[0].run (xl), sr = hp[1].run (xr); if (useLp) { sl = lp[0].run (sl); sr = lp[1].run (sr); }
            const float det = std::max (std::abs (sl), std::abs (sr)); env = det > env ? det : env * envRel + det * (1.0f - envRel);
            const float lvl = 20.0f * std::log10 (env + 1.0e-7f); if (lvl > pk) pk = lvl;
            if (learnLeft > 0) { if (learnSkip > 0) --learnSkip; else if (lvl > learnMax) learnMax = lvl; if (--learnLeft == 0) { learnedThr = std::max (-80.0f, std::min (0.0f, learnMax + 6.0f)); learning = false; learnDone = true; } }
            float targ;
            if (expander)
            {
                if (lvl >= thr) { targ = 0.0f; holdCnt = holdN; open = true; }
                else if (holdCnt > 0) { --holdCnt; targ = 0.0f; }
                else { targ = std::max (range, (lvl - thr) * (ratio - 1.0f)); open = targ > -3.0f; }
            }
            else
            {
                if (lvl >= thr) { open = true; holdCnt = holdN; }
                else if (lvl < thr - hyst) { if (holdCnt > 0) --holdCnt; else open = false; }
                else if (open) holdCnt = holdN;
                targ = open ? 0.0f : range;
            }
            g += (targ - g) * (targ > g ? atk : rel); if (g < gr) gr = g;
            dl[(size_t) wp] = xl; dr[(size_t) wp] = xr; 
            if (fadeLeft == 0 && ! (now == want))
            {
                if (now.kind == 0) { outSm = outG; if (learnLeft == 0) { g = 0.0f; open = true; holdCnt = holdN; } }      // wlaczenie: od otwartej
                was = now; now = want; fadeLeft = fadeN;
            }
            if (outSm != outG) { outSm += (outG - outSm) * outK; if (std::abs (outSm - outG) < 1.0e-5f) outSm = outG; }
            const float gl = std::exp (g * 0.11512925f) * outSm;
            auto take = [&] (const Way& w, float& a, float& b)
            {
                if (w.kind == 0) { a = xl; b = xr; return; }
                if (w.kind == 2) { a = sl * outSm; b = sr * outSm; return; }
                int rp = wp - w.look; if (rp < 0) rp += dlen; a = dl[(size_t) rp] * gl; b = dr[(size_t) rp] * gl;
            };
            float yl, yr; take (now, yl, yr);
            if (fadeLeft > 0) { float ol, orr; take (was, ol, orr); const float k = (float) --fadeLeft / (float) fadeN; yl += (ol - yl) * k; yr += (orr - yr) * k; }
            if (++wp >= dlen) wp = 0;
            l[i] = yl; r[i] = yr;
        }
        if (! (env < 1.0e6f) || ! (g <= 0.0f) || ! (g > -400.0f)) { env = 0.0f; g = 0.0f; for (auto& f : hp) f.reset(); for (auto& f : lp) f.reset(); }      // bledna liczba na wejsciu nie zostaje w pamieci
        if (pk > inPeakDb.load()) inPeakDb = pk; if (gr < grMinDb.load()) grMinDb = gr; lastInDb = pk; lastGrDb = gr; isOpen = open;
    }
private:
    struct Way { int kind, look; bool operator== (const Way& o) const { return kind == o.kind && look == o.look; } };      // kind: 0 bez bramki, 1 bramka, 2 odsluch detektora
    Way now { 0, 0 }, was { 0, 0 }; int fadeLeft = 0; float outSm = 1.0f; bool snap = true;
    float coef (float ms) const { return 1.0f - (float) std::exp (-2.2 / (std::max (0.01f, ms) * 0.001 * fs)); }      // czas = dojscie do ok. 90 % drogi (w dB)
    double fs = 48000.0; std::vector<float> dl, dr; int dlen = 0, wp = 0, holdCnt = 0, learnLeft = 0, learnSkip = 0; float env = 0, g = 0, lastHp = -1, lastLp = -1, learnMax = -120; bool open = true; Biquad hp[2], lp[2];
};
} // namespace ngt
