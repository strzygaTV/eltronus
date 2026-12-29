// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// Pomiary brzmien ELTRONUS: glosnosc presetow, pasma, bramka, aliasing.
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include ELT_DSP
#include ELT_PRE
#include "EltronusBass.h"
#include <cstdio>
using namespace juce;
static double SR = 48000.0; static int GEN = 1;                               // modelowanie w pomiarach; ostatni argument "--klasyczne" = 0
// syntetyczna gitara DI (Karplus-Strong z tlumieniem dloni), strój B
static void pluck (std::vector<float>& out, int start, double f, double dur, float amp, float damp, Random& rnd)
{
    const int N = (int) (SR / f); std::vector<float> d ((size_t) N); for (auto& v : d) v = rnd.nextFloat() * 2 - 1;
    float lp = 0; for (int k = 0; k < 3; ++k) for (auto& v : d) { lp += 0.45f * (v - lp); v = lp; }       // przetwornik: mniej gory
    int idx = 0; float prev = 0; const int n = (int) (dur * SR);
    for (int i = 0; i < n && start + i < (int) out.size(); ++i)
    {
        const float y = d[(size_t) idx]; const float nv = damp * (0.5f * (y + prev)); prev = y; d[(size_t) idx] = nv; idx = (idx + 1) % N;
        out[(size_t) (start + i)] += amp * y * jmin (1.0f, (float) i / 40.0f);
    }
}
static std::vector<float> riff (bool withTail)
{
    std::vector<float> x ((size_t) (SR * 8.0), 0.0f); Random rnd (7);
    const double B = 61.74; double t = 0.2;
    for (int i = 0; i < 16; ++i) { pluck (x, (int) (t * SR), B, 0.11, 0.28f, 0.985f, rnd); pluck (x, (int) (t * SR), B * 1.4983, 0.11, 0.2f, 0.985f, rnd); t += 0.125; }   // palm mute 16-tki
    for (double f : { B, B * 1.189, B * 1.335, B * 0.944 }) { for (double m : { 1.0, 1.4983, 2.0 }) pluck (x, (int) (t * SR), f * m, 0.48, 0.25f, 0.9975f, rnd); t += 0.5; }  // akordy
    for (int i = 0; i < 16; ++i) { pluck (x, (int) (t * SR), B * 4.0 * std::pow (2.0, (i % 5) / 12.0), 0.06, 0.2f, 0.995f, rnd); t += 0.0625; }                                // tremolo wysoko
    Random hum (3); for (size_t i = 0; i < x.size(); ++i) x[i] += 0.0004f * std::sin (2.0 * MathConstants<double>::pi * 50.0 * (double) i / SR) + 0.00025f * (hum.nextFloat() * 2 - 1);  // przydzwiek i szum
    (void) withTail; return x;                                                                                                                           // od ~5.2 s: cisza (test bramki)
}
static void setup (elt::Engine& e, const elt::Preset& p, int gen = -1)
{
    if (gen < 0) gen = GEN;
    e.gen = gen; e.prepare (SR, 512); auto& a = e.p; a.gain = p.gain; a.bass = p.bass; a.mid = p.mid; a.treble = p.treble; a.presence = p.presence; a.level = p.level; for (int i = 0; i < elt::kNumPresets; ++i) if (p.name == elt::kPresets[i].name) a.level = elt::presetLevel (i, gen); a.gate = p.gate; a.tight = p.tight;
    a.lowCut = p.lowCut; a.highCut = p.highCut; a.model = p.model; a.boost = p.boost;
    elt::CabSettings c; c.cab = p.cab; c.mic1 = p.mic1; c.mic2 = p.mic2; c.mix = p.mix; c.pos = p.pos; c.dist = p.dist; c.thump = p.thump; c.gen = gen; e.setCab (c);
}
static std::vector<float> run (elt::Engine& e, std::vector<float> x) { for (size_t o = 0; o < x.size(); o += 512) e.process (x.data() + o, nullptr, (int) jmin ((size_t) 512, x.size() - o)); return x; }
static double rmsDb (const float* d, int n) { double s = 0; for (int i = 0; i < n; ++i) s += (double) d[i] * d[i]; return 10.0 * std::log10 (s / n + 1e-20); }
static std::vector<double> spectrum (const float* d, int order)
{
    const int N = 1 << order; dsp::FFT f (order); std::vector<float> w ((size_t) (2 * N), 0.0f);
    for (int i = 0; i < N; ++i) w[(size_t) i] = d[i] * (float) (0.5 - 0.5 * std::cos (2.0 * MathConstants<double>::pi * i / N));
    f.performFrequencyOnlyForwardTransform (w.data()); std::vector<double> m ((size_t) (N / 2)); for (int i = 0; i < N / 2; ++i) m[(size_t) i] = (double) w[(size_t) i] * w[(size_t) i]; return m;
}
int main (int argc, char** argv)
{
    if (argc >= 2 && String (argv[argc - 1]) == "--klasyczne") { GEN = 0; --argc; }
    if (argc == 5 && String (argv[1]) == "--plik")                                    // --plik wejscie.f32 wyjscie.f32 nr_presetu: przepusc wlasne nagranie (mono, float 32, 48 kHz) przez wybrane brzmienie
    {
        MemoryBlock mb; if (! File (argv[2]).loadFileAsData (mb)) { std::printf ("brak pliku\n"); return 1; }
        std::vector<float> in (mb.getSize() / sizeof (float)); std::memcpy (in.data(), mb.getData(), in.size() * sizeof (float)); in.resize ((in.size() + 511) / 512 * 512, 0.0f);
        const int pi = jlimit (0, elt::kNumPresets - 1, String (argv[4]).getIntValue()); elt::Engine e; setup (e, elt::kPresets[pi]); auto y = run (e, in);
        File o (argv[3]); o.deleteFile(); o.appendData (y.data(), y.size() * sizeof (float)); std::printf ("%s: %d probek\n", elt::kPresets[pi].name, (int) y.size()); return 0;
    }
    if (argc >= 2 && String (argv[1]) == "--mik")                                     // --mik: wszystkie ustawienia mikrofonow przy paczce; roznica barwy wzgledem jednego mikrofonu (dB w pasmach) i najglebszy dolek
    {
        const double edges[8] = { 60, 150, 400, 1000, 2500, 5000, 8000, 12000 };
        auto bands = [&] (const elt::CabSettings& cs, std::vector<double>& fine)
        {
            std::vector<double> fr; for (double f = 60.0; f < 12000.0; f *= 1.02) fr.push_back (f);
            fine = elt::cabCurveDb (cs, fr); std::vector<double> b (7, 0.0); std::vector<int> c (7, 0);
            for (size_t i = 0; i < fr.size(); ++i) for (int k = 0; k < 7; ++k) if (fr[i] >= edges[k] && fr[i] < edges[k + 1]) { b[(size_t) k] += std::pow (10.0, fine[i] / 10.0); ++c[(size_t) k]; }
            for (int k = 0; k < 7; ++k) b[(size_t) k] = 10.0 * std::log10 (b[(size_t) k] / jmax (1, c[(size_t) k]) + 1e-20);
            return b;
        };
        for (int cab : { 0, 1 }) for (float dist : { 0.0f, 5.0f, 10.0f })
        {
            elt::CabSettings cs; cs.cab = cab; cs.dist = dist; cs.mics = 1; std::vector<double> f0; const auto b0 = bands (cs, f0);
            std::printf ("\n%s, ODLEGLOSC %.0f  (roznica w dB wzgledem jednego mikrofonu przy glosniku 1)\n%-26s | %5s %5s %5s %5s %5s %5s %5s | %s\n", elt::cabDefs()[(size_t) cab].name, dist, "mikrofony", "-150", "-400", "-1k", "-2k5", "-5k", "-8k", "-12k", "najgl. dolek");
            for (int m = 2; m <= elt::kMicAll; ++m)
            {
                if (elt::micsValid (m, cab) != m) continue;
                cs.mics = m; std::vector<double> f1; const auto b1 = bands (cs, f1); String nm; for (int k = 0; k < 4; ++k) if ((m >> k) & 1) nm << (k + 1) << " "; if (m & 16) nm << "srodek";
                double worst = 0, wf = 0, f = 60.0; for (size_t i = 0; i < f1.size(); ++i, f *= 1.02) if (f > 150.0 && f < 6000.0 && f1[i] - f0[i] < worst) { worst = f1[i] - f0[i]; wf = f; }
                std::printf ("%-26s |", nm.toRawUTF8()); for (int k = 0; k < 7; ++k) std::printf (" %+5.1f", b1[(size_t) k] - b0[(size_t) k]); std::printf (" | %+5.1f dB przy %.0f Hz\n", worst, wf);
            }
        }
        return 0;
    }
    if (argc >= 2 && String (argv[1]) == "--bas")                                     // --bas: presety basowe przy 44,1/96/192 kHz wzgledem 48 kHz + poziom i pasma przy 48 kHz
    {
        const double rates[4] = { 48000.0, 44100.0, 96000.0, 192000.0 }; const double edges[9] = { 0, 45, 80, 250, 800, 2500, 5000, 8000, 20000 };
        std::printf ("BAS: pasma <45 -80 -250 -800 -2k5 -5k -8k -20k\n"); double worst = 0;
        for (int pi = 0; pi < eltbass::kNumPresets; ++pi)
        {
            double ref[10] {}; String line;
            for (int ri = 0; ri < 4; ++ri)
            {
                SR = rates[ri]; const int n = (int) (SR * 3.0); std::vector<float> x ((size_t) ((n + 511) / 512 * 512), 0.0f);
                for (int note = 0; note < 6; ++note)
                {
                    const double t0 = 0.1 + note * 0.45, tau = 0.5, f0 = note % 2 ? 41.2 : 55.0; const int i0 = (int) std::lround (t0 * SR);
                    for (int k = 1; k * f0 < 4000.0; ++k)
                    {
                        const double a = 0.25 / std::pow ((double) k, 1.3), w = 2.0 * MathConstants<double>::pi * k * f0, tk = tau / (1.0 + 0.05 * k); const int len = (int) (0.44 * SR);
                        for (int i = 0; i < len && i0 + i < n; ++i) { const double t = (double) i / SR; x[(size_t) (i0 + i)] += (float) (a * std::sin (w * t) * std::exp (-t / tk) * jmin (1.0, t * 800.0)); }
                    }
                }
                const auto& bp = eltbass::kPresets[pi]; eltbass::Chain ch; ch.p.head = bp.head; ch.p.drive = bp.drive; ch.p.blend = bp.blend; ch.p.comp = bp.comp; ch.p.low = bp.low; ch.p.loMid = bp.loMid;
                ch.p.hiMid = bp.hiMid; ch.p.treble = bp.treble; ch.p.cab = bp.cab; ch.p.mic = bp.mic; ch.p.levelDb = bp.levelDb; ch.p.gate = 0; ch.prepare (SR, 0);
                std::vector<float> l = x, r = x; for (size_t o = 0; o < l.size(); o += 512) ch.process (l.data() + o, r.data() + o, (int) jmin ((size_t) 512, l.size() - o));
                int order = 15; while ((1 << order) < (int) (SR * 2.9)) ++order; const int a0 = (int) (0.05 * SR);
                dsp::FFT f (order); std::vector<float> w ((size_t) (2 << order), 0.0f); for (int i = 0; i < (1 << order) && a0 + i < (int) l.size(); ++i) w[(size_t) i] = l[(size_t) (a0 + i)];
                f.performFrequencyOnlyForwardTransform (w.data()); double v[10] {}; const double bw = SR / (double) (1 << order);
                for (int i = 1; i < (1 << order) / 2; ++i) { const double fr = i * bw, pw = (double) w[(size_t) i] * w[(size_t) i] / SR / (double) (1 << order); v[0] += pw; for (int b = 0; b < 8; ++b) if (fr >= edges[b] && fr < edges[b + 1]) v[1 + b] += pw; }
                double pk = 0; for (auto q : l) pk = jmax (pk, (double) std::abs (q));
                if (ri == 0) { std::copy (v, v + 10, ref); line << "   48 kHz poziom " << String (10 * std::log10 (v[0] + 1e-30), 2) << " dB, szczyt " << String (20 * std::log10 (pk + 1e-9), 1) << " dB, pasma:"; for (int b = 1; b <= 8; ++b) line << " " << String (10 * std::log10 (v[b] / v[0] + 1e-30), 1); line << "\n"; continue; }
                line << "   " << String ((int) SR).paddedLeft (' ', 6) << " " << String (10 * std::log10 (v[0] / ref[0]), 2).paddedLeft (' ', 6) << " |";
                for (int b = 1; b <= 8; ++b) { const double d = 10 * std::log10 ((v[b] + 1e-30) / (ref[b] + 1e-30)); line << String (d, 2).paddedLeft (' ', 6); if (10 * std::log10 (ref[b] / ref[0] + 1e-30) > -45.0) worst = jmax (worst, std::abs (d)); }
                line << "\n";
            }
            std::printf ("%s\n%s", eltbass::kPresets[pi].name, line.toRawUTF8());
        }
        std::printf ("NAJWIEKSZA ROZNICA (bas): %.2f dB\n", worst); SR = 48000.0; return 0;
    }
    if (argc >= 2 && String (argv[1]) == "--modelowanie")                              // --modelowanie: nowe modelowanie wzgledem klasycznego: glosnosc (wazona jak BS.1770) i pasma kazdego presetu
    {
        const double lo[9] = { 40, 80, 160, 320, 640, 1280, 2560, 5120, 10240 }; const auto x = riff (false); const int a = (int) (SR * 0.2), n = (int) (SR * 4.5); std::vector<double> diffs[7];
        std::printf ("%-40s %6s | roznica pasm od 40, 80, 160 ... 5120 Hz (po wyrownaniu glosnosci)\n", "preset", "glosn.");
        const int step = argc >= 4 ? jmax (1, String (argv[3]).getIntValue()) : 1, first = argc >= 4 ? jlimit (0, step - 1, String (argv[2]).getIntValue()) : 0;   // --modelowanie nr ile: czesc presetow (kilka procesow naraz)
        for (int i = first; i < elt::kNumPresets; i += step)
        {
            double loud[2], pk[2] {}, b[2][8] {};
            for (int g = 0; g < 2; ++g)
            {
                elt::Engine e; setup (e, elt::kPresets[i], g); auto y = run (e, x); for (int q = a; q < a + n; ++q) pk[g] = jmax (pk[g], (double) std::abs (y[(size_t) q])); const auto sp = spectrum (y.data() + a, 17); for (size_t q = 0; q < sp.size(); ++q) { const double f = (double) q * SR / (double) (1 << 17); for (int k = 0; k < 8; ++k) if (f >= lo[k] && f < lo[k + 1]) b[g][k] += sp[q]; }
                elt::Biquad s1, s2; s1.highShelf (SR, 1500.0, 4.0); s2.highPass (SR, 38.0, 0.5); for (auto& v : y) v = s2.process (0, s1.process (0, v)); loud[g] = rmsDb (y.data() + a, n);
            }
            const double d = loud[1] - loud[0]; diffs[elt::kPresets[i].model].push_back (d); std::printf ("%2d m%d %-34.34s %+6.2f |", i, elt::kPresets[i].model, elt::kPresets[i].name, d); for (int k = 0; k < 8; ++k) std::printf (" %+5.1f", 10.0 * std::log10 (b[1][k] / b[0][k] + 1e-20) - d); std::printf (" | szczyt %+.1f -> %+.1f dB\n", 20.0 * std::log10 (pk[0]), 20.0 * std::log10 (pk[1]));
        }
        for (int m = 0; m < 7; ++m) { auto& v = diffs[m]; if (v.empty()) continue; std::sort (v.begin(), v.end()); std::printf ("model %d: mediana %+.2f dB (od %+.2f do %+.2f)\n", m, v[v.size() / 2], v.front(), v.back()); }
        return 0;
    }
    if (argc == 3 && String (argv[1]) == "--probka")                                   // --probka plik.wav: czyste, crunch i high gain; kazde z galka LAMPA na 0, 4 i 8
    {
        const auto x = riff (false); const int a = (int) (SR * 1.2), n = (int) (SR * 3.7), gap = (int) (SR * 0.35); AudioBuffer<float> o (1, 9 * (n + gap)); o.clear(); int at = 0;
        for (int i : { 16, 17, 13 }) for (float l : { 0.0f, 4.0f, 8.0f })
        { elt::Engine e; setup (e, elt::kPresets[i]); e.p.lamp = l; const auto y = run (e, x); o.copyFrom (0, at, y.data() + a, n); o.applyGainRamp (0, at, 480, 0.0f, 1.0f); o.applyGainRamp (0, at + n - 4800, 4800, 1.0f, 0.0f); at += n + gap; }
        o.applyGain (0.7f / jmax (0.01f, o.getMagnitude (0, o.getNumSamples()))); File f (File::getCurrentWorkingDirectory().getChildFile (argv[2])); f.deleteFile(); std::unique_ptr<AudioFormatWriter> w (WavAudioFormat().createWriterFor (f.createOutputStream().release(), SR, 1, 16, {}, 0)); if (w == nullptr) return 1; w->writeFromAudioSampleBuffer (o, 0, o.getNumSamples()); return 0;
    }
    if (argc >= 2 && String (argv[1]) == "--lampa")                                     // --lampa: galka LAMPA na 3, 6 i 10 wzgledem 0: glosnosc, szczyt, pasma, ile dzwieku "obok nut" (akord z dwoch tonow), czas liczenia
    {
        const double lo[8] = { 80, 160, 320, 640, 1280, 2560, 5120, 10240 }; const auto x = riff (false); const int a = (int) (SR * 0.2), n = (int) (SR * 4.5);
        auto grit = [] (const elt::Preset& p, float lamp, double amp)                // tony 110 i 165 Hz: wszystko, co nie jest wielokrotnoscia 55 Hz, to tetnienie i ruch punktu pracy
        {
            elt::Engine e; setup (e, p); e.p.gate = 0; e.p.lamp = lamp; const int N = 1 << 16; std::vector<float> y ((size_t) (N + 48000)); const double b = SR / N, f1 = std::round (110.0 / b / 2) * 2 * b, f2 = f1 * 1.5;
            for (size_t i = 0; i < y.size(); ++i) y[i] = (float) (amp * (std::sin (6.283185307179586 * f1 * (double) i / SR) + 0.8 * std::sin (6.283185307179586 * f2 * (double) i / SR)));
            y = run (e, y); const auto s = spectrum (y.data() + 48000, 16); double in = 0, out = 0, fund = 0; const double f0 = f1 / 2;
            for (int k = 30; k < (int) (10000 / b); ++k) { const double fr = k * b, d = std::abs (fr - f0 * std::round (fr / f0)); (d < 3.5 * b ? in : out) += s[(size_t) k]; if (std::abs (fr - f1) < 3.5 * b || std::abs (fr - f2) < 3.5 * b) fund += s[(size_t) k]; }
            return std::pair<double, double> (10.0 * std::log10 (out / in + 1e-20), 10.0 * std::log10 ((in - fund) / fund + 1e-20));
        };
        for (int i : { 16, 17, 11, 45, 13, 19, 14, 0, 5 })
        {
            double l0 = 0, b0[7] {}; std::printf ("%2d %s\n", i, elt::kPresets[i].name);
            for (float d : { 0.0f, 3.0f, 6.0f, 10.0f })
            {
                elt::Engine e; setup (e, elt::kPresets[i]); e.p.lamp = d; const auto t0 = Time::getMillisecondCounterHiRes(); auto y = run (e, x); const double ms = Time::getMillisecondCounterHiRes() - t0;
                double pk = 0, b[7] {}; for (int q = a; q < a + n; ++q) pk = jmax (pk, (double) std::abs (y[(size_t) q])); const auto sp = spectrum (y.data() + a, 17);
                for (size_t q = 0; q < sp.size(); ++q) { const double f = (double) q * SR / (double) (1 << 17); for (int k = 0; k < 7; ++k) if (f >= lo[k] && f < lo[k + 1]) b[k] += sp[q]; }
                const double tail = rmsDb (y.data() + (int) (SR * 7.0), (int) (SR * 0.9));
                elt::Biquad s1, s2; s1.highShelf (SR, 1500.0, 4.0); s2.highPass (SR, 38.0, 0.5); for (auto& v : y) v = s2.process (0, s1.process (0, v)); const double l = rmsDb (y.data() + a, n);
                if (d == 0.0f) { l0 = l; std::copy (b, b + 7, b0); } const auto g1 = grit (elt::kPresets[i], d, 0.1), g2 = grit (elt::kPresets[i], d, 0.01);
                std::printf ("  lampa %4.1f | glosn. %+5.2f szczyt %+5.1f cisza %6.1f | pasma", d, l - l0, 20.0 * std::log10 (pk), tail); for (int k = 0; k < 7; ++k) std::printf (" %+5.1f", 10.0 * std::log10 (b[k] / b0[k] + 1e-20) - (l - l0));
                std::printf (" | obok nut: mocno %6.1f cicho %6.1f | harmoniczne: mocno %+5.1f cicho %+5.1f | %.1f%% rdzenia\n", g1.first, g2.first, g1.second, g2.second, ms / 80.0);
            }
        }
        return 0;
    }
    if (argc >= 2 && String (argv[1]) == "--poziomy")                                  // --poziomy: glosnosc (RMS) wszystkich presetow gitarowych na tym samym riffie; odchylenie od mediany
    {
        std::vector<double> v; std::vector<int> id;
        for (int i = 0; i < elt::kNumPresets; ++i) { elt::Engine e; setup (e, elt::kPresets[i]); auto y = run (e, riff (false)); const int a = (int) (SR * 0.2), n = (int) (SR * 4.5); v.push_back (rmsDb (y.data() + a, n)); id.push_back (i); }
        auto w = v; std::sort (w.begin(), w.end()); const double med = w[w.size() / 2];
        for (size_t i = 0; i < v.size(); ++i) std::printf ("%2d %-46.46s rms %6.1f dB  (%+5.1f)\n", id[i], elt::kPresets[id[i]].name, v[i], v[i] - med);
        std::printf ("mediana %.1f dB\n", med);
        return 0;
    }
    if (argc >= 2 && String (argv[1]) == "--stoner")                                   // --stoner: poziom i pasma presetow STONER na tle presetow referencyjnych (riff, 48 kHz)
    {
        const double lo[7] = { 80, 160, 320, 640, 1280, 2560, 5120 };
        auto show = [&] (const elt::Preset& p) { elt::Engine e; setup (e, p); auto y = run (e, riff (false)); const int a = (int) (SR * 0.2), n = (int) (SR * 4.5);
            const auto sp = spectrum (y.data() + a, 15); std::printf ("%-46.46s rms %6.1f dB |", p.name, rmsDb (y.data() + a, n));
            for (int b = 0; b < 7; ++b) { double s = 0; for (size_t i = 0; i < sp.size(); ++i) { const double f = (double) i * SR / (double) (1 << 15); if (f >= lo[b] && f < lo[b] * 2) s += sp[i]; } std::printf (" %5.1f", 10.0 * std::log10 (s + 1e-20)); }
            std::printf ("\n"); };
        for (int i : { 11, 13, 15, 22, 28, 31, elt::kJuicy }) show (elt::kPresets[i]);
        for (int i = 0; i < elt::kNumPresets; ++i) if (String (elt::kPresets[i].name).startsWith ("STONER")) show (elt::kPresets[i]);
        return 0;
    }
    if (argc >= 2 && String (argv[1]) == "--d90")                                      // --d90: pasma 1/2 oktawy kostki DISTORTION PLUS na tle innych kostek przesterowych (riff z dolnych strun, 48 kHz)
    {
        const double edges[17] = { 40, 80, 120, 180, 250, 350, 500, 700, 1000, 1400, 2000, 2800, 4000, 5600, 8000, 11000, 16000 };
        SR = 48000.0; const int n = (int) (SR * 3.0); std::vector<float> x ((size_t) ((n + 511) / 512 * 512), 0.0f);
        for (int note = 0; note < 6; ++note)
        {
            const double t0 = 0.1 + note * 0.45, tau = 0.3; const int i0 = (int) std::lround (t0 * SR);
            for (double f0 : { 82.4, 123.5, 164.8 }) for (int k = 1; k * f0 < 5000.0; ++k)
            {
                const double a = 0.12 / std::pow ((double) k, 1.2), w = 2.0 * MathConstants<double>::pi * k * f0, tk = tau / (1.0 + 0.03 * k); const int len = (int) (jmin (0.44, tk * 9.0) * SR);
                for (int i = 0; i < len && i0 + i < n; ++i) { const double t = (double) i / SR; x[(size_t) (i0 + i)] += (float) (a * std::sin (w * t) * std::exp (-t / tk) * jmin (1.0, t * 800.0)); }
            }
        }
        std::printf ("pasma (Hz):          "); for (int b = 0; b < 16; ++b) std::printf (" %5.0f", edges[b]); std::printf ("\n");
        struct V { int pd; float k[4]; const char* nm; };
        std::vector<V> vs = { { (int) eltfx::pdDist90, { 5, 5, 8, 0 }, "DIST90 domyslna" }, { (int) eltfx::pdMetal, { 5, 5, 5, 5 }, "METAL ref" }, { (int) eltfx::pdDist, { 5, 5, 5, 5 }, "DIST ref" }, { (int) eltfx::pdSaw, { 5, 5, 5, 5 }, "SAW ref" } };
        for (auto& v : vs)
        {
            eltfx::Settings st; eltfx::Board bd; bd.prepare (SR); st.setOn (v.pd, true); for (int q = 0; q < 4; ++q) if (q < eltfx::kPedals[v.pd].nKnobs) st.set (v.pd, q, v.k[q]);
            std::vector<float> l = x, r = x;
            for (size_t o = 0; o < l.size(); o += 512) { const int m = (int) jmin ((size_t) 512, l.size() - o); bd.processPre (l.data() + o, m, st); std::copy (l.data() + o, l.data() + o + m, r.data() + o); bd.processPost (l.data() + o, r.data() + o, m, st); }
            int order = 17; dsp::FFT f (order); std::vector<float> w ((size_t) (2 << order), 0.0f); for (int i = 0; i < (1 << order) && 2400 + i < (int) l.size(); ++i) w[(size_t) i] = l[(size_t) (2400 + i)];
            f.performFrequencyOnlyForwardTransform (w.data()); double bnd[16] {}, tot = 0; const double bw = SR / (double) (1 << order);
            for (int i = 1; i < (1 << order) / 2; ++i) { const double fr = i * bw, pw = (double) w[(size_t) i] * w[(size_t) i]; tot += pw; for (int b = 0; b < 16; ++b) if (fr >= edges[b] && fr < edges[b + 1]) bnd[b] += pw; }
            double ss = 0, pk = 0; for (auto q : l) { ss += (double) q * q; pk = jmax (pk, (double) std::abs (q)); }
            std::printf ("%-18s", v.nm); for (int b = 0; b < 16; ++b) std::printf (" %5.1f", 10 * std::log10 (bnd[b] / tot + 1e-30)); std::printf ("   rms %.1f dB, szczyt %.1f dB\n", 10 * std::log10 (ss / l.size() + 1e-20), 20 * std::log10 (pk + 1e-9));
        }
        return 0;
    }
    if (argc >= 2 && String (argv[1]) == "--kostki")                                  // --kostki: kazda kostka osobno przy 44,1/96/192 kHz wzgledem 48 kHz (pasma) + aliasing kostek przesterowych przy 48 kHz
    {
        const double rates[4] = { 48000.0, 44100.0, 96000.0, 192000.0 }; const double edges[9] = { 0, 80, 250, 800, 2500, 5000, 8000, 12000, 20000 };
        std::printf ("KOSTKI: roznica w dB wzgledem 48 kHz (pasma ponizej -45 dB calosci pominiete w podsumowaniu)\n");
        double worstAll = 0; int worstPd = -1;
        for (int pd = 0; pd < eltfx::pdCount; ++pd)
        {
            double ref[10] {}, refRel[10] {}; double worstPd1 = 0; String line;
            for (int ri = 0; ri < 4; ++ri)
            {
                SR = rates[ri]; const int n = (int) (SR * 3.0); std::vector<float> x ((size_t) ((n + 511) / 512 * 512), 0.0f);
                for (int note = 0; note < 6; ++note)
                {
                    const double t0 = 0.1 + note * 0.45, tau = 0.3; const int i0 = (int) std::lround (t0 * SR);
                    for (double f0 : { 82.4, 123.5, 164.8 }) for (int k = 1; k * f0 < 5000.0; ++k)
                    {
                        const double a = 0.12 / std::pow ((double) k, 1.2), w = 2.0 * MathConstants<double>::pi * k * f0, tk = tau / (1.0 + 0.03 * k); const int len = (int) (jmin (0.44, tk * 9.0) * SR);
                        for (int i = 0; i < len && i0 + i < n; ++i) { const double t = (double) i / SR; x[(size_t) (i0 + i)] += (float) (a * std::sin (w * t) * std::exp (-t / tk) * jmin (1.0, t * 800.0)); }
                    }
                }
                eltfx::Settings st; eltfx::Board bd; bd.prepare (SR); st.setOn (pd, true);
                std::vector<float> l = x, r = x;
                for (size_t o = 0; o < l.size(); o += 512)
                {
                    const int m = (int) jmin ((size_t) 512, l.size() - o);
                    if (eltfx::kPedals[pd].pre) { bd.processPre (l.data() + o, m, st); std::copy (l.data() + o, l.data() + o + m, r.data() + o); }
                    bd.processPost (l.data() + o, r.data() + o, m, st); bd.processLimiter (l.data() + o, r.data() + o, m, st);
                }
                int order = 15; while ((1 << order) < (int) (SR * 2.9)) ++order; const int a0 = (int) (0.05 * SR);
                dsp::FFT f (order); std::vector<float> w ((size_t) (2 << order), 0.0f); for (int i = 0; i < (1 << order) && a0 + i < (int) l.size(); ++i) w[(size_t) i] = 0.5f * (l[(size_t) (a0 + i)] + r[(size_t) (a0 + i)]);
                f.performFrequencyOnlyForwardTransform (w.data());
                double v[10] {}; const double bw = SR / (double) (1 << order);
                for (int i = 1; i < (1 << order) / 2; ++i) { const double fr = i * bw, pw = (double) w[(size_t) i] * w[(size_t) i] / SR / (double) (1 << order); v[0] += pw; for (int b = 0; b < 8; ++b) if (fr >= edges[b] && fr < edges[b + 1]) v[1 + b] += pw; }
                if (ri == 0) { std::copy (v, v + 10, ref); for (int b = 1; b <= 8; ++b) refRel[b] = 10 * std::log10 (ref[b] / ref[0] + 1e-30); line << "   48 kHz poziom " << String (10 * std::log10 (v[0] + 1e-30), 2) << " dB, pasma:"; for (int b = 1; b <= 8; ++b) line << " " << String (refRel[b], 1); line << "\n"; continue; }
                line << "   " << String ((int) SR).paddedLeft (' ', 6) << " " << String (10 * std::log10 (v[0] / ref[0]), 2).paddedLeft (' ', 6) << " |";
                for (int b = 1; b <= 8; ++b) { const double d = 10 * std::log10 ((v[b] + 1e-30) / (ref[b] + 1e-30)); line << String (d, 2).paddedLeft (' ', 6); if (refRel[b] > -45.0) worstPd1 = jmax (worstPd1, std::abs (d)); }
                line << "\n";
            }
            std::printf ("%-18s najw. %.2f dB\n%s", eltfx::kPedals[pd].name, worstPd1, line.toRawUTF8());
            if (worstPd1 > worstAll) { worstAll = worstPd1; worstPd = pd; }
        }
        std::printf ("NAJGORSZA KOSTKA: %s %.2f dB\n", worstPd >= 0 ? eltfx::kPedals[worstPd].name : "-", worstAll);
        SR = 48000.0;
        std::printf ("\nALIASING KOSTEK PRZESTEROWYCH (sinus 2637 Hz -14 dBFS, 48 kHz; energia poza harmonicznymi wzgledem calosci, dB)\n");
        for (int pd : { (int) eltfx::pdOd, (int) eltfx::pdSaw, (int) eltfx::pdMetal, (int) eltfx::pdDist, (int) eltfx::pdBlues, (int) eltfx::pdFuzz, (int) eltfx::pdDist90 })
        {
            const int order = 16, n = 1 << order; const double f0 = 2637.0; std::vector<float> x ((size_t) (n + 4096));
            for (size_t i = 0; i < x.size(); ++i) x[i] = 0.2f * (float) std::sin (2.0 * MathConstants<double>::pi * f0 * (double) i / SR);
            eltfx::Settings st; eltfx::Board bd; bd.prepare (SR); st.setOn (pd, true);
            for (size_t o = 0; o < x.size(); o += 512) bd.processPre (x.data() + o, (int) jmin ((size_t) 512, x.size() - o), st);
            std::vector<float> w ((size_t) (2 * n), 0.0f); for (int i = 0; i < n; ++i) w[(size_t) i] = x[(size_t) (4096 + i)] * (float) (0.5 - 0.5 * std::cos (2.0 * MathConstants<double>::pi * i / n));
            dsp::FFT f (order); f.performFrequencyOnlyForwardTransform (w.data()); double tot = 0, off = 0; const double bw = SR / n;
            for (int i = 1; i < n / 2; ++i) { const double fr = i * bw, pw = (double) w[(size_t) i] * w[(size_t) i]; tot += pw; const double h = fr / f0; if (std::abs (h - std::round (h)) * f0 > 30.0) off += pw; }
            std::printf ("  %-18s %6.1f dB\n", eltfx::kPedals[pd].name, 10 * std::log10 (off / tot + 1e-20));
        }
        return 0;
    }
    if (argc >= 2 && String (argv[1]) == "--sr")                                      // --sr: to samo granie (liczone wzorem, wiec identyczne) przy roznych czestotliwosciach probkowania; pasma powinny wyjsc takie same
    {
        const double rates[5] = { 48000.0, 44100.0, 88200.0, 96000.0, 192000.0 }; const double edges[9] = { 0, 80, 250, 800, 2500, 5000, 8000, 12000, 20000 };
        std::printf ("ZGODNOSC MIEDZY CZESTOTLIWOSCIAMI PROBKOWANIA (roznica w dB wzgledem 48 kHz; idealnie 0.0)\n%-34s %6s | %5s %5s %5s %5s %5s %5s %5s %5s | %s\n", "preset / sr", "RMS", "<80", "-250", "-800", "-2k5", "-5k", "-8k", "-12k", "-20k", "atak/wybrz.");
        double worst = 0, worstHi = 0;
        for (int pi : { 0, 5, 12, 19, 27, 33, elt::kNumPresets - 1 - 9 })
        {
            double ref[10] {};
            for (int ri = 0; ri < 5; ++ri)
            {
                SR = rates[ri]; const int n = (int) (SR * 4.0); std::vector<float> x ((size_t) ((n + 511) / 512 * 512), 0.0f);
                for (int note = 0; note < 8; ++note)                                    // 4 stlumione uderzenia + 4 dlugie akordy, struna = suma harmonicznych z zanikiem
                {
                    const double t0 = 0.1 + (note < 4 ? note * 0.2 : 0.9 + (note - 4) * 0.7), tau = note < 4 ? 0.05 : 0.6; const int i0 = (int) std::lround (t0 * SR);
                    for (double f0 : { 61.74, 92.5, 123.47 }) for (int k = 1; k * f0 < 6000.0; ++k)
                    {
                        const double a = 0.22 / std::pow ((double) k, 1.1), w = 2.0 * MathConstants<double>::pi * k * f0, tk = tau / (1.0 + 0.02 * k); const int len = (int) (jmin (0.69, tk * 9.0) * SR);
                        for (int i = 0; i < len && i0 + i < n; ++i) { const double t = (double) i / SR; x[(size_t) (i0 + i)] += (float) (a * std::sin (w * t) * std::exp (-t / tk) * jmin (1.0, t * 800.0)); }
                    }
                }
                elt::Engine e; elt::Preset p = elt::kPresets[pi]; p.gate = 0; setup (e, p); auto y = run (e, x);
                int order = 15; while ((1 << order) < (int) (SR * 3.95)) ++order; std::vector<float> seg ((size_t) (1 << order), 0.0f); const int a0 = (int) (0.05 * SR); std::copy (y.begin() + a0, y.begin() + jmin ((int) y.size(), a0 + (int) (SR * 3.9)), seg.begin());
                dsp::FFT f (order); std::vector<float> w ((size_t) (2 << order), 0.0f); std::copy (seg.begin(), seg.end(), w.begin()); f.performFrequencyOnlyForwardTransform (w.data());
                double v[10] {}; const double bw = SR / (double) (1 << order);
                for (int i = 1; i < (1 << order) / 2; ++i) { const double fr = i * bw, pw = (double) w[(size_t) i] * w[(size_t) i] / SR / (double) (1 << order); v[0] += pw; for (int b = 0; b < 8; ++b) if (fr >= edges[b] && fr < edges[b + 1]) v[1 + b] += pw; }
                // dynamika: stosunek glosnosci pierwszych 30 ms dlugiego akordu do jego srodka (0.25-0.45 s)
                const int c0 = (int) (1.0 * SR); v[9] = rmsDb (y.data() + c0, (int) (0.03 * SR)) - rmsDb (y.data() + c0 + (int) (0.25 * SR), (int) (0.2 * SR));
                if (ri == 0) { std::copy (v, v + 10, ref); std::printf ("%-34.34s\n", elt::kPresets[pi].name); }
                std::printf ("  %-32d %6.2f |", (int) SR, 10 * std::log10 (v[0] / ref[0]));
                for (int b = 1; b <= 8; ++b) { const double d = 10 * std::log10 ((v[b] + 1e-30) / (ref[b] + 1e-30)); std::printf (" %5.2f", d); if (ri > 0) { if (b <= 6) worst = jmax (worst, std::abs (d)); else if (10 * std::log10 (ref[b] / ref[0] + 1e-30) > -45.0) worstHi = jmax (worstHi, std::abs (d)); } }
                std::printf (" | %5.2f\n", v[9] - ref[9] * (ri == 0 ? 0.0 : 1.0));
            }
        }
        std::printf ("NAJWIEKSZA ROZNICA do 8 kHz: %.2f dB, powyzej 8 kHz (gdzie slychac): %.2f dB\n", worst, worstHi); return 0;
    }
    const bool wav = argc > 1; auto x = riff (true);
    std::printf ("%-52s %6s %6s | %5s %5s %5s %5s %5s %5s %5s | %6s %s\n", "preset", "RMS", "peak", "<80", "-250", "-800", "-2k5", "-5k", "-8k", ">8k", "cisza", "bramka");
    const double edges[8] = { 0, 80, 250, 800, 2500, 5000, 8000, 24000 };
    for (int pi = 0; pi < elt::kNumPresets; ++pi)
    {
        elt::Engine e; setup (e, elt::kPresets[pi]); auto y = run (e, x);
        const int a0 = (int) (0.2 * SR), a1 = (int) (5.2 * SR);
        double pk = 0; for (int i = a0; i < a1; ++i) pk = jmax (pk, (double) std::abs (y[(size_t) i]));
        auto sp = spectrum (y.data() + a0, 17); double tot = 0, band[7] {}; const double bw = SR / (1 << 17);
        for (size_t i = 1; i < sp.size(); ++i) { const double f = i * bw; tot += sp[i]; for (int b = 0; b < 7; ++b) if (f >= edges[b] && f < edges[b + 1]) band[b] += sp[i]; }
        // bramka: cisza 6.0-8.0 s; "terkotanie" = ile razy obwiednia przeskoczy prog w ogonie 5.2-6.2 s
        const double sil = rmsDb (y.data() + (int) (6.0 * SR), (int) (2.0 * SR));
        int flips = 0; bool on = true; for (int i = (int) (5.0 * SR); i < (int) (6.5 * SR); i += 48) { const double r = rmsDb (y.data() + i, 48); const bool o2 = r > -60.0; if (o2 != on) { ++flips; on = o2; } }
        std::printf ("%-52.52s %6.1f %6.1f |", elt::kPresets[pi].name, rmsDb (y.data() + a0, a1 - a0), 20 * std::log10 (pk + 1e-9));
        for (int b = 0; b < 7; ++b) std::printf (" %5.1f", 10 * std::log10 (band[b] / tot + 1e-12));
        std::printf (" | %6.1f %d\n", sil, flips);
        if (wav && (pi == 19 || pi == 0 || pi == 5))
        { File f (String (argv[1]) + "/p" + String (pi) + ".wav"); f.deleteFile(); WavAudioFormat wf; std::unique_ptr<AudioFormatWriter> w (wf.createWriterFor (new FileOutputStream (f), SR, 1, 16, {}, 0));
          const float* ch[1] = { y.data() }; w->writeFromFloatArrays (ch, 1, (int) y.size()); }
    }
    // aliasing: sinus przez glowe bez kolumny; energia poza harmonicznymi / energia calosci
    std::printf ("\nALIASING (sinus -14 dBFS, bez kolumny; im nizej tym lepiej)\n");
    for (int model : { 2, 3, 4, 6, 5 }) for (double f0 : { 1244.5, 2637.0, 4186.0 })
    {
        elt::Engine e; elt::Preset p = elt::kPresets[19]; p.model = model; p.cab = elt::kCabNone; p.gate = 0; p.gain = 8; p.highCut = 10; p.lowCut = 0; setup (e, p);
        const int N = 1 << 16; const double bw = SR / N; const double f = std::round (f0 / bw) * bw;       // dokladnie na prazku
        std::vector<float> s ((size_t) (N * 2)); for (size_t i = 0; i < s.size(); ++i) s[i] = 0.2f * (float) std::sin (2.0 * MathConstants<double>::pi * f * (double) i / SR);
        auto y = run (e, s); auto sp = spectrum (y.data() + N, 16);
        double harm = 0, other = 0, low = 0; const int k0 = (int) std::lround (f / bw);
        for (int i = 20; i < (int) sp.size(); ++i) { const int r = i % k0; const bool h = r <= 3 || r >= k0 - 3; (h ? harm : other) += sp[(size_t) i]; if (! h && i * bw < 16000.0) low += sp[(size_t) i]; }
        std::printf ("  model %d  %6.0f Hz: smieci %6.1f dB wzgledem sygnalu (ponizej 16 kHz %6.1f dB)\n", model, f, 10 * std::log10 (other / harm + 1e-20), 10 * std::log10 (low / harm + 1e-20));
    }
    return 0;
}
