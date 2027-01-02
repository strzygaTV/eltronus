// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// 1.7.0: MAGNETOFON WIELOSLADOWY - prosty program do nagrywania: sciezki (gitara, bas, perkusja, dowolna), nagrywanie z toru wtyczki,
// odtwarzanie i miks, przycinanie, dzielenie, cisza/glosnosc/normalizacja, zapis projektu w folderze i eksport miksu do pliku WAV.
// Ten plik = silnik (dane, nagrywanie, odtwarzanie, miks, zapis). Okno jest w EltronusMultiUI.h.
#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <memory>
#include <vector>
#include <cmath>
#include <set>
#include <map>
#include <functional>
#include "EltronusLang.h"

namespace eltmulti
{
using namespace juce;
static const int kMaxTracks = 8, kPeakBlock = 64, kChunk = 1 << 16, kMinChunks = 320, kMaxChunks = 2800, kUndoDepth = 40;
enum Kind { kGuitar = 0, kBass, kDrums, kAny, kNumKinds };
static const char* const kKindNames[kNumKinds] = { "Gitara", "Bas", "Perkusja", "Dowolna (cały miks)" };
static const char* const kKindShort[kNumKinds] = { "GITARA", "BAS", "PERKUSJA", "MIKS" };

struct Audio                                                  // nagrany albo wczytany dzwiek (stereo); nigdy sie nie zmienia po utworzeniu
{
    std::vector<float> ch[2]; std::vector<float> peaks; int id = 0;
    int size() const { return (int) ch[0].size(); }
    void finish (int newId) { id = newId; const int n = size(); peaks.assign ((size_t) (n / kPeakBlock + 1), 0.0f);
                              for (int i = 0; i < n; ++i) { const float v = jmax (std::abs (ch[0][(size_t) i]), std::abs (ch[1][(size_t) i])); float& p = peaks[(size_t) (i / kPeakBlock)]; if (v > p) p = v; } }
    float peakIn (int a, int b) const                          // najwiekszy szczyt w przedziale probek [a, b)
    {
        a = jmax (0, a); b = jmin (size(), b); if (b <= a) return 0.0f; float m = 0.0f;
        for (int k = a / kPeakBlock; k <= (b - 1) / kPeakBlock && k < (int) peaks.size(); ++k) m = jmax (m, peaks[(size_t) k]); return m;
    }
};
struct Clip
{
    std::shared_ptr<const Audio> a; int64 start = 0; int off = 0, len = 0; float gain = 1.0f; int fadeIn = 0, fadeOut = 0;
    int64 end() const { return start + len; }
};
struct Track
{
    String name; int kind = kGuitar; float vol = 1.0f, pan = 0.0f; bool mute = false, solo = false, arm = false; std::vector<Clip> clips;
    int64 endSample() const { int64 e = 0; for (auto& c : clips) e = jmax (e, c.end()); return e; }
};
struct Project { std::vector<Track> tracks; String name { "Sesja" }; double bpm = 120.0; int64 length() const { int64 e = 0; for (auto& t : tracks) e = jmax (e, t.endSample()); return e; } };

// Miks fragmentu projektu do l/r (DODAJE do bufora). skipArmed: sciezki gotowe do nagrywania milcza w trakcie nagrywania.
// edge = dlugosc wygladzenia brzegu w probkach: klip uciety w srodku dzwieku nie trzaska. Miejsce podzialu, w ktorym dzwiek biegnie dalej, zostaje nietkniete,
// tak samo poczatek calego nagrania (atak bebna albo kostki).
inline void mixBlock (const Project& p, int64 pos, int n, float* l, float* r, bool skipArmed, int edge = 96)
{
    bool anySolo = false; for (auto& t : p.tracks) if (t.solo) anySolo = true;
    for (auto& t : p.tracks)
    {
        if (t.mute || (anySolo && ! t.solo) || (skipArmed && t.arm)) continue;
        const float gl = t.vol * jmin (1.0f, 1.0f - t.pan), gr = t.vol * jmin (1.0f, 1.0f + t.pan);
        for (auto& c : t.clips)
        {
            if (c.a == nullptr || c.end() <= pos || c.start >= pos + n) continue;
            const int i0 = (int) jmax ((int64) 0, c.start - pos), i1 = (int) jmin ((int64) n, c.end() - pos);
            const float* sl = c.a->ch[0].data(); const float* sr = c.a->ch[1].data(); const int asz = c.a->size();
            auto joins = [] (const Clip& a, const Clip& b) { return a.a == b.a && a.gain == b.gain && a.end() == b.start && std::abs (a.off + a.len - b.off) <= 1 && a.fadeOut == 0 && b.fadeIn == 0; };
            int eIn = c.off > 0 && c.fadeIn < edge ? jmin (edge, c.len / 2) : 0, eOut = c.fadeOut < edge ? jmin (edge, c.len / 2) : 0;
            if (c.start + eIn <= pos) eIn = 0; if (c.end() - eOut >= pos + n) eOut = 0;                                                       // brzeg poza tym blokiem
            if (eIn > 0 || eOut > 0) for (auto& d : t.clips) { if (eIn > 0 && joins (d, c)) eIn = 0; if (eOut > 0 && joins (c, d)) eOut = 0; }
            for (int i = i0; i < i1; ++i)
            {
                const int k = (int) (pos + i - c.start);                                       // numer probki w klipie
                const int si = c.off + k; if (si < 0 || si >= asz) continue;
                float g = c.gain;
                if (c.fadeIn > 0 && k < c.fadeIn) g *= (float) k / (float) c.fadeIn;
                if (c.fadeOut > 0 && k > c.len - c.fadeOut) g *= (float) (c.len - k) / (float) c.fadeOut;
                if (k < eIn) g *= (float) k / (float) eIn;
                if (k >= c.len - eOut) g *= (float) (c.len - 1 - k) / (float) eOut;
                l[i] += sl[si] * g * gl; if (r != nullptr) r[i] += sr[si] * g * gr;
            }
        }
    }
}

// Zapis i odczyt dzwieku w plikach WAV 24-bit
// Najpierw plik tymczasowy obok, dopiero caly i sprawdzony zastepuje stary: pelny dysk nie niszczy tego, co bylo. fill (od, ile, l, r) podaje kolejne kawalki.
inline bool writeWavSafe (const File& f, int n, double sr, int bits, const std::function<void (int, int, float*, float*)>& fill)
{
    const File t = f.getSiblingFile (f.getFileNameWithoutExtension() + "_zapis.tmp"); t.deleteFile(); bool good = false;
    {
        std::unique_ptr<FileOutputStream> os (t.createOutputStream()); if (os == nullptr) return false; WavAudioFormat wf; std::unique_ptr<AudioFormatWriter> w (wf.createWriterFor (os.get(), sr, 2, bits, {}, 0)); if (w == nullptr) { os.reset(); t.deleteFile(); return false; }
        os.release(); AudioBuffer<float> b (2, 65536); good = true;
        for (int o = 0; o < n && good; o += 65536) { const int m = jmin (65536, n - o); b.clear(); fill (o, m, b.getWritePointer (0), b.getWritePointer (1)); good = w->writeFromAudioSampleBuffer (b, 0, m); }
    }
    good = good && t.getSize() >= (int64) n * 2 * (bits / 8) + 44 && t.replaceFileIn (f); if (! good) t.deleteFile(); return good;
}
// Nagranie glosniejsze niz 0 dB idzie jako 32-bit float: 24 bity ucielyby mu szczyty
inline bool writeWav (const File& f, const Audio& a, double sr)
{
    return writeWavSafe (f, a.size(), sr, a.peakIn (0, a.size()) >= 1.0f ? 32 : 24, [&a] (int o, int m, float* l, float* r) { std::copy_n (a.ch[0].data() + o, m, l); std::copy_n (a.ch[1].data() + o, m, r); });
}
// Zmiana czestotliwosci probkowania: sinc z oknem Kaisera (96 punktow, tlumienie ok. -90 dB), bez opoznienia. Przy schodzeniu w dol ucina to, co nie miesci sie w nowym pasmie.
inline void resampleSinc (const float* in, int n, double from, double to, float* out, int m)
{
    static const int kZ = 48, kRes = 1024;
    static const std::vector<float> table = []                                              // jadro: sin(pi x) / (pi x) razy okno, x = 0..kZ
    {
        auto i0 = [] (double x) { double sum = 1.0, t = 1.0; for (int k = 1; k < 60; ++k) { t *= (x * 0.5 / k) * (x * 0.5 / k); sum += t; } return sum; };
        std::vector<float> v ((size_t) (kZ * kRes + 2), 0.0f); const double beta = 9.0, den = i0 (beta);
        for (int i = 0; i < kZ * kRes; ++i) { const double x = (double) i / kRes, w = x / kZ, a = MathConstants<double>::pi * x; v[(size_t) i] = (float) ((i == 0 ? 1.0 : std::sin (a) / a) * i0 (beta * std::sqrt (1.0 - w * w)) / den); }
        return v;
    }();
    const double cut = 0.94 * jmin (1.0, to / from), half = kZ / cut, step = from / to; const int taps = 2 * (int) std::ceil (half);
    auto row = [&] (double frac, float* h)                                                   // wagi dla polozenia miedzy probkami; suma = 1 (poziom bez zmian)
    {
        double sum = 0.0;
        for (int k = 0; k < taps; ++k) { const double x = std::abs ((double) (k - taps / 2 + 1) - frac) * cut * kRes; const int i = (int) x; const float v = i < kZ * kRes ? table[(size_t) i] + (float) (x - i) * (table[(size_t) i + 1] - table[(size_t) i]) : 0.0f; h[k] = v; sum += v; }
        for (int k = 0; k < taps; ++k) h[k] = (float) (h[k] / sum);
    };
    // Typowe czestotliwosci maja malo roznych polozen (44,1 -> 48 kHz: 160), wiec wagi licza sie raz.
    const int64 fi = (int64) std::llround (from), ti = (int64) std::llround (to); const bool whole = std::abs (from - (double) fi) < 1.0e-6 && std::abs (to - (double) ti) < 1.0e-6;
    int64 g = fi, b = ti; while (b != 0) { const int64 t = g % b; g = b; b = t; } const int64 up = whole ? ti / g : 0, down = whole ? fi / g : 0; const bool bank = whole && up <= 2048;
    std::vector<float> rows ((size_t) (taps * (bank ? (int) up : 1))); if (bank) for (int64 q = 0; q < up; ++q) row ((double) q / (double) up, rows.data() + q * taps);
    for (int i = 0; i < m; ++i)
    {
        int64 base; const float* h = rows.data();
        if (bank) { const int64 t = (int64) i * down; base = t / up; h += (t % up) * taps; } else { const double t = i * step; base = (int64) t; row (t - (double) base, rows.data()); }
        const int64 first = base - taps / 2 + 1; const int k0 = (int) jlimit ((int64) 0, (int64) taps, -first), k1 = (int) jlimit ((int64) k0, (int64) taps, (int64) n - first);
        float acc[8] {}; int k = k0; const float* src = in + first; for (; k + 8 <= k1; k += 8) for (int j = 0; j < 8; ++j) acc[j] += src[k + j] * h[k + j];
        float y = 0.0f; for (; k < k1; ++k) y += src[k] * h[k]; for (float v : acc) y += v; out[i] = y;
    }
}
// Wczytanie dowolnego pliku dzwiekowego (wav, aiff, flac, mp3, ogg), zamiana na stereo i na czestotliwosc sr
inline std::shared_ptr<Audio> readAudioFile (const File& f, double sr, int newId, String& err, bool own = false)       // own = plik projektu, zapisany przez program: bez limitow dla plikow z zewnatrz
{
    if (! f.existsAsFile()) { err = "Nie ma takiego pliku."; return nullptr; }
    if (! own && f.getSize() > 700 * 1024 * 1024) { err = String::fromUTF8 ("Plik dźwiękowy jest za duży (ponad 700 MB)."); return nullptr; }
    AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples <= 0 || r->numChannels < 1 || ! (r->sampleRate >= 8000.0 && r->sampleRate <= 768000.0)) { err = String::fromUTF8 ("Nie udało się odczytać tego pliku dźwiękowego."); return nullptr; }
    const double maxSec = own ? 7200.0 : 3600.0; if ((double) r->lengthInSamples / r->sampleRate > maxSec) { err = String::fromUTF8 ("Plik dźwiękowy jest za długi (ponad godzina)."); return nullptr; }
    const int n = (int) r->lengthInSamples; AudioBuffer<float> in ((int) jmin (2u, r->numChannels), n); if (! r->read (&in, 0, n, 0, true, true)) { err = String::fromUTF8 ("Nie udało się odczytać tego pliku dźwiękowego."); return nullptr; }
    auto a = std::make_shared<Audio>(); const int m = (int) std::llround ((double) n * sr / r->sampleRate);
    for (int c = 0; c < 2; ++c)
    {
        const float* src = in.getReadPointer (jmin (c, in.getNumChannels() - 1)); a->ch[c].assign ((size_t) m, 0.0f);
        if (std::abs (r->sampleRate - sr) < 0.5) std::copy (src, src + n, a->ch[c].begin());
        else resampleSinc (src, n, r->sampleRate, sr, a->ch[c].data(), m);
    }
    a->finish (newId); return a;
}
inline std::shared_ptr<Audio> resampled (const Audio& s, double from, double to, int newId)
{
    if (std::abs (from - to) < 0.5) { auto a = std::make_shared<Audio> (s); a->id = newId; return a; }
    auto a = std::make_shared<Audio>(); const int m = (int) std::llround ((double) s.size() * to / from);
    for (int c = 0; c < 2; ++c) { a->ch[c].assign ((size_t) m, 0.0f); resampleSinc (s.ch[c].data(), s.size(), from, to, a->ch[c].data(), m); }
    a->finish (newId); return a;
}

class Multitrack
{
public:
    // ---- stan dla okna (bezpieczny odczyt z innych watkow)
    std::atomic<bool> playing { false }, recording { false }, loop { false }, metronome { false }, monitorOnly { false };
    std::atomic<int64> pos { 0 }; std::atomic<int> version { 1 }, recLevelMilli { 0 }, outLevelMilli { 0 }; std::atomic<bool> dirty { false };
    std::atomic<float> clickBpm { 120.0f }; std::atomic<int64> loopStart { 0 }, loopEnd { 0 };
    std::atomic<int> err { 0 };

    Multitrack() { proj = std::make_shared<Project>(); for (int k : { (int) kGuitar, (int) kBass, (int) kDrums }) addTrackLocked (k); dirty = false; }
    ~Multitrack() { discardRecording(); }

    void prepare (double newSr, int maxBlock)
    {
        if (! (newSr >= 8000.0 && newSr <= 768000.0)) newSr = 48000.0;
        if (std::abs (newSr - sr) > 0.5 && sr > 0.0) { finishNow(); convertRate (sr, newSr); }      // nagranie w toku konczy sie na starej czestotliwosci, zeby nie zmieszac dwoch
        sr = newSr; clickPhase = 0; for (auto& x : tmp) x.assign ((size_t) jlimit (512, 16384, maxBlock), 0.0f); fadeN = 0; running = false;
    }
    double rate() const { return sr; }

    // ---- watek audio: wolane po przetworzeniu toru i automatu perkusyjnego
    // inst = gitara/bas po wzmacniaczu (bez perkusji), drum = sama perkusja, out = to, co plynie na wyjscie (l, r) - tu dokladamy odtwarzanie
    void process (float* l, float* r, const float* instL, const float* instR, const float* drL, const float* drR, int n)
    {
        if (n <= 0) return;
        if (stopReq.exchange (false)) { recording = false; recDone = true; }
        {   const SpinLock::ScopedTryLockType t (lock); if (t.isLocked())
            {   // zmiana projektu czeka, az skonczy sie poprzednie przejscie, a dawny projekt zabierze watek wiadomosci: tutaj nic nie jest zwalniane
                if (fadeN == 0) retire (was.p);
                if (keep != nullptr && trash == nullptr) trash = std::move (keep);
                const bool restart = ! running || pos.load (std::memory_order_relaxed) != expect;      // start albo przewiniecie: od razu z najnowszymi sciezkami
                if ((fadeN == 0 || restart) && keep == nullptr && audioProj != proj) incoming = proj;
            } }
        const bool rec = recording.load (std::memory_order_acquire), play = playing.load (std::memory_order_relaxed) || rec;
        if (rec && recSet != nullptr)                                                      // nagrywanie: kazda uzbrojona sciezka bierze swoje zrodlo
        {
            float pk = 0.0f;
            for (auto& rt : *recSet)
            {
                const float* sl = rt->kind == kDrums ? drL : (rt->kind == kAny ? l : instL); const float* sr2 = rt->kind == kDrums ? (drR != nullptr ? drR : drL) : (rt->kind == kAny ? (r != nullptr ? r : l) : (instR != nullptr ? instR : instL));
                for (int i = 0; i < n; ++i)
                {
                    const int idx = recCount + i, ci = idx / kChunk; if (ci >= rt->ready.load (std::memory_order_acquire) || ci >= recChunks) { stopReq = true; hitLimit = true; break; }
                    float* c0 = rt->chunk[ci].get(); const int o = idx % kChunk; c0[o] = sl[i]; c0[kChunk + o] = sr2[i]; pk = jmax (pk, std::abs (sl[i]), std::abs (sr2[i]));
                }
            }
            recLevelMilli.store ((int) (pk * 1000.0f), std::memory_order_relaxed); recCount += n;
        }
        // Start, stop, przewiniecie, petla i kazda zmiana sciezek to krotkie przejscie od dawnego dzwieku do nowego: bez trzasku. Poza przejsciem miks idzie wprost.
        int64 p = pos.load (std::memory_order_relaxed); const int64 p0 = p;
        if (play)
        {
            const bool change = incoming != nullptr && incoming != audioProj; const bool jump = ! running || p != expect;
            if (jump || change || rec != playRec)
            {
                if (running) beginFade (audioProj, expect, playRec, jump ? 0.0025 : 0.005); else if (p != 0) beginFade (nullptr, 0, false, 0.0025);      // start od zera: bez narastania, pierwsze uderzenie zostaje cale
                adopt(); playRec = rec; running = true;
            }
        }
        else if (running) { beginFade (audioProj, expect, playRec, 0.005); running = false; }
        if (! play) adopt();
        if (! play && fadeN > 0) { for (int done = 0; done < n && fadeN > 0;) { const int m = jmin (n - done, fadeN, (int) tmp[0].size()); part (nullptr, 0, m, l + done, r != nullptr ? r + done : nullptr, false); done += m; } }
        if (play && audioProj != nullptr)
        {
            const bool lp = loop.load() && loopEnd.load() > loopStart.load() + 64; const int64 ls = loopStart.load(), le = loopEnd.load();
            for (int done = 0; done < n;)
            {
                int m = n - done; if (lp && p < le) m = (int) jmin ((int64) m, le - p);
                if (fadeN > 0) { m = jmin (m, fadeN, (int) tmp[0].size()); part (audioProj.get(), p, m, l + done, r != nullptr ? r + done : nullptr, rec); }
                else mixBlock (*audioProj, p, m, l + done, r != nullptr ? r + done : nullptr, rec, edgeFor (sr));
                if (metronome.load (std::memory_order_relaxed)) click (l + done, r != nullptr ? r + done : nullptr, m, p);
                p += m; done += m; if (lp && p >= le) { if (p == le && le - ls > (int64) (0.01 * sr)) beginFade (audioProj, p, rec, 0.0025); p = ls; }
            }
            { int64 was0 = p0; pos.compare_exchange_strong (was0, p); } expect = p;      // przewiniecie w trakcie bloku nie ginie
            float op = 0.0f; for (int i = 0; i < n; ++i) op = jmax (op, std::abs (l[i]), r != nullptr ? std::abs (r[i]) : 0.0f); outLevelMilli.store ((int) (jmin (op, 8.0f) * 1000.0f), std::memory_order_relaxed);
        }
        else { outLevelMilli.store (0, std::memory_order_relaxed); if (play) { pos.store (p + n, std::memory_order_relaxed); expect = p + n; } }
    }

    // ---- sterowanie (watek wiadomosci)
    std::shared_ptr<const Project> project() const { const SpinLock::ScopedLockType s (lock); return proj; }
    void play() { playing = true; ++version; }
    bool ending() const { return running || fadeN > 0; }                      // watek audio: po zatrzymaniu trzeba jeszcze dograc wyciszenie
    void stop() { if (recording.load()) stopRecording(); playing = false; ++version; }
    void rewind() { pos = 0; ++version; }
    void setPos (int64 p) { pos = jmax ((int64) 0, p); }
    bool canRecord() const { auto p = project(); for (auto& t : p->tracks) if (t.arm) return true; return false; }
    bool startRecording()
    {
        if (recording.load()) return true; auto p = project(); auto set = std::make_unique<std::vector<std::unique_ptr<RecTrack>>>();
        for (size_t i = 0; i < p->tracks.size(); ++i) if (p->tracks[i].arm) { auto rt = std::make_unique<RecTrack>(); rt->track = (int) i; rt->kind = p->tracks[i].kind; rt->grow (jmax (4, (int) std::ceil (6.0 * sr / kChunk))); set->push_back (std::move (rt)); }
        if (set->empty()) return false;
        discardRecording(); recChunks = chunksFor (sr, (int) set->size()); hitLimit = false; recStart = pos.load(); recCount = 0; recDone = false; stopReq = false; recSet = std::move (set); recStartTrackNames.clear();
        recording.store (true, std::memory_order_release); playing = true; ++version; return true;
    }
    // najdluzsze jedno nagranie: 15 minut przy kazdej czestotliwosci karty, ale razem najwyzej ok. 1,5 GB pamieci na wszystkie nagrywane sciezki (nigdy mniej niz dawne 320 kawalkow)
    static int chunksFor (double fs, int tracks) { return jlimit ((int) kMinChunks, (int) kMaxChunks, jmin ((int) std::ceil (900.0 * fs / kChunk), 3000 / jmax (1, tracks))); }
    std::atomic<bool> hitLimit { false };                                      // nagranie samo sie skonczylo, bo doszlo do limitu: okno ma to powiedziec
    void stopRecording() { if (recording.load() || recSet != nullptr) { stopReq = true; } }
    // wolane regularnie z watku wiadomosci (zegar okna / wtyczki): dokarmia bufory nagrania i konczy nagranie, gdy audio je zatrzymalo
    void service()
    {
        { std::shared_ptr<const Project> old; const SpinLock::ScopedLockType s (lock); old = std::move (trash); }      // dawny projekt zwalniany poza watkiem audio
        if (recSet != nullptr && recording.load()) for (auto& rt : *recSet) { const int need = jmin (recChunks, (recCount.load() / kChunk) + jmax (4, (int) std::ceil (6.0 * sr / kChunk)));      // zapas 6 s przy kazdej czestotliwosci
            if (rt->ready.load() < need) rt->grow (need); }
        if (recDone.load()) { recDone = false; collectRecording(); }
    }
    // zakonczenie bez audio (testy, zamykanie): zatrzymuje i zbiera nagranie
    void finishNow() { if (recSet != nullptr) { recording = false; stopReq = false; collectRecording(); } }
    bool isRecording() const { return recording.load(); }
    int64 recordedSamples() const { return recording.load() ? (int64) recCount.load() : 0; }

    // ---- edycja (kazda zmiana = jeden krok cofania)
    template <class Fn> void edit (Fn&& fn)
    {
        const SpinLock::ScopedLockType s (lock); auto np = std::make_shared<Project> (*proj); fn (*np);
        undo.push_back (proj); if ((int) undo.size() > kUndoDepth) undo.erase (undo.begin()); redo.clear(); proj = np; dirty = true; ++version;
    }
    template <class Fn> void editNoUndo (Fn&& fn) { const SpinLock::ScopedLockType s (lock); auto np = std::make_shared<Project> (*proj); fn (*np); proj = np; dirty = true; ++version; }
    bool canUndo() const { const SpinLock::ScopedLockType s (lock); return ! undo.empty(); }
    bool canRedo() const { const SpinLock::ScopedLockType s (lock); return ! redo.empty(); }
    void doUndo() { const SpinLock::ScopedLockType s (lock); if (undo.empty()) return; redo.push_back (proj); proj = undo.back(); undo.pop_back(); dirty = true; ++version; }
    void doRedo() { const SpinLock::ScopedLockType s (lock); if (redo.empty()) return; undo.push_back (proj); proj = redo.back(); redo.pop_back(); dirty = true; ++version; }
    int nextId() { return ++idCounter; }

    bool addTrack (int kind) { bool ok = false; edit ([&] (Project& p) { if ((int) p.tracks.size() < kMaxTracks) { ok = true; const int kd = jlimit (0, (int) kNumKinds - 1, kind); const String nm = defaultName (p, kd); p.tracks.emplace_back(); auto& t = p.tracks.back(); t.kind = kd; t.name = nm; } }); return ok; }
    void removeTrack (int i) { edit ([&] (Project& p) { if (i >= 0 && i < (int) p.tracks.size()) p.tracks.erase (p.tracks.begin() + i); }); }
    // klip: dzielenie w punkcie (probka projektu)
    void splitAt (int ti, int ci, int64 at)
    {
        edit ([&] (Project& p) { if (ti < 0 || ti >= (int) p.tracks.size()) return; auto& cs = p.tracks[(size_t) ti].clips; if (ci < 0 || ci >= (int) cs.size()) return; Clip c = cs[(size_t) ci];
            if (at <= c.start + 64 || at >= c.end() - 64) return; Clip b = c; const int cut = (int) (at - c.start); c.len = cut; c.fadeOut = 0; b.start = at; b.off += cut; b.len -= cut; b.fadeIn = 0; cs[(size_t) ci] = c; cs.insert (cs.begin() + ci + 1, b); });
    }
    // zostaw tylko zaznaczenie [a, b) klipu
    void trimTo (int ti, int ci, int64 a, int64 b)
    {
        edit ([&] (Project& p) { if (ti < 0 || ti >= (int) p.tracks.size()) return; auto& cs = p.tracks[(size_t) ti].clips; if (ci < 0 || ci >= (int) cs.size()) return; auto& c = cs[(size_t) ci];
            a = jlimit (c.start, c.end(), a); b = jlimit (c.start, c.end(), b); if (b - a < 64) return; const int d0 = (int) (a - c.start), d1 = (int) (c.end() - b);
            c.off += d0; c.start = a; c.len = (int) (b - a); c.fadeIn = jmin (c.fadeIn, c.len); c.fadeOut = jmin (c.fadeOut, c.len); (void) d1; });
    }
    // wytnij zaznaczenie [a, b) (zostaje cisza, dwa klipy po bokach)
    void cutOut (int ti, int ci, int64 a, int64 b)
    {
        edit ([&] (Project& p) { if (ti < 0 || ti >= (int) p.tracks.size()) return; auto& cs = p.tracks[(size_t) ti].clips; if (ci < 0 || ci >= (int) cs.size()) return; const Clip c = cs[(size_t) ci];
            a = jlimit (c.start, c.end(), a); b = jlimit (c.start, c.end(), b); if (b - a < 64) return; std::vector<Clip> out;
            if (a - c.start >= 64) { Clip l = c; l.len = (int) (a - c.start); l.fadeOut = 0; out.push_back (l); }
            if (c.end() - b >= 64) { Clip r = c; const int d = (int) (b - c.start); r.start = b; r.off += d; r.len -= d; r.fadeIn = 0; out.push_back (r); }
            cs.erase (cs.begin() + ci); cs.insert (cs.begin() + ci, out.begin(), out.end()); });
    }
    void deleteClip (int ti, int ci) { edit ([&] (Project& p) { if (ti >= 0 && ti < (int) p.tracks.size()) { auto& cs = p.tracks[(size_t) ti].clips; if (ci >= 0 && ci < (int) cs.size()) cs.erase (cs.begin() + ci); } }); }
    void setClipGain (int ti, int ci, float g) { edit ([&] (Project& p) { if (auto* c = clipPtr (p, ti, ci)) c->gain = jlimit (0.0f, 8.0f, std::isfinite (g) ? g : 1.0f); }); }
    void setClipFades (int ti, int ci, int fi, int fo) { edit ([&] (Project& p) { if (auto* c = clipPtr (p, ti, ci)) { c->fadeIn = jlimit (0, c->len, fi); c->fadeOut = jlimit (0, c->len, fo); } }); }
    void moveClip (int ti, int ci, int64 newStart) { edit ([&] (Project& p) { if (auto* c = clipPtr (p, ti, ci)) c->start = jmax ((int64) 0, newStart); }); }
    // normalizacja klipu: najglosniejszy szczyt (po zastosowaniu fade) = targetDb
    void normalizeClip (int ti, int ci, float targetDb = -1.0f)
    {
        auto pr = project(); if (ti < 0 || ti >= (int) pr->tracks.size()) return; auto& cs = pr->tracks[(size_t) ti].clips; if (ci < 0 || ci >= (int) cs.size()) return;
        const Clip& c = cs[(size_t) ci]; const float pk = c.a != nullptr ? c.a->peakIn (c.off, c.off + c.len) : 0.0f; if (pk < 1.0e-5f) return;
        setClipGain (ti, ci, Decibels::decibelsToGain (targetDb) / pk);
    }
    void setTrack (int ti, const std::function<void (Track&)>& fn) { editNoUndo ([&] (Project& p) { if (ti >= 0 && ti < (int) p.tracks.size()) fn (p.tracks[(size_t) ti]); }); }
    // dodanie dzwieku jako nowego klipu na sciezce w danym miejscu
    void addClip (int ti, std::shared_ptr<const Audio> a, int64 at)
    {
        if (a == nullptr) return; edit ([&] (Project& p) { if (ti < 0 || ti >= (int) p.tracks.size()) return; Clip c; c.a = a; c.start = jmax ((int64) 0, at); c.off = 0; c.len = a->size(); p.tracks[(size_t) ti].clips.push_back (c); });
    }
    bool importFile (int ti, const File& f, int64 at, String& e)
    {
        auto a = readAudioFile (f, sr, nextId(), e); if (a == nullptr) return false;
        if (ti < 0) { bool ok = addTrack (kAny); if (! ok) { e = String::fromUTF8 ("Jest już maksymalna liczba ścieżek (8)."); return false; } ti = (int) project()->tracks.size() - 1; editNoUndo ([&] (Project& p) { p.tracks[(size_t) ti].name = f.getFileNameWithoutExtension().substring (0, 24); }); }
        addClip (ti, a, at); return true;
    }

    // ---- miks do pliku i do pamieci
    static int edgeFor (double fs) { return jmax (32, (int) (0.002 * fs)); }
    static AudioBuffer<float> renderMix (const Project& p, double fs, bool normalize, float targetDb = -1.0f)
    {
        const int n = (int) jmin ((int64) 0x7fffffff / 4, p.length() + 1); AudioBuffer<float> b (2, jmax (1, n)); b.clear();
        for (int o = 0; o < n; o += 4096) { const int m = jmin (4096, n - o); mixBlock (p, o, m, b.getWritePointer (0) + o, b.getWritePointer (1) + o, false, edgeFor (fs)); }
        const float pk = b.getMagnitude (0, n);
        if (normalize && pk > 1.0e-5f) b.applyGain (Decibels::decibelsToGain (targetDb) / pk);
        return b;
    }
    bool mixClipped = false;                                                   // ostatni eksport byl glosniejszy niz 0 dB i plik ma uciete szczyty
    bool exportMix (const File& f, bool normalize, String& e)
    {
        auto p = project(); if (p->length() < 64) { e = "Nie ma jeszcze nic do wyeksportowania."; return false; }
        const int n = (int) jmin ((int64) 0x7fffffff / 4, p->length() + 1), edge = edgeFor (sr); float pk = 0.0f;                             // kawalkami: godzinny miks nie zajmuje gigabajta pamieci
        { AudioBuffer<float> b (2, 65536); for (int o = 0; o < n; o += 65536) { const int m = jmin (65536, n - o); b.clear(); mixBlock (*p, o, m, b.getWritePointer (0), b.getWritePointer (1), false, edge); pk = jmax (pk, b.getMagnitude (0, m)); } }
        const float g = normalize && pk > 1.0e-5f ? Decibels::decibelsToGain (-1.0f) / pk : 1.0f; mixClipped = pk * g > 1.0f;
        if (writeWavSafe (f, n, sr, 24, [&] (int o, int m, float* l, float* r) { mixBlock (*p, o, m, l, r, false, edge); if (g != 1.0f) { FloatVectorOperations::multiply (l, g, m); FloatVectorOperations::multiply (r, g, m); } })) return true;
        e = String::fromUTF8 ("Nie udało się zapisać pliku."); return false;
    }

    // ---- projekty w folderach: <dane>/magnetofon/<nazwa>/projekt.xml + a<id>.wav
    static File root() { auto d = eltlang::dataDir().getChildFile ("magnetofon"); d.createDirectory(); return d; }
    static String cleanName (String n) { n = n.retainCharacters ("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-.()ąćęłńóśźżĄĆĘŁŃÓŚŹŻ").trim().substring (0, 40); while (n.endsWithChar ('.')) n = n.dropLastCharacters (1); return n.isEmpty() ? String ("Sesja") : n; }
    static StringArray projectNames() { StringArray a; for (auto& f : root().findChildFiles (File::findDirectories, false)) if (f.getChildFile ("projekt.xml").existsAsFile()) a.add (f.getFileName()); a.sort (true); return a; }
    String currentName() const { return project()->name; }
    // Folder na dysku nalezy do tego egzemplarza tylko wtedy, gdy sam go zalozyl albo wczytal i od tamtej pory nikt inny w nim nie zapisal.
    // W przeciwnym razie projekt dostaje wolna nazwe ("Sesja 2"), zeby nie skasowac nagran drugiej kopii wtyczki albo dawnej sesji.
    String claimName()
    {
        const ScopedLock dl (disk); const String name = cleanName (project()->name); auto dir = root().getChildFile (name);
        if (dir == ownDir) { const auto f = dir.getChildFile ("projekt.xml"); if (! f.existsAsFile() || fingerprint (f) == ownPrint) return name; }
        String free = name; for (int k = 2; dir.exists(); ++k) { free = name.substring (0, 35).trim() + " " + String (k); dir = root().getChildFile (free); }
        dir.createDirectory(); ownDir = dir; ownPrint = 0; onDisk.clear(); unread.clear(); if (free != name || project()->name != name) editNoUndo ([&] (Project& p) { p.name = free; });
        return free;
    }
    // nazwa do stanu wtyczki: pusta, gdy w tym egzemplarzu nic nie zrobiono (inaczej po otwarciu wczytalby sie projekt o tej samej nazwie z innego miejsca)
    String nameForState() { { const ScopedLock dl (disk); if (! dirty.load() && root().getChildFile (cleanName (project()->name)) != ownDir) return {}; } return claimName(); }

    bool saveProject (String& e)
    {
        const ScopedLock dl (disk); claimName(); auto p = project(); const auto dir = ownDir; if (! dir.createDirectory()) { e = String::fromUTF8 ("Nie udało się zapisać projektu."); return false; }
        XmlElement x ("MAGNETOFON"); x.setAttribute ("bpm", p->bpm); x.setAttribute ("sr", sr); x.setAttribute ("pos", (double) pos.load());
        std::set<int> done; StringArray keep;
        for (auto& t : p->tracks)
        {
            auto* xt = x.createNewChildElement ("TRACK"); xt->setAttribute ("name", t.name); xt->setAttribute ("kind", t.kind); xt->setAttribute ("vol", (double) t.vol); xt->setAttribute ("pan", (double) t.pan);
            xt->setAttribute ("mute", t.mute ? 1 : 0); xt->setAttribute ("solo", t.solo ? 1 : 0);
            for (auto& c : t.clips)
            {
                if (c.a == nullptr) continue; const String fn = "a" + String (c.a->id) + ".wav"; keep.add (fn);
                if (! done.count (c.a->id)) { done.insert (c.a->id); const auto f = dir.getChildFile (fn); if ((! onDisk.count (c.a->id) || f.getSize() < 100) && ! writeWav (f, *c.a, sr)) { e = String::fromUTF8 ("Nie udało się zapisać dźwięku projektu."); return false; } onDisk.insert (c.a->id); }
                auto* xc = xt->createNewChildElement ("CLIP"); xc->setAttribute ("file", fn); xc->setAttribute ("start", (double) c.start); xc->setAttribute ("off", c.off); xc->setAttribute ("len", c.len);
                xc->setAttribute ("gain", (double) c.gain); xc->setAttribute ("fi", c.fadeIn); xc->setAttribute ("fo", c.fadeOut);
            }
        }
        if (! x.writeTo (dir.getChildFile ("projekt.xml"))) { e = String::fromUTF8 ("Nie udało się zapisać projektu."); return false; }
        ownPrint = fingerprint (dir.getChildFile ("projekt.xml")); onDisk = done;
        for (auto& f : dir.findChildFiles (File::findFiles, false, "a*.wav")) if (! keep.contains (f.getFileName()) && ! unread.contains (f.getFileName())) f.deleteFile();     // sprzatanie dzwieku, ktorego juz nie ma w projekcie
        dirty = false; return true;
    }
    bool loadProject (const String& name, String& e)
    {
        // uszkodzony plik: "nan" przechodzi przez jlimit, wiec najpierw sprawdzenie, czy to w ogole liczba
        auto num = [] (const XmlElement& q, const char* nm, double def, double lo, double hi) { const double v = q.getDoubleAttribute (nm, def); return std::isfinite (v) ? jlimit (lo, hi, v) : def; };
        const ScopedLock dl (disk); const auto dir = root().getChildFile (cleanName (name)); const auto print = fingerprint (dir.getChildFile ("projekt.xml")); auto x = parseXML (dir.getChildFile ("projekt.xml")); if (x == nullptr || ! x->hasTagName ("MAGNETOFON")) { e = "Nie ma takiego projektu."; return false; }
        auto np = std::make_shared<Project>(); np->name = cleanName (name); np->bpm = num (*x, "bpm", 120.0, 30.0, 400.0); std::map<String, std::shared_ptr<Audio>> cache; int64 total = 0; std::set<int> have; StringArray bad;
        const double fsr = x->getDoubleAttribute ("sr", sr), k = fsr >= 8000.0 && fsr <= 768000.0 ? sr / fsr : 1.0;                       // projekt zapisany przy innej czestotliwosci: polozenia i dlugosci na nowa
        auto at = [k, num] (const XmlElement& c, const char* n) { return (int64) std::llround (num (c, n, 0.0, 0.0, 1.0e12) * k); };
        auto fileId = [] (const String& fn) { const int v = fn.substring (1).getIntValue(); return v > 0 && v < 1000000000 && fn == "a" + String (v) + ".wav" ? v : 0; };
        for (auto& f : dir.findChildFiles (File::findFiles, false, "a*.wav")) idCounter = jmax (idCounter, fileId (f.getFileName()));      // plik zachowuje swoj numer, nowe nagrania dostaja wyzsze
        for (auto* xt : x->getChildWithTagNameIterator ("TRACK"))
        {
            if ((int) np->tracks.size() >= kMaxTracks) break; Track t; t.name = xt->getStringAttribute ("name").substring (0, 40); t.kind = jlimit (0, (int) kNumKinds - 1, xt->getIntAttribute ("kind"));
            t.vol = (float) num (*xt, "vol", 1.0, 0.0, 4.0); t.pan = (float) num (*xt, "pan", 0.0, -1.0, 1.0); t.mute = xt->getIntAttribute ("mute") != 0; t.solo = xt->getIntAttribute ("solo") != 0;
            for (auto* xc : xt->getChildWithTagNameIterator ("CLIP"))
            {
                const String fn = xc->getStringAttribute ("file"); if (! fn.matchesWildcard ("a*.wav", true) || fn.containsAnyOf ("/\\:")) continue;
                auto& a = cache[fn]; if (a == nullptr) { String e2; const int id = fileId (fn); a = readAudioFile (dir.getChildFile (fn), sr, id > 0 ? id : nextId(), e2, true); if (a == nullptr) { bad.add (fn); continue; } if (id > 0) have.insert (id); total += a->size(); if (total > (int64) (6.0 * 3600.0 * sr)) { e = String::fromUTF8 ("Projekt jest za duży."); return false; } }
                Clip c; c.a = a; c.start = at (*xc, "start"); c.off = (int) jlimit ((int64) 0, (int64) a->size(), k == 1.0 ? at (*xc, "off") : c.start + (int64) std::llround ((num (*xc, "off", 0.0, 0.0, 1.0e12) - num (*xc, "start", 0.0, 0.0, 1.0e12)) * k)); c.len = (int) jlimit ((int64) 0, (int64) (a->size() - c.off), (int64) std::llround ((num (*xc, "start", 0.0, 0.0, 1.0e12) + num (*xc, "len", 0.0, 0.0, 1.0e12)) * k) - c.start);
                c.gain = (float) num (*xc, "gain", 1.0, 0.0, 8.0); c.fadeIn = (int) jlimit ((int64) 0, (int64) c.len, at (*xc, "fi")); c.fadeOut = (int) jlimit ((int64) 0, (int64) c.len, at (*xc, "fo")); if (c.len > 0) t.clips.push_back (c);
            }
            np->tracks.push_back (std::move (t));
        }
        if (np->tracks.empty()) for (int k : { (int) kGuitar, (int) kBass, (int) kDrums }) { const String nm = defaultName (*np, k); np->tracks.emplace_back(); np->tracks.back().kind = k; np->tracks.back().name = nm; }
        ownDir = dir; ownPrint = print; onDisk = have; unread = bad;
        const SpinLock::ScopedLockType s (lock); proj = np; undo.clear(); redo.clear(); dirty = false; pos = 0; ++version; return true;
    }
    void newProject (const String& name)
    {
        auto np = std::make_shared<Project>(); np->name = cleanName (name); for (int k : { (int) kGuitar, (int) kBass, (int) kDrums }) { const String nm = defaultName (*np, k); np->tracks.emplace_back(); np->tracks.back().kind = k; np->tracks.back().name = nm; }
        const ScopedLock dl (disk); ownDir = File(); ownPrint = 0; onDisk.clear(); unread.clear();                                       // nowy projekt nigdy nie zapisuje sie na dawnym
        const SpinLock::ScopedLockType s (lock); proj = np; undo.clear(); redo.clear(); dirty = false; pos = 0; ++version;
    }
    void renameProject (const String& name) { editNoUndo ([&] (Project& p) { p.name = cleanName (name); }); }
    // stan wtyczki: tylko nazwa projektu (dzwiek lezy w folderze danych)
    String stateName; bool statePending = false;

    static String defaultName (const Project& p, int kind)
    {
        int cnt = 0; for (auto& t : p.tracks) if (t.kind == kind) ++cnt;
        const String base = eltlang::tr (kKindShort[kind]); return cnt == 0 ? base : base + " " + String (cnt + 1);
    }

private:
    struct RecTrack
    {
        int track = 0, kind = 0; std::unique_ptr<float[]> chunk[kMaxChunks]; std::atomic<int> ready { 0 };
        void grow (int upTo) { upTo = jmin (upTo, (int) kMaxChunks); for (int i = ready.load(); i < upTo; ++i) { chunk[i].reset (new (std::nothrow) float[(size_t) kChunk * 2]()); if (chunk[i] == nullptr) return; ready.store (i + 1, std::memory_order_release); } }
    };
    static Clip* clipPtr (Project& p, int ti, int ci) { if (ti < 0 || ti >= (int) p.tracks.size()) return nullptr; auto& cs = p.tracks[(size_t) ti].clips; return ci >= 0 && ci < (int) cs.size() ? &cs[(size_t) ci] : nullptr; }
    void addTrackLocked (int kind) { { const String nm = defaultName (*proj, kind); proj->tracks.emplace_back(); proj->tracks.back().kind = kind; proj->tracks.back().name = nm; } }
    void discardRecording() { recSet.reset(); recCount = 0; }
    void collectRecording()
    {
        if (recSet == nullptr) return; const int n = recCount.load(); auto set = std::move (recSet); recSet.reset();
        if (n < 256) return;
        std::vector<std::pair<int, std::shared_ptr<Audio>>> made;
        for (auto& rt : *set)
        {
            auto a = std::make_shared<Audio>(); a->ch[0].assign ((size_t) n, 0.0f); a->ch[1].assign ((size_t) n, 0.0f);
            for (int ci = 0; ci * kChunk < n; ++ci) { if (ci >= rt->ready.load()) break; const int m = jmin (kChunk, n - ci * kChunk); const float* c0 = rt->chunk[ci].get(); std::copy (c0, c0 + m, a->ch[0].begin() + ci * kChunk); std::copy (c0 + kChunk, c0 + kChunk + m, a->ch[1].begin() + ci * kChunk); rt->chunk[ci].reset(); }
            a->finish (nextId()); made.emplace_back (rt->track, a);
        }
        const int64 st = recStart;
        edit ([&] (Project& p) { for (auto& m : made) if (m.first >= 0 && m.first < (int) p.tracks.size()) { Clip c; c.a = m.second; c.start = st; c.len = m.second->size(); if (st > 0 && p.tracks[(size_t) m.first].kind != kDrums) c.fadeIn = jmin (c.len, edgeFor (sr)); p.tracks[(size_t) m.first].clips.push_back (c); } });
        recLevelMilli = 0; playing = false; ++version;
    }
    void convertRate (double from, double to)
    {
        std::map<int, std::shared_ptr<Audio>> cache; const double k = to / from;
        auto conv = [&] (Project& p) { for (auto& t : p.tracks) for (auto& c : t.clips) { if (c.a == nullptr) continue; auto& a = cache[c.a->id]; if (a == nullptr) a = resampled (*c.a, from, to, nextId());
            const int64 fin = (int64) std::llround ((double) c.end() * k), rel = (int64) std::llround ((double) (c.off - c.start) * k); c.a = a; c.start = (int64) std::llround ((double) c.start * k); c.off = (int) jlimit ((int64) 0, (int64) a->size(), c.start + rel); c.len = jmin ((int) (fin - c.start), a->size() - c.off);      // koniec z miejsca konca: podzielone klipy stykaja sie dalej co do probki
            c.fadeIn = (int) (c.fadeIn * k); c.fadeOut = (int) (c.fadeOut * k); } };
        editNoUndo (conv);
        std::vector<std::shared_ptr<Project>> u, d; { const SpinLock::ScopedLockType s (lock); u = undo; d = redo; }      // historia cofania tez, inaczej "Cofnij" przywracalo sciezki w dawnej czestotliwosci (zly stroj i miejsce)
        for (auto* h : { &u, &d }) for (auto& q : *h) { auto n = std::make_shared<Project> (*q); conv (*n); q = n; }
        { const SpinLock::ScopedLockType s (lock); undo.swap (u); redo.swap (d); }
        loopStart = (int64) std::llround ((double) loopStart.load() * k); loopEnd = (int64) std::llround ((double) loopEnd.load() * k);
        pos = (int64) std::llround ((double) pos.load() * k);
    }
    struct Voice { std::shared_ptr<const Project> p; int64 pos = 0; bool rec = false; };
    void retire (std::shared_ptr<const Project>& p) { if (p == nullptr) return; if (p != audioProj && p != keep) keep = std::move (p); else p.reset(); }      // ostatni wlasciciel nie ginie w watku audio
    void adopt() { if (incoming == nullptr) return; auto old = std::move (audioProj); audioProj = std::move (incoming); incoming = nullptr; if (old != was.p) retire (old); }
    void beginFade (std::shared_ptr<const Project> p, int64 at, bool rec, double sec) { retire (was.p); was.p = std::move (p); was.pos = at; was.rec = rec; fadeLen = fadeN = jmax (16, (int) (sec * sr)); }
    void part (const Project* now, int64 p, int m, float* l, float* r, bool rec)               // m <= fadeN i <= rozmiar tmp
    {
        float* a = tmp[0].data(); float* b = tmp[1].data(); const float k = 1.0f / (float) fadeLen;
        for (int q = 0; q < 2; ++q)
        {
            const Project* src = q == 0 ? now : was.p.get(); if (src == nullptr) continue;
            std::fill (a, a + m, 0.0f); std::fill (b, b + m, 0.0f); mixBlock (*src, q == 0 ? p : was.pos, m, a, b, q == 0 ? rec : was.rec, edgeFor (sr));
            for (int i = 0; i < m; ++i) { const float o = (float) (fadeN - 1 - i) * k, w = q == 0 ? 1.0f - o : o; l[i] += a[i] * w; if (r != nullptr) r[i] += b[i] * w; }
        }
        was.pos += m; fadeN -= m;
    }
    Voice was; std::shared_ptr<const Project> incoming, keep, trash; std::vector<float> tmp[2] { std::vector<float> (512, 0.0f), std::vector<float> (512, 0.0f) }; int fadeN = 0, fadeLen = 1; int64 expect = 0; bool running = false, playRec = false;
    void click (float* l, float* r, int n, int64 p)                                       // metronom: krotkie "tyk" na kazdej cwiartce przy tempie projektu
    {
        const double bpm = jlimit (30.0, 300.0, (double) clickBpm.load()); const int64 beat = (int64) (sr * 60.0 / bpm);
        for (int i = 0; i < n; ++i)
        {
            const int64 q = (p + i) % beat; if (q >= (int64) (0.03 * sr)) continue; const bool strong = ((p + i) / beat) % 4 == 0; const double t = (double) q / sr;
            const float v = (float) (std::sin (2.0 * MathConstants<double>::pi * (strong ? 1500.0 : 1000.0) * t) * std::exp (-t * 120.0) * 0.25); l[i] += v; if (r != nullptr) r[i] += v;
        }
    }
    double sr = 48000.0; mutable SpinLock lock; std::shared_ptr<Project> proj; std::shared_ptr<const Project> audioProj; std::vector<std::shared_ptr<Project>> undo, redo;
    std::unique_ptr<std::vector<std::unique_ptr<RecTrack>>> recSet; std::atomic<int> recCount { 0 }; int64 recStart = 0; int recChunks = kMinChunks; std::atomic<bool> recDone { false }, stopReq { false }; StringArray recStartTrackNames; int idCounter = 1000; double clickPhase = 0.0;
    static int64 fingerprint (const File& f) { return f.existsAsFile() ? f.loadFileAsString().hashCode64() : 0; }
    CriticalSection disk; File ownDir; int64 ownPrint = 0; std::set<int> onDisk; StringArray unread;                                        // folder tego egzemplarza, odcisk ostatniego projekt.xml, numery zapisanych juz nagran, pliki, ktorych nie dalo sie odczytac (nie kasowac)
};
} // namespace eltmulti
