// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRONUS - galka LAMPA: zuzyty, mocno rozgrzany piec lampowy. Stopien nieliniowy za wzmacniaczem, przed kolumna, liczony w gestym probkowaniu.
// Co dodaje (wszystko zalezy od grania; w ciszy nie ma ani szumu, ani przydzwieku):
//  - lampa z przesunietym punktem pracy: harmoniczne parzyste i chropowatosc takze w wybrzmieniu, nie tylko w ataku,
//  - punkt pracy wedruje za obwiednia i za dolem struny (prad siatki, slaby zasilacz): akordy "gotuja sie" zamiast stac w miejscu,
//  - tetnienie zasilacza 100 Hz pod obciazeniem: miedzy dzwiekami pojawiaja sie ciche, nieczyste domieszki ("duchy"),
//  - koncowka mocy z wystyglym pradem spoczynkowym: chropowate przejscie przez zero,
//  - przytlumiony szklisty wierzch powyzej kilku kHz.
// Glosnosc jest wyrownywana do sygnalu wejsciowego, wiec galka zmienia charakter, a nie poziom (i nie podnosi szumu gitary). 0 = stopien pominiety, sygnal co do bitu bez zmian.
#pragma once
#include <cmath>

namespace eltlamp
{
class Stage
{
public:
    void prepare (double rate)
    {
        sr = rate; const double w = 6.283185307179586 / sr;
        aLow = 1.0 - std::exp (-w * 140.0); aTop = 1.0 - std::exp (-w * 4300.0); aMid = 1.0 - std::exp (-w * 8000.0); aDc = 1.0 - std::exp (-w * 18.0);
        up = 1.0 - std::exp (-1.0 / (0.004 * sr)); dn = 1.0 - std::exp (-1.0 / (0.120 * sr)); aPow = 1.0 - std::exp (-1.0 / (0.030 * sr)); aAmt = 1.0 - std::exp (-1.0 / (0.015 * sr)); rel = std::exp (-1.0 / (0.060 * sr));
        const double r = 6.283185307179586 * 100.0 / sr; rc = std::cos (r); rs = std::sin (r); reset();
    }
    void reset() { low = dc1 = dc2 = mid = top = env = pIn = pOut = amt = pk = 0; oc = 1; os = 0; idle = true; }
    void process (float* x, int n, float knob)                                       // knob 0-10
    {
        const double target = knob > 0.0f ? (knob < 10.0f ? 0.1 * (double) knob : 1.0) : 0.0;      // nie-liczba = 0
        if (target <= 0.0 && idle) return;
        idle = false;
        for (int i = 0; i < n; ++i)
        {
            amt += (target - amt) * aAmt; const double a = amt, in = (double) x[i];
            low += (in - low) * aLow; const double hi = in - low;
            const double e = std::abs (in); env += (e - env) * (e > env ? up : dn);
            const double c = oc * rc - os * rs; os = os * rc + oc * rs; oc = c;                                          // 100 Hz (wyprostowana siec)
            // lampa 1: punkt pracy = stale przesuniecie + obwiednia + dol struny + tetnienie
            const double norm = 1.0 / (0.12 + env), drive = 1.0 + 4.5 * a;                                              // cicho grany dzwiek tez dostaje brudu, ale mniej niz mocny
            const double bias = a * (0.35 + 0.55 * env + (0.8 + 1.2 * a) * low * norm + (0.25 + 0.55 * a) * env * norm * os);
            const double u = hi * norm * drive; double y = sat (u + bias) - sat (bias);
            dc1 += (y - dc1) * aDc; y -= dc1; mid += (y - mid) * aMid;
            // lampa 2 / koncowka: odwrocona faza, chropowate przejscie przez zero
            const double z = mid * (1.0 + 1.6 * a) - 0.30 * a * sat (mid * 7.0), b2 = 0.30 * a; y = sat (z - b2) + sat (b2);
            dc2 += (y - dc2) * aDc; y -= dc2;
            top += (y - top) * aTop; y = top + (y - top) * (1.0 - 0.85 * a);
            const double wetHi = y * (0.12 + env), m = a < 0.25 ? 4.0 * a : 1.0, w = m * (0.45 + 0.45 * a);            // pierwsze cwierc obrotu wprowadza brud plynnie
            const double out = low + hi * (1.0 - w) + wetHi * w;
            pIn += (in * in - pIn) * aPow; pOut += (out * out - pOut) * aPow;
            const double g = std::sqrt ((pIn + 1.0e-9) / (pOut + 1.0e-9));
            // szczyty nie wyzsze niz przed stopniem: miekkie kolano przy biezacym szczycie wejscia (wyjscie sie nie przesteruje)
            pk = e > pk ? e : pk * rel; double v = out * (g < 4.0 ? g : 4.0); const double p = pk + 1.0e-6, t = std::abs (v) / p;
            if (t > 0.7) v = (v > 0 ? p : -p) * (0.7 + 0.3 * sat ((t - 0.7) / 0.3));
            x[i] = (float) (v * (1.0 - 0.12 * a));                                     // kolumna potrafi podniesc szczyty zmienionego przebiegu: zapas do ok. 1 dB
        }
        if (target <= 0.0 && amt < 1.0e-4) reset();                                   // galka na zerze: po wygaszeniu stopien znika z toru
        const double k = 1.5 - 0.5 * (oc * oc + os * os); oc *= k; os *= k;           // generator nie rozjezdza sie w dlugiej sesji
    }
private:
    static double sat (double x)                                                      // tanh, przyblizenie wymierne
    {
        if (x > 4.9) return 1.0; if (x < -4.9) return -1.0; const double q = x * x;
        return x * (135135.0 + q * (17325.0 + q * (378.0 + q))) / (135135.0 + q * (62370.0 + q * (3150.0 + 28.0 * q)));
    }
    double sr = 384000.0, aLow = 0, aTop = 0, aMid = 0, aDc = 0, up = 0, dn = 0, aPow = 0, aAmt = 0, rc = 1, rs = 0;
    double low = 0, dc1 = 0, dc2 = 0, mid = 0, top = 0, env = 0, pIn = 0, pOut = 0, amt = 0, pk = 0, rel = 1, oc = 1, os = 0; bool idle = true;
};
} // namespace eltlamp
