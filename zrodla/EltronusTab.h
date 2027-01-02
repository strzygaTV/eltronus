// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRONUS - odtwarzacz tabulatur: wczytuje tabulature (tekst .txt albo Guitar Pro) i gra ja syntezowana struna
// (Karplus-Strong) PRZEZ wzmacniacz i kostki, tak jakby grala gitara wpieta do wejscia. Tylko odczyt i granie:
// nie ma tu zamiany dzwieku na tabulature. Perkusje z pliku przekazuje do automatu perkusyjnego.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "EltronusDrums.h"
#include "EltronusTuner.h"
#include "EltronusLang.h"
#include <random>

namespace elttab
{
using namespace juce;
enum { tHammer = 1, tPull = 2, tSlideUp = 4, tSlideDown = 8, tBend = 16, tVibrato = 32, tPM = 64, tDead = 128, tHarm = 256, tTie = 512, tLegato = tHammer | tPull | tSlideUp | tSlideDown };

struct Note { double b0 = 0.0, b1 = 0.0; int str = 0, fret = 0, midi = 0, tech = 0; float bend = 0.0f; int vel = 100; };       // b0/b1 w cwiercnutach; str 0 = najgrubsza
struct Track { String name; std::vector<int> open; std::vector<Note> notes; bool drums = false; std::vector<eltdrums::Ev> drumEv; };
struct Song
{
    String title; double bpm = 0.0; int beatsPerBar = 4; std::vector<Track> tracks; std::vector<double> bars; double lenBeats = 0.0;
    int firstGuitar() const { for (size_t i = 0; i < tracks.size(); ++i) if (! tracks[i].drums && ! tracks[i].notes.empty()) return (int) i; return -1; }
    int firstDrums() const { for (size_t i = 0; i < tracks.size(); ++i) if (tracks[i].drums && ! tracks[i].drumEv.empty()) return (int) i; return -1; }
    void finish()
    {
        lenBeats = 0.0; for (auto& t : tracks) { std::stable_sort (t.notes.begin(), t.notes.end(), [] (const Note& a, const Note& b) { return a.b0 < b.b0; });
                                                  for (auto& n : t.notes) lenBeats = jmax (lenBeats, n.b1); for (auto& e : t.drumEv) lenBeats = jmax (lenBeats, e.tick / (double) eltdrums::kTicks + 0.25); }
        if (bars.empty()) { const int bpb = jlimit (1, 32, beatsPerBar); for (double b = 0.0; b < lenBeats + 1e-6; b += bpb) bars.push_back (b); }
        if (! bars.empty()) lenBeats = jmax (lenBeats, bars.back());
        const int bpb = jlimit (1, 32, beatsPerBar); lenBeats = jmax ((double) bpb, std::ceil (lenBeats / bpb - 1e-6) * bpb);
    }
};

// ---------------- nazwy dzwiekow i stroje ----------------
inline int pitchClassOf (const String& s)
{
    if (s.isEmpty()) return -1; const juce_wchar c = CharacterFunctions::toUpperCase (s[0]); static const int base[7] = { 9, 11, 0, 2, 4, 5, 7 };
    int pc = (c == 'H') ? 11 : (c >= 'A' && c <= 'G') ? base[c - 'A'] : -1; if (pc < 0) return -1;
    if (s.length() > 1) { if (s[1] == '#') ++pc; else if (s[1] == 'b' && c != 'B') --pc; }
    return (pc + 12) % 12;
}
// stroj z liter na poczatku wierszy (od najgrubszej): szuka w strojach stroika, inaczej domyslny dla liczby strun
inline int guessTuning (const StringArray& labelsLowToHigh)
{
    const int n = labelsLowToHigh.size(); std::vector<int> pcs; for (auto& l : labelsLowToHigh) pcs.push_back (pitchClassOf (l));
    for (int i = 1; i < elttuner::kNumTunings; ++i)
    {
        const auto& t = elttuner::kTunings[i]; if (t.count != n) continue; bool ok = true;
        for (int k = 0; k < n && ok; ++k) if (pcs[(size_t) k] >= 0 && pcs[(size_t) k] != t.notes[k] % 12) ok = false;
        if (ok) return i;
    }
    for (int i = 1; i < elttuner::kNumTunings; ++i) if (elttuner::kTunings[i].count == n) return i;
    return 1;
}
inline std::vector<int> tuningNotes (int idx) { const auto& t = elttuner::kTunings[jlimit (1, elttuner::kNumTunings - 1, idx)]; return std::vector<int> (t.notes, t.notes + t.count); }

// ---------------- tabulatura tekstowa (ASCII): e|---3---5h7---|  ----------------
inline bool splitTabLine (const String& line, String& label, String& body)
{
    const String s = line.trim(); if (s.length() < 6) return false;
    int i = 0; if (! CharacterFunctions::isLetter (s[0])) return false; i = 1; if (i < s.length() && (s[i] == '#' || s[i] == 'b')) ++i;
    while (i < s.length() && s[i] == ' ') ++i; if (i >= s.length() || (s[i] != '|' && s[i] != ':')) return false;
    if (pitchClassOf (s.substring (0, 1)) < 0) return false;
    label = s.substring (0, i).trim(); body = s.substring (i);
    int dashes = 0; for (auto c : body) if (c == '-') ++dashes; return dashes >= 3;
}
inline double findBpm (const String& text)
{
    const auto low = text.toLowerCase(); int p = low.indexOf ("bpm");
    if (p > 0) { const String w = low.substring (jmax (0, p - 64), p); int e = w.length() - 1; while (e > 0 && w[e] == ' ') --e; int b = e; while (b > 0 && CharacterFunctions::isDigit (w[b - 1])) --b; const int v = w.substring (b, e + 1).getIntValue(); if (v >= 30 && v <= 400) return v; }
    p = low.indexOf ("tempo"); if (p >= 0) { auto r = low.substring (p + 5).trimCharactersAtStart (" :=").getIntValue(); if (r >= 30 && r <= 400) return r; }
    return 0.0;
}
static constexpr size_t kMaxTabNotes = 400000;                                // jak w plikach Guitar Pro
inline std::shared_ptr<Song> parseAsciiTab (const String& text, String& err)
{
    auto song = std::make_shared<Song>(); Track tr; tr.name = "Gitara"; auto lines = StringArray::fromLines (text);
    struct Ev { int col; int str; int fret; int tech; float bend; };
    std::vector<Ev> evs; std::vector<std::pair<int, int>> pm; std::vector<int> barCols; int colBase = 0, blocks = 0, nStr = 0; StringArray labels;
    for (int li = 0; li < lines.size() && li < 200000;)
    {
        String lab, body; if (! splitTabLine (lines[li], lab, body)) { ++li; continue; }
        StringArray labs, bodies; while (li < lines.size() && splitTabLine (lines[li], lab, body)) { labs.add (lab); bodies.add (body); ++li; }
        const int cnt = labs.size(); if (cnt < 4 || cnt > 8) continue;
        if (blocks == 0) { nStr = cnt; for (int k = cnt - 1; k >= 0; --k) labels.add (labs[k]); }
        if (cnt != nStr) continue; ++blocks;
        int maxLen = 0; std::vector<std::vector<juce_wchar>> rows;                 // znaki w tablicy: String[c] liczy od poczatku, dluga linia zawieszala okno
        for (int k = 0; k < cnt; ++k)
        {
            const String raw = bodies[k]; std::vector<juce_wchar> clean; int c = 0;
            for (auto ch : raw) { if (ch == '|' || ch == ':') { if (k == 0 && c > 0) barCols.push_back (colBase + c); continue; } clean.push_back (ch); ++c; }
            maxLen = jmax (maxLen, (int) clean.size()); rows.push_back (std::move (clean));
        }
        for (int k = 0; k < cnt; ++k)
        {
            const int str = cnt - 1 - k; const auto& r = rows[(size_t) k]; const int len = (int) r.size(); bool hadNote = false;
            auto num = [&r] (int a, int b) { int v = 0; for (int q = a; q < b; ++q) { if (! CharacterFunctions::isDigit (r[(size_t) q])) break; v = v * 10 + (int) (r[(size_t) q] - '0'); } return v; };
            for (int c = 0; c < len && evs.size() < kMaxTabNotes; ++c)
            {
                const juce_wchar ch = r[(size_t) c];
                if (CharacterFunctions::isDigit (ch))
                {
                    int e = c; while (e + 1 < len && CharacterFunctions::isDigit (r[(size_t) e + 1]) && e - c < 1) ++e;
                    const int fret = jlimit (0, 36, num (c, e + 1)); int tech = 0; float bend = 0.0f;
                    const bool harm = c > 0 && r[(size_t) c - 1] == '<';
                    if (harm) tech |= tHarm;
                    if (c > 0) { const juce_wchar pc = r[(size_t) c - 1]; if (pc == 'h' || pc == 'H') tech |= tHammer; else if (pc == 'p' || pc == 'P') tech |= tPull; else if (pc == '/' || pc == 's') tech |= tSlideUp; else if (pc == '\\') tech |= tSlideDown; }
                    if (e + 1 < len && r[(size_t) e + 1] == 'b')
                    {
                        tech |= tBend; int e2 = e + 1; while (e2 + 1 < len && CharacterFunctions::isDigit (r[(size_t) e2 + 1]) && e2 - e < 2) ++e2;
                        bend = e2 > e + 1 ? (float) (num (e + 2, e2 + 1) - fret) : 2.0f; if (bend <= 0.0f || bend > 4.0f) bend = 2.0f; e = e2;
                    }
                    if (e + 1 < len && r[(size_t) e + 1] == '~') tech |= tVibrato;
                    if ((tech & tLegato) != 0 && ! hadNote) tech &= ~tLegato;
                    evs.push_back ({ colBase + (harm ? c - 1 : c), str, fret, tech, bend }); hadNote = true; c = e;
                }
                else if (ch == 'x' || ch == 'X') evs.push_back ({ colBase + c, str, 0, tDead, 0.0f });
            }
        }
        // palm mute nad blokiem: "P.M.-----|" albo "PM ----"
        for (int up = 1; up <= 2; ++up)
        {
            const int pl = li - cnt - up; if (pl < 0) break; const String l0 = lines[pl]; if (! (l0.containsIgnoreCase ("P.M") || l0.containsIgnoreCase ("PM"))) continue;
            const String first = lines[li - cnt]; const int off = first.indexOf (first.trim()) + first.trim().indexOfAnyOf ("|:") + 1; int a = -1; std::vector<juce_wchar> lc; for (auto w : l0) lc.push_back (w); const String marks ("PpMm.-_|");
            for (int c = 0; c <= (int) lc.size(); ++c)
            {
                const bool mark = c < (int) lc.size() && marks.containsChar (lc[(size_t) c]);
                if (mark && a < 0) a = c; else if (! mark && a >= 0) { pm.push_back ({ colBase + jmax (0, a - off), colBase + jmax (0, c - off) }); a = -1; }
            }
            break;
        }
        colBase += maxLen + 1;
    }
    if (blocks == 0 || evs.empty())
    {
        // moze to sama perkusja?
        String e2; if (auto d = eltdrums::Machine::readDrumTab (text, e2)) { Track dt; dt.name = "Perkusja"; dt.drums = true; dt.drumEv = d->ev; song->tracks.push_back (dt); song->bpm = findBpm (text); song->beatsPerBar = 4; song->finish(); return song; }
        err = String::fromUTF8 ("Nie znaleziono tabulatury w tekście. Oczekiwane wiersze typu: e|---3---5h7---|"); return {};
    }
    std::sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b) { return a.col < b.col; });
    // ile znakow na szesnastke: z odstepu miedzy kreskami taktowymi (16 szesnastek w takcie 4/4), inaczej z najmniejszego odstepu miedzy dzwiekami
    int unit = 0;
    if (barCols.size() >= 2) { std::vector<int> d; for (size_t i = 1; i < barCols.size(); ++i) { const int w = barCols[i] - barCols[i - 1]; if (w >= 8) d.push_back (w); } if (! d.empty()) { std::sort (d.begin(), d.end()); const int w = d[d.size() / 2]; unit = jmax (1, (int) std::lround (w / 16.0)); if (std::abs (w - unit * 16) > 3) unit = 0; } }
    if (unit <= 0) { std::vector<int> cs; for (auto& e : evs) if (cs.empty() || cs.back() != e.col) cs.push_back (e.col); int mn = 1000; for (size_t i = 1; i < cs.size(); ++i) mn = jmin (mn, cs[i] - cs[i - 1]); unit = mn >= 1000 ? 2 : jlimit (1, 4, mn); }
    const double perChar = 0.25 / unit; const int col0 = barCols.empty() ? evs.front().col : jmin (evs.front().col, barCols.front() >= 0 ? 0 : 0);
    tr.open = tuningNotes (guessTuning (labels)); std::sort (pm.begin(), pm.end()); size_t pmI = 0; int pmEnd = -1;          // zakresy P.M. po kolei, razem z dzwiekami
    for (size_t i = 0; i < evs.size(); ++i)
    {
        const auto& e = evs[i]; Note n; n.b0 = (e.col - col0) * perChar;
        int nextCol = -1; for (size_t j = i + 1; j < evs.size(); ++j) if (evs[j].col > e.col) { nextCol = evs[j].col; break; }
        n.b1 = nextCol >= 0 ? (nextCol - col0) * perChar : n.b0 + 1.0; n.b1 = jmin (n.b1, n.b0 + 4.0);
        if (nextCol < 0 && ! barCols.empty()) { const double endB = (barCols.back() - col0) * perChar; if (endB > n.b0 + 0.05) n.b1 = jmin (n.b1, endB); }
        n.str = e.str; n.fret = e.fret; n.tech = e.tech; n.bend = e.bend;
        while (pmI < pm.size() && pm[pmI].first <= e.col) pmEnd = jmax (pmEnd, pm[pmI++].second);
        if (e.col < pmEnd) n.tech |= tPM;
        tr.notes.push_back (n);
    }
    for (auto c : barCols) { const double b = (c - col0) * perChar; if (b > 0.01 && (song->bars.empty() || b - song->bars.back() > 0.5)) song->bars.push_back (b); }
    song->bars.insert (song->bars.begin(), 0.0);
    song->tracks.push_back (tr);
    { String e2; if (auto d = eltdrums::Machine::readDrumTab (text, e2)) { Track dt; dt.name = "Perkusja"; dt.drums = true; dt.drumEv = d->ev; song->tracks.push_back (dt); } }      // ten sam plik z perkusja
    song->bpm = findBpm (text); song->finish(); return song;
}
inline void applyTuning (Track& t, const std::vector<int>& open)
{
    for (auto& n : t.notes) { const int s = jlimit (0, (int) open.size() - 1, n.str); int m = open[(size_t) s] + n.fret;
        if (n.tech & tHarm) { static const int add[25] = { 0,0,0,0,28,24,0,19,0,28,0,0,12,0,0,0,28,0,0,19,0,0,0,0,24 }; m = open[(size_t) s] + (n.fret <= 24 && add[n.fret] ? add[n.fret] : n.fret + 12); }
        n.midi = jlimit (12, 108, m); }
}

} // namespace elttab
#include "EltronusGP.h"
namespace elttab
{
// ---------------- synteza struny (Karplus-Strong), jeden glos na strune ----------------
class StringSynth
{
public:
    void prepare (double sampleRate) { sr = sampleRate; ex.assign (kSize, 0.0f); for (auto& v : voices) { v.buf.assign (kSize, 0.0f); v.active = false; } }
    void reset() { for (auto& v : voices) { std::fill (v.buf.begin(), v.buf.end(), 0.0f); v.active = false; } }
    void allOff() { for (auto& v : voices) if (v.active) v.t60 = jmin (v.t60, 0.05f); }
    // start dzwieku na strunie: legato = bez nowego szarpniecia (hammer, pull, slajd)
    void noteOn (const Note& n, double secPerBeat)
    {
        auto& v = voices[(size_t) jlimit (0, kVoices - 1, n.str)]; const double f0 = 440.0 * std::pow (2.0, (n.midi - 69) / 12.0);
        const float d = (float) jlimit (4.0, (double) kSize - 8.0, sr / f0);
        const bool legato = (n.tech & tLegato) != 0 && v.active; const bool slide = (n.tech & (tSlideUp | tSlideDown)) != 0;
        v.dTarget = d; v.dBase = d; if (! legato || ! slide) v.d = d; v.glide = slide && legato ? (float) (1.0 / (0.07 * sr)) : 1.0f;
        v.bendSemi = (n.tech & tBend) ? n.bend : 0.0f; v.bendPos = 0.0f; v.bendRate = (float) (1.0 / (jmax (0.06, 0.45 * (n.b1 - n.b0) * secPerBeat) * sr));
        v.vib = (n.tech & tVibrato) != 0; v.vibPh = 0.0f;
        const bool pmute = (n.tech & tPM) != 0, dead = (n.tech & tDead) != 0, harm = (n.tech & tHarm) != 0;
        v.t60 = dead ? 0.035f : pmute ? 0.22f : (float) jlimit (1.2, 5.0, 5.0 - (n.midi - 40) * 0.05);
        v.bright = atRate (dead ? 0.25f : pmute ? 0.32f : harm ? 0.92f : 0.62f);
        v.endBeat = n.b1; v.released = false; v.active = true; v.lp = 0.0f;
        const float amp = (n.vel / 127.0f) * (legato ? 0.35f : 1.0f) * (harm ? 0.5f : 1.0f) * (dead ? 0.6f : 1.0f);
        if (! legato || n.tech & tHammer || n.tech & tPull)
        {
            // szarpniecie: szum z filtrem (jasnosc kostki) i filtrem grzebieniowym (miejsce kostki przy mostku)
            const int len = (int) std::ceil (v.d) + 2; float lp = 0.0f; const int pick = jmax (1, (int) (v.d * 0.13f)); const float exK = atRate (dead ? 0.25f : pmute ? 0.45f : 0.75f), exG = amp * (float) std::sqrt (sr / 48000.0);      // pamiec przydzielona w prepare: watek audio nic nie przydziela
            for (int i = 0; i < len; ++i) { const float w = dist (rng); lp += exK * (w - lp); ex[(size_t) i] = lp; }
            for (int i = len - 1; i >= pick; --i) ex[(size_t) i] -= 0.9f * ex[(size_t) (i - pick)];
            for (int i = 0; i < len; ++i) { auto& s = v.buf[(size_t) ((v.w - len + i) & kMask)]; s = (legato ? s : 0.0f) + exG * ex[(size_t) i]; }
        }
    }
    void releaseUntil (double beat) { for (auto& v : voices) if (v.active && ! v.released && beat >= v.endBeat) { v.released = true; v.t60 = jmin (v.t60, 0.16f); } }
    // dodaje dzwiek do out (mono)
    void render (float* out, int n, float gain)
    {
        for (auto& v : voices)
        {
            if (! v.active) continue; float peak = 0.0f;
            for (int i = 0; i < n; ++i)
            {
                if ((i & 15) == 0)
                {
                    if (v.glide < 1.0f) v.d += (v.dTarget - v.d) * jmin (1.0f, v.glide * 16.0f * 3.0f); else v.d = v.dTarget;
                    float dd = v.d;
                    if (v.bendSemi != 0.0f) { v.bendPos = jmin (1.0f, v.bendPos + v.bendRate * 16.0f); dd /= std::pow (2.0f, v.bendSemi * v.bendPos / 12.0f); }
                    if (v.vib) { v.vibPh += (float) (MathConstants<double>::twoPi * 5.5 * 16.0 / sr); dd /= std::pow (2.0f, 0.22f * std::sin (v.vibPh) / 12.0f); }
                    // filtr w petli tez opoznia (przy tlumieniu dlonia o ponad 2 probki), wiec linia jest o tyle krotsza: struna stroi na calym gryfie
                    const float w0 = MathConstants<float>::twoPi / jmax (4.0f, dd), a = 1.0f - v.bright; const float own = std::atan2 (a * std::sin (w0), 1.0f - a * std::cos (w0)) / w0;
                    v.dNow = jlimit (2.0f, (float) kSize - 4.0f, dd - own);
                    v.g = std::pow (0.001f, dd / (v.t60 * (float) sr));
                }
                const float rp = (float) v.w - v.dNow; const int i0 = (int) std::floor (rp); const float fr = rp - (float) i0;
                const float y = v.buf[(size_t) (i0 & kMask)] * (1.0f - fr) + v.buf[(size_t) ((i0 + 1) & kMask)] * fr;
                v.lp += v.bright * (y - v.lp); const float s = v.lp * v.g;
                v.buf[(size_t) (v.w & kMask)] = s; v.w = (v.w + 1) & kMask; out[i] += gain * y; peak = jmax (peak, std::abs (y));
            }
            if (peak < 1.0e-5f && v.released) v.active = false;
            if (! std::isfinite (peak)) { std::fill (v.buf.begin(), v.buf.end(), 0.0f); v.active = false; }
        }
    }
    static constexpr int kVoices = 8, kSize = 8192, kMask = kSize - 1;
private:
    float atRate (float k) const { return 1.0f - (float) std::pow (1.0 - (double) k, 48000.0 / sr); }      // ta sama barwa przy kazdej czestotliwosci karty
    std::vector<float> ex = std::vector<float> ((size_t) kSize, 0.0f);
    struct Voice { std::vector<float> buf; int w = 0; float d = 100.0f, dTarget = 100.0f, dBase = 100.0f, dNow = 100.0f, glide = 1.0f, g = 0.99f, lp = 0.0f, bright = 0.6f, t60 = 3.0f;
                   float bendSemi = 0.0f, bendPos = 0.0f, bendRate = 0.0f, vibPh = 0.0f; bool vib = false, active = false, released = false; double endBeat = 0.0; };
    std::array<Voice, kVoices> voices; double sr = 48000.0; std::mt19937 rng { 1234u }; std::uniform_real_distribution<float> dist { -1.0f, 1.0f };
};

// ---------------- odtwarzacz (watek dzwieku) ----------------
struct PlayData { std::vector<Note> notes; double lenBeats = 4.0; };
class Player
{
public:
    std::atomic<bool> playing { false }, loop { true }, sync { true };
    std::atomic<float> bpm { 120.0f }, vol { 0.8f };
    std::atomic<double> curBeat { -1.0 }, startBeat { 0.0 };
    std::atomic<int> transport { 0 }, version { 1 };                        // 1 = wlasnie ruszyl, 2 = wlasnie stanal (odbiera procesor, zeby zgrac automat perkusyjny)
    std::atomic<bool> hostValid { false }, hostPlaying { false }; std::atomic<float> hostBpm { 0.0f };

    void prepare (double sampleRate) { fs = sampleRate; synth.prepare (sampleRate); scratch.assign (8192, 0.0f); was = false; }
    void setData (std::shared_ptr<PlayData> d) { std::shared_ptr<PlayData> old; const SpinLock::ScopedLockType l (lock); old = std::move (trash); pending.swap (d); dirty = true; }
    bool hasData() const { return ui != nullptr && ! ui->notes.empty(); }
    void setUiData (std::shared_ptr<PlayData> d) { ui = d; setData (d); ++version; }
    std::shared_ptr<PlayData> uiData() const { return ui; }

    // dodaje gitare z tabulatury do l (i r), przed wzmacniaczem
    void process (float* l, float* r, int n, const eltdrums::Machine::HostPos& hp)
    {
        hostValid = hp.valid; hostPlaying = hp.playing; hostBpm = (float) hp.bpm;
        { const SpinLock::ScopedTryLockType t (lock); if (t.isLocked() && dirty) { trash = std::move (data); data = std::move (pending); dirty = false; idx = 0; synth.allOff(); if (was) seek (pos); } }
        const bool useHost = sync.load() && hp.valid; const bool play = data != nullptr && ! data->notes.empty() && (useHost ? hp.playing : playing.load());
        if (play && ! was) { pos = useHost ? hp.ppq : startBeat.load(); seek (pos); if (! useHost) transport = 1; }
        if (! play && was) { synth.allOff(); if (! useHost) transport = 2; curBeat = -1.0; }
        was = play;
        if (n <= 0) return;
        const double tempo = jlimit (20.0, 400.0, useHost ? (std::isfinite (hp.bpm) && hp.bpm > 1.0 ? hp.bpm : 120.0) : (double) bpm.load());
        const double bps = tempo / 60.0 / fs, spb = 60.0 / tempo; const float g = vol.load() * 0.5f; if (volS < 0.0f) volS = g;
        if (play && useHost) { double hb = hp.ppq; if (loop.load() && data->lenBeats > 0.0) hb = std::fmod (jmax (0.0, hb), data->lenBeats); double off = std::abs (hb - pos); if (loop.load()) off = jmin (off, std::abs (data->lenBeats - off)); if (off > 0.05) { pos = hb; seek (pos); } }      // tuz przy zawinieciu petli koniec i poczatek to to samo miejsce
        for (int off = 0; off < n; off += 32)
        {
            const int m = jmin (32, n - off);
            if (play)
            {
                const double b1 = pos + m * bps; const auto& ns = data->notes;
                while (idx < ns.size() && ns[idx].b0 < b1) { if (ns[idx].b0 >= pos - 0.01) synth.noteOn (ns[idx], spb); ++idx; }
                synth.releaseUntil (pos); pos = b1;
                if (pos >= data->lenBeats)
                {
                    synth.releaseUntil (1.0e12);
                    if (useHost) { pos = loop.load() ? std::fmod (pos, data->lenBeats) : pos; seek (pos); }
                    else if (loop.load()) { const double sb = startBeat.load(); pos = sb < data->lenBeats - 0.01 ? sb : 0.0; seek (pos); }
                    else { playing = false; }
                }
                curBeat = pos;
            }
            std::fill (scratch.begin(), scratch.begin() + m, 0.0f); synth.render (scratch.data(), m, 1.0f); const float gi = (g - volS) / (float) m;      // glosnosc dochodzi plynnie
            for (int i = 0; i < m; ++i) { volS = i == m - 1 ? g : volS + gi; const float y = scratch[(size_t) i] * volS; l[off + i] += y; if (r != nullptr) r[off + i] += y; }
        }
    }
    int consumeTransport() { return transport.exchange (0); }
private:
    void seek (double b) { idx = 0; if (data == nullptr) return; const auto& ns = data->notes; while (idx < ns.size() && ns[idx].b0 < b - 0.01) ++idx; }      // ten sam zapas co przy graniu: nuta sprzed ulamka milisekundy (poczatek petli, skok w programie) nie ginie
    std::shared_ptr<PlayData> data, pending, trash, ui;      // trash: dawna tabulatura zwalniana w watku okna
    SpinLock lock; bool dirty = false, was = false; size_t idx = 0; float volS = -1.0f; double pos = 0.0, fs = 48000.0; StringSynth synth; std::vector<float> scratch;
};

// ---------------- wczytana tabulatura (watek wiadomosci): plik, wybrana sciezka, stroj ----------------
class TabDoc
{
public:
    enum { kindNone = 0, kindText = 1, kindGp = 2 };
    std::shared_ptr<Song> song; MemoryBlock raw; String name, ext; int kind = kindNone, track = -1, tuning = 0;     // tuning 0 = z pliku
    std::atomic<int> version { 1 };

    bool loadFile (const File& f, String& err)
    {
        if (! f.existsAsFile()) { err = String::fromUTF8 ("Nie udało się otworzyć pliku."); return false; }
        if (f.getSize() > 8 * 1024 * 1024) { err = String::fromUTF8 ("Plik z tabulaturą jest za duży (ponad 8 MB)."); return false; }
        MemoryBlock mb; if (! f.loadFileAsData (mb)) { err = String::fromUTF8 ("Nie udało się otworzyć pliku."); return false; }
        return loadData (mb, f.getFileExtension().toLowerCase().trimCharactersAtStart ("."), f.getFileName(), err);
    }
    bool loadText (const String& text, const String& nm, String& err) { MemoryBlock mb (text.toRawUTF8(), text.getNumBytesAsUTF8()); return loadData (mb, "txt", nm, err); }
    bool loadData (const MemoryBlock& mb, const String& extension, const String& nm, String& err)
    {
        std::shared_ptr<Song> s; int k = kindNone;
        if (gp::isGuitarProExt (extension)) { s = gp::read (mb, extension, err); k = kindGp; }
        else { const String text = elttext::fromBlock (mb); s = parseAsciiTab (text, err); k = kindText; }
        if (s == nullptr) return false;
        if (s->firstGuitar() < 0 && s->firstDrums() < 0) { err = "W tym pliku nie ma nut do zagrania."; return false; }
        song = s; raw = mb; name = nm.substring (0, 120); ext = extension; kind = k; track = s->firstGuitar(); tuning = 0; ++version; return true;
    }
    void clear() { song.reset(); raw.reset(); name.clear(); kind = kindNone; track = -1; ++version; }
    std::vector<int> openStrings() const
    {
        if (tuning > 0) return tuningNotes (tuning);
        if (song != nullptr && track >= 0 && track < (int) song->tracks.size() && ! song->tracks[(size_t) track].open.empty()) return song->tracks[(size_t) track].open;
        return tuningNotes (1);
    }
    std::shared_ptr<PlayData> playData() const
    {
        auto d = std::make_shared<PlayData>(); if (song == nullptr) return d; d->lenBeats = jmax (1.0, song->lenBeats);
        if (track >= 0 && track < (int) song->tracks.size() && ! song->tracks[(size_t) track].drums)
        {
            Track t = song->tracks[(size_t) track]; const auto use = openStrings();
            for (auto& n : t.notes) n.str = jlimit (0, (int) use.size() - 1, n.str - ((int) t.open.size() > 0 ? (int) t.open.size() - (int) use.size() : 0));
            applyTuning (t, use); d->notes = std::move (t.notes);
        }
        return d;
    }
    std::shared_ptr<eltdrums::MidiSeq> drumSeq() const
    {
        if (song == nullptr) return {}; const int di = song->firstDrums(); if (di < 0) return {};
        auto q = std::make_shared<eltdrums::MidiSeq>(); q->ev = song->tracks[(size_t) di].drumEv; q->beatsPerBar = song->beatsPerBar; q->fileBpm = song->bpm;
        if (q->ev.empty()) return {};
        eltdrums::Machine::finishSeq (*q, jmax (0.0, song->lenBeats - 0.05)); q->lenTicks = jmax (q->lenTicks, (int) std::lround (song->lenBeats * eltdrums::kTicks)); return q;
    }
    void save (XmlElement& x) const
    {
        if (song == nullptr || raw.getSize() == 0 || raw.getSize() > 2 * 1024 * 1024) return;     // stan wtyczki ma limit 4 MB
        x.setAttribute ("tabData", raw.toBase64Encoding()); x.setAttribute ("tabName", name); x.setAttribute ("tabExt", ext); x.setAttribute ("tabTrack", track); x.setAttribute ("tabTuning", tuning);
    }
    void load (const XmlElement& x)
    {
        clear(); const String b64 = x.getStringAttribute ("tabData"); if (b64.isEmpty() || b64.length() > 3 * 1024 * 1024) return;
        MemoryBlock mb; if (! mb.fromBase64Encoding (b64)) return;
        const String ex = x.getStringAttribute ("tabExt", "txt").toLowerCase().retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789").substring (0, 5);
        String nm = x.getStringAttribute ("tabName"); if (! CharPointer_UTF8::isValidString (nm.toRawUTF8(), (int) std::strlen (nm.toRawUTF8()))) nm = "?";
        String err; if (! loadData (mb, ex, nm, err)) return;
        const int t = x.getIntAttribute ("tabTrack", track); if (t >= 0 && t < (int) song->tracks.size() && ! song->tracks[(size_t) t].drums) track = t;
        tuning = jlimit (0, elttuner::kNumTunings - 1, x.getIntAttribute ("tabTuning", 0)); ++version;
    }
};

// ---------------- widok tabulatury: struny poziomo, numery progow, kreski taktowe, kursor ----------------
class TabView : public Component
{
public:
    static constexpr float kPxBeat = 64.0f;
    std::function<void (double)> onSeek;
    void setData (std::shared_ptr<PlayData> d, int strings, std::vector<double> barsIn) { data = std::move (d); nStr = jlimit (4, 8, strings); bars = std::move (barsIn); scroll = 0.0f; repaint(); }
    void setCursor (double b)
    {
        if (std::abs (b - cursor) < 1e-4) return; cursor = b; const float x = (float) b * kPxBeat - scroll;
        if (b >= 0.0 && (x > getWidth() * 0.75f || x < 0.0f)) scroll = jmax (0.0f, (float) b * kPxBeat - getWidth() * 0.25f);
        repaint();
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff0e1528)); const float top = 24.0f, gap = (getHeight() - top - 18.0f) / (float) jmax (1, nStr - 1);
        g.setColour (Colour (0xff3b5488)); for (int s = 0; s < nStr; ++s) g.drawHorizontalLine ((int) (top + s * gap), 0.0f, (float) getWidth());
        g.setFont (Font (FontOptions (10.0f)));
        for (size_t i = 0; i < bars.size(); ++i)
        {
            const float x = (float) bars[i] * kPxBeat - scroll + 6.0f; if (x < -2 || x > getWidth()) continue;
            g.setColour (Colour (0xff6d86bd)); g.drawVerticalLine ((int) x, top, top + (nStr - 1) * gap); g.setColour (Colour (0xff7f93bd)); g.drawText (String ((int) i + 1), (int) x + 3, 4, 30, 14, Justification::centredLeft);
        }
        if (data == nullptr || data->notes.empty())
        {
            g.setColour (Colour (0xff9fb2da)); g.setFont (Font (FontOptions (13.0f)));
            g.drawFittedText (eltlang::tr ("Wczytaj tabulaturę: plik tekstowy (.txt) albo Guitar Pro (.gp3, .gp4, .gp5, .gpx, .gp). Możesz też wkleić tabulaturę ze schowka."), getLocalBounds().reduced (20), Justification::centred, 3);
            return;
        }
        const Font big (FontOptions (12.5f, Font::bold)), small (FontOptions (9.0f));
        for (auto& n : data->notes)
        {
            const float x = (float) n.b0 * kPxBeat - scroll + 12.0f; if (x < -30.0f) continue; if (x > getWidth() + 10) break;
            const float y = top + (nStr - 1 - jlimit (0, nStr - 1, n.str)) * gap; String t = (n.tech & tDead) ? String ("x") : String (n.fret);
            if (n.tech & tHarm) t = "<" + t + ">";
            if (n.tech & tBend) t << "b";
            if (n.tech & tVibrato) t << "~";
            const bool now = cursor >= n.b0 && cursor < n.b1; const int w = 10 + 7 * t.length();
            g.setColour (Colour (0xff0e1528)); g.fillRect (x - 2.0f, y - 7.0f, (float) w - 6.0f, 14.0f);
            g.setFont (big); g.setColour (now ? Colour (0xffb9dcff) : (n.tech & tPM) ? Colour (0xff8fb0e8) : Colour (0xffd6e4ff)); g.drawText (t, (int) x - 2, (int) y - 8, w, 16, Justification::centredLeft);
            g.setFont (small); g.setColour (Colour (0xff6d86bd));
            if (n.tech & tPM) g.drawText ("PM", (int) x - 2, (int) (top + (nStr - 1) * gap + 4), 20, 11, Justification::centredLeft);
            if (n.tech & tLegato) g.drawText ((n.tech & tHammer) ? "h" : (n.tech & tPull) ? "p" : (n.tech & tSlideUp) ? "/" : "\\", (int) x - 11, (int) y - 10, 10, 10, Justification::centred);
        }
        if (cursor >= 0.0) { const float x = (float) cursor * kPxBeat - scroll + 12.0f; g.setColour (Colour (0xff2f7df6)); g.fillRect (x - 1.0f, 2.0f, 2.5f, (float) getHeight() - 4.0f); }
    }
    void mouseDown (const MouseEvent& e) override { if (onSeek) onSeek (jmax (0.0, (double) ((e.x - 12.0f + scroll) / kPxBeat))); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { scroll = jmax (0.0f, scroll - (w.deltaY + w.deltaX) * 400.0f); repaint(); }
private:
    std::shared_ptr<PlayData> data; std::vector<double> bars; int nStr = 6; float scroll = 0.0f; double cursor = -1.0;
};

// ---------------- okno "Tabulatura" ----------------
class TabPanel : public Component, private Timer
{
public:
    TabPanel (Player& pl, TabDoc& d, eltdrums::Machine& dm, std::atomic<bool>& linkFlag, bool standaloneApp) : p (pl), doc (d), drums (dm), link (linkFlag), standalone (standaloneApp)
    {
        const Colour cBar (0xff18264a), cBlue (0xff2f7df6), cText (0xffd6e4ff), cAcc (0xffb9dcff), cLine (0xff24365e), cDim (0xff7f93bd);
        auto btn = [&] (TextButton& b, const char* t) { b.setButtonText (eltlang::tr (t)); b.setColour (TextButton::buttonColourId, cBar); b.setColour (TextButton::buttonOnColourId, cBlue); b.setColour (TextButton::textColourOffId, cText); b.setColour (TextButton::textColourOnId, Colours::white); addAndMakeVisible (b); };
        auto box = [&] (ComboBox& c) { c.setColour (ComboBox::backgroundColourId, cBar); c.setColour (ComboBox::textColourId, cText); c.setColour (ComboBox::outlineColourId, cLine); c.setColour (ComboBox::arrowColourId, cAcc); addAndMakeVisible (c); };
        auto lab = [&] (Label& l, const char* t) { l.setText (eltlang::tr (t), dontSendNotification); l.setColour (Label::textColourId, cDim); l.setFont (Font (FontOptions (11.0f, Font::bold))); addAndMakeVisible (l); };
        auto sld = [&] (Slider& s, double lo, double hi, const char* suf) { s.setSliderStyle (Slider::LinearHorizontal); s.setTextBoxStyle (Slider::TextBoxRight, false, 64, 20); s.setRange (lo, hi, 1.0); s.setTextValueSuffix (suf);
            s.setColour (Slider::trackColourId, cBlue); s.setColour (Slider::thumbColourId, cAcc); s.setColour (Slider::backgroundColourId, cBar); s.setColour (Slider::textBoxTextColourId, cText); s.setColour (Slider::textBoxOutlineColourId, cLine); addAndMakeVisible (s); };
        btn (loadBtn, "Wczytaj tabulaturę…"); loadBtn.onClick = [this] { chooseFile(); };
        loadBtn.setTooltip (eltlang::tr ("Plik tekstowy (.txt) albo Guitar Pro (.gp3, .gp4, .gp5, .gpx, .gp)"));
        btn (pasteBtn, "Wklej ze schowka"); pasteBtn.setTooltip (eltlang::tr ("Wkleja tabulaturę skopiowaną ze strony albo z pliku (schowek)"));
        pasteBtn.onClick = [this] { String err; if (doc.loadText (SystemClipboard::getTextFromClipboard(), eltlang::tr ("Tabulatura ze schowka"), err)) afterLoad(); else note (eltlang::tr (err)); };
        nameL.setColour (Label::textColourId, cText); nameL.setFont (Font (FontOptions (12.5f, Font::bold))); nameL.setMinimumHorizontalScale (0.6f); addAndMakeVisible (nameL);
        lab (trackL, "ŚCIEŻKA"); box (trackBox); trackBox.onChange = [this] { const int id = trackBox.getSelectedId() - 1; if (id >= 0 && id != doc.track) { doc.track = id; doc.tuning = 0; rebuild(); } };
        lab (tuneL, "STRÓJ"); box (tuneBox); tuneBox.addItem (eltlang::tr ("Strój z pliku"), 1); for (int i = 1; i < elttuner::kNumTunings; ++i) tuneBox.addItem (eltlang::tr (elttuner::kTunings[i].name), i + 1);
        tuneBox.onChange = [this] { doc.tuning = jmax (0, tuneBox.getSelectedId() - 1); rebuild(); };
        btn (playBtn, "START"); playBtn.onClick = [this] { if (! p.hasData()) { chooseFile(); return; } p.playing = ! p.playing.load(); };
        btn (homeBtn, "Od początku"); homeBtn.onClick = [this] { p.startBeat = 0.0; if (p.playing.load()) { p.playing = false; startAgain = 2; } view.setCursor (0.0); };
        btn (loopBtn, "Pętla"); loopBtn.setClickingTogglesState (true); loopBtn.onClick = [this] { p.loop = loopBtn.getToggleState(); };
        btn (syncBtn, "Tempo z programu muzycznego"); syncBtn.setClickingTogglesState (true); syncBtn.onClick = [this] { p.sync = syncBtn.getToggleState(); };
        syncBtn.setTooltip (eltlang::tr ("Włączone: tabulatura gra razem z programem muzycznym, w jego tempie (start i stop tam). Wyłączone: własne tempo i przycisk START."));
        btn (linkBtn, "Razem z perkusją"); linkBtn.setClickingTogglesState (true); linkBtn.onClick = [this] { link = linkBtn.getToggleState(); if (link.load()) pushDrums(); };
        linkBtn.setTooltip (eltlang::tr ("START włącza też automat perkusyjny w tym samym tempie. Jeśli plik ma ścieżkę perkusji, automat zagra ją."));
        lab (bpmL, "TEMPO"); sld (bpmS, 30, 300, " BPM"); bpmS.onValueChange = [this] { p.bpm = (float) bpmS.getValue(); if (link.load()) drums.bpm = (float) bpmS.getValue(); };
        lab (volL, "GŁOŚNOŚĆ"); sld (volS, 0, 150, " %"); volS.onValueChange = [this] { p.vol = (float) volS.getValue() / 100.0f; };
        hint.setColour (Label::textColourId, cDim); hint.setFont (Font (FontOptions (11.0f))); addAndMakeVisible (hint);
        hint.setText (eltlang::tr ("Tabulatura gra przez wzmacniacz i kostki, jak gitara wpięta do wejścia. Klik w tabulaturę = start od tego miejsca. Kółko myszy = przewijanie."), dontSendNotification);
        view.onSeek = [this] (double b) { p.startBeat = b; view.setCursor (b); if (p.playing.load()) { p.playing = false; startAgain = 2; } };
        addAndMakeVisible (view); setSize (1000, 330); startTimerHz (30); refresh();
    }
    ~TabPanel() override { stopTimer(); }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff070a14)); g.setColour (Colour (0xff0e1528)); g.fillRoundedRectangle (8.0f, 8.0f, getWidth() - 16.0f, 112.0f, 6.0f);
        g.setColour (Colour (0xff24365e)); g.drawRoundedRectangle (8.0f, 8.0f, getWidth() - 16.0f, 112.0f, 6.0f, 1.0f);
    }
    void resized() override
    {
        const int x0 = 20, W = getWidth(); int y = 16;
        loadBtn.setBounds (x0, y, 178, 26); pasteBtn.setBounds (x0 + 184, y, 150, 26); nameL.setBounds (x0 + 342, y, 260, 26); trackL.setBounds (x0 + 610, y, 64, 26); trackBox.setBounds (x0 + 674, y, W - x0 - 694, 26);
        y += 34; playBtn.setBounds (x0, y, 92, 26); homeBtn.setBounds (x0 + 98, y, 110, 26); loopBtn.setBounds (x0 + 214, y, 70, 26); linkBtn.setBounds (x0 + 290, y, 150, 26); tuneL.setBounds (x0 + 452, y, 52, 26); tuneBox.setBounds (x0 + 504, y, W - x0 - 524, 26);
        y += 34; syncBtn.setBounds (x0, y, 220, 26); const int sx = standalone ? x0 : x0 + 230;
        bpmL.setBounds (sx, y, 52, 26); bpmS.setBounds (sx + 52, y, 300, 26); volL.setBounds (sx + 366, y, 74, 26); volS.setBounds (sx + 440, y, W - sx - 460, 26);
        view.setBounds (12, 128, W - 24, getHeight() - 160); hint.setBounds (16, getHeight() - 28, W - 32, 20);
    }
    void loadForTest (const File& f) { String err; if (doc.loadFile (f, err)) afterLoad(); }           // (testy)
private:
    void note (const String& t) { eltlang::alertBox (MessageBoxIconType::InfoIcon, eltlang::tr ("Tabulatura"), t); }
    void chooseFile()
    {
        chooser = std::make_unique<FileChooser> (eltlang::tr ("Wybierz tabulaturę (.txt, .gp3, .gp4, .gp5, .gpx, .gp)"), File(), "*.txt;*.tab;*.gp3;*.gp4;*.gp5;*.gpx;*.gp");
        Component::SafePointer<TabPanel> safe (this);
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe] (const FileChooser& fc)
        { if (safe == nullptr) return; const auto f = fc.getResult(); if (f == File()) return; String err; if (safe->doc.loadFile (f, err)) safe->afterLoad(); else safe->note (eltlang::tr (err)); });
    }
    void afterLoad()
    {
        p.playing = false; p.startBeat = 0.0; if (doc.song != nullptr && doc.song->bpm >= 30.0) p.bpm = (float) jlimit (30.0, 300.0, doc.song->bpm);
        if (doc.song != nullptr && doc.song->firstDrums() >= 0) { link = true; pushDrums(); }
        rebuild(); refresh();
    }
    void pushDrums()
    {
        auto q = doc.drumSeq(); if (q == nullptr) return;
        drums.setSeq (q); drums.midiName = (doc.name + String::fromUTF8 (" \xe2\x80\x93 ") + eltlang::tr ("perkusja")).substring (0, 120); drums.mode = eltdrums::modeMidi; drums.on = true; drums.bpm = p.bpm.load(); ++drums.version;
    }
    void rebuild() { p.setUiData (doc.playData()); ++doc.version; }
    void refresh()
    {
        nameL.setText (doc.song != nullptr ? doc.name : eltlang::tr ("(nie wczytano tabulatury)"), dontSendNotification);
        trackBox.clear (dontSendNotification);
        if (doc.song != nullptr)
            for (size_t i = 0; i < doc.song->tracks.size(); ++i)
            {
                const auto& t = doc.song->tracks[i]; String nm = t.name.isNotEmpty() ? t.name : eltlang::tr ("Ścieżka") + " " + String ((int) i + 1);
                trackBox.addItem (t.drums ? eltlang::tr ("Perkusja") + ": " + nm : nm, (int) i + 1); trackBox.setItemEnabled ((int) i + 1, ! t.drums && ! t.notes.empty());
            }
        trackBox.setSelectedId (doc.track + 1, dontSendNotification); tuneBox.setSelectedId (doc.tuning + 1, dontSendNotification);
        loopBtn.setToggleState (p.loop.load(), dontSendNotification); syncBtn.setToggleState (p.sync.load(), dontSendNotification); linkBtn.setToggleState (link.load(), dontSendNotification);
        bpmS.setValue (p.bpm.load(), dontSendNotification); volS.setValue (p.vol.load() * 100.0, dontSendNotification); syncBtn.setVisible (! standalone);
        if (doc.song != nullptr && p.uiData() == nullptr) p.setUiData (doc.playData());
        view.setData (p.uiData(), (int) doc.openStrings().size(), doc.song != nullptr ? doc.song->bars : std::vector<double>());
        lastDoc = doc.version.load();
    }
    void timerCallback() override
    {
        if (doc.version.load() != lastDoc) refresh();
        if (startAgain > 0 && --startAgain == 0) p.playing = true;
        const bool hostRuns = ! standalone && p.sync.load() && p.hostValid.load(); const bool run = hostRuns ? p.hostPlaying.load() : p.playing.load();
        playBtn.setEnabled (! hostRuns); playBtn.setButtonText (hostRuns ? eltlang::tr ("z programu") : (run ? "STOP" : "START")); playBtn.setToggleState (run, dontSendNotification);
        bpmS.setEnabled (! hostRuns); if (hostRuns && p.hostBpm.load() > 1.0f) bpmS.setValue (p.hostBpm.load(), dontSendNotification);
        const double c = p.curBeat.load(); view.setCursor (c >= 0.0 ? c : p.startBeat.load());
    }
    Player& p; TabDoc& doc; eltdrums::Machine& drums; std::atomic<bool>& link; bool standalone; int lastDoc = -1, startAgain = 0;
    TextButton loadBtn, pasteBtn, playBtn, homeBtn, loopBtn, syncBtn, linkBtn; ComboBox trackBox, tuneBox; Slider bpmS, volS; Label nameL, trackL, tuneL, bpmL, volL, hint; TabView view; std::unique_ptr<FileChooser> chooser;
};

class TabWindow : public DocumentWindow
{
public:
    TabWindow (Player& pl, TabDoc& d, eltdrums::Machine& dm, std::atomic<bool>& link, bool standalone, LookAndFeel* lf)
        : DocumentWindow (String ("NAPIERDALATOR") + String::fromUTF8 (" \xe2\x80\x93 ") + eltlang::tr ("Tabulatura"), Colour (0xff070a14), DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true); panel = std::make_unique<TabPanel> (pl, d, dm, link, standalone); if (lf != nullptr) panel->setLookAndFeel (lf);
        eltlang::eltfit::setContent (*this, panel.get(), false); setResizable (false, false); setAlwaysOnTop (true);
    }
    ~TabWindow() override { panel->setLookAndFeel (nullptr); clearContentComponent(); }
    void closeButtonPressed() override { setVisible (false); }
    std::unique_ptr<TabPanel> panel;
};
} // namespace elttab
