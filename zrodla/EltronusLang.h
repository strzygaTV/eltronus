// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR - Eltronus: jezyk (polski / angielski / wegierski / rosyjski) i wybor skorki. Tlumaczenie = slownik "tekst polski -> angielski".
// (c) Ron Cyanide / FEKALIA DIABLA. Licencja: GNU GPL v3 + warunki dodatkowe (LICENSE, LICENCJA_WARUNKI_DODATKOWE.txt).
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <unordered_map>
#include <string>

namespace eltlang
{
enum { langPl = 0, langEn = 1, langHu = 2, langRu = 3, kNumLangs = 4 };
enum { skinEltronus = 0, skinModern = 1 };
inline int& langRef() { static int l = langPl; return l; }
inline int& skinRef() { static int s = skinEltronus; return s; }
inline int lang() { return langRef(); }
inline int skin() { return skinRef(); }
inline int& pedSkinRef() { static int s = 0; return s; }                                 // 0 = kostki normalne, 1 = butikowe obudowy
inline bool& loadedRef() { static bool b = false; return b; }
inline juce::StringArray& misses() { static juce::StringArray m; return m; }          // (testy) teksty bez tlumaczenia

struct Pair { const char* pl; const char* en; };
static const Pair kDict[] = {
#include "EltronusLangEn.inc"
};
static const Pair kDictHu[] = {          // wegierski
#include "EltronusLangHu.inc"
};
static const Pair kDictRu[] = {          // rosyjski
#include "EltronusLangRu.inc"
};
using DictMap = std::unordered_map<std::string, const char*>;
template <size_t N> inline DictMap makeMap (const Pair (&d)[N]) { DictMap m; for (auto& p : d) m[p.pl] = p.en; return m; }
inline juce::String tr (const char* pl)
{
    if (pl == nullptr) return {};
    if (lang() == langPl) return juce::String::fromUTF8 (pl);
    static const DictMap en = makeMap (kDict), hu = makeMap (kDictHu), ru = makeMap (kDictRu);
    if (lang() == langHu || lang() == langRu)
    {
        const auto& m = lang() == langHu ? hu : ru; const auto it = m.find (pl); if (it != m.end()) return juce::String::fromUTF8 (it->second);
        misses().addIfNotAlreadyThere (juce::String::fromUTF8 (pl));                          // brak w slowniku: angielski zamiast polskiego
    }
    const auto it = en.find (pl); if (it != en.end()) return juce::String::fromUTF8 (it->second);
    misses().addIfNotAlreadyThere (juce::String::fromUTF8 (pl)); return juce::String::fromUTF8 (pl);
}
inline juce::String tr (const juce::String& pl) { return tr (pl.toRawUTF8()); }
// Wielkie litery niezalezne od ustawien systemu: polskie, wegierskie i cyrylica (toUpperCase zalezy od locale).
inline juce::String upper (const juce::String& t)
{
    juce::String r; r.preallocateBytes (t.getNumBytesAsUTF8() + 8);
    for (auto p = t.getCharPointer(); ! p.isEmpty(); )
    {
        juce::juce_wchar c = p.getAndAdvance();
        if (c >= 'a' && c <= 'z') c -= 32;
        else if ((c >= 0xE0 && c <= 0xFE && c != 0xF7)) c -= 32;                                   // a z akcentem (Latin-1): á é í ó ö ú ü ...
        else if (c >= 0x100 && c <= 0x17F && (c & 1) && c != 0x131 && c != 0x138 && c != 0x149 && c != 0x17F) { if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) {} else c -= 1; }   // ą ć ę ő ű ś ...
        else if (c >= 0x100 && c <= 0x17F && ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) && ! (c & 1)) c -= 1;   // ł ń ź ż (parzyste male)
        else if (c >= 0x430 && c <= 0x44F) c -= 32;                                                // а-я
        else if (c >= 0x450 && c <= 0x45F) c -= 80;                                                // ё ...
        r += c;
    }
    return r;
}

// Ustawienia wspolne dla wszystkich okien wtyczki: <AppData>/NAPIERDALATOR Eltronus/ustawienia.xml
// Folder danych programu. Przy pierwszym uruchomieniu po zmianie nazwy przenosi ustawienia i presety ze starego folderu.
inline juce::File dataDir()
{
    static const juce::File d = [] { const auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory); const auto nd = base.getChildFile ("NAPIERDALATOR Eltronus");
                                     if (! nd.exists()) { const auto od = base.getChildFile (juce::String ("NAPIERDALATOR Eltr") + "on 100"); if (od.isDirectory()) od.moveFileTo (nd); }
                                     nd.createDirectory(); return nd; }();
    return d;
}
inline juce::File settingsFile() { return dataDir().getChildFile ("ustawienia.xml"); }
inline void load()
{
    if (loadedRef()) return; loadedRef() = true;
    { const auto e = juce::SystemStats::getEnvironmentVariable ("ELTRONUS_LANG", {}); if (e.isNotEmpty()) { langRef() = e.startsWithIgnoreCase ("en") ? langEn : e.startsWithIgnoreCase ("hu") ? langHu : e.startsWithIgnoreCase ("ru") ? langRu : langPl; pedSkinRef() = juce::SystemStats::getEnvironmentVariable ("ELTRONUS_PEDSKIN", "0").getIntValue() != 0 ? 1 : 0; skinRef() = juce::SystemStats::getEnvironmentVariable ("ELTRONUS_SKIN", "0").getIntValue() == 1 ? skinModern : skinEltronus; return; } }   // (testy)
    if (auto x = juce::parseXML (settingsFile())) { langRef() = juce::jlimit (0, kNumLangs - 1, x->getIntAttribute ("lang", langPl)); skinRef() = juce::jlimit (0, 1, x->getIntAttribute ("skin", skinEltronus)); pedSkinRef() = juce::jlimit (0, 1, x->getIntAttribute ("pedskin", 0)); return; }
    const auto sys = juce::SystemStats::getUserLanguage();                              // pierwsze uruchomienie: jezyk systemu (polski, wegierski, rosyjski; kazdy inny = angielski)
    langRef() = sys.startsWithIgnoreCase ("pl") ? langPl : sys.startsWithIgnoreCase ("hu") ? langHu : sys.startsWithIgnoreCase ("ru") ? langRu : langEn;
}
inline void save() { juce::XmlElement x ("USTAWIENIA"); x.setAttribute ("lang", lang()); x.setAttribute ("skin", skin()); x.setAttribute ("pedskin", pedSkinRef()); x.writeTo (settingsFile()); }
// Dopasowanie okien do ekranu (np. Windows 150% na ekranie 1080p: dostepne tylko ok. 1280x680 punktow). Zawartosc zostaje w swoim rozmiarze,
// a okno dostaje tylko skale (transformacje), wiec nic sie nie rozjezdza ani nie wychodzi poza ekran.
namespace eltfit
{
inline juce::Rectangle<int> area()
{
    const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay(); return d != nullptr ? d->userArea : juce::Rectangle<int> (0, 0, 1280, 720);
}
inline float scaleFor (int w, int h, int extraH)                                   // extraH: pasek tytulowy okna
{
    const auto a = area(); if (w <= 0 || h <= 0) return 1.0f;
    const float s = juce::jmin ((float) (a.getWidth() - 12) / (float) w, (float) (a.getHeight() - extraH - 12) / (float) h);
    return juce::jlimit (0.4f, 1.0f, s);
}
struct Box : public juce::Component
{
    Box (juce::Component* in, bool own) : inner (in)
    {
        if (own) owned.reset (in);
        addAndMakeVisible (inner); bw = juce::jmax (1, inner->getWidth()); bh = juce::jmax (1, inner->getHeight()); setSize (bw, bh);
    }
    void resized() override
    {
        const float s = juce::jmin ((float) getWidth() / (float) bw, (float) getHeight() / (float) bh);
        inner->setTransform (juce::AffineTransform::scale (s)); inner->setBounds (0, 0, bw, bh);
    }
    juce::Component* inner; std::unique_ptr<juce::Component> owned; int bw = 1, bh = 1;
};
inline void setContent (juce::DocumentWindow& w, juce::Component* inner, bool own)
{
    auto* b = new Box (inner, own); const float s = scaleFor (b->bw, b->bh, 40);
    if (s < 0.999f) b->setSize (juce::roundToInt ((float) b->bw * s), juce::roundToInt ((float) b->bh * s));
    w.setContentOwned (b, true);
}
} // namespace eltfit
// Okienko z komunikatem BEZ zagniezdzonej petli modalnej (showMessageBoxAsync bez callbacka jest w JUCE synchroniczne i potrafi wstrzymac program)
inline void alertBox (juce::MessageBoxIconType icon, const juce::String& title, const juce::String& msg)
{
    juce::AlertWindow::showMessageBoxAsync (icon, title, msg, "OK", nullptr, juce::ModalCallbackFunction::create ([] (int) {}));
}
} // namespace eltlang
