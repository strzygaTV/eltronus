// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRONUS - odczyt plikow Guitar Pro (tylko odczyt): .gp3 / .gp4 / .gp5 (format binarny), .gpx (Guitar Pro 6) i .gp (Guitar Pro 7/8).
// Bierze z pliku tylko to, co potrzebne do zagrania: sciezki, stroj, dzwieki gitary (struna, prog, techniki) i uderzenia perkusji.
// Opis formatu na podstawie otwartych projektow PyGuitarPro (LGPL) i alphaTab (MPL); kod napisany od nowa.
// Plik moze byc uszkodzony albo zlosliwy: kazdy odczyt sprawdza granice, rozmiary sa ograniczone.
#pragma once
#include <juce_core/juce_core.h>
#include "EltronusText.h"

namespace elttab { namespace gp {
using namespace juce;

inline bool isGuitarProExt (const String& e) { return e == "gp3" || e == "gp4" || e == "gp5" || e == "gpx" || e == "gp"; }

struct Fail {};
#ifndef GPDBG
 #define GPDBG(a, b)
#endif                                                               // przerwanie odczytu uszkodzonego pliku

// ---------- wspolne: takty (metrum, powtorzenia) i budowanie utworu ----------
struct MBar { int num = 4, den = 4; bool repOpen = false; int repClose = 0; int altMask = 0; double tempo = 0.0; };
struct RawNote { int bar = 0; double pos = 0.0, len = 1.0; int str = 0, fret = 0, tech = 0; float bend = 0.0f; bool tie = false; int vel = 100; };
struct RawTrack { String name; bool drums = false; std::vector<int> open; std::vector<RawNote> notes; };

// kolejnosc taktow z rozwinietymi powtorzeniami (i zakonczeniami 1., 2.)
inline std::vector<int> playOrder (const std::vector<MBar>& mb)
{
    std::vector<int> out; const int n = (int) mb.size(); int i = 0, start = 0, pass = 1; std::vector<int> done ((size_t) n, 0);
    while (i < n && (int) out.size() < 4000)
    {
        if (mb[(size_t) i].repOpen && (i != start || pass == 1)) { if (i != start) { start = i; pass = 1; } }
        const int alt = mb[(size_t) i].altMask;
        if (alt == 0 || (alt & (1 << jlimit (0, 30, pass - 1))) != 0) out.push_back (i);
        if (mb[(size_t) i].repClose > 0 && (alt == 0 || (alt & (1 << jlimit (0, 30, pass - 1))) != 0))
        {
            if (done[(size_t) i] < mb[(size_t) i].repClose) { ++done[(size_t) i]; ++pass; i = start; continue; }
            done[(size_t) i] = 0; pass = 1; start = i + 1;
        }
        ++i;
    }
    return out;
}
static constexpr size_t kMaxNotes = 1000000; static const char* const kTooLong = "Ta tabulatura jest za długa.";
inline std::shared_ptr<Song> buildSong (const String& title, double tempo, const std::vector<MBar>& mb, std::vector<RawTrack>& tracks, String& err)
{
    if (mb.empty() || tracks.empty()) { err = "W tym pliku nie ma nut do zagrania."; return {}; }
    auto song = std::make_shared<Song>(); song->title = title; song->bpm = tempo > 20.0 ? tempo : 120.0; song->beatsPerBar = jlimit (1, 32, (int) std::lround (mb[0].num * 4.0 / jmax (1, mb[0].den)));
    std::vector<double> barLen; for (auto& b : mb) barLen.push_back (jlimit (0.25, 64.0, b.num * 4.0 / jmax (1, b.den)));
    const auto order = playOrder (mb); std::vector<std::vector<double>> starts ((size_t) mb.size());
    double t = 0.0; for (int bi : order) { starts[(size_t) bi].push_back (t); song->bars.push_back (t); t += barLen[(size_t) bi]; }
    size_t work = 0;                                                         // spreparowany maly plik potrafi opisac miliony nut: liczymy razem z powtorzeniami
    for (auto& rt : tracks)
    {
        Track tr; tr.name = rt.name.trim().substring (0, 60); tr.drums = rt.drums; tr.open = rt.open;
        std::sort (rt.notes.begin(), rt.notes.end(), [] (const RawNote& a, const RawNote& b) { return a.bar != b.bar ? a.bar < b.bar : a.pos < b.pos; });
        for (auto& rn : rt.notes)
        {
            if (rn.bar < 0 || rn.bar >= (int) mb.size()) continue;
            for (double s : starts[(size_t) rn.bar])
            {
                if (++work > kMaxNotes) { err = String::fromUTF8 (kTooLong); return {}; }
                const double b0 = s + rn.pos;
                if (rt.drums) { const int midi = rn.fret; if (nd::pieceFromMidi (midi) >= 0 && tr.drumEv.size() < 200000) tr.drumEv.push_back ({ (int) std::lround (b0 * eltdrums::kTicks), (uint8) midi, (uint8) jlimit (1, 127, rn.vel) }); continue; }
                if (rn.tie)                                                   // przedluzenie poprzedniego dzwieku na tej strunie
                { int look = 2048; for (auto it = tr.notes.rbegin(); it != tr.notes.rend() && --look >= 0; ++it) if (it->str == rn.str && it->b1 <= b0 + 0.02 && it->b1 >= b0 - 8.0) { it->b1 = jmax (it->b1, b0 + rn.len); break; } continue; }
                if (tr.notes.size() >= 400000) break;
                Note n; n.b0 = b0; n.b1 = b0 + jmax (0.05, rn.len); n.str = rn.str; n.fret = rn.fret; n.tech = rn.tech; n.bend = rn.bend; n.vel = rn.vel; tr.notes.push_back (n);
            }
        }
        std::sort (tr.drumEv.begin(), tr.drumEv.end(), [] (const eltdrums::Ev& a, const eltdrums::Ev& b) { return a.tick < b.tick; });
        if (! tr.notes.empty() || ! tr.drumEv.empty()) song->tracks.push_back (std::move (tr));
    }
    if (song->tracks.empty()) { err = "W tym pliku nie ma nut do zagrania."; return {}; }
    song->finish(); return song;
}
// ---------- Guitar Pro 3 / 4 / 5 (binarny) ----------
class BinReader
{
public:
    BinReader (const MemoryBlock& m) : d ((const uint8*) m.getData()), n (m.getSize()) {}
    void need (size_t k) const { if (k > n || p > n - k) throw Fail(); }
    int u8() { need (1); return d[p++]; }
    int s8() { need (1); return (int) (int8) d[p++]; }
    bool b() { return u8() != 0; }
    int i16() { need (2); const int v = (int) (int16) (d[p] | (d[p + 1] << 8)); p += 2; return v; }
    int i32() { need (4); const int v = (int) ((uint32) d[p] | ((uint32) d[p + 1] << 8) | ((uint32) d[p + 2] << 16) | ((uint32) d[p + 3] << 24)); p += 4; return v; }
    void skip (int k) { if (k < 0) throw Fail(); need ((size_t) k); p += (size_t) k; }
    String str (int size, int len) { const int c = size > 0 ? size : len; if (c < 0 || c > 100000) throw Fail(); need ((size_t) c); const int l = jlimit (0, c, len >= 0 ? len : size); String s = elttext::fromBytes (d + p, (size_t) l); p += (size_t) c; return s; }
    String byteStr (int size) { const int l = u8(); return str (size, l); }
    String intStr() { const int l = i32(); return str (l, l); }
    String intByteStr() { const int d1 = i32() - 1; return byteStr (d1); }
    size_t pos() const { return p; }
    bool atEnd() const { return p >= n; }
private:
    const uint8* d; size_t n; size_t p = 0;
};

class GP345
{
public:
    std::shared_ptr<Song> read (const MemoryBlock& mb, String& err)
    {
        try { return parse (mb, err); }
        catch (Fail&) { err = String::fromUTF8 ("Ten plik Guitar Pro jest uszkodzony albo ma nieznaną wersję."); return {}; }
    }
private:
    int ver = 0, sub = 0; bool clip = false; BinReader* r = nullptr;
    bool v500() const { return ver == 5 && sub == 0; }
    std::shared_ptr<Song> parse (const MemoryBlock& mb, String& err)
    {
        BinReader rd (mb); r = &rd; const String vs = rd.byteStr (30);
        if (vs.startsWith ("CLIPBOARD")) clip = true;
        const int vp = vs.indexOf (" v"); if (vp < 0 || ! (vs.startsWith ("FICHIER GUITAR PRO") || clip)) { err = "To nie jest plik Guitar Pro 3, 4 ani 5."; return {}; }
        ver = vs.substring (vp + 2).getIntValue(); sub = vs.fromFirstOccurrenceOf (".", false, false).getIntValue();
        if (ver < 3 || ver > 5) { err = "To nie jest plik Guitar Pro 3, 4 ani 5."; return {}; }
        if (clip && ver >= 4) { r->skip (16); if (ver == 5) r->skip (12); }
        String title = r->intByteStr(); r->intByteStr(); const String artist = r->intByteStr(); r->intByteStr(); r->intByteStr();
        if (ver == 5) r->intByteStr();
        r->intByteStr(); r->intByteStr(); r->intByteStr(); { const int nc = r->i32(); if (nc < 0 || nc > 1000) throw Fail(); for (int i = 0; i < nc; ++i) r->intByteStr(); }
        if (ver < 5) r->b();                                                  // triplet feel
        if (ver >= 4) { r->i32(); for (int i = 0; i < 5; ++i) { r->i32(); r->intStr(); } }          // tekst piosenki
        if (ver == 5)
        {
            if (! v500()) { r->i32(); r->i32(); r->skip (11); }               // RSE master
            r->skip (4 * 2 + 4 * 4 + 4); r->i16(); for (int i = 0; i < 10; ++i) r->intByteStr();      // ustawienia strony
            r->intByteStr();                                                  // nazwa tempa
        }
        GPDBG ("po stronie", r->pos());
        double tempo = r->i32();
        if (ver == 5 && ! v500()) r->b();
        if (ver == 5) { r->s8(); r->i32(); } else { r->i32(); if (ver == 4) r->s8(); }
        std::vector<int> chanPerc (64, 0); for (int i = 0; i < 64; ++i) { r->i32(); r->skip (6); r->skip (2); chanPerc[(size_t) i] = (i % 16 == 9); }
        GPDBG ("po kanalach", r->pos());
        if (ver == 5) { r->skip (19 * 2); r->i32(); }                         // znaki kierunku (coda, segno...) + pogłos master
        const int nBars = r->i32(), nTracks = r->i32(); if (nBars <= 0 || nBars > 5000 || nTracks <= 0 || nTracks > 128) throw Fail();
        std::vector<MBar> mbars; mbars.reserve ((size_t) nBars);
        for (int i = 0; i < nBars; ++i) mbars.push_back (readHeader (i > 0 ? &mbars.back() : nullptr, mbars));
        GPDBG ("po naglowkach", r->pos());
        std::vector<RawTrack> tracks ((size_t) nTracks);
        for (int t = 0; t < nTracks; ++t) readTrack (tracks[(size_t) t], t, chanPerc);
        GPDBG ("po sciezkach", r->pos());
        if (ver == 5) r->skip (v500() ? 2 : 1);
        std::vector<std::vector<int>> lastFret ((size_t) nTracks, std::vector<int> (8, 0));
        for (int b = 0; b < nBars; ++b)
            for (int t = 0; t < nTracks; ++t)
            {
                const int voices = ver == 5 ? 2 : 1;
                for (int v = 0; v < voices; ++v) { GPDBG ("voice", r->pos()); const int nb = r->i32(); if (nb < 0 || nb > 512) throw Fail(); double pos = 0.0; for (int k = 0; k < nb; ++k) { pos += readBeat (tracks[(size_t) t], b, pos, lastFret[(size_t) t]); GPDBG ("beat end", r->pos()); } }
                if (ver == 5 && ! r->atEnd()) r->u8();                         // podzial linii (na koncu pliku bywa pominiety)
            }
        if (title.isEmpty()) title = artist;
        return buildSong (title, tempo, mbars, tracks, err);
    }
    MBar readHeader (const MBar* prev, const std::vector<MBar>& all)
    {
        MBar h; if (prev != nullptr) { h.num = prev->num; h.den = prev->den; }
        if (ver == 5 && prev != nullptr) r->skip (1);
        const int f = r->u8();
        if (f & 1) h.num = jlimit (1, 32, r->s8());
        if (f & 2) h.den = jlimit (1, 64, r->s8());
        h.repOpen = (f & 4) != 0;
        if (f & 8) { const int c = r->s8(); h.repClose = ver == 5 ? jmax (0, c - 1) : jmax (0, c); if (ver < 5 && h.repClose == 0) h.repClose = 1; }
        if (ver < 5 && (f & 16)) { const int v = r->u8(); int existing = 0; for (auto it = all.rbegin(); it != all.rend(); ++it) { if (it->repOpen) break; existing |= it->altMask; } h.altMask = ((1 << jlimit (0, 30, v)) - 1) ^ existing; }
        if (f & 32) { r->intByteStr(); r->skip (4); }
        if (f & 64) { r->s8(); r->s8(); }
        if (ver == 5)
        {
            if (f & 16) h.altMask = r->u8();
            if (f & 3) r->skip (4);
            if ((f & 16) == 0) r->skip (1);
            r->u8();                                                          // triplet feel
        }
        return h;
    }
    void readTrack (RawTrack& t, int idx, const std::vector<int>& chanPerc)
    {
        if (ver == 5 && (idx == 0 || v500())) r->skip (1);
        const int f = r->u8(); t.drums = (f & 1) != 0; t.name = r->byteStr (40);
        const int ns = r->i32(); if (ns < 0 || ns > 7) throw Fail(); std::vector<int> tun; for (int i = 0; i < 7; ++i) { const int v = r->i32(); if (i < ns) tun.push_back (jlimit (0, 127, v)); }
        r->i32(); const int ch = r->i32() - 1; r->i32(); if (ch >= 0 && ch < 64 && chanPerc[(size_t) ch]) t.drums = true;
        r->i32(); r->i32(); r->skip (4);                                     // progi, kapodaster, kolor
        if (ver == 5)
        {
            r->i16(); r->u8(); r->u8();                                       // ustawienia, akcentowanie, bank
            r->u8(); r->skip (12); r->skip (12);                              // RSE: humanize + 3 int + 12 bajtow
            r->i32(); r->i32(); r->i32(); if (v500()) { r->i16(); r->skip (1); } else r->i32();
            if (! v500()) { r->skip (4); r->intByteStr(); r->intByteStr(); }
        }
        for (int i = (int) tun.size() - 1; i >= 0; --i) t.open.push_back (tun[(size_t) i]);       // w pliku od najwyzszej struny
    }
    static double durBeats (int v, bool dotted, int tuplet)
    {
        double q = 4.0 / (double) (1 << jlimit (0, 6, v + 2)); if (dotted) q *= 1.5;
        static const int en[] = { 3, 5, 6, 7, 9, 10, 11, 12, 13 }, ti[] = { 2, 4, 4, 4, 8, 8, 8, 8, 8 };
        for (int k = 0; k < 9; ++k) if (tuplet == en[k]) q = q * ti[k] / en[k];
        return q;
    }
    void readChord()
    {
        const bool nf = r->b();
        if (! nf) { r->intByteStr(); const int ff = r->i32(); if (ff != 0) r->skip (6 * 4); return; }
        if (ver == 3) { r->b(); r->skip (3); r->i32(); r->i32(); r->i32(); r->i32(); r->i32(); r->b(); r->byteStr (22); r->i32(); r->i32(); r->i32(); r->i32(); r->skip (6 * 4); r->i32(); r->skip (2 * 4 * 3); r->skip (7); r->skip (1); return; }
        r->b(); r->skip (3); r->u8(); r->u8(); r->u8(); r->i32(); r->i32(); r->b(); r->byteStr (22); r->u8(); r->u8(); r->u8(); r->i32(); r->skip (7 * 4); r->u8(); r->skip (5 * 3); r->skip (7); r->skip (1); r->skip (7); r->b();
    }
    void readBend() { r->s8(); r->i32(); const int n = r->i32(); if (n < 0 || n > 100) throw Fail(); bendMax = 0; for (int i = 0; i < n; ++i) { r->i32(); const int v = r->i32(); bendMax = jmax (bendMax, v); r->b(); } }
    void readMix()
    {
        const int instr = r->s8(); if (ver == 5) { r->i32(); r->i32(); r->i32(); if (v500()) { r->i16(); r->skip (1); } else r->i32(); if (v500()) r->skip (1); }
        int vals[6]; for (auto& v : vals) v = r->s8(); if (ver == 5) r->intByteStr(); const int tempo = r->i32(); (void) instr;
        for (int i = 0; i < 6; ++i) if (vals[i] >= 0) r->s8();
        if (tempo >= 0) { r->s8(); if (ver == 5 && ! v500()) r->b(); }
        if (ver >= 4) r->s8();
        if (ver == 5) { r->s8(); if (! v500()) { r->intByteStr(); r->intByteStr(); } }
    }
    double readBeat (RawTrack& t, int bar, double pos, std::vector<int>& lastFret)
    {
        const int f = r->u8(); int status = 1; if (f & 0x40) status = r->u8();
        const int dv = r->s8(); int tup = 0; if (f & 0x20) tup = r->i32(); const double len = durBeats (dv, (f & 1) != 0, tup);
        if (f & 0x02) readChord();
        if (f & 0x04) r->intByteStr();
        bool beatVib = false, beatHarm = false;
        if (f & 0x08)
        {
            if (ver == 3) { const int f1 = r->u8(); beatVib = (f1 & 1) != 0; beatHarm = (f1 & 12) != 0; if (f1 & 32) { const int s = r->u8(); r->i32(); (void) s; } if (f1 & 64) { r->s8(); r->s8(); } }
            else { const int f1 = r->s8(), f2 = r->s8(); if (f1 & 32) r->s8(); if (f2 & 4) readBend(); if (f1 & 64) { r->s8(); r->s8(); } if (f2 & 2) r->s8(); }
        }
        if (f & 0x10) readMix();
        const int sf = r->u8(); const int ns = (int) t.open.size();
        for (int s = 6; s >= 0; --s)                                          // bit 7-numer struny; struna 1 = najwyzsza
        {
            if (! (sf & (1 << s))) continue; const int stringNo = 7 - s;      // 1..7
            RawNote n; n.bar = bar; n.pos = pos; n.len = len; n.str = ns - stringNo; readNote (n, stringNo, lastFret);
            if (beatVib) n.tech |= tVibrato;
            if (beatHarm) n.tech |= tHarm;
            if (status != 2 && status != 0 && n.str >= 0) { if (t.drums) n.str = 0; t.notes.push_back (n); }
        }
        if (ver == 5) { const int f2 = r->i16(); if (f2 & 0x800) r->u8(); }
        return status == 0 ? 0.0 : len;
    }
    void readNote (RawNote& n, int stringNo, std::vector<int>& lastFret)
    {
        const int f = r->u8(); int type = 1;
        if (f & 0x20) type = r->u8();
        if (ver < 5 && (f & 0x01)) { r->s8(); r->s8(); }
        if (f & 0x10) { const int dyn = r->s8(); n.vel = jlimit (1, 127, 15 + 16 * (dyn - 1)); }
        if (f & 0x20) { const int fr = r->s8(); n.fret = (fr >= 0 && fr < 100) ? fr : 0; }
        if (f & 0x80) { r->s8(); r->s8(); }
        if (ver == 5) { if (f & 0x01) r->skip (8); r->u8(); }
        if (type == 2) { n.tie = true; n.fret = lastFret[(size_t) jlimit (0, 7, stringNo)]; }
        if (type == 3) n.tech |= tDead;
        if (f & 0x08) readNoteEffects (n);
        lastFret[(size_t) jlimit (0, 7, stringNo)] = n.fret;
    }
    void readGrace() { if (ver == 5) { r->u8(); r->u8(); r->u8(); r->u8(); r->u8(); } else { r->s8(); r->u8(); r->u8(); r->s8(); } }
    void readNoteEffects (RawNote& n)
    {
        if (ver == 3)
        {
            const int f = r->u8(); if (f & 2) n.tech |= tHammer;
            if (f & 1) { readBend(); n.tech |= tBend; n.bend = bendMax / 50.0f; }
            if (f & 16) readGrace();
            if (f & 4) n.tech |= tSlideUp;
            return;
        }
        const int f1 = r->s8(), f2 = r->s8();
        if (f1 & 2) n.tech |= tHammer;
        if (f2 & 2) n.tech |= tPM;
        if (f2 & 64) n.tech |= tVibrato;
        if (f1 & 1) { readBend(); if (bendMax > 0) { n.tech |= tBend; n.bend = jlimit (0.5f, 4.0f, bendMax / 50.0f); } }
        if (f1 & 16) readGrace();
        if (f2 & 4) r->s8();                                                  // tremolo picking
        if (f2 & 8) { const int s = ver == 5 ? r->u8() : r->s8(); if (s & 3) n.tech |= tSlideUp; }
        if (f2 & 16) { const int ht = r->s8(); if (ver == 5) { if (ht == 2) { r->u8(); r->s8(); r->u8(); } else if (ht == 3) r->u8(); } if (ht == 1) n.tech |= tHarm; }
        if (f2 & 32) { r->s8(); r->s8(); }                                    // tryl
    }
    int bendMax = 0;
};

// ---------- Guitar Pro 6 (.gpx: kontener BCFZ/BCFS) i 7/8 (.gp: zip) -> score.gpif (XML) ----------
inline bool gpxUnpack (const MemoryBlock& in, MemoryBlock& gpif)
{
    const auto* d = (const uint8*) in.getData(); const size_t n = in.getSize(); if (n < 8) return false;
    std::vector<uint8> fs;
    if (std::memcmp (d, "BCFZ", 4) == 0)
    {
        const int expected = (int) (d[4] | (d[5] << 8) | (d[6] << 16) | ((uint32) d[7] << 24)); if (expected <= 0 || expected > 64 * 1024 * 1024) return false;
        size_t byte = 8; int bit = 8; int cur = 0;
        auto readBit = [&] () -> int { if (bit >= 8) { if (byte >= n) throw Fail(); cur = d[byte++]; bit = 0; } return (cur >> (7 - bit++)) & 1; };
        auto bits = [&] (int c) { int v = 0; for (int i = c - 1; i >= 0; --i) v |= readBit() << i; return v; };
        auto bitsRev = [&] (int c) { int v = 0; for (int i = 0; i < c; ++i) v |= readBit() << i; return v; };
        fs.reserve ((size_t) expected);
        try
        {
            while ((int) fs.size() < expected)
            {
                if (readBit() == 1)
                {
                    const int ws = bits (4); const int off = bitsRev (ws), sz = bitsRev (ws); const int src = (int) fs.size() - off; const int cnt = jmin (off, sz);
                    if (src < 0 || cnt < 0) return false; for (int i = 0; i < cnt; ++i) fs.push_back (fs[(size_t) (src + i)]);
                }
                else { const int sz = bitsRev (2); for (int i = 0; i < sz; ++i) fs.push_back ((uint8) bits (8)); }
            }
        }
        catch (Fail&) {}
        if (fs.size() < 4) return false; fs.erase (fs.begin(), fs.begin() + 4);  // naglowek BCFS
    }
    else if (std::memcmp (d, "BCFS", 4) == 0) fs.assign (d + 4, d + n);
    else return false;
    auto i32 = [&] (size_t o) -> int { if (o + 4 > fs.size()) throw Fail(); return (int) (fs[o] | (fs[o + 1] << 8) | (fs[o + 2] << 16) | ((uint32) fs[o + 3] << 24)); };
    const size_t sector = 0x1000;
    try
    {
        for (size_t off = sector; off + 3 < fs.size(); off += sector)
        {
            if (i32 (off) != 2) continue;
            String name; for (size_t k = 0; k < 127 && off + 4 + k < fs.size() && fs[off + 4 + k] != 0; ++k) name << (juce_wchar) fs[off + 4 + k];
            const int size = i32 (off + 0x8c); if (size < 0 || (size_t) size > fs.size()) return false;
            std::vector<uint8> data; size_t ptr = off + 0x94; int guard = 0;
            while (guard++ < 100000) { const int sec = i32 (ptr); ptr += 4; if (sec == 0) break; const size_t so = (size_t) sec * sector; if (sec < 0 || so >= fs.size()) return false;
                                       const size_t take = jmin (sector, fs.size() - so); if (data.size() < (size_t) size) data.insert (data.end(), fs.begin() + (long) so, fs.begin() + (long) (so + take)); off = jmax (off, so); }
            if (name == "score.gpif") { gpif.replaceAll (data.data(), jmin ((size_t) size, data.size())); return true; }
        }
    }
    catch (Fail&) { return false; }
    return false;
}

// Glebokosc znacznikow przed czytaniem: czytnik XML wola sam siebie, wiec tysiace poziomow w spreparowanym pliku konczyly program.
// Prawdziwy plik ma kilkanascie poziomow i nie ma definicji <!DOCTYPE / <!ENTITY.
inline bool xmlDepthOk (const String& xml, int maxDepth = 200)
{
    const char* p = xml.toRawUTF8(); int depth = 0;
    auto skipTo = [&p] (const char* end) { if (const char* e = std::strstr (p, end)) p = e + std::strlen (end); else p += std::strlen (p); };
    while ((p = std::strchr (p, '<')) != nullptr)
    {
        if (std::strncmp (p, "<!--", 4) == 0) { p += 4; skipTo ("-->"); continue; }
        if (std::strncmp (p, "<![CDATA[", 9) == 0) { p += 9; skipTo ("]]>"); continue; }
        if (p[1] == '!') return false;
        if (p[1] == '?') { p += 2; skipTo ("?>"); continue; }
        if (p[1] == '/') { if (--depth <= 0) return true; ++p; continue; }
        if (++depth > maxDepth) return false;
        char q = 0, last = 0; for (++p; *p != 0; ++p) { if (q != 0) { if (*p == q) q = 0; continue; } if (*p == '"' || *p == '\'') { q = *p; last = 0; continue; } if (*p == '>') break; if (*p == '<') return false; if (! CharacterFunctions::isWhitespace (*p)) last = *p; }
        if (last == '/' && --depth <= 0) return true;
    }
    return true;
}
inline std::shared_ptr<Song> readGpif (const String& xmlText, String& err)
{
    if (! xmlDepthOk (xmlText)) { err = String::fromUTF8 ("Ten plik Guitar Pro jest uszkodzony albo ma nieznaną wersję."); return {}; }
    std::unique_ptr<XmlElement> root (XmlDocument::parse (xmlText));
    if (root == nullptr || ! root->hasTagName ("GPIF")) { err = String::fromUTF8 ("Ten plik Guitar Pro jest uszkodzony albo ma nieznaną wersję."); return {}; }
    auto ints = [] (const String& s) { std::vector<int> v; StringArray a; a.addTokens (s, " ", ""); a.removeEmptyStrings(); for (auto& x : a) v.push_back (x.getIntValue()); return v; };
    auto childText = [] (const XmlElement* e, const char* tag) { auto* c = e != nullptr ? e->getChildByName (tag) : nullptr; return c != nullptr ? c->getAllSubText().trim() : String(); };
    auto byId = [] (const XmlElement* list, const char* tag) { std::map<int, const XmlElement*> m; if (list != nullptr) for (auto* c : list->getChildWithTagNameIterator (tag)) m[c->getIntAttribute ("id", -1)] = c; return m; };
    auto prop = [] (const XmlElement* e, const char* name) -> const XmlElement* { if (e == nullptr) return nullptr; if (auto* ps = e->getChildByName ("Properties")) for (auto* p : ps->getChildWithTagNameIterator ("Property")) if (p->getStringAttribute ("name") == name) return p; return nullptr; };

    String title = childText (root->getChildByName ("Score"), "Title"); double tempo = 0.0;
    if (auto* mt = root->getChildByName ("MasterTrack")) if (auto* au = mt->getChildByName ("Automations"))
        for (auto* a : au->getChildWithTagNameIterator ("Automation")) if (childText (a, "Type") == "Tempo" && childText (a, "Bar").getIntValue() == 0) { tempo = childText (a, "Value").upToFirstOccurrenceOf (" ", false, false).getDoubleValue(); break; }
    // sciezki
    std::vector<RawTrack> tracks; std::vector<std::vector<int>> artMidi;
    if (auto* ts = root->getChildByName ("Tracks"))
        for (auto* t : ts->getChildWithTagNameIterator ("Track"))
        {
            if (tracks.size() >= 64) break;
            RawTrack rt; rt.name = childText (t, "Name"); std::vector<int> arts;
            const XmlElement* tun = prop (t, "Tuning"); if (tun == nullptr) if (auto* st = t->getChildByName ("Staves")) if (auto* s0 = st->getChildByName ("Staff")) tun = prop (s0, "Tuning");
            if (tun != nullptr) for (int v : ints (childText (tun, "Pitches"))) rt.open.push_back (jlimit (0, 127, v));
            if (auto* is = t->getChildByName ("InstrumentSet"))
            {
                if (childText (is, "Type") == "drumKit") rt.drums = true;
                if (auto* els = is->getChildByName ("Elements")) for (auto* el : els->getChildWithTagNameIterator ("Element")) if (auto* as = el->getChildByName ("Articulations")) for (auto* a : as->getChildWithTagNameIterator ("Articulation")) arts.push_back (childText (a, "OutputMidiNumber").getIntValue());
            }
            bool perc = false; std::function<void (const XmlElement*)> scan = [&] (const XmlElement* e) { if (e->getStringAttribute ("table") == "Percussion") perc = true; for (auto* c : e->getChildIterator()) scan (c); }; scan (t);
            if (perc) rt.drums = true;
            if (rt.open.empty() && ! rt.drums) rt.open = { 40, 45, 50, 55, 59, 64 };
            tracks.push_back (rt); artMidi.push_back (arts);
        }
    auto bars = byId (root->getChildByName ("Bars"), "Bar"); auto voices = byId (root->getChildByName ("Voices"), "Voice"); auto beats = byId (root->getChildByName ("Beats"), "Beat");
    auto notes = byId (root->getChildByName ("Notes"), "Note"); auto rhythms = byId (root->getChildByName ("Rhythms"), "Rhythm");
    auto rhythmLen = [&] (int id) -> double
    {
        auto it = rhythms.find (id); if (it == rhythms.end()) return 1.0; const auto* rh = it->second; const String nv = childText (rh, "NoteValue");
        double q = nv == "Whole" ? 4.0 : nv == "Half" ? 2.0 : nv == "Quarter" ? 1.0 : nv == "Eighth" ? 0.5 : nv == "16th" ? 0.25 : nv == "32nd" ? 0.125 : nv == "64th" ? 0.0625 : nv == "128th" ? 0.03125 : nv == "DoubleWhole" ? 8.0 : 1.0;
        if (auto* ad = rh->getChildByName ("AugmentationDot")) { const int c = ad->getIntAttribute ("count", 1); q *= c >= 2 ? 1.75 : c == 1 ? 1.5 : 1.0; }
        if (auto* tp = rh->getChildByName ("PrimaryTuplet")) { const int nu = tp->getIntAttribute ("num", 1), de = tp->getIntAttribute ("den", 1); if (nu > 0 && de > 0) q = q * de / nu; }
        return q;
    };
    // kazdy takt, glos, uderzenie i nuta sa czytane z XML raz, a potem brane z pamieci (te same moga byc uzyte w tysiacach miejsc)
    std::map<int, std::vector<int>> voicesOf, beatsOf; struct BeatInfo { bool grace = false; double len = 1.0; std::vector<int> notes; }; std::map<int, BeatInfo> beatOf; struct NoteInfo { bool use = false; RawNote n; }; std::map<std::pair<int, int>, NoteInfo> noteOf;
    auto listOf = [&] (std::map<int, std::vector<int>>& cache, int id, const XmlElement* e, const char* tag) -> const std::vector<int>& { auto it = cache.find (id); if (it == cache.end()) it = cache.emplace (id, ints (childText (e, tag))).first; return it->second; };
    auto beatInfo = [&] (int id, const XmlElement* beat) -> const BeatInfo&
    {
        auto it = beatOf.find (id); if (it != beatOf.end()) return it->second;
        BeatInfo b; b.grace = beat->getChildByName ("GraceNotes") != nullptr; const auto* rr = beat->getChildByName ("Rhythm"); b.len = rhythmLen (rr != nullptr ? rr->getIntAttribute ("ref", -1) : -1); b.notes = ints (childText (beat, "Notes"));
        return beatOf.emplace (id, std::move (b)).first->second;
    };
    auto readNote = [&] (const XmlElement* note, size_t ti) -> NoteInfo
    {
        NoteInfo out; RawNote& n = out.n; const auto& rt = tracks[ti]; const int ns = (int) rt.open.size();
        if (auto* tie = note->getChildByName ("Tie")) n.tie = tie->getBoolAttribute ("destination");
        if (rt.drums)
        {
            int midi = -1;
            if (auto* ia = note->getChildByName ("InstrumentArticulation")) { const int k = ia->getAllSubText().getIntValue(); if (k >= 0 && k < (int) artMidi[ti].size()) midi = artMidi[ti][(size_t) k]; }
            if (midi < 0) if (auto* pe = prop (note, "Element")) { static const int map[17][3] = { {35,35,35},{38,38,37},{56,56,56},{56,56,56},{56,56,56},{43,43,43},{45,45,45},{47,47,47},{48,48,48},{50,50,50},{42,46,46},{44,44,44},{57,57,57},{49,49,49},{55,55,55},{51,51,53},{52,52,52} };
                                                                const int e = childText (pe, "Element").getIntValue(); const auto* pv = prop (note, "Variation"); const int v = pv != nullptr ? jlimit (0, 2, childText (pv, "Variation").getIntValue()) : 0; if (e >= 0 && e < 17) midi = map[e][v]; }
            if (midi < 0) if (auto* pm = prop (note, "Midi")) midi = childText (pm, "Number").getIntValue();
            if (midi == 53) midi = 51;
            if (midi > 0 && ! n.tie) { n.fret = midi; out.use = true; }
            return out;
        }
        const auto* ps = prop (note, "String"); const auto* pf = prop (note, "Fret"); if (ps == nullptr) return out;
        const int s = childText (ps, "String").getIntValue(); n.str = jlimit (0, jmax (0, ns - 1), s); n.fret = pf != nullptr ? jlimit (0, 99, childText (pf, "Fret").getIntValue()) : 0;
        if (prop (note, "PalmMuted") != nullptr) n.tech |= tPM;
        if (prop (note, "Muted") != nullptr) n.tech |= tDead;
        if (prop (note, "HopoDestination") != nullptr) n.tech |= tHammer;
        if (auto* sl = prop (note, "Slide")) { const int fl = childText (sl, "Flags").getIntValue(); if (fl & 3) n.tech |= tSlideUp; }
        if (prop (note, "Bended") != nullptr) { float mx = 0.0f; for (const char* k : { "BendMiddleValue", "BendDestinationValue" }) if (auto* bv = prop (note, k)) mx = jmax (mx, (float) childText (bv, "Float").getDoubleValue()); if (mx > 0.0f) { n.tech |= tBend; n.bend = jlimit (0.5f, 4.0f, mx / 50.0f); } }
        if (auto* ht = prop (note, "HarmonicType")) if (childText (ht, "HType") != "NoHarmonic" && childText (ht, "HType").isNotEmpty()) n.tech |= tHarm;
        if (note->getChildByName ("Vibrato") != nullptr) n.tech |= tVibrato;
        out.use = true; return out;
    };
    size_t steps = 0, made = 0;
    std::vector<MBar> mbars; int barNo = 0;
    if (auto* mbs = root->getChildByName ("MasterBars"))
        for (auto* m : mbs->getChildWithTagNameIterator ("MasterBar"))
        {
            if (barNo >= 5000) break;
            MBar h; if (! mbars.empty()) { h.num = mbars.back().num; h.den = mbars.back().den; }
            const String tsig = childText (m, "Time"); if (tsig.containsChar ('/')) { h.num = jlimit (1, 32, tsig.upToFirstOccurrenceOf ("/", false, false).getIntValue()); h.den = jlimit (1, 64, tsig.fromFirstOccurrenceOf ("/", false, false).getIntValue()); }
            if (auto* rp = m->getChildByName ("Repeat")) { h.repOpen = rp->getBoolAttribute ("start"); if (rp->getBoolAttribute ("end")) h.repClose = jlimit (1, 16, rp->getIntAttribute ("count", 2) - 1); }
            for (int a : ints (childText (m, "AlternateEndings"))) if (a >= 1 && a <= 30) h.altMask |= 1 << (a - 1);
            const auto barIds = ints (childText (m, "Bars"));
            for (size_t ti = 0; ti < barIds.size() && ti < tracks.size(); ++ti)
            {
                auto bi = bars.find (barIds[ti]); if (bi == bars.end()) continue; auto& rt = tracks[ti];
                for (int vid : listOf (voicesOf, barIds[ti], bi->second, "Voices"))
                {
                    if (++steps > 4 * kMaxNotes) { err = String::fromUTF8 (kTooLong); return {}; }
                    auto vi = voices.find (vid); if (vid < 0 || vi == voices.end()) continue; double pos = 0.0;
                    for (int bid : listOf (beatsOf, vid, vi->second, "Beats"))
                    {
                        if (++steps > 4 * kMaxNotes) { err = String::fromUTF8 (kTooLong); return {}; }
                        auto be = beats.find (bid); if (be == beats.end()) continue; const auto& beat = beatInfo (bid, be->second);
                        if (beat.grace) continue;
                        for (int nid : beat.notes)
                        {
                            if (++steps > 4 * kMaxNotes || made > kMaxNotes) { err = String::fromUTF8 (kTooLong); return {}; }
                            auto ni = notes.find (nid); if (ni == notes.end()) continue; const std::pair<int, int> key (nid, (int) ti); auto it = noteOf.find (key); if (it == noteOf.end()) it = noteOf.emplace (key, readNote (ni->second, ti)).first;
                            if (! it->second.use) continue; RawNote n = it->second.n; n.bar = barNo; n.pos = pos; n.len = beat.len; rt.notes.push_back (n); ++made;
                        }
                        pos += beat.len;
                    }
                }
            }
            mbars.push_back (h); ++barNo;
        }
    return buildSong (title, tempo, mbars, tracks, err);
}

inline std::shared_ptr<Song> read (const MemoryBlock& mb, const String& ext, String& err)
{
    if (mb.getSize() < 32) { err = String::fromUTF8 ("Ten plik Guitar Pro jest uszkodzony albo ma nieznaną wersję."); return {}; }
    const auto* d = (const uint8*) mb.getData();
    if (d[0] == 'P' && d[1] == 'K')                                           // .gp (Guitar Pro 7/8): zip z Content/score.gpif
    {
        MemoryInputStream in (mb, false); ZipFile zf (in);
        if (const auto* e = zf.getEntry ("Content/score.gpif"))
        {
            if (e->uncompressedSize > 64 * 1024 * 1024) { err = String::fromUTF8 ("Plik z tabulaturą jest za duży (ponad 8 MB)."); return {}; }
            std::unique_ptr<InputStream> s (zf.createStreamForEntry (*e)); if (s != nullptr) return readGpif (elttext::fromStream (*s), err);
        }
        err = String::fromUTF8 ("Ten plik Guitar Pro jest uszkodzony albo ma nieznaną wersję."); return {};
    }
    if (std::memcmp (d, "BCF", 3) == 0)                                       // .gpx (Guitar Pro 6)
    {
        MemoryBlock x; if (! gpxUnpack (mb, x)) { err = String::fromUTF8 ("Ten plik Guitar Pro jest uszkodzony albo ma nieznaną wersję."); return {}; }
        return readGpif (elttext::fromBlock (x), err);
    }
    (void) ext; GP345 g; return g.read (mb, err);
}
}} // namespace elttab::gp
