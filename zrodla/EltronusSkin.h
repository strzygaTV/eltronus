// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRONUS - wyglad (skorka "Eltronus", rysowana programowo).
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "EltronusGfx.h"
#include "EltronusLampGfx.h"
#include "EltronusLang.h"
namespace eltskin
{
using namespace juce;
static void drawEltronusKnob (Graphics& g, float x, float y, float w, float h, float pos, float a0, float a1)
{
    const float r = jmin (w, h) * 0.5f - 7.0f, cx = x + w * 0.5f, cy = y + h * 0.5f;
    for (int k = 0; k <= 10; ++k)                                                                   // podzialka 0..10
    {
        const float a = a0 + (a1 - a0) * (float) k / 10.0f, s = std::sin (a), c = -std::cos (a);
        g.setColour (Colour (0xfff2efe6).withAlpha (k % 5 == 0 ? 0.95f : 0.6f)); g.drawLine (cx + s * (r + 3.0f), cy + c * (r + 3.0f), cx + s * (r + (k % 5 == 0 ? 9.0f : 6.0f)), cy + c * (r + (k % 5 == 0 ? 9.0f : 6.0f)), k % 5 == 0 ? 1.8f : 1.2f);
    }
    g.setColour (Colours::black.withAlpha (0.55f)); g.fillEllipse (cx - r + 2.0f, cy - r + 4.0f, 2.0f * r, 2.0f * r);
    g.setGradientFill (ColourGradient (Colour (0xfff4f4f6), cx - r, cy - r, Colour (0xff6a6a72), cx + r, cy + r, false)); g.fillEllipse (cx - r, cy - r, 2.0f * r, 2.0f * r);
    const float rc = r * 0.80f;
    g.setGradientFill (ColourGradient (Colour (0xff34343a), cx - rc, cy - rc, Colour (0xff09090a), cx + rc, cy + rc, false)); g.fillEllipse (cx - rc, cy - rc, 2.0f * rc, 2.0f * rc);
    g.setColour (Colours::white.withAlpha (0.10f)); g.drawEllipse (cx - rc + 2.0f, cy - rc + 2.0f, 2.0f * rc - 4.0f, 2.0f * rc - 4.0f, 1.0f);
    const float a = a0 + pos * (a1 - a0), s = std::sin (a), c = -std::cos (a);
    g.setColour (Colour (0xfff7f4ea)); g.drawLine (cx + s * rc * 0.28f, cy + c * rc * 0.28f, cx + s * rc * 0.95f, cy + c * rc * 0.95f, 3.2f);
}
static void paintEltronus (Graphics& g, juce::Rectangle<int> head, juce::Rectangle<int> cab, int cabType)
{
    Random rnd (100); const auto hb = head.toFloat(), cb = cab.toFloat();
    // ---- head: korpus z czarnym przodem
    g.setColour (Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (hb.translated (4.0f, 7.0f), 9.0f);
    g.setGradientFill (ColourGradient (Colour (0xff202023), hb.getX(), hb.getY(), Colour (0xff050506), hb.getX(), hb.getBottom(), false)); g.fillRoundedRectangle (hb, 9.0f);
    for (int i = 0; i < 2600; ++i) { g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.05f)); g.fillRect (hb.getX() + rnd.nextFloat() * hb.getWidth(), hb.getY() + rnd.nextFloat() * hb.getHeight(), 1.4f, 1.4f); }
    g.setColour (Colour (0xff9a9aa0)); g.drawRoundedRectangle (hb.reduced (1.0f), 9.0f, 2.0f);
    g.setColour (Colour (0xff2b2b2f)); g.drawRoundedRectangle (hb.reduced (6.0f), 6.0f, 1.0f);
    // uchwyt (u gory)
    { auto hd = juce::Rectangle<float> (hb.getCentreX() - 70.0f, hb.getY() - 9.0f, 140.0f, 12.0f); g.setGradientFill (ColourGradient (Colour (0xffc9c9ce), 0, hd.getY(), Colour (0xff55555b), 0, hd.getBottom(), false)); g.fillRoundedRectangle (hd, 5.0f);
      g.setColour (Colour (0xff111113)); g.fillRoundedRectangle (hd.reduced (5.0f, 3.0f), 3.0f); }
    // tabliczka z nazwa
    { auto pl = juce::Rectangle<float> (hb.getX() + 30.0f, hb.getY() + 16.0f, 270.0f, 38.0f);
      g.setGradientFill (ColourGradient (Colour (0xffe9e9ec), 0, pl.getY(), Colour (0xff8f8f96), 0, pl.getBottom(), false)); g.fillRoundedRectangle (pl, 4.0f);
      g.setColour (Colour (0xff1a1a1c)); g.setFont (Font (FontOptions ("Impact", 27.0f, Font::plain))); g.drawFittedText ("NAPIERDALATOR", pl.toNearestInt().reduced (8, 0), Justification::centred, 1); g.setFont (Font (FontOptions (8.5f, Font::bold))); g.drawText ("TM", (int) pl.getRight() - 20, (int) pl.getY() + 2, 18, 10, Justification::centredRight);
      g.setColour (Colour (0xffd8d4c8)); g.setFont (Font (FontOptions (11.0f, Font::bold))); g.drawText (String::fromUTF8 ("ELTRONUS  •  WZMACNIACZ GITAROWY"), (int) pl.getRight() + 14, (int) pl.getY() + 4, 300, 14, Justification::centredLeft);
      g.setColour (Colour (0xff8c8c92)); g.setFont (Font (FontOptions (10.0f))); g.drawText (String::fromUTF8 ("by Ron Cyanide / FEKALIA DIABŁA"), (int) pl.getRight() + 14, (int) pl.getY() + 20, 300, 14, Justification::centredLeft); }
    // lampka i wylacznik
    { const float lx = hb.getRight() - 72.0f, ly = hb.getY() + 28.0f;
      g.setGradientFill (ColourGradient (Colour (0x902a6cff), lx + 9.0f, ly + 9.0f, Colour (0x002a6cff), lx + 9.0f, ly - 14.0f, true)); g.fillEllipse (lx - 14.0f, ly - 14.0f, 46.0f, 46.0f);
      g.setColour (Colour (0xff2f7cf0)); g.fillEllipse (lx, ly, 18.0f, 18.0f); g.setColour (Colour (0xffffb0a0)); g.fillEllipse (lx + 4.0f, ly + 3.0f, 6.0f, 6.0f);
      g.setColour (Colour (0xff9a9aa0)); g.drawEllipse (lx - 2.0f, ly - 2.0f, 22.0f, 22.0f, 2.0f);
      g.setGradientFill (ColourGradient (Colour (0xffd0d0d4), hb.getRight() - 40.0f, ly, Colour (0xff606066), hb.getRight() - 24.0f, ly, false)); g.fillRoundedRectangle (hb.getRight() - 40.0f, ly - 2.0f, 16.0f, 22.0f, 3.0f); }
    // pas z galkami
    { auto st = juce::Rectangle<float> (hb.getX() + 18.0f, hb.getY() + 66.0f, hb.getWidth() - 36.0f, hb.getHeight() - 82.0f);
      g.setGradientFill (ColourGradient (Colour (0xff343438), 0, st.getY(), Colour (0xff1b1b1e), 0, st.getBottom(), false)); g.fillRoundedRectangle (st, 5.0f);
      g.setColour (Colour (0xff7a7a80)); g.drawRoundedRectangle (st, 5.0f, 1.5f); }
    // ---- kolumna: czarny tolex, kratka z tkanina, glosniki
    g.setColour (Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (cb.translated (4.0f, 8.0f), 10.0f);
    g.setGradientFill (ColourGradient (Colour (0xff1d1d20), cb.getX(), cb.getY(), Colour (0xff060607), cb.getX(), cb.getBottom(), false)); g.fillRoundedRectangle (cb, 10.0f);
    for (int i = 0; i < 3200; ++i) { g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.05f)); g.fillRect (cb.getX() + rnd.nextFloat() * cb.getWidth(), cb.getY() + rnd.nextFloat() * cb.getHeight(), 1.4f, 1.4f); }
    g.setColour (Colour (0xff3a3a3f)); g.drawRoundedRectangle (cb.reduced (1.0f), 10.0f, 1.5f);
    const auto gr = cb.reduced (26.0f);
    g.setColour (Colour (0xff0b0b0c)); g.fillRect (gr);
    { const int n = cabType == 0 ? 4 : cabType == 1 ? 2 : 1; const int cols = (n == 4 || n == 8) ? 2 : n, rows = n == 8 ? 4 : (n == 4 ? 2 : 1);
      for (int i = 0; i < n; ++i)
      {
          const float cw = gr.getWidth() / (float) cols, ch = gr.getHeight() / (float) rows, cx = gr.getX() + cw * (float) (i % cols) + cw * 0.5f, cy = gr.getY() + ch * (float) (i / cols) + ch * 0.5f, r = jmin (cw, ch) * 0.42f;
          g.setGradientFill (ColourGradient (Colour (0x4cffffff), cx, cy, Colour (0x00ffffff), cx + r, cy, true)); g.fillEllipse (cx - r, cy - r, 2.0f * r, 2.0f * r);
          g.setColour (Colour (0x22ffffff)); g.drawEllipse (cx - r * 0.55f, cy - r * 0.55f, r * 1.1f, r * 1.1f, 1.2f); g.fillEllipse (cx - r * 0.16f, cy - r * 0.16f, r * 0.32f, r * 0.32f);
      } }
    for (float y = gr.getY(); y < gr.getBottom(); y += 3.0f) { g.setColour (Colours::black.withAlpha (0.55f)); g.drawHorizontalLine ((int) y, gr.getX(), gr.getRight()); }         // splot tkaniny
    for (float x = gr.getX(); x < gr.getRight(); x += 3.0f) { g.setColour (Colours::black.withAlpha (0.40f)); g.drawVerticalLine ((int) x, gr.getY(), gr.getBottom()); }
    g.setColour (Colour (0xff4a4a50)); g.drawRect (gr, 2.0f);
    for (float cx : { cb.getX() + 4.0f, cb.getRight() - 18.0f }) for (float cy : { cb.getY() + 4.0f, cb.getBottom() - 18.0f })                                                    // metalowe naroza
    { g.setColour (Colour (0xff9a9aa0)); g.fillRoundedRectangle (cx, cy, 14.0f, 14.0f, 3.0f); g.setColour (Colour (0xff333338)); g.fillEllipse (cx + 4.0f, cy + 4.0f, 6.0f, 6.0f); }
    { auto bd = juce::Rectangle<float> (cb.getCentreX() - 75.0f, cb.getBottom() - 46.0f, 150.0f, 20.0f);
      g.setGradientFill (ColourGradient (Colour (0xffe9e9ec), 0, bd.getY(), Colour (0xff8f8f96), 0, bd.getBottom(), false)); g.fillRoundedRectangle (bd, 3.0f);
      g.setColour (Colour (0xff1a1a1c)); g.setFont (Font (FontOptions ("Impact", 15.0f, Font::plain))); g.drawText ("NAPIERDALATOR", bd.toNearestInt(), Justification::centred); }
}

// Dedykacja autora (grawerowana na mosieznej tabliczce na dole okna wzmacniacza)
static const char* kDedication = "Przede wszystkim dedykuję ten program Sękaczowi – mojemu zajebistemu druhowi i przyjacielowi. Trzymaj się, Bracie, mam nadzieję, że się jeszcze spotkamy. Spotkamy się po tamtej stronie. "
                                 "Ukłon i hołd dla wszystkich ziomali ze starej ekipy z parku z lat 90. Pamięci tych, co odeszli: Sękacz, Praezy, Marek, Brzoza – R.I.P. "
                                 "I dla wszystkich innych, których zapomniałem – tych, co są, i tych, co już odeszli. Ave Ziomy!";
static const char* kThanks = "W pierwszej kolejności dziękuję mojej ukochanej kobiecie i mojemu synowi – bez Waszego wsparcia ten projekt by nie powstał. Dziękuję Wam, kochani, za wyrozumiałość, cierpliwość i wsparcie.";
static const char* kFacebookUrl = "https://www.facebook.com/share/1BoDjJRAUF/";
static const char* kCoffeeUrl = "https://buycoffee.to/strzygatv";      // dobrowolne wsparcie autora (otwiera sie w przegladarce)
static const char* kGreetings = "Specjalne pozdrowienia dla: Kurczak Niszczyciel, Death Reich, Imprecation, Saligia, Torment Christ, Innocent Cry, Xedryles, Beerhead. Salut!";
static const char* kRightsShort = "© Ron Cyanide / FEKALIA DIABŁA. Licencja GNU GPL 3, otwarty kod.";
static const char* kRightsFull =
    "NAPIERDALATOR Eltronus™\n"
    "Autor: Ron Cyanide / FEKALIA DIABŁA\n\n"
    "© Ron Cyanide / FEKALIA DIABŁA.\n"
    "Program jest bezpłatny i ma otwarty kod: wolno go używać, kopiować, zmieniać i rozdawać dalej na warunkach licencji GNU GPL w wersji 3 (pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt w paczce). Bez żadnej gwarancji.\n\n"
    "Warunki autora, które obowiązują każdego:\n"
    "1. Autor (Ron Cyanide / FEKALIA DIABŁA) i link poniżej muszą zostać w kodzie, w opisie i w tym oknie. Nie wolno ich usuwać.\n"
    "2. Zmieniona wersja musi być wyraźnie oznaczona jako zmieniona: kto i kiedy.\n"
    "3. NAPIERDALATOR Eltronus™ jest znakiem towarowym autora (Ron Cyanide / FEKALIA DIABŁA) i pozostaje jego własnością, sam i w każdej nazwie programu, także „NAPIERDALATOR Eltronus™”. Nazwa i znak nie są objęte licencją. Zmienioną wersję trzeba wydać pod inną nazwą.\n\n"
    "Kod źródłowy: https://github.com/strzygaTV/eltronus\n\n"
    "Program i wtyczka będą dalej rozwijane.\n"
    "Podoba się? Zaobserwuj FEKALIA DIABŁA na Facebooku – to najlepsze podziękowanie:\n"
    "https://www.facebook.com/share/1BoDjJRAUF/\n\n"
    "Zbudowano na JUCE (licencja AGPL 3). ASIO jest znakiem towarowym i oprogramowaniem Steinberg Media Technologies GmbH. VST jest zastrzeżonym znakiem towarowym Steinberg Media Technologies GmbH.\n\n"
    "Opisy brzmień („brytyjski”, „amerykański”, „szwedzki”) mówią tylko o stylu; program nie jest powiązany z żadnym producentem sprzętu.\n\n"
    "Zrobione w Polsce.";

static void drawDedication (Graphics& g, juce::Rectangle<int> r)
{
    auto t = r.reduced (24, 4); const int h2 = 13;
    auto engr = [&g] (const String& s, juce::Rectangle<int> a, const Font& f, int lines)
    {
        g.setFont (f);
        g.setColour (Colour (0x66fff0c0)); g.drawFittedText (s, a.translated (0, 1), Justification::centredLeft, lines, 0.9f);     // jasna krawedz grawerunku
        g.setColour (Colour (0xff24180a)); g.drawFittedText (s, a, Justification::centredLeft, lines, 0.9f);
    };
    if (eltlang::skin() == eltlang::skinModern)
    {
        g.setColour (Colour (0xff9a9ca6)); g.setFont (Font (FontOptions (10.6f, Font::italic))); g.drawFittedText (eltlang::tr (kDedication), t.withTrimmedBottom (h2), Justification::centredLeft, 4, 0.9f);
        g.setColour (Colour (0xffc8cad2)); g.setFont (Font (FontOptions (10.6f, Font::bold))); g.drawFittedText (eltlang::tr (kGreetings), t.removeFromBottom (h2), Justification::centredLeft, 1, 0.9f); return;
    }
    engr (eltlang::tr (kDedication), t.withTrimmedBottom (h2), Font (FontOptions (10.6f, Font::italic | Font::bold)), 4);
    engr (eltlang::tr (kGreetings), t.removeFromBottom (h2), Font (FontOptions (10.6f, Font::bold)), 1);
}

// ---- grafika realistyczna (render): tlo calego okna 800x836 + galka
static Image bgImage() { return ImageCache::getFromMemory (eltgfx::bgJpg, eltgfx::bgJpgSize); }
static Image knobImage() { return ImageCache::getFromMemory (eltgfx::knobPng, eltgfx::knobPngSize); }
// ---- skorka NOWOCZESNA: plaska, ciemna, rysowana kodem (uklad taki sam jak w skorce Eltronus: glowa, kolumna, panel, stopka)
static const Colour kModAccent (0xff2f7cf0);
static void modPanel (Graphics& g, juce::Rectangle<float> r, bool accent)
{
    g.setColour (Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 12.0f);
    g.setGradientFill (ColourGradient (Colour (0xff23252c), r.getX(), r.getY(), Colour (0xff191b20), r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, 12.0f);
    g.setColour (Colour (0xff343741)); g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.0f);
    if (accent) { g.setColour (kModAccent); g.fillRoundedRectangle (r.getX() + 18.0f, r.getY() + 1.0f, 64.0f, 3.0f, 1.5f); }
}
static void paintModernBackground (Graphics& g, juce::Rectangle<int> area)
{
    const float sx = (float) area.getWidth() / 800.0f, sy = (float) area.getHeight() / 836.0f; Graphics::ScopedSaveState ss (g); g.addTransform (AffineTransform::scale (sx, sy).translated ((float) area.getX(), (float) area.getY()));
    g.setGradientFill (ColourGradient (Colour (0xff16171c), 0, 0, Colour (0xff0c0d10), 0, 836.0f, false)); g.fillRect (0, 0, 800, 836);
    g.setColour (Colour (0xff101116)); g.fillRect (0, 0, 800, 88); g.setColour (Colour (0xff2a2c34)); g.fillRect (0, 88, 800, 1);
    const juce::Rectangle<float> head (20, 104, 760, 228), cab (20, 352, 300, 400), pan (336, 352, 444, 400), foot (20, 762, 760, 66);
    modPanel (g, head, true); modPanel (g, cab, false); modPanel (g, pan, true);
    g.setColour (Colour (0xff14151a)); g.fillRoundedRectangle (foot, 8.0f); g.setColour (Colour (0xff2a2c34)); g.drawRoundedRectangle (foot.reduced (0.5f), 8.0f, 1.0f);
    // naglowek glowy: nazwa + model
    g.setColour (Colour (0xfff4f4f6)); g.setFont (Font (FontOptions (30.0f, Font::bold))); g.drawText ("NAPIERDALATOR", 42, 122, 300, 36, Justification::centredLeft);
    g.setColour (kModAccent); g.setFont (Font (FontOptions (20.0f, Font::bold))); g.drawText ("ELTRONUS", 308, 128, 150, 28, Justification::centredLeft);
    { const Font ef (FontOptions (20.0f, Font::bold)); const int tw = GlyphArrangement::getStringWidthInt (ef, "ELTRONUS"); g.setFont (Font (FontOptions (10.0f, Font::bold))); g.drawText ("TM", 308 + tw + 2, 129, 20, 12, Justification::centredLeft); }      // znak towarowy przy Eltronus
    g.setColour (Colour (0xff8e919c)); g.setFont (Font (FontOptions (10.5f, Font::bold))); g.drawText (eltlang::tr ("WZMACNIACZ GITAROWY") + "  •  BY RON CYANIDE / FEKALIA DIABLA", 44, 158, 420, 14, Justification::centredLeft);
    g.setColour (Colour (0xff2a2c34)); g.fillRect (40.0f, 180.0f, 720.0f, 1.0f);
    // maskownica kolumny
    const juce::Rectangle<float> gr (68, 408, 236, 322); g.setColour (Colour (0xff0e0f12)); g.fillRoundedRectangle (gr.expanded (10.0f), 10.0f); g.setColour (Colour (0xff2a2c34)); g.drawRoundedRectangle (gr.expanded (10.0f), 10.0f, 1.0f);
    g.setColour (Colour (0xff8e919c)); g.setFont (Font (FontOptions (11.0f, Font::bold))); g.drawText ("ELTRONUS", 36, 366, 200, 16, Justification::centredLeft);
}
static void drawKnobModern (Graphics& g, float x, float y, float w, float h, float pos, float a0, float a1)
{
    const float d = jmin (w, h) - 24.0f, cx = x + w * 0.5f, cy = y + h * 0.5f, r = d * 0.5f, a = a0 + pos * (a1 - a0);
    Path track; track.addCentredArc (cx, cy, r + 4.0f, r + 4.0f, 0.0f, a0, a1, true); g.setColour (Colour (0xff30333c)); g.strokePath (track, PathStrokeType (3.2f, PathStrokeType::curved, PathStrokeType::rounded));
    Path val; val.addCentredArc (cx, cy, r + 4.0f, r + 4.0f, 0.0f, a0, a, true); g.setColour (kModAccent); g.strokePath (val, PathStrokeType (3.2f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (Colours::black.withAlpha (0.4f)); g.fillEllipse (cx - r * 0.86f, cy - r * 0.86f + 2.5f, r * 1.72f, r * 1.72f);
    g.setGradientFill (ColourGradient (Colour (0xff3a3d47), cx, cy - r, Colour (0xff1f2127), cx, cy + r, false)); g.fillEllipse (cx - r * 0.86f, cy - r * 0.86f, r * 1.72f, r * 1.72f);
    g.setColour (Colour (0xff4a4e5a)); g.drawEllipse (cx - r * 0.86f, cy - r * 0.86f, r * 1.72f, r * 1.72f, 1.0f);
    const float s = std::sin (a), c = -std::cos (a); g.setColour (Colour (0xfff4f4f6)); g.drawLine (cx + s * r * 0.30f, cy + c * r * 0.30f, cx + s * r * 0.74f, cy + c * r * 0.74f, jmax (2.2f, r * 0.09f));
}
// Glowa: 8 galek (gitara: ciasniej, bo z prawej stoi lampa z duza galka LAMPA; bas: cala szerokosc) i pionowe kreski miedzy nimi (skorka analogowa)
static const int kLampW = 160;                                                                    // szerokosc pola lampy
static juce::Rectangle<int> headSlot (juce::Rectangle<int> head, int i, bool lamp) { const int w = (head.getWidth() - 40 - (lamp ? kLampW : 0)) / 8; return { head.getX() + 20 + i * w, head.getY() + 90, w, 122 }; }
static juce::Rectangle<int> lampArea (juce::Rectangle<int> head) { return { head.getRight() - 20 - kLampW, head.getY() + 73, kLampW, head.getHeight() - 88 }; }
static juce::Rectangle<int> lampNiche (juce::Rectangle<int> head) { return { lampArea (head).getX() + 7, head.getY() + 77, 56, 132 }; }
static juce::Rectangle<int> lampKnob (juce::Rectangle<int> head) { return { lampArea (head).getX() + 64, head.getY() + 90, 96, 122 }; }
static void drawHeadDividers (Graphics& g, juce::Rectangle<int> head, bool lamp)
{
    if (eltlang::skin() == eltlang::skinModern) return;
    g.setColour (Colour (0xfff4f4f4)); for (int i = 1; i < (lamp ? 9 : 8); ++i) g.fillRect ((float) headSlot (head, i, lamp).getX(), (float) head.getY() + 72.5f, 1.0f, (float) head.getHeight() - 87.5f);
}
// Lampa w podstawce, widoczna we wnece glowy. v = galka LAMPA 0-1: im wyzej, tym jasniej swieci na niebiesko i mocniej oswietla plyte obok.
// Rysowana tylko przy zmianie galki (bez animacji), zeby okno nie obciazalo komputera.
static float lampGlow (float v) { v = jlimit (0.0f, 1.0f, v); return v <= 0.0f ? 0.0f : 0.10f + 0.90f * std::pow (v, 1.15f); }
static void drawLamp (Graphics& g, juce::Rectangle<int> head, float v)
{
    const auto n = lampNiche (head).toFloat(); const float b = lampGlow (v);
    if (b > 0.0f)                                                                                 // poswiata na plycie, przycieta do pola lampy i sasiedztwa
    {
        Graphics::ScopedSaveState ss (g); g.reduceClipRegion (juce::Rectangle<int> (head.getX() + 16, head.getY() + 74, head.getWidth() - 32, head.getHeight() - 90));
        const Colour c (0xff2a78ff); const auto p = n.getCentre().translated (0.0f, -10.0f); const float r = 130.0f; ColourGradient gr (c.withAlpha (0.62f * b), p.x, p.y, c.withAlpha (0.0f), p.x + r, p.y, true);
        gr.addColour (0.30, c.withAlpha (0.40f * b)); gr.addColour (0.60, c.withAlpha (0.12f * b)); g.setGradientFill (gr); g.fillEllipse (p.x - r, p.y - r, 2.0f * r, 2.0f * r);
    }
    {
        Graphics::ScopedSaveState ss (g); Path clip; clip.addRoundedRectangle (n, 5.0f); g.reduceClipRegion (clip); g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.setOpacity (1.0f); g.drawImage (ImageCache::getFromMemory (eltgfx::lampOffJpg, eltgfx::lampOffJpgSize), n);
        if (b > 0.0f) { g.setOpacity (b); g.drawImage (ImageCache::getFromMemory (eltgfx::lampOnJpg, eltgfx::lampOnJpgSize), n); g.setOpacity (1.0f); }
    }
    g.setColour (Colour (0xff050506)); g.drawRoundedRectangle (n.expanded (0.5f), 5.5f, 1.6f);                                                    // obramowanie wneki
    g.setColour (Colour (0xff6c7078).interpolatedWith (Colour (0xff7fb2ff), b)); g.drawRoundedRectangle (n.expanded (1.6f), 6.5f, 0.9f);
}
static void paintBackground (Graphics& g, juce::Rectangle<int> area)
{
    if (eltlang::skin() == eltlang::skinModern) { paintModernBackground (g, area); return; }
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (bgImage(), area.toFloat());
    { const float k = (float) area.getWidth() / 800.0f; g.setColour (Colour (0xfff2f2f2)); g.setFont (Font (FontOptions (9.5f * k, Font::bold)));               // znak towarowy przy nazwie
      g.drawText ("TM", juce::Rectangle<float> ((float) area.getX() + 439.0f * k, (float) area.getY() + 127.0f * k, 20.0f * k, 11.0f * k), Justification::centredLeft); }
}
static void drawKnob3D (Graphics& g, float x, float y, float w, float h, float pos, float a0, float a1)
{
    const float d = jmin (w, h) - 14.0f, cx = x + w * 0.5f, cy = y + h * 0.5f, r = d * 0.5f;
    for (int k = 0; k <= 10; ++k)                                                                   // podzialka 0..10 (sitodruk na plycie)
    {
        const float a = a0 + (a1 - a0) * (float) k / 10.0f, s = std::sin (a), c = -std::cos (a); const bool big = k % 5 == 0;
        g.setColour (Colour (0xfff2efe6).withAlpha (big ? 0.95f : 0.55f)); g.drawLine (cx + s * (r + 1.0f), cy + c * (r + 1.0f), cx + s * (r + (big ? 6.5f : 4.5f)), cy + c * (r + (big ? 6.5f : 4.5f)), big ? 1.6f : 1.1f);
    }
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    const float iw = d / 0.92f;                                                                    // obraz ma margines na cien
    g.drawImage (knobImage(), { cx - iw * 0.5f, cy - iw * 0.5f, iw, iw });
    const float a = a0 + pos * (a1 - a0), s = std::sin (a), c = -std::cos (a), rc = r * 0.72f;                  // biala czapka: ciemna kreska wskaznika
    g.setColour (Colour (0xff141416)); g.drawLine (cx + s * rc * 0.28f, cy + c * rc * 0.28f, cx + s * rc * 0.93f, cy + c * rc * 0.93f, jmax (2.2f, r * 0.085f));
}
// maskownica kolumny na renderze (wzgledem prostokata kolumny 300x400)
static juce::Rectangle<float> grilleRect (juce::Rectangle<int> cab) { return { (float) cab.getX() + 48.0f, (float) cab.getY() + 56.0f, 236.0f, 322.0f }; }
// wskazowka miernika "KONTROLA MOCY" (v = 0..1); tarcza jest na renderze
static juce::Rectangle<int> vuRect (juce::Rectangle<int> head) { if (eltlang::skin() == eltlang::skinModern) return { head.getX() + 556, head.getY() + 26, 180, 22 }; return { head.getX() + 572, head.getY() + 21, 84, 37 }; }
static void drawVuNeedle (Graphics& g, juce::Rectangle<int> head, float v)
{
    if (eltlang::skin() == eltlang::skinModern)
    {   // nowoczesna: poziomy wskaznik z segmentow
        const auto m = juce::Rectangle<float> ((float) head.getX() + 560.0f, (float) head.getY() + 30.0f, 170.0f, 14.0f); const int nSeg = 24; const float sw = m.getWidth() / (float) nSeg;
        for (int i = 0; i < nSeg; ++i) { const bool on = (float) i / (float) nSeg < v; g.setColour (on ? (i >= nSeg - 4 ? Colour (0xff2f7cf0) : (i >= nSeg - 9 ? Colour (0xffe8a040) : Colour (0xff3bbf5a))) : Colour (0xff2a2c34)); g.fillRoundedRectangle (m.getX() + sw * (float) i, m.getY(), sw - 2.0f, m.getHeight(), 1.5f); }
        return;
    }
    const auto w = vuRect (head).toFloat(); Graphics::ScopedSaveState ss (g); g.reduceClipRegion (w.toNearestInt());
    const float px = w.getCentreX(), py = w.getBottom() + 14.0f, a = degreesToRadians (-42.0f + 84.0f * jlimit (0.0f, 1.0f, v)), len = 47.0f;
    g.setColour (Colours::black.withAlpha (0.25f)); g.drawLine (px + 1.5f, py + 1.5f, px + std::sin (a) * len + 1.5f, py - std::cos (a) * len + 1.5f, 1.6f);
    g.setColour (Colour (0xff1a1410)); g.drawLine (px, py, px + std::sin (a) * len, py - std::cos (a) * len, 1.3f);
}
// glosniki przeswitujace przez tkanine maskownicy + mikrofon na statywie przed pierwszym glosnikiem
// Srodki glosnikow na obrazku paczki (te same w rysowaniu i w klikaniu).
static void speakerCentre (juce::Rectangle<float> gr, int n, int i, float& cx, float& cy, float& r)
{
    const int cols = (n == 4 || n == 8) ? 2 : n, rows = n == 8 ? 4 : (n == 4 ? 2 : 1);
    const float cw = gr.getWidth() / (float) cols, ch = gr.getHeight() / (float) rows;
    cx = gr.getX() + cw * (float) (i % cols) + cw * 0.5f; cy = gr.getY() + ch * (float) (i / cols) + ch * 0.5f + (rows == 1 ? 0.0f : 6.0f); r = jmin (cw, ch) * 0.44f;
}
// Ktory mikrofon wskazuje klikniecie: 0-3 = glosnik, 4 = srodek paczki miedzy glosnikami, -1 = nic.
static int micSlotAt (juce::Rectangle<float> gr, int n, juce::Point<float> p)
{
    const int slots = jlimit (1, 4, n); float cx, cy, r;
    if (slots >= 2) { float x0, y0, x1, y1, rr; speakerCentre (gr, n, 0, x0, y0, rr); speakerCentre (gr, n, slots - 1, x1, y1, rr); if (p.getDistanceFrom ({ (x0 + x1) * 0.5f, (y0 + y1) * 0.5f }) < 20.0f) return 4; }
    for (int i = 0; i < slots; ++i) { speakerCentre (gr, n, i, cx, cy, r); if (p.getDistanceFrom ({ cx, cy }) < r) return i; }
    return -1;
}
static void drawSpeakersAndMic (Graphics& g, juce::Rectangle<float> gr, int n, bool mic, float pos, float dist, int mics = 1, bool hints = false)
{
    float cx = 0, cy = 0, r = 0;
    for (int i = 0; i < n; ++i)
    {
        speakerCentre (gr, n, i, cx, cy, r);
        g.setGradientFill (ColourGradient (Colour (0x00000000), cx, cy, Colour (0x70000000), cx + r, cy, true)); g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);          // stozek: ciemniej ku brzegowi
        g.setColour (Colour (0x26ffffff)); g.drawEllipse (cx - r, cy - r, 2 * r, 2 * r, 1.6f);                                                                             // kosz glosnika
        g.setColour (Colour (0x12ffffff)); g.drawEllipse (cx - r * 0.88f, cy - r * 0.88f, r * 1.76f, r * 1.76f, 3.0f);                                                     // zawieszenie
        g.setGradientFill (ColourGradient (Colour (0x30ffffff), cx - r * 0.08f, cy - r * 0.10f, Colour (0x58000000), cx + r * 0.26f, cy + r * 0.26f, true));
        g.fillEllipse (cx - r * 0.26f, cy - r * 0.26f, r * 0.52f, r * 0.52f);                                                                                              // kopulka
    }
    if (! mic) return;
    const float sc = 1.0f - 0.35f * dist / 10.0f;                                                              // dalej = mniejszy w kadrze (blizej widza)
    auto drawMic = [&] (float mx, float my, float floorY)
    {
        const float bw = 13.0f * sc, bl = 46.0f * sc;
        g.setColour (Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (mx - bw * 0.5f + 5.0f, my - 2.0f + 7.0f, bw, bl, bw * 0.4f);                               // cien na tkaninie
        g.setColour (Colour (0xff0c0c0e)); g.fillRect (mx - 1.6f, my + bl * 0.75f, 3.2f, floorY - my - bl * 0.75f + 4.0f);                                                 // statyw
        g.setGradientFill (ColourGradient (Colour (0xff4a4a50), mx - bw * 0.5f, 0, Colour (0xff101012), mx + bw * 0.5f, 0, false));
        g.fillRoundedRectangle (mx - bw * 0.42f, my + bw * 0.5f, bw * 0.84f, bl - bw * 0.5f, bw * 0.3f);                                                                   // korpus
        g.setGradientFill (ColourGradient (Colour (0xffd8d8de), mx - bw * 0.3f, my - bw * 0.4f, Colour (0xff3c3c42), mx + bw * 0.6f, my + bw * 0.7f, true));
        g.fillEllipse (mx - bw * 0.62f, my - bw * 0.62f, bw * 1.24f, bw * 1.24f);                                                                                          // glowka (siatka)
        g.setColour (Colour (0x66000000)); for (float q = -0.4f; q <= 0.41f; q += 0.2f) g.drawLine (mx - bw * 0.5f, my + bw * q, mx + bw * 0.5f, my + bw * q, 0.6f);
        g.setColour (Colour (0xff2f7cf0)); g.drawEllipse (mx - bw * 0.62f - 2.5f, my - bw * 0.62f - 2.5f, bw * 1.24f + 5.0f, bw * 1.24f + 5.0f, 1.3f);                     // znacznik pozycji
    };
    auto drawFree = [&] (float mx, float my)                                                                   // wolne miejsce na mikrofon: kolko z plusem
    {
        g.setColour (Colour (0x55ffffff)); g.drawEllipse (mx - 8.0f, my - 8.0f, 16.0f, 16.0f, 1.2f); g.drawLine (mx - 4.0f, my, mx + 4.0f, my, 1.2f); g.drawLine (mx, my - 4.0f, mx, my + 4.0f, 1.2f);
    };
    const int slots = jlimit (1, 4, n); const int rowsN = n == 4 ? 2 : 1, colsN = n == 4 ? 2 : slots;
    for (int pass = 0; pass < 2; ++pass)                                                                       // najpierw gorny rzad, potem dolny (statywy gornych ida za dolnymi)
        for (int i = 0; i < slots; ++i)
        {
            if ((i / colsN == rowsN - 1) != (pass == 1) && rowsN > 1) continue; if (rowsN == 1 && pass == 1) continue;
            speakerCentre (gr, n, i, cx, cy, r); const float mx = cx + r * 0.9f * pos / 10.0f;
            if ((mics >> i) & 1) drawMic (mx, cy, gr.getBottom()); else if (hints) drawFree (cx, cy);
        }
    if (slots >= 2 && (hints || (mics & 16)))
    {
        float x0, y0, x1, y1; speakerCentre (gr, n, 0, x0, y0, r); speakerCentre (gr, n, slots - 1, x1, y1, r); const float mx = (x0 + x1) * 0.5f, my = (y0 + y1) * 0.5f;
        if (mics & 16) drawMic (mx, my, gr.getBottom()); else drawFree (mx, my);
    }
}

struct KnobLAF : LookAndFeel_V4
{
    KnobLAF()
    {
        setColour (ComboBox::backgroundColourId, Colour (0xff1b1b1e)); setColour (ComboBox::textColourId, Colour (0xfff2efe6)); setColour (ComboBox::outlineColourId, Colour (0xff5a5a60));
        setColour (ComboBox::arrowColourId, Colour (0xff2f7cf0));
        setColour (PopupMenu::backgroundColourId, Colour (0xff17171a)); setColour (PopupMenu::textColourId, Colour (0xfff2efe6));
        setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xff14306e)); setColour (PopupMenu::headerTextColourId, Colour (0xffe8a040));
        setColour (TextButton::buttonColourId, Colour (0xff2a2a2e)); setColour (TextButton::textColourOffId, Colour (0xfff2efe6));
        setColour (TooltipWindow::backgroundColourId, Colour (0xff202023)); setColour (TooltipWindow::textColourId, Colour (0xfff2efe6));
    }
    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) override
    { if (eltlang::skin() == eltlang::skinModern) drawKnobModern (g, (float) x, (float) y, (float) w, (float) h, pos, a0, a1); else drawKnob3D (g, (float) x, (float) y, (float) w, (float) h, pos, a0, a1); }
};
} // namespace eltskin
