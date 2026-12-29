// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRONUS - wzmacniacz 2. generacji (modelowanie "Nowe"). Caly tor nieliniowy (stopnie lampowe, barwa, koncowka mocy, glosnik
// jako obciazenie) liczony w gestym probkowaniu. Wartosci dobrane pomiarem: podbicie, pasma, harmoniczne i dynamika porownane
// ze zmierzonymi wzmacniaczami. Nie ma tu zadnych nagran ani gotowych modeli - to wlasne rownania.
// Czego nie bylo w modelowaniu klasycznym:
//  - dol jest odchudzany PRZED przesterem (kondensatory miedzy stopniami), a wraca ZA koncowka mocy - przester jest czytelny, a dol zostaje,
//  - kazda lampa ma punkt pracy (harmoniczne parzyste takze przy cichym graniu), a kolejne stopnie odwracaja faze,
//  - prad siatki: mocne uderzenie przesuwa punkt pracy lampy i ten wraca w kilkanascie milisekund,
//  - koncowka mocy ma zasilacz, ktory siada (obniza sufit), i glosnik jako obciazenie (rezonans na dole, uniesiona gora).
#pragma once
#include <cmath>
#include <algorithm>

namespace elt2
{
// Filtry w double: przy 350-400 kHz filtr 100 Hz w pojedynczej precyzji mialby wyrazny blad
struct Flt
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    double run (double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
    void set (double nb0, double nb1, double nb2, double a0, double na1, double na2) { b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0; a1 = na1 / a0; a2 = na2 / a0; }
    static double W (double sr, double f) { return 6.283185307179586 * std::min (f, sr * 0.45) / sr; }
    void peak (double sr, double f, double db, double q)
    { const double A = std::pow (10.0, db / 40.0), w = W (sr, f), al = std::sin (w) / (2.0 * q), c = std::cos (w); set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
    void lowShelf (double sr, double f, double db, double q = 0.707)
    { const double A = std::pow (10.0, db / 40.0), w = W (sr, f), al = std::sin (w) / (2.0 * q), c = std::cos (w), sa = 2.0 * std::sqrt (A) * al;
      set (A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa), (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa); }
    void highShelf (double sr, double f, double db, double q = 0.707)
    { const double A = std::pow (10.0, db / 40.0), w = W (sr, f), al = std::sin (w) / (2.0 * q), c = std::cos (w), sa = 2.0 * std::sqrt (A) * al;
      set (A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa), (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa); }
    void lowPass (double sr, double f, double q = 0.707)
    { const double w = W (sr, f), al = std::sin (w) / (2.0 * q), c = std::cos (w); set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al); }
};

static const int kStages = 4;
struct Stage { double db, hp, lp, bias; };                                  // wzmocnienie, kondensator sprzegajacy ZA lampa (Hz), pojemnosci lampy (Hz), punkt pracy
struct Voice
{
    int n; Stage s[kStages];
    double brightHz, brightDb;                                                // gora podniesiona przed przesterem
    double scoopHz, scoopDb, scoopQ;                                          // wlasna barwa wzmacniacza (zapadniecie dolnego srodka za koncowka mocy)
    double drive, sag;                                                        // koncowka mocy: wysterowanie, jak bardzo siada zasilacz
    double resDb, airDb;                                                      // glosnik jako obciazenie: rezonans ok. 105 Hz i gora
    double lp, makeup;                                                        // transformator, wyrownanie glosnosci wzgledem modelowania klasycznego (dB)
    bool solid;                                                               // tranzystorowy: symetryczny, twardszy, bez siadania
};
static const int kNumVoices = 8;
static const Voice kVoices[kNumVoices] = {
    // Czysty
    { 2, { { 15, 90, 14000, 0.22 }, { 9, 40, 14000, 0.16 }, {}, {} },                      1800, 4.0, 480, -3.5, 0.6, 0.9, 0.25, 5.0, 4.0, 12000, -1.7, false },
    // Przester klasyczny
    { 2, { { 21, 200, 11000, 0.25 }, { 19, 60, 12000, 0.20 }, {}, {} },                    1800, 4.0, 480, -4.0, 0.6, 1.5, 0.30, 6.0, 4.0, 10500, -1.2, false },
    // High gain
    { 3, { { 21, 260, 10000, 0.25 }, { 17, 180, 10500, 0.28 }, { 12, 40, 11000, 0.18 }, {} }, 1900, 4.0, 480, -4.5, 0.6, 1.4, 0.28, 6.5, 4.0, 10000, 0.2, false },
    // Brutal Death
    { 4, { { 20, 260, 9500, 0.25 }, { 15, 180, 9500, 0.30 }, { 12, 120, 10000, 0.24 }, { 9, 40, 10500, 0.16 } }, 1900, 3.5, 470, -4.5, 0.6, 1.3, 0.22, 7.0, 4.0, 9800, -0.3, false },
    // Buzzsaw
    { 3, { { 22, 170, 10000, 0.30 }, { 18, 130, 10500, 0.32 }, { 14, 40, 11000, 0.18 }, {} }, 1500, 4.0, 450, -4.0, 0.6, 1.4, 0.28, 6.0, 4.0, 10500, -1.4, false },
    // Eltronus (Unitros, tranzystorowy)
    { 1, { { 14, 25, 20000, 0.0 }, {}, {}, {} },                                             1800, 2.5, 500, -1.5, 0.6, 1.5, 0.08, 3.0, 1.5, 13500, 3.6, true },
    // NOKAUT
    { 3, { { 21, 280, 9500, 0.25 }, { 18, 170, 10000, 0.30 }, { 14, 40, 10500, 0.18 }, {} }, 1900, 4.0, 470, -3.5, 0.6, 1.4, 0.24, 7.0, 4.0, 9500, 0.0, false },
    // SOCZYSTY (3.0): brytyjska glowa z grubym srodkiem - dol wchodzi w przester prawie caly (luzno, "tlusto"), malo ostrej gory przed przesterem,
    // dolny srodek uniesiony zamiast zapadnietego, miekki zasilacz (ugina sie pod uderzeniem i oddycha)
    { 3, { { 21, 125, 8000, 0.33 }, { 17, 90, 8500, 0.31 }, { 12, 35, 9500, 0.24 }, {} }, 1500, 2.5, 430, 1.0, 0.55, 1.6, 0.42, 5.5, 2.5, 8800, -2.6, false } };

// tanh: przyblizenie wymierne (blad ponizej 0,0002), kilka razy szybsze od std::tanh
inline double sat (double x)
{
    if (x > 4.9) return 1.0; if (x < -4.9) return -1.0; const double q = x * x;
    return x * (135135.0 + q * (17325.0 + q * (378.0 + q))) / (135135.0 + q * (62370.0 + q * (3150.0 + 28.0 * q)));
}
// Galka GAIN jak potencjometr logarytmiczny: 10 = pelne wzmocnienie, 5 = ok. -11 dB, 2 = ok. -24 dB
inline double taper (double gain) { const double g = 0.1 * std::max (0.0, std::min (10.0, gain)); return 0.015 + 0.985 * g * g; }

class Amp
{
public:
    void prepare (double rate) { sr = rate; model = -1; reset(); }
    void reset()
    {
        for (int i = 0; i < kStages; ++i) { hpX[i] = hpY[i] = lpY[i] = grid[i] = 0; } supply = 0;
        for (auto* f : { &bright, &scoop, &bass, &mid, &treb, &pres, &meat, &res, &air, &ot }) f->reset();
    }
    // galki 0-10; wolane przy zmianie ustawien (watek audio, bez przydzialu pamieci)
    void set (int mdl, double b, double m, double t, double p, double midHz)
    {
        if (mdl < 0) mdl = 0; if (mdl >= kNumVoices) mdl = kNumVoices - 1; if (mdl != model) { model = mdl; reset(); }
        const Voice& v = kVoices[model]; const double w = 6.283185307179586 / sr;
        for (int i = 0; i < v.n; ++i)
        {
            const Stage& s = v.s[i]; k[i] = std::pow (10.0, s.db / 20.0); hpR[i] = std::exp (-w * s.hp); lpA[i] = 1.0 - std::exp (-w * s.lp);
            bias[i] = s.bias; const double th = std::tanh (s.bias); off[i] = th; inv[i] = 1.0 / (1.0 - th * th);
        }
        bright.highShelf (sr, v.brightHz, v.brightDb, 0.5); scoop.peak (sr, v.scoopHz, v.scoopDb, v.scoopQ);
        bass.lowShelf (sr, 100.0, (b - 5.0) * 2.4); mid.peak (sr, midHz, (m - 5.0) * 2.4, 0.9); treb.highShelf (sr, 3200.0, (t - 5.0) * 2.4); pres.highShelf (sr, 6500.0, (p - 5.0) * 2.4, 0.5);
        meat.peak (sr, 170.0, 1.5, 0.8); res.peak (sr, 105.0, v.resDb, 0.75); air.highShelf (sr, 3400.0, v.airDb, 0.6); ot.lowPass (sr, v.lp);
        chg = 1.0 - std::exp (-1.0 / (0.0025 * sr)); dis = std::exp (-1.0 / (0.014 * sr)); supUp = 1.0 - std::exp (-1.0 / (0.012 * sr)); supDn = 1.0 - std::exp (-1.0 / (0.075 * sr));
        outG = std::pow (10.0, v.makeup / 20.0);
    }
    void process (float* x, int n, double g0, double dg)
    {
        const Voice& v = kVoices[model < 0 ? 0 : model]; double tp = taper (g0); const double dt = n > 0 ? (taper (g0 + dg * n) - tp) / n : 0.0;
        for (int i = 0; i < n; ++i)
        {
            tp += dt; double y = bright.run ((double) x[i]) * tp;
            if (v.solid) y = solidStage (y); else for (int s = 0; s < v.n; ++s) y = tube (s, y);
            y = bass.run (y); y = mid.run (y); y = treb.run (y); y = pres.run (y);
            // koncowka mocy: zasilacz siada od pobieranego pradu i obniza sufit
            const double head = 1.0 / (1.0 + v.sag * supply), d = y * v.drive / head;
            y = v.solid ? hard (d) * head : sat (d) * head;
            const double a = std::abs (y); supply += (a - supply) * (a > supply ? supUp : supDn);
            y = scoop.run (y); y = meat.run (y); y = res.run (y); y = air.run (y); y = ot.run (y);
            x[i] = (float) (y * outG);
        }
    }
private:
    double tube (int s, double x)
    {
        double u = x * k[s] - grid[s];
        if (u > 0.9)
        {
            const double t = u - 0.9; grid[s] += (0.35 * std::min (t, 10.0) - grid[s]) * chg; u = 0.9 + (t < 0.6 ? t - 0.458333 * t * t : 0.165 + 0.45 * t);    // lagodne kolano
        }        // prad siatki: obciaza sygnal i laduje kondensator
        else grid[s] *= dis;
        const double y = -(sat (u + bias[s]) - off[s]) * inv[s];                                                                     // lampa odwraca faze
        return couple (s, y);
    }
    double couple (int s, double y) { const double h = y - hpX[s] + hpR[s] * hpY[s]; hpX[s] = y; hpY[s] = h; lpY[s] += lpA[s] * (h - lpY[s]); return lpY[s]; }
    static double hard (double v) { const double a = v * v * v, q = a * a; return v / std::cbrt (std::sqrt (1.0 + q)); }                             // v / (1 + v^6)^(1/6)
    double solidStage (double x) { return couple (0, sat (x * k[0])); }
    double sr = 384000.0, k[kStages] {}, hpR[kStages] {}, lpA[kStages] {}, bias[kStages] {}, off[kStages] {}, inv[kStages] {}, hpX[kStages] {}, hpY[kStages] {}, lpY[kStages] {}, grid[kStages] {};
    double supply = 0, chg = 0, dis = 0, supUp = 0, supDn = 0, outG = 1; int model = -1;
    Flt bright, scoop, bass, mid, treb, pres, meat, res, air, ot;
};
} // namespace elt2
