// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// Bezpieczna zamiana bajtow z pliku na tekst. Plik z zewnatrz (tabulatura, Guitar Pro) moze miec uszkodzone albo nie-UTF-8 znaki:
// takie bajty czytane jako UTF-8 potrafily wyjsc poza koniec pamieci (znalezione testem z ASan). Tu: UTF-16 z BOM, poprawny UTF-8, a reszta
// jako stare kodowanie Windows (cp1250 - polskie litery w starych plikach .txt).
#pragma once
#include <juce_core/juce_core.h>
#include <vector>

namespace elttext
{
using namespace juce;
inline juce_wchar cp1250 (uint8 c)
{
    static const juce_wchar hi[128] = {
        0x20AC,0x0081,0x201A,0x0083,0x201E,0x2026,0x2020,0x2021,0x0088,0x2030,0x0160,0x2039,0x015A,0x0164,0x017D,0x0179,
        0x0090,0x2018,0x2019,0x201C,0x201D,0x2022,0x2013,0x2014,0x0098,0x2122,0x0161,0x203A,0x015B,0x0165,0x017E,0x017A,
        0x00A0,0x02C7,0x02D8,0x0141,0x00A4,0x0104,0x00A6,0x00A7,0x00A8,0x00A9,0x015E,0x00AB,0x00AC,0x00AD,0x00AE,0x017B,
        0x00B0,0x00B1,0x02DB,0x0142,0x00B4,0x00B5,0x00B6,0x00B7,0x00B8,0x0105,0x015F,0x00BB,0x013D,0x02DD,0x013E,0x017C,
        0x0154,0x00C1,0x00C2,0x0102,0x00C4,0x0139,0x0106,0x00C7,0x010C,0x00C9,0x0118,0x00CB,0x011A,0x00CD,0x00CE,0x010E,
        0x0110,0x0143,0x0147,0x00D3,0x00D4,0x0150,0x00D6,0x00D7,0x0158,0x016E,0x00DA,0x0170,0x00DC,0x00DD,0x0162,0x00DF,
        0x0155,0x00E1,0x00E2,0x0103,0x00E4,0x013A,0x0107,0x00E7,0x010D,0x00E9,0x0119,0x00EB,0x011B,0x00ED,0x00EE,0x010F,
        0x0111,0x0144,0x0148,0x00F3,0x00F4,0x0151,0x00F6,0x00F7,0x0159,0x016F,0x00FA,0x0171,0x00FC,0x00FD,0x0163,0x02D9 };
    return c < 0x80 ? (juce_wchar) c : hi[c - 0x80];
}
inline bool strictUtf8 (const uint8* b, size_t n)                                            // scisle sprawdzenie (CharPointer_UTF8::isValidString przepuszcza np. bajty F5-FF)
{
    for (size_t i = 0; i < n;)
    {
        const uint8 c = b[i]; if (c < 0x80) { ++i; continue; }
        int k; uint32 cp, mn; if (c >= 0xC2 && c <= 0xDF) { k = 1; cp = c & 0x1F; mn = 0x80; } else if (c >= 0xE0 && c <= 0xEF) { k = 2; cp = c & 0x0F; mn = 0x800; } else if (c >= 0xF0 && c <= 0xF4) { k = 3; cp = c & 0x07; mn = 0x10000; } else return false;
        if (i + (size_t) k >= n) return false;                                                    // urwany znak na koncu
        for (int j = 1; j <= k; ++j) { const uint8 t = b[i + (size_t) j]; if ((t & 0xC0) != 0x80) return false; cp = (cp << 6) | (t & 0x3F); }
        if (cp < mn || cp > 0x10FFFF || (cp >= 0xD800 && cp < 0xE000)) return false;
        i += (size_t) k + 1;
    }
    return true;
}
inline String fromBytes (const void* data, size_t n)
{
    const auto* b = static_cast<const uint8*> (data); if (b == nullptr || n == 0) return {};
    n = jmin (n, (size_t) 64 * 1024 * 1024);
    std::vector<juce_wchar> out; auto make = [&out] { out.push_back (0); return String (CharPointer_UTF32 (out.data())); };   // String += znak liczy dlugosc od nowa: przy duzym pliku trwalo to minuty
    if (n >= 2 && ((b[0] == 0xFF && b[1] == 0xFE) || (b[0] == 0xFE && b[1] == 0xFF)))             // UTF-16 z BOM
    {
        const bool le = b[0] == 0xFF; out.reserve (n / 2 + 1);
        for (size_t i = 2; i + 1 < n; i += 2)
        {
            juce_wchar u = le ? (juce_wchar) (b[i] | (b[i + 1] << 8)) : (juce_wchar) ((b[i] << 8) | b[i + 1]);
            if (u >= 0xD800 && u < 0xDC00 && i + 3 < n)
            {
                const juce_wchar u2 = le ? (juce_wchar) (b[i + 2] | (b[i + 3] << 8)) : (juce_wchar) ((b[i + 2] << 8) | b[i + 3]);
                if (u2 >= 0xDC00 && u2 < 0xE000) { u = 0x10000 + ((u - 0xD800) << 10) + (u2 - 0xDC00); i += 2; } else u = 0xFFFD;
            }
            else if (u >= 0xD800 && u < 0xE000) u = 0xFFFD;
            if (u == 0) break; out.push_back (u);
        }
        return make();
    }
    size_t s = 0; if (n >= 3 && b[0] == 0xEF && b[1] == 0xBB && b[2] == 0xBF) s = 3;          // UTF-8 z BOM
    size_t len = 0; while (s + len < n && b[s + len] != 0) ++len;                               // do pierwszego zera
    const char* p = reinterpret_cast<const char*> (b + s);
    if (strictUtf8 (b + s, len)) return String::fromUTF8 (p, (int) len);
    out.reserve (len + 1); for (size_t i = 0; i < len; ++i) out.push_back ((juce_wchar) cp1250 (b[s + i]));
    return make();
}
inline String fromBlock (const MemoryBlock& m) { return fromBytes (m.getData(), m.getSize()); }
inline String fromFile (const File& f) { MemoryBlock m; if (! f.loadFileAsData (m)) return {}; return fromBlock (m); }
inline String fromStream (InputStream& in) { MemoryBlock m; in.readIntoMemoryBlock (m); return fromBlock (m); }
} // namespace elttext
