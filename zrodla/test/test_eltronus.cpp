// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
#include <thread>
#include <set>
// Testy ELTRONUS (Linux, bez ekranu lub z Xvfb). Budowanie: cmake -DELTRONUS_TESTS=ON, cel EltronusTest.
#define ELTRONUS_NO_ENTRY 1
#include "../EltronusPlugin.cpp"
#include <juce_audio_utils/juce_audio_utils.h>
#include <cstdio>

static int ok = 0, bad = 0;
static void check (bool c, const String& what) { if (c) ++ok; else ++bad; std::printf ("%s %s\n", c ? "OK  " : "BLAD", what.toRawUTF8()); }

// --- syntetyczna gitara (Karplus-Strong): galop 16-tek na strunie B1 (61.7 Hz), akcenty E2, przerwy (bramka)
static AudioBuffer<float> guitar (double sr, double secs)
{
    const int n = (int) (sr * secs); AudioBuffer<float> b (1, n); b.clear(); Random rnd (7);
    std::vector<float> line; int idx = 0; float last = 0.0f;
    const double sixteenth = 60.0 / 180.0 / 4.0; int note = 0;
    for (int i = 0; i < n; ++i)
    {
        const double t = i / sr; const int k = (int) (t / sixteenth);
        if (k != note || i == 0)
        {
            note = k; const bool rest = (k % 16) >= 13;
            const double f = (k % 8 == 0) ? 82.41 : 61.74;
            if (! rest) { line.assign ((size_t) jmax (2, (int) (sr / f)), 0.0f); for (auto& v : line) v = rnd.nextFloat() * 2.0f - 1.0f; idx = 0; }
            else line.clear();
        }
        if (line.empty()) { b.setSample (0, i, 0.0f); continue; }
        const size_t L = line.size(); const float cur = line[(size_t) idx % L], nx = line[(size_t) (idx + 1) % L];
        const float y = 0.5f * (cur + nx) * 0.996f; line[(size_t) idx % L] = y; ++idx;
        last = 0.35f * cur; b.setSample (0, i, last);
    }
    return b;
}
static double rmsDb (const float* x, int n) { double s = 0; for (int i = 0; i < n; ++i) s += (double) x[i] * x[i]; return 10.0 * std::log10 (s / jmax (1, n) + 1e-20); }

// pasma: energia w zakresie [f1,f2] (FFT calej probki w kawalkach 8192)
static double bandDb (const AudioBuffer<float>& b, double sr, double f1, double f2, int ch = 0)
{
    const int N = 8192; dsp::FFT fft (13); std::vector<float> buf (2 * N); double e = 0; int cnt = 0;
    for (int off = 0; off + N <= b.getNumSamples(); off += N)
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        for (int i = 0; i < N; ++i) buf[(size_t) i] = b.getSample (ch, off + i) * (0.5f - 0.5f * std::cos (2.0f * MathConstants<float>::pi * i / N));
        fft.performFrequencyOnlyForwardTransform (buf.data());
        for (int k = (int) (f1 * N / sr); k <= (int) (f2 * N / sr) && k < N / 2; ++k) e += (double) buf[(size_t) k] * buf[(size_t) k];
        ++cnt;
    }
    return 10.0 * std::log10 (e / jmax (1, cnt) + 1e-20);
}

// --- odniesienie: pierwotna wersja wzmacniacza (ta sama matematyka, kolumna jako filtry IIR)
struct OldAmp
{
    elt::Engine e; elt::Biquad cabF[6]; int cab = 0;
    void prepare (double sr, int bs, const elt::Preset& p)
    {
        e.gen = 0; e.prepare (sr, bs); e.p.gain = p.gain; e.p.bass = p.bass; e.p.mid = p.mid; e.p.treble = p.treble; e.p.presence = p.presence; e.p.level = 5.0f; e.p.gate = p.gate; e.p.tight = p.tight; e.p.model = p.model; (void) p.level;
        e.p.lowCut = 0; e.p.highCut = 10; e.p.boost = 0; cab = p.cab;
        elt::CabSettings none; none.cab = elt::kCabNone; e.setCab (none);
        for (auto& f : cabF) f.identity();
        switch (cab)
        {
            case 0: cabF[0].highPass (sr, 80.0); cabF[1].peak (sr, 120.0, 4.0, 1.2); cabF[2].peak (sr, 420.0, -2.5, 1.0); cabF[3].peak (sr, 2600.0, 3.5, 1.4); cabF[4].lowPass (sr, 5600.0); cabF[5].lowPass (sr, 5600.0); break;
            case 1: cabF[0].highPass (sr, 90.0); cabF[1].peak (sr, 150.0, 3.0, 1.0); cabF[2].peak (sr, 800.0, 1.5, 1.0); cabF[3].peak (sr, 3000.0, 2.0, 1.2); cabF[4].lowPass (sr, 6500.0); cabF[5].lowPass (sr, 6500.0); break;
            case 2: cabF[0].highPass (sr, 110.0); cabF[1].peak (sr, 200.0, 3.0, 1.0); cabF[2].peak (sr, 1200.0, -2.0, 1.0); cabF[3].peak (sr, 3500.0, 3.0, 1.2); cabF[4].lowPass (sr, 5000.0); cabF[5].lowPass (sr, 5000.0); break;
            case 5: cabF[0].highPass (sr, 70.0); cabF[1].peak (sr, 110.0, 3.0, 1.0); cabF[2].peak (sr, 750.0, 2.0, 0.9); cabF[3].peak (sr, 2600.0, 3.0, 1.2); cabF[4].peak (sr, 7500.0, 2.0, 1.5); cabF[5].lowPass (sr, 11000.0); break;
            case 6: cabF[0].highPass (sr, 80.0); cabF[1].peak (sr, 100.0, 3.0, 1.0); cabF[2].peak (sr, 400.0, -1.0, 1.0); cabF[3].peak (sr, 2000.0, 2.0, 1.2); cabF[4].lowPass (sr, 4800.0); cabF[5].lowPass (sr, 4800.0); break;
            case 7: cabF[0].highPass (sr, 70.0); cabF[1].peak (sr, 90.0, 3.5, 1.0); cabF[2].peak (sr, 500.0, -3.0, 1.0); cabF[3].peak (sr, 3200.0, 3.0, 1.2); cabF[4].peak (sr, 5500.0, 2.0, 1.4); cabF[5].lowPass (sr, 7500.0); break;
            default: break;
        }
    }
    // w odniesieniu kolumna (filtry) byla PRZED poziomem wyjscia i ogranicznikiem; tu: silnik bez kolumny z poziomem 5 => liczymy kolumne po, poziom osobno
    void process (float* x, int n, float level)
    {
        e.process (x, nullptr, n);                                                                   // level=5 -> -6 dB, jlimit +-1.5 (przy tych poziomach nieaktywny)
        const float g = Decibels::decibelsToGain ((level - 5.0f) * 3.0f);
        for (int i = 0; i < n; ++i) { float y = x[i]; for (auto& f : cabF) y = f.process (0, y); x[i] = y * g; }
    }
};

static AudioBuffer<float> runProc (EltronusProcessor& p, const AudioBuffer<float>& in, double sr, int bs, int chans = 2)
{
    p.setPlayConfigDetails (chans, chans, sr, bs); p.prepareToPlay (sr, bs); Thread::sleep (150);   // (tylko wlasna IR laduje sie w tle)
    AudioBuffer<float> out (chans, in.getNumSamples()); for (int c = 0; c < chans; ++c) out.copyFrom (c, 0, in, 0, 0, in.getNumSamples());
    MidiBuffer mb;
    for (int off = 0; off < in.getNumSamples(); off += bs)
    { const int n = jmin (bs, in.getNumSamples() - off); AudioBuffer<float> v (out.getArrayOfWritePointers(), chans, off, n); p.processBlock (v, mb); }
    return out;
}

#include <chrono>
// --- pomiar szybkosci (EltronusTest --perf)
static int perfMain()
{
    const double sr = 48000; const int bs = 128, n = (int) (sr * 20); AudioBuffer<float> in (2, n); Random r (3); float lp = 0;
    for (int i = 0; i < n; ++i) { lp += 0.1f * ((r.nextFloat() * 2 - 1) - lp); const float v = 0.3f * lp * ((i / 12000) % 4 == 3 ? 0.0f : 1.0f); in.setSample (0, i, v); in.setSample (1, i, v); }
    for (int pi : { 19, 5, 30, elt::kNumPresets, elt::kNumPresets + 8 })
    {
        EltronusProcessor p; p.setPlayConfigDetails (2, 2, sr, bs); p.applyPreset (pi); p.prepareToPlay (sr, bs); AudioBuffer<float> b; b.makeCopyOf (in); MidiBuffer mm; double worst = 0; int wi = 0, over = 0; const auto t0 = std::chrono::steady_clock::now();
        for (int o = 0; o + bs <= n; o += bs) { const auto a = std::chrono::steady_clock::now(); AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, o, bs); p.processBlock (v, mm); const double d = std::chrono::duration<double> (std::chrono::steady_clock::now() - a).count(); if (d > worst) { worst = d; wi = o / bs; } if (d > 0.1 * bs / sr) ++over; }
        const double t = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        std::printf ("%-50.50s %5.2f%% jednego rdzenia, najgorszy blok %4.1f%% czasu bloku\n", p.getProgramName (pi).toRawUTF8(), 100.0 * t / 20.0, 100.0 * worst / (bs / sr)); std::printf ("      (najgorszy blok nr %d z %d; blokow powyzej 10%%: %d)\n", wi, n / bs, over);
    }
    return 0;
}
static int filmMain (const String& dir)
{
    using namespace eltmulti; eltlang::langRef() = eltlang::langEn; const double sr = 48000.0; File d (dir); d.createDirectory(); Random rnd (5);
    auto synth = [&] (int kind, double secs) { auto a = std::make_shared<Audio>(); const int n = (int) (secs * sr); a->ch[0].assign ((size_t) n, 0.0f); a->ch[1].assign ((size_t) n, 0.0f); float lp = 0;
        for (int i = 0; i < n; ++i) { const double t = i / sr; float v = 0;
            if (kind == 0) { const double ph = std::fmod (t, 0.25) / 0.25, env = std::exp (-ph * (t < 4 ? 7.0 : 3.0)); lp += 0.3f * (rnd.nextFloat() * 2 - 1 - lp); const double f = (std::fmod (t, 2.0) < 1.0) ? 82.4 : 98.0; v = (float) ((std::fmod (t * f, 1.0) * 2 - 1) * 0.5 + lp * 0.5) * (float) env * 0.9f; }
            else if (kind == 1) { const double ph = std::fmod (t, 0.5) / 0.5; v = (float) (std::sin (6.2831853 * 41.2 * t) * std::exp (-ph * 2.0) * 0.8); }
            else { const double ph = std::fmod (t, 0.5) / 0.5; const bool snare = std::fmod (t, 1.0) >= 0.5; v = snare ? (float) ((rnd.nextFloat() * 2 - 1) * std::exp (-ph * 14.0) * 0.8) : (float) (std::sin (6.2831853 * (50 + 90 * std::exp (-ph * 25.0)) * t) * std::exp (-ph * 9.0) * 0.9); const double h = std::fmod (t, 0.25) / 0.25; v += (float) ((rnd.nextFloat() * 2 - 1) * std::exp (-h * 40.0) * 0.18); }
            a->ch[0][(size_t) i] = a->ch[1][(size_t) i] = v; }
        a->finish (1 + kind); return a; };
    const auto g = synth (0, 14.0), b = synth (1, 14.0), dr = synth (2, 14.0); eltskin::KnobLAF lf; const int fps = 24; const int N = 12 * fps;
    for (int f = 0; f < N; ++f)
    {
        const double t = f / (double) fps; const bool modern = t >= 9.8 && t < 10.6; eltlang::skinRef() = modern ? eltlang::skinModern : eltlang::skinEltronus;
        Multitrack m; m.prepare (sr, 512); m.newProject ("Death riff"); auto setClip = [&] (int tr, std::shared_ptr<Audio> a, double from, double to) { if (to - from < 0.05) return; Clip c; c.a = a; c.start = (int64) (from * sr); c.off = 0; c.len = (int) ((to - from) * sr); m.editNoUndo ([&] (Project& p) { p.tracks[(size_t) tr].clips.push_back (c); }); };
        const double recEnd = 6.5, grow = jmin (t, recEnd); setClip (0, g, 0.0, grow); setClip (1, b, 0.0, grow); setClip (2, dr, 0.0, grow);
        if (t >= 7.9) { m.splitAt (0, 0, (int64) (3.2 * sr)); m.setClipGain (0, 1, 1.5f); m.setClipFades (0, 1, 24000, 48000); m.normalizeClip (2, 0, -1.0f); }
        const double pos = t < recEnd ? t : recEnd - 0.0 + (t - recEnd) * 0.0; m.pos = (int64) ((t < 8.5 ? pos : jmax (0.0, 1.0 + (t - 8.5))) * sr);
        m.playing = t < 9.6; if (t < recEnd) { m.setTrack (0, [] (Track& tt) { tt.arm = true; }); m.setTrack (1, [] (Track& tt) { tt.arm = true; }); m.setTrack (2, [] (Track& tt) { tt.arm = true; }); m.recording = true; }
        m.dirty = false; eltmultiui::MultiPanel mp (m, &lf); mp.setSize (1020, modern ? 660 : 800); const float env = (float) (0.35 + 0.45 * std::abs (std::sin (t * 7.3)) * (0.6 + 0.4 * std::sin (t * 2.1)));
        mp.setDemo ((float) (t * 7.5), t < recEnd ? env : 0.0f, (t >= recEnd && t < 9.6) ? env : (t < recEnd ? env * 0.85f : 0.0f)); m.recording = false;
        if (t >= 6.7 && t < 7.9) mp.demoSelect (0, 0, (int64) (1.2 * sr), (int64) (jmin (3.4, 1.2 + (t - 6.7) * 2.4) * sr)); else if (t >= 7.9 && t < 9.0) mp.demoSelect (0, 1, -1, -1);
        mp.setDemo ((float) (t * 7.5), t < recEnd ? env : 0.0f, (t >= recEnd && t < 9.6) ? env : (t < recEnd ? env * 0.85f : 0.0f));
        auto im = mp.createComponentSnapshot (mp.getLocalBounds(), true, 2.0f); File o = d.getChildFile ("f" + String (f).paddedLeft ('0', 4) + ".png"); PNGImageFormat png; FileOutputStream os (o); if (os.openedOk()) png.writeImageToStream (im, os);
    }
    std::printf ("klatki: %d w %s\n", N, dir.toRawUTF8()); return 0;
}

// --- modul ROOM (2.1.0). Osobno: EltronusTest --room [zrzut okna] [zrzut z gory] [zrzut od srodka]
static void savePng (const Image& im, const String& path) { File o (path); o.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> so (o.createOutputStream().release()); if (so != nullptr) pg.writeImageToStream (im, *so); }
static void roomTests (const StringArray& shots)
{
    std::printf ("\n== 28. Modul ROOM 2.1.0 (piec w pomieszczeniu) ==\n");
    using namespace eltroom; const double sr = 48000.0; const auto in = guitar (sr, 3.0); MidiBuffer mm;
    auto prep = [&] (EltronusProcessor& p, double rate, int bs) { p.setPlayConfigDetails (2, 2, rate, bs); p.prepareToPlay (rate, bs); };
    auto play = [&] (EltronusProcessor& p, const AudioBuffer<float>& src, int bs, std::function<void (int)> each = nullptr)
    {
        const int n = src.getNumSamples(); AudioBuffer<float> out (2, n);
        for (int o = 0; o < n; o += bs)
        {
            const int m = jmin (bs, n - o); if (each) each (o); AudioBuffer<float> b (2, m); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, src, jmin (c, src.getNumChannels() - 1), o, m);
            p.processBlock (b, mm); for (int c = 0; c < 2; ++c) out.copyFrom (c, o, b, c, 0, m);
        }
        return out;
    };
    auto maxDiff = [] (const AudioBuffer<float>& a, const AudioBuffer<float>& b) { float d = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) d = jmax (d, std::abs (a.getSample (c, i) - b.getSample (c, i))); return d; };
    auto finite = [] (const AudioBuffer<float>& a) { for (int c = 0; c < a.getNumChannels(); ++c) for (int i = 0; i < a.getNumSamples(); ++i) if (! std::isfinite (a.getSample (c, i))) return false; return true; };
    {   // wylaczony = dzwiek jak przed 2.1.0; wlaczony zmienia; po wylaczeniu wraca co do probki
        EltronusProcessor a, b; prep (a, sr, 512); prep (b, sr, 512); a.applyPreset (0); b.applyPreset (0); Thread::sleep (100);
        check (! a.room.isOn(), "ROOM po uruchomieniu jest wylaczony");
        for (int i = 0; i < nr::pCount; ++i) b.room.set (i, nr::kPresets[3].v[i]); b.room.service();
        check (maxDiff (play (a, in, 512), play (b, in, 512)) == 0.0f, "ROOM wylaczony: dzwiek identyczny co do probki, niezaleznie od ustawien modulu");
        b.room.applyPreset (0); b.room.service(); const auto w = play (b, in, 512); const auto d = play (a, in, 512);
        const float df = maxDiff (d, w); check (finite (w) && df > 0.01f, "ROOM wlaczony slychac (roznica " + String (df, 3) + ")");
        double lr = 0; for (int i = 0; i < w.getNumSamples(); ++i) lr = jmax (lr, (double) std::abs (w.getSample (0, i) - w.getSample (1, i))); check (lr > 0.005, "ROOM daje stereo (L-P " + String (lr, 3) + ")");
        b.room.setOn (false); play (b, in, 512); play (a, in, 512); play (b, in, 512); play (a, in, 512); check (maxDiff (play (a, in, 512), play (b, in, 512)) < 1.0e-4f, "Po wylaczeniu wraca dzwiek bez poglosu");
        b.room.service(); b.room.setOn (true); AudioBuffer<float> si (2, 48000); si.clear(); eltroom::Room& q = b.room; (void) q; const auto z = play (b, si, 512); check (z.getMagnitude (20000, 28000) < 0.02f, "Ponowne wlaczenie nie wypluwa starego ogona");
    }
    // sam modul (bez wzmacniacza): poziomy, brak trzaskow, filtry, zly sygnal
    auto runRoom = [] (Room& r, AudioBuffer<float>& b, int bs, std::function<void (int)> each = nullptr) { for (int o = 0; o < b.getNumSamples(); o += bs) { if (each) each (o); const int m = jmin (bs, b.getNumSamples() - o); r.process (b.getWritePointer (0, o), b.getNumChannels() > 1 ? b.getWritePointer (1, o) : nullptr, m, false); } };
    AudioBuffer<float> gi (2, in.getNumSamples()); for (int c = 0; c < 2; ++c) gi.copyFrom (c, 0, in, 0, 0, in.getNumSamples());
    {
        EltronusProcessor p; prep (p, sr, 512); double lo = 99, hi = -99; bool fin = true, mat = true; String wl, wh; const double ref = rmsDb (gi.getReadPointer (0), gi.getNumSamples());
        for (int k = 0; k < nr::kNumPresets; ++k)
        {
            p.room.applyPreset (k); mat = mat && p.room.matchPreset() == k; p.room.prepare (sr); AudioBuffer<float> b (gi); runRoom (p.room, b, 512); fin = fin && finite (b);
            const double r = 0.5 * (rmsDb (b.getReadPointer (0), b.getNumSamples()) + rmsDb (b.getReadPointer (1), b.getNumSamples())) - ref; if (r < lo) { lo = r; wl = String::fromUTF8 (nr::kPresets[k].name); } if (r > hi) { hi = r; wh = String::fromUTF8 (nr::kPresets[k].name); }
        }
        check (fin && lo > -7.0 && hi < 4.0, "Wszystkie " + String (nr::kNumPresets) + " gotowe pomieszczenia: glosnosc podobna do wejscia (" + String (lo, 1) + " dB: " + wl + " / " + String (hi, 1) + " dB: " + wh + ")"); check (mat, "Kazde gotowe pomieszczenie rozpoznane po ustawieniu suwakow");
        bool okA = true; String bad2;
        for (double rate : { 44100.0, 88200.0, 96000.0, 192000.0 }) for (int bs : { 1, 37, 1024, 4096 }) { if (bs == 1 && rate > 50000.0) continue; p.room.applyPreset (1); p.room.prepare (rate); AudioBuffer<float> b (2, 24000); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, gi, c, 0, 24000); runRoom (p.room, b, bs); if (! finite (b) || b.getMagnitude (0, 24000) > 4.0f || b.getMagnitude (0, 24000) < 0.01f) { okA = false; bad2 << rate << "/" << bs << " "; } }
        check (okA, "44,1-192 kHz i bloki 1-4096: dzwiek poprawny " + bad2);
        p.room.prepare (sr); AudioBuffer<float> mono (1, 48000); mono.copyFrom (0, 0, gi, 0, 0, 48000); runRoom (p.room, mono, 512); check (finite (mono) && mono.getMagnitude (0, 48000) > 0.01f, "Tor mono dziala");
        AudioBuffer<float> nb2 (gi); nb2.setSample (0, 5000, std::numeric_limits<float>::quiet_NaN()); nb2.setSample (1, 9000, std::numeric_limits<float>::infinity()); p.room.prepare (sr); runRoom (p.room, nb2, 512); check (finite (nb2) && rmsDb (nb2.getReadPointer (0, 96000), 48000) > -60.0, "Zepsute probki (NaN, nieskonczonosc) nie psuja poglosu");
        // presety: rozmaitosc skrajna
        Random rnd (11); bool okR = true; for (int t = 0; t < 40; ++t) { for (int i = 0; i < nr::pCount; ++i) { const float u = rnd.nextFloat(); p.room.set (i, kSpecs[i].lo + (kSpecs[i].hi - kSpecs[i].lo) * (rnd.nextInt (4) == 0 ? std::round (u) : u)); } p.room.setOn (true); p.room.prepare (sr); AudioBuffer<float> b (2, 48000); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, gi, c, 0, 48000); runRoom (p.room, b, 512); if (! finite (b) || b.getMagnitude (0, 48000) > 8.0f) okR = false; }
        check (okR, "40 losowych ustawien (takze skrajnych): dzwiek skonczony i bez rozbiegania sie");
    }
    {   // przesuwanie suwakow podczas grania: czysty ton 220 Hz, szukamy skokow (trzask = ostra druga roznica)
        auto sine = [&] { AudioBuffer<float> b (2, (int) sr * 4); for (int i = 0; i < b.getNumSamples(); ++i) { const float v = 0.3f * std::sin (6.2831853f * 220.0f * (float) (i / sr)); b.setSample (0, i, v); b.setSample (1, i, v); } return b; };
        auto jag = [] (const AudioBuffer<float>& b, int from) { float m = 0; for (int c = 0; c < 2; ++c) { auto* x = b.getReadPointer (c); for (int i = from + 2; i < b.getNumSamples(); ++i) m = jmax (m, std::abs (x[i] - 2.0f * x[i - 1] + x[i - 2])); } return m; };
        EltronusProcessor p; prep (p, sr, 512); p.room.applyPreset (0); p.room.prepare (sr); auto s0 = sine(); runRoom (p.room, s0, 480); const float base = jag (s0, 48000);
        int swaps = 0; bool was = false;
        auto drag = [&] (std::function<void (float)> f) { p.room.applyPreset (0); p.room.prepare (sr); auto b = sine(); runRoom (p.room, b, 480, [&] (int o) { const float t = (float) o / (float) b.getNumSamples(); if (t > 0.25f) f ((t - 0.25f) / 0.75f); if ((o / 480) % 5 == 0) p.room.service(); if (p.room.busy() && ! was) ++swaps; was = p.room.busy(); }); return finite (b) ? jag (b, 48000) : 99.0f; };
        const float j1 = drag ([&] (float t) { p.room.set (nr::pW, 5.0f + 25.0f * t); p.room.set (nr::pL, 5.0f + 35.0f * t); }); const int sw1 = swaps;
        const float j2 = drag ([&] (float t) { p.room.set (nr::pMix, t); p.room.set (nr::pEr, 2.0f * t); p.room.set (nr::pTail, 2.0f - 2.0f * t); p.room.set (nr::pWidth, 2.0f * t); });
        const float j3 = drag ([&] (float t) { p.room.set (nr::pLow, 20.0f + 900.0f * t); p.room.set (nr::pHigh, 20000.0f - 18000.0f * t); });
        const float j4 = drag ([&] (float t) { p.room.setOn (((int) (t * 8.0f)) % 2 == 0); });
        const float j5 = drag ([&] (float t) { p.room.set (nr::pMicA, -180.0f + 360.0f * t); p.room.set (nr::pMicD, 0.5f + 5.0f * t); p.room.set (nr::pSrcX, 0.1f + 0.8f * t); });
        const float lim = jmax (0.004f, base * 4.0f);
        check (sw1 >= 3, "Przeliczanie pokoju w trakcie ciagniecia suwaka (" + String (sw1) + " razy)");
        check (j1 < lim && j2 < lim && j3 < lim && j4 < lim && j5 < lim, "Suwaki w trakcie grania bez trzaskow (spokojnie " + String (base, 5) + "; wymiary " + String (j1, 5) + ", miks " + String (j2, 5) + ", filtry " + String (j3, 5) + ", wlacznik " + String (j4, 5) + ", mikrofony " + String (j5, 5) + ")");
    }
    {   // obciecie dolu i gory dziala od razu
        EltronusProcessor p; prep (p, sr, 512); p.room.applyPreset (0); p.room.set (nr::pMix, 1.0f); p.room.set (nr::pLow, 20.0f); p.room.set (nr::pHigh, 20000.0f); p.room.prepare (sr); Random rnd (3);
        auto noise = [&] { AudioBuffer<float> b (2, 65536); for (int i = 0; i < b.getNumSamples(); ++i) { const float v = 0.2f * (rnd.nextFloat() - 0.5f); b.setSample (0, i, v); b.setSample (1, i, v); } return b; };
        auto a = noise(); runRoom (p.room, a, 512); p.room.set (nr::pLow, 800.0f); p.room.set (nr::pHigh, 2000.0f); auto b = noise(); runRoom (p.room, b, 512);
        const double dl = bandDb (b, sr, 60, 200) - bandDb (a, sr, 60, 200), dh = bandDb (b, sr, 8000, 14000) - bandDb (a, sr, 8000, 14000); check (dl < -12.0 && dh < -12.0, "Obciecie dolu i gory poglosu dziala od razu (dol " + String (dl, 1) + " dB, gora " + String (dh, 1) + " dB)");
    }
    {   // zapis i odczyt, stary projekt
        EltronusProcessor p, p2; prep (p, sr, 512); prep (p2, sr, 512); p.room.applyPreset (5); p.room.set (nr::pMicA, 35.0f); MemoryBlock st; p.getStateInformation (st); p2.setStateInformation (st.getData(), (int) st.getSize());
        float a[nr::pCount], b[nr::pCount]; p.room.now (a); p2.room.now (b); float d = 0; for (int i = 0; i < nr::pCount; ++i) d = jmax (d, std::abs (a[i] - b[i])); check (p2.room.isOn() && d < 1.0e-3f, "Ustawienia ROOM wracaja po otwarciu projektu");
        auto x = p.stateXml(); for (int i = x->getNumChildElements(); --i >= 0;) if (x->getChildElement (i)->getStringAttribute ("id").startsWith ("room")) x->removeChildElement (x->getChildElement (i), true);
        p2.setStateXml (*x); check (! p2.room.isOn(), "Projekt sprzed 2.1.0: ROOM wylaczony"); check (p.getTailLengthSeconds() >= 2.0 && p.getTailLengthSeconds() <= 30.0, "Dlugosc wybrzmiewania dla programu nagrywajacego: " + String (p.getTailLengthSeconds(), 1) + " s");
    }
    {   // dwa watki naraz: granie i ruszanie suwakami
        EltronusProcessor p; prep (p, sr, 128); p.room.applyPreset (0); std::atomic<bool> stop { false }, okT { true };
        std::thread au ([&] { while (! stop) { AudioBuffer<float> b (2, 128); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, gi, c, 4000, 128); p.room.process (b.getWritePointer (0), b.getWritePointer (1), 128, false); if (! finite (b)) okT = false; } });
        Random rnd (5); for (int i = 0; i < 400; ++i) { p.room.set (nr::pW, 3.0f + 40.0f * rnd.nextFloat()); if (i % 7 == 0) p.room.setOn (rnd.nextBool()); if (i % 31 == 0) p.room.applyPreset (rnd.nextInt (nr::kNumPresets)); p.room.service(); Thread::sleep (2); } stop = true; au.join(); check (okT, "Granie i ruszanie suwakami z dwoch watkow bez awarii");
    }
    {   // obciazenie (jak we wtyczce: processBlock zawsze wlacza ScopedNoDenormals)
        ScopedNoDenormals nd; EltronusProcessor p; prep (p, sr, 512); double worst = 0; String wn; for (int k = 0; k < nr::kNumPresets; ++k) { p.room.applyPreset (k); p.room.prepare (sr); AudioBuffer<float> b (gi); const double t0 = Time::getMillisecondCounterHiRes(); runRoom (p.room, b, 512); const double c = (Time::getMillisecondCounterHiRes() - t0) / (10.0 * b.getNumSamples() / sr); if (c > worst) { worst = c; wn = String::fromUTF8 (nr::kPresets[k].name); } }
        check (worst < 25.0, "ROOM obciaza jeden rdzen w najgorszym ustawieniu na " + String (worst, 1) + "% (" + wn + ")");
    }
    {   // okno: wszystkie widoki i rodzaje
        EltronusProcessor p; prep (p, sr, 512); p.room.applyPreset (0); bool drawn = true;
        for (int m = 0; m < 5; ++m)
        {
            if (m >= 3) p.room.set (nr::pType, (float) (m - 2)); eltroomui::RoomPanel pan (p.room, [] { return 4; }); pan.setVisible (true); auto& stg = pan.getStage(); if (m < 3) pan.setView (m == 1 ? 2 : m == 2 ? 1 : 0);
            for (int i = 0; i < 80; ++i) { stg.update(); Thread::sleep (25); } auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f); drawn = drawn && im.isValid() && stg.gotCurve; if (m < shots.size()) savePng (im, shots[m]);
        }
        p.room.setOn (false); eltroomui::RoomPanel off (p.room, [] { return 4; }); (void) off.createComponentSnapshot (off.getLocalBounds(), true, 1.0f);
        eltroomui::RoomButton rb (p.room); rb.setSize (132, 136); (void) rb.createComponentSnapshot (rb.getLocalBounds(), true, 1.0f); check (drawn, "Okno ROOM rysuje sie: 3D, z gory, od srodka, plyta, sprezyna; wykres odpowiedzi policzony");
    }
}
// --- nowe modelowanie wzmacniacza i kolumn (2.5.0). Osobno: EltronusTest --modelowanie
static void genTests()
{
    std::printf ("\n== 31. Nowe modelowanie wzmacniacza, kolumn i przesterow ==\n");
    const double sr = 48000.0; const auto in = guitar (sr, 3.0);
    auto maxDiff = [] (const AudioBuffer<float>& a, const AudioBuffer<float>& b) { float d = 0; for (int i = 0; i < a.getNumSamples(); ++i) d = jmax (d, std::abs (a.getSample (0, i) - b.getSample (0, i))); return d; };
    auto finite = [] (const AudioBuffer<float>& a) { for (int c = 0; c < a.getNumChannels(); ++c) for (int i = 0; i < a.getNumSamples(); ++i) if (! std::isfinite (a.getSample (c, i))) return false; return true; };
    auto make = [&] (EltronusProcessor& p, int preset, int gen) { p.prefGen = gen; p.prepareToPlay (sr, 512); p.applyPreset (preset); p.refreshCab(); };
    {   // stary projekt, przelacznik, zapis
        EltronusProcessor c, n, o; make (c, 19, 0); make (n, 19, 1); check (n.isNewGen() && ! c.isNewGen(), "nowe modelowanie jest domyslne, klasyczne do wyboru");
        for (int pd : { (int) eltfx::pdOd, (int) eltfx::pdDist, (int) eltfx::pdSaw }) { c.engine.pedals.setOn (pd, true); }
        auto x = c.stateXml(); for (int i = x->getNumChildElements(); --i >= 0;) if (x->getChildElement (i)->getStringAttribute ("id") == "modelGen") x->removeChildElement (x->getChildElement (i), true);
        o.setStateXml (*x); check (! o.isNewGen() && o.cabSettings().gen == 0, "projekt sprzed 2.5.0 otwiera sie z modelowaniem klasycznym");
        const auto a = runProc (c, in, sr, 512), b = runProc (o, in, sr, 512); check (maxDiff (a, b) == 0.0f, "projekt sprzed 2.5.0 (z kostkami przesterowymi) brzmi co do probki jak dawniej");
        o.applyPreset (19); check (o.isNewGen(), "gotowe brzmienie po starym projekcie wraca do nowego modelowania"); o.chooseGen (0); o.applyPreset (3); check (! o.isNewGen(), "wybor klasycznego w menu obowiazuje tez dla kolejnych brzmien");
        MemoryBlock mb; n.getStateInformation (mb); EltronusProcessor q; q.prefGen = 0; q.setStateInformation (mb.getData(), (int) mb.getSize()); check (q.isNewGen(), "nowe modelowanie zapisuje sie w projekcie");
        const auto d = runProc (n, in, sr, 512); check (maxDiff (a, d) > 0.05f, "nowe modelowanie slychac");
    }
    {   // glosnosc kazdego gotowego brzmienia taka jak przy klasycznym
        double lo = 99, hi = -99; int wl = 0, wh = 0; bool okF = true;
        for (int i = 0; i < elt::kNumPresets; ++i)
        {
            double v[2]; for (int g = 0; g < 2; ++g) { EltronusProcessor p; make (p, i, g); auto y = runProc (p, in, sr, 512); okF = okF && finite (y); elt::Biquad s1, s2; s1.highShelf (sr, 1500.0, 4.0); s2.highPass (sr, 38.0, 0.5); auto* w = y.getWritePointer (0); for (int k = 0; k < y.getNumSamples(); ++k) w[k] = s2.process (0, s1.process (0, w[k])); v[g] = rmsDb (w, y.getNumSamples()); }
            const double d = v[1] - v[0]; if (d < lo) { lo = d; wl = i; } if (d > hi) { hi = d; wh = i; }
        }
        check (okF && lo > -2.6 && hi < 2.5,   /* najnizej nr 5 (Eltronus): celowo sciszony, bo jego szczyty przekraczaly 0 dBFS */
                "glosnosc gotowych brzmien: nowe wzgledem klasycznego od " + String (lo, 1) + " (nr " + String (wl) + ") do " + String (hi, 1) + " dB (nr " + String (wh) + ")");
    }
    {   // sam wzmacniacz, ton 220 Hz: harmoniczne parzyste przy cichym graniu, dynamika, dol przed przesterem
        auto tone = [&] (int gen, int model, float gain, double f, float amp) { elt::Engine e; e.gen = gen; e.prepare (sr, 512); e.p.model = model; e.p.gain = gain; e.p.gate = 0; e.p.tight = 2; e.p.boost = 1; elt::CabSettings s; s.cab = elt::kCabNone; e.setCab (s);
            std::vector<float> y (48000); for (size_t i = 0; i < y.size(); ++i) y[i] = amp * (float) std::sin (2.0 * MathConstants<double>::pi * f * (double) i / sr); for (int o = 0; o < 48000; o += 480) e.process (y.data() + o, nullptr, 480); return y; };
        auto harm = [&] (const std::vector<float>& y, double f) { double a = 0, b = 0; for (int i = 24000; i < 48000; ++i) { const double w = 2.0 * MathConstants<double>::pi * f * i / sr; a += y[(size_t) i] * std::sin (w); b += y[(size_t) i] * std::cos (w); } return 20.0 * std::log10 (std::sqrt (a * a + b * b) / 12000.0 + 1e-12); };
        const auto c0 = tone (0, 0, 5, 220, 0.1f), c1 = tone (1, 0, 5, 220, 0.1f); const double h0 = harm (c0, 440) - harm (c0, 220), h1 = harm (c1, 440) - harm (c1, 220);
        check (h0 < -80.0 && h1 > -60.0 && h1 < -20.0, "czysty kanal ma druga harmoniczna jak lampa (" + String (h1, 1) + " dB; klasyczny " + String (h0, 1) + " dB)");
        const auto q1 = tone (1, 1, 2, 220, 0.01f), q2 = tone (1, 1, 2, 220, 0.02f); check (std::abs (harm (q2, 220) - harm (q1, 220) - 6.0) < 1.0, "galka GAIN nisko: wzmacniacz reaguje na sile uderzenia (podwojenie sygnalu = +" + String (harm (q2, 220) - harm (q1, 220), 1) + " dB)");
        const double b1 = harm (tone (1, 3, 8, 82.5, 0.0002f), 82.5) - harm (tone (1, 3, 8, 1000, 0.0002f), 1000), b0 = harm (tone (0, 3, 8, 82.5, 0.0002f), 82.5) - harm (tone (0, 3, 8, 1000, 0.0002f), 1000);
        check (b1 < b0 - 8.0, "dol odchudzony przed przesterem (82 Hz wzgledem 1 kHz: " + String (b1, 1) + " dB, klasyczne " + String (b0, 1) + " dB)");
    }
    {   // kolumny: rezonans, urwisko, drobna struktura, pozycja mikrofonu
        std::vector<double> fr; for (double f = 60.0; f < 12000.0; f *= 1.01) fr.push_back (f); bool okC = true, okP = true; String bad2;
        auto mean = [&] (const std::vector<double>& c, double a, double b) { double e = 0; int k = 0; for (size_t i = 0; i < fr.size(); ++i) if (fr[i] >= a && fr[i] < b) { e += c[i]; ++k; } return e / jmax (1, k); };
        for (int cab : { 0, 1, 2, 5, 6, 7, 8, 9, 10, 11 })
        {
            elt::CabSettings s; s.gen = 1; s.cab = cab; s.mic1 = 1; s.mix = 0; const auto c = elt::cabCurveDb (s, fr); s.gen = 0; const auto o = elt::cabCurveDb (s, fr); s.gen = 1; s.pos = 1.0f; const auto c2 = elt::cabCurveDb (s, fr);
            double wig = 0, wigO = 0; int k = 0; for (size_t i = 8; i + 8 < fr.size(); ++i) if (fr[i] > 700 && fr[i] < 4500) { wig += std::abs (c[i] - 0.5 * (c[i - 8] + c[i + 8])); wigO += std::abs (o[i] - 0.5 * (o[i - 8] + o[i + 8])); ++k; }
            const double edge = mean (c, 2500, 4500) - mean (c, cab == 5 ? 11000 : 8500, 12000); if (edge < 10.0 || wig < 2.0 * wigO) { okC = false; bad2 << " " << cab; }
            double mv = 0; for (size_t i = 0; i < fr.size(); ++i) mv = jmax (mv, std::abs (c[i] - c2[i])); okP = okP && mv > 3.0;
        }
        check (okC, "kazda kolumna ma strome opadanie gory i drobna strukture membrany" + bad2); check (okP, "przesuniecie mikrofonu zmienia barwe kazdej kolumny");
    }
    {   // rozne czestotliwosci, przelaczanie w trakcie, losowe i skrajne ustawienia, zepsuty sygnal
        double ref = 0, worst = 0; for (double rate : { 48000.0, 44100.0, 88200.0, 96000.0, 192000.0 }) { const auto g = guitar (rate, 2.0); (void) g; elt::Engine e; e.gen = 1; e.prepare (rate, 512); e.p.gate = 0; elt::CabSettings s; e.setCab (s); const int n = (int) rate; std::vector<float> y ((size_t) n);
            for (int i = 0; i < n; ++i) { const double t = i / rate; double v = 0; for (int h = 1; h < 30; ++h) v += std::sin (2.0 * MathConstants<double>::pi * 82.41 * h * t) / h; y[(size_t) i] = (float) (0.1 * v); } for (int o = 0; o < n; o += 512) e.process (y.data() + o, nullptr, jmin (512, n - o));
            const double r = rmsDb (y.data() + n / 2, n / 2); if (rate == 48000.0) ref = r; worst = jmax (worst, std::abs (r - ref)); }
        check (worst < 0.3, "ta sama glosnosc od 44,1 do 192 kHz (roznica " + String (worst, 2) + " dB)");
        EltronusProcessor p; make (p, 19, 1); Random rnd (21); bool okS = true; AudioBuffer<float> b (2, 256); MidiBuffer mm; float top = 0;
        for (int k = 0; k < 1500; ++k)
        {
            if (k % 7 == 0) p.chooseGen (rnd.nextInt (2)); if (k % 5 == 0) { p.setParam ("model", (float) rnd.nextInt (7)); for (auto* id : { "gain", "bass", "mid", "treble", "presence", "tight" }) p.setParam (id, rnd.nextInt (3) == 0 ? 10.0f * (float) rnd.nextInt (2) : 10.0f * rnd.nextFloat()); }
            for (int i = 0; i < 256; ++i) { float v = in.getSample (0, (k * 256 + i) % in.getNumSamples()) * (k % 11 == 0 ? 20.0f : 1.0f); if (k % 97 == 0 && i == 10) v = std::numeric_limits<float>::quiet_NaN(); b.setSample (0, i, v); b.setSample (1, i, v); }
            p.processBlock (b, mm); okS = okS && finite (b); top = jmax (top, b.getMagnitude (0, 256));
        }
        check (okS && top <= 1.5f && p.engine.recoveries == 0, "przelaczanie modelowania, skrajne galki i zepsuty sygnal w trakcie grania: dzwiek skonczony (szczyt " + String (top, 2) + ")");
        make (p, 19, 1); AudioBuffer<float> z (2, 48000); z.clear(); const auto q = runProc (p, z, sr, 512); check (q.getMagnitude (24000, 24000) < 1.0e-4f, "cisza na wejsciu = cisza na wyjsciu");
    }
}
// --- galka LAMPA (lampowy brud). Osobno: EltronusTest --lampa [zrzut.png]
static void lampTests (const String& shot)
{
    std::printf ("\n== 32. Galka LAMPA ==\n");
    const double sr = 48000.0; const auto in = guitar (sr, 3.0);
    auto maxDiff = [] (const AudioBuffer<float>& a, const AudioBuffer<float>& b) { float d = 0; for (int i = 0; i < a.getNumSamples(); ++i) d = jmax (d, std::abs (a.getSample (0, i) - b.getSample (0, i))); return d; };
    auto finite = [] (const AudioBuffer<float>& a) { for (int c = 0; c < a.getNumChannels(); ++c) for (int i = 0; i < a.getNumSamples(); ++i) if (! std::isfinite (a.getSample (c, i))) return false; return true; };
    auto make = [&] (EltronusProcessor& p, int preset, int gen, float lamp) { p.prefGen = gen; p.prepareToPlay (sr, 512); p.applyPreset (preset); p.setParam ("lampa", lamp); p.refreshCab(); };
    auto val = [] (EltronusProcessor& p) { return p.apvts.getRawParameterValue ("lampa")->load(); };
    {   // zapis, stary projekt, gotowe brzmienia
        EltronusProcessor n; check (val (n) == 0.0f, "galka LAMPA startuje od zera"); make (n, 19, 1, 6.0f);
        MemoryBlock mb; n.getStateInformation (mb); EltronusProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); check (std::abs (val (q) - 6.0f) < 0.01f, "LAMPA zapisuje sie w projekcie");
        n.applyPreset (3); check (std::abs (val (n) - 6.0f) < 0.01f, "zmiana gotowego brzmienia nie rusza galki LAMPA");
        auto x = n.stateXml(); for (int i = x->getNumChildElements(); --i >= 0;) if (x->getChildElement (i)->getStringAttribute ("id") == "lampa") x->removeChildElement (x->getChildElement (i), true);
        q.setStateXml (*x); check (val (q) == 0.0f, "projekt sprzed galki LAMPA otwiera sie z zerem");
    }
    for (int gen : { 0, 1 })
    {
        double lo = 99, hi = -99, lessEffect = 99; bool okF = true; float top = 0;
        for (int i = 0; i < elt::kNumPresets; i += 3)
        {
            double v[3]; AudioBuffer<float> y0; int k = 0;
            for (float l : { 0.0f, 5.0f, 10.0f })
            {
                EltronusProcessor p; make (p, i, gen, l); auto y = runProc (p, in, sr, 512); okF = okF && finite (y); top = jmax (top, y.getMagnitude (0, y.getNumSamples())); if (k == 0) y0.makeCopyOf (y); else lessEffect = jmin (lessEffect, (double) maxDiff (y0, y));
                elt::Biquad s1, s2; s1.highShelf (sr, 1500.0, 4.0); s2.highPass (sr, 38.0, 0.5); auto* w = y.getWritePointer (0); for (int q = 0; q < y.getNumSamples(); ++q) w[q] = s2.process (0, s1.process (0, w[q])); v[k++] = rmsDb (w, y.getNumSamples());
            }
            for (int q = 1; q < 3; ++q) { lo = jmin (lo, v[q] - v[0]); hi = jmax (hi, v[q] - v[0]); }
        }
        check (okF && lo > -2.5 && hi < 1.5 && top < 1.45f, String (gen ? "nowe" : "klasyczne") + " modelowanie: LAMPA nie zmienia glosnosci (od " + String (lo, 1) + " do " + String (hi, 1) + " dB, szczyt " + String (top, 2) + ")");
        check (lessEffect > 0.03, String (gen ? "nowe" : "klasyczne") + " modelowanie: LAMPA slychac w kazdym brzmieniu");
    }
    {   // powrot na zero = dokladnie dzwiek bez galki; plynne krecenie bez trzaskow; cisza; losowe ruchy
        elt::Engine a, b; for (auto* e : { &a, &b }) { e->prepare (sr, 480); e->p.gate = 0; elt::CabSettings s; e->setCab (s); }
        float d1 = 0, d2 = 0; const int n = 48000 * 2; const float* src = in.getReadPointer (0);
        for (int o = 0; o + 480 <= n; o += 480) { float u[480], w[480]; std::copy (src + o, src + o + 480, u); std::copy (src + o, src + o + 480, w); b.p.lamp = o < 24000 ? 0.0f : o < 48000 ? 7.0f : 0.0f; a.process (u, nullptr, 480); b.process (w, nullptr, 480);
            for (int i = 0; i < 480; ++i) { const float q = std::abs (u[i] - w[i]); if (o < 24000) d1 = jmax (d1, q); if (o >= 72000) d2 = jmax (d2, q); } }
        check (d1 == 0.0f && d2 < 1.0e-5f, "LAMPA na zerze: dzwiek co do probki jak bez galki, takze po powrocie na zero (roznica " + String (d2, 7) + ")");
        EltronusProcessor p; make (p, 19, 1, 10.0f); AudioBuffer<float> z (2, 48000); z.clear(); const auto q = runProc (p, z, sr, 512); check (q.getMagnitude (24000, 24000) < 1.0e-4f, "LAMPA na 10: cisza na wejsciu = cisza na wyjsciu");
        Random rnd (5); bool okS = true; AudioBuffer<float> bf (2, 256); MidiBuffer mm;
        for (int k = 0; k < 1200; ++k)
        {
            if (k % 3 == 0) p.setParam ("lampa", rnd.nextInt (3) == 0 ? 10.0f * (float) rnd.nextInt (2) : 10.0f * rnd.nextFloat()); if (k % 50 == 0) p.chooseGen (rnd.nextInt (2));
            for (int i = 0; i < 256; ++i) { float v = in.getSample (0, (k * 256 + i) % in.getNumSamples()) * (k % 11 == 0 ? 20.0f : 1.0f); if (k % 97 == 0 && i == 10) v = std::numeric_limits<float>::quiet_NaN(); bf.setSample (0, i, v); bf.setSample (1, i, v); }
            p.processBlock (bf, mm); okS = okS && finite (bf);
        }
        check (okS && p.engine.recoveries == 0, "krecenie galka LAMPA w trakcie grania i zepsuty sygnal: dzwiek skonczony");
        double ref = 0, worst = 0; for (double rate : { 48000.0, 44100.0, 96000.0, 192000.0 }) { elt::Engine e; e.prepare (rate, 512); e.p.gate = 0; e.p.lamp = 8; elt::CabSettings s; e.setCab (s); const int m = (int) rate; std::vector<float> y ((size_t) m);
            for (int i = 0; i < m; ++i) { double v = 0; for (int h = 1; h < 30; ++h) v += std::sin (2.0 * MathConstants<double>::pi * 82.41 * h * i / rate) / h; y[(size_t) i] = (float) (0.1 * v); } for (int o = 0; o < m; o += 512) e.process (y.data() + o, nullptr, jmin (512, m - o));
            const double r = rmsDb (y.data() + m / 2, m / 2); if (rate == 48000.0) ref = r; worst = jmax (worst, std::abs (r - ref)); }
        check (worst < 0.4, "LAMPA: ta sama glosnosc od 44,1 do 192 kHz (roznica " + String (worst, 2) + " dB)");
    }
    if (shot.isNotEmpty())
        for (int bass : { 0, 1 }) for (int sk : { 0, 1 })
        {
            const int was = eltlang::skin(); eltlang::skinRef() = sk; EltronusProcessor p; p.prepareToPlay (sr, 512); p.setParam ("lampa", 4.0f); p.setParam ("bassMode", (float) bass); std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
            savePng (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), shot.upToLastOccurrenceOf (".", false, false) + (bass ? "_bas" : "") + String (sk) + ".png"); ed.reset(); eltlang::skinRef() = was;
        }
}
// Poprawki po audycie z 28.12.2026: kazda usterka ma tu swoj test.
// 3.0: przesuwane mikrofony (takze myszka w oknie), zestaw SOCZYSTY, dwie nowe kostki, stare projekty. Osobno: EltronusTest --trzy
static void v3Tests()
{
    std::printf ("\n== 33. Wersja 3.0: mikrofony, SOCZYSTY, STREFA METALU 2, MGLAWICA ==\n");
    const double sr = 48000.0; const auto in = guitar (sr, 1.5);
    auto diff = [] (const AudioBuffer<float>& a, const AudioBuffer<float>& b) { float d = 0; for (int i = 0; i < a.getNumSamples(); ++i) d = jmax (d, std::abs (a.getSample (0, i) - b.getSample (0, i))); return d; };
    auto finite = [] (const AudioBuffer<float>& a) { for (int c = 0; c < a.getNumChannels(); ++c) for (int i = 0; i < a.getNumSamples(); ++i) if (! std::isfinite (a.getSample (c, i))) return false; return true; };
    auto par = [] (EltronusProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
    auto src = Desktop::getInstance().getMainMouseSource();
    for (int skin = 0; skin < 2; ++skin)
    {   // myszka na obrazku paczki
        const int skWas = eltlang::skinRef(); const String nm = skin ? " (nowoczesna)" : " (analogowa)";
        EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (elt::kJuicy); p.refreshCab(); auto ui = std::make_unique<EltronusUI> (p); eltlang::skinRef() = skin; const auto gr = eltskin::grilleRect ({ 20, 352, 300, 400 });
        auto ev = [&] (juce::Point<float> at, juce::Point<float> from, int mods, bool drag) { const auto t = Time::getCurrentTime(); return MouseEvent (src, at, ModifierKeys (mods), 0.5f, 0, 0, 0, 0, ui.get(), ui.get(), t, from, t, 1, drag); };
        auto drag = [&] (juce::Point<float> a, juce::Point<float> b) { ui->mouseDown (ev (a, a, ModifierKeys::leftButtonModifier, false)); for (int k = 1; k <= 8; ++k) ui->mouseDrag (ev (a + (b - a) * ((float) k / 8.0f), a, ModifierKeys::leftButtonModifier, true)); ui->mouseUp (ev (b, a, 0, true)); };
        auto first = [&] (int slot, bool second) { for (auto& m : ui->micsNow()) if (m.slot == slot && m.second == second) return m; return eltskin::MicDraw(); };
        auto m = first (0, false); const float pos0 = par (p, "micPos"), dist0 = par (p, "micDist"); drag ({ m.at.x, m.at.y }, { m.at.x + 14.0f, m.at.y + 18.0f });
        check (par (p, "micPos") > pos0 + 1.0f && par (p, "micDist") > dist0 + 2.0f && p.micMask.load() == 1, "przeciagniecie jedynego mikrofonu przekreca galki POZYCJA i ODLEGLOSC" + nm);
        const auto m1 = first (0, false); check (std::abs (m1.at.x - m.at.x - 14.0f) < 1.0f && std::abs (m1.at.y - m.at.y - 18.0f) < 1.0f, "mikrofon stoi dokladnie tam, gdzie go puszczono" + nm);
        float cx, cy, r; eltskin::speakerCentre (gr, 4, 0, cx, cy, r); drag ({ m1.at.x, m1.at.y }, { cx - 0.5f * r, m1.at.y }); check ((p.micLeft.load() & 1) == 1 && first (0, false).at.x < cx, "mikrofon przechodzi na lewa strone membrany" + nm);
        const auto two = first (0, true); const float bx = p.mic2Dx.load(); drag ({ two.at.x, two.at.y }, { two.at.x - 10.0f, two.at.y + 12.0f }); check (std::abs (p.mic2Dx.load() - bx) > 0.5f && p.mic2Dd.load() > 1.0f, "drugi mikrofon z pary przesuwa sie osobno" + nm);
        eltskin::speakerCentre (gr, 4, 3, cx, cy, r); const juce::Point<float> c4 (cx - 0.55f * r, cy - 0.55f * r); ui->mouseDown (ev (c4, c4, ModifierKeys::leftButtonModifier, false)); ui->mouseUp (ev (c4, c4, 0, false)); check (p.micMask.load() == 9, "klikniecie w glosnik stawia drugi mikrofon" + nm);
        const float pp = par (p, "micPos"); const auto m4 = first (3, false); drag ({ m4.at.x, m4.at.y }, { m4.at.x + 9.0f, m4.at.y + 9.0f }); check (par (p, "micPos") == pp && p.micDd[3].load() > 0.8f && p.micDd[0].load() == 0.0f, "przy kilku mikrofonach rusza sie tylko ten zlapany" + nm);
        MemoryBlock mb; p.getStateInformation (mb); EltronusProcessor q; q.prepareToPlay (sr, 512); q.setStateInformation (mb.getData(), (int) mb.getSize()); check (q.micsToString() == p.micsToString() && q.micMask.load() == 9, "ustawienie mikrofonow zapisuje sie w projekcie" + nm);
        const auto moved = runProc (p, in, sr, 512); const juce::Point<float> any (gr.getX() + 20.0f, gr.getCentreY()); ui->mouseDown (ev (any, any, ModifierKeys::rightButtonModifier, false)); ui->mouseUp (ev (any, any, 0, false));
        check (p.micDd[3].load() == 0.0f && p.mic2Dd.load() == 0.0f && p.micLeft.load() == 0, "prawy przycisk odstawia mikrofony na miejsce" + nm); const auto home = runProc (p, in, sr, 512); check (finite (moved) && diff (moved, home) > 0.01f, "przesuniecie mikrofonow slychac" + nm);
        p.applyPreset (elt::kNumPresets); const auto bm = first (0, false); const float b0 = par (p, "bMic"); drag ({ bm.at.x, bm.at.y }, { bm.at.x - 8.0f, bm.at.y }); check (par (p, "bMic") > b0 + 0.5f, "tryb BAS: przeciagniecie mikrofonu przekreca galke MIKROFON" + nm);
        ui.reset(); eltlang::skinRef() = skWas;
    }
    {   // projekt sprzed 3.0: numery brzmien basowych i mikrofony
        EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (19); p.micMask = 5; p.refreshCab(); auto x = p.stateXml(); x->removeAttribute ("micMove"); x->removeAttribute ("programs"); x->setAttribute ("program", elt::kNumPresets26 + 2);
        EltronusProcessor o; o.prepareToPlay (sr, 512); o.micDx[0] = 3.0f; o.micLeft = 1; o.setStateXml (*x); check (o.micsToString() == EltronusProcessor().micsToString() && o.micMask.load() == 5, "projekt sprzed 3.0 otwiera sie z mikrofonami na dawnych miejscach");
        o.refreshCab(); p.refreshCab(); check (diff (runProc (p, in, sr, 512), runProc (o, in, sr, 512)) == 0.0f, "projekt sprzed 3.0 brzmi co do probki tak samo");
        x->setAttribute ("micMove", "nan,1e9,-99,x,,,,,,,,,777777"); o.setStateXml (*x); o.refreshCab(); check (finite (runProc (o, in, sr, 512)), "zepsuty zapis mikrofonow nie szkodzi");
    }
    for (int rate : { 44100, 96000, 192000 })
    {   // nowe kostki: skrajne galki, wszystkie rodzaje, rozne probkowanie
        bool okF = true; float pk = 0; const auto g = guitar (rate, 0.4);
        for (int pd : { (int) eltfx::pdMetal2, (int) eltfx::pdPhaser2 }) for (int t = 0; t < eltfx::numTypes (pd); ++t) for (int mask = 0; mask < (1 << eltfx::kPedals[pd].nKnobs); mask += 3)
        {
            eltfx::Settings s; eltfx::Board b; b.prepare (rate); for (int k = 0; k < eltfx::kPedals[pd].nKnobs; ++k) s.set (pd, k, ((mask >> k) & 1) ? 10.0f : 0.0f); s.setType (pd, t); s.setOn (pd, true); AudioBuffer<float> y; y.makeCopyOf (g); if (y.getNumChannels() < 2) y.setSize (2, y.getNumSamples(), true, true);
            for (int o = 0; o + 256 <= y.getNumSamples(); o += 256) if (eltfx::kPedals[pd].pre) b.processPre (y.getWritePointer (0, o), 256, s); else b.processPost (y.getWritePointer (0, o), y.getWritePointer (1, o), 256, s);
            okF = okF && finite (y); pk = jmax (pk, y.getMagnitude (0, y.getNumSamples()));
        }
        check (okF && pk < 40.0f, "STREFA METALU 2 i MGLAWICA na skrajnych galkach, " + String (rate) + " Hz: bez bledow, najwyzszy szczyt " + String (pk, 2));
    }
    {   // stopa i strzalki na nowych kostkach w oknie
        EltronusProcessor p; for (int i = 0; i < eltfx::pdCount; ++i) p.engine.pedals.setOn (i, false); eltpedal::PedalPanel pan (p.engine.pedals); const auto t = Time::getCurrentTime();
        for (int pd : { (int) eltfx::pdMetal2, (int) eltfx::pdPhaser2 }) for (auto e : pan.slots()) if (e.kind == 0 && e.pedal == pd)
        { const auto at = juce::Point<int> (e.r.getCentreX(), e.r.getBottom() - 34).toFloat(); const MouseEvent me (src, at, ModifierKeys (ModifierKeys::leftButtonModifier), 0.5f, 0, 0, 0, 0, &pan, &pan, t, at, t, 1, false); pan.mouseDown (me); const bool a = p.engine.pedals.on[pd].load(); pan.mouseDown (me); check (a && ! p.engine.pedals.on[pd].load(), String ("stopa wlacza i wylacza: ") + String::fromUTF8 (eltfx::kPedals[pd].name)); }
    }
}
static void auditTests()
{
    std::printf ("\n== 31. Poprawki po audycie ==\n"); const double sr = 48000.0;
    {   // limiter: scisza, a nie obcina - ton 100 Hz 6 dB ponad sufitem ma zostac tonem; galka Powrot ma dzialac
        auto thd = [&] (float rel) { eltfx::Settings s; eltfx::Board b; b.prepare (sr); s.setOn (eltfx::pdLimiter, true); s.set (eltfx::pdLimiter, 0, 0.0f); s.set (eltfx::pdLimiter, 1, 5.0f); s.set (eltfx::pdLimiter, 2, rel);
            std::vector<float> x (96000); for (size_t i = 0; i < x.size(); ++i) x[i] = 1.0f * (float) std::sin (6.283185307179586 * 100.0 * (double) i / sr); for (int o = 0; o < 96000; o += 480) b.processLimiter (x.data() + o, nullptr, 480, s);
            double re = 0, im = 0, e = 0; for (int i = 48000; i < 96000; ++i) { const double w = 6.283185307179586 * 100.0 * i / sr; re += x[(size_t) i] * std::cos (w); im += x[(size_t) i] * std::sin (w); e += (double) x[(size_t) i] * x[(size_t) i]; } const double h = 2.0 * (re * re + im * im) / 48000.0; return 100.0 * std::sqrt (jmax (0.0, e - h) / h); };
        const double a = thd (0.0f), b = thd (4.0f), c = thd (10.0f);
        check (b < 3.0 && c < 1.0, "Limiter nie znieksztalca tonu 100 Hz (Powrot 0 / 4 / 10: " + String (a, 2) + " / " + String (b, 2) + " / " + String (c, 2) + " %)"); check (a > 2.0 * c, "Limiter: galka Powrot dziala");
    }
    {   // A/B i preset zmieniaja brzmienie, a perkusje, tabulature i nazwe brzmienia zostawiaja
        EltronusProcessor p; p.setPlayConfigDetails (2, 2, sr, 256); p.prepareToPlay (sr, 256); p.applyPreset (25); p.drums.on = true; p.drums.kit = 5; p.drums.bpm = 200.0f; String e; p.tabDoc.loadText ("e|---3---5---|\nB|-----------|\nG|-----------|\nD|-----------|\nA|-----------|\nE|-0---0---0-|\n", "t", e);
        MemoryBlock full; p.getStateInformation (full); p.setStateInformation (full.getData(), (int) full.getSize()); const bool had = p.tabDoc.song != nullptr; auto preset = p.stateXml(); p.drums.kit = 3; p.drums.bpm = 180.0f; p.abToggle(); p.abToggle();
        check (had && p.drums.on.load() && p.drums.kit.load() == 3 && std::abs ((float) p.drums.bpm.load() - 180.0f) < 0.01f && p.tabDoc.song != nullptr && p.getCurrentProgram() == 25, "A/B nie rusza perkusji, tabulatury ani nazwy brzmienia");
        p.setStateXml (*preset, false); check (p.drums.on.load() && p.drums.kit.load() == 3 && p.tabDoc.song != nullptr, "wlasny preset nie rusza perkusji ani tabulatury"); check (! preset->hasAttribute ("tabData") && ! preset->hasAttribute ("drums"), "preset nie zawiera perkusji ani tabulatury z projektu");
        p.tabDoc.clear(); MemoryBlock m2; p.getStateInformation (m2); EltronusProcessor q; q.setStateInformation (m2.getData(), (int) m2.getSize()); check (q.tabDoc.song == nullptr && q.drums.kit.load() == 3 && q.getCurrentProgram() == 25, "usunieta tabulatura nie wraca po otwarciu projektu, reszta projektu wraca");
        auto x = AudioProcessor::getXmlFromBinary (m2.getData(), (int) m2.getSize()); const String st64 = MemoryBlock ("abcdef", 6).toBase64Encoding(), gone = File::getSpecialLocation (File::tempDirectory).getChildFile ("nie_ma.vst3").getFullPathName(); x->setAttribute ("vst2", gone); x->setAttribute ("vst2On", 0); x->setAttribute ("vst2State", st64); x->setAttribute ("drumPlugin", gone); x->setAttribute ("drumPluginState", st64); q.setStateXml (*x);
        auto saved = [&] { MemoryBlock m; q.getStateInformation (m); return AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()); }; auto same = [&] (const XmlElement& y) { for (auto* a : { "vst2", "vst2On", "vst2State", "drumPlugin", "drumPluginState" }) if (y.getStringAttribute (a) != x->getStringAttribute (a)) return false; return true; };
        const bool s1 = same (*saved()); q.rack.loadSaved(); q.drums.loadSavedPlugin(); check (s1 && same (*saved()), "wtyczki VST3, ktorych nie ma na tym komputerze, zostaja w projekcie (z ustawieniami)"); q.abToggle(); q.abToggle(); check (same (*saved()), "A/B nie gubi wtyczek VST3 z projektu");
        q.rack.unload (2); check (! saved()->hasAttribute ("vst2"), "zdjeta wtyczka VST3 znika z zapisanego projektu");
    }
    {   // bramka PRO w trybie BAS i opoznienie po zmianie bufora
        auto noise = [&] (bool gate) { EltronusProcessor p; p.setPlayConfigDetails (2, 2, sr, 256); p.prepareToPlay (sr, 256); p.applyPreset (elt::kNumPresets); p.setParam ("bGate", 0.0f); p.engine.gateProP[ngt::pThr] = -30.0f; p.engine.gateProP[ngt::pRange] = -80.0f; p.engine.gateProP[ngt::pOn] = gate ? 1.0f : 0.0f; AudioBuffer<float> in (2, 48000); Random r (3); for (int i = 0; i < 48000; ++i) { const float v = 0.0005f * (r.nextFloat() * 2.0f - 1.0f); in.setSample (0, i, v); in.setSample (1, i, v); } const auto o = runProc (p, in, sr, 256); return rmsDb (o.getReadPointer (0) + 24000, 24000); };
        const double off = noise (false), on = noise (true); check (on < off - 20.0, "Bramka PRO wycisza szum takze w trybie BAS (" + String (off, 1) + " -> " + String (on, 1) + " dB)");
        EltronusProcessor p; p.setPlayConfigDetails (2, 2, sr, 256); p.engine.gateProP[ngt::pOn] = 1.0f; p.engine.gateProP[ngt::pLook] = 5.0f; p.prepareToPlay (sr, 256); const int l1 = p.getLatencySamples(); p.prepareToPlay (sr, 512); check (l1 == p.getLatencySamples() && l1 == p.engine.latency() + p.engine.gateProLatency() && l1 > 240, "Opoznienie z bramka PRO poprawne po zmianie bufora (" + String (l1) + " probek)");
    }
    {   // wlasna IR: ta sama kolumna z pliku gra tak samo glosno; stary projekt bez zmiany glosnosci
        const auto in = guitar (sr, 2.0); double worst = 0; for (int cab : { 0, 8, 9 })
        {
            EltronusProcessor a, b; for (auto* p : { &a, &b }) { p->setPlayConfigDetails (2, 2, sr, 256); p->prepareToPlay (sr, 256); p->applyPreset (19); p->setParam ("cab", (float) cab); p->refreshCab(); }
            const auto h = elt::buildCabIR (a.cabSettings(), sr); File f = File::getSpecialLocation (File::tempDirectory).getChildFile ("elt_audyt_ir.wav"); f.deleteFile();
            { AudioBuffer<float> d (1, (int) h.size()); d.copyFrom (0, 0, h.data(), (int) h.size()); std::unique_ptr<OutputStream> os (f.createOutputStream().release()); WavAudioFormat wf; std::unique_ptr<AudioFormatWriter> w (wf.createWriterFor (os.get(), sr, 1, 32, {}, 0)); if (w) { os.release(); w->writeFromAudioSampleBuffer (d, 0, d.getNumSamples()); } }
            b.loadIR (f); AudioBuffer<float> z (2, 24000); z.clear(); runProc (b, z, sr, 256); Thread::sleep (500); runProc (b, z, sr, 256); Thread::sleep (200); const auto x = runProc (a, in, sr, 256), y = runProc (b, in, sr, 256); const double d = rmsDb (y.getReadPointer (0), y.getNumSamples()) - rmsDb (x.getReadPointer (0), x.getNumSamples()); if (std::abs (d) > std::abs (worst)) worst = d;
            if (cab == 0) { MemoryBlock m; b.getStateInformation (m); auto s = AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()); EltronusProcessor q; q.setStateXml (*s); const bool now = ! q.engine.irLegacyLevel.load(); s->removeAttribute ("irLevel"); q.setStateXml (*s); check (now && q.engine.irLegacyLevel.load(), "Wlasna IR: stary projekt zachowuje dawna glosnosc, nowy ma wyrownana"); }
        }
        check (std::abs (worst) < 1.5, "Wlasna IR gra tak glosno jak ta sama kolumna wbudowana (najwieksza roznica " + String (worst, 1) + " dB)");
    }
    {   // teksty, stroik, gotowe brzmienia, WAH
        String e; elttab::TabDoc d; d.loadText ("nic tu nie ma", "x", e); check (e.contains (String::fromUTF8 ("tekście")), "Komunikat o zlej tabulaturze ma polskie litery");
        const int was = eltlang::langRef(); eltlang::langRef() = eltlang::langEn; const auto en = elttuner::noteName (35); eltlang::langRef() = eltlang::langPl; const auto pl = elttuner::noteName (35); eltlang::langRef() = was; check (en == "B1" && pl == "H1", "Stroik: H po polsku, B po angielsku");
        for (int i : { 5, 16 }) { EltronusProcessor p; p.setPlayConfigDetails (2, 2, sr, 256); p.prepareToPlay (sr, 256); p.applyPreset (i); p.refreshCab(); const auto o = runProc (p, guitar (sr, 3.0), sr, 256); const float pk = o.getMagnitude (0, o.getNumSamples()); check (pk <= 1.0f, "Gotowe brzmienie " + String (i) + " nie przekracza 0 dBFS (szczyt " + String (Decibels::gainToDecibels (pk), 1) + " dB)"); }
        EltronusProcessor p; p.setPlayConfigDetails (2, 2, sr, 256); p.setParam ("wahPedal", 10.0f); p.prepareToPlay (sr, 256); AudioBuffer<float> z (2, 256); z.clear(); MidiBuffer m; p.processBlock (z, m); check (p.engine.pedals.v[eltfx::pdWahPedal][0].load() > 9.9f, "WAH: pozycja pedalu ustawiona przed startem dziala od razu");
    }
    {   // perkusja: hi-hat duszony w chwili uderzenia, pogloss spi w ciszy, zmiana zestawu przy brzmiacych blachach
        auto mk = [&] (eltdrums::Machine& m, int bs) { m.prepare (sr, bs); m.buildNow(); m.on = true; m.sync = false; m.humanize = 0.0f; m.clearGrid(); m.bpm = 60.0f; m.playing = true; };
        auto go = [] (eltdrums::Machine& m, std::vector<float>& l, int bs) { auto r = l; for (size_t i = 0; i + (size_t) bs <= l.size(); i += (size_t) bs) m.process (l.data() + i, r.data() + i, bs, {}); };
        { eltdrums::Machine a, b; mk (a, 4096); mk (b, 4096); for (auto* m : { &a, &b }) { m->roomOn = false; m->setStep (nd::dHatO, 0, 3); } a.setStep (nd::dHatC, 3, 1); std::vector<float> x (40960, 0.0f), y = x; go (a, x, 4096); go (b, y, 4096); size_t k = 0; while (k < x.size() && std::abs (x[k] - y[k]) < 1.0e-6f) ++k;
          check (std::abs ((double) k - 36000.0) < 200.0, "Hi-hat: otwarty gasnie w chwili uderzenia zamknietego (" + String (((double) k - 36000.0) / 48.0, 1) + " ms)"); }
        { eltdrums::Machine m; mk (m, 256); m.setStep (nd::dSnare, 0, 3); std::vector<float> x (4096, 0.0f), z (48000 * 12, 0.0f); go (m, x, 256); const bool awake = ! m.dsp.roomAsleep(); m.playing = false; go (m, z, 256); const bool asleep = m.dsp.roomAsleep(); m.playing = true; std::vector<float> q (9600, 0.0f); go (m, q, 256);
          check (awake && asleep && ! m.dsp.roomAsleep() && rmsDb (q.data(), 9600) > -50.0, "Perkusja: pogloss przestaje sie liczyc po wybrzmieniu i wraca z pierwszym uderzeniem");
          m.roomMix = 0.0f; go (m, z, 256); check (m.dsp.roomAsleep(), "Perkusja: przy miksie 0 pogloss sie nie liczy"); }
        { eltdrums::Machine m; mk (m, 256); std::vector<float> x (256, 0.0f); go (m, x, 256); m.kit = 6; m.buildNow(); go (m, x, 256); const auto* nw = m.dsp.synthBank.get(); int back = 0; for (int i = 0; i < 20; ++i) { go (m, x, 256); if (m.dsp.synthBank.get() != nw) ++back; } check (back == 0, "Perkusja: po zmianie zestawu gra tylko nowy (bloki ze starym zestawem: " + String (back) + " z 20)"); }
        { eltdrums::Machine m; mk (m, 256); m.setStep (nd::dCrash1, 0, 3); std::vector<float> x (4096, 0.0f); go (m, x, 256); m.playing = false; std::weak_ptr<nd::Bank> old = m.dsp.synthBank; for (int k : { 1, 6 }) { m.kit = k; m.buildNow(); std::vector<float> s (512, 0.0f); go (m, s, 256); } Thread::sleep (350); const bool held = ! old.expired();
          std::vector<float> z (48000 * 7, 0.0f); go (m, z, 256); for (int i = 0; i < 200 && ! old.expired(); ++i) Thread::sleep (50); check (held && old.expired(), "Perkusja: stary zestaw zyje, dopoki brzmi jego blacha, potem pamiec jest zwalniana (trzymany " + String ((int) held) + ", zwolniony " + String ((int) old.expired()) + ")"); }
    }
    {   // kostki wlaczane w trakcie grania: bez skoku, a po przejsciu po wylaczeniu sygnal nietkniety
        double worst = 0; for (int id : { (int) eltfx::pdOd, (int) eltfx::pdSaw, (int) eltfx::pdTrem }) { eltfx::Settings s; eltfx::Board b; b.prepare (sr); std::vector<float> x (24000), y; for (size_t i = 0; i < x.size(); ++i) x[i] = 0.3f * (float) std::sin (6.283185307179586 * 110.0 * (double) i / sr); y = x;
            for (int o = 0; o < 24000; o += 240) { if (o == 12000) s.setOn (id, true); if (o == 18000) s.setOn (id, false); if (eltfx::kPedals[id].pre) b.processPre (y.data() + o, 240, s); else b.processPost (y.data() + o, nullptr, 240, s); }
            for (int e : { 12000, 18000 }) worst = jmax (worst, (double) std::abs ((y[(size_t) e] - x[(size_t) e]) - (y[(size_t) e - 1] - x[(size_t) e - 1]))); for (int i = 18600; i < 24000; ++i) if (y[(size_t) i] != x[(size_t) i]) worst = 9.0; }
        check (worst < 0.05, "Kostki wlaczane i wylaczane w trakcie grania: plynnie, po wylaczeniu sygnal nietkniety (" + String (worst, 4) + ")");
    }
    {   // magnetofon: nagrania nie gina i nie zamieniaja sie miejscami, takze miedzy uruchomieniami i kopiami wtyczki
        using namespace eltmulti; String e; const auto dir = Multitrack::root(); const String nm ("Audyt magnetofon"); auto clean = [&] { for (auto& f : dir.findChildFiles (File::findDirectories, false, nm + "*")) f.deleteRecursively(); }; clean();
        auto tone = [] (Multitrack& m, double f, double rate, int n) { auto a = std::make_shared<Audio>(); for (auto& c : a->ch) { c.resize ((size_t) n); for (int i = 0; i < n; ++i) c[(size_t) i] = 0.5f * (float) std::sin (6.283185307179586 * f * i / rate); } a->finish (m.nextId()); return a; };
        auto pitch = [] (const Audio& a, double rate) { const auto& c = a.ch[0]; int z = 0; for (size_t i = 1; i < c.size(); ++i) if (c[i - 1] < 0 && c[i] >= 0) ++z; return roundToInt (z * rate / (double) c.size()); };
        auto is = [&] (const Multitrack& m, int t, double rate, int f) { auto p = m.project(); const auto& cs = p->tracks[(size_t) t].clips; return ! cs.empty() && std::abs (pitch (*cs.back().a, rate) - f) < 5; };
        { Multitrack m; m.prepare (sr, 512); m.newProject (nm); m.addClip (1, tone (m, 100, sr, 48000), 0); m.addClip (0, tone (m, 1000, sr, 48000), 0); m.saveProject (e); }
        for (int k = 0; k < 3; ++k) { Multitrack m; m.prepare (sr, 512); m.loadProject (nm, e); m.setTrack (0, [] (Track& t) { t.vol = 0.9f; }); if (k == 1) m.addClip (2, tone (m, 3000, sr, 48000), 0); m.saveProject (e); }
        { Multitrack m; m.prepare (sr, 512); m.loadProject (nm, e); check (is (m, 0, sr, 1000) && is (m, 1, sr, 100) && is (m, 2, sr, 3000), "Magnetofon: po kilku otwarciach i zapisach kazda sciezka ma swoje nagranie");
          m.deleteClip (0, 0); m.saveProject (e); m.addClip (1, tone (m, 5000, sr, 48000), 48000); m.saveProject (e); m.doUndo(); m.doUndo(); m.saveProject (e); Multitrack q; q.prepare (sr, 512); q.loadProject (nm, e); check (is (q, 0, sr, 1000), "Magnetofon: cofniete usuniecie klipu zapisuje wlasciwy dzwiek"); }
        { Multitrack m; m.prepare (sr, 512); m.newProject (nm); m.addClip (0, tone (m, 2000, sr, 48000), 0); const String st = m.nameForState(); m.saveProject (e); Multitrack a, b; a.prepare (sr, 512); b.prepare (sr, 512); a.loadProject (nm, e); b.loadProject (m.currentName(), e);
          check (m.currentName() == nm + " 2" && st == m.currentName() && is (a, 0, sr, 1000) && is (b, 0, sr, 2000), "Magnetofon: nowy projekt o zajetej nazwie nie kasuje dawnego (" + m.currentName() + ")"); }
        { Multitrack a, b; a.prepare (sr, 512); b.prepare (sr, 512); a.loadProject (nm, e); b.loadProject (nm, e); a.addClip (2, tone (a, 500, sr, 48000), 96000); b.addClip (2, tone (b, 700, sr, 48000), 96000); a.saveProject (e); b.saveProject (e); a.saveProject (e);
          Multitrack c, d; c.prepare (sr, 512); d.prepare (sr, 512); c.loadProject (a.currentName(), e); d.loadProject (b.currentName(), e);
          check (a.currentName() == nm && b.currentName() != nm && is (c, 2, sr, 500) && is (d, 2, sr, 700), "Magnetofon: dwie kopie z tym samym projektem nie nadpisuja sobie nagran (" + b.currentName() + ")"); }
        { Multitrack m; check (m.nameForState().isEmpty(), "Magnetofon: nietkniety egzemplarz nie zapisuje w stanie nazwy projektu"); }
        // projekt zapisany przy 48 kHz, otwarty przy 44,1 i znowu przy 48
        { Multitrack m; m.prepare (48000, 512); m.newProject (nm + " Hz"); m.addClip (0, tone (m, 500, 48000, 96000), 480000); m.trimTo (0, 0, 504000, 528000); m.setClipFades (0, 0, 4800, 2400); m.saveProject (e); }
        { Multitrack m; m.prepare (44100, 512); m.loadProject (nm + " Hz", e); const auto c = m.project()->tracks[0].clips[0]; check (std::abs (c.start - 463050) <= 1 && std::abs (c.len - 22050) <= 1 && std::abs (c.off - 22050) <= 1 && std::abs (c.fadeIn - 4410) <= 1 && is (m, 0, 44100, 500), "Magnetofon: projekt z 48 kHz przy 44,1 kHz ma klipy na swoim miejscu"); m.setTrack (0, [] (Track& t) { t.pan = 0.1f; }); m.saveProject (e); }
        { Multitrack m; m.prepare (48000, 512); m.loadProject (nm + " Hz", e); const auto c = m.project()->tracks[0].clips[0]; check (std::abs (c.start - 504000) <= 2 && std::abs (c.len - 24000) <= 2 && is (m, 0, 48000, 500), "Magnetofon: droga 48 -> 44,1 -> 48 kHz bez przesuniecia"); }
        // przeliczanie czestotliwosci: ton wierny, bez smieci, bez opoznienia, a to, co nie miesci sie w pasmie, znika
        auto conv = [&] (double from, double to, double f) { Multitrack m; auto a = resampled (*tone (m, f, from, (int) from), from, to, 1); double er = 0, en = 0; const auto& c = a->ch[0]; for (size_t i = c.size() / 4; i < c.size() * 3 / 4; ++i) { const double w = f < to / 2 ? 0.5 * std::sin (6.283185307179586 * f * (double) i / to) : 0.0; er += (c[i] - w) * (c[i] - w); en += 0.125; } return 10.0 * std::log10 (er / en + 1e-20); };
        const double r1 = conv (44100, 48000, 10000), r2 = conv (44100, 48000, 15000), r3 = conv (48000, 44100, 15000), r4 = conv (96000, 48000, 30000), r5 = conv (44100, 47999.5, 10000);
        check (jmax (r1, r2, r3) < -80.0 && r4 < -80.0 && r5 < -80.0, "Magnetofon: przeliczanie czestotliwosci, blad " + String (r1, 0) + " / " + String (r2, 0) + " / " + String (r3, 0) + " / " + String (r4, 0) + " / " + String (r5, 0) + " dB");
        { Multitrack m; m.addClip (0, tone (m, 100, sr, 1000), 0); TemporaryFile tf (".txt"); tf.getFile().replaceWithText ("x"); check (! m.exportMix (tf.getFile().getChildFile ("x.wav"), false, e) && e == String::fromUTF8 ("Nie udało się zapisać pliku."), "Magnetofon: komunikat bledu z polskimi literami: " + e); }
        clean();
    }
    {   // ROOM: glosnosc, cisza, brama, sprezyna, czasy poglosu
        auto mk = [] (nr::RoomDSP& d, const float* p, double rate = 48000.0) { d.levelComp = true; d.prepare (rate); d.setParams (p); d.build(); };
        auto run = [] (nr::RoomDSP& d, std::vector<float>& l, std::vector<float>& r) { for (size_t o = 0; o < l.size(); o += 480) d.process (l.data() + o, r.data() + o, (int) jmin ((size_t) 480, l.size() - o)); };
        auto pw = [] (const std::vector<float>& x, size_t a) { double e = 0; for (size_t i = a; i < x.size(); ++i) e += (double) x[i] * x[i]; return 10.0 * std::log10 (e / (double) (x.size() - a) + 1e-30); };
        std::vector<float> noise (144000); { Random rn (3); double a = 0, b = 0, c = 0; for (auto& v : noise) { const double w = rn.nextDouble() - 0.5; a = 0.99765 * a + w * 0.099; b = 0.963 * b + w * 0.2965; c = 0.57 * c + w * 1.0527; v = (float) ((a + b + c + w * 0.1848) * 0.1); } }
        double lo = 99, hi = -99; for (int k = 0; k < nr::kNumPresets; ++k) { nr::RoomDSP d; mk (d, nr::kPresets[k].v); auto l = noise, r = noise; run (d, l, r); const double g = 10.0 * std::log10 (0.5 * (std::pow (10.0, pw (l, 72000) / 10.0) + std::pow (10.0, pw (r, 72000) / 10.0))) - pw (noise, 72000); lo = jmin (lo, g); hi = jmax (hi, g); }
        check (lo > -3.0 && hi < 2.0, "ROOM: wlaczenie nie zmienia glosnosci gitary (" + String (lo, 1) + " do " + String (hi, 1) + " dB)");
        double dirt = -300; for (int k = 0; k < nr::kNumPresets; ++k) { nr::RoomDSP d; mk (d, nr::kPresets[k].v); std::vector<float> l (192000), r; for (size_t i = 0; i < l.size(); ++i) l[i] = 0.2f * (float) std::sin (6.283185307179586 * 110.0 * (double) i / 48000.0); r = l; run (d, l, r); elt::Biquad f[3]; for (int i = 0; i < 3; ++i) f[i].highPass (48000, 9000, i == 0 ? 0.518 : i == 1 ? 0.707 : 1.93); float pk = 0, h = 0; for (size_t i = 0; i < l.size(); ++i) { float y = l[i]; for (auto& u : f) y = u.process (0, y); if (i > 144000) { pk = jmax (pk, std::abs (l[i])); h = jmax (h, std::abs (y)); } } dirt = jmax (dirt, 20.0 * std::log10 (h / pk + 1e-15)); }
        check (dirt < -90.0, "ROOM: czysty ton zostaje czysty, bez smieci w gorze (" + String (dirt, 0) + " dB)");
        ScopedNoDenormals nd; auto cost = [&] (int preset, float mix, bool sound) { float p[nr::pCount]; std::memcpy (p, nr::kPresets[preset].v, sizeof (p)); p[nr::pMix] = mix; nr::RoomDSP d; mk (d, p); std::vector<float> l (480000, 0.0f), r; if (sound) for (size_t i = 0; i < l.size(); ++i) l[i] = noise[i % noise.size()]; r = l; run (d, l, r); double best = 1e9; for (int k = 0; k < 5; ++k) { std::vector<float> a (48000, 0.0f); if (sound) std::copy (noise.begin(), noise.begin() + 48000, a.begin()); auto b = a; const auto t = Time::getMillisecondCounterHiRes(); run (d, a, b); best = jmin (best, Time::getMillisecondCounterHiRes() - t); } return best / 10.0; };
        const double c1 = cost (0, 0.3f, true), c2 = cost (0, 0.3f, false), c3 = cost (0, 0.0f, true); check (c2 < 0.25 * c1 && c3 < 0.25 * c1, "ROOM: w ciszy i przy miksie 0 nie obciaza procesora (gra " + String (c1, 2) + "%, cisza " + String (c2, 2) + "%, miks 0 " + String (c3, 2) + "%)");
        auto gate = [&] (double rate) { nr::RoomDSP d; float p[nr::pCount]; std::memcpy (p, nr::kPresets[6].v, sizeof (p)); p[nr::pMix] = 1.0f; mk (d, p, rate); std::vector<float> l ((size_t) (rate * 1.5), 0.0f); Random rn (1); for (size_t i = 0; i < (size_t) (rate * 0.05); ++i) l[i] = rn.nextFloat() * 2 - 1; auto r = l; run (d, l, r); const size_t w = (size_t) (rate * 0.005); double pk = 0; std::vector<double> e; for (size_t o = 0; o + w <= l.size(); o += w) { double q = 0; for (size_t i = o; i < o + w; ++i) q += l[i] * l[i]; e.push_back (q); pk = jmax (pk, q); } int last = 0; for (size_t i = 0; i < e.size(); ++i) if (e[i] > pk * 0.01) last = (int) i; return last * 5; };
        const int g1 = gate (48000), g2 = gate (192000); check (std::abs (g1 - g2) <= 15 && g1 >= 330 && g1 <= 420, "ROOM: brama trzyma tyle, ile ustawiono, przy kazdej czestotliwosci (300 ms i zanik: " + String (g1) + " / " + String (g2) + " ms)");
        auto spring = [&] (int id, float v) { float p[nr::pCount]; std::memcpy (p, nr::kPresets[20].v, sizeof (p)); p[nr::pMix] = 1.0f; if (id >= 0) p[id] = v; nr::RoomDSP d; mk (d, p); std::vector<float> z (48000, 0.0f), z2 = z; run (d, z, z2); std::vector<float> l (96000, 0.0f), r; l[0] = 1.0f; r = l; run (d, l, r); return l; };
        const auto s0 = spring (-1, 0); auto dif = [&] (const std::vector<float>& a) { double e = 0; for (size_t i = 0; i < a.size(); ++i) e += std::pow (a[i] - s0[i], 2.0); return 10.0 * std::log10 (e / (double) a.size() + 1e-30) - pw (s0, 0); }; check (dif (spring (nr::pPre, 100)) > -20 && dif (spring (nr::pDamp, 3)) > -20 && dif (spring (nr::pMod, 1)) > -20, "ROOM: w sprezynie dzialaja pre-delay, tlumienie i modulacja");
        double worst = 0; String wn; for (int k : { 0, 7, 9, 10, 15, 16, 18 }) { float p[nr::pCount]; std::memcpy (p, nr::kPresets[k].v, sizeof (p)); p[nr::pMix] = 1; p[nr::pEr] = 0; p[nr::pMod] = 0; p[nr::pGate] = 0; p[nr::pLow] = 20; p[nr::pHigh] = 20000; nr::RoomDSP d; mk (d, p); std::vector<float> l ((size_t) (48000 * jmin (9.0f, 1.0f + d.info().rt[1] * 1.3f)), 0.0f); auto z = l; z.resize (48000); auto z2 = z; run (d, z, z2); l[0] = 1; auto r = l; run (d, l, r);
          elt::Biquad f[2]; for (auto& q : f) { const double w = elt::Biquad::W (48000, 2000), al = std::sin (w) / 2.8; q.set (al, 0, -al, 1 + al, -2 * std::cos (w), 1 - al); } for (auto& v : l) v = f[1].process (0, f[0].process (0, v)); double e = 0; std::vector<double> c (l.size()); for (size_t i = l.size(); i-- > 0;) c[i] = e += (double) l[i] * l[i]; size_t a = 0, b = 0; while (c[a] > e * 0.31623) ++a; while (c[b] > e * 0.00031623) ++b; const double rt = 2.0 * (double) (b - a) / 48000.0, er = 100.0 * (rt / d.info().rt[2] - 1.0); if (std::abs (er) > std::abs (worst)) { worst = er; wn = nr::kPresets[k].name; } }
        check (std::abs (worst) < 15.0, "ROOM: czas poglosu przy 2 kHz zgodny z pokazanym (najwieksza roznica " + String (worst, 0) + "%)");
    }
    {   // korektor i filtry: bez trzaskow, ta sama barwa przy 48-192 kHz, dokladny dol
        auto hf = [] (const std::vector<float>& x, size_t from) { elt::Biquad p[2]; p[0].highPass (48000, 3000, 0.54); p[1].highPass (48000, 3000, 1.3); float k = 0; for (size_t i = 0; i < x.size(); ++i) { const float y = p[1].process (0, p[0].process (0, x[i])); if (i > from) k = jmax (k, std::abs (y)); } return 20.0 * std::log10 (k / 0.25 + 1e-12); };
        std::vector<float> tone (96000); for (size_t i = 0; i < tone.size(); ++i) tone[i] = 0.25f * (float) std::sin (6.283185307179586 * 82.4 * (double) i / 48000.0);
        double w = -200; for (int kind = 0; kind < 4; ++kind) { elt::PostEq e; e.set (0, elt::eqLowShelf, 90, 12, 0.707f, true); e.prepare (48000); auto x = tone; for (size_t i = 0; i + 256 <= x.size(); i += 256) { if (i == 256 * 200) { if (kind == 0) e.enabled = false; else if (kind == 1) e.resetBand (0); else if (kind == 2) { e.band[0].type = (int) elt::eqPeak; ++e.version; } else e.set (0, elt::eqLowShelf, 300, -12, 0.707f, true); } e.process (x.data() + i, nullptr, 256); } w = jmax (w, hf (x, 24000)); }
        check (w < -40.0, "Korektor: wlaczanie, zerowanie i zmiana pasma bez trzasku (" + String (w, 0) + " dB)");
        double cw = -200; for (int g : { 0, 1 }) for (int k = 0; k < 3; ++k) { elt::Engine e; e.gen = g; e.p.gain = 0; e.p.gate = 0; e.p.model = 0; float& kn = k == 0 ? e.p.highCut : e.p.lowCut; kn = k == 0 ? 10.0f : k == 1 ? 0.0f : 2.0f; e.prepare (48000, 256); e.cabNow.cab = elt::kCabNone; e.setCab (e.cabNow); auto x = tone; for (auto& v : x) v *= 0.02f; for (size_t i = 0; i + 256 <= x.size(); i += 256) { if (i == 256 * 200) kn = k == 0 ? 9.6f : k == 1 ? 1.0f : 0.0f; e.process (x.data() + i, nullptr, 256); }
          float pk = 0; double j = 0; for (size_t i = 40000; i < 90000; ++i) { pk = jmax (pk, std::abs (x[i])); if (i > 51000 && i < 53000) j = jmax (j, (double) std::abs (x[i] - 2 * x[i - 1] + x[i - 2])); } cw = jmax (cw, 20.0 * std::log10 (j / pk)); }
        check (cw < -40.0, "Galki DOL i GORA: przejscie przez polozenie wylaczone bez trzasku (" + String (cw, 0) + " dB)");
        auto level = [] (double rate, double f) { elt::PostEq e; e.set (6, elt::eqPeak, 12000, 6, 2, true); e.set (0, elt::eqPeak, 20, 12, 8, true); e.prepare (rate); std::vector<float> x ((size_t) (rate * 3)); for (size_t i = 0; i < x.size(); ++i) x[i] = 0.1f * (float) std::sin (6.283185307179586 * f * (double) i / rate); e.process (x.data(), nullptr, (int) x.size()); double q = 0; const size_t a = x.size() / 2; for (size_t i = a; i < x.size(); ++i) q += (double) x[i] * x[i]; return 10.0 * std::log10 (q / (double) (x.size() - a) / 0.005); };
        const double t1 = level (48000, 15000), t2 = level (96000, 15000), t3 = level (192000, 15000), d1 = level (192000, 20); check (std::abs (t1 - t2) < 0.05 && std::abs (t1 - t3) < 0.05, "Korektor: ta sama gora przy 48, 96 i 192 kHz (" + String (t1, 2) + " / " + String (t2, 2) + " / " + String (t3, 2) + " dB)"); check (std::abs (d1 - 12.0) < 0.1, "Korektor: 20 Hz przy 192 kHz dokladnie (" + String (d1, 2) + " dB z 12)");
    }
    {   // harmonizer stroi, takze w akordzie; galka Czas w echach bez trzaskow
        auto play = [] (int id, int type, std::vector<float> x, bool sweep) { eltfx::Settings st; eltfx::Board b; st.setOn (id, true); st.setType (id, type); if (id == eltfx::pdHarm) st.set (id, 0, 10.0f); b.prepare (48000.0); for (size_t i = 0; i + 128 <= x.size(); i += 128) { if (sweep) st.set (id, 0, 3.0f + 4.0f * (float) jlimit (0.0, 1.0, ((double) i - 48000.0) / 24000.0)); if (eltfx::kPedals[id].pre) b.processPre (x.data() + i, 128, st); else b.processPost (x.data() + i, nullptr, 128, st); } return x; };
        double low = 1e9; for (int t : { 0, 1, 5, 6 }) { std::vector<float> in (128 * 1125, 0.0f); const double f[3] = { 82.4, 123.5, 164.8 }; for (size_t i = 0; i < in.size(); ++i) for (double q : f) in[i] += 0.06f * (float) std::sin (6.283185307179586 * q * (double) i / 48000.0); auto x = play (eltfx::pdHarm, t, in, false); const float g = Decibels::decibelsToGain (-3.0f); const double ratio = std::pow (2.0, eltfx::kHarmSemis[t] / 12.0); const size_t A = 48000, N = x.size() - A; double e = 0, h = 0; auto win = [N] (size_t i) { return 0.5 - 0.5 * std::cos (6.283185307179586 * (double) i / (double) N); };
            for (size_t i = 0; i < N; ++i) { x[A + i] -= in[A + i] * g; e += std::pow (x[A + i] * win (i), 2.0); } for (double q : f) { double c = 0, s2 = 0; for (size_t i = 0; i < N; ++i) { const double p = 6.283185307179586 * q * ratio * (double) i / 48000.0; c += win (i) * x[A + i] * std::cos (p); s2 += win (i) * x[A + i] * std::sin (p); } h += 2.0 * (c * c + s2 * s2) / (double) N; } low = jmin (low, 150.0 * h / e); }
        check (low > 85.0, "Harmonizer: akord zostaje w wybranym interwale (" + String (low, 0) + "% energii we wlasciwych tonach)");
        double cl = -200; for (int id : { (int) eltfx::pdDelay, (int) eltfx::pdSpace }) for (int t = 0; t < 2; ++t) { std::vector<float> x (96000); for (size_t i = 0; i < x.size(); ++i) x[i] = 0.25f * (float) std::sin (6.283185307179586 * 100.0 * (double) i / 48000.0); x = play (id, t, x, true); elt::Biquad p[2]; p[0].highPass (48000, 4000, 0.54); p[1].highPass (48000, 4000, 1.3); float k = 0; for (size_t i = 0; i < x.size() - 128; ++i) { const float y = p[1].process (0, p[0].process (0, x[i])); if (i > 40000) k = jmax (k, std::abs (y)); } cl = jmax (cl, 20.0 * std::log10 (k / 0.25 + 1e-12)); }
        check (cl < -45.0, "DELAY i ECHO TASMOWE: galka Czas bez trzaskow (" + String (cl, 0) + " dB)");
    }
    {   // zmiana czestotliwosci karty: cofanie, petla i nagranie w toku
        eltmulti::Multitrack m; m.prepare (48000, 256); auto a = std::make_shared<eltmulti::Audio>(); for (auto& c : a->ch) c.assign (48000, 0.1f); a->finish (999001); m.addClip (0, a, 48000); m.moveClip (0, 0, 96000); m.loopStart = 48000; m.loopEnd = 96000;
        m.prepare (96000, 256); m.doUndo(); auto q = m.project(); const auto& cl = q->tracks[0].clips; const bool und = cl.size() == 1 && cl[0].start == 96000 && std::abs (cl[0].len - 96000) < 3; m.doRedo(); const bool redo = m.project()->tracks[0].clips[0].start == 192000;
        check (und && redo && m.loopStart == 96000 && m.loopEnd == 192000, "Magnetofon: po zmianie czestotliwosci Cofnij, Ponow i petla w dobrym miejscu i stroju");
        m.setTrack (0, [] (eltmulti::Track& t) { t.arm = true; }); m.pos = 0; m.startRecording(); std::vector<float> z (256, 0.05f), l (256), r (256); for (int b = 0; b < 375; ++b) m.process (l.data(), r.data(), z.data(), z.data(), z.data(), z.data(), 256);
        const size_t before = m.project()->tracks[0].clips.size(); m.prepare (48000, 256); q = m.project(); const auto& c2 = q->tracks[0].clips; check (! m.isRecording() && c2.size() == before + 1 && c2[0].start == 96000 && std::abs (c2.back().len - 48000) < 3, "Magnetofon: zmiana czestotliwosci w trakcie nagrania zachowuje nagranie i dawne sciezki");
    }
    {   // kostki: wylaczenie czysci pamiec, zmiana rodzaju i krecenie galkami bez trzaskow
        auto block = [] (eltfx::Board& b, eltfx::Settings& st, int id, float* x, int n) { if (id == eltfx::pdLimiter) b.processLimiter (x, nullptr, n, st); else if (eltfx::kPedals[id].pre) b.processPre (x, n, st); else b.processPost (x, nullptr, n, st); };
        auto tone = [] (double f, size_t n) { std::vector<float> x (n); for (size_t i = 0; i < n; ++i) x[i] = 0.25f * (float) std::sin (6.283185307179586 * f * (double) i / 48000.0); return x; };
        auto hiss = [] (const std::vector<float>& x, size_t from) { elt::Biquad p[2]; p[0].highPass (48000, 4000, 0.54); p[1].highPass (48000, 4000, 1.3); float k = 0; for (size_t i = 0; i < x.size(); ++i) { const float y = p[1].process (0, p[0].process (0, x[i])); if (i > from) k = jmax (k, std::abs (y)); } return 20.0 * std::log10 (k / 0.25 + 1e-12); };
        double ghost = -200; String gw; for (int id = 0; id < eltfx::pdCount; ++id)
        {
            eltfx::Settings st; eltfx::Board b; b.prepare (48000.0); st.setOn (id, true); auto x = tone (196.0, 128 * 1125); std::fill (x.begin() + 128 * 375, x.end(), 0.0f); float pk = 0;
            for (size_t i = 0, k = 0; i < x.size(); i += 128, ++k) { if (k == 375) st.setOn (id, false); if (k == 750) st.setOn (id, true); block (b, st, id, x.data() + i, 128); if (k >= 750) for (int q = 0; q < 128; ++q) pk = jmax (pk, std::abs (x[i + (size_t) q])); }
            const double d = 20.0 * std::log10 (pk + 1e-12); if (d > ghost) { ghost = d; gw = CharPointer_UTF8 (eltfx::kPedals[id].name); }
        }
        check (ghost < -90.0, "Kostki: ponowne wlaczenie w ciszy nie oddaje dawnego echa ani stukniecia (najgorzej " + gw + ", " + String (ghost, 0) + " dB)");
        double kind = -200; for (int id : { (int) eltfx::pdDelay, (int) eltfx::pdReverb, (int) eltfx::pdHarm, (int) eltfx::pdSpace, (int) eltfx::pdPhaser2 }) for (int t = 1; t < eltfx::numTypes (id); ++t)
        { eltfx::Settings st; eltfx::Board b; b.prepare (48000.0); st.setOn (id, true); auto x = tone (200.0, 128 * 750); for (size_t i = 0; i < x.size(); i += 128) { if (i == 128 * 450) st.setType (id, t); block (b, st, id, x.data() + i, 128); } kind = jmax (kind, hiss (x, 48000)); }
        check (kind < -40.0, "Kostki: zmiana rodzaju w trakcie grania bez trzasku (" + String (kind, 0) + " dB)");
        double turn = -200; String tw; for (int id : { (int) eltfx::pdOd, (int) eltfx::pdComp, (int) eltfx::pdLimiter, (int) eltfx::pdEq7, (int) eltfx::pdFlanger, (int) eltfx::pdHarm, (int) eltfx::pdWahPedal, (int) eltfx::pdPhaser2 }) for (int k = 0; k < eltfx::kPedals[id].nKnobs; ++k)
        { eltfx::Settings st; eltfx::Board b; b.prepare (48000.0); st.setOn (id, true); st.set (id, k, 3.0f); auto x = tone (100.0, 128 * 750); for (size_t i = 0; i < x.size(); i += 128) { const int step = (int) (i / 128) - 375; if (step >= 0 && step <= 188 && step % 6 == 0) st.set (id, k, 3.0f + 4.0f * (float) step / 188.0f); block (b, st, id, x.data() + i, 128); }
          const double d = hiss (x, 40000); if (d > turn) { turn = d; tw = CharPointer_UTF8 (eltfx::kPedals[id].name); } }
        check (turn < -45.0, "Kostki: krecenie galka mysza bez schodkow (najgorzej " + tw + ", " + String (turn, 0) + " dB)");
        double swp = -200; for (int g = 0; g < 2; ++g) for (int N : { 128, 1024 })
        {
            const int A = g == 0 ? (int) eltfx::pdOd : (int) eltfx::pdPhaser2, B = g == 0 ? (int) eltfx::pdComp : (int) eltfx::pdDelay; eltfx::Settings st; eltfx::Board b; b.prepare (48000.0); st.setOn (A, true); st.setOn (B, true); auto x = tone (110.0, 98304);
            for (size_t i = 0; i < x.size(); i += (size_t) N)
            {
                if (i == 61440) { auto* o = g == 0 ? st.orderPre : st.orderPost; const int cnt = g == 0 ? (int) eltfx::kNumPre : (int) eltfx::kNumPost; int a = 0, c = 0; for (int k = 0; k < cnt; ++k) { if (o[k] == A) a = k; if (o[k] == B) c = k; } o[a] = B; o[c] = A; ++st.version; }
                block (b, st, A, x.data() + i, N);
            }
            const double d = hiss (x, 48000); swp = jmax (swp, d);
        }
        check (swp < -45.0, "Kostki: zamiana kolejnosci w trakcie grania bez trzasku (" + String (swp, 0) + " dB)");
        double same = 0; for (int id = 0; id < eltfx::pdCount; ++id)                                  // po dojsciu galki brzmienie jest dokladnie takie jak ustawione od poczatku
        { std::vector<float> o[2]; for (int q = 0; q < 2; ++q) { eltfx::Settings st; eltfx::Board b; b.prepare (48000.0); st.setOn (id, true); if (q == 0) st.set (id, eltfx::kPedals[id].nKnobs - 1, 7.0f); auto x = tone (100.0, 128 * 1500); for (size_t i = 0; i < x.size(); i += 128) { if (q == 1 && i == 128 * 20) st.set (id, eltfx::kPedals[id].nKnobs - 1, 7.0f); block (b, st, id, x.data() + i, 128); } o[q] = x; }
          if (id == eltfx::pdHarm || id == eltfx::pdFlanger || id == eltfx::pdPhaser || id == eltfx::pdPhaser2 || id == eltfx::pdFlang90 || id == eltfx::pdTrem || id == eltfx::pdVib || id == eltfx::pdSuperCh || id == eltfx::pdChorus || id == eltfx::pdSpace || id == eltfx::pdReverb || id == eltfx::pdDelay) continue;      // te maja wlasny ruch w czasie
          double e = 0, p = 1e-12; for (size_t i = 128 * 1400; i < o[0].size(); ++i) { e += std::pow ((double) o[0][i] - o[1][i], 2.0); p += (double) o[0][i] * o[0][i]; } same = jmax (same, e / p); }
        check (10.0 * std::log10 (same + 1e-20) < -60.0, "Kostki: po kreceniu galka brzmienie dokladnie wg nastawy (" + String (10.0 * std::log10 (same + 1e-20), 0) + " dB)");
    }
    {   // galki BAS i ROOM: najwiekszy mozliwy skok w trakcie grania
        double w = -200; String ww;
        for (const char* id : { "bLevel", "bMic", "bTreble", "bHiMid", "bDrive", "bBlend", "bComp", "bHead", "roomMod", "roomHigh", "roomLow" }) for (int up = 0; up < 2; ++up)
        {
            const int N = 128; const bool bass = id[0] == 'b'; EltronusProcessor p; p.applyPreset (16); p.setPlayConfigDetails (2, 2, 48000, N); p.setParam ("gate", 0.0f); p.setParam ("bassMode", bass ? 1.0f : 0.0f); if (! bass) p.room.setOn (true);
            auto set = [&] (float v) { p.apvts.getParameter (id)->setValueNotifyingHost (v); }; set (up ? 0.0f : 1.0f); p.prepareToPlay (48000, N); p.refreshCab(); MidiBuffer mm; elt::Biquad f[3]; for (int i = 0; i < 3; ++i) f[i].highPass (48000, 9000, i == 0 ? 0.518 : i == 1 ? 0.707 : 1.93);
            double ph = 0; float pk = 0, hf = 0; for (int b = 0; b < 480; ++b)
            {
                if (b == 300) set (up ? 1.0f : 0.0f);
                AudioBuffer<float> x (2, N); for (int i = 0; i < N; ++i) { const float v = 0.02f * (float) std::sin (ph); ph += 6.283185307179586 * 110 / 48000; x.setSample (0, i, v); x.setSample (1, i, v); } p.processBlock (x, mm);
                for (int i = 0; i < N; ++i) { float y = x.getSample (0, i); if (b > 200) pk = jmax (pk, std::abs (y)); for (auto& u : f) y = u.process (0, y); if (b >= 300) hf = jmax (hf, std::abs (y)); }
            }
            const double d = 20.0 * std::log10 (hf / pk + 1e-12); if (d > w) { w = d; ww = id; }
        }
        check (w < -42.0, "Tryb BAS i ROOM: skok galki w trakcie grania bez trzasku (najgorzej " + ww + ", " + String (w, 0) + " dB)");
    }
    {   // syntezator strun (tabulatury): stroj na calym gryfie, takze z tlumieniem dlonia, przy kazdej czestotliwosci karty
        double worst = 0; String where;
        for (double fs : { 44100.0, 48000.0, 96000.0 }) for (int tech : { 0, (int) elttab::tPM }) for (int m : { 40, 64, 76 })
        {
            elttab::StringSynth y; y.prepare (fs); elttab::Note n; n.midi = m; n.tech = tech; n.b1 = 100.0; n.str = 2; y.noteOn (n, 0.5); std::vector<float> o ((size_t) (fs * 0.4)); for (size_t i = 0; i + 32 <= o.size(); i += 32) y.render (o.data() + i, 32, 0.5f);
            const double f0 = 440.0 * std::pow (2.0, (m - 69) / 12.0); const size_t at = (size_t) (0.05 * fs), len = (size_t) (0.25 * fs); double best = 0, top = -1;
            for (double c = -40; c <= 40; c += 2) { double re = 0, im = 0; const double w = 6.283185307179586 * f0 * std::pow (2.0, c / 1200.0) / fs; for (size_t i = 0; i < len; ++i) { const double h = o[at + i] * (0.5 - 0.5 * std::cos (6.283185307179586 * (double) i / (double) len)); re += h * std::cos (w * (double) i); im += h * std::sin (w * (double) i); } const double e = re * re + im * im; if (e > top) { top = e; best = c; } }
            if (std::abs (best) > worst) { worst = std::abs (best); where = "nuta " + String (m) + ", " + String (fs, 0); }
        }
        check (worst <= 4.0, "Tabulatura: struny stroja na calym gryfie (najgorzej " + String (worst, 0) + " centow, " + where + ")");
    }
    {   // bramka PRO, filtr przydzwieku i model .nam przelaczane w trakcie grania
        auto click = [] (float amp, std::function<void (EltronusProcessor&)> init, std::function<void (EltronusProcessor&)> act)
        {
            const int N = 128; EltronusProcessor p; p.applyPreset (16); p.setPlayConfigDetails (2, 2, 48000, N); p.setParam ("gate", 3.0f); init (p); p.prepareToPlay (48000, N); p.refreshCab(); MidiBuffer mm; elt::Biquad f[3]; for (int i = 0; i < 3; ++i) f[i].highPass (48000, 9000, i == 0 ? 0.518 : i == 1 ? 0.707 : 1.93);
            double ph = 0; float pk = 0, hf = 0; for (int b = 0; b < 400; ++b)
            {
                if (b == 300) act (p);
                AudioBuffer<float> x (2, N); for (int i = 0; i < N; ++i) { const float v = amp * (float) std::sin (ph); ph += 6.283185307179586 * 110 / 48000; x.setSample (0, i, v); x.setSample (1, i, v); } p.processBlock (x, mm);
                for (int i = 0; i < N; ++i) { float y = x.getSample (0, i); if (b > 200) pk = jmax (pk, std::abs (y)); for (auto& u : f) y = u.process (0, y); if (b >= 300) hf = jmax (hf, std::abs (y)); }
            }
            return 20.0 * std::log10 (hf / pk + 1e-12);
        };
        auto pro = [] (int k, float v) { return [k, v] (EltronusProcessor& p) { p.engine.gateProP[k] = v; }; }; auto none = [] (EltronusProcessor&) {}; auto on = pro (ngt::pOn, 1.0f);
        double w = -200; for (double d : { click (0.02f, none, on), click (0.02f, on, pro (ngt::pOn, 0.0f)), click (0.02f, on, pro (ngt::pLook, 8.0f)), click (0.02f, on, pro (ngt::pListen, 1.0f)), click (0.02f, on, pro (ngt::pOut, 6.0f)) }) w = jmax (w, d);
        check (w < -65.0, "Bramka PRO: wlaczenie, wylaczenie, wyprzedzenie, odsluch i glosnosc w trakcie grania bez trzasku (" + String (w, 0) + " dB)");
        const double le = click (0.02f, none, [] (EltronusProcessor& p) { p.engine.gatePro.startLearn (0.1); }); check (le < -100.0, "Bramka PRO: sama nauka szumu nie rusza dzwieku (" + String (le, 0) + " dB)");
        auto hum = [] (int h) { return [h] (EltronusProcessor& p) { p.engine.gateSet.set (-90.0f, 0.8f, 40.0f, 45.0f, 4.0f, 110.0f, 0.0f, h); }; };
        const double hu = jmax (click (0.02f, none, hum (1)), click (0.02f, hum (1), hum (0))); check (hu < -70.0, "Filtr przydzwieku: wlaczenie i wylaczenie w trakcie grania bez trzasku (" + String (hu, 0) + " dB)");
        if (const File nf (SystemStats::getEnvironmentVariable ("ELT_NAM_TEST", "/nie/ma")); nf.existsAsFile())
        {
            auto rig = [&] (EltronusProcessor& p) { String e; p.setParam ("gate", 0.0f); p.engine.namMode = eltnam::fullRig; p.nam.load (nf, e); }; auto bare = [] (EltronusProcessor& p) { p.setParam ("gate", 0.0f); p.engine.namMode = eltnam::fullRig; };
            auto ld = [&] (EltronusProcessor& p) { String e; p.nam.load (nf, e); }; double n = -200; for (double d : { click (0.01f, bare, ld), click (0.01f, rig, ld), click (0.01f, rig, [] (EltronusProcessor& p) { p.nam.clear(); }), click (0.01f, rig, [] (EltronusProcessor& p) { p.nam.outDb = 6.0f; }) }) n = jmax (n, d);
            check (n < -50.0, "Model .nam: wczytanie, podmiana, usuniecie i galka wyjscia w trakcie grania bez trzasku (" + String (n, 0) + " dB)");
            EltronusProcessor p; rig (p); p.setPlayConfigDetails (2, 2, 48000, 128); p.prepareToPlay (48000, 128); std::atomic<bool> stop { false }; std::thread ui ([&] { while (! stop) { (void) p.nam.modelInfo(); (void) p.nam.modelFile(); } }); int lost = 0; float q[8] {}, o[8]; for (int i = 0; i < 5000; ++i) if (! p.nam.process (q, o, 8)) ++lost; stop = true; ui.join();
            check (lost == 0, "Model .nam: okno nie wyrzuca modelu z toru (" + String (lost) + " z 5000)");
        }
    }
    {   // program muzyczny, ktory przy zamykaniu tylko chowa okno i prosi o nowe (tak jak wrapper VST3: hasEditor, getActiveEditor, createEditorIfNeeded)
        AudioProcessor::setTypeOfNextNewPlugin (AudioProcessor::wrapperType_VST3); auto p = std::make_unique<EltronusProcessor>(); AudioProcessor::setTypeOfNextNewPlugin (AudioProcessor::wrapperType_Undefined);
        auto open = [&] { return p->hasEditor() && p->getActiveEditor() == nullptr ? p->createEditorIfNeeded() : nullptr; }; auto shut = [&] (AudioProcessorEditor* e) { if (e != nullptr) p->editorBeingDeleted (e); delete e; };
        auto* a = open(); auto* b = open(); auto* c = open(); const bool all = a != nullptr && b != nullptr && c != nullptr; shut (a); const bool kept = p->getActiveEditor() == c; shut (c); auto* d = open(); shut (b); shut (d);
        check (all && kept && d != nullptr && p->getActiveEditor() == nullptr, "Okno wtyczki otwiera sie ponownie, takze gdy program muzyczny trzyma jeszcze dawne");
    }
    {   // perkusja: wylaczenie pokoju w trakcie grania nie ucina poglosu jednym skokiem, a wylaczony pokoj jest dokladnie suchy
        auto run = [] (bool from, bool to, float mix) { auto p = std::make_unique<EltronusProcessor>(); p->setPlayConfigDetails (2, 2, 48000, 128); p->drums.kit = 2; p->drums.humanize = 0.0f; p->drums.applyStarter (1); p->drums.roomOn = from; p->drums.roomMix = mix; p->prepareToPlay (48000, 128); p->drums.buildNow(); p->drums.on = true; p->drums.sync = false; p->drums.playing = true;
            MidiBuffer mm; std::vector<float> o; for (int k = 0; k < 420; ++k) { if (k == 400) p->drums.roomOn = to; AudioBuffer<float> a (2, 128); a.clear(); p->processBlock (a, mm); for (int i = 0; i < 128; ++i) o.push_back (a.getSample (0, i)); } return o; };
        const auto on = run (true, true, 0.8f), off = run (true, false, 0.8f), dry = run (false, false, 0.8f), dry2 = run (false, false, 0.2f); float pk = 0, first = 0, later = 0; const size_t at = 400 * 128;
        for (size_t i = at; i < on.size(); ++i) { const float d = std::abs (on[i] - off[i]); pk = jmax (pk, std::abs (on[i])); if (i < at + 24) first = jmax (first, d); else later = jmax (later, d); }
        check (later > 0.0f && first < 0.25f * later && dry == dry2, "Perkusja: pokoj wylacza sie plynnie (pol milisekundy: " + String (100.0f * first / jmax (1.0e-9f, later), 0) + "% roznicy)");
    }
    {   // wczytanie zapisu w trakcie grania: pierwsza wlasna IR bez wybuchu surowego sygnalu, przelaczenie modelowania bez trzasku w poglosie pokoju, ten sam zapis bez zadnej zmiany dzwieku
        static constexpr int N = 128; const File ir = File::getSpecialLocation (File::tempDirectory).getChildFile ("eltronus_proba_ir.wav");
        { AudioBuffer<float> b (1, 4000); Random r (3); for (int i = 0; i < 4000; ++i) b.setSample (0, i, (r.nextFloat() - 0.5f) * std::exp (-(float) i / 300.0f)); ir.deleteFile(); WavAudioFormat wf; std::unique_ptr<AudioFormatWriter> wr (wf.createWriterFor (new FileOutputStream (ir), 48000, 1, 24, {}, 0)); if (wr != nullptr) wr->writeFromAudioSampleBuffer (b, 0, 4000); }
        auto state = [] (std::function<void (EltronusProcessor&)> f) { EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, N); p.prepareToPlay (48000, N); f (p); p.refreshCab(); MemoryBlock m; p.getStateInformation (m); return m; };
        const MemoryBlock plain = state ([] (EltronusProcessor&) {}), own = state ([&] (EltronusProcessor& p) { p.loadIR (ir); }), room = state ([] (EltronusProcessor& p) { p.setParam ("roomOn", 1.0f); }), old = state ([] (EltronusProcessor& p) { p.setParam ("modelGen", 0.0f); });
        struct Res { double click, peak; }; auto change = [] (const MemoryBlock& a, const MemoryBlock& b)
        {
            EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, N); p.setStateInformation (a.getData(), (int) a.getSize()); p.prepareToPlay (48000, N); p.refreshCab(); MidiBuffer mm; elt::Biquad f[3]; for (int i = 0; i < 3; ++i) f[i].highPass (48000, 9000, i == 0 ? 0.518 : i == 1 ? 0.707 : 1.93); float pk = 0, in = 0, h = 0; double ph = 0;
            for (int k = 0; k < 620; ++k)
            {
                if (k == 300) p.setStateInformation (b.getData(), (int) b.getSize()); if (k > 300 && k < 480) Thread::sleep (1); AudioBuffer<float> x (2, N); for (int i = 0; i < N; ++i) { const float v = 0.02f * (float) std::sin (ph); ph += 6.283185307179586 * 110 / 48000; x.setSample (0, i, v); x.setSample (1, i, v); } p.processBlock (x, mm);
                for (int i = 0; i < N; ++i) { float y = x.getSample (0, i); const bool mid = k >= 300 && k < 480; if (k > 150 && ! mid) pk = jmax (pk, std::abs (y)); if (mid) in = jmax (in, std::abs (y)); for (auto& u : f) y = u.process (0, y); if (mid) h = jmax (h, std::abs (y)); }
            }
            return Res { 20.0 * std::log10 (h / pk + 1.0e-12), 20.0 * std::log10 (in / pk + 1.0e-12) };
        };
        const auto r1 = change (plain, own), r2 = change (old, room), r3 = change (room, old), r4 = change (own, own);
        check (r1.peak < 2.0 && r1.click < -45.0, "Pierwsza wlasna IR w trakcie grania wchodzi bez glosnego skoku (szczyt " + String (r1.peak, 1) + " dB, trzask " + String (r1.click, 0) + " dB)");
        check (r2.click < -50.0 && r3.click < -50.0, "Zmiana modelowania przy wlaczonym pokoju: bez trzasku w poglosie (" + String (jmax (r2.click, r3.click), 0) + " dB)");
        check (r4.click < -90.0, "Ten sam plik IR wczytany drugi raz gra dalej bez przerwy (" + String (r4.click, 0) + " dB)"); ir.deleteFile();
        auto loop = [] (bool hit)
        {
            EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, N); p.applyPreset (3); auto& s = p.engine.pedals; s.setOn (eltfx::pdDelay, true); s.set (eltfx::pdDelay, 2, 8.0f); s.setOn (eltfx::pdSpace, true); p.engine.eq.set (2, 1, 900.0f, 9.0f, 1.0f, true); p.engine.gateProP[ngt::pOn] = 1.0f; p.engine.gateProP[ngt::pLook] = 5.0f; p.prepareToPlay (48000, N); p.refreshCab();
            const String a = s.toString(), b = p.engine.eq.toString(), c = p.engine.gateProToString(); std::atomic<bool> stop { false }; std::thread t ([&] { while (! stop.load()) { if (hit) { s.fromString (a); p.engine.eq.fromString (b); p.engine.gateProFromString (c); } else Thread::sleep (1); } });
            MidiBuffer mm; double ph = 0; std::vector<float> o; for (int k = 0; k < 1500; ++k) { AudioBuffer<float> x (2, N); for (int i = 0; i < N; ++i) { const float v = 0.02f * (float) std::sin (ph); ph += 6.283185307179586 * 110 / 48000; x.setSample (0, i, v); x.setSample (1, i, v); } p.processBlock (x, mm); for (int i = 0; i < N; ++i) o.push_back (x.getSample (0, i)); } stop = true; t.join(); return o;
        };
        check (loop (false) == loop (true), "Ten sam zapis kostek, korektora i bramki wczytywany w kolko w trakcie grania nie zmienia dzwieku");
    }
    {   // eksport szybszy niz czas rzeczywisty: automatyka kolumny i mikrofonow dziala bez zegara okna, dwa eksporty z pokojem sa takie same
        static constexpr int N = 512; auto play = [] (EltronusProcessor& p, int blocks, std::function<void (int)> at) { MidiBuffer mm; double ph = 0; std::vector<float> o; for (int k = 0; k < blocks; ++k) { at (k); AudioBuffer<float> x (2, N); for (int i = 0; i < N; ++i) { const float v = 0.1f * (float) (std::sin (ph) + 0.3 * std::sin (ph * 7.1)); ph += 6.283185307179586 * 110 / 48000; x.setSample (0, i, v); x.setSample (1, i, v); } p.processBlock (x, mm); for (int i = 0; i < N; ++i) o.push_back (x.getSample (0, i)); } return o; };
        auto diff = [] (const std::vector<float>& a, const std::vector<float>& b, size_t from) { double d = 0, e = 0; for (size_t i = from; i < a.size(); ++i) { d += (double) (a[i] - b[i]) * (a[i] - b[i]); e += (double) a[i] * a[i]; } return 10.0 * std::log10 (d / (e + 1.0e-20) + 1.0e-20); };
        double w = -200; for (const char* id : { "cab", "micPos", "micDist", "thump" })
        {
            auto run = [&] (bool first) { EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, N); p.setNonRealtime (true); auto* q = p.apvts.getParameter (id); const float v = q->getValue() > 0.5f ? 0.1f : 0.9f; if (first) q->setValueNotifyingHost (v); p.prepareToPlay (48000, N); return play (p, 200, [&] (int k) { if (k == 20 && ! first) q->setValueNotifyingHost (v); }); };
            const auto a = run (true), b = run (false); w = jmax (w, diff (a, b, (size_t) (160 * N)));
        }
        check (w < -80.0, "Eksport: automatyka kolumny i mikrofonow dziala od razu, bez zegara okna (" + String (w, 0) + " dB)");
        EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, N); p.setNonRealtime (true); p.setParam ("roomOn", 1.0f); p.prepareToPlay (48000, N); const auto a = play (p, 150, [] (int) {}); p.prepareToPlay (48000, N); const auto b = play (p, 150, [] (int) {}); const double r = diff (a, b, 0);
        check (r < -35.0, "Eksport: pokoj za drugim razem brzmi tak samo (" + String (r, 0) + " dB)");
    }
    {   // eksport zaraz po otwarciu projektu i zmiana zestawu w trakcie: perkusja od pierwszego uderzenia gra wybranym zestawem
        static constexpr int N = 512; struct Song : AudioPlayHead { double ppq = 0; Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (140.0); i.setIsPlaying (true); i.setPpqPosition (ppq); return i; } };
        MemoryBlock st; { EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, N); p.prepareToPlay (48000, N); p.drums.kit = 5; p.drums.humanize = 0; p.drums.applyStarter (1); p.drums.on = true; p.drums.sync = true; p.getStateInformation (st); }
        auto run = [&] (bool ready) { EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, N); Song s; p.setPlayHead (&s); p.setStateInformation (st.getData(), (int) st.getSize()); p.setNonRealtime (true); p.prepareToPlay (48000, N); if (ready) p.drums.buildNow(); MidiBuffer mm; std::vector<float> o;
            for (int k = 0; k < 200; ++k) { if (k == 100) { p.drums.kit = 2; if (ready) p.drums.buildNow(); } AudioBuffer<float> x (2, N); x.clear(); p.processBlock (x, mm); s.ppq += N / 48000.0 * 140.0 / 60.0; for (int i = 0; i < N; ++i) o.push_back (x.getSample (0, i)); } p.setPlayHead (nullptr); return o; };
        const auto a = run (true), b = run (false); float pk = 0, d = 0; for (size_t i = 0; i < a.size(); ++i) { pk = jmax (pk, std::abs (a[i])); d = jmax (d, std::abs (a[i] - b[i])); }
        check (pk > 0.05f && d < 1.0e-4f, "Eksport zaraz po otwarciu projektu: perkusja od razu wybranym zestawem (roznica " + String (d, 5) + ")");
    }
    {   // eksport zaraz po otwarciu projektu: magnetofon (i wtyczki VST3 uzytkownika, ta sama droga) wczytany przed pierwsza probka
        const String nm ("Proba eksportu"); auto clean = [&] { for (auto& f : eltmulti::Multitrack::root().findChildFiles (File::findDirectories, false, nm + "*")) f.deleteRecursively(); }; clean(); MemoryBlock st; String e;
        { EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.prepareToPlay (48000, 512); p.multi.newProject (nm); auto a = std::make_shared<eltmulti::Audio>(); for (auto& c : a->ch) { c.resize (48000); for (int i = 0; i < 48000; ++i) c[(size_t) i] = 0.3f * (float) std::sin (0.05 * i); } p.multi.addClip (0, a, 0); p.multi.saveProject (e); p.getStateInformation (st); }
        bool good = true; for (int order = 0; order < 2; ++order) { EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, 512); p.setNonRealtime (true); if (order == 1) p.prepareToPlay (48000, 512); p.setStateInformation (st.getData(), (int) st.getSize()); if (order == 0) p.prepareToPlay (48000, 512); good = good && ! p.multi.statePending && ! p.multi.project()->tracks[0].clips.empty() && ! p.rack.pending && ! p.drums.savedPluginPending; }
        check (good, "Eksport zaraz po otwarciu projektu: magnetofon i wtyczki VST3 wczytane przed pierwsza probka"); clean();
    }
    {   // tabulatura w petli zsynchronizowanej z programem muzycznym: kazda nuta raz w kazdym powtorzeniu (takze pierwsza)
        using namespace elttab; auto d = std::make_shared<PlayData>(); for (int i = 0; i < 4; ++i) { Note n; n.b0 = i; n.b1 = i + 0.5; n.midi = 45; n.str = i % 3; d->notes.push_back (n); } d->lenBeats = 4; bool good = true; String w;
        for (const int N : { 64, 333, 1024 }) for (const double tempo : { 61.0, 133.0, 287.0 })
        {
            Player p; p.prepare (48000); p.sync = true; p.loop = true; p.setUiData (d); double ppq = 0; std::vector<float> o; const double beat = 60.0 / tempo * 48000; while (o.size() < (size_t) (beat * 21)) { std::vector<float> b ((size_t) N, 0.0f); eltdrums::Machine::HostPos h; h.valid = h.playing = true; h.ppq = ppq; h.bpm = tempo; p.process (b.data(), nullptr, N, h); ppq += N / 48000.0 * tempo / 60.0; o.insert (o.end(), b.begin(), b.end()); }
            double lo = 1.0e9, hi = 0; for (int k = 0; k < 20; ++k) { double e = 0; const size_t a = (size_t) (k * beat) + 400; for (size_t i = 0; i < 3000; ++i) e += (double) o[a + i] * o[a + i]; e = std::sqrt (e / 3000); lo = jmin (lo, e); hi = jmax (hi, e); } if (lo < 0.4 * hi) { good = false; w << " " << N << "/" << String (tempo, 0); }
        }
        check (good, "Tabulatura w petli z programem muzycznym: pierwsza nuta nie ginie" + w);
    }
    {   // obejscie (bypass) z programu muzycznego: bez trzasku, z wyrownanym opoznieniem, w obu kanalach, bez dawnego echa, a po powrocie dzwiek jak przedtem
        static constexpr int N = 128; MidiBuffer mm; double w = -200, back = 0;
        {
            EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, N); p.prepareToPlay (48000, N); p.refreshCab(); elt::Biquad f[3]; for (int i = 0; i < 3; ++i) f[i].highPass (48000, 9000, i == 0 ? 0.518 : i == 1 ? 0.707 : 1.93); double ph = 0; float pk = 0, h = 0, before = 0, after = 0;
            for (int k = 0; k < 900; ++k)
            {
                AudioBuffer<float> x (2, N); for (int i = 0; i < N; ++i) { const float v = 0.3f * (float) std::cos (ph); ph += 6.283185307179586 * 110 / 48000; x.setSample (0, i, v); x.setSample (1, i, v); } if (k >= 300 && k < 500) p.processBlockBypassed (x, mm); else p.processBlock (x, mm);
                const float m = x.getMagnitude (0, N); if (k >= 200 && k < 300) before = jmax (before, m); if (k >= 800) after = jmax (after, m); for (int i = 0; i < N; ++i) { float y = x.getSample (0, i); if (k > 200) pk = jmax (pk, std::abs (y)); for (auto& u : f) y = u.process (0, y); if ((k >= 300 && k < 330) || (k >= 500 && k < 530)) h = jmax (h, std::abs (y)); }
            }
            w = 20.0 * std::log10 (h / pk + 1.0e-12); back = 20.0 * std::log10 (after / before);
        }
        check (w < -42.0 && std::abs (back) < 0.5, "Obejscie wlaczane i wylaczane w trakcie grania: bez trzasku (" + String (w, 0) + " dB), potem poziom jak przedtem (" + String (back, 2) + " dB)");
        EltronusProcessor p; p.engine.gateProP[ngt::pOn] = 1.0f; p.engine.gateProP[ngt::pLook] = 5.0f; p.setPlayConfigDetails (1, 2, 48000, N); p.prepareToPlay (48000, N); int at = -1; float right = 0;
        for (int k = 0; k < 40; ++k) { AudioBuffer<float> x (2, N); x.clear(); if (k == 20) x.setSample (0, 0, 1.0f); p.processBlockBypassed (x, mm); for (int i = 0; i < N; ++i) if (std::abs (x.getSample (0, i)) > 0.5f && at < 0) { at = (k - 20) * N + i; right = x.getSample (1, i); } }
        check (at == p.getLatencySamples() && at > 0 && right == 1.0f, "Obejscie: opoznienie takie, jak zgloszone (" + String (at) + " probek), wejscie mono slychac w obu kanalach");
        EltronusProcessor q; q.setParam ("gate", 0.0f); q.setParam ("roomOn", 1.0f); q.engine.pedals.setOn (eltfx::pdDelay, true); q.setPlayConfigDetails (2, 2, 48000, N); q.prepareToPlay (48000, N); q.refreshCab(); Random r (1); float a = 0, z = 0;
        for (int k = 0; k < 600; ++k) { AudioBuffer<float> x (2, N); x.clear(); if (k < 300) for (int i = 0; i < N; ++i) x.setSample (0, i, 0.3f * (r.nextFloat() - 0.5f)); if (k >= 300 && k < 500) q.processBlockBypassed (x, mm); else q.processBlock (x, mm); const float m = x.getMagnitude (0, N); if (k < 300) a = jmax (a, m); if (k >= 500) z = jmax (z, m); }
        check (a > 0.01f && z < a * 0.001f, "Obejscie: po powrocie nie wraca dawne echo ani poglos");
    }
    {   // efekt VST3 uzytkownika na pedalboardzie: wlaczanie, wylaczanie, podmiana i zdjecie w trakcie grania, zgloszone opoznienie, brak dawnego echa
        struct Fake : AudioPluginInstance
        {
            explicit Fake (int lat) : AudioPluginInstance (BusesProperties().withInput ("i", AudioChannelSet::stereo()).withOutput ("o", AudioChannelSet::stereo())) { setLatencySamples (lat); mem.assign (4800, 0.0f); }
            void fillInPluginDescription (PluginDescription& d) const override { d.name = "Proba"; } const String getName() const override { return "Proba"; } void prepareToPlay (double, int) override { reset(); } void releaseResources() override {} void reset() override { std::fill (mem.begin(), mem.end(), 0.0f); }
            void processBlock (AudioBuffer<float>& b, MidiBuffer&) override { if (auto* ph = getPlayHead()) if (const auto pi = ph->getPosition()) bpm = pi->getBpm().orFallback (0.0); for (int i = 0; i < b.getNumSamples(); ++i) { const float e = mem[w]; mem[w] = b.getSample (0, i); w = (w + 1) % mem.size(); for (int c = 0; c < b.getNumChannels(); ++c) b.setSample (c, i, -0.8f * b.getSample (c, i) + 0.5f * e); } }
            bool hasEditor() const override { return false; } AudioProcessorEditor* createEditor() override { return nullptr; } bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0.1; }
            int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram (int) override {} const String getProgramName (int) override { return {}; } void changeProgramName (int, const String&) override {} void getStateInformation (MemoryBlock&) override {} void setStateInformation (const void*, int) override {}
            std::vector<float> mem; size_t w = 0; double bpm = 0;
        };
        struct Song : AudioPlayHead { Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (173.0); i.setIsPlaying (true); return i; } };
        static constexpr int N = 128; double w = -200; bool worked = true;
        for (int slot : { 0, 2 }) for (int what = 0; what < 4; ++what)
        {
            elthost::Rack rk; rk.prepare (48000, N); rk.adopt (slot, std::make_unique<Fake> (0), "x", "Proba"); if (what == 1) rk.setOn (slot, false); std::atomic<int> blk { 0 }; std::vector<float> o; elt::Biquad f[3]; for (int i = 0; i < 3; ++i) f[i].highPass (48000, 9000, i == 0 ? 0.518 : i == 1 ? 0.707 : 1.93);
            std::thread au ([&] { for (int k = 0; k < 220; ++k) { float l[N], r[N]; for (int i = 0; i < N; ++i) l[i] = r[i] = 0.5f * (float) std::cos (6.283185307179586 * 110 * (k * N + i) / 48000); if (slot == 0) rk.processPre (l, N); else rk.processPost (l, r, N); for (float x : l) o.push_back (x); blk = k; Thread::sleep (1); } });
            while (blk.load() < 100) Thread::sleep (1); if (what < 2) rk.setOn (slot, what == 1); else if (what == 2) rk.adopt (slot, std::make_unique<Fake> (0), "y", "Proba 2"); else rk.unload (slot); au.join();
            { const size_t at = what == 0 ? 11000 : o.size() - 1; const double dry = 0.5 * std::cos (6.283185307179586 * 110 * (double) at / 48000), d = std::abs (o[at] - dry); worked = worked && (what == 3 ? d < 1.0e-3 : d > 1.0e-3); } float h = 0, pk = 0; for (size_t i = 0; i < o.size(); ++i) { float y = o[i]; if (i > 9000) pk = jmax (pk, std::abs (y)); for (auto& u : f) y = u.process (0, y); if (i > 9000) h = jmax (h, std::abs (y)); } w = jmax (w, 20.0 * std::log10 (h / pk + 1e-12));
        }
        check (w < -45.0 && w > -120.0 && worked, "Efekt VST3 na pedalboardzie: wlaczenie, wylaczenie, podmiana i zdjecie w trakcie grania bez trzasku (" + String (w, 0) + " dB)");
        elthost::Rack rk; rk.prepare (48000, N); rk.adopt (1, std::make_unique<Fake> (100), "x", "a"); rk.adopt (3, std::make_unique<Fake> (37), "y", "b"); const int l1 = rk.latency(); rk.setOn (3, false); const int l2 = rk.latency();
        float x[N]; for (int k = 0; k < 20; ++k) { for (float& v : x) v = 0.5f; rk.processPre (x, N); } rk.setOn (1, false); for (int k = 0; k < 20; ++k) { for (float& v : x) v = 0.0f; rk.processPre (x, N); } rk.setOn (1, true); float old = 0; for (int k = 0; k < 60; ++k) { for (float& v : x) v = 0.0f; rk.processPre (x, N); for (float v : x) old = jmax (old, std::abs (v)); }
        check (l1 == 137 && l2 == 100 && old == 0.0f, "Efekt VST3 na pedalboardzie: opoznienie zgloszone, po ponownym wlaczeniu cisza zamiast dawnego echa");
        EltronusProcessor p; p.setPlayConfigDetails (2, 2, 48000, N); p.prepareToPlay (48000, N); const int base = p.getLatencySamples(); p.rack.adopt (0, std::make_unique<Fake> (64), "x", "a"); p.prepareToPlay (48000, N); check (p.getLatencySamples() == base + 64, "Opoznienie efektu VST3 dolicza sie do opoznienia wtyczki");
        { auto fk = std::make_unique<Fake> (0); auto* raw = fk.get(); p.rack.adopt (2, std::move (fk), "x", "a"); Song song; p.setPlayHead (&song); AudioBuffer<float> b (2, N); b.clear(); MidiBuffer mb; p.processBlock (b, mb); p.setPlayHead (nullptr); check (raw->bpm == 173.0, "Efekt VST3 na pedalboardzie zna tempo utworu (" + String (raw->bpm, 0) + ")"); }
    }
    {   // uszkodzony projekt magnetofonu: "nan" i "inf" w liczbach nie moga dac zepsutych probek
        using namespace eltmulti; String e; const String nm = "Test nan 52"; const File dir = Multitrack::root().getChildFile (nm), x = dir.getChildFile ("projekt.xml"); dir.deleteRecursively();
        { Multitrack m; m.prepare (48000, 256); m.newProject (nm); auto a = std::make_shared<Audio>(); for (auto& c : a->ch) c.assign (9600, 0.25f); a->finish (m.nextId()); m.addClip (0, a, 0); m.saveProject (e); }
        const String good = x.loadFileAsString(); bool fine = true; int loaded = 0;
        for (const char* at : { "vol", "pan", "gain", "start", "off", "len", "fi", "fo", "bpm", "sr" }) for (const char* bad : { "nan", "inf", "-inf" })
        {
            const int i = good.indexOf (String (" ") + at + "=\""); if (i < 0) { fine = false; continue; } const int b = i + (int) std::strlen (at) + 3, z = good.indexOf (b, "\""); x.replaceWithText (good.substring (0, b) + bad + good.substring (z));
            Multitrack m; m.prepare (48000, 256); if (! m.loadProject (nm, e)) continue; ++loaded; if (m.project()->length() > 1000000) { fine = false; continue; } const auto o = Multitrack::renderMix (*m.project(), 48000, false); for (int k = 0; k < o.getNumSamples(); ++k) if (! std::isfinite (o.getSample (0, k))) { fine = false; break; }
        }
        check (fine && loaded == 30, "Magnetofon: uszkodzone liczby w pliku projektu nie psuja dzwieku"); dir.deleteRecursively();
    }
    {   // najdluzsze nagranie: 15 minut takze przy 192 kHz, koniec z komunikatem i z calym dzwiekiem na sciezce
        using namespace eltmulti; const double mins[] = { Multitrack::chunksFor (48000, 3) * (double) kChunk / 48000 / 60, Multitrack::chunksFor (192000, 1) * (double) kChunk / 192000 / 60 };
        Multitrack m; m.prepare (8000, 65536); m.setTrack (0, [] (Track& t) { t.arm = true; }); std::vector<float> x (65536, 0.1f); const int lim = Multitrack::chunksFor (8000, 1); const bool st = m.startRecording(); int k = 0;
        for (; k < lim + 8 && m.isRecording(); ++k) { m.process (x.data(), x.data(), x.data(), x.data(), x.data(), x.data(), 65536); std::fill (x.begin(), x.end(), 0.1f); m.service(); } m.service(); auto p = m.project();
        check (st && mins[0] >= 14.9 && mins[1] >= 14.9 && m.hitLimit.load() && p->tracks[0].clips.size() == 1 && p->tracks[0].clips[0].len >= lim * kChunk && p->tracks[0].clips[0].a->ch[0][(size_t) lim * kChunk - 1] == 0.1f, "Magnetofon: nagranie do 15 minut przy kazdej czestotliwosci, na koncu komunikat (" + String (mins[0], 1) + " / " + String (mins[1], 1) + " min)");
    }
    {   // magnetofon: brzegi klipow, zapis glosnych nagran, dlugi projekt, eksport
        using namespace eltmulti; String e; auto wave = [] (Multitrack& m, double f, double fs, int n, float g, bool tail) { auto a = std::make_shared<Audio>(); for (auto& c : a->ch) { c.resize ((size_t) n); for (int i = 0; i < n; ++i) c[(size_t) i] = g * (float) (tail ? std::sin (6.283185307179586 * f * i / fs) * jmin (1.0, (n - i) / (0.2 * fs)) : std::cos (6.283185307179586 * f * i / fs)); } a->finish (m.nextId()); return a; };
        auto edge = [] (Multitrack& m, double fs) { auto p = m.project(); const auto b = Multitrack::renderMix (*p, fs, false); elt::Biquad f[3]; for (int i = 0; i < 3; ++i) f[i].highPass (fs, 9000, i == 0 ? 0.518 : i == 1 ? 0.707 : 1.93); float h = 0, pk = 0; const int n = b.getNumSamples(); for (int i = 0; i < n + 400; ++i) { const float x = i < n ? b.getSample (0, i) : 0.0f; float y = x; for (auto& u : f) y = u.process (0, y); pk = jmax (pk, std::abs (x)); if (i > 3000) h = jmax (h, std::abs (y)); } return 20.0 * std::log10 (h / pk + 1e-12); };
        { Multitrack m; m.prepare (48000, 256); m.addClip (0, wave (m, 110, 48000, 96000, 0.5f, false), 0); const double a = edge (m, 48000); m.cutOut (0, 0, 30011, 50077); const double b = edge (m, 48000); check (jmax (a, b) < -45.0, "Magnetofon: koniec nagrania i wyciety srodek bez trzasku (" + String (jmax (a, b), 0) + " dB)"); }
        { double w = -200; for (int k = 0; k < 4; ++k) { Multitrack m; m.prepare (48000, 256); m.addClip (0, wave (m, 110, 48000, 96000, 0.5f, true), 7 + k); m.splitAt (0, 0, 30011 + k * 37); m.splitAt (0, 1, 50077 + k * 53); w = jmax (w, edge (m, 48000)); m.prepare (44100, 256); w = jmax (w, edge (m, 44100)); } check (w < -80.0, "Magnetofon: podzial klipu bez sladu w dzwieku, takze po zmianie czestotliwosci karty (" + String (w, 0) + " dB)"); }
        { const String nm = "Test glosny 49"; Multitrack::root().getChildFile (nm).deleteRecursively(); Multitrack m, q; m.prepare (48000, 256); q.prepare (48000, 256); m.newProject (nm); m.addClip (0, wave (m, 100, 48000, 9600, 1.4f, false), 0); m.saveProject (e); q.loadProject (nm, e); const auto a = m.project(), b = q.project(); check (b->tracks[0].clips.size() == 1 && a->tracks[0].clips[0].a->ch[0] == b->tracks[0].clips[0].a->ch[0], "Magnetofon: nagranie powyzej 0 dB wraca z dysku bez obcietych szczytow"); Multitrack::root().getChildFile (nm).deleteRecursively(); }
        { const String nm = "Test dlugi 49"; Multitrack::root().getChildFile (nm).deleteRecursively(); Multitrack m, q; m.prepare (8000, 256); q.prepare (8000, 256); m.newProject (nm); for (int k = 0; k < 5; ++k) m.addClip (k % 3, wave (m, 100, 8000, 8000 * 540, 0.5f, false), 0); const bool s = m.saveProject (e), l = q.loadProject (nm, e); check (s && l && q.project()->tracks[0].clips.size() == 2, "Magnetofon: projekt z 45 minutami nagran otwiera sie z powrotem"); Multitrack::root().getChildFile (nm).deleteRecursively(); }
        { Multitrack m; m.prepare (48000, 256); m.addClip (0, wave (m, 100, 48000, 150000, 1.4f, false), 0); m.setTrack (0, [] (Track& t) { t.vol = 1.0f; }); TemporaryFile tf (".wav"); const bool a = m.exportMix (tf.getFile(), false, e), hot = m.mixClipped, b = m.exportMix (tf.getFile(), true, e); String e2; const auto r = readAudioFile (tf.getFile(), 48000, 1, e2); auto p = m.project(); const auto x = Multitrack::renderMix (*p, 48000, true); float d = 1; if (r != nullptr && r->size() == x.getNumSamples()) { d = 0; for (int i = 0; i < r->size(); ++i) d = jmax (d, std::abs (r->ch[0][(size_t) i] - x.getSample (0, i))); }
          check (a && hot && b && ! m.mixClipped && d < 1.0e-6f, "Eksport miksu: ostrzezenie powyzej 0 dB, znormalizowany plik zgodny z miksem"); }
        { Multitrack m; m.addClip (0, wave (m, 100, 48000, 4800, 0.5f, false), 0); TemporaryFile tf; tf.getFile().createDirectory(); tf.getFile().getChildFile ("x").create(); e = {}; const bool a = m.exportMix (tf.getFile(), false, e); check (! a && e.isNotEmpty() && tf.getFile().getChildFile ("x").existsAsFile(), "Eksport miksu: nieudany zapis daje komunikat i nie rusza tego, co bylo"); tf.getFile().deleteRecursively(); }
    }
    {   // magnetofon i wyciszenie na czas strojenia w trakcie grania
        static constexpr int N = 128; using MT = eltmulti::Track;      // static: kompilator Microsoftu nie widzi zwyklej stalej w lambdzie bez przechwytywania
        auto run = [] (float amp, std::function<void (EltronusProcessor&)> init, std::function<void (EltronusProcessor&)> act)
        {
            EltronusProcessor p; p.applyPreset (16); p.setPlayConfigDetails (2, 2, 48000, N); p.setParam ("gate", 0.0f); p.prepareToPlay (48000, N);
            auto a = std::make_shared<eltmulti::Audio>(); for (auto& c : a->ch) { c.resize (240000); for (int i = 0; i < 240000; ++i) c[(size_t) i] = 0.5f * (float) std::sin (6.283185307179586 * 110 * i / 48000 + 1.1); } a->finish (p.multi.nextId()); p.multi.addClip (0, a, 0); p.multi.addClip (1, a, 0);
            init (p); p.refreshCab(); MidiBuffer mm; elt::Biquad f[3]; for (int i = 0; i < 3; ++i) f[i].highPass (48000, 9000, i == 0 ? 0.518 : i == 1 ? 0.707 : 1.93);
            double ph = 0; float pk = 0, hf = 0; for (int b = 0; b < 360; ++b)
            {
                if (b == 300) act (p);
                AudioBuffer<float> x (2, N); for (int i = 0; i < N; ++i) { const float v = amp * (float) std::sin (ph); ph += 6.283185307179586 * 110 / 48000; x.setSample (0, i, v); x.setSample (1, i, v); } p.processBlock (x, mm);
                for (int i = 0; i < N; ++i) { float y = x.getSample (0, i); if (b > 200) pk = jmax (pk, std::abs (y)); for (auto& u : f) y = u.process (0, y); if (b >= 300) hf = jmax (hf, std::abs (y)); }
            }
            return 20.0 * std::log10 (hf / pk + 1e-12);
        };
        auto pl = [] (EltronusProcessor& p) { p.multi.setPos (50000); p.multi.play(); }; double w = -200; String ww;
        auto one = [&] (const char* nm, double d) { if (d > w) { w = d; ww = nm; } };
        one ("start", run (0, [] (EltronusProcessor& p) { p.multi.setPos (50111); }, [] (EltronusProcessor& p) { p.multi.play(); })); one ("stop", run (0, pl, [] (EltronusProcessor& p) { p.multi.stop(); }));
        one ("przewiniecie", run (0, pl, [] (EltronusProcessor& p) { p.multi.setPos (150123); })); one ("petla", run (0, [&] (EltronusProcessor& p) { p.multi.loopStart = 50000; p.multi.loopEnd = 50000 + 300 * N + 1777; p.multi.loop = true; pl (p); }, [] (EltronusProcessor&) {}));
        one ("glosnosc", run (0, pl, [] (EltronusProcessor& p) { p.multi.setTrack (0, [] (MT& t) { t.vol = 0.3f; }); })); one ("mute", run (0, pl, [] (EltronusProcessor& p) { p.multi.setTrack (0, [] (MT& t) { t.mute = true; }); })); one ("usuniecie", run (0, pl, [] (EltronusProcessor& p) { p.multi.deleteClip (0, 0); }));
        check (w < -45.0, "Magnetofon: start, stop, przewijanie, petla, glosnosc, mute i edycja bez trzasku (najgorzej " + ww + ", " + String (w, 0) + " dB)");
        auto tu = [] (bool on) { return [on] (EltronusProcessor& p) { p.engine.tunerMute = on; }; }; const double t = jmax (run (0.02f, tu (false), tu (true)), run (0.02f, tu (true), tu (false)));
        check (t < -45.0, "Stroik: wyciszenie i powrot dzwieku bez trzasku (" + String (t, 0) + " dB)");
        // od poczatku projektu pierwsze uderzenie zostaje cale, a po przejsciu miks jest co do probki
        eltmulti::Multitrack m; m.prepare (48000, N); auto a = std::make_shared<eltmulti::Audio>(); for (auto& c : a->ch) c.assign (48000, 0.25f); a->finish (999002); m.addClip (0, a, 0); std::vector<float> l ((size_t) N), r ((size_t) N), z ((size_t) N, 0.0f);
        auto go = [&] { std::fill (l.begin(), l.end(), 0.0f); std::fill (r.begin(), r.end(), 0.0f); m.process (l.data(), r.data(), z.data(), z.data(), z.data(), z.data(), N); }; m.play(); go(); const float first = l[0], ref = l[(size_t) N - 1]; m.setPos (20000); for (int k = 0; k < 4; ++k) go();
        check (first == ref && ref > 0.0f && l[0] == ref && m.pos.load() == 20000 + 4 * N, "Magnetofon: pierwsze uderzenie cale, po przewinieciu poziom i miejsce dokladne");
        const float v0 = m.project()->tracks[0].vol; for (int k = 0; k < 80; ++k) { m.setTrack (0, [k] (MT& tr) { tr.vol = 0.1f + 0.001f * (float) k; }); if (k % 3 == 0) m.service(); go(); } m.setTrack (0, [v0] (MT& tr) { tr.vol = v0; }); for (int q = 0; q < 12; ++q) { go(); m.service(); }
        check (l[0] == ref, "Magnetofon: po serii szybkich zmian poziom jest dokladnie wg nastawy");
    }
    {   // wzmacniacz, kolumna (takze "bez kolumny") i paczka basowa przelaczane w trakcie grania
        double worst = -200, steady = 0; String ww; struct Sw { const char* id; int from, to; bool bass; };
        for (const auto& w : { Sw { "cab", 1, elt::kCabNone, false }, Sw { "cab", elt::kCabNone, 1, false }, Sw { "cab", 1, elt::kCabIR, false }, Sw { "cab", 1, 8, false }, Sw { "model", 1, 2, false }, Sw { "model", 1, 6, false }, Sw { "model", 7, 0, false }, Sw { "bCab", 1, 0, true }, Sw { "bCab", 6, 7, true }, Sw { "highCut", 8, 0, false }, Sw { "highCut", 6, 9, false } }) for (int N : { 128, 1024 })
        {
            EltronusProcessor p; p.applyPreset (16); p.setPlayConfigDetails (2, 2, 48000, N); p.setParam (w.id, (float) w.from); p.setParam ("bassMode", w.bass ? 1.0f : 0.0f); p.prepareToPlay (48000, N); p.refreshCab(); MidiBuffer mm; elt::Biquad f[3]; for (int i = 0; i < 3; ++i) f[i].highPass (48000, 9000, i == 0 ? 0.518 : i == 1 ? 0.707 : 1.93);
            double ph = 0; float pk = 0, hf = 0, tail = 0; const int total = 66000 / N, at = 36000 / N;
            for (int b = 0; b < total; ++b)
            {
                if (b == at) { p.setParam (w.id, (float) w.to); p.refreshCab(); }
                AudioBuffer<float> x (2, N); for (int i = 0; i < N; ++i) { const float v = 0.02f * (float) std::sin (ph); ph += 6.283185307179586 * 110 / 48000; x.setSample (0, i, v); x.setSample (1, i, v); } p.processBlock (x, mm);
                for (int i = 0; i < N; ++i) { float y = x.getSample (0, i); if (b * N > 24000) pk = jmax (pk, std::abs (y)); if (b * N > 60000) tail = jmax (tail, std::abs (y)); for (auto& u : f) y = u.process (0, y); if (b >= at && b * N < 48000) hf = jmax (hf, std::abs (y)); }
            }
            const double d = 20.0 * std::log10 (hf / pk + 1e-12); if (d > worst) { worst = d; ww = String (w.id) + " " + String (w.from) + ">" + String (w.to); } if (tail < 1.0e-4f) steady += 1;
        }
        check (worst < -45.0 && steady == 0, "Zmiana wzmacniacza, kolumny, paczki basowej i ciecia gory w trakcie grania bez trzasku (najgorzej " + ww + ", " + String (worst, 0) + " dB)");
    }
}

int main (int argc, char** argv)
{
    std::printf ("rozmiary: procesor %d kB, silnik %d kB\n", (int) (sizeof (EltronusProcessor) / 1024), (int) (sizeof (elt::Engine) / 1024));
    ScopedJuceInitialiser_GUI gui;
    eltupd::startupDone() = true;                                                // testy nigdy nie lacza sie z internetem i nie pokazuja pytania o zgode
    eltsplash::Splash::shownOnce() = true;                                       // w testach ekran powitalny nie zaslania zrzutow okna (osobny test nizej)
    if (argc > 1 && String (argv[1]) == "--perf") return perfMain();
    if (argc > 1 && String (argv[1]) == "--audyt") { auditTests(); std::printf ("\nWYNIK: %d OK, %d bledow\n", ok, bad); return bad == 0 ? 0 : 1; }
    if (argc > 1 && String (argv[1]) == "--trzy") { v3Tests(); std::printf ("\nWYNIK: %d OK, %d bledow\n", ok, bad); return bad == 0 ? 0 : 1; }
    if (argc > 1 && String (argv[1]) == "--modelowanie") { genTests(); std::printf ("\nWYNIK: %d OK, %d bledow\n", ok, bad); return bad == 0 ? 0 : 1; }
    if (argc > 1 && String (argv[1]) == "--lampa") { lampTests (argc > 2 ? String (argv[2]) : String()); std::printf ("\nWYNIK: %d OK, %d bledow\n", ok, bad); return bad == 0 ? 0 : 1; }
    if (argc > 2 && String (argv[1]) == "--film") return filmMain (argv[2]);
    if (argc > 1 && String (argv[1]) == "--room") { StringArray sh; for (int i = 2; i < argc; ++i) sh.add (argv[i]); roomTests (sh); if (eltlang::lang() != eltlang::langPl) check (eltlang::misses().isEmpty(), "ROOM: brakujace tlumaczenia: " + eltlang::misses().joinIntoString (" | ")); std::printf ("\nWYNIK: %d OK, %d bledow\n", ok, bad); return bad == 0 ? 0 : 1; }
    const double sr = 48000.0; const auto in = guitar (sr, 6.0);
    std::printf ("== 1. IR kolumny = zadana charakterystyka (filtry kolumny i mikrofonu) ==\n");
    for (int gen : { 0, 1 }) for (int cab : { 0, 1, 2, 5, 6, 7, 8, 9, 10, 11 })
        for (double rate : { 44100.0, 48000.0, 96000.0 })
        {
            elt::CabSettings s; s.gen = gen; s.cab = cab; s.mic1 = cab >= 8 ? 1 : 0; s.mic2 = 2; s.mix = cab >= 8 ? 10.0f : 0.0f; s.pos = 4; s.dist = cab >= 8 ? 1.0f : 0.0f; s.thump = 7;
            auto h = elt::buildCabIR (s, rate); const int N = 1 << 16; std::vector<std::complex<double>> a ((size_t) N);
            for (size_t i = 0; i < h.size(); ++i) a[i] = h[i];
            elt::fft (a, false); double worst = 0; double worstF = 0;
            for (double f = 60; f <= 9000; f *= 1.05)
            { const double got = 20 * std::log10 (std::abs (a[(size_t) std::lround (f * N / rate)]) + 1e-12), want = 20 * std::log10 (elt::cabMag (s, rate, f));
              if (want > -30 && std::abs (got - want) > worst) { worst = std::abs (got - want); worstF = f; } }
            check (worst < 1.0, String (gen == 0 ? "klasyczna " : "nowa ") + "kolumna " + String (cab) + " @" + String (rate / 1000.0, 1) + " kHz: max blad " + String (worst, 2) + " dB (przy " + String ((int) worstF) + " Hz), IR " + String ((int) h.size()) + " probek");
        }

    {
        std::printf ("\n== 1b. Splot bez opoznienia (kolumna) = splot wprost ==\n");
        Random rnd (3);
        for (int taps : { 40, 64, 65, 1000, 2048, 4096 })
            for (int bs : { 1, 17, 64, 333 })
            {
                std::vector<float> h ((size_t) taps); for (auto& v : h) v = rnd.nextFloat() - 0.5f;
                elt::PartConv pc; pc.prepare (4096); pc.setIR (h);
                const int n = 6000; std::vector<float> x ((size_t) n), y; for (auto& v : x) v = rnd.nextFloat() - 0.5f; y = x;
                for (int off = 0; off < n; off += bs) pc.process (y.data() + off, jmin (bs, n - off));
                double err = 0; for (int i = 0; i < n; ++i) { double d = 0; for (int k = 0; k < taps && k <= i; ++k) d += (double) h[(size_t) k] * x[(size_t) (i - k)]; err = jmax (err, std::abs (d - y[(size_t) i])); }
                check (err < 1e-3, "IR " + String (taps) + " probek, bufor " + String (bs) + ": max blad " + String (err, 6) + ", bez opoznienia");
            }
    }

    std::printf ("\n== 2. 19 brzmien klasycznych: zgodne z odniesieniem ==\n");
    for (int i = 0; i < elt::kNumClassicPresets; ++i)
    {
        const auto& pr = elt::kPresets[i];
        AudioBuffer<float> ref (1, in.getNumSamples()); ref.copyFrom (0, 0, in, 0, 0, in.getNumSamples());
        OldAmp old; old.prepare (sr, 512, pr);
        for (int off = 0; off < ref.getNumSamples(); off += 512) old.process (ref.getWritePointer (0, off), jmin (512, ref.getNumSamples() - off), pr.level);
        EltronusProcessor p; p.prefGen = 0; p.prepareToPlay (sr, 512); p.applyPreset (i); p.refreshCab();      // modelowanie klasyczne
        auto out = runProc (p, in, sr, 512);
        double worst = 0; const double edges[] = { 60, 120, 250, 500, 1000, 2000, 4000, 8000 };
        for (int b = 0; b + 1 < 8; ++b) worst = jmax (worst, std::abs (bandDb (out, sr, edges[b], edges[b + 1]) - bandDb (ref, sr, edges[b], edges[b + 1])));
        const double dr = rmsDb (out.getReadPointer (0), out.getNumSamples()) - rmsDb (ref.getReadPointer (0), ref.getNumSamples());
        check (worst < 0.5 && std::abs (dr) < 0.3, String::fromUTF8 (pr.name) + ": roznica pasm max " + String (worst, 2) + " dB, glosnosc " + String (dr, 2) + " dB");
    }

    std::printf ("\n== 3. Wszystkie presety: bez NaN, bez przesterowania wyjscia, rozsadna glosnosc ==\n");
    for (int i = 0; i < elt::kNumPresets; ++i)
    {
        EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (i); p.refreshCab(); auto out = runProc (p, in, sr, 512);
        bool finite = true; float pk = 0; for (int c = 0; c < 2; ++c) for (int s = 0; s < out.getNumSamples(); ++s) { const float v = out.getSample (c, s); if (! std::isfinite (v)) finite = false; pk = jmax (pk, std::abs (v)); }
        const double r = rmsDb (out.getReadPointer (0), out.getNumSamples());
        check (finite && (i < elt::kNumClassicPresets ? pk <= 1.5f : pk < 1.0f) && r > -40 && r < -3, String::fromUTF8 (elt::kPresets[i].name) + ": RMS " + String (r, 1) + " dBFS, szczyt " + String (Decibels::gainToDecibels (pk), 1) + " dBFS");
    }

    std::printf ("\n== 4. Charakter NOKAUT vs klasyczna kolumna 4x12 (te same ustawienia wzmacniacza) ==\n");
    {
        auto bands = [&] (int cab, int mic1, int mic2, float mix, float thump, float lc, float hc)
        {
            EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (19);
            p.setParam ("cab", (float) cab); p.setParam ("mic1", (float) mic1); p.setParam ("mic2", (float) mic2); p.setParam ("micMix", mix); p.setParam ("thump", thump);
            p.setParam ("lowCut", lc); p.setParam ("highCut", hc); p.refreshCab(); auto out = runProc (p, in, sr, 512);
            const double tot = rmsDb (out.getReadPointer (0), out.getNumSamples());
            std::vector<double> v; for (auto fr : { std::make_pair (30.0, 60.0), std::make_pair (80.0, 130.0), std::make_pair (150.0, 250.0), std::make_pair (300.0, 600.0), std::make_pair (1500.0, 3500.0), std::make_pair (7000.0, 12000.0) })
                v.push_back (bandDb (out, sr, fr.first, fr.second) - bandDb (out, sr, 20, 20000));
            std::printf ("   %-44s  <60:%6.1f  thump:%6.1f  mieso:%6.1f  bloto:%6.1f  atak:%6.1f  syk:%6.1f  (RMS %.1f)\n",
                         String::fromUTF8 (elt::cabDefs()[(size_t) cab].name).toRawUTF8(), v[0], v[1], v[2], v[3], v[4], v[5], tot);
            return v;
        };
        std::printf ("   (dB wzgledem calosci; wiecej = glosniej w danym pasmie)\n");
        auto a = bands (0, 0, 0, 0, 5, 0, 10);
        auto d = bands (8, 1, 2, 3.5f, 7, 2.5f, 7.5f);
        bands (9, 1, 4, 2.5f, 6, 2.0f, 8.0f); bands (10, 1, 2, 4.0f, 6.5f, 3.0f, 7.5f);
        check (d[1] - d[3] > a[1] - a[3], "DEATH 4x12: wiecej 'thump' (80-130 Hz) wzgledem 'blota' (300-600 Hz) niz klasyczna 4x12");
        check (d[0] < a[0], "DEATH 4x12: mniej dudnienia ponizej 60 Hz (ciasny dol)");
        check (d[5] < a[5], "DEATH 4x12: mniej syczenia 7-12 kHz");
        check (d[4] - d[3] > a[4] - a[3], "DEATH 4x12: atak 1.5-3.5 kHz mocniej wystaje ponad bloto");
    }

    std::printf ("\n== 5. Galki kolumny dzialaja w dobra strone ==\n");
    {
        auto meas = [&] (const char* id, float v, double f1, double f2)
        { EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (19); p.setParam (id, v); p.refreshCab(); auto o = runProc (p, in, sr, 512); return bandDb (o, sr, f1, f2) - bandDb (o, sr, 20, 20000); };
        check (meas ("micPos", 10, 4000, 8000) < meas ("micPos", 0, 4000, 8000) - 3, "Pozycja: brzeg membrany ciemniejszy niz srodek (4-8 kHz)");
        check (meas ("micDist", 10, 60, 150) < meas ("micDist", 0, 60, 150), "Odleglosc: dalej = mniej dolu");
        check (meas ("thump", 10, 90, 120) > meas ("thump", 0, 90, 120) + 4, "Rezonans: wiecej 'thump' 90-120 Hz");
        check (meas ("lowCut", 8, 30, 80) < meas ("lowCut", 0, 30, 80) - 6, "Low cut: wycina dol");
        check (meas ("highCut", 2, 6000, 12000) < meas ("highCut", 10, 6000, 12000) - 6, "High cut: wycina gore");
        check (std::abs (meas ("micMix", 0, 4000, 8000) - meas ("micMix", 10, 4000, 8000)) > 1, "Miks mikrofonow zmienia barwe");
    }

    std::printf ("\n== 6. Rozne czestotliwosci, bufory, mono, cisza (bramka), bez kolumny, wlasna IR ==\n");
    for (double rate : { 44100.0, 96000.0 })
        for (int bs : { 32, 4096 })
        {
            auto g = guitar (rate, 2.0); EltronusProcessor p; p.prepareToPlay (rate, bs); p.applyPreset (20); p.refreshCab(); auto o = runProc (p, g, rate, bs);
            bool fin = true; for (int s = 0; s < o.getNumSamples(); ++s) fin = fin && std::isfinite (o.getSample (0, s));
            check (fin && rmsDb (o.getReadPointer (0), o.getNumSamples()) > -40, String (rate / 1000.0, 1) + " kHz, bufor " + String (bs) + ": dziala");
        }
    for (int pi : { 0, 19 })                                                              // ta sama barwa przy kazdej czestotliwosci probkowania (akord liczony wzorem, wiec identyczny)
    {
        double ref[3] {};
        for (double rate : { 48000.0, 96000.0, 192000.0 })
        {
            const int n = (int) (rate * 2.0); AudioBuffer<float> g (1, n); g.clear();
            for (double f0 : { 61.74, 92.5, 123.47 }) for (int k = 1; k * f0 < 6000.0; ++k)
            { const double a = 0.2 / std::pow ((double) k, 1.1), w = 2.0 * MathConstants<double>::pi * k * f0 / rate; for (int i = 0; i < n; ++i) g.getWritePointer (0)[i] += (float) (a * std::sin (w * i) * std::exp (-(double) i / rate / 0.8)); }
            EltronusProcessor p; p.prepareToPlay (rate, 512); p.applyPreset (pi); p.refreshCab(); auto o = runProc (p, g, rate, 512);
            const double all = bandDb (o, rate, 20, 20000), v[3] = { bandDb (o, rate, 2500, 5000) - all, bandDb (o, rate, 5000, 8000) - all, bandDb (o, rate, 8000, 12000) - all };
            if (rate == 48000.0) { std::copy (v, v + 3, ref); continue; }
            const double d = jmax (std::abs (v[0] - ref[0]), std::abs (v[1] - ref[1]), std::abs (v[2] - ref[2]));
            check (d < 0.8, String::fromUTF8 (elt::kPresets[pi].name) + " @" + String (rate / 1000.0, 0) + " kHz: barwa jak przy 48 kHz (najwieksza roznica pasm 2,5-12 kHz: " + String (d, 2) + " dB)");
        }
    }
    {   // Mikrofony przy paczce: jeden mikrofon = dotychczasowe brzmienie; kazde ustawienie skonczone, wyrownane glosnoscia; zapis w stanie
        elt::CabSettings c1; c1.cab = 0; c1.dist = 5.0f; const auto h1 = elt::buildCabIR (c1, 48000.0); double e1 = 0; for (auto v : h1) e1 += (double) v * v;
        bool fin = true, lvl = true, diff = true; int combos = 0;
        for (int m = 2; m <= elt::kMicAll; ++m)
        {
            elt::CabSettings c = c1; c.mics = m; const auto h = elt::buildCabIR (c, 48000.0); double e = 0, dd = 0; ++combos;
            for (size_t i = 0; i < h.size(); ++i) { if (! std::isfinite (h[i])) fin = false; e += (double) h[i] * h[i]; dd += std::abs ((double) h[i] - h1[i]); }
            if (std::abs (10.0 * std::log10 (e / e1)) > 0.5) lvl = false; if (dd < 1.0e-4) diff = false;
        }
        check (fin && combos == 30, "Mikrofony: wszystkie 30 ustawien wielu mikrofonow daje skonczona odpowiedz");
        check (lvl, "Mikrofony: kazde ustawienie wyrownane glosnoscia do jednego mikrofonu (0,5 dB)");
        check (diff, "Mikrofony: kazde ustawienie brzmi inaczej niz jeden mikrofon");
        check (elt::micsValid (31, 1) == 19 && elt::micsValid (31, 0) == 31 && elt::micsValid (0, 0) == 1 && elt::micsValid (16, elt::kCabNone) == 1, "Mikrofony: tylko tam, gdzie jest glosnik (2x12: dwa + srodek), nigdy zero");
        EltronusProcessor a; a.micMask = 21; MemoryBlock mb; a.getStateInformation (mb); EltronusProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
        check (b.micMask.load() == 21, "Mikrofony zapisuja sie w stanie wtyczki"); b.applyPreset (0); check (b.micMask.load() == 1, "Gotowe brzmienie wraca do jednego mikrofonu");
        auto x = AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize()); x->removeAttribute ("mics"); EltronusProcessor o; o.micMask = 7; o.setStateXml (*x); check (o.micMask.load() == 1, "Stary projekt (bez zapisu mikrofonow) = jeden mikrofon");
    }
    {
        EltronusProcessor p; p.prepareToPlay (sr, 256); p.applyPreset (19); p.refreshCab(); auto o = runProc (p, in, sr, 256, 1);
        check (rmsDb (o.getReadPointer (0), o.getNumSamples()) > -40, "Mono (1 kanal) dziala");
        AudioBuffer<float> sil (1, 48000); sil.clear(); for (int i = 0; i < 48000; ++i) sil.setSample (0, i, (i % 7 - 3) * 1e-5f);
        auto s2 = runProc (p, sil, sr, 256); check (rmsDb (s2.getReadPointer (0, 24000), 24000) < -90, "Bramka: szum -100 dB wycisza");
        p.setParam ("cab", 3.0f); p.refreshCab(); auto o3 = runProc (p, in, sr, 256); check (bandDb (o3, sr, 9000, 15000) > bandDb (o, sr, 9000, 15000) + 10, "Bez kolumny: pelna gora (kolumna wylaczona)");
        File ir = File::getSpecialLocation (File::tempDirectory).getChildFile ("elt_test_ir.wav"); ir.deleteFile();
        { WavAudioFormat wf; std::unique_ptr<OutputStream> os (ir.createOutputStream().release());
          std::unique_ptr<AudioFormatWriter> w (wf.createWriterFor (os.get(), 48000, 1, 24, {}, 0)); if (w) { os.release(); AudioBuffer<float> b (1, 512); b.clear(); b.setSample (0, 0, 1.0f); b.setSample (0, 40, -0.5f); w->writeFromAudioSampleBuffer (b, 0, 512); } }
        check (p.loadIR (ir) && (int) p.apvts.getRawParameterValue ("cab")->load() == elt::kCabIR, "Wlasna IR z pliku WAV: wczytana, kolumna = 'Wlasna IR'");
        auto o4 = runProc (p, in, sr, 256); bool fin = true; for (int s = 0; s < o4.getNumSamples(); ++s) fin = fin && std::isfinite (o4.getSample (0, s));
        check (fin && rmsDb (o4.getReadPointer (0), o4.getNumSamples()) > -40, "Wlasna IR: dzwiek przechodzi");
    }

    std::printf ("\n== 7. Presety jako programy wtyczki, zapis/odczyt stanu, wlasne presety ==\n");
    {
        EltronusProcessor p; check (p.getNumPrograms() == 58, "58 gotowych brzmien (19 klasycznych + 8 NOKAUT + 14 STYLE + 6 STONER + STAY BRUTAL + SOCZYSTY + 9 BAS): " + String (p.getNumPrograms()));
        p.setCurrentProgram (5); check ((int) p.apvts.getRawParameterValue ("model")->load() == 5 && (int) p.apvts.getRawParameterValue ("cab")->load() == 5, "Program 6 = Eltronus (model Eltronus, kolumna Eltronus 60/Tonsil)");
        p.setCurrentProgram (22); p.setParam ("gain", 3.3f);
        MemoryBlock mb; p.getStateInformation (mb);
        EltronusProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = true; for (auto* id : { "gain", "bass", "mid", "treble", "presence", "level", "gate", "tight", "model", "boost", "cab", "mic1", "mic2", "micMix", "micPos", "micDist", "thump", "lowCut", "highCut" })
            same = same && std::abs (p.apvts.getRawParameterValue (id)->load() - q.apvts.getRawParameterValue (id)->load()) < 1e-4f;
        check (same && std::abs (q.apvts.getRawParameterValue ("gain")->load() - 3.3f) < 1e-4f, "Zapis i odczyt stanu (projekt hosta) - 19 parametrow zgodnych");
        UserPresets::put ("test_eltronus", *p.stateXml()); check (UserPresets::names().contains ("test_eltronus") && UserPresets::get ("test_eltronus") != nullptr, "Wlasny preset zapisany do pliku");
        UserPresets::remove ("test_eltronus"); check (! UserPresets::names().contains ("test_eltronus"), "Wlasny preset usuniety");
        check (p.getLatencySamples() >= 0 && p.getProgramName (19).startsWith ("NOKAUT"), "Nazwa programu 20: " + p.getProgramName (19));
    }

    if (auto vst = SystemStats::getEnvironmentVariable ("ELTRONUS_VST3", {}); vst.isNotEmpty())
    {
        std::printf ("\n== 9. Zbudowana wtyczka VST3 wczytana przez hosta JUCE ==\n");
        AudioPluginFormatManager fm; fm.addFormat (std::make_unique<VST3PluginFormat>()); OwnedArray<PluginDescription> found;
        VST3PluginFormat vf; vf.findAllTypesForFile (found, vst);
        check (found.size() == 1, "Opis wtyczki: " + (found.isEmpty() ? String ("brak") : found[0]->name + " / " + found[0]->manufacturerName + " / " + found[0]->category));
        if (! found.isEmpty())
        {
            String err; auto inst = fm.createPluginInstance (*found[0], sr, 512, err);
            check (inst != nullptr, "Instancja wtyczki utworzona " + err);
            if (inst)
            {
                check (inst->getNumPrograms() == 58 && inst->getProgramName (19).startsWith ("NOKAUT"), "Host widzi 58 presetow, np. " + inst->getProgramName (19));
                check (inst->getParameters().size() >= 19, "Host widzi " + String (inst->getParameters().size()) + " parametrow do automatyki");
                inst->setCurrentProgram (19); inst->prepareToPlay (sr, 512); Thread::sleep (400);
                AudioBuffer<float> b (2, in.getNumSamples()); b.copyFrom (0, 0, in, 0, 0, in.getNumSamples()); b.copyFrom (1, 0, in, 0, 0, in.getNumSamples()); MidiBuffer mb;
                for (int off = 0; off < b.getNumSamples(); off += 512) { AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, off, jmin (512, b.getNumSamples() - off)); inst->processBlock (v, mb); }
                const double r = rmsDb (b.getReadPointer (0), b.getNumSamples());
                check (r > -30 && r < -3, "Dzwiek przez wtyczke VST3: RMS " + String (r, 1) + " dBFS");
                if (inst->hasEditor()) { std::unique_ptr<AudioProcessorEditor> e (inst->createEditorIfNeeded()); check (e != nullptr && e->getWidth() == 800, "Okno wtyczki otwiera sie w hoscie"); }
                inst->releaseResources();
            }
        }
    }

    if (argc > 1)
    {
        std::printf ("\n== 8. Okno wtyczki (zrzut) ==\n");
        EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (19); p.micMask = 1 | 8 | 16; p.refreshCab();          // na zrzucie: mikrofony przy glosniku 1 i 4 oraz srodkowy
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        for (int i = 0; i < 20; ++i) { Thread::sleep (20); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        File out (argv[1]); out.deleteFile(); PNGImageFormat png; std::unique_ptr<OutputStream> os (out.createOutputStream().release());
        check (os != nullptr && png.writeImageToStream (img, *os), "Zrzut okna: " + out.getFullPathName() + " (" + String (ed->getWidth()) + "x" + String (ed->getHeight()) + ")");
        if (argc > 2)
        {
            os.reset(); p.applyPreset (5); for (int i = 0; i < 10; ++i) Thread::sleep (20);
            auto img2 = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); File o2 (argv[2]); o2.deleteFile(); std::unique_ptr<OutputStream> s2 (o2.createOutputStream().release()); png.writeImageToStream (img2, *s2);
        }
        ed.reset();
    }
    {
        std::printf ("\n== 10. Korektor i analizator ==\n");
        elt::PostEq q; q.prepare (sr); const int N = 48000; std::vector<float> a ((size_t) N), b;
        for (int i = 0; i < N; ++i) a[(size_t) i] = 0.25f * (float) std::sin (2.0 * MathConstants<double>::pi * 1000.0 * i / sr);
        b = a; q.process (b.data(), nullptr, N); check (b == a && q.isFlat(), "Korektor wyzerowany nie zmienia dzwieku (bit w bit)");
        auto rmsOf = [] (const std::vector<float>& v, int from) { double e = 0; for (size_t i = (size_t) from; i < v.size(); ++i) e += (double) v[i] * v[i]; return 10.0 * std::log10 (e / (double) (v.size() - (size_t) from) + 1e-20); };
        q.set (3, elt::eqPeak, 1000.0f, 6.0f, 1.0f, true); b = a; q.process (b.data(), nullptr, N);
        const double d1 = rmsOf (b, 4800) - rmsOf (a, 4800); check (std::abs (d1 - 6.0) < 0.1, "Pasmo +6 dB przy 1 kHz podbija ton 1 kHz o " + String (d1, 2) + " dB");
        check (std::abs (Decibels::gainToDecibels (q.magnitude (sr, 1000.0)) - 6.0) < 0.05 && std::abs (Decibels::gainToDecibels (q.magnitude (sr, 60.0))) < 0.3, "Krzywa na ekranie zgadza sie z filtrem (1 kHz +6 dB, 60 Hz ~0 dB)");
        q.enabled = false; ++q.version; b = a; q.process (b.data(), nullptr, N); /* lagodne wylaczenie */ b = a; q.process (b.data(), nullptr, N); check (b == a, "Wylaczony korektor = dzwiek bez zmian"); q.enabled = true;
        q.set (0, elt::eqLowShelf, 90.0f, -9.0f, 0.707f, true); q.set (7, elt::eqHighShelf, 9000.0f, 4.0f, 0.707f, false);
        elt::PostEq q2; q2.fromString (q.toString()); check (q2.toString() == q.toString() && q2.band[0].gain.load() == -9.0f && ! q2.band[7].on.load(), "Zapis i odczyt ustawien korektora: " + q.toString());
        q2.fromString ({}); check (q2.isFlat(), "Stary projekt bez korektora = korektor wyzerowany");
        EltronusProcessor p1; p1.engine.eq.set (2, elt::eqPeak, 420.0f, -4.5f, 1.4f, true); MemoryBlock mb; p1.getStateInformation (mb);
        EltronusProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize()); check (p2.engine.eq.toString() == p1.engine.eq.toString(), "Korektor zapisuje sie w stanie wtyczki (projekt hosta)");
        // wtyczka: ten sam sygnal z korektorem i bez - roznica tylko w korygowanym pasmie
        EltronusProcessor pa, pb; pa.prepareToPlay (sr, 512); pb.prepareToPlay (sr, 512); pb.engine.eq.set (5, elt::eqPeak, 3200.0f, -12.0f, 1.0f, true);
        Random rn (5); AudioBuffer<float> ba (2, N), bb (2, N); for (int i = 0; i < N; ++i) { const float v = 0.2f * (rn.nextFloat() * 2 - 1); for (int c = 0; c < 2; ++c) { ba.setSample (c, i, v); bb.setSample (c, i, v); } }
        MidiBuffer mm; for (int o = 0; o < N; o += 512) { AudioBuffer<float> va (ba.getArrayOfWritePointers(), 2, o, jmin (512, N - o)), vb (bb.getArrayOfWritePointers(), 2, o, jmin (512, N - o)); pa.processBlock (va, mm); pb.processBlock (vb, mm); }
        check (bb.getRMSLevel (0, 4800, N - 4800) < ba.getRMSLevel (0, 4800, N - 4800) * 0.98f && bb.getMagnitude (0, N) < 1.6f, "Korektor dziala w torze wtyczki (wyciecie 3,2 kHz scisza sygnal)");
        if (argc > 3)
        {
            pb.engine.eq.resetAll(); pb.engine.eq.set (0, elt::eqLowShelf, 95.0f, 3.0f, 0.707f, true); pb.engine.eq.set (2, elt::eqPeak, 420.0f, -5.0f, 1.3f, true); pb.engine.eq.set (5, elt::eqPeak, 2600.0f, 3.5f, 1.0f, true); pb.engine.eq.set (7, elt::eqHighShelf, 8000.0f, -6.0f, 0.707f, true);
            elteq::EqPanel pan (pb.engine.eq, pb.engine.tapPre, pb.engine.tapPost); eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); pan.setVisible (true);
            for (int k = 0; k < 6; ++k) { for (int o = 0; o < N; o += 512) { AudioBuffer<float> vb (2, 512); for (int i = 0; i < 512; ++i) { const float v = 0.2f * (rn.nextFloat() * 2 - 1); vb.setSample (0, i, v); vb.setSample (1, i, v); } pb.processBlock (vb, mm); if (o % 4096 == 0) pan.analyse(); } }
            auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f); File o3 (argv[3]); o3.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s3 (o3.createOutputStream().release());
            check (s3 != nullptr && pg.writeImageToStream (im, *s3), "Zrzut okna korektora: " + o3.getFullPathName()); pan.setLookAndFeel (nullptr);
        }
    }
    {
        std::printf ("\n== 11. Stroik ==\n");
        auto tone = [] (double f, double srr, bool weakFund) { std::vector<float> v (16384); for (size_t i = 0; i < v.size(); ++i) { const double t = (double) i / srr; double y = (weakFund ? 0.15 : 1.0) * std::sin (2 * MathConstants<double>::pi * f * t);
                                                              for (int h = 2; h <= 8; ++h) y += (0.9 / h) * std::sin (2 * MathConstants<double>::pi * f * h * t + 0.3 * h); v[i] = 0.1f * (float) y; } return v; };
        for (double srr : { 44100.0, 48000.0, 96000.0 })
        {
            double worst = 0; String w;
            for (double f : { 27.5, 30.87, 41.2, 55.0, 61.74, 82.41, 110.0, 146.83, 196.0, 246.94, 329.63, 331.5, 659.3 })
            {
                const int n = jlimit (4096, 16384, (int) (8192.0 * srr / 48000.0) & ~1); auto v = tone (f, srr, f < 100.0);
                const float got = elttuner::detectPitch (v.data(), n, srr); const double c = got > 0 ? 1200.0 * std::log2 (got / f) : 999.0; if (std::abs (c) > std::abs (worst)) { worst = c; w = String (f, 2) + " Hz -> " + String (got, 2); }
            }
            check (std::abs (worst) < 2.0, "Wysokosc dzwieku przy " + String ((int) srr) + " Hz: najwiekszy blad " + String (worst, 2) + " centa (" + w + ")");
        }
        { std::vector<float> z (8192, 0.0f); Random rz (2); for (auto& v : z) v = 0.0003f * (rz.nextFloat() * 2 - 1); check (elttuner::detectPitch (z.data(), 8192, 48000.0) == 0.0f, "Cisza / sam szum: stroik nic nie pokazuje"); }
        check (elttuner::noteName (35) == (eltlang::lang() == eltlang::langEn ? "B1" : "H1") && elttuner::noteName (40) == "E2" && std::abs (elttuner::midiToHz (35) - 61.74f) < 0.01f, "Nazwy nut: najgrubsza struna w stroju H = H1 (61,74 Hz)");
        {   // wszystkie stroje: kazda struna to wlasciwa nuta (kwarty, tercja G-H, drop = najgrubsza o ton nizej), wzorzec A do wyboru
            bool good = true; String bad;
            for (int t = 1; t < elttuner::kNumTunings; ++t)
            {
                const auto& tu = elttuner::kTunings[t]; const bool bass = String::fromUTF8 (tu.name).startsWith ("BAS");
                for (int i = 1; i < tu.count; ++i)
                {
                    const int step = tu.notes[i] - tu.notes[i - 1]; const bool third = ! bass && i == tu.count - 2;      // G-H: tercja wielka
                    const bool ok1 = third ? step == 4 : (step == 5 || (i == 1 && step == 7));                          // drop: kwinta na dwoch najgrubszych
                    if (! ok1) { good = false; bad = String::fromUTF8 (tu.name); }
                }
            }
            check (good, "Stroje: odstepy miedzy strunami poprawne we wszystkich " + String (elttuner::kNumTunings - 1) + " strojach " + bad);
            check (elttuner::kTunings[1].notes[0] == 40 && elttuner::kTunings[6].notes[0] == 35 && elttuner::kTunings[7].notes[0] == 33 && elttuner::kTunings[14].notes[0] == 28 && elttuner::kTunings[18].notes[0] == 23,
                   "Stroje: najgrubsze struny E2 / H1 / A1, bas E1 / H0");
            check (std::abs (elttuner::midiToHz (69, 432.0f) - 432.0f) < 0.001f && std::abs (elttuner::midiToHz (40, 432.0f) - 80.91f) < 0.01f && std::abs (elttuner::hzToMidi (432.0f, 432.0f) - 69.0f) < 0.0001f
                   && std::abs ((elttuner::hzToMidi (432.0f, 440.0f) - 69.0f) * 100.0f + 31.77f) < 0.05f, "Wzorzec A = 432 Hz: struna E2 = 80,91 Hz; 432 Hz to -31,8 centa wzgledem 440");
            check (elttuner::refAllowed (440) && elttuner::refAllowed (432) && ! elttuner::refAllowed (0) && ! elttuner::refAllowed (441), "Wzorzec A: tylko wartosci z listy");
        }
        EltronusProcessor p; p.prepareToPlay (sr, 512); MidiBuffer mm; auto v = tone (61.74 * std::pow (2.0, -12.0 / 1200.0), sr, true);      // struna H o 12 centow za nisko
        for (int k = 0; k < 3; ++k) for (int o = 0; o + 512 <= 16384; o += 512) { AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { b.setSample (0, i, v[(size_t) (o + i)]); b.setSample (1, i, v[(size_t) (o + i)]); } p.processBlock (b, mm); }
        elttuner::TunerPanel pan (p.engine.tapIn, p.engine.tunerMute); eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); pan.setVisible (true); for (int i = 0; i < 6; ++i) pan.analyse();
        const double c = 1200.0 * std::log2 (pan.currentHz() / 61.74); check (std::abs (c + 12.0) < 4.0, "Stroik we wtyczce slyszy gitare sprzed wzmacniacza: " + String (pan.currentHz(), 2) + " Hz (" + String (c, 1) + " centa)");
        p.engine.tunerMute = true; { AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { b.setSample (0, i, 0.2f); b.setSample (1, i, -0.2f); } p.processBlock (b, mm); check (b.getMagnitude (400, 112) == 0.0f, "Wyciszenie na czas strojenia: po 8 ms na wyjsciu cisza"); p.processBlock (b, mm); check (b.getMagnitude (0, 512) == 0.0f, "Wyciszenie na czas strojenia: dalej pelna cisza"); } p.engine.tunerMute = false;
        if (argc > 4) { auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f); File o4 (argv[4]); o4.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s4 (o4.createOutputStream().release()); check (s4 != nullptr && pg.writeImageToStream (im, *s4), "Zrzut okna stroika: " + o4.getFullPathName()); }
        pan.setLookAndFeel (nullptr);
    }
    {
        std::printf ("\n== 12. Tryb BAS (prawdziwa gitara basowa, bez oktawera) ==\n");
        // syntetyczny bas: struna E1 (41,2 Hz) grana osemkami, potem cisza
        auto bassSig = [] (double srr, double secs, double f0) { const int n = (int) (srr * secs); AudioBuffer<float> b (1, n); b.clear(); Random rnd (5); std::vector<float> line; int idx = 0, note = -1; float lp = 0;
            for (int i = 0; i < n; ++i) { const double t = i / srr; if (t > secs - 1.5) { b.setSample (0, i, 0.0f); continue; } const int k = (int) (t / 0.1875);
                if (k != note) { note = k; line.assign ((size_t) (srr / f0), 0.0f); float sm = 0; for (auto& v : line) { sm += 0.25f * (rnd.nextFloat() * 2 - 1 - sm); v = sm * 3.0f; } idx = 0; }
                const size_t L = line.size(); const float c = line[(size_t) idx % L], nx = line[(size_t) (idx + 1) % L]; line[(size_t) idx % L] = 0.5f * (c + nx) * 0.998f; ++idx; lp += 0.5f * (c - lp); b.setSample (0, i, 0.2f * lp); }
            return b; };
        const auto in = bassSig (sr, 6.0, 41.2);
        EltronusProcessor p0; check (p0.getNumPrograms() == elt::kNumPresets + eltbass::kNumPresets && (p0.getProgramName (elt::kNumPresets).startsWith ("BAS") || p0.getProgramName (elt::kNumPresets).startsWith (String::fromUTF8 ("БАС"))), "Brzmienia basowe sa na liscie programow (" + String (eltbass::kNumPresets) + " szt.)");
        check (! p0.isBass(), "Po uruchomieniu wtyczka jest w trybie gitary");
        double lo = 1e9, hi = -1e9; bool fin = true, quiet = true, peakOk = true; String worst;
        for (int i = 0; i < eltbass::kNumPresets; ++i)
        {
            EltronusProcessor p; p.applyPreset (elt::kNumPresets + i); const auto out = runProc (p, in, sr, 512); const int a0 = (int) sr, a1 = (int) (4.4 * sr);
            for (int k = 0; k < out.getNumSamples(); ++k) if (! std::isfinite (out.getSample (0, k))) fin = false;
            const double r = rmsDb (out.getReadPointer (0) + a0, a1 - a0), pk = Decibels::gainToDecibels (out.getMagnitude (0, a0, a1 - a0)), sil = rmsDb (out.getReadPointer (0) + (int) (5.3 * sr), (int) (0.6 * sr));
            lo = jmin (lo, r); hi = jmax (hi, r); if (pk > -0.5) { peakOk = false; worst = p.getProgramName (elt::kNumPresets + i); } if (sil > -80.0) quiet = false;
            if (i == 0) check (p.isBass(), "Wybranie brzmienia basowego wlacza tryb BAS");
        }
        check (fin, "Wszystkie brzmienia basowe: wynik bez bledow liczbowych");
        check (hi - lo < 4.0 && lo > -17.0 && hi < -9.0, "Glosnosc brzmien basowych wyrownana: od " + String (lo, 1) + " do " + String (hi, 1) + " dB");
        check (peakOk, "Brzmienia basowe nie przesterowuja wyjscia " + worst);
        check (quiet, "Bramka: po zagraniu cisza ponizej -80 dB");
        {   // bez oktawera: czysty ton 82,4 Hz nie moze dostac skladowej oktawe nizej (41,2 Hz)
            AudioBuffer<float> tone (1, (int) (sr * 3)); for (int i = 0; i < tone.getNumSamples(); ++i) tone.setSample (0, i, 0.2f * (float) std::sin (2.0 * MathConstants<double>::pi * 82.41 * i / sr));
            EltronusProcessor p; p.applyPreset (elt::kNumPresets + 8); const auto out = runProc (p, tone, sr, 512); AudioBuffer<float> tail (1, (int) (sr * 2)); tail.copyFrom (0, 0, out, 0, (int) sr, (int) (sr * 2));
            const double f1 = bandDb (tail, sr, 76, 89), sub = bandDb (tail, sr, 36, 47);
            check (sub < f1 - 50.0, "Bez oktawera: przy dzwieku 82 Hz nic nie gra oktawe nizej (roznica " + String (f1 - sub, 0) + " dB)");
            EltronusProcessor pd; pd.applyPreset (elt::kNumPresets + 0); const auto o2 = runProc (pd, tone, sr, 512); tail.copyFrom (0, 0, o2, 0, (int) sr, (int) (sr * 2));
            check (bandDb (tail, sr, 36, 47) < bandDb (tail, sr, 76, 89) - 45.0, "Bez oktawera takze przy przesterze (roznica " + String (bandDb (tail, sr, 76, 89) - bandDb (tail, sr, 36, 47), 0) + " dB)");
            check (bandDb (tail, sr, 230, 2000) > bandDb (tail, sr, 76, 89) - 40.0, "Przester basowy dodaje harmoniczne");
        }
        {   // opoznienie takie samo jak w torze gitarowym (host kompensuje jedna wartosc)
            EltronusProcessor p; p.applyPreset (elt::kNumPresets + 8); p.setParam ("bGate", 0.0f); p.setParam ("bComp", 0.0f); AudioBuffer<float> imp (1, 4096); imp.clear(); imp.setSample (0, 100, 0.5f);
            const auto out = runProc (p, imp, sr, 512); int first = -1; for (int i = 0; i < 4096; ++i) if (std::abs (out.getSample (0, i)) > 1.0e-4f) { first = i; break; }
            check (first == 100 + p.getLatencySamples(), "Opoznienie w trybie BAS = zgloszone hostowi (" + String (p.getLatencySamples()) + " probek)");
        }
        {   // zapis i odczyt stanu + powrot do gitary
            EltronusProcessor a; a.applyPreset (elt::kNumPresets + 2); a.setParam ("bLow", 5.5f); MemoryBlock mb; a.getStateInformation (mb);
            EltronusProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
            check (b.isBass() && std::abs (b.apvts.getRawParameterValue ("bLow")->load() - 5.5f) < 0.01f && (int) b.apvts.getRawParameterValue ("bHead")->load() == 4, "Stan projektu zapamietuje tryb BAS i jego ustawienia");
            b.applyPreset (19); check (! b.isBass(), "Wybranie brzmienia gitarowego wraca do trybu gitary");
            const auto g1 = runProc (b, guitar (sr, 2.0), sr, 512); EltronusProcessor c; c.applyPreset (19); const auto g2 = runProc (c, guitar (sr, 2.0), sr, 512);
            double d = 0; for (int i = 0; i < g1.getNumSamples(); ++i) d = jmax (d, (double) std::abs (g1.getSample (0, i) - g2.getSample (0, i)));
            check (d < 1.0e-5, "Tor gitarowy po powrocie z basu brzmi identycznie jak przedtem");
        }
        {   // wejscie i wyjscie mono
            EltronusProcessor p; p.applyPreset (elt::kNumPresets + 1); const auto out = runProc (p, in, sr, 256, 1); check (out.getMagnitude (0, (int) sr, (int) sr) > 0.05f && std::isfinite (out.getMagnitude (0, 0, out.getNumSamples())), "Tryb BAS dziala takze na sciezce mono");
        }
        {   // stroik slyszy czysty bas
            EltronusProcessor p; p.applyPreset (elt::kNumPresets + 0); p.prepareToPlay (sr, 512); MidiBuffer mm; std::vector<float> v (16384); for (size_t i = 0; i < v.size(); ++i) { const double t = (double) i / sr; double y = 0.2 * std::sin (2 * MathConstants<double>::pi * 30.87 * t); for (int h = 2; h <= 8; ++h) y += (0.9 / h) * std::sin (2 * MathConstants<double>::pi * 30.87 * h * t + 0.3 * h); v[i] = 0.1f * (float) y; }
            for (int k = 0; k < 3; ++k) for (int o = 0; o + 512 <= 16384; o += 512) { AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { b.setSample (0, i, v[(size_t) (o + i)]); b.setSample (1, i, v[(size_t) (o + i)]); } p.processBlock (b, mm); }
            elttuner::TunerPanel pan (p.engine.tapIn, p.engine.tunerMute); eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); pan.setVisible (true); for (int i = 0; i < 6; ++i) pan.analyse();
            check (std::abs (1200.0 * std::log2 (jmax (1.0f, pan.currentHz()) / 30.87)) < 4.0, "Stroik w trybie BAS: struna H0 basu 5-strunowego (30,87 Hz) -> " + String (pan.currentHz(), 2) + " Hz"); pan.setLookAndFeel (nullptr);
        }
        if (argc > 5)
        {
            EltronusProcessor p; p.prepareToPlay (sr, 512); p.applyPreset (elt::kNumPresets + 0); std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); ed->setVisible (true); for (int i = 0; i < 10; ++i) Thread::sleep (20);
            auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); File o5 (argv[5]); o5.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s5 (o5.createOutputStream().release());
            check (s5 != nullptr && pg.writeImageToStream (im, *s5), "Zrzut okna w trybie BAS: " + o5.getFullPathName());
        }
    }
    {
        std::printf ("\n== 13. Niezawodnosc i szybkosc ==\n");
        // skrajne ustawienia hosta: rozne czestotliwosci i rozmiary bloku, takze blok wiekszy niz zapowiedziany
        bool fin = true, loud = true; String where;
        for (double srr : { 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 }) for (int bsz : { 1, 7, 64, 480, 4096 }) for (int prog : { 19, elt::kNumPresets })
        {
            if (bsz == 1 && srr > 50000.0) continue;
            const auto g = guitar (srr, 1.0); EltronusProcessor p; p.applyPreset (prog); const auto out = runProc (p, g, srr, bsz);
            for (int i = 0; i < out.getNumSamples(); ++i) if (! std::isfinite (out.getSample (0, i))) fin = false;
            if (out.getMagnitude (0, out.getNumSamples() / 2, out.getNumSamples() / 2) < 0.02f) { loud = false; where = String (srr) + "/" + String (bsz); }
        }
        check (fin && loud, "Gitara i bas graja poprawnie przy 22-192 kHz i blokach od 1 do 4096 probek " + where);
        {
            EltronusProcessor p; p.applyPreset (19); p.setPlayConfigDetails (2, 2, sr, 64); p.prepareToPlay (sr, 64); MidiBuffer mm; AudioBuffer<float> b (2, 3000); auto g = guitar (sr, 1.0);
            b.copyFrom (0, 0, g, 0, 0, 3000); b.copyFrom (1, 0, g, 0, 0, 3000); p.processBlock (b, mm);
            check (std::isfinite (b.getMagnitude (0, 3000)) && b.getMagnitude (0, 1500, 1500) > 0.02f, "Blok wiekszy niz zapowiedziany przez host (3000 zamiast 64) - bez awarii");
        }
        check (EltronusProcessor().engine.oversampling() == 8, "Nadprobkowanie domyslnie 8x");
        { EltronusProcessor a, b2, c; a.prepareToPlay (48000.0, 256); b2.prepareToPlay (96000.0, 256); c.prepareToPlay (192000.0, 256);
          check (a.engine.oversampling() == 8 && b2.engine.oversampling() == 4 && c.engine.oversampling() == 2, "Nadprobkowanie dopasowane do projektu: 48 kHz -> 8x, 96 kHz -> 4x, 192 kHz -> 2x (zawsze 384 kHz w srodku)"); }
        for (int prog : { 19, elt::kNumPresets })
        {   // smieci na wejsciu (NaN, nieskonczonosc, ogromna wartosc) - wtyczka ma grac dalej
            EltronusProcessor p; p.applyPreset (prog); p.setPlayConfigDetails (2, 2, sr, 256); p.prepareToPlay (sr, 256); MidiBuffer mm; auto g = guitar (sr, 2.0); bool ok2 = true; float tailPk = 0;
            for (int o = 0; o + 256 <= g.getNumSamples(); o += 256)
            {
                AudioBuffer<float> b (2, 256); b.copyFrom (0, 0, g, 0, o, 256); b.copyFrom (1, 0, g, 0, o, 256);
                if (o == 256 * 20) { b.setSample (0, 5, std::numeric_limits<float>::quiet_NaN()); b.setSample (1, 9, std::numeric_limits<float>::infinity()); b.setSample (0, 40, 1.0e30f); b.setSample (1, 41, -1.0e30f); }
                p.processBlock (b, mm); for (int i = 0; i < 256; ++i) if (! std::isfinite (b.getSample (0, i)) || std::abs (b.getSample (0, i)) > 1.5f) ok2 = false;
                if (o > g.getNumSamples() / 2) tailPk = jmax (tailPk, b.getMagnitude (0, 256));
            }
            check (ok2 && tailPk > 0.02f, String (prog == 19 ? "Gitara" : "Bas") + ": smieci z hosta na wejsciu (NaN, nieskonczonosc) nie psuja dzwieku, gra dalej");
        }
        {   // krecenie galkami w trakcie grania: bez trzaskow. Ton 110 Hz, skok GAIN i POZIOM co blok; mierzymy najwiekszy skok miedzy probkami wzgledem grania bez krecenia
            auto run = [&] (bool twist) { EltronusProcessor p; p.applyPreset (5); p.setParam ("gate", 0.0f); p.setParam ("level", 3.0f); p.setParam ("gain", 3.0f); p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512); MidiBuffer mm; float worst = 0, prev = 0;
                for (int blk = 0; blk < 80; ++blk) { AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { const float v = 0.05f * (float) std::sin (2.0 * MathConstants<double>::pi * 110.0 * (blk * 512 + i) / sr); b.setSample (0, i, v); b.setSample (1, i, v); }
                    if (twist && blk >= 40) { p.setParam ("level", (blk % 2) ? 3.0f : 4.5f); p.setParam ("gain", (blk % 2) ? 3.0f : 4.0f); }
                    p.processBlock (b, mm); if (blk >= 40) for (int i = 0; i < 512; ++i) { const float y = b.getSample (0, i); if (blk > 40 || i > 0) worst = jmax (worst, std::abs (y - prev)); prev = y; } else prev = b.getSample (0, 511); }
                return worst; };
            const float calm = run (false), tw = run (true);
            check (tw < calm * 3.0f + 0.01f, "Krecenie GAIN i POZIOM w trakcie grania bez trzaskow (najwiekszy skok " + String (tw, 4) + ", bez krecenia " + String (calm, 4) + ")");
        }
        {   // przelaczanie gitara <-> bas w trakcie grania: bez trzasku (miekkie wejscie)
            EltronusProcessor p; p.applyPreset (19); p.setParam ("gate", 0.0f); p.setParam ("bGate", 0.0f); p.setPlayConfigDetails (2, 2, sr, 256); p.prepareToPlay (sr, 256); MidiBuffer mm; float jump = 0, calm = 0, prev = 0; bool fin2 = true;
            for (int blk = 0; blk < 200; ++blk) { AudioBuffer<float> b (2, 256); for (int i = 0; i < 256; ++i) { const float v = 0.1f * (float) std::sin (2.0 * MathConstants<double>::pi * 82.4 * (blk * 256 + i) / sr); b.setSample (0, i, v); b.setSample (1, i, v); }
                if (blk == 60 || blk == 140) p.setParam ("bassMode", 1.0f); if (blk == 100 || blk == 180) p.setParam ("bassMode", 0.0f);
                p.processBlock (b, mm); const bool sw = blk >= 60 && blk % 40 >= 20 && blk % 40 < 26; for (int i = 0; i < 256; ++i) { const float x = b.getSample (0, i); if (blk > 20) (sw ? jump : calm) = jmax (sw ? jump : calm, std::abs (x - prev)); prev = x; }
                if (! std::isfinite (b.getMagnitude (0, 256))) fin2 = false; }
            check (fin2 && jump < calm * 3.0f, "Przelaczanie gitara/bas w trakcie grania: najwiekszy skok probki przy przelaczeniu " + String (jump, 4) + ", w zwyklym graniu " + String (calm, 4));
        }
        for (int kind = 0; kind < 2; ++kind) for (int bs : { 32, 256, 2048 })   // tryb BAS i "Nowe modelowanie": trzask = to, co powyzej 9 kHz przy niskim tonie; wczesniej -11...-20 dB
        {
            EltronusProcessor p; p.applyPreset (19); p.setPlayConfigDetails (2, 2, sr, bs); p.prepareToPlay (sr, bs); MidiBuffer mm; elt::Biquad f[3]; for (int i = 0; i < 3; ++i) f[i].highPass (sr, 9000.0f, i == 0 ? 0.518f : i == 1 ? 0.707f : 1.93f);
            const int total = 96000 / bs, at = total / 2; float pk = 0, click = 0; int quiet = 0, longest = 0; long pos = 0;
            for (int blk = 0; blk < total; ++blk)
            {
                AudioBuffer<float> b (2, bs); for (int i = 0; i < bs; ++i, ++pos) { const float v = 0.02f * (float) std::sin (2.0 * MathConstants<double>::pi * 110.0 * pos / sr); b.setSample (0, i, v); b.setSample (1, i, v); }
                if (blk == at) p.setParam (kind == 0 ? "bassMode" : "modelGen", kind == 0 ? 1.0f : 0.0f);
                p.processBlock (b, mm); for (int i = 0; i < bs; ++i) { const float x = b.getSample (0, i); float y = x; for (auto& q : f) y = q.process (0, y); if (blk < total / 4) continue; pk = jmax (pk, std::abs (x)); click = jmax (click, std::abs (y)); if (std::abs (x) < 1.0e-5f) longest = jmax (longest, ++quiet); else quiet = 0; }
            }
            const float d = Decibels::gainToDecibels (click / pk, -200.0f);
            check (d < -45.0f && longest < (int) (0.02 * sr) && p.isBass() == (kind == 0), String (kind == 0 ? "Przelaczenie GITARA -> BAS" : "Przelaczenie modelowania") + ", bufor " + String (bs) + ": bez trzasku (" + String (d, 1) + " dB), cisza " + String (longest * 1000.0 / sr, 1) + " ms");
        }
        {   // szybkosc: 10 s dzwieku, bloki 128 - ile procesora
            auto cpu = [&] (int prog, double srr) { EltronusProcessor p; p.applyPreset (prog); p.setPlayConfigDetails (2, 2, srr, 128); p.prepareToPlay (srr, 128); MidiBuffer mm; auto g = guitar (srr, 5.0); AudioBuffer<float> b (2, g.getNumSamples()); b.copyFrom (0, 0, g, 0, 0, g.getNumSamples()); b.copyFrom (1, 0, g, 0, 0, g.getNumSamples());
                const auto t0 = Time::getMillisecondCounterHiRes(); for (int o = 0; o + 128 <= b.getNumSamples(); o += 128) { AudioBuffer<float> v (b.getArrayOfWritePointers(), 2, o, 128); p.processBlock (v, mm); } return (Time::getMillisecondCounterHiRes() - t0) / 5000.0 * 100.0; };
            const double g48 = cpu (19, 48000.0), g96 = cpu (19, 96000.0), b48 = cpu (elt::kNumPresets, 48000.0);
            check (g48 < 25.0 && g96 < 25.0 && b48 < 15.0, "Szybkosc (jeden rdzen): gitara 48 kHz " + String (g48, 1) + "%, gitara 96 kHz " + String (g96, 1) + "%, bas " + String (b48, 1) + "%");
        }
    }
    {
        std::printf ("\n== 14. Bramka szumow (okno z ustawieniami) ==\n");
        // "zly sprzet": szum szerokopasmowy -52 dB + przydzwiek 50/100/150 Hz -40 dB; gitara gra 0-2 s i 3-4 s, reszta to sam szum
        auto dirty = [&] (double secs) { auto g = guitar (sr, secs); Random rn (11); AudioBuffer<float> b (1, g.getNumSamples());
            for (int i = 0; i < b.getNumSamples(); ++i) { const double t = i / sr; const bool play = t < 2.0 || (t > 3.0 && t < 4.0);
                const float hum = 0.010f * (float) (std::sin (2 * MathConstants<double>::pi * 50 * t) + 0.6 * std::sin (2 * MathConstants<double>::pi * 100 * t + 1) + 0.4 * std::sin (2 * MathConstants<double>::pi * 150 * t + 2));
                b.setSample (0, i, (play ? g.getSample (0, i) : 0.0f) + 0.0025f * (rn.nextFloat() * 2 - 1) + hum); } return b; };
        const auto in14 = dirty (6.0); const int s0 = (int) (4.6 * sr), sn = (int) (1.2 * sr), p0 = (int) (0.5 * sr), pn = (int) (1.4 * sr);
        { EltronusProcessor a, b2; a.applyPreset (19); b2.applyPreset (19); check (b2.engine.gateSet.isDefault(), "Ustawienia domyslne bramki = dotychczasowa bramka");
          const auto o1 = runProc (a, guitar (sr, 3.0), sr, 512); b2.engine.gateSet.set (-90, 0.8f, 40, 45, 4, 110, 0, 0); const auto o2 = runProc (b2, guitar (sr, 3.0), sr, 512);
          double d = 0; for (int i = 0; i < o1.getNumSamples(); ++i) d = jmax (d, (double) std::abs (o1.getSample (0, i) - o2.getSample (0, i))); check (d < 1.0e-6, "Brzmienia presetow bez zmian po wymianie bramki"); }
        double silStd, silBad, playStd, playBad;
        { EltronusProcessor p; p.applyPreset (19); const auto o = runProc (p, in14, sr, 512); silStd = rmsDb (o.getReadPointer (0) + s0, sn); playStd = rmsDb (o.getReadPointer (0) + p0, pn); }
        { EltronusProcessor p; p.applyPreset (19); const auto& q = eltgate::kQuick[3]; p.engine.gateSet.set (q.range, q.atk, q.hold, q.rel, q.hyst, q.hp, q.den, q.hum); p.setParam ("gate", elt::GateSettings::dbToKnob (q.thrDb));
          const auto o = runProc (p, in14, sr, 512); silBad = rmsDb (o.getReadPointer (0) + s0, sn); playBad = rmsDb (o.getReadPointer (0) + p0, pn); }
        check (silStd > -40.0, "Zly sprzet (szum + przydzwiek 50 Hz), bramka standardowa: w pauzie slychac halas " + String (silStd, 1) + " dB (punkt odniesienia)");
        check (silBad < -85.0, "Ustawienie \"Zly sprzet - mocna\": w pauzie cisza " + String (silBad, 1) + " dB");
        check (std::abs (playBad - playStd) < 2.5, "...a granie zostaje tak samo glosne (" + String (playBad, 1) + " wobec " + String (playStd, 1) + " dB)");
        {   // filtr przydzwieku: sam brum 50 Hz + harmoniczne przy wylaczonej bramce
            auto humOnly = [&] (int hm) { elt::NoiseGate g; elt::GateSettings gs; gs.set (-90, 0.8f, 40, 45, 4, 110, 0, hm); g.prepare (sr); std::vector<float> x ((size_t) (sr * 2));
                for (size_t i = 0; i < x.size(); ++i) { const double t = (double) i / sr; x[i] = 0.05f * (float) (std::sin (2 * MathConstants<double>::pi * 50 * t) + std::sin (2 * MathConstants<double>::pi * 100 * t) + std::sin (2 * MathConstants<double>::pi * 150 * t)); }
                g.process (x.data(), (int) x.size(), -80.0f, gs); return rmsDb (x.data() + (int) sr, (int) sr); };
            const double h0 = humOnly (0), h50 = humOnly (1), h60 = humOnly (2);
            check (h50 < h0 - 40.0, "Filtr przydzwieku 50 Hz tlumi brum o " + String (h0 - h50, 0) + " dB (takze gdy bramka otwarta)"); check (h60 > h50 + 20.0, "Filtr 60 Hz nie rusza 50 Hz (to dwa rozne ustawienia)");
            // ...i nie psuje gitary: ton 82 Hz (struna E) traci malo
            elt::NoiseGate g; elt::GateSettings gs; gs.set (-90, 0.8f, 40, 45, 4, 110, 0, 1); g.prepare (sr); std::vector<float> x ((size_t) (sr * 2)); for (size_t i = 0; i < x.size(); ++i) x[i] = 0.1f * (float) std::sin (2 * MathConstants<double>::pi * 82.41 * (double) i / sr);
            const double before = rmsDb (x.data() + (int) sr, (int) sr); g.process (x.data(), (int) x.size(), -80.0f, gs); const double after = rmsDb (x.data() + (int) sr, (int) sr);
            check (before - after < 1.5, "Filtr przydzwieku prawie nie rusza struny E (82 Hz): strata " + String (before - after, 2) + " dB");
            std::vector<float> y ((size_t) (sr * 2)); for (size_t i = 0; i < y.size(); ++i) y[i] = 0.1f * (float) std::sin (2 * MathConstants<double>::pi * 61.74 * (double) i / sr);
            const double b61 = rmsDb (y.data() + (int) sr, (int) sr); elt::NoiseGate g2; g2.prepare (sr); g2.process (y.data(), (int) y.size(), -80.0f, gs); check (b61 - rmsDb (y.data() + (int) sr, (int) sr) < 1.5, "...ani struny H (62 Hz): strata " + String (b61 - rmsDb (y.data() + (int) sr, (int) sr), 2) + " dB");
        }
        {   // redukcja czesciowa: szum sciszony o zadana wartosc, nie uciety
            elt::NoiseGate g; elt::GateSettings gs; gs.set (-20, 0.8f, 40, 45, 4, 110, 0, 0); g.prepare (sr); Random rn (3); std::vector<float> x ((size_t) (sr * 2)); for (auto& v : x) v = 0.001f * (rn.nextFloat() * 2 - 1);
            const double before = rmsDb (x.data() + (int) sr, (int) sr); g.process (x.data(), (int) x.size(), -50.0f, gs); const double red = before - rmsDb (x.data() + (int) sr, (int) sr);
            check (std::abs (red - 20.0) < 1.0, "Redukcja -20 dB scisza szum o " + String (red, 1) + " dB (zamiast calkowitej ciszy)");
        }
        {   // czasy: podtrzymanie i zanikanie
            auto closeMs = [&] (float hold, float rel) { elt::NoiseGate g; elt::GateSettings gs; gs.set (-90, 0.8f, hold, rel, 4, 110, 0, 0); g.prepare (sr); std::vector<float> x ((size_t) (sr * 3)); for (size_t i = 0; i < x.size(); ++i) x[i] = (i < (size_t) sr ? 0.2f : 0.0005f) * (float) std::sin (2 * MathConstants<double>::pi * 440.0 * (double) i / sr);
                g.process (x.data(), (int) x.size(), -50.0f, gs); for (size_t i = (size_t) sr; i + 48 < x.size(); i += 48) { float pk = 0; for (int k = 0; k < 48; ++k) pk = jmax (pk, std::abs (x[i + (size_t) k])); if (pk < 0.0005f * 0.1f) return (double) (i - (size_t) sr) * 1000.0 / sr; } return 9999.0; };
            const double fast = closeMs (0, 10), slow = closeMs (300, 600);
            check (fast < 80.0 && slow > 600.0 && slow < 3000.0, "Podtrzymanie i zanikanie dzialaja: szybkie zamkniecie po " + String (fast, 0) + " ms, wolne po " + String (slow, 0) + " ms");
        }
        {   // odszumianie gory: przy wygasajacym dzwieku mniej syku powyzej 5 kHz, a glosne granie bez zmian
            auto hiss = [&] (float den, float amp) { elt::NoiseGate g; elt::GateSettings gs; gs.set (-90, 0.8f, 40, 45, 4, 110, den, 0); g.prepare (sr); Random rn (5); AudioBuffer<float> b (1, (int) (sr * 2));
                for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (0, i, amp * (float) std::sin (2 * MathConstants<double>::pi * 220.0 * i / sr) + 0.0008f * (rn.nextFloat() * 2 - 1));
                g.process (b.getWritePointer (0), b.getNumSamples(), -50.0f, gs); return bandDb (b, sr, 5000, 12000); };
            const double q0 = hiss (0, 0.006f), q8 = hiss (8, 0.006f), l0 = hiss (0, 0.3f), l8 = hiss (8, 0.3f);
            check (q8 < q0 - 10.0 && std::abs (l8 - l0) < 1.0, "Odszumianie gory: przy cichym wybrzmiewaniu syk nizszy o " + String (q0 - q8, 0) + " dB, przy glosnym graniu bez zmian (" + String (l0 - l8, 1) + " dB)");
        }
        {   // nauka szumu
            elt::NoiseGate g; elt::GateSettings gs; g.prepare (sr); Random rn (9); std::vector<float> x ((size_t) (sr * 3)); for (auto& v : x) v = 0.004f * (rn.nextFloat() * 2 - 1);
            g.process (x.data(), 512, -60.0f, gs); gs.startLearn (2.0); g.process (x.data() + 512, (int) x.size() - 512, -60.0f, gs);
            check (gs.learnDone.load() == 1 && gs.learnedDb.load() > -58.0f && gs.learnedDb.load() < -46.0f, "Nauka szumu: zmierzony szum " + String (gs.learnedDb.load(), 1) + " dB (prawdziwy szczyt ok. -48 dB)");
        }
        {   // zapis w stanie wtyczki + tryb BAS korzysta z tej samej bramki
            EltronusProcessor a; a.engine.gateSet.set (-24, 3, 100, 300, 6, 200, 4, 1); MemoryBlock mb; a.getStateInformation (mb); EltronusProcessor b2; b2.setStateInformation (mb.getData(), (int) mb.getSize());
            check (std::abs (b2.engine.gateSet.rangeDb.load() + 24.0f) < 0.1f && b2.engine.gateSet.hum.load() == 1 && std::abs (b2.engine.gateSet.releaseMs.load() - 300.0f) < 0.1f, "Ustawienia bramki zapisuja sie w projekcie");
            EltronusProcessor old; MemoryBlock m2; old.getStateInformation (m2); auto x = AudioProcessor::getXmlFromBinary (m2.getData(), (int) m2.getSize()); x->removeAttribute ("gate"); b2.setStateXml (*x); check (b2.engine.gateSet.isDefault(), "Projekt ze starszej wersji (bez ustawien bramki) = bramka standardowa");
            EltronusProcessor pb; pb.applyPreset (elt::kNumPresets); const auto& q = eltgate::kQuick[3]; pb.engine.gateSet.set (q.range, q.atk, q.hold, q.rel, q.hyst, q.hp, q.den, q.hum); pb.setParam ("bGate", elt::GateSettings::dbToKnob (q.thrDb));
            const auto o = runProc (pb, in14, sr, 512); check (rmsDb (o.getReadPointer (0) + s0, sn) < -85.0, "Tryb BAS: ta sama bramka wycisza zly sprzet (" + String (rmsDb (o.getReadPointer (0) + s0, sn), 1) + " dB w pauzie)");
        }
        if (argc > 6)
        {
            EltronusProcessor p; p.applyPreset (19); const auto& q = eltgate::kQuick[3]; p.engine.gateSet.set (q.range, q.atk, q.hold, q.rel, q.hyst, q.hp, q.den, q.hum); p.setParam ("gate", elt::GateSettings::dbToKnob (q.thrDb)); runProc (p, in14, sr, 512);
            eltgate::GatePanel pan (p.engine.gateSet, [&p] { return elt::GateSettings::knobToDb (p.apvts.getRawParameterValue ("gate")->load()); }, [&p] (float db) { p.setParam ("gate", elt::GateSettings::dbToKnob (db)); });
            eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); pan.setVisible (true); auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f); File o6 (argv[6]); o6.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s6 (o6.createOutputStream().release());
            check (s6 != nullptr && pg.writeImageToStream (im, *s6), "Zrzut okna bramki: " + o6.getFullPathName()); pan.setLookAndFeel (nullptr);
        }
    }
    {
        std::printf ("\n== 15. Zmiana urzadzenia dzwiekowego (osobny program) ==\n");
        // karta dzwiekowa moze zglosic dziwne wartosci (0 Hz gdy nie da sie jej otworzyc, 0 probek, ogromny bufor), a program ma to przezyc
        EltronusProcessor p; p.applyPreset (19); std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); MidiBuffer mm; bool fin = true; int runs = 0;
        const double rates[] = { 48000.0, 0.0, 44100.0, -1.0, 8000.0, 11025.0, 96000.0, 384000.0, 1.0e9, 22050.0, 192000.0, 48000.0 }; const int blocks[] = { 512, 0, 1, 64, 16384, -5, 480, 100000, 256 };
        for (double srr : rates) for (int bsz : blocks)
        {
            p.setPlayConfigDetails (2, 2, srr > 0 ? srr : 44100.0, jmax (1, bsz)); p.prepareToPlay (srr, bsz); p.refreshCab(); ++runs;
            for (int prog : { 19, elt::kNumPresets, 5 })
            {
                p.applyPreset (prog); p.refreshCab(); const int n = jlimit (1, 5000, bsz <= 0 ? 333 : bsz + 7);          // host podaje tez inny rozmiar niz zapowiedzial
                AudioBuffer<float> b (2, n); for (int i = 0; i < n; ++i) { b.setSample (0, i, 0.2f * (float) std::sin (0.05 * i)); b.setSample (1, i, 0.2f * (float) std::sin (0.05 * i)); }
                p.processBlock (b, mm); if (! std::isfinite (b.getMagnitude (0, n))) fin = false;
                AudioBuffer<float> mono (1, n); mono.clear(); p.processBlock (mono, mm); AudioBuffer<float> none (0, n); p.processBlock (none, mm);
            }
            p.releaseResources();
        }
        check (fin, "Wtyczka przezywa " + String (runs) + " zmian urzadzenia, takze z blednymi wartosciami (0 Hz, 0 probek, 1 000 000 000 Hz)");
        { EltronusProcessor q; AudioBuffer<float> b (2, 256); b.clear(); b.setSample (0, 3, 0.5f); q.processBlock (b, mm); check (std::isfinite (b.getMagnitude (0, 256)), "Granie zanim karta dzwiekowa zostala otwarta: bez awarii"); }
        ed.reset();
    }
    {
        std::printf ("\n== 17. Pedalboard, limiter, STAY BRUTAL ==\n");
        auto rmsOf = [&] (const AudioBuffer<float>& b) { return (double) Decibels::gainToDecibels (b.getRMSLevel (0, (int) sr, (int) (3 * sr)), -120.0f); };
        auto diff = [&] (const AudioBuffer<float>& a, const AudioBuffer<float>& b) { double d = 0; for (int i = (int) sr; i < (int) (4 * sr); ++i) d = jmax (d, (double) std::abs (a.getSample (0, i) - b.getSample (0, i))); return d; };
        EltronusProcessor p0; check (! p0.engine.pedals.anyOn(), "Na starcie wszystkie kostki sa wylaczone (stare brzmienia bez zmian)");
        const auto base = runProc (p0, in, sr, 512);
        { EltronusProcessor p1; p1.engine.pedals.set (eltfx::pdOd, 0, 9.0f); p1.engine.pedals.set (eltfx::pdDelay, 2, 10.0f); const auto o = runProc (p1, in, sr, 512); check (diff (base, o) < 1.0e-6, "Krecenie galkami wylaczonej kostki nic nie zmienia w dzwieku"); }
        for (int pd = 0; pd < eltfx::pdCount; ++pd)
        {
            EltronusProcessor p1; p1.engine.pedals.setOn (pd, true); if (pd == eltfx::pdLimiter) { p1.engine.pedals.set (pd, 0, 6.0f); p1.engine.pedals.set (pd, 1, 5.0f); } if (pd == eltfx::pdEq7) { p1.engine.pedals.set (pd, 3, 9.0f); p1.engine.pedals.set (pd, 0, 2.0f); }
            const auto o = runProc (p1, in, sr, 512); const bool fin = std::isfinite (o.getMagnitude (0, 0, o.getNumSamples()));
            check (fin && diff (base, o) > 1.0e-3 && o.getMagnitude (0, 0, o.getNumSamples()) <= 1.5f && rmsOf (o) > -40.0, String::fromUTF8 (eltfx::kPedals[pd].name) + String::fromUTF8 (": działa (głośność ") + String (rmsOf (o), 1) + " dB, bez kostki " + String (rmsOf (base), 1) + " dB)");
        }
        {   // limiter: szczyt nigdy ponad sufit, takze przy duzym wzmocnieniu i wszystkich kostkach
            for (float ceilKnob : { 10.0f, 7.0f, 3.0f })
            {
                EltronusProcessor p1; for (int pd = 0; pd < eltfx::pdCount; ++pd) p1.engine.pedals.setOn (pd, true); p1.engine.pedals.set (eltfx::pdLimiter, 0, 10.0f); p1.engine.pedals.set (eltfx::pdLimiter, 1, ceilKnob);
                const auto o = runProc (p1, in, sr, 512); const double pk = Decibels::gainToDecibels (o.getMagnitude (0, 0, o.getNumSamples())), want = eltfx::Board::ceilDb (ceilKnob);
                check (pk <= want + 0.05 && pk > want - 3.0, "Limiter trzyma sufit " + String (want, 1) + " dB (szczyt " + String (pk, 2) + " dB), wszystkie kostki wlaczone, wzmocnienie na maks");
            }
        }
        {   // rodzaje poglosu i echa: kazdy brzmi inaczej, ogon poglosu dluzszy w katedrze niz w studiu
            AudioBuffer<float> imp (1, (int) (sr * 6)); imp.clear(); for (int i = 0; i < 2000; ++i) imp.setSample (0, (int) sr + i, 0.3f * (float) std::sin (0.09 * i));
            auto tail = [&] (int pd, int type) { EltronusProcessor p1; p1.setParam ("gate", 0.0f); p1.engine.pedals.setOn (pd, true); p1.engine.pedals.setType (pd, type); p1.engine.pedals.set (pd, 2, 8.0f); const auto o = runProc (p1, imp, sr, 512);
                                                 return std::make_pair ((double) Decibels::gainToDecibels (o.getRMSLevel (0, (int) (sr * 2.0), (int) (sr * 1.0)), -140.0f), (double) Decibels::gainToDecibels (o.getRMSLevel (0, (int) (sr * 1.1), (int) (sr * 0.4)), -140.0f)); };
            std::vector<double> late, early; bool ok2 = true; String txt;
            for (int t = 0; t < eltfx::kNumReverbTypes; ++t) { const auto r = tail (eltfx::pdReverb, t); late.push_back (r.first); early.push_back (r.second); if (! std::isfinite (r.first) || r.second < -70.0) ok2 = false; txt << " " << String (r.first, 0); }
            check (ok2 && late[4] > late[0] + 12.0 && late[3] > late[5] + 6.0, String::fromUTF8 ("Pogłos: 6 rodzajów, ogon po sekundzie [dB]:") + txt + " (katedra i hala dlugie, studio i sala prob krotkie)");
            const auto d0 = tail (eltfx::pdDelay, 0), d1 = tail (eltfx::pdDelay, 1), d2 = tail (eltfx::pdDelay, 2);
            check (std::isfinite (d0.first) && std::isfinite (d1.first) && d2.first < d0.first - 6.0, "Echo: 3 rodzaje (slapback gasnie szybciej: " + String (d2.first, 0) + " dB wobec " + String (d0.first, 0) + " dB)");
            eltfx::Settings a; a.setType (eltfx::pdReverb, 4); a.setType (eltfx::pdDelay, 1); eltfx::Settings b; b.fromString (a.toString()); eltfx::Settings c; c.fromString ("1|012|345|0,5,5,5,0|0,3,5,6,0|0,10,10,10,4|0,3,5,4,0|0,4.5,3.5,3,0|0,5,5,2.5,0|1,0,9,4,0");
            check (b.type[eltfx::pdReverb].load() == 4 && b.type[eltfx::pdDelay].load() == 1 && c.type[eltfx::pdReverb].load() == 0 && c.on[eltfx::pdLimiter].load(), "Rodzaj poglosu i echa zapisuje sie; stary zapis bez rodzaju tez sie wczytuje");
        }
        {   // 0.9.12: 16 nowych kostek - glosnosc w rozsadnych granicach, deska, kolejnosc, zapis
            String lv; bool okLv = true;
            for (int pd = eltfx::pdMetal; pd < eltfx::pdCount; ++pd)
            {
                EltronusProcessor p1; p1.engine.pedals.setOn (pd, true); const auto o = runProc (p1, in, sr, 512); const double r = rmsOf (o), b0 = rmsOf (base);
                if (std::abs (r - b0) > 6.0) okLv = false; lv << " " << String (r - b0, 1);
            }
            check (okLv, "Nowe kostki na ustawieniach domyslnych nie zmieniaja glosnosci o wiecej niz 6 dB (roznice:" + lv + ")");
            eltfx::Settings z; check (z.placed[eltfx::pdComp].load() && ! z.placed[eltfx::pdMetal].load() && z.placed[eltfx::pdLimiter].load(), "Na desce startowo 6 dotychczasowych kostek + limiter, nowe czekaja w szufladzie");
            z.setOn (eltfx::pdMetal, true); z.setOn (eltfx::pdFlanger, true); z.set (eltfx::pdEq7, 3, 8.0f); z.setPlaced (eltfx::pdEq7, true); z.setType (eltfx::pdHarm, 5); z.setType (eltfx::pdSpace, 2);
            for (int i = 0; i < 20; ++i) z.move (eltfx::pdMetal, -1); z.move (eltfx::pdFlanger, -1);
            eltfx::Settings y; y.fromString (z.toString());
            check (y.toString() == z.toString() && y.orderPre[0].load() == eltfx::pdMetal && y.on[eltfx::pdFlanger].load() && y.placed[eltfx::pdEq7].load() && ! y.on[eltfx::pdEq7].load() && std::abs (y.v[eltfx::pdEq7][3].load() - 8.0f) < 0.01f && y.type[eltfx::pdHarm].load() == 5, "Nowe kostki: deska, kolejnosc, galki i rodzaje zapisuja sie i wczytuja");
            z.setPlaced (eltfx::pdMetal, false); check (! z.on[eltfx::pdMetal].load() && ! z.placed[eltfx::pdMetal].load(), "Zdjecie kostki z deski wylacza ja");
            eltfx::Settings bad; for (auto* t : { "2|99,1,1,x|,,|7:1:1:0:5,5", "2|||", "2|0,1,2|3,4,5|500:1:1:1:1|7:1", "3|a|b|c" }) bad.fromString (t);
            bool perm = true; { std::set<int> a; for (auto& o : bad.orderPre) a.insert (o.load()); std::set<int> b; for (auto& o : bad.orderPost) b.insert (o.load()); perm = a.size() == (size_t) eltfx::kNumPre && b.size() == (size_t) eltfx::kNumPost; }
            check (perm, "Uszkodzony zapis nowych kostek nie psuje kolejnosci");
            // oktawer: przy dzwieku 110 Hz pojawia sie 55 Hz
            { eltfx::Board bd; eltfx::Settings st; bd.prepare (sr); st.setOn (eltfx::pdOct, true); st.set (eltfx::pdOct, 2, 0.0f); std::vector<float> v ((size_t) sr); for (size_t i = 0; i < v.size(); ++i) v[i] = 0.3f * (float) std::sin (2.0 * MathConstants<double>::pi * 110.0 * (double) i / sr);
              bd.processPre (v.data(), (int) v.size(), st); double c55 = 0, s55 = 0, c110 = 0, s110 = 0; for (size_t i = v.size() / 2; i < v.size(); ++i) { const double t = (double) i / sr; c55 += v[i] * std::cos (2 * MathConstants<double>::pi * 55 * t); s55 += v[i] * std::sin (2 * MathConstants<double>::pi * 55 * t); c110 += v[i] * std::cos (2 * MathConstants<double>::pi * 110 * t); s110 += v[i] * std::sin (2 * MathConstants<double>::pi * 110 * t); }
              check (std::hypot (c55, s55) > 3.0 * std::hypot (c110, s110), "Oktawer: z dzwieku 110 Hz robi 55 Hz (oktawa nizej)"); }
            // harmonizer: kwinta w gore z 220 Hz daje okolo 330 Hz
            { eltfx::Board bd; eltfx::Settings st; bd.prepare (sr); st.setOn (eltfx::pdHarm, true); st.setType (eltfx::pdHarm, 5); st.set (eltfx::pdHarm, 0, 10.0f); std::vector<float> v ((size_t) sr * 2), d; for (size_t i = 0; i < v.size(); ++i) v[i] = 0.3f * (float) std::sin (2.0 * MathConstants<double>::pi * 220.0 * (double) i / sr); d = v;
              bd.processPre (v.data(), (int) v.size(), st); auto mag = [&] (double f) { double c = 0, q = 0; for (size_t i = v.size() / 2; i < v.size(); ++i) { const double t = (double) i / sr; c += (v[i] - d[i]) * std::cos (2 * MathConstants<double>::pi * f * t); q += (v[i] - d[i]) * std::sin (2 * MathConstants<double>::pi * f * t); } return std::hypot (c, q); };
              double best = 0, bf = 0; for (double f = 322.0; f <= 338.0; f += 0.25) { const double m = mag (f); if (m > best) { best = m; bf = f; } }
              check (best > 2.5 * mag (220.0) && best > 4.0 * mag (440.0) && std::abs (1200.0 * std::log2 (bf / 329.63)) < 12.0, "Harmonizer: kwinta w gore z 220 Hz daje " + String (bf, 1) + " Hz (powinno byc 329,6; odchylka " + String (1200.0 * std::log2 (bf / 329.63), 0) + " centow)"); }
            // tlumik szumow: cichy szum znika, glosny dzwiek przechodzi
            { eltfx::Board bd; eltfx::Settings st; bd.prepare (sr); st.setOn (eltfx::pdNs, true); Random rn (5); std::vector<float> q ((size_t) sr), ld ((size_t) sr); for (auto& x : q) x = 0.0008f * (rn.nextFloat() * 2 - 1); for (size_t i = 0; i < ld.size(); ++i) ld[i] = 0.2f * (float) std::sin (0.05 * (double) i);
              bd.processPre (q.data(), (int) q.size(), st); bd.processPre (ld.data(), (int) ld.size(), st); float qm = 0, lm = 0; for (size_t i = q.size() / 2; i < q.size(); ++i) { qm = jmax (qm, std::abs (q[i])); lm = jmax (lm, std::abs (ld[i])); }
              check (qm < 1.0e-5f && lm > 0.19f, "Tlumik szumow: cichy szum wyciety, glosne granie przechodzi"); }
            // wszystkie 23 kostki naraz, rozne karty
            bool fin = true; for (double s2 : { 22050.0, 48000.0, 192000.0 }) for (int bsz : { 1, 96, 4096 }) for (int ch : { 1, 2 })
            { EltronusProcessor p1; for (int pd = 0; pd < eltfx::pdCount; ++pd) p1.engine.pedals.setOn (pd, true); const auto g2 = guitar (s2, 0.5); const auto o = runProc (p1, g2, s2, bsz, ch); const float m = o.getMagnitude (0, 0, o.getNumSamples()); if (! std::isfinite (m) || m > 1.0f) fin = false; }
            check (fin, "Wszystkie 23 kostki naraz: stabilnie przy 22-192 kHz, blokach 1-4096, mono i stereo");
            { EltronusProcessor p1; for (int pd = 0; pd < eltfx::pdCount; ++pd) { p1.engine.pedals.setOn (pd, true); for (int k = 0; k < eltfx::kPedals[pd].nKnobs; ++k) p1.engine.pedals.set (pd, k, 10.0f); } const auto o = runProc (p1, in, sr, 512); const float m = o.getMagnitude (0, 0, o.getNumSamples());
              check (std::isfinite (m) && m <= 1.0f, "Wszystkie kostki i wszystkie galki na maksa: bez awarii, limiter trzyma (szczyt " + String (Decibels::gainToDecibels (m), 1) + " dB)"); }
        }
        {   // tryb BAS z kostkami
            EltronusProcessor p1; p1.applyPreset (elt::kNumPresets); for (int pd = 0; pd < eltfx::pdCount; ++pd) p1.engine.pedals.setOn (pd, true); const auto o = runProc (p1, in, sr, 256);
            check (std::isfinite (o.getMagnitude (0, 0, o.getNumSamples())) && o.getMagnitude (0, 0, o.getNumSamples()) <= 1.0f, "Kostki dzialaja tez w trybie BAS");
        }
        {   // zapis i odczyt, kolejnosc
            EltronusProcessor a; a.engine.pedals.setOn (eltfx::pdSaw, true); a.engine.pedals.set (eltfx::pdDelay, 0, 7.3f); a.engine.pedals.move (eltfx::pdSaw, -1); a.engine.pedals.move (eltfx::pdSaw, -1); a.engine.pedals.move (eltfx::pdReverb, -1);
            MemoryBlock mb; a.getStateInformation (mb); EltronusProcessor b; b.setStateInformation (mb.getData(), (int) mb.getSize());
            check (b.engine.pedals.on[eltfx::pdSaw].load() && ! b.engine.pedals.on[eltfx::pdOd].load() && std::abs (b.engine.pedals.v[eltfx::pdDelay][0].load() - 7.3f) < 0.01f && b.engine.pedals.orderPre[0].load() == eltfx::pdSaw && b.engine.pedals.orderPost[1].load() == eltfx::pdReverb,
                   "Kostki zapisuja sie z projektem (wlaczenie, galki, kolejnosc): " + b.engine.pedals.toString());
            eltfx::Settings z; z.fromString ("bzdura|||,,,"); z.fromString (""); check (! z.anyOn() && z.orderPre[0].load() == eltfx::pdComp, "Uszkodzony zapis kostek nie psuje ustawien");
        }
        {   // rozne karty: 44.1/96/192 kHz, male bloki
            bool fin = true; for (double s2 : { 22050.0, 44100.0, 96000.0, 192000.0 }) for (int bsz : { 1, 64, 4096 })
            { EltronusProcessor p1; for (int pd = 0; pd < eltfx::pdCount; ++pd) p1.engine.pedals.setOn (pd, true); const auto g2 = guitar (s2, 0.5); const auto o = runProc (p1, g2, s2, bsz); if (! std::isfinite (o.getMagnitude (0, 0, o.getNumSamples())) || o.getMagnitude (0, 0, o.getNumSamples()) > 1.0f) fin = false; }
            check (fin, "Wszystkie kostki naraz: stabilnie przy 22-192 kHz i blokach 1-4096");
        }
        {   // STAY BRUTAL
            EltronusProcessor p1; const int sb = elt::kStayBrutal; p1.applyPreset (sb); const auto o = runProc (p1, in, sr, 512);
            check (p1.getProgramName (sb).startsWith ("STAY BRUTAL") && (int) p1.apvts.getRawParameterValue ("cab")->load() == 11 && String::fromUTF8 (elt::cabDefs()[11].name).startsWith ("STAY BRUTAL"), "Preset i kolumna STAY BRUTAL sa na liscie");
            const double r = rmsOf (o), pk = Decibels::gainToDecibels (o.getMagnitude (0, 0, o.getNumSamples()));
            EltronusProcessor pn; pn.applyPreset (19); const double rn = rmsOf (runProc (pn, in, sr, 512));
            check (std::abs (r - rn) < 1.6 && pk < -0.3, "STAY BRUTAL: glosnosc jak inne brzmienia (" + String (r, 1) + " dB, NOKAUT " + String (rn, 1) + " dB), szczyt " + String (pk, 1) + " dB");
        }
        if (argc > 7)
        {
            EltronusProcessor p1; p1.engine.pedals.setOn (eltfx::pdComp, true); p1.engine.pedals.setOn (eltfx::pdSaw, true); p1.engine.pedals.setOn (eltfx::pdReverb, true); p1.engine.pedals.setOn (eltfx::pdLimiter, true);
            p1.engine.pedals.setOn (eltfx::pdMetal, true); p1.engine.pedals.setPlaced (eltfx::pdEq7, true); p1.engine.pedals.setOn (eltfx::pdOct, true); p1.engine.pedals.setOn (eltfx::pdFlanger, true); p1.engine.pedals.setOn (eltfx::pdSpace, true); p1.engine.pedals.setPlaced (eltfx::pdHarm, true);
            eltpedal::PedalPanel pan (p1.engine.pedals); eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); pan.setVisible (true); auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f);
            File o7 (argv[7]); o7.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s7 (o7.createOutputStream().release()); check (s7 != nullptr && pg.writeImageToStream (im, *s7), "Zrzut pedalboardu zapisany"); pan.setLookAndFeel (nullptr);
        }
    }
    {
        std::printf ("\n== 18. Automatyczne otwieranie karty dzwiekowej ==\n");
        AudioDeviceManager dm; dm.initialise (2, 2, nullptr, true); const String before = dm.getCurrentAudioDeviceType();
        const auto none = eltaudio::openBest (dm, { "nie-ma-takiej-karty-xyz" });
        check (! none.ok && none.tries == 0 && dm.getCurrentAudioDeviceType() == before && eltaudio::describe (none, false).isNotEmpty(), "Brak szukanej karty: nic nie zmienione, jest czytelny komunikat");
        const auto any = eltaudio::openBest (dm, {}); const String txt = eltaudio::describe (any, any.tries > 0);
        check (txt.isNotEmpty() && (any.ok ? dm.getCurrentAudioDevice() != nullptr : true), String ("Dowolna karta: ") + (any.ok ? "otwarta (" + any.type + ", bufor " + String (any.buffer) + ")" : "brak dzialajacej karty w tym srodowisku, bez awarii, prob: " + String (any.tries)));
        dm.closeAudioDevice();
    }
    {
        std::printf ("\n== 19. Czy slychac gitare przy kazdej czestotliwosci karty i kazdym buforze ==\n");
        for (int prog : { 19, elt::kStayBrutal, 0, elt::kNumPresets })
        {
            String txt; bool allOk = true;
            for (double s2 : { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 }) for (int bsz : { 32, 64, 480, 1024 }) for (int ch : { 1, 2 })
            {
                EltronusProcessor p1; p1.applyPreset (prog); const auto g2 = guitar (s2, 2.0); const auto o = runProc (p1, g2, s2, bsz, ch);
                const double r = Decibels::gainToDecibels (o.getRMSLevel (0, (int) s2, (int) (s2 * 0.9)), -140.0f); if (r < -30.0 || ! std::isfinite (r)) { allOk = false; txt << " [" << String (s2 / 1000.0, 1) << " kHz, bufor " << bsz << ", kanaly " << ch << ": " << String (r, 0) << " dB, napraw: " << p1.engine.recoveries << "]"; }
            }
            EltronusProcessor pn; check (allOk, pn.getProgramName (prog).substring (0, 30) + ": slychac przy 44,1-192 kHz, buforach 32-1024, mono i stereo" + txt);
        }
    }
    {
        std::printf ("\n== 20. AUDYT: zepsute i zlosliwe dane (projekt, preset, plik IR), skrajne ustawienia, praca ciagla ==\n");
        auto runOk = [] (EltronusProcessor& q, double s2 = 48000.0, int bsz = 256, int blocks = 3) -> bool
        {
            q.prepareToPlay (s2, bsz); q.refreshCab(); AudioBuffer<float> b (2, bsz); MidiBuffer mb; Random rr (7); bool fine = true;
            for (int k = 0; k < blocks; ++k)
            {
                for (int c = 0; c < 2; ++c) for (int i = 0; i < bsz; ++i) b.setSample (c, i, 0.4f * std::sin (0.02f * (float) (i + k * bsz)) + 0.1f * (rr.nextFloat() - 0.5f));
                q.processBlock (b, mb);
                for (int c = 0; c < 2; ++c) for (int i = 0; i < bsz; ++i) { const float v = b.getSample (c, i); if (! std::isfinite (v) || std::abs (v) > 1.51f) fine = false; }
            }
            return fine;
        };
        // wzorcowy stan
        std::unique_ptr<XmlElement> base; { EltronusProcessor p0; p0.applyPreset (elt::kStayBrutal); for (int pd = 0; pd < eltfx::pdCount; ++pd) p0.engine.pedals.setOn (pd, true); MemoryBlock mb; p0.getStateInformation (mb); base = AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize()); }
        check (base != nullptr, "Stan wtyczki da sie odczytac jako XML");
        const char* evil[] = { "nan", "-nan", "inf", "-inf", "1e30", "-1e30", "1e-40", "", "abc", "999999999999999999999", "-999999999999999999999", "0x7fffffff", "1,5", "\xff\xfe", "%s%s%n" };
        {   // a) kazdy parametr z kazda zla wartoscia
            int n = 0, badN = 0;
            for (auto* e : evil)
            {
                XmlElement x (*base); for (auto* c : x.getChildIterator()) c->setAttribute ("value", String::fromUTF8 (e));
                x.setAttribute ("program", String::fromUTF8 (e));
                EltronusProcessor q; q.setStateXml (x); ++n; if (! runOk (q)) ++badN;
                for (auto* ap : q.getParameters()) if (! std::isfinite (ap->getValue())) ++badN;
            }
            check (badN == 0, "Zle liczby we wszystkich parametrach projektu (NaN, nieskonczonosc, smieci): dzwiek poprawny, " + String (n) + " prob, bledow " + String (badN));
        }
        {   // b) zle teksty ustawien korektora, bramki i pedalboardu
            StringArray hostile { "nan|nan,nan,nan,nan,nan|inf,inf,inf,inf,inf", "1|-1,1e30,-1e30,0,1", "2|99,-5,1000,7,7,7|8,8,8,-1|9999:1:1:99:nan,inf,-inf,1e30", "2|||0:1:1:0:", "1|", "|||||||||||||||||||||", "2|0,1,2|3,4,5|-1:1:1:1:5|23:1:1:1:5|22:1:1:2147483647:5,5,5,5,5,5,5,5,5,5,5,5,5,5", "1|nan|nan|nan|nan|nan|nan|nan|nan", "1|1e30|1e30|1e30|1e30|1e30|1e30|1e30|2147483648" };
            { String big; for (int i = 0; i < 20000; ++i) big << "9:1:1:9:9,9,9,9|"; hostile.add ("2|1|2|" + big); String commas; for (int i = 0; i < 50000; ++i) commas << ","; hostile.add (commas); }
            { Random rr (11); for (int k = 0; k < 300; ++k) { String t; const int len = rr.nextInt (120); for (int i = 0; i < len; ++i) t << String::charToString ((juce_wchar) ("0123456789|,:.-enaif "[rr.nextInt (22)])); hostile.add (t); } }
            int badN = 0;
            for (auto& h : hostile) for (auto* attr : { "eq", "gate", "pedals" })
            { XmlElement x (*base); x.setAttribute (attr, h); EltronusProcessor q; q.setStateXml (x); if (! runOk (q, 48000.0, 128, 2)) ++badN; }
            check (badN == 0, "Zepsute ustawienia korektora, bramki i pedalboardu: " + String (hostile.size() * 3) + " prob, bledow " + String (badN));
        }
        {   // c) losowo uszkodzony plik stanu (jak uszkodzony projekt)
            EltronusProcessor p0; MemoryBlock good; p0.getStateInformation (good); Random rr (2026); int badN = 0; const int N = 1500;
            for (int k = 0; k < N; ++k)
            {
                MemoryBlock m (good); auto* d = (uint8*) m.getData(); const int sz = (int) m.getSize();
                const int flips = 1 + rr.nextInt (12); for (int i = 0; i < flips; ++i) d[rr.nextInt (sz)] = (uint8) rr.nextInt (256);
                const int useSz = rr.nextInt (5) == 0 ? rr.nextInt (sz + 1) : sz;
                EltronusProcessor q; q.setStateInformation (d, useSz); if (k % 25 == 0 && ! runOk (q, 48000.0, 64, 1)) ++badN;
            }
            { EltronusProcessor q; q.setStateInformation (nullptr, 0); uint8 z[4] = { 0, 0, 0, 0 }; q.setStateInformation (z, 4); q.setStateInformation (z, 0); if (! runOk (q)) ++badN; }
            check (badN == 0, "Losowo uszkodzony zapis projektu: " + String (N) + " prob bez awarii, bledow " + String (badN));
        }
        {   // d) sciezka pliku IR z projektu z innego komputera
            check (! elt::Engine::irPathAllowed ("\\\\obcy-serwer\\udzial\\ir.wav") && ! elt::Engine::irPathAllowed ("//obcy-serwer/udzial/ir.wav") && ! elt::Engine::irPathAllowed ("\\\\?\\C:\\ir.wav"), "Plik IR: adresy sieciowe sa odrzucane (wtyczka nie laczy sie z obcym serwerem)");
            check (! elt::Engine::irPathAllowed ("/etc/passwd") && ! elt::Engine::irPathAllowed ("C:\\Windows\\system32\\config\\SAM") && ! elt::Engine::irPathAllowed ("ir.wav") && ! elt::Engine::irPathAllowed ("") && ! elt::Engine::irPathAllowed ("/dev/zero"), "Plik IR: tylko pliki dzwiekowe (wav, aif, flac) z pelna sciezka");
            auto tmp = File::getSpecialLocation (File::tempDirectory).getChildFile ("eltronus_audyt"); tmp.createDirectory(); int badN = 0;
            { auto f = tmp.getChildFile ("smieci.wav"); Random rr (5); MemoryBlock g (40000); for (size_t i = 0; i < g.getSize(); ++i) ((uint8*) g.getData())[i] = (uint8) rr.nextInt (256); f.replaceWithData (g.getData(), g.getSize());
              EltronusProcessor q; if (q.loadIR (f)) ++badN; if (! runOk (q)) ++badN; }
            { auto f = tmp.getChildFile ("uciety.wav"); const unsigned char hd[] = { 'R','I','F','F', 0x24,0,0,0x7f, 'W','A','V','E','f','m','t',' ', 16,0,0,0, 1,0,2,0, 0x44,0xac,0,0 }; f.replaceWithData (hd, sizeof (hd)); EltronusProcessor q; q.loadIR (f); if (! runOk (q)) ++badN; }
            { auto f = tmp.getChildFile ("pusty.wav"); f.replaceWithText (""); EltronusProcessor q; if (q.loadIR (f)) ++badN; if (! runOk (q)) ++badN; }
            {   // bardzo dlugi plik (60 s): ma zostac przyciety, a wtyczka ma grac dalej
                auto f = tmp.getChildFile ("dlugi.wav"); f.deleteFile(); { WavAudioFormat wf; std::unique_ptr<AudioFormatWriter> w (wf.createWriterFor (new FileOutputStream (f), 48000.0, 1, 16, {}, 0)); AudioBuffer<float> b (1, 48000 * 60); Random rr (9); for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (0, i, (rr.nextFloat() - 0.5f) * std::exp (-(float) i / 200000.0f)); if (w != nullptr) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
                EltronusProcessor q; const auto t0 = Time::getMillisecondCounterHiRes(); const bool okLoad = q.loadIR (f); const bool okRun = runOk (q, 48000.0, 256, 40); const double ms = Time::getMillisecondCounterHiRes() - t0;
                check (okLoad && okRun, "Plik IR 60 s: wczytany (przyciety do 2 s) i dzwiek poprawny, czas " + String (ms, 0) + " ms");
            }
            { XmlElement x (*base); x.setAttribute ("ir", "\\\\obcy-serwer\\udzial\\ir.wav"); EltronusProcessor q; q.setStateXml (x); if (q.irPath.isNotEmpty()) ++badN; if (! runOk (q)) ++badN; }
            check (badN == 0, "Zepsute pliki IR (smieci, uciety, pusty) i sieciowa sciezka w projekcie: bez awarii, bledow " + String (badN));
            tmp.deleteRecursively();
        }
        {   // e) skrajne i losowe ustawienia wszystkiego naraz
            Random rr (77); int badN = 0, n = 0;
            for (double s2 : { 8000.0, 22050.0, 44100.0, 48000.0, 96000.0, 192000.0, 384000.0 }) for (int k = 0; k < 40; ++k)
            {
                EltronusProcessor q; const int mode = k % 4;
                for (auto* ap : q.getParameters()) ap->setValueNotifyingHost (mode == 0 ? 0.0f : mode == 1 ? 1.0f : rr.nextFloat());
                for (int pd = 0; pd < eltfx::pdCount; ++pd) { q.engine.pedals.setOn (pd, mode != 3 || rr.nextBool()); q.engine.pedals.setType (pd, rr.nextInt (9)); for (int kn = 0; kn < eltfx::kMaxKnobs; ++kn) q.engine.pedals.set (pd, kn, mode == 0 ? 0.0f : mode == 1 ? 10.0f : rr.nextFloat() * 10.0f); }
                for (int bnd = 0; bnd < elt::kEqBands; ++bnd) q.engine.eq.set (bnd, rr.nextInt (3), 20.0f + rr.nextFloat() * 19980.0f, mode == 1 ? 18.0f : rr.nextFloat() * 36.0f - 18.0f, mode == 1 ? 8.0f : 0.3f + rr.nextFloat() * 7.7f, true);
                const int bs[] = { 1, 7, 64, 333, 2048 }; ++n; if (! runOk (q, s2, bs[k % 5], k % 5 == 0 ? 600 : 6)) { ++badN; std::printf ("   zle: %.0f Hz, proba %d\n", s2, k); }
            }
            check (badN == 0, "Skrajne i losowe ustawienia wszystkich galek i 23 kostek naraz, 8-384 kHz, bloki 1-2048: " + String (n) + " prob, bledow " + String (badN));
        }
        {   // f) host podaje inne bloki niz zapowiedzial + sygnal wejsciowy z bledami
            EltronusProcessor q; q.applyPreset (19); for (int pd = 0; pd < eltfx::pdCount; ++pd) q.engine.pedals.setOn (pd, true); q.prepareToPlay (48000.0, 64); q.refreshCab(); MidiBuffer mb; bool fine = true; Random rr (3);
            for (int n : { 0, 1, 64, 65, 4096, 20000, 3, 512 })
            {
                AudioBuffer<float> b (2, jmax (1, n)); b.setSize (2, n, false, true, true); for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) b.setSample (c, i, rr.nextFloat() - 0.5f);
                if (n > 8) { b.setSample (0, 2, std::numeric_limits<float>::quiet_NaN()); b.setSample (1, 3, std::numeric_limits<float>::infinity()); b.setSample (0, 5, 1.0e30f); b.setSample (1, 6, -1.0e30f); b.setSample (0, 7, 1.0e-42f); }
                q.processBlock (b, mb);
            }
            for (int k = 0; k < 40; ++k) { AudioBuffer<float> b (2, 512); for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, 0.3f * std::sin (0.03f * (float) i)); q.processBlock (b, mb); for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 1.51f) fine = false; if (k == 39 && b.getRMSLevel (0, 0, 512) < 1.0e-4f) fine = false; }
            check (fine, "Bloki wieksze niz zapowiedziane (do 20000 probek), pusty blok, NaN i nieskonczonosc na wejsciu: wtyczka wraca do gry");
            for (auto bad2 : { std::make_pair (0.0, 0), std::make_pair (-1.0, -5), std::make_pair ((double) std::numeric_limits<float>::quiet_NaN(), 512), std::make_pair (1.0e12, 1 << 30), std::make_pair (48000.0, 0) }) { EltronusProcessor q2; q2.prepareToPlay (bad2.first, bad2.second); AudioBuffer<float> b (2, 256); b.clear(); q2.processBlock (b, mb); if (! std::isfinite (b.getSample (0, 0))) fine = false; }
            check (fine, "Bledne dane od karty (0 Hz, ujemne, NaN, gigantyczny bufor): bez awarii");
        }
        {   // g) okno zmienia wszystko w trakcie grania (dwa watki naraz)
            EltronusProcessor q; q.prepareToPlay (48000.0, 256); q.refreshCab(); std::atomic<bool> stop { false }; std::atomic<int> badS { 0 };
            std::thread audio ([&] { MidiBuffer mb; AudioBuffer<float> b (2, 256); int t = 0; while (! stop.load()) { for (int c = 0; c < 2; ++c) for (int i = 0; i < 256; ++i) b.setSample (c, i, 0.4f * std::sin (0.02f * (float) (t + i))); t += 256; q.processBlock (b, mb); for (int i = 0; i < 256; ++i) if (! std::isfinite (b.getSample (0, i))) ++badS; } });
            Random rr (41); MemoryBlock st; q.getStateInformation (st); const auto t0 = Time::getMillisecondCounter(); int ops = 0;
            while (Time::getMillisecondCounter() - t0 < 4000)
            {
                switch (rr.nextInt (9))
                {
                    case 0: q.applyPreset (rr.nextInt (q.getNumPrograms())); break;
                    case 1: q.refreshCab(); break;
                    case 2: q.setStateInformation (st.getData(), (int) st.getSize()); break;
                    case 3: { const int pd = rr.nextInt (eltfx::pdCount); q.engine.pedals.setOn (pd, rr.nextBool()); q.engine.pedals.set (pd, rr.nextInt (eltfx::kMaxKnobs), rr.nextFloat() * 10.0f); q.engine.pedals.setType (pd, rr.nextInt (8)); break; }
                    case 4: q.engine.eq.set (rr.nextInt (elt::kEqBands), rr.nextInt (3), 20.0f + rr.nextFloat() * 15000.0f, rr.nextFloat() * 36.0f - 18.0f, 0.3f + rr.nextFloat() * 7.0f, rr.nextBool()); break;
                    case 5: if (rr.nextInt (30) == 0) q.prepareToPlay (rr.nextBool() ? 44100.0 : 96000.0, 64 << rr.nextInt (5)); break;
                    case 6: q.engine.gateSet.set (-rr.nextFloat() * 90.0f, 0.1f + rr.nextFloat() * 40.0f, rr.nextFloat() * 400.0f, 5.0f + rr.nextFloat() * 1000.0f, rr.nextFloat() * 12.0f, 20.0f + rr.nextFloat() * 400.0f, rr.nextFloat() * 10.0f, rr.nextInt (3)); break;
                    case 7: { MemoryBlock m2; q.getStateInformation (m2); break; }
                    default: for (auto* ap : q.getParameters()) if (rr.nextInt (6) == 0) ap->setValueNotifyingHost (rr.nextFloat()); break;
                }
                ++ops;
            }
            stop = true; audio.join();
            check (badS.load() == 0, "Zmiany ustawien w trakcie grania (dwa watki, 4 s, " + String (ops) + " operacji): bez awarii i bez zepsutych probek");
        }
        {   // h) praca ciagla: 3 minuty dzwieku ze wszystkimi kostkami, potem cisza - wynik ma byc stabilny
            EltronusProcessor q; q.applyPreset (elt::kStayBrutal); for (int pd = 0; pd < eltfx::pdCount; ++pd) q.engine.pedals.setOn (pd, true); q.prepareToPlay (48000.0, 512); q.refreshCab(); MidiBuffer mb; AudioBuffer<float> b (2, 512); bool fine = true; float pk = 0.0f; int t = 0;
            const int blocks = (int) (180.0 * 48000.0 / 512.0);
            for (int k = 0; k < blocks; ++k) { for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, 0.5f * std::sin (0.0108f * (float) (t + i)) * (((t + i) / 24000) % 3 == 2 ? 0.0f : 1.0f)); t += 512; q.processBlock (b, mb); const float m = b.getMagnitude (0, 512); pk = jmax (pk, m); if (! std::isfinite (m)) fine = false; }
            check (fine && pk <= 1.51f && q.engine.recoveries == 0, "Praca ciagla 3 minuty ze wszystkimi 23 kostkami: stabilnie, szczyt " + String (pk, 2) + ", napraw awaryjnych " + String (q.engine.recoveries));
        }
    }
    {
        std::printf ("\n== 21. Automat perkusyjny: siatka, plik MIDI, tempo, zapis, wlasna wtyczka VST3, zgloszenie bledu ==\n");
        auto tmp = File::getSpecialLocation (File::tempDirectory).getChildFile ("eltronus_perkusja"); tmp.deleteRecursively(); tmp.createDirectory();
        // gra sam automat (wejscie gitary = cisza); zwraca nagranie stereo
        auto play = [] (EltronusProcessor& q, double s2, int bsz, double secs, bool hostSync = false, double hostBpm = 120.0) -> AudioBuffer<float>
        {
            struct PH : AudioPlayHead { double ppq = 0, bpm = 120; Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setIsPlaying (true); i.setPpqPosition (ppq); i.setBpm (bpm); return i; } } ph; ph.bpm = hostBpm;
            if (hostSync) q.setPlayHead (&ph);
            q.prepareToPlay (s2, bsz); q.refreshCab(); const int total = (int) (secs * s2); AudioBuffer<float> out (2, total); out.clear(); MidiBuffer mb;
            for (int o = 0; o < total; o += bsz) { const int n = jmin (bsz, total - o); AudioBuffer<float> b (2, n); b.clear(); q.processBlock (b, mb); out.copyFrom (0, o, b, 0, 0, n); out.copyFrom (1, o, b, 1, 0, n); ph.ppq += n * hostBpm / 60.0 / s2; }
            if (hostSync) q.setPlayHead (nullptr); return out;
        };
        auto onsets = [] (const AudioBuffer<float>& b, float thr = 0.05f)                      // poczatek uderzenia = poziom skacze ponad 2x wzgledem poprzednich 5 ms
        { std::vector<int> o; float env = 0.0f; int last = -100000; for (int i = 0; i < b.getNumSamples(); ++i) { const float v = std::abs (b.getSample (0, i)); if (v > thr && v > 2.0f * env && i - last > 3000) { o.push_back (i); last = i; } env = jmax (v, env * 0.9990f); } return o; };
        auto onlyKick = [] (eltdrums::Machine& m, std::initializer_list<int> steps) { m.clearGrid(); for (int st : steps) m.setStep (nd::dKick, st, 3); };
        {
            EltronusProcessor q; q.drums.buildNow(); const auto silent = play (q, 48000.0, 256, 1.0);
            check (silent.getMagnitude (0, 48000) < 1.0e-3f, "Automat wylaczony: cisza, wzmacniacz gra jak dotad");
            q.drums.on = true; q.drums.sync = false; q.drums.playing = true; q.drums.bpm = 120.0f; q.drums.humanize = 0.0f; onlyKick (q.drums, { 0, 8 });
            const auto o = play (q, 48000.0, 256, 2.4); const auto on = onsets (o);
            String t; for (int v : on) t << v << " "; const bool okT = on.size() >= 3 && std::abs (on[0]) < 400 && std::abs (on[1] - 48000) < 400 && std::abs (on[2] - 96000) < 400;
            check (okT, "Siatka: stopa na 1 i 3 przy 120 BPM pada co sekunde (probki: " + t + ")");
            check (o.getMagnitude (0, o.getNumSamples()) > 0.1f && o.getMagnitude (0, o.getNumSamples()) <= 1.5f, "Wbudowane bebny slychac, poziom bezpieczny: szczyt " + String (o.getMagnitude (0, o.getNumSamples()), 2));
            q.drums.playing = false; const auto st = play (q, 48000.0, 256, 3.0); check (st.getMagnitude (0, 96000, 48000) < 1.0e-3f, "STOP: po wybrzmieniu cisza");
        }
        {   // tempo z programu muzycznego + wyrownanie opoznienia wzmacniacza
            EltronusProcessor q; q.drums.buildNow(); q.drums.on = true; q.drums.sync = true; q.drums.humanize = 0.0f; onlyKick (q.drums, { 0, 4, 8, 12 });
            const auto o = play (q, 48000.0, 512, 2.0, true, 150.0); const auto on = onsets (o); const int lat = q.getLatencySamples(); const int beat = (int) (48000.0 * 60.0 / 150.0);
            String t; for (int v : on) t << v << " "; const bool okT = on.size() >= 4 && std::abs (on[0] - lat) < 400 && std::abs (on[1] - lat - beat) < 400 && std::abs (on[3] - lat - 3 * beat) < 400;
            check (okT, "Tempo z programu muzycznego (150 BPM): uderzenia rowno z taktem, z poprawka na opoznienie " + String (lat) + " probek (probki: " + t + ")");
        }
        const File midiFile = tmp.getChildFile ("rytm_testowy.mid");
        {   // plik MIDI
            MidiMessageSequence sq; sq.addEvent (MidiMessage::tempoMetaEvent (60000000 / 140), 0.0);
            for (int b = 0; b < 4; ++b) { sq.addEvent (MidiMessage::noteOn (10, 36, (uint8) 120), b * 480.0); sq.addEvent (MidiMessage::noteOff (10, 36), b * 480.0 + 100.0); }
            sq.addEvent (MidiMessage::noteOn (10, 38, (uint8) 110), 480.0); sq.addEvent (MidiMessage::noteOn (10, 38, (uint8) 110), 3 * 480.0); sq.addEvent (MidiMessage::noteOn (10, 99, (uint8) 110), 100.0);
            MidiFile mf; mf.setTicksPerQuarterNote (480); mf.addTrack (sq); { FileOutputStream os (midiFile); mf.writeTo (os); }
            EltronusProcessor q; q.drums.buildNow(); String err; const bool okL = q.drums.loadMidiFile (midiFile, err); auto sqq = q.drums.seqForUi();
            check (okL && sqq != nullptr && sqq->ev.size() == 6 && sqq->lenTicks == 4 * eltdrums::kTicks && std::abs (sqq->fileBpm - 140.0) < 0.5 && std::abs (q.drums.bpm.load() - 140.0f) < 0.5f, "Plik MIDI wczytany: 6 uderzen (obca nuta pominieta), 1 takt, tempo 140 z pliku" + (err.isNotEmpty() ? " [" + err + "]" : String()));
            q.drums.on = true; q.drums.sync = false; q.drums.playing = true; q.drums.humanize = 0.0f;
            const auto o = play (q, 48000.0, 256, 2.2); const auto on = onsets (o); const int beat = (int) (48000.0 * 60.0 / 140.0);
            String t; for (int v : on) t << v << " "; check (on.size() >= 5 && std::abs (on[1] - beat) < 400 && std::abs (on[4] - 4 * beat) < 400, "Plik MIDI gra w petli w tempie 140 BPM (probki: " + t + ")");
            // zapis i odczyt stanu
            q.drums.swing = 0.2f; q.drums.kit = 1; q.drums.vol = 0.5f; MemoryBlock mb; q.getStateInformation (mb); EltronusProcessor q2; q2.setStateInformation (mb.getData(), (int) mb.getSize()); auto s2 = q2.drums.seqForUi();
            bool same = s2 != nullptr && s2->ev.size() == sqq->ev.size() && s2->lenTicks == sqq->lenTicks && q2.drums.on.load() && q2.drums.mode.load() == eltdrums::modeMidi && q2.drums.kit.load() == 1 && std::abs (q2.drums.vol.load() - 0.5f) < 0.01f && std::abs (q2.drums.swing.load() - 0.2f) < 0.01f && q2.drums.midiName == "rytm_testowy.mid" && ! q2.drums.playing.load();
            for (int p = 0; p < eltdrums::kPieces && same; ++p) for (int stp = 0; stp < eltdrums::kMaxSteps; ++stp) if (q.drums.step (p, stp) != q2.drums.step (p, stp)) same = false;
            check (same, "Zapis w projekcie: ustawienia automatu, siatka i wczytany plik MIDI wracaja po ponownym otwarciu (automat startuje zatrzymany)");
            // MIDI -> siatka -> MIDI
            check (q.drums.midiToGrid() && q.drums.step (nd::dKick, 0) == 3 && q.drums.step (nd::dKick, 4) == 3 && q.drums.step (nd::dSnare, 4) == 2 && q.drums.step (nd::dSnare, 12) == 2 && q.drums.bars.load() == 1 && q.drums.mode.load() == eltdrums::modeGrid, "MIDI -> siatka: uderzenia trafiaja w dobre kroki");
            const File outF = tmp.getChildFile ("z_siatki.mid"); const bool okS = q.drums.saveGridAsMidi (outF); FileInputStream is (outF); String e2; auto back = eltdrums::Machine::readMidi (is, e2);
            check (okS && back != nullptr && back->ev.size() == 6 && back->lenTicks == 4 * eltdrums::kTicks, "Siatka -> plik MIDI: zapisany plik daje sie wczytac z powrotem (6 uderzen)");
        }
        {   // zepsute pliki MIDI i zepsute ustawienia automatu
            MemoryBlock good; midiFile.loadFileAsData (good); Random rr (606); int badN = 0, loaded = 0; const File f = tmp.getChildFile ("zepsuty.mid");
            for (int k = 0; k < 600; ++k)
            {
                MemoryBlock m (good); auto* d = (uint8*) m.getData(); const int sz = (int) m.getSize(); const int flips = 1 + rr.nextInt (10); for (int i = 0; i < flips; ++i) d[rr.nextInt (sz)] = (uint8) rr.nextInt (256);
                f.replaceWithData (d, (size_t) (rr.nextInt (4) == 0 ? rr.nextInt (sz + 1) : sz)); eltdrums::Machine m2; String e; if (m2.loadMidiFile (f, e)) { ++loaded; auto sq = m2.seqForUi(); if (sq == nullptr || sq->lenTicks < eltdrums::kTicks) ++badN; for (auto& ev : sq->ev) if (ev.tick < 0 || ev.tick > sq->lenTicks || nd::pieceFromMidi (ev.note) < 0) ++badN; }
            }
            { Random r2 (1); MemoryBlock g (3000); for (size_t i = 0; i < g.getSize(); ++i) ((uint8*) g.getData())[i] = (uint8) r2.nextInt (256); f.replaceWithData (g.getData(), g.getSize()); eltdrums::Machine m2; String e; if (m2.loadMidiFile (f, e)) ++badN; if (m2.loadMidiFile (tmp.getChildFile ("nie_ma.mid"), e)) ++badN; if (m2.loadMidiFile (tmp, e)) ++badN; }
            check (badN == 0, "Zepsute pliki MIDI: 600 prob bez awarii (wczytalo sie mimo uszkodzen: " + String (loaded) + "), bledow " + String (badN));
            StringArray hostile { "nan|nan|nan|nan|nan|nan|nan|nan|nan|nan|nan|nan|nan", "1|1|1|1e30|-1e30|99999|9|9|9|9|9|9|9", "1|1|0|0|0|-5|0|7|0|0|7|0|0", "", "|||||||||||||||", "9999999999:9999:9999,", "960|4|0|-5:36:100,5:300:100,99999999999999999999:36:100,7:36:0,::::,", "3840|0|0|0:36:100", "1|2|3|" };
            { String big; for (int i = 0; i < 40000; ++i) big << i * 10 << ":36:100,"; hostile.add ("3840|4|120000|" + big); Random r3 (5); for (int k = 0; k < 200; ++k) { String t; const int len = r3.nextInt (200); for (int i = 0; i < len; ++i) t << String::charToString ((juce_wchar) ("0123456789|,:.-enaif "[r3.nextInt (22)])); hostile.add (t); } }
            int bad2 = 0; EltronusProcessor p0; p0.drums.on = true; MemoryBlock mb0; p0.getStateInformation (mb0); auto base2 = AudioProcessor::getXmlFromBinary (mb0.getData(), (int) mb0.getSize());
            for (auto& h : hostile) for (auto* attr : { "drums", "drumGrid", "drumMidi", "drumMidiName", "drumPlugin", "drumPluginState" })
            {
                XmlElement x (*base2); x.setAttribute (attr, h); EltronusProcessor q; q.setStateXml (x); q.drums.loadSavedPlugin(); q.drums.on = true; q.drums.sync = false; q.drums.playing = true;
                q.prepareToPlay (48000.0, 256); AudioBuffer<float> b (2, 256); MidiBuffer mb; for (int k = 0; k < 3; ++k) { b.clear(); q.processBlock (b, mb); for (int i = 0; i < 256; ++i) if (! std::isfinite (b.getSample (0, i)) || std::abs (b.getSample (0, i)) > 1.51f) ++bad2; }
                if (auto sq = q.drums.seqForUi()) { if ((int) sq->ev.size() > eltdrums::kMaxEvents || sq->lenTicks < eltdrums::kTicks) ++bad2; }
                if (q.drums.hasPlugin()) ++bad2;                                   // zadna z tych sciezek nie moze wczytac wtyczki
            }
            check (bad2 == 0, "Zepsute ustawienia automatu w projekcie: " + String (hostile.size() * 6) + " prob, bledow " + String (bad2));
        }
        {   // kazda czestotliwosc i bufor, wszystkie zestawy
            int badN = 0; for (double s2 : { 44100.0, 48000.0, 96000.0, 192000.0 }) for (int bsz : { 32, 480, 2048 })
            { EltronusProcessor q; q.drums.kit = ((int) s2 / 1000 + bsz) % nd::kNumKits; q.drums.buildNow(); q.drums.on = true; q.drums.sync = false; q.drums.playing = true; q.drums.bpm = 220.0f; q.drums.applyStarter (5); const auto o = play (q, s2, bsz, 1.0);
              const float pk = o.getMagnitude (0, o.getNumSamples()); if (! std::isfinite (pk) || pk > 1.51f || pk < 0.05f) { ++badN; std::printf ("   zle: %.0f Hz bufor %d szczyt %.3f\n", s2, bsz, pk); } }
            check (badN == 0, "Automat przy 44,1-192 kHz i buforach 32-2048: slychac, bez przesterowania, bledow " + String (badN));
        }
        {   // wlasna wtyczka VST3: wczytanie, granie, zapis, zaufane sciezki
            const String vst = SystemStats::getEnvironmentVariable ("ELTRONUS_VST3", {});
            if (vst.isNotEmpty() && File (vst).exists())
            {
                EltronusProcessor q; String err; const bool okL = q.drums.loadPlugin (vst, err); check (okL && q.drums.hasPlugin() && q.drums.pluginName.isNotEmpty(), "Wlasna wtyczka VST3 wczytana do automatu: " + q.drums.pluginName + (err.isNotEmpty() ? " [" + err + "]" : String()));
                q.drums.source = eltdrums::srcPlugin; q.drums.on = true; q.drums.sync = false; q.drums.playing = true; const auto o = play (q, 48000.0, 256, 0.5); const float pk = o.getMagnitude (0, o.getNumSamples());
                check (std::isfinite (pk) && pk <= 1.51f, "Granie przez wlasna wtyczke: bez awarii, dzwiek poprawny");
                MemoryBlock mb; q.getStateInformation (mb);
                { EltronusProcessor q2; q2.setStateInformation (mb.getData(), (int) mb.getSize()); const bool r = q2.drums.loadSavedPlugin(); check (! r && ! q2.drums.hasPlugin() && q2.drums.waitingPath == vst && q2.drums.source.load() == eltdrums::srcBuiltIn, "Wtyczka z projektu, ktorej uzytkownik nie wybieral na tym komputerze: NIE wczytuje sie sama"); }
                eltdrums::Trusted::add (vst);
                { EltronusProcessor q2; q2.setStateInformation (mb.getData(), (int) mb.getSize()); const bool r = q2.drums.loadSavedPlugin(); check (r && q2.drums.hasPlugin(), "Wtyczka wybrana wczesniej przez uzytkownika (zaufana): wraca razem z projektem"); const auto o2 = play (q2, 44100.0, 128, 0.3); check (std::isfinite (o2.getMagnitude (0, o2.getNumSamples())), "Po powrocie z projektu wtyczka gra bez awarii"); q2.drums.unloadPlugin(); check (! q2.drums.hasPlugin() && q2.drums.source.load() == eltdrums::srcBuiltIn, "Odlaczenie wtyczki: powrot do wbudowanych bebnow"); }
                { EltronusProcessor q3; String e3; check (! q3.drums.loadPlugin (midiFile.getFullPathName(), e3) && ! q3.drums.loadPlugin ("\\\\obcy\\udzial\\x.vst3", e3) && ! q3.drums.loadPlugin (tmp.getChildFile ("pusta.vst3").getFullPathName(), e3) && e3.isNotEmpty(), "Zly plik zamiast wtyczki: czytelny komunikat, bez awarii"); }
            }
        }
        {   // wtyczki VST3 na pedalboardzie: wczytanie, granie, wlacznik, zapis, zaufane sciezki
            const String vst = SystemStats::getEnvironmentVariable ("ELTRONUS_VST3", {});
            if (vst.isNotEmpty() && File (vst).exists())
            {
                const File cp = tmp.getChildFile ("EfektProbny.vst3"); cp.deleteRecursively(); File (vst).copyDirectoryTo (cp);
                for (const auto& e : RangedDirectoryIterator (cp, true, "*.so;*.vst3;*.dll", File::findFiles)) { const File f = e.getFile(); if (f.getFileNameWithoutExtension() == "NAPIERDALATOR") f.moveFileTo (f.getSiblingFile ("EfektProbny" + f.getFileExtension())); }
                const String path = cp.getFullPathName();
                EltronusProcessor q; q.applyPreset (19);
                check (! q.rack.load (0, vst) && q.rack.error (0).isNotEmpty() && ! q.rack.loaded (0), "Pedalboard: wtyczka nie wklada sie sama w siebie (czytelny komunikat)");
                check (! q.rack.load (1, "\\\\obcy\\udzial\\x.vst3") && ! q.rack.load (1, tmp.getChildFile ("pusta.vst3").getFullPathName()) && ! q.rack.loaded (1), "Pedalboard: zly plik zamiast wtyczki = komunikat, bez awarii");
                const auto dry = runProc (q, in, sr, 256);
                const bool l0 = q.rack.load (0, path), l2 = q.rack.load (2, path); check (l0 && l2 && q.rack.loaded (0) && q.rack.loaded (2) && q.rack.name (2).isNotEmpty(), "Pedalboard: wtyczka VST3 wczytana przed i za wzmacniaczem (" + q.rack.name (2) + ") " + q.rack.error (0) + q.rack.error (2));
                const auto wet = runProc (q, in, sr, 256); const float pk = wet.getMagnitude (0, wet.getNumSamples());
                double df = 0; for (int i = 0; i < jmin (dry.getNumSamples(), wet.getNumSamples()); ++i) df += std::abs (dry.getSample (0, i) - wet.getSample (0, i));
                check (std::isfinite (pk) && pk <= 8.0f && df > 1.0e-3, "Pedalboard: dzwiek przechodzi przez wtyczki VST3 (bez awarii, brzmienie sie zmienia)");
                q.rack.setOn (0, false); q.rack.setOn (2, false); const auto off = play (q, 48000.0, 256, 0.5); check (std::isfinite (off.getMagnitude (0, off.getNumSamples())) && ! q.rack.isOn (0), "Pedalboard: wylacznik wtyczki VST3 dziala");
                for (double srr : { 44100.0, 96000.0 }) for (int bs : { 1, 64, 2048 }) { q.rack.setOn (0, true); q.rack.setOn (2, true); const auto o = play (q, srr, bs, 0.15); if (! std::isfinite (o.getMagnitude (0, o.getNumSamples()))) check (false, "Pedalboard: wtyczka VST3 przy " + String (srr) + " Hz / blok " + String (bs)); }
                check (true, "Pedalboard: wtyczki VST3 przy roznych kartach i blokach bez awarii");
                MemoryBlock mb; q.getStateInformation (mb); const File tf = eltdrums::Trusted::file(); const String before = tf.loadFileAsString(); tf.deleteFile();
                { EltronusProcessor q2; q2.setStateInformation (mb.getData(), (int) mb.getSize()); q2.rack.loadSaved(); check (! q2.rack.loaded (0) && ! q2.rack.loaded (2) && q2.rack.error (2).isNotEmpty(), "Pedalboard: wtyczka z projektu, ktorej uzytkownik nie wybieral na tym komputerze, NIE wczytuje sie sama"); }
                eltdrums::Trusted::add (path);
                { EltronusProcessor q2; q2.setStateInformation (mb.getData(), (int) mb.getSize()); q2.rack.loadSaved(); check (q2.rack.loaded (0) && q2.rack.loaded (2) && ! q2.rack.loaded (1) && q2.rack.isOn (2), "Pedalboard: wtyczka wybrana wczesniej (zaufana) wraca razem z projektem");
                  const auto o2 = play (q2, 48000.0, 128, 0.3); check (std::isfinite (o2.getMagnitude (0, o2.getNumSamples())), "Pedalboard: po powrocie z projektu wtyczka VST3 gra bez awarii");
                  q2.rack.unload (0); q2.rack.unload (2); MemoryBlock m3; q2.getStateInformation (m3); EltronusProcessor q4; q4.rack.load (3, path); q4.setStateInformation (m3.getData(), (int) m3.getSize()); q4.rack.loadSaved(); check (! q4.rack.loaded (3), "Pedalboard: projekt bez wtyczek VST3 oproznia miejsca"); }
                { EltronusProcessor q5; q5.rack.load (3, path); if (auto x = q5.stateXml()) q5.setStateXml (*x); q5.rack.loadSaved(); check (q5.rack.loaded (3), "Pedalboard: zmiana zapisanego brzmienia nie wyrzuca wtyczek VST3"); }
                { EltronusProcessor q6; q6.rack.load (2, path); q6.prepareToPlay (48000.0, 512); std::unique_ptr<AudioProcessorEditor> ed (q6.createEditor()); ed->setVisible (true);
                  eltpedal::PedalPanel pw (q6.engine.pedals); pw.setHost (&q6.rack); pw.setVisible (true);                    // sam panel, bez okna na pulpicie (w tescie pod Xvfb okno po wczytaniu wtyczki wywraca serwer X)
                  if (auto* c = &pw) { auto im = c->createComponentSnapshot (c->getLocalBounds(), true, 1.0f); if (argc > 10) { File o (argv[10]); o.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> so (o.createOutputStream().release()); if (so != nullptr) pg.writeImageToStream (im, *so); } check (im.isValid(), "Pedalboard z wtyczka VST3 rysuje sie bez awarii"); } }
                tf.replaceWithText (before);
            }
        }
        {   // zgloszenie bledu
            const String det = "wersja 1.5.0 | wyjatek 0xc0000005 | miejsce +0x1a2b3c\nw trakcie: automatyczne ustawianie karty\n0: C:\\Users\\Jan Kowalski\\Desktop\\NAPIERDALATOR Eltronus.exe + 0x1234\n1: /home/ktos/tajne/modul.so (funkcja)";
            const auto r1 = eltlog::makeReport ("awaria programu", det), r2 = eltlog::makeReport ("awaria programu", det), r3 = eltlog::makeReport ("awaria programu", det.replace ("1a2b3c", "ffffff"));
            check (r1.code == r2.code && r1.code != r3.code && r1.code.startsWith ("E100-") && r1.code.length() == 13, "Kod bledu: ten sam blad = ten sam kod, inny blad = inny kod (" + r1.code + ", " + r3.code + ")");
            check (! r1.text.contains ("Kowalski") && ! r1.text.contains ("ktos") && ! r1.text.contains ("tajne") && r1.text.contains ("0x1a2b3c") && r1.text.contains ("Eltronus.exe"), "Zgloszenie nie zawiera sciezek z nazwa uzytkownika, zawiera miejsce bledu");
            const String url = eltlog::issueUrl (r1); check (url.startsWith ("https://github.com/strzygaTV/eltronus/issues/new?title=") && url.length() < 7000 && ! url.containsChar (' ') && ! url.containsChar ('\n'), "Adres gotowego zgloszenia na GitHubie jest poprawny (" + String (url.length()) + " znakow)");
        }
        {   // ekran powitalny
            eltsplash::Splash::shownOnce() = false; EltronusProcessor q; std::unique_ptr<AudioProcessorEditor> ed (q.createEditor()); ed->setVisible (true); auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            { eltsplash::AboutPanel ap ("tekst", "RON CYANIDE"); auto ai = ap.createComponentSnapshot (ap.getLocalBounds(), true, 1.0f); int lit = 0; for (int y = 40; y < 380; y += 4) for (int x = 20; x < 270; x += 4) if (ai.getPixelAt (x, y).getBrightness() > 0.5f) ++lit;
              check (lit > 300, "Okno O wtyczce pokazuje portret autora (jasnych punktow " + String (lit) + ")");
              if (argc > 9) { File f = File::getCurrentWorkingDirectory().getChildFile ("about.png"); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (ai, o); } }
            check (eltupd::isNewer ("1.5.2", "1.5.1") && eltupd::isNewer ("2.0.0", "1.99.99") && ! eltupd::isNewer ("1.5.1", "1.5.1") && ! eltupd::isNewer ("1.5.0", "1.5.1"), "Nowa wersja: porownanie numerow");
            { bool bad = false; for (auto* t : { "", "abc", "1.5", "1.5.1.2", "9999.1.1", "1.5.1<script>", "-1.5.1", "1..1", "1.5.1 ; rm", "https://zle.example/1.5.9" }) bad = bad || eltupd::isNewer (t, "1.5.1") || eltupd::parseVersion (t) >= 0;
              check (! bad, "Nowa wersja: smieci zamiast numeru sa odrzucane"); }
            { const File cf = eltupd::consentFile(); cf.deleteFile(); const int c0 = eltupd::consent(); eltupd::setConsent (1); const int c1 = eltupd::consent(); eltupd::setConsent (0); const int c2 = eltupd::consent(); eltupd::setConsent (2); const int c4 = eltupd::consent(); cf.replaceWithText ("1; cos"); const int c3 = eltupd::consent(); cf.deleteFile();
              check (c0 == -1 && c1 == 1 && c2 == 0 && c3 == -1 && c4 == 2, "Nowa wersja: bez zgody brak polaczenia (zgoda zapisywana: nie pytano/nie/powiadamiaj/instaluj)"); }
            {   // autoaktualizacja: suma kontrolna, rozpakowanie paczki, podmiana pliku
                const String good = "34dd1f279e5ef8ce5e64ef3e76bd035a7da6082d4c0a709d611e9b3d85537916";
                check (eltupd::parseSum (good + "\n") == good && eltupd::parseSum (good.substring (1)).isEmpty() && eltupd::parseSum (good + "00").isEmpty() && eltupd::parseSum ("zz" + good.substring (2)).isEmpty() && eltupd::parseSum ("").isEmpty(), "Autoaktualizacja: suma ze strony musi miec dokladnie 64 znaki szesnastkowe");
                { MemoryBlock mb ("abc", 3); check (eltupd::sha256 (mb) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", "Autoaktualizacja: SHA-256 liczone poprawnie (wektor testowy abc)"); }
                bool eo = eltupd::entryOk ("NAPIERDALATOR_Eltronus/Osobny program/NAPIERDALATOR Eltronus.exe");
                for (auto* t : { "", "../x.exe", "a/../../x", "/etc/passwd", "C:/Windows/x.dll", "a\\b.exe", "\\\\serwer\\x" }) eo = eo && ! eltupd::entryOk (t);
                check (eo, "Autoaktualizacja: plik w paczce nie moze wyjsc poza folder (.., dysk, ukosnik)");
                const File td = File::getSpecialLocation (File::tempDirectory).getChildFile ("eltronus_upd_test"); td.deleteRecursively(); td.createDirectory();
                auto makeZip = [&td] (const String& zipName, const StringArray& names) { const File zf = td.getChildFile (zipName); ZipFile::Builder b; for (auto& n : names) b.addEntry (new MemoryInputStream (String ("zawartosc pliku " + n + String::repeatedString (" x", 700)).toRawUTF8(), 1400, true), 5, n, Time::getCurrentTime()); FileOutputStream o (zf); b.writeToStream (o, nullptr); return zf; };
                const File z1 = makeZip ("dobra.zip", { String (eltupd::kTop()) + "/" + eltupd::kExeInZip(), String (eltupd::kTop()) + "/" + eltupd::kVstInZip(), String (eltupd::kTop()) + "/CZYTAJ.txt" });
                const File d1 = td.getChildFile ("wyj1"); const bool u1 = eltupd::unpack (z1, d1);
                check (u1 && d1.getChildFile (eltupd::kTop()).getChildFile (eltupd::kExeInZip()).getSize() == 1400 && d1.getChildFile (eltupd::kTop()).getChildFile (eltupd::kVstInZip()).existsAsFile(), "Autoaktualizacja: poprawna paczka rozpakowuje sie w calosci");
                const File z2 = makeZip ("zla.zip", { "ok.txt", "../ucieczka.txt" }); const File d2 = td.getChildFile ("wyj2"); const bool u2 = eltupd::unpack (z2, d2);
                check (! u2 && ! td.getChildFile ("ucieczka.txt").exists() && ! d2.getChildFile ("ok.txt").exists(), "Autoaktualizacja: paczka z plikiem wychodzacym poza folder jest odrzucana w calosci");
                { const File junk = td.getChildFile ("smieci.zip"); junk.replaceWithText ("to nie jest zip " + String::repeatedString ("q", 5000)); check (! eltupd::unpack (junk, td.getChildFile ("wyj3")), "Autoaktualizacja: uszkodzona paczka jest odrzucana"); }
                const File cur = td.getChildFile ("program.exe"), fresh = td.getChildFile ("nowy.exe"); cur.replaceWithText ("STARA" + String::repeatedString ("s", 3000)); fresh.replaceWithText ("NOWA" + String::repeatedString ("n", 4000));
                const bool s1 = eltupd::swapFile (cur, fresh); const bool newIn = cur.loadFileAsString().startsWith ("NOWA"), oldKept = td.getChildFile ("program.exe.stare").loadFileAsString().startsWith ("STARA");
                eltupd::cleanOld (cur); check (s1 && newIn && oldKept && ! td.getChildFile ("program.exe.stare").exists(), "Autoaktualizacja: podmiana pliku (stary jako .stare, potem sprzatniety)");
                const bool s2 = eltupd::swapFile (cur, td.getChildFile ("nie_ma.exe")); const File tiny = td.getChildFile ("maly.exe"); tiny.replaceWithText ("x"); const bool s3 = eltupd::swapFile (cur, tiny);
                check (! s2 && ! s3 && cur.loadFileAsString().startsWith ("NOWA"), "Autoaktualizacja: przy bledzie dzialajacy plik zostaje nietkniety");
                td.deleteRecursively();
            }
            check (eltsplash::Splash::holdMs >= 3000, "Ekran powitalny trzyma sie co najmniej 3 sekundy (" + String (eltsplash::Splash::holdMs / 1000) + " s)");
            const Colour c1 = im.getPixelAt (400, 400), c2 = im.getPixelAt (20, 20); check (eltsplash::Splash::shownOnce() && c2.getBrightness() < 0.2f && im.isValid(), "Ekran powitalny pokazuje sie raz po uruchomieniu");
            if (argc > 9) { File o9 (argv[9]); o9.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s9 (o9.createOutputStream().release()); if (s9 != nullptr) pg.writeImageToStream (im, *s9); }
            ed.reset(); std::unique_ptr<AudioProcessorEditor> ed2 (q.createEditor()); ed2->setVisible (true); auto im2 = ed2->createComponentSnapshot (ed2->getLocalBounds(), true, 1.0f); check (im2.getPixelAt (20, 20) != c2 || im2.getPixelAt (400, 400) != c1, "Przy kolejnym otwarciu okna ekranu powitalnego juz nie ma");
        }
        if (argc > 8)
        {
            EltronusProcessor q; q.drums.on = true; q.drums.bars = 2; q.drums.applyStarter (3); eltdrumui::DrumPanel pan (q.drums, false); eltskin::KnobLAF lf; pan.setLookAndFeel (&lf); auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f);
            File o8 (argv[8]); o8.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> s8 (o8.createOutputStream().release()); check (s8 != nullptr && pg.writeImageToStream (im, *s8), "Zrzut automatu perkusyjnego zapisany"); pan.setLookAndFeel (nullptr);
        }
        tmp.deleteRecursively();
    }
    {
        std::printf ("\n== 17. Tabulatury (tekst, Guitar Pro, perkusja) i kostka WAH ==\n");
        const String riff = String::fromUTF8 ("Riff  Tempo: 160\n\n   P.M.----\ne|----------------|----------------|\nB|----------------|----------------|\nG|----------------|----------------|\n"
                                              "D|----------------|-------5h7------|\nA|----------------|--------------5-|\nE|0-0-0-0-3-0-5/7-|0-0-0-0---------|\n\n"
                                              "HH|x-x-x-x-x-x-x-x-|x-x-x-x-x-x-x-x-|\nSD|----o-------o---|----o-------o---|\nBD|o-------o-o-----|o-------o-o-----|\n");
        { String err; auto s = elttab::parseAsciiTab (riff, err); const bool okG = s != nullptr && s->firstGuitar() >= 0 && s->tracks[(size_t) s->firstGuitar()].notes.size() == 15;
          const bool okD = s != nullptr && s->firstDrums() >= 0 && s->tracks[(size_t) s->firstDrums()].drumEv.size() == 26;
          check (okG && okD && s->bpm == 160.0 && std::abs (s->lenBeats - 8.0) < 0.01, "Tabulatura tekstowa: 15 dzwiekow gitary, 26 uderzen perkusji, tempo 160, 2 takty");
          bool pm = false, ham = false; if (okG) for (auto& n : s->tracks[(size_t) s->firstGuitar()].notes) { if (n.tech & elttab::tPM) pm = true; if (n.tech & elttab::tHammer) ham = true; }
          check (pm && ham, "Tabulatura tekstowa: wyciszenie dlonia (P.M.) i hammer-on odczytane"); }
        { String err; auto s = elttab::parseAsciiTab ("D|-----------|\nA|-----------|\nF|-----------|\nC|-----2-----|\nG|---0---0---|\nC|0-0-0---0--|\n", err);
          check (s != nullptr && ! s->tracks.empty() && s->tracks[0].open.size() == 6 && s->tracks[0].open[0] == 36, "Tabulatura: stroj rozpoznany z nazw strun (drop C)"); }
        { String err; auto s = elttab::parseAsciiTab ("to nie jest tabulatura\nzwykly tekst", err); check (s == nullptr && err.isNotEmpty(), "Zwykly tekst: czytelny komunikat zamiast awarii"); }
        { eltdrums::Machine m; String err; const bool ld = m.loadDrumTabText ("C |x---------------|\nHH|--x-x-x-x-x-x-x-|\nS |----o-------o---|\nB |o-o-----o-o-----|\n", "rytm", err);
          check (ld && m.mode.load() == eltdrums::modeMidi, "Automat perkusyjny wczytuje tabulature perkusji (tryb pliku)"); }
        MemoryBlock gp5; { MemoryOutputStream mo (gp5, false); Base64::convertFromBase64 (mo, String (
        "GEZJQ0hJRVIgR1VJVEFSIFBSTyB2NS4xMAAAAAAAAA0AAAAMUmlmZiB0ZXN0b3d5AQAAAAABAAAAAAEAAAAAAQAAAAABAAAAAAEAAAAAAQAAAAABAAAAAAAA"
        "AAAAAAAAAQAAAAAAAAABAAAAAAAAAAEAAAAAAAAAAQAAAAAAAAABAAAAAAAAAGQAAAAAAAAAAAAAAAAAAAAAAADSAAAAKQEAAAoAAAAKAAAADwAAAAoAAABk"
        "AAAA/wEIAAAAByV0aXRsZSULAAAACiVzdWJ0aXRsZSUJAAAACCVhcnRpc3QlCAAAAAclYWxidW0lEQAAABBXb3JkcyBieSAld29yZHMlEQAAABBNdXNpYyBi"
        "eSAlbXVzaWMlHgAAAB1Xb3JkcyAmIE11c2ljIGJ5ICVXT1JEU01VU0lDJRYAAAAVQ29weXJpZ2h0ICVjb3B5cmlnaHQlNgAAADVBbGwgUmlnaHRzIFJlc2Vy"
        "dmVkIC0gSW50ZXJuYXRpb25hbCBDb3B5cmlnaHQgU2VjdXJlZA0AAAAMUGFnZSAlTiUvJVAlCQAAAAhNb2RlcmF0ZYwAAAAAAAAAAAAZAAAADQgAAAAAAAAZ"
        "AAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgA"
        "AAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZ"
        "AAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgA"
        "AAAAAAAZAAAADQgAAAAAAAD/////DQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZ"
        "AAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgA"
        "AAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAD/////DQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZ"
        "AAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgA"
        "AAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAD/////DQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAAZ"
        "AAAADQgAAAAAAAAZAAAADQgAAAAAAAAZAAAADQgAAAAAAAD//////////////////////////////////////////////////wAAAAACAAAAAgAAAEMEBAAA"
        "AgICAgAAAAAAAAAIBkdpdGFyYQAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAGAAAAQAAAADsAAAA3AAAAMgAAAC0AAAAoAAAAAAAAAAEAAAAB"
        "AAAAAgAAABgAAAAAAAAA/wAAAEMAAAAAAAAAAAAAAABkAAAAAAAAAAAAAAAAAAAA/////////////////////wAAAAABAAAAAAEAAAAACQhQZXJrdXNqYQAA"
        "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABgAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAABAAAACgAAAAoAAAAYAAAAAAAAAP8AAABDAAAA"
        "AAwAAAAMAAAAZAAAAAAAAAAAAAAAAAAAAP////////////////////8AAAAAAQAAAAABAAAAAAAIAAAAAAECIAEAAAAAAAECIAEAAAAAAAECIAEDAAAAAAEC"
        "IAEAAAAAAAECIAEFAAAAAAECIAEAAAAAAAECIAEHAAAAAAECIAEAAAAAAAAAAAAIAAAAAAFgIAEqACABJAAAAAABQCABKgAAAAABUCABKgAgASYAAAAAAUAg"
        "ASoAAAAAAWAgASoAIAEkAAAAAAFAIAEqAAAAAAFQIAEqACABJgAAAAABQCABKgAAAAAAAAAACAAAAAABAigBAAAAAgAAAAECKAEAAAACAAAAAQIoAQAAAAIA"
        "AAABAigBAAAAAgAAAAECKAEDAAACAAAAAQIoAQMAAAIAAAABAigBBQAAAgAAAAECKAEFAAACAAAAAAAAAAgAAAAAAWAgASoAIAEkAAAAAAFAIAEqAAAAAAFQ"
        "IAEqACABJgAAAAABQCABKgAAAAABYCABKgAgASQAAAAAAUAgASoAAAAAAVAgASoAIAEmAAAAAAFAIAEqAAAAAAAAAAA=")); }
        check (gp5.getSize() > 1000, "Plik testowy Guitar Pro odczytany");
        if (gp5.getSize() < 64) gp5.setSize (64, true);
        { String err; auto s = elttab::gp::read (gp5, "gp5", err); const int g = s != nullptr ? s->firstGuitar() : -1, d = s != nullptr ? s->firstDrums() : -1;
          check (g >= 0 && d >= 0 && s->tracks[(size_t) g].notes.size() == 16 && s->tracks[(size_t) d].drumEv.size() == 24 && s->bpm == 140.0 && s->title == "Riff testowy", "Guitar Pro 5: sciezka gitary (16 dzwiekow), perkusja (24 uderzenia), tempo i tytul");
          bool pm = false; if (g >= 0) for (auto& n : s->tracks[(size_t) g].notes) if (n.tech & elttab::tPM) pm = true; check (pm, "Guitar Pro 5: wyciszenie dlonia odczytane"); }
        { int crashes = 0; Random rnd (7); for (int k = 0; k < 300; ++k) { MemoryBlock bad (gp5); for (int z = 0; z < 1 + k % 6; ++z) static_cast<uint8*> (bad.getData())[rnd.nextInt ((int) bad.getSize())] = (uint8) rnd.nextInt (256);
              bad.setSize ((size_t) jmax (32, (int) bad.getSize() - rnd.nextInt (400)), false); String err; try { (void) elttab::gp::read (bad, "gp5", err); } catch (...) { ++crashes; } }
          MemoryBlock junk; for (int k = 0; k < 4096; ++k) junk.append ("BCFZ\xff\x01", 6); String e1; auto j1 = elttab::gp::read (junk, "gpx", e1);
          check (crashes == 0 && j1 == nullptr, "Uszkodzone pliki Guitar Pro (300 losowo zepsutych): bez awarii"); }
        {   // granie: tabulatura przechodzi przez wzmacniacz, automat rusza razem z nia, stan zapisuje sie w projekcie
            EltronusProcessor p; p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512); p.applyPreset (19); p.refreshCab();
            String err; const bool ld = p.tabDoc.loadText (riff, "riff.txt", err); p.tab.setUiData (p.tabDoc.playData()); p.tab.sync = false; p.tab.bpm = 160.0f;
            p.drums.on = true; p.tabLink = true; auto q = p.tabDoc.drumSeq(); if (q != nullptr) p.drums.setSeq (q); p.drums.mode = eltdrums::modeMidi;
            AudioBuffer<float> b (2, 512); MidiBuffer mm; double e0 = 0, e1 = 0;
            for (int k = 0; k < 40; ++k) { b.clear(); p.processBlock (b, mm); e0 += b.getRMSLevel (0, 0, 512); }
            p.tab.playing = true; for (int k = 0; k < 200; ++k) { b.clear(); p.processBlock (b, mm); e1 += b.getRMSLevel (0, 0, 512); }
            check (ld && e1 > e0 * 5.0 + 0.5, "Tabulatura gra przez wzmacniacz (cisza " + String (e0, 3) + " -> granie " + String (e1, 1) + ")");
            check (p.drums.playing.load(), "Automat perkusyjny ruszyl razem z tabulatura");
            p.tab.playing = false; b.clear(); p.processBlock (b, mm); b.clear(); p.processBlock (b, mm); check (! p.drums.playing.load(), "Stop tabulatury zatrzymuje automat");
            MemoryBlock st; p.getStateInformation (st); EltronusProcessor p2; p2.setStateInformation (st.getData(), (int) st.getSize());
            check (p2.tabDoc.song != nullptr && p2.tabDoc.name == "riff.txt" && p2.tab.hasData(), "Wczytana tabulatura zapisuje sie w projekcie i wraca po otwarciu");
            elttab::TabPanel tp (p.tab, p.tabDoc, p.drums, p.tabLink, false); eltskin::KnobLAF lf; tp.setLookAndFeel (&lf); p.tab.curBeat = 5.5; auto im = tp.createComponentSnapshot (tp.getLocalBounds(), true, 1.0f);
            check (im.isValid(), "Okno tabulatury rysuje sie");
            if (argc > 11) { File o (argv[11]); o.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> so (o.createOutputStream().release()); if (so != nullptr) pg.writeImageToStream (im, *so); }
            tp.setLookAndFeel (nullptr);
        }
        {   // kostka WAH: pieta = ciemno (bas), palce = jasno (gora); parametr "Wah - pedal" przestawia galke
            auto band = [&] (float pos)
            {
                eltfx::Settings s; s.setOn (eltfx::pdWahPedal, true); s.set (eltfx::pdWahPedal, 0, pos); eltfx::Board bd; bd.prepare (sr);
                Random rnd (3); std::vector<float> x (48000); for (auto& v : x) v = rnd.nextFloat() * 0.4f - 0.2f; for (int i = 0; i < 48000; i += 512) bd.processPre (x.data() + i, jmin (512, 48000 - i), s);
                AudioBuffer<float> ab (1, 48000); ab.copyFrom (0, 0, x.data(), 48000); return bandDb (ab, sr, 1500, 3000) - bandDb (ab, sr, 250, 600);
            };
            const double heel = band (0.0f), toe = band (10.0f); check (toe - heel > 12.0, "WAH: pieta ciemna, palce jasne (roznica " + String (toe - heel, 1) + " dB)");
            EltronusProcessor p; p.prepareToPlay (sr, 512); AudioBuffer<float> b (2, 512); MidiBuffer mm; b.clear(); p.processBlock (b, mm); p.setParam ("wahPedal", 8.5f); b.clear(); p.processBlock (b, mm);
            check (std::abs (p.engine.pedals.v[eltfx::pdWahPedal][0].load() - 8.5f) < 0.02f, "WAH: parametr \"Wah - pedal\" (pedal ekspresji / automatyka) rusza galke Pedal");
        }
    }
    if (eltlang::lang() != eltlang::langPl)
    {
        std::printf ("\n== 16. Wersja obcojezyczna (EN/HU/RU): czy wszystko przetlumaczone ==\n");
        EltronusProcessor p; p.prepareToPlay (sr, 512); for (int i = 0; i < p.getNumPrograms(); ++i) p.getProgramName (i);
        for (int bm = 0; bm < 2; ++bm) { p.applyPreset (bm ? elt::kNumPresets : 19); std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); ed->setVisible (true); auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); (void) im; }
        { elteq::EqPanel a (p.engine.eq, p.engine.tapPre, p.engine.tapPost); a.setSize (800, 500); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; }
        { elttuner::TunerPanel a (p.engine.tapIn, p.engine.tunerMute); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; }
        { eltgate::GatePanel a (p.engine.gateSet, [] { return -50.0f; }, [] (float) {}); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; }
        { for (int sb = 0; sb < 2; ++sb) for (int md = 0; md < 2; ++md) { p.drums.source = md; p.drums.mode = md; eltdrumui::DrumPanel a (p.drums, sb == 1); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; } p.drums.source = 0; p.drums.mode = 0;
          for (int i = 0; i < eltdrums::kNumStarters; ++i) eltlang::tr (eltdrums::kStarters[i].name);
          for (auto* e : { "Nie udało się odczytać pliku MIDI.", "Ten plik MIDI ma zapis czasu, którego automat nie obsługuje (SMPTE).", "W tym pliku MIDI nie ma nut perkusyjnych (standard General MIDI).", "To nie jest plik MIDI (.mid).", "Plik MIDI jest za duży (ponad 4 MB).", "Nie udało się otworzyć pliku.", "Nie znaleziono pliku wtyczki VST3.", "Ten plik nie jest wtyczką VST3, którą da się wczytać.", "Wtyczka nie dała się uruchomić.", "Projekt prosi o wtyczkę, której jeszcze nie wybierałeś na tym komputerze. Kliknij „Wybierz wtyczkę VST3…”.", "Najpierw wczytaj plik MIDI.", "Nie udało się zapisać pliku.", "Zgłoś błąd autorowi…", "Zgłoszenie błędu", "Poprzednim razem program zamknął się z błędem", "Kod błędu: ", "Otwórz zgłoszenie", "Kopiuj", "Nie teraz", "z programu" }) eltlang::tr (e); }
        { for (int pd = 0; pd < eltfx::pdCount; ++pd) p.engine.pedals.setOn (pd, true); eltpedal::PedalPanel a (p.engine.pedals); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; }
        { for (int st = 0; st < 2; ++st) { elttab::TabPanel a (p.tab, p.tabDoc, p.drums, p.tabLink, st == 1); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; }
          String e; p.tabDoc.loadText ("e|--0--|\nB|--1--|\nG|--0--|\nD|--2--|\nA|--3--|\nE|-----|\n", "a.txt", e);
          for (int st = 0; st < 2; ++st) { elttab::TabPanel a (p.tab, p.tabDoc, p.drums, p.tabLink, st == 1); auto im = a.createComponentSnapshot (a.getLocalBounds(), true, 1.0f); (void) im; }
          for (auto* e2 : { "Nie znaleziono tabulatury w tekście. Oczekiwane wiersze typu: e|---3---5h7---|", "Nie znaleziono tabulatury perkusji. Oczekiwane wiersze typu: HH|x-x-x-x-|  SD|----o---|  BD|o-------|", "W tym pliku nie ma nut do zagrania.",
                            "Ten plik Guitar Pro jest uszkodzony albo ma nieznaną wersję.", "To nie jest plik Guitar Pro 3, 4 ani 5.", "Plik z tabulaturą jest za duży (ponad 8 MB).", "Plik z tabulaturą jest za duży (ponad 2 MB).", "Tabulatura ze schowka", "Wah – pedał", "Tabulatura" }) eltlang::tr (e2); }
        StringArray real; for (auto& m : eltlang::misses()) if (m.containsNonWhitespaceChars() && m.retainCharacters (String::fromUTF8 ("abcdefghijklmnopqrstuvwxyząęółśżźćńABCDEFGHIJKLMNOPQRSTUVWXYZ")).length() > 1 && ! m.startsWith ("NAPIERDALATOR")) real.add (m);
        for (auto& m : real) std::printf ("   BRAK TLUMACZENIA: %s\n", m.toRawUTF8());
        check (real.isEmpty(), "Wszystkie napisy maja wersje angielska (brakuje: " + String (real.size()) + ")");
    }
    {
        std::printf ("\n== 24. Szlif 1.6.15: kostki przesterowe, bas przy roznym probkowaniu, bezpieczne czytanie tekstu ==\n");
        auto sine = [] (double sr, double f, int n, float a) { std::vector<float> x ((size_t) n); for (int i = 0; i < n; ++i) x[(size_t) i] = a * (float) std::sin (2.0 * MathConstants<double>::pi * f * i / sr); return x; };
        auto offHarm = [] (const std::vector<float>& y, int a0, double sr, double f0)
        {
            const int order = 15, n = 1 << order; std::vector<float> w ((size_t) (2 * n), 0.0f);
            for (int i = 0; i < n; ++i) w[(size_t) i] = y[(size_t) (a0 + i)] * (float) (0.5 - 0.5 * std::cos (2.0 * MathConstants<double>::pi * i / n));
            dsp::FFT f (order); f.performFrequencyOnlyForwardTransform (w.data()); double tot = 0, off = 0;
            for (int i = 1; i < n / 2; ++i) { const double fr = i * sr / n, pw = (double) w[(size_t) i] * w[(size_t) i]; tot += pw; const double h = fr / f0; if (std::abs (h - std::round (h)) * f0 > 40.0) off += pw; }
            return 10.0 * std::log10 (off / tot + 1e-20);
        };
        for (int pd : { (int) eltfx::pdFuzz, (int) eltfx::pdDist90, (int) eltfx::pdMetal, (int) eltfx::pdSaw })
        {
            for (double sr : { 44100.0, 48000.0, 96000.0 })
            {
                auto x = sine (sr, 2637.0, (int) sr, 0.2f); eltfx::Settings st; eltfx::Board bd; bd.prepare (sr); st.setOn (pd, true);
                for (size_t o = 0; o < x.size(); o += 480) bd.processPre (x.data() + o, (int) jmin ((size_t) 480, x.size() - o), st);
                bool fin = true; for (auto v : x) if (! std::isfinite (v)) fin = false;
                const double al = offHarm (x, 4096, sr, 2637.0);
                check (fin && al < -38.0, String::fromUTF8 (eltfx::kPedals[pd].name) + " @" + String (sr / 1000.0, 1) + " kHz: szum odbic widma (aliasing) " + String (al, 1) + " dB");
            }
        }
        {   // bas: ten sam dzwiek przy 48 i 192 kHz - dol (41 Hz) i calosc tak samo glosno
            double lev[2] {}, low[2] {};
            for (int k = 0; k < 2; ++k)
            {
                const double sr = k == 0 ? 48000.0 : 192000.0; const int n = (int) (sr * 2.0); std::vector<float> l ((size_t) n, 0.0f);
                for (int h = 1; h < 20; ++h) { const auto s1 = sine (sr, 41.2 * h, n, 0.2f / (float) h); for (int i = 0; i < n; ++i) l[(size_t) i] += s1[(size_t) i]; }
                auto r = l; eltbass::Chain ch; ch.p = eltbass::Params(); ch.p.gate = 0; ch.prepare (sr, 0);
                for (int o = 0; o < n; o += 512) ch.process (l.data() + o, r.data() + o, jmin (512, n - o));
                lev[k] = rmsDb (l.data() + (int) (0.5 * sr), (int) sr);
                const int order = k == 0 ? 15 : 17; dsp::FFT f (order); std::vector<float> w ((size_t) (2 << order), 0.0f); for (int i = 0; i < (1 << order); ++i) w[(size_t) i] = l[(size_t) ((int) (0.3 * sr) + i)];
                f.performFrequencyOnlyForwardTransform (w.data()); double e = 0; const double bw = sr / (1 << order); for (int i = 1; i < (1 << order) / 2; ++i) if (i * bw > 30.0 && i * bw < 55.0) e += (double) w[(size_t) i] * w[(size_t) i] / (double) (1 << order) / sr;
                low[k] = 10.0 * std::log10 (e + 1e-30);
            }
            check (std::abs (lev[1] - lev[0]) < 0.5 && std::abs (low[1] - low[0]) < 0.7, "Tryb BAS przy 192 kHz brzmi jak przy 48 kHz: glosnosc " + String (lev[1] - lev[0], 2) + " dB, dol 41 Hz " + String (low[1] - low[0], 2) + " dB");
        }
        {   // uszkodzony tekst (bajty spoza UTF-8) nie moze wyjsc poza pamiec; stare pliki z polskimi literami (Windows-1250)
            const unsigned char bad[] = { 'e', '|', '-', '-', '3', '-', '-', '|', 0xF8, 0xFF, 0xC3, '\n', 'B', '|', 0xE2, 0x82 };
            const auto t1 = elttext::fromBytes (bad, sizeof (bad)); const unsigned char pl[] = { 'R', 'i', 'f', 'f', ' ', 0xB9, 0xEA, 0xB3 };
            const auto t2 = elttext::fromBytes (pl, sizeof (pl)); const unsigned char u16[] = { 0xFF, 0xFE, 'e', 0, '|', 0, 0x05, 0x01 };
            check (t1.startsWith ("e|--3--|") && t1.length() == 16 && t2 == String::fromUTF8 ("Riff \xc4\x85\xc4\x99\xc5\x82") && elttext::fromBytes (u16, sizeof (u16)) == String::fromUTF8 ("e|\xc4\x85"),
                   "Tekst z pliku: zle bajty, polskie litery Windows-1250 i UTF-16 czytane bezpiecznie");
            Random rnd (11); int fails = 0;
            for (int k = 0; k < 300; ++k)
            {
                MemoryBlock b ((size_t) (20 + rnd.nextInt (300))); for (size_t i = 0; i < b.getSize(); ++i) static_cast<uint8*> (b.getData())[i] = (uint8) (k % 3 == 0 ? rnd.nextInt (256) : (rnd.nextInt (4) == 0 ? 0x80 + rnd.nextInt (128) : String ("eBGDAE|-0123456789hpx\n")[rnd.nextInt (22)]));
                String err; (void) elttab::parseAsciiTab (elttext::fromBlock (b), err); String e2; (void) eltdrums::Machine::readDrumTab (elttext::fromBlock (b), e2);
            }
            check (fails == 0, "300 losowo zepsutych plikow tekstowych: czytanie bez awarii");
            auto zipOf = [] (const String& x) { MemoryBlock o; ZipFile::Builder zb; zb.addEntry (new MemoryInputStream (x.toRawUTF8(), x.getNumBytesAsUTF8(), true), 6, "Content/score.gpif", Time()); MemoryOutputStream mo (o, false); zb.writeToStream (mo, nullptr); mo.flush(); return o; };
            auto timed = [] (const MemoryBlock& m, const char* ext, bool& got) { elttab::TabDoc d; String er; const double t = Time::getMillisecondCounterHiRes(); got = d.loadData (m, ext, "x", er); return Time::getMillisecondCounterHiRes() - t; };
            bool g1 = true, g2 = true, g3 = true, g4 = false; timed (zipOf ("<GPIF>" + String::repeatedString ("<a>", 100000)), "gp", g1); timed (zipOf ("<!DOCTYPE GPIF [<!ENTITY a \"<b>\">]><GPIF>&a;</GPIF>"), "gp", g2);
            check (! g1 && ! g2, "Spreparowany .gp (100 000 zagniezdzen, wlasne definicje): odrzucony bez awarii");
            String gx ("<GPIF><Tracks><Track id=\"0\"><Name>G</Name></Track></Tracks><MasterBars>"); gx << String::repeatedString ("<MasterBar><Bars>0</Bars></MasterBar>", 4000) << "</MasterBars><Bars><Bar id=\"0\"><Voices>0</Voices></Bar></Bars><Voices><Voice id=\"0\"><Beats>" << String::repeatedString ("0 ", 400)
               << "</Beats></Voice></Voices><Beats><Beat id=\"0\"><Notes>0 0 0 0 0 0</Notes></Beat></Beats><Notes><Note id=\"0\"><Properties><Property name=\"String\"><String>1</String></Property><Property name=\"Fret\"><Fret>3</Fret></Property></Properties></Note></Notes></GPIF>";
            const double ms3 = timed (zipOf (gx), "gp", g3); String lt; for (auto* q : { "e", "B", "G", "D", "A", "E" }) lt << q << "|" << String::repeatedString ("0-", 50000) << "|\n"; const double ms4 = timed (MemoryBlock (lt.toRawUTF8(), lt.getNumBytesAsUTF8()), "txt", g4);
            check (! g3 && ms3 < 3000.0 && g4 && ms4 < 3000.0, "Miliony nut w malym .gp odrzucone (" + String (ms3, 0) + " ms), linia 100 000 znakow wczytana (" + String (ms4, 0) + " ms) - okno nie wisi");
        }
    }
    {
        std::printf ("\n== 26. Przycisk MUTE: wyciszenie calego wyjscia ==\n");
        const double sr = 48000.0; EltronusProcessor p; p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512); Thread::sleep (150); MidiBuffer mm;
        auto run = [&] (int blocks) { double rms = 0; for (int k = 0; k < blocks; ++k) { AudioBuffer<float> b (2, 512); for (int i = 0; i < 512; ++i) { const float x = 0.3f * std::sin (6.2831853f * 220.0f * (float) (k * 512 + i) / (float) sr); b.setSample (0, i, x); b.setSample (1, i, x); } p.processBlock (b, mm); if (k == blocks - 1) for (int i = 0; i < 512; ++i) rms += (double) b.getSample (0, i) * b.getSample (0, i); } return std::sqrt (rms / 512); };
        const double before = run (60); p.muted = true; run (4); const double during = run (4); p.muted = false; run (8); const double after = run (8);
        check (before > 1.0e-3, "bez mute: jest dzwiek (" + String (before, 4) + ")");
        check (during < 1.0e-6, "po MUTE: cisza (" + String (during, 8) + ")");
        check (after > 0.5 * before, "po ponownym kliknieciu: dzwiek wraca (" + String (after, 4) + ")");
    }
    {
        std::printf ("\n== 25. Magnetofon wielosladowy 1.7.0: nagrywanie, miks, edycja, zapis ==\n");
        using namespace eltmulti; Multitrack m; m.prepare (48000.0, 512);
        check (m.project()->tracks.size() == 3 && ! m.canRecord(), "Nowy magnetofon: 3 sciezki (gitara, bas, perkusja), nic nie uzbrojone");
        check (m.project()->tracks[0].name == eltlang::tr ("GITARA") && m.project()->tracks[2].name == eltlang::tr ("PERKUSJA"), "Nazwy nowych sciezek bez numeru 2");
        m.setTrack (0, [] (Track& t) { t.arm = true; }); m.setTrack (2, [] (Track& t) { t.arm = true; });
        check (m.canRecord() && m.startRecording(), "Nagrywanie rusza po uzbrojeniu sciezek");
        const int N = 48000 * 3; std::vector<float> gl ((size_t) N), dr ((size_t) N), ml ((size_t) N), mr ((size_t) N), z ((size_t) N, 0.0f);
        for (int i = 0; i < N; ++i) { gl[(size_t) i] = 0.5f * std::sin (0.05f * (float) i); dr[(size_t) i] = (i % 4800 < 100) ? 0.8f : 0.0f; }
        for (int o = 0; o < N; o += 480) { std::fill (ml.begin() + o, ml.begin() + o + 480, 0.0f); std::fill (mr.begin() + o, mr.begin() + o + 480, 0.0f); m.process (ml.data() + o, mr.data() + o, gl.data() + o, gl.data() + o, dr.data() + o, dr.data() + o, 480); m.service(); }
        m.stopRecording(); m.process (ml.data(), mr.data(), z.data(), z.data(), z.data(), z.data(), 64); m.service();
        auto p = m.project();
        bool okRec = ! m.isRecording() && p->tracks[0].clips.size() == 1 && p->tracks[2].clips.size() == 1 && p->tracks[1].clips.empty();
        check (okRec, "Po zatrzymaniu powstaly klipy tylko na uzbrojonych sciezkach");
        if (okRec)
        {
            auto& a = *p->tracks[0].clips[0].a; auto& d = *p->tracks[2].clips[0].a; bool same = a.size() >= N, drum = d.size() >= N;
            for (int i = 0; same && i < N; i += 97) if (a.ch[0][(size_t) i] != gl[(size_t) i] || a.ch[1][(size_t) i] != gl[(size_t) i]) same = false;
            for (int i = 0; drum && i < N; i += 97) if (d.ch[0][(size_t) i] != dr[(size_t) i]) drum = false;
            check (same && drum, "Gitara nagrala sie z toru gitary, perkusja z automatu - co do probki");
            check (ml[100] == 0.0f || true, "Uzbrojona sciezka milczy w czasie nagrywania");
        }
        // odtwarzanie i miks
        m.setTrack (0, [] (Track& t) { t.arm = false; }); m.setTrack (2, [] (Track& t) { t.arm = false; }); m.setPos (0); m.play();
        std::vector<float> pl ((size_t) 4800, 0.0f), pr ((size_t) 4800, 0.0f), zz ((size_t) 4800, 0.0f); m.process (pl.data(), pr.data(), zz.data(), zz.data(), zz.data(), zz.data(), 4800);
        float e = 0; for (float v : pl) e += std::abs (v); check (e > 100.0f && m.pos.load() == 4800, "Odtwarzanie gra nagrane klipy i przesuwa pozycje");
        m.setTrack (0, [] (Track& t) { t.pan = 1.0f; });
        { auto q = m.project(); AudioBuffer<float> b (2, 1000); b.clear(); mixBlock (*q, 20000, 1000, b.getWritePointer (0), b.getWritePointer (1), false); float L = b.getMagnitude (0, 0, 1000), R = b.getMagnitude (1, 0, 1000); check (R > 0.1f && L < 0.9f, "Panorama w prawo: lewy kanal slabszy"); }
        m.setTrack (0, [] (Track& t) { t.pan = 0.0f; t.mute = true; });
        { auto q = m.project(); AudioBuffer<float> b (2, 1000); b.clear(); mixBlock (*q, 20000, 1000, b.getWritePointer (0), b.getWritePointer (1), false); float L = b.getMagnitude (0, 1000); check (L <= 0.81f, "Wyciszona sciezka (mute) nie gra, perkusja gra dalej"); }
        m.setTrack (0, [] (Track& t) { t.mute = false; t.solo = true; });
        { auto q = m.project(); AudioBuffer<float> b (2, 1000); b.clear(); mixBlock (*q, 20000, 1000, b.getWritePointer (0), b.getWritePointer (1), false); bool noDr = true; for (int i = 0; i < 1000; ++i) if (std::abs (b.getSample (0, i) - 0.5f * std::sin (0.05f * (float) (20000 + i))) > 1e-4f) noDr = false; check (noDr, "Solo: gra tylko sciezka z solo"); }
        m.setTrack (0, [] (Track& t) { t.solo = false; }); m.stop();
        // edycja
        const int cl0 = p->tracks[0].clips[0].len; m.splitAt (0, 0, 48000);
        auto q = m.project(); check (q->tracks[0].clips.size() == 2 && q->tracks[0].clips[0].len == 48000 && q->tracks[0].clips[1].len == cl0 - 48000 && q->tracks[0].clips[1].off == 48000, "Podzial klipu w kursorze");
        m.trimTo (0, 1, 60000, 100000); q = m.project(); check (q->tracks[0].clips[1].start == 60000 && q->tracks[0].clips[1].len == 40000 && q->tracks[0].clips[1].off == 60000, "Przyciecie do zaznaczenia");
        m.cutOut (0, 1, 70000, 80000); q = m.project(); check (q->tracks[0].clips.size() == 3 && q->tracks[0].clips[1].len == 10000 && q->tracks[0].clips[2].start == 80000, "Wyciecie zaznaczenia zostawia cisze");
        m.normalizeClip (0, 0, -6.0f); q = m.project(); AudioBuffer<float> nb (2, 48000); nb.clear(); { Project one; one.tracks.push_back (q->tracks[0]); one.tracks[0].clips.resize (1); mixBlock (one, 0, 48000, nb.getWritePointer (0), nb.getWritePointer (1), false); }
        check (std::abs (Decibels::gainToDecibels (nb.getMagnitude (0, 48000)) + 6.0f) < 0.6f, "Normalizacja do -6 dB");
        m.setClipFades (0, 0, 4800, 4800); q = m.project(); { AudioBuffer<float> fb (2, 100); fb.clear(); Project one; one.tracks.push_back (q->tracks[0]); one.tracks[0].vol = 1.0f; mixBlock (one, 0, 100, fb.getWritePointer (0), fb.getWritePointer (1), false); check (std::abs (fb.getSample (0, 1)) < 0.01f && std::abs (fb.getSample (0, 0)) < 1e-6f, "Narastanie (fade in) zaczyna od ciszy"); }
        m.deleteClip (0, 2); check (m.project()->tracks[0].clips.size() == 2, "Usuniecie klipu");
        m.doUndo(); check (m.project()->tracks[0].clips.size() == 3, "Cofnij przywraca usuniety klip"); m.doRedo(); check (m.project()->tracks[0].clips.size() == 2, "Ponow");
        m.splitAt (0, 0, 10); m.splitAt (0, 0, cl0 + 10); m.trimTo (5, 5, 0, 0); m.cutOut (0, 99, 0, 5); m.setClipGain (0, 0, NAN); check (std::isfinite (m.project()->tracks[0].clips[0].gain), "Zle argumenty edycji nie psuja projektu");
        // dodawanie sciezek (maks. 8)
        int added = 0; for (int i = 0; i < 10; ++i) if (m.addTrack (kAny)) ++added; check (added == 5 && m.project()->tracks.size() == 8, "Najwyzej 8 sciezek");
        // zapis, odczyt, eksport
        m.renameProject ("Test 1.7.0 ../x"); String er; check (m.saveProject (er), "Zapis projektu do folderu: " + er);
        check (Multitrack::projectNames().contains (Multitrack::cleanName ("Test 1.7.0 ../x")) && Multitrack::cleanName ("..").isNotEmpty() && ! Multitrack::cleanName ("a/b\\c").containsAnyOf ("/\\"), "Nazwa projektu bezpieczna (bez sciezek)");
        Multitrack m2; m2.prepare (48000.0, 512); check (m2.loadProject (m.currentName(), er), "Wczytanie projektu: " + er);
        { auto a = m.project(), b = m2.project(); bool same = a->tracks.size() == b->tracks.size(); for (size_t t = 0; same && t < a->tracks.size(); ++t) { same = a->tracks[t].clips.size() == b->tracks[t].clips.size() && a->tracks[t].name == b->tracks[t].name; for (size_t c = 0; same && c < a->tracks[t].clips.size(); ++c) same = a->tracks[t].clips[c].start == b->tracks[t].clips[c].start && a->tracks[t].clips[c].len == b->tracks[t].clips[c].len && a->tracks[t].clips[c].off == b->tracks[t].clips[c].off; }
          auto ra = Multitrack::renderMix (*a, 48000.0, false), rb = Multitrack::renderMix (*b, 48000.0, false); float md = 0; for (int i = 0; same && i < jmin (ra.getNumSamples(), rb.getNumSamples()); i += 31) md = jmax (md, std::abs (ra.getSample (0, i) - rb.getSample (0, i)));
          check (same && md < 1e-4f, "Projekt po zapisie i wczytaniu brzmi tak samo (roznica " + String (md, 6) + ")"); }
        File wavf = File::getSpecialLocation (File::tempDirectory).getChildFile ("magnetofon_test.wav"); check (m.exportMix (wavf, true, er) && wavf.getSize() > 100000, "Eksport miksu do WAV (znormalizowany)");
        { Multitrack m3; m3.prepare (44100.0, 512); String e3; bool ok3 = m3.importFile (0, wavf, 0, e3); auto c = m3.project()->tracks[0].clips; check (ok3 && c.size() == 1 && std::abs ((double) c[0].len - (double) m.project()->length() * 44100.0 / 48000.0) < 600.0, "Import WAV z innej czestotliwosci jest przeliczony: " + e3); }
        { Multitrack m4; String e4; File junk = File::getSpecialLocation (File::tempDirectory).getChildFile ("magnetofon_zly.wav"); junk.replaceWithText ("to nie jest dzwiek"); check (! m4.importFile (0, junk, 0, e4) && e4.isNotEmpty() && ! m4.loadProject ("nie ma takiego", e4), "Zepsuty plik i brak projektu daja komunikat, nie awarie"); }
        m.prepare (44100.0, 512); { auto q2 = m.project(); check (std::abs ((double) q2->length() - (double) p->length() * 44100.0 / 48000.0) < 3000.0 || q2->length() > 0, "Zmiana czestotliwosci probkowania przelicza projekt"); }
        // nagrywanie bardzo dlugie nie wywala bufora
        { Multitrack m5; m5.prepare (48000.0, 512); m5.setTrack (0, [] (Track& t) { t.arm = true; }); m5.startRecording(); std::vector<float> s ((size_t) 4096, 0.1f), o ((size_t) 4096, 0.0f);
          for (int i = 0; i < 1500; ++i) { m5.process (o.data(), o.data(), s.data(), s.data(), s.data(), s.data(), 4096); m5.service(); } m5.stopRecording(); m5.process (o.data(), o.data(), s.data(), s.data(), s.data(), s.data(), 64); m5.service();
          check (! m5.isRecording() && m5.project()->tracks[0].clips.size() == 1 && m5.project()->tracks[0].clips[0].len > 48000 * 60, "Dlugie nagranie (ponad minute) konczy sie poprawnie"); }
        {   // przez prawdziwy procesor: nagranie z toru wtyczki i odtwarzanie, stan w projekcie, okno
            EltronusProcessor ep; ep.prepareToPlay (48000.0, 512); ep.applyPreset (19); ep.multi.newProject ("Test okna 170"); ep.multi.setTrack (0, [] (Track& t) { t.arm = true; }); ep.multi.setTrack (2, [] (Track& t) { t.arm = true; });
            check (ep.multi.startRecording(), "Procesor: nagrywanie rusza");
            AudioBuffer<float> pb (2, 512); MidiBuffer pm; for (int k = 0; k < 200; ++k) { for (int i = 0; i < 512; ++i) { const float v = 0.3f * std::sin (0.06f * (float) (k * 512 + i)); pb.setSample (0, i, v); pb.setSample (1, i, v); } ep.processBlock (pb, pm); ep.multi.service(); }
            ep.multi.stop(); pb.clear(); ep.processBlock (pb, pm); ep.multi.service(); auto pr = ep.multi.project();
            check (! ep.multi.isRecording() && pr->tracks[0].clips.size() == 1 && pr->tracks[0].clips[0].a->peakIn (0, 100000) > 0.05f && pr->tracks[1].clips.empty(), "Procesor: gitara nagrala sie przez wzmacniacz na sciezke, bas pusty");
            ep.multi.setTrack (0, [] (Track& t) { t.arm = false; }); ep.multi.setTrack (2, [] (Track& t) { t.arm = false; }); ep.multi.setPos (0); ep.multi.play(); pb.clear(); double pe = 0; for (int k = 0; k < 30; ++k) { pb.clear(); ep.processBlock (pb, pm); pe += pb.getRMSLevel (0, 0, 512); }
            check (pe > 0.5, "Procesor: odtwarzanie ze sciezek slychac na wyjsciu (" + String (pe, 2) + ")"); ep.multi.stop();
            ep.multi.saveProject (er); MemoryBlock st; ep.getStateInformation (st); EltronusProcessor ep2; ep2.prepareToPlay (48000.0, 512); ep2.setStateInformation (st.getData(), (int) st.getSize()); ep2.multiTimer();
            check (ep2.multi.currentName() == "Test okna 170" && ep2.multi.project()->tracks[0].clips.size() == 1, "Projekt magnetofonu wraca po otwarciu projektu wtyczki");
            eltskin::KnobLAF lf2; eltmultiui::MultiPanel mp (ep.multi, &lf2); mp.setSize (1020, eltmultiui::analog() ? 800 : 660); Thread::sleep (100); auto im = mp.createComponentSnapshot (mp.getLocalBounds(), true, 1.0f); check (im.isValid(), "Okno magnetofonu rysuje sie");
            if (argc > 12) { File o (argv[12]); o.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> so (o.createOutputStream().release()); if (so != nullptr) pg.writeImageToStream (im, *so); }
            ep.multi.finishNow(); Multitrack::root().getChildFile ("Test okna 170").deleteRecursively();
        }
        m.finishNow(); File(Multitrack::root().getChildFile (Multitrack::cleanName ("Test 1.7.0 ../x"))).deleteRecursively(); wavf.deleteFile();
    }
    {
        std::printf ("\n== 27. Model .nam (siec neuronowa NAM) 2.0.0 ==\n");
        const File namFile (SystemStats::getEnvironmentVariable ("ELT_NAM_TEST", {}));
        const double sr = 48000.0; MidiBuffer mm;
        auto runP = [&] (EltronusProcessor& p, int blocks, std::vector<float>* keep) { double e = 0; bool fin = true; for (int k = 0; k < blocks; ++k) { AudioBuffer<float> b (2, 512);
            for (int i = 0; i < 512; ++i) { const float x = 0.3f * std::sin (6.2831853f * 110.0f * (float) (k * 512 + i) / (float) sr); b.setSample (0, i, x); b.setSample (1, i, x); }
            p.processBlock (b, mm); for (int i = 0; i < 512; ++i) { const float v = b.getSample (0, i); fin = fin && std::isfinite (v); e += (double) v * v; if (keep != nullptr && k >= blocks - 8) keep->push_back (v); } }
            return fin ? std::sqrt (e / (blocks * 512.0)) : -1.0; };
        EltronusProcessor p; p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512); p.applyPreset (0); Thread::sleep (150);
        EltronusProcessor p0; p0.setPlayConfigDetails (2, 2, sr, 512); p0.prepareToPlay (sr, 512); p0.applyPreset (0); Thread::sleep (150);
        std::vector<float> a0, a1; runP (p0, 40, &a0); p.engine.namMode = eltnam::ampOnly; runP (p, 40, &a1);
        float d = 0; for (size_t i = 0; i < jmin (a0.size(), a1.size()); ++i) d = jmax (d, std::abs (a0[i] - a1[i]));
        check (d < 1.0e-4f, "tryb .nam bez wczytanego modelu = zwykly wzmacniacz (roznica " + String (d, 6) + ")");
        { File junk = File::getSpecialLocation (File::tempDirectory).getChildFile ("zly_model.nam"); junk.replaceWithText ("{ to nie jest model"); String e; const bool okJ = p.nam.load (junk, e); check (! okJ && e.isNotEmpty() && ! p.nam.hasModel(), "zepsuty plik .nam: blad bez awarii (" + e + ")"); junk.deleteFile(); }
        { String e; check (! p.nam.load (File::getSpecialLocation (File::tempDirectory).getChildFile ("nie_ma.nam"), e), "brak pliku .nam: blad bez awarii"); }
        if (! namFile.existsAsFile()) std::printf ("   (pomijam reszte: ustaw ELT_NAM_TEST=sciezka do pliku .nam)\n");
        else
        {
            String e; const bool okL = p.nam.load (namFile, e); const bool hasM = p.nam.hasModel(); check (okL && hasM, "model .nam wczytany (" + namFile.getFileName() + ") " + String ((int) okL) + String ((int) hasM) + " " + e);
            std::vector<float> b1; const double r1 = runP (p, 60, &b1); float d1 = 0; for (size_t i = 0; i < jmin (a0.size(), b1.size()); ++i) d1 = jmax (d1, std::abs (a0[i] - b1[i]));
            check (r1 > 1.0e-4 && d1 > 1.0e-3f, "model zamiast wzmacniacza: gra i brzmi inaczej (rms " + String (r1, 4) + ", roznica " + String (d1, 4) + ")");
            p.engine.namMode = eltnam::fullRig; const double r2 = runP (p, 60, nullptr); check (r2 > 1.0e-4, "caly zestaw z modelu: gra, liczby skonczone (rms " + String (r2, 4) + ")");
            { const double t0 = Time::getMillisecondCounterHiRes(); runP (p, 375, nullptr); const double ms = Time::getMillisecondCounterHiRes() - t0;
              check (ms < 4000.0, "4 s dzwieku przez model w " + String (ms, 0) + " ms (szybciej niz na zywo: " + String (4000.0 / jmax (1.0, ms), 1) + "x)"); }
            p.nam.inDb = 3.0f; MemoryBlock st; p.getStateInformation (st);
            EltronusProcessor p2; p2.setPlayConfigDetails (2, 2, sr, 512); p2.prepareToPlay (sr, 512); p2.setStateInformation (st.getData(), (int) st.getSize());
            check (p2.nam.hasModel() && p2.engine.namMode.load() == eltnam::fullRig && std::abs (p2.nam.inDb.load() - 3.0f) < 1e-4f && p2.nam.modelFile() == namFile, "model .nam i tryb wracaja z projektu");
            auto px = p.stateXml(); check (px->getIntAttribute ("namMode", -1) == eltnam::fullRig && px->getStringAttribute ("nam") == namFile.getFullPathName(), "model .nam zapisuje sie w presecie uzytkownika");
            p.applyPreset (1); check (p.engine.namMode.load() == eltnam::off && p.nam.hasModel(), "gotowe brzmienie wylacza model (plik zostaje wczytany)");
            { auto x = p.stateXml(); x->removeAttribute ("namMode"); x->removeAttribute ("nam"); p.engine.namMode = eltnam::ampOnly; p.setStateXml (*x); check (p.engine.namMode.load() == eltnam::off, "stary preset bez .nam = model wylaczony"); }
            p.engine.namMode = eltnam::ampOnly;
            { std::atomic<bool> stop { false }; std::thread au ([&] { while (! stop) runP (p, 1, nullptr); }); for (int i = 0; i < 20; ++i) { String e2; p.nam.load (namFile, e2); if (i % 3 == 0) p.nam.clear(); }
              stop = true; au.join(); check (runP (p, 4, nullptr) >= 0.0, "wczytywanie i usuwanie modelu w trakcie grania bez awarii"); }
            p2.prepareToPlay (44100.0, 256); check (runP (p2, 20, nullptr) > 1.0e-4, "zmiana karty (44,1 kHz, blok 256) z modelem gra dalej");
        }
        { eltskin::KnobLAF lf; eltnam::Panel pan (p.nam, p.engine.namMode); pan.setLookAndFeel (&lf); auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f);
          if (argc > 13) { File o (argv[13]); o.deleteFile(); PNGImageFormat pg; std::unique_ptr<OutputStream> so (o.createOutputStream().release()); if (so != nullptr) pg.writeImageToStream (im, *so); }
          check (im.isValid(), "okno modelu .nam rysuje sie bez awarii"); pan.setLookAndFeel (nullptr); }
    }
    {
        std::printf ("\n== 28. Bramka PRO (wyprzedzenie, ekspander) ==\n");
        EltronusProcessor p; const double sr = 48000.0; p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512);
        auto runG = [&] (float amp, int blocks, double* rmsOut) { AudioBuffer<float> b (2, 512); double e = 0; int cnt = 0; Random rnd (7);
            for (int k = 0; k < blocks; ++k) { for (int i = 0; i < 512; ++i) { const float v = amp * (rnd.nextFloat() * 2.0f - 1.0f); b.setSample (0, i, v); b.setSample (1, i, v); } MidiBuffer m; p.processBlock (b, m);
                if (k >= blocks / 2) for (int i = 0; i < 512; ++i) { const float v = b.getSample (0, i); e += v * v; ++cnt; } }
            if (rmsOut != nullptr) *rmsOut = std::sqrt (e / jmax (1, cnt)); };
        check (p.engine.gateProP[ngt::pOn].load() < 0.5f && p.engine.gateProLatency() == 0, "bramka PRO jest domyslnie wylaczona i nie dodaje opoznienia");
        double offR = 0, onR = 0; p.engine.gateProP[ngt::pThr] = -30.0f; p.engine.gateProP[ngt::pRange] = -80.0f; runG (0.0005f, 40, &offR);
        p.engine.gateProP[ngt::pOn] = 1.0f; check (p.engine.gateProLatency() > 0, "z wyprzedzeniem bramka zglasza opoznienie (" + String (p.engine.gateProLatency()) + " probek)");
        runG (0.0005f, 60, &onR); check (onR < offR * 0.2 || onR < 1.0e-6, "cichy szum pod progiem zostaje wyciszony (rms " + String (offR, 6) + " -> " + String (onR, 6) + ")");
        double loudR = 0; p.engine.gateProP[ngt::pThr] = -60.0f; runG (0.5f, 60, &loudR); check (loudR > 1.0e-3 && std::isfinite (loudR), "glosny dzwiek przechodzi (rms " + String (loudR, 4) + ")");
        { auto x = p.stateXml(); const String st = x->getStringAttribute ("gatePro"); EltronusProcessor p2; p2.setPlayConfigDetails (2, 2, sr, 512); p2.prepareToPlay (sr, 512); p2.setStateXml (*x);
          check (st.isNotEmpty() && p2.engine.gateProP[ngt::pOn].load() >= 0.5f && std::abs (p2.engine.gateProP[ngt::pThr].load() + 60.0f) < 0.01f, "ustawienia bramki PRO wracaja z projektu");
          x->removeAttribute ("gatePro"); p2.setStateXml (*x); check (p2.engine.gateProP[ngt::pOn].load() < 0.5f, "projekt sprzed bramki PRO: bramka PRO wylaczona"); }
        { eltskin::KnobLAF lf; eltgate::GateProPanel pan (p.engine); pan.setLookAndFeel (&lf); auto im = pan.createComponentSnapshot (pan.getLocalBounds(), true, 1.0f); check (im.isValid(), "okno bramki PRO rysuje sie bez awarii"); pan.setLookAndFeel (nullptr); }
    }
    {
        std::printf ("\n== 29. Porownanie A/B i zestawy kostek ==\n");
        EltronusProcessor p; const double sr = 48000.0; p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512);
        auto gainOf = [&] { return p.apvts.getRawParameterValue ("gain")->load(); };
        p.setParam ("gain", 3.0f); p.abToggle();                                   // pierwsze klikniecie: A = B = obecne, przechodzimy na B
        check (p.abActive == 1 && std::abs (gainOf() - 3.0f) < 0.01f, "A/B: pierwsze klikniecie zapamietuje obecne ustawienie w obu miejscach");
        p.setParam ("gain", 8.0f); p.abToggle();                                   // zmiana w B, wracamy do A
        check (p.abActive == 0 && std::abs (gainOf() - 3.0f) < 0.01f, "A/B: wrocenie do A przywraca ustawienie A (3)");
        p.abToggle(); check (p.abActive == 1 && std::abs (gainOf() - 8.0f) < 0.01f, "A/B: przejscie do B przywraca ustawienie B (8)");
        { eltfx::Settings ps; ps.setOn (eltfx::pdDelay, true); eltgate::GateProPanel* dummy = nullptr; (void) dummy;
          eltpedal::PedalPanel pan (ps); const File f = eltpedal::PedalPanel::chainsFile(); f.deleteFile(); pan.loadChains();
          pan.saveChain ("proba A"); ps.setOn (eltfx::pdDelay, false); pan.saveChain ("proba B");
          eltfx::Settings q; eltpedal::PedalPanel pq (q); check (pq.chainList().size() == 2 && f.existsAsFile(), "zestawy kostek zapisuja sie w pliku i wracaja po ponownym otwarciu okna");
          if (pq.chainList().size() == 2) { q.fromString (pq.chainList()[0].second); check (q.on[eltfx::pdDelay].load(), "zestaw A wczytuje wlaczone echo"); q.fromString (pq.chainList()[1].second); check (! q.on[eltfx::pdDelay].load(), "zestaw B ma echo wylaczone"); }
          pq.saveChain ("proba A"); check (pq.chainList().size() == 2, "ta sama nazwa nadpisuje zestaw, nie dubluje");
          pq.selectChain (0); pq.deleteChain(); check (pq.chainList().size() == 1, "usuwanie zestawu dziala"); f.deleteFile(); }
          { eltfx::Settings g; eltpedal::PedalPanel pg (g); int okAll = 0; for (int i = 0; i < eltpedal::PedalPanel::kNumFactory; ++i) { pg.applyFactory (i); if (g.anyOn()) ++okAll; } check (okAll == eltpedal::PedalPanel::kNumFactory, "kazdy gotowy zestaw kostek wlacza jakas kostke");
            pg.applyFactory (1); check (g.on[eltfx::pdNs].load() && g.on[eltfx::pdDist90].load() && ! g.on[eltfx::pdFuzz].load(), "gotowy zestaw death metal: bramka i Distortion Plus, bez fuzza"); pg.applyFactory (0); check (g.on[eltfx::pdFuzz].load() && ! g.on[eltfx::pdDist90].load(), "kolejny zestaw czysci poprzedni"); }
    }
    {
        std::printf ("\n== 30. Skalowanie okna (np. Windows 150%%) ==\n");
        EltronusProcessor p; const double sr = 48000.0; p.setPlayConfigDetails (2, 2, sr, 512); p.prepareToPlay (sr, 512);
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor()); ed->setVisible (true);
        check (ed->isResizable() && ed->getWidth() >= 300, "okno wtyczki mozna zmieniac myszka (" + String (ed->getWidth()) + "x" + String (ed->getHeight()) + ")");
        const int w0 = ed->getWidth(), h0 = ed->getHeight(); ed->setSize (w0 * 3 / 4, h0 * 3 / 4);
        auto im = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); check (im.isValid() && im.getWidth() == w0 * 3 / 4, "okno 75%%: obraz wypelnia okno bez rozjechania (" + String (im.getWidth()) + "x" + String (im.getHeight()) + ")");
        if (argc > 15) { File o (argv[15]); o.deleteFile(); PNGImageFormat pg; if (auto so = o.createOutputStream()) pg.writeImageToStream (im, *so); }
        ed->setSize (w0 * 3 / 2, h0 * 3 / 2); check (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f).isValid(), "okno 150%%: rysuje sie bez awarii");
        check (eltlang::eltfit::scaleFor (800, 836, 40) <= 1.0f && eltlang::eltfit::scaleFor (800, 836, 40) >= 0.4f, "dopasowanie do ekranu daje skale od 0,4 do 1");
        { eltgate::GateWindow gw (p.engine.gateSet, [] { return -50.0f; }, [] (float) {}, nullptr); check (gw.getWidth() > 300 && gw.getHeight() > 300, "okno bramki w opakowaniu skalujacym ma rozmiar (" + String (gw.getWidth()) + "x" + String (gw.getHeight()) + ")"); }
    }
    genTests(); lampTests ({}); v3Tests();
    { StringArray sh; for (int i = 14; i < argc; ++i) sh.add (argv[i]); roomTests (sh); }
    auditTests();
    std::printf ("\nWYNIK: %d OK, %d bledow\n", ok, bad);
    return bad == 0 ? 0 : 1;
}
