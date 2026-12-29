// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR - Eltronus: okno "Pedalboard" - kostki przed i za wzmacniaczem, wlaczniki nozne, galki, kolejnosc, dodawanie i zdejmowanie kostek.
// Wspolne dla wtyczki i programu. (c) Ron Cyanide / FEKALIA DIABLA. Licencja: GNU GPL v3 + warunki dodatkowe (LICENSE, LICENCJA_WARUNKI_DODATKOWE.txt).
#pragma once
#include "EltronusDSP.h"
#include "EltronusLang.h"

namespace eltpedal
{
using namespace juce;
// Galka czarnych kostek z lat 90.: czarny kolnierz, kolorowa czapka, biala kreska.
struct CapKnobLAF : LookAndFeel_V4
{
    Colour cap; explicit CapKnobLAF (Colour c) : cap (c) {}
    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&) override
    {
        const float cx = (float) x + (float) w * 0.5f, cy = (float) y + (float) h * 0.5f, R = (float) jmin (w, h) * 0.5f - 1.0f, a = a0 + pos * (a1 - a0);
        g.setColour (Colours::black.withAlpha (0.55f)); g.fillEllipse (cx - R + 1.5f, cy - R + 2.5f, 2 * R, 2 * R);
        g.setGradientFill (ColourGradient (Colour (0xff2c2c30), cx - R, cy - R, Colour (0xff050506), cx + R, cy + R, false)); g.fillEllipse (cx - R, cy - R, 2 * R, 2 * R);
        for (int i = 0; i < 18; ++i) { const float t = (float) i * 0.349066f + a; g.setColour (Colour (0x30ffffff)); g.drawLine (cx + std::sin (t) * R * 0.78f, cy - std::cos (t) * R * 0.78f, cx + std::sin (t) * R * 0.98f, cy - std::cos (t) * R * 0.98f, 0.7f); }
        const float r = R * 0.70f; g.setGradientFill (ColourGradient (cap.brighter (0.25f), cx - r * 0.5f, cy - r * 0.6f, cap.darker (0.35f), cx + r, cy + r, true)); g.fillEllipse (cx - r, cy - r, 2 * r, 2 * r);
        g.setColour (Colour (0xfff4f1e4)); g.drawLine (cx + std::sin (a) * r * 0.15f, cy - std::cos (a) * r * 0.15f, cx + std::sin (a) * r * 0.92f, cy - std::cos (a) * r * 0.92f, 1.6f);
    }
};
// Miejsca na wtyczki VST3 (wypelnia je procesor; pedalboard tylko je pokazuje i obsluguje klikniecia).
struct HostRackUI
{
    virtual ~HostRackUI() = default;
    virtual int numSlots() const = 0; virtual bool isPre (int) const = 0; virtual bool loaded (int) const = 0; virtual String name (int) const = 0; virtual String error (int) const = 0;
    virtual bool isOn (int) const = 0; virtual void setOn (int, bool) = 0; virtual int version() const = 0;
    virtual bool load (int, const String& path, const MemoryBlock* state = nullptr) = 0; virtual void unload (int) = 0; virtual void showEditor (int, Component* near) = 0;
    std::function<void (const String&)> trust;                                          // dopisuje plik wybrany przez uzytkownika do zaufanych
};
class PedalPanel : public Component, private Timer
{
public:
    void setHost (HostRackUI* h) { host = h; hostSeen = -1; relayout(); }
    std::function<void()> onGate, onEq, onSize;                 // klik w kostke "Bramka" / "Korektor" otwiera ich okna; onSize = deska zmienila rozmiar
    explicit PedalPanel (eltfx::Settings& ps) : s (ps)
    {
        for (int p = 0; p < eltfx::pdCount; ++p)
        {
            const bool eq = eltfx::kPedals[p].nKnobs > 6;
            for (int k = 0; k < eltfx::kPedals[p].nKnobs; ++k)
            {
                auto& sl = knob[p][k]; sl.setSliderStyle (eq ? Slider::LinearVertical : Slider::RotaryHorizontalVerticalDrag); sl.setTextBoxStyle (Slider::NoTextBox, false, 0, 0); sl.setRange (0.0, 10.0, 0.1);
                sl.setDoubleClickReturnValue (true, eltfx::kPedals[p].def[k]); sl.setPopupDisplayEnabled (true, true, nullptr); sl.setTooltip (eltlang::tr (eltfx::kPedals[p].hint));
                if (eltfx::isRetro90 (p)) sl.setLookAndFeel (p == eltfx::pdFlang90 ? &capBlue : &capMint);
                sl.onValueChange = [this, p, k] { if (! loading) s.set (p, k, (float) knob[p][k].getValue()); }; addChildComponent (sl);
            }
            if (eltfx::numTypes (p) > 0)
            {
                auto& cb = typeBox[p]; for (int t = 0; t < eltfx::numTypes (p); ++t) cb.addItem (eltlang::tr (eltfx::typeName (p, t)), t + 1);
                cb.setTooltip (eltlang::tr (p == eltfx::pdReverb ? "Rodzaj pogłosu: studio nagraniowe, płyta lat 70, sprężyna, hala, katedra, sala prób" : p == eltfx::pdDelay ? "Rodzaj echa: cyfrowe, taśmowe lat 70 albo krótki slapback"
                                               : p == eltfx::pdHarm ? "Interwał drugiego głosu" : p == eltfx::pdMetal2 ? "Charakter przesteru: klasyczny albo ciasny (mniej dołu przed przesterem)" : p == eltfx::pdPhaser2 ? "Ile filtrów: im więcej, tym gęstsze falowanie" : "Liczba głowic taśmy"));
                cb.onChange = [this, p] { if (! loading) s.setType (p, typeBox[p].getSelectedId() - 1); }; addChildComponent (cb);
            }
        }
        resetBtn.setButtonText (eltlang::tr ("Wyłącz wszystkie")); resetBtn.onClick = [this] { for (int p = 0; p < eltfx::pdCount; ++p) s.setOn (p, false); repaint(); }; addAndMakeVisible (resetBtn);
        skinBtn.setButtonText (eltlang::tr (eltlang::pedSkinRef() ? "Kostki: butikowe" : "Kostki: normalne")); skinBtn.onClick = [this] { eltlang::pedSkinRef() = 1 - eltlang::pedSkinRef(); eltlang::save(); skinBtn.setButtonText (eltlang::tr (eltlang::pedSkinRef() ? "Kostki: butikowe" : "Kostki: normalne")); applyKnobSkin(); repaint(); }; addAndMakeVisible (skinBtn); applyKnobSkin();
        chainBox.setTextWhenNothingSelected (eltlang::tr ("Łańcuchy kostek…")); chainBox.setTooltip (eltlang::tr ("Twoje zapisane zestawy kostek (włączone kostki, ich ustawienia i kolejność). Wybierz, żeby wczytać."));
        chainBox.onChange = [this] { const int id = chainBox.getSelectedId(); if (id >= 1001) { applyFactory (id - 1001); return; } const int i = id - 1; if (i >= 0 && i < (int) chains.size()) s.fromString (chains[(size_t) i].second); }; addAndMakeVisible (chainBox);
        chainSave.setButtonText (eltlang::tr ("Zapisz")); chainSave.setTooltip (eltlang::tr ("Zapisuje obecny zestaw kostek pod Twoją nazwą (ta sama nazwa nadpisuje zapis).")); chainSave.onClick = [this] { askChainName(); }; addAndMakeVisible (chainSave);
        chainDel.setButtonText (eltlang::tr ("Usuń")); chainDel.setTooltip (eltlang::tr ("Usuwa wybrany zestaw kostek z listy.")); chainDel.onClick = [this] { deleteChain(); }; addAndMakeVisible (chainDel);
        loadChains();
        pull(); relayout(); startTimerHz (20);
    }
    static bool ownBody (int p) { return p == eltfx::pdMetal2 || p == eltfx::pdPhaser2; }       // kostki z wlasna wyrenderowana obudowa (taka sama w obu wygladach)
    static constexpr int W = 128, H = 240, GAP = 10, X0 = 16, COLS = 6, TOP = 72, SEC = 26;
    struct Slot { int kind; int pedal; juce::Rectangle<int> r; };          // kind: 0 kostka, 1 bramka, 2 wzmacniacz, 3 korektor, 4 "dodaj" przed, 5 "dodaj" za
    const std::vector<Slot>& slots() const { return sl; }
    int sectionY (int i) const { return secY[i]; }
    void paint (Graphics& g) override
    {
        g.setGradientFill (ColourGradient (Colour (0xff141a28), 0, 0, Colour (0xff080b13), 0, (float) getHeight(), false)); g.fillAll();
        g.setColour (Colour (0x0cffffff)); for (int y = 0; y < getHeight(); y += 4) g.drawHorizontalLine (y, 0.0f, (float) getWidth());
        g.setColour (Colour (0xfff2efe6)); g.setFont (Font (FontOptions (17.0f, Font::bold))); g.drawText ("PEDALBOARD", X0, 8, 200, 24, Justification::centredLeft);
        g.setColour (Colour (0xffa8a49a)); g.setFont (Font (FontOptions (11.5f)));
        g.drawText (eltlang::tr ("Stopa = włącz / wyłącz.  Strzałki = kolejność.  × = zdejmij z deski.  + = dołóż kostkę.  Dwuklik na gałce = wartość domyślna."), X0, 34, getWidth() - 2 * X0, 16, Justification::centredLeft);
        g.setFont (Font (FontOptions (11.0f, Font::bold))); g.setColour (Colour (0xff8fbcff));
        g.drawText (eltlang::tr ("GITARA  →  PRZED WZMACNIACZEM"), X0, secY[0] - 16, 400, 12, Justification::centredLeft); g.drawText (eltlang::tr ("ZA WZMACNIACZEM  →  WYJŚCIE"), X0, secY[1] - 16, 400, 12, Justification::centredLeft);
        for (size_t n = 0; n < sl.size(); ++n)
        {
            const auto& e = sl[n]; const auto r = e.r.toFloat();
            if (n > 0 && sl[n - 1].r.getY() == e.r.getY()) { const float x1 = (float) sl[n - 1].r.getRight() - 2.0f, x2 = r.getX() + 2.0f, cy = r.getY() + 60.0f; ColourGradient cg (Colour (0xffb9c3d6), 0, cy - 5.0f, Colour (0xff1c2230), 0, cy + 5.0f, false); g.setGradientFill (cg); g.fillRect (x1, cy - 4.5f, 4.5f, 9.0f); g.fillRect (x2 - 4.5f, cy - 4.5f, 4.5f, 9.0f);
                g.setColour (Colour (0xff07090e)); g.drawLine (x1, cy, x2, cy, 5.0f); g.setColour (Colour (0xff46536e)); g.drawLine (x1 + 4.5f, cy - 1.2f, x2 - 4.5f, cy - 1.2f, 1.0f); }          // kabel
            if (e.kind == 6 && host != nullptr)
            {   // miejsce na wtyczke VST3
                const bool ld = host->loaded (e.pedal), on = ld && host->isOn (e.pedal); const String er = host->error (e.pedal);
                if (! ld)
                {
                    g.setColour (Colour (0x304f9bff)); g.drawRoundedRectangle (r.reduced (2.0f), 10.0f, 1.5f); g.setColour (Colour (0xff4f9bff)); g.setFont (Font (FontOptions (46.0f, Font::bold))); g.drawText ("+", e.r.withTrimmedBottom (70), Justification::centred);
                    g.setFont (Font (FontOptions (12.0f, Font::bold))); g.setColour (Colour (0xffd8d4c8)); g.drawFittedText (eltlang::tr ("Wtyczka VST3"), e.r.withTrimmedTop (118).withHeight (20).reduced (6, 0), Justification::centred, 1);
                    g.setFont (Font (FontOptions (10.0f))); g.setColour (er.isNotEmpty() ? Colour (0xffffc060) : Colour (0xffa8a49a)); g.drawFittedText (er.isNotEmpty() ? eltlang::tr (er) : eltlang::tr ("Kliknij i wybierz efekt innej firmy"), e.r.withTrimmedTop (140).withHeight (90).reduced (8, 0), Justification::centredTop, 7); continue;
                }
                const Colour body = Colour (0xff10224a).withMultipliedBrightness (on ? 1.0f : 0.55f);
                g.setColour (Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.translated (3.0f, 4.0f), 10.0f);
                g.setGradientFill (ColourGradient (body.brighter (0.2f), r.getX(), r.getY(), body.darker (0.5f), r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, 10.0f); g.setColour (Colour (0x504f9bff)); g.drawRoundedRectangle (r.reduced (1.0f), 10.0f, 1.5f);
                g.setFont (Font (FontOptions (15.0f, Font::bold))); g.setColour (Colours::white.withAlpha (0.7f)); g.drawText (juce::CharPointer_UTF8 ("\xc3\x97"), e.r.withHeight (22).withWidth (24).translated (W / 2 - 12, 2), Justification::centred);
                g.setFont (Font (FontOptions (10.0f, Font::bold))); g.setColour (Colour (0xff8fb6ff)); g.drawText ("VST3", e.r.withTrimmedTop (24).withHeight (12), Justification::centred);
                g.setFont (Font (FontOptions (14.0f, Font::bold))); g.setColour (Colours::white); g.drawFittedText (host->name (e.pedal), e.r.withTrimmedTop (40).withHeight (56).reduced (6, 0), Justification::centred, 3, 0.7f);
                const auto ob = juce::Rectangle<float> (r.getX() + 14.0f, r.getY() + 106.0f, (float) W - 28.0f, 26.0f); g.setColour (Colour (0xff1c58c8)); g.fillRoundedRectangle (ob, 5.0f); g.setColour (Colours::white); g.setFont (Font (FontOptions (11.5f, Font::bold))); g.drawText (eltlang::tr ("Otwórz okno"), ob, Justification::centred);
                if (er.isNotEmpty()) { g.setFont (Font (FontOptions (9.5f))); g.setColour (Colour (0xffffc060)); g.drawFittedText (eltlang::tr (er), e.r.withTrimmedTop (134).withHeight (34).reduced (6, 0), Justification::centred, 3); }
                const float lx = r.getCentreX(), ly = r.getBottom() - 64.0f; elt3::drawLed (g, lx, ly, 13.0f, on ? 1.0f : 0.0f); elt3::drawFoot (g, lx, r.getBottom() - 34.0f, 38.0f);
                continue;
            }
            if (e.kind >= 4)
            {
                g.setColour (Colour (0x30ffffff)); g.drawRoundedRectangle (r.reduced (2.0f), 10.0f, 1.5f); g.setColour (Colour (0xff8fbcff)); g.setFont (Font (FontOptions (46.0f, Font::bold))); g.drawText ("+", e.r.withTrimmedBottom (50), Justification::centred);
                g.setFont (Font (FontOptions (12.0f, Font::bold))); g.setColour (Colour (0xffd8d4c8)); g.drawFittedText (eltlang::tr ("Dołóż kostkę"), e.r.withTrimmedTop (140).withHeight (40).reduced (6, 0), Justification::centred, 2); continue;
            }
            const bool fixed = e.kind != 0; const bool on = fixed ? true : s.on[e.pedal].load();
            const Colour body = e.kind == 2 ? Colour (0xff1a1a1c) : (fixed ? Colour (0xff4a4d57) : Colour (eltfx::kPedals[e.pedal].colour)).withMultipliedBrightness (on ? 1.0f : 0.5f);
            const bool own = e.kind == 0 && ownBody (e.pedal), bout = eltlang::pedSkinRef() == 1 && ! own && ! (e.kind == 0 && eltfx::isRetro90 (e.pedal)); softShadow (g, r);
            Colour ink = body.getPerceivedBrightness() > 0.6f ? Colour (0xff141414) : Colours::white;
            if (bout) ink = paintBoutique (g, r, e.kind == 0 ? e.pedal : e.kind + 20, e.kind == 0 ? eltfx::kPedals[e.pedal].colour : 0xff3a4a6a, on, e.kind == 0 ? e.pedal : e.kind + 3);
            else if (own) { elt3::drawBody (g, img (e.pedal == eltfx::pdMetal2 ? elt3::Assets::body1 : elt3::Assets::body2), r, ! on); ink = Colours::white; }
            else if (fixed) elt3::drawBody (g, img (elt3::Assets::body3), r, false);
            else if (eltfx::isRetro90 (e.pedal)) elt3::drawBody (g, img.a->tinted (0xff1d1d22, ! on), r, false);
            else elt3::drawBody (g, img.a->tinted (eltfx::kPedals[e.pedal].colour, ! on), r, false);
            const String title = e.kind == 1 ? eltlang::tr ("BRAMKA") : e.kind == 2 ? eltlang::tr ("WZMACNIACZ") : e.kind == 3 ? eltlang::tr ("KOREKTOR") : eltlang::tr (eltfx::kPedals[e.pedal].name);
            const bool retro = e.kind == 0 && eltfx::isRetro90 (e.pedal);
            g.setColour (ink); g.setFont (Font (FontOptions (13.0f, Font::bold))); if (e.kind == 0 && e.pedal == eltfx::pdPhaser2) { for (float o : { 1.6f, 0.9f }) { g.setColour (elt3::kGlow.withAlpha (on ? 0.35f : 0.1f)); for (int q = 0; q < 8; ++q) g.drawText (title, r.withTrimmedTop (22.0f).withHeight (20.0f).translated (o * std::cos ((float) q * 0.785f), o * std::sin ((float) q * 0.785f)), Justification::centred); } g.setColour (ink); }
            if (! retro && ! (e.kind == 0 && e.pedal == eltfx::pdMetal2)) g.drawFittedText (title, e.r.withTrimmedTop (23).withHeight (20).reduced (4, 0), Justification::centred, 1, 0.7f);
            if (fixed)
            {
                g.setFont (Font (FontOptions (11.0f))); g.setColour (Colours::white.withAlpha (0.75f));
                g.drawFittedText (e.kind == 1 ? eltlang::tr ("Bramka szumów.\nKliknij, żeby otworzyć ustawienia.") : e.kind == 3 ? eltlang::tr ("Korektor i analizator.\nKliknij, żeby otworzyć.") : eltlang::tr ("Głowa, kolumna i mikrofony z głównego okna."), e.r.reduced (10, 0).withTrimmedTop (56).withHeight (90), Justification::centredTop, 6);
                continue;
            }
            const auto& d = eltfx::kPedals[e.pedal];
            if (e.pedal != eltfx::pdLimiter)
            {
                g.setFont (Font (FontOptions (14.0f, Font::bold))); g.setColour (ink.withAlpha (0.9f));
                g.drawText (juce::CharPointer_UTF8 ("\xe2\x97\x80"), e.r.withHeight (22).withWidth (24).translated (4, 3), Justification::centred); g.drawText (juce::CharPointer_UTF8 ("\xe2\x96\xb6"), e.r.withHeight (22).withWidth (24).translated (W - 28, 3), Justification::centred);
                g.setFont (Font (FontOptions (15.0f, Font::bold))); g.setColour (ink.withAlpha (0.7f)); g.drawText (juce::CharPointer_UTF8 ("\xc3\x97"), e.r.withHeight (22).withWidth (24).translated (W / 2 - 12, 2), Justification::centred);
            }
            if (retro)
            {   // czarna kostka z lat 90.: paski pod galkami, malowany napis, tabliczka z numerem, lampka CHECK, duza prostokatna stopa z dwiema srubami
                const bool fl = e.pedal == eltfx::pdFlang90; const Colour acc = (fl ? Colour (0xffa9b8e8) : Colour (0xffe6e3d6)).withMultipliedBrightness (on ? 1.0f : 0.6f); const float x = r.getX(), y = r.getY();
                g.setColour (acc.withAlpha (0.5f)); for (float yy = y + 30.0f; yy < y + 68.0f; yy += 5.0f) g.fillRect (x + 6.0f, yy, (float) W - 12.0f, 1.2f); g.setColour (acc); g.fillRect (x + 6.0f, y + 70.0f, (float) W - 12.0f, 1.6f);
                g.setFont (Font (FontOptions (7.2f, Font::bold))); for (int k = 0; k < d.nKnobs; ++k) { const auto kb = knob[e.pedal][k].getBounds(); g.drawText (upper (eltlang::tr (d.knob[k])), kb.getX() - 10, (int) y + 74, kb.getWidth() + 20, 10, Justification::centred); }
                g.setFont (Font (FontOptions (fl ? 23.0f : 19.0f, Font::bold | Font::italic)));
                if (fl) g.drawFittedText ("FLANGER", (int) x + 7, (int) y + 100, W - 40, 28, Justification::centredLeft, 1, 0.6f);
                else { g.drawFittedText ("DISTORTION", (int) x + 7, (int) y + 92, W - 36, 22, Justification::centredLeft, 1, 0.55f); g.drawFittedText ("PLUS", (int) x + 22, (int) y + 113, 60, 22, Justification::centredLeft, 1, 0.8f); }
                g.setFont (Font (FontOptions (10.0f, Font::bold))); g.drawText ("RC", (int) x + W - 30, (int) y + 96, 24, 11, Justification::centred); g.fillRect (x + (float) W - 30.0f, y + 108.0f, 24.0f, 12.0f);
                g.setColour (Colour (0xff17171b)); g.drawText (fl ? "03" : "04", (int) x + W - 30, (int) y + 108, 24, 12, Justification::centred);
                const float lx = r.getCentreX(), ly = y + 148.0f; g.setColour (acc); g.fillRect (lx + 9.0f, ly - 0.5f, (float) W * 0.5f - 30.0f, 1.2f); g.setFont (Font (FontOptions (6.5f, Font::bold))); g.drawText ("CHECK", (int) lx + 22, (int) ly - 10, 32, 9, Justification::centredRight);
                { Path a; a.addTriangle (x + 4.0f, ly, x + 12.0f, ly - 7.0f, x + 12.0f, ly + 7.0f); a.addRectangle (x + 12.0f, ly - 3.5f, 7.0f, 7.0f); g.fillPath (a); Path b; b.addTriangle (x + (float) W - 19.0f, ly, x + (float) W - 11.0f, ly - 7.0f, x + (float) W - 11.0f, ly + 7.0f); b.addRectangle (x + (float) W - 11.0f, ly - 3.5f, 7.0f, 7.0f); g.strokePath (b, PathStrokeType (1.0f)); }
                elt3::drawLed (g, lx, ly, 12.0f, on ? 1.0f : 0.0f);
                const juce::Rectangle<float> ft (x + 11.0f, y + 162.0f, (float) W - 22.0f, 68.0f);
                g.setColour (Colour (0xff050506)); g.fillRoundedRectangle (ft.expanded (2.0f), 4.0f); g.setGradientFill (ColourGradient (Colour (0xff26262b), ft.getX(), ft.getY(), Colour (0xff101013), ft.getX(), ft.getBottom(), false)); g.fillRoundedRectangle (ft, 3.0f);
                g.setGradientFill (ColourGradient (Colour (0xff0c0c0e), ft.getX(), ft.getY() + 44.0f, Colour (0xff1c1c20), ft.getX(), ft.getBottom(), false)); g.fillRect (ft.withTop (ft.getY() + 44.0f).reduced (1.0f, 0.0f)); g.setColour (Colour (0x22ffffff)); g.fillRect (ft.getX() + 1.0f, ft.getY() + 44.0f, ft.getWidth() - 2.0f, 1.0f);
                for (float sx : { ft.getX() + 22.0f, ft.getRight() - 22.0f }) { g.setColour (Colour (0xff9c8c6c)); g.fillEllipse (sx - 4.0f, ft.getY() + 5.0f, 8.0f, 8.0f); g.setColour (Colour (0xff2a2418)); g.drawLine (sx - 3.0f, ft.getY() + 10.0f, sx + 3.0f, ft.getY() + 8.0f, 1.0f); }
                g.setFont (Font (FontOptions (20.0f, Font::bold))); g.setColour (Colour (0x30ffffff)); g.drawText ("ELT", ft.withHeight (30.0f).translated (0.6f, 15.0f), Justification::centred); g.setColour (Colour (0xff060607)); g.drawText ("ELT", ft.withHeight (30.0f).translated (0.0f, 14.0f), Justification::centred);
                continue;
            }
            const bool eq = d.nKnobs > 6; g.setFont (Font (FontOptions (eq ? 6.8f : (d.nKnobs >= 4 ? 8.5f : 9.5f), Font::bold))); g.setColour (ink.withAlpha (0.9f));
            for (int k = 0; k < d.nKnobs; ++k) { const auto kb = knob[e.pedal][k].getBounds(); g.drawText (upper (eltlang::tr (d.knob[k])), kb.getX() - 14, kb.getBottom() - (eq ? 0 : 4), kb.getWidth() + 28, 11, Justification::centred); }
            if (e.pedal == eltfx::pdMetal2)
            {   // napis i dioda pod galkami, stopa to gumowana plyta z renderu
                g.setFont (Font (FontOptions (12.5f, Font::bold | Font::italic))); g.setColour (Colours::black.withAlpha (0.6f)); g.drawFittedText (title, e.r.withTrimmedTop (114).withHeight (15).withTrimmedLeft (10).withTrimmedRight (26).translated (1, 1), Justification::centredLeft, 1, 0.7f);
                g.setColour (Colour (0xffd9e8ff)); g.drawFittedText (title, e.r.withTrimmedTop (114).withHeight (15).withTrimmedLeft (10).withTrimmedRight (26), Justification::centredLeft, 1, 0.7f); elt3::drawLed (g, r.getRight() - 16.0f, r.getY() + 121.0f, 11.0f, on ? 1.0f : 0.0f); continue;
            }
            const float lx = r.getCentreX(), ly = r.getBottom() - 64.0f; const bool neb = e.pedal == eltfx::pdPhaser2;
            if (neb) { g.setFont (Font (FontOptions (8.0f, Font::bold))); g.setColour (Colour (0xffcfe2ff).withAlpha (0.8f)); g.drawText ("P  H  A  S  E  R", e.r.withTrimmedTop (155).withHeight (10), Justification::centred); }
            elt3::drawLed (g, lx, ly, neb ? 14.0f : 13.0f, ! on ? 0.0f : neb ? 0.25f + 0.75f * s.swirl.load() : 1.0f); elt3::drawFoot (g, lx, r.getBottom() - 34.0f, 38.0f);       // dioda (MGLAWICA: w rytmie falowania) i przelacznik nozny
            if (e.pedal == eltfx::pdLimiter && on) { const float gr = shownGr; g.setColour (Colours::white); g.setFont (Font (FontOptions (10.5f, Font::bold))); g.drawText (gr < -0.3f ? eltlang::tr ("tłumi ") + String (gr, 1) + " dB" : eltlang::tr ("nie tłumi"), e.r.withTrimmedTop (H - 14).withHeight (12), Justification::centred); }
        }
    }
    void resized() override { resetBtn.setBounds (getWidth() - 176, 8, 160, 24); skinBtn.setBounds (getWidth() - 352, 8, 168, 24); chainBox.setBounds (150, 8, 190, 24); chainSave.setBounds (344, 8, 64, 24); chainDel.setBounds (412, 8, 56, 24); }
    // ---- zestawy (lancuchy) kostek zapisane przez uzytkownika: AppData/NAPIERDALATOR Eltronus/lancuchy.xml
    const std::vector<std::pair<String, String>>& chainList() const { return chains; }
    void selectChain (int i) { chainBox.setSelectedId (i + 1, dontSendNotification); }
    static juce::File chainsFile() { return eltlang::dataDir().getChildFile ("lancuchy.xml"); }
    void loadChains()
    {
        chains.clear(); if (auto x = XmlDocument::parse (chainsFile())) for (auto* c : x->getChildIterator()) if (c->hasTagName ("c") && c->getStringAttribute ("n").isNotEmpty()) chains.push_back ({ c->getStringAttribute ("n"), c->getStringAttribute ("d") });
        chainBox.clear (dontSendNotification); for (size_t i = 0; i < chains.size(); ++i) chainBox.addItem (chains[i].first, (int) i + 1);
        if (! chains.empty()) chainBox.addSeparator(); chainBox.addSectionHeading (eltlang::tr ("Gotowe zestawy"));
        for (int i = 0; i < kNumFactory; ++i) chainBox.addItem (eltlang::tr (kFactoryNames[i]), 1001 + i);
        chainBox.setSelectedId (0, dontSendNotification);
    }
    // ---- gotowe zestawy na start (nie da sie ich usunac ani nadpisac); wybor zastepuje obecne ustawienie kostek
    static constexpr int kNumFactory = 10;
    static constexpr const char* kFactoryNames[kNumFactory] = {
        "Stoner: fuzz, echo, pogłos", "Death metal: bramka + Distortion Plus", "Szwedzka piła z bramką", "Doom: fuzz, oktawa, echo taśmowe", "Metal: Strefa Metalu z bramką",
        "Czysta solówka: kompresor, delay, pogłos", "Blues: Blues Drive + pogłos", "Ambient: chorus, echo, pogłos", "Psychodelia: phaser, fuzz, flanger", "Rockowy crunch: overdrive + echo" };
    void applyFactory (int i)
    {
        using namespace eltfx;
        auto on = [this] (int p, std::initializer_list<float> k) { int n = 0; for (float f : k) s.set (p, n++, f); s.setOn (p, true); };
        s.resetAll();
        switch (i)
        {
            case 0: on (pdFuzz, { 7, 4, 6 }); on (pdDelay, { 5, 4, 3 }); on (pdReverb, { 6, 5, 3 }); break;
            case 1: on (pdNs, { 5, 3 }); on (pdDist90, { 6, 5, 8 }); on (pdEq7, { 5, 5, 6, 4, 5, 6, 6, 5 }); break;
            case 2: on (pdNs, { 5, 3 }); on (pdSaw, { 10, 10, 10, 4 }); break;
            case 3: on (pdFuzz, { 8, 3, 5 }); on (pdOct, { 5, 3, 8 }); on (pdSpace, { 4, 4, 4, 2.5f }); break;
            case 4: on (pdNs, { 5, 3 }); on (pdMetal, { 7, 6.5f, 3.5f, 5, 6, 5 }); break;
            case 5: on (pdComp, { 5, 5, 5 }); on (pdDelay, { 4.5f, 3, 2.5f }); on (pdReverb, { 5, 5, 2.5f }); break;
            case 6: on (pdBlues, { 5, 5, 5 }); on (pdReverb, { 4, 5, 2 }); break;
            case 7: on (pdChorus, { 3, 5, 4 }); on (pdDelay, { 6, 5, 4 }); on (pdReverb, { 8, 4, 5 }); break;
            case 8: on (pdPhaser, { 3, 7, 4 }); on (pdFuzz, { 6, 4, 5 }); on (pdFlanger, { 4, 6, 3, 5 }); break;
            case 9: on (pdOd, { 5, 5, 6 }); on (pdDelay, { 3.5f, 2.5f, 2 }); break;
            default: break;
        }
        repaint();
    }
    void storeChains() const
    {
        XmlElement x ("chains"); for (auto& c : chains) { auto* e = x.createNewChildElement ("c"); e->setAttribute ("n", c.first); e->setAttribute ("d", c.second); }
        chainsFile().getParentDirectory().createDirectory(); x.writeTo (chainsFile());
    }
    void saveChain (const String& name)
    {
        const String d = s.toString(); bool found = false; for (auto& c : chains) if (c.first == name) { c.second = d; found = true; }
        if (! found) chains.push_back ({ name, d }); storeChains(); loadChains(); for (size_t i = 0; i < chains.size(); ++i) if (chains[i].first == name) chainBox.setSelectedId ((int) i + 1, dontSendNotification);
    }
    void deleteChain()
    {
        const int i = chainBox.getSelectedId() - 1; if (i < 0 || i >= (int) chains.size()) return; chains.erase (chains.begin() + i); storeChains(); loadChains();
    }
    void askChainName()
    {
        auto* aw = new AlertWindow (eltlang::tr ("Zapisz zestaw kostek"), eltlang::tr ("Nazwa zestawu (istniejąca nazwa zostanie nadpisana):"), MessageBoxIconType::NoIcon, this);
        aw->addTextEditor ("n", ""); aw->addButton (eltlang::tr ("Zapisz"), 1, KeyPress (KeyPress::returnKey)); aw->addButton (eltlang::tr ("Anuluj"), 0, KeyPress (KeyPress::escapeKey));
        Component::SafePointer<PedalPanel> safe (this);
        aw->enterModalState (true, ModalCallbackFunction::create ([safe, aw] (int r)
        {
            if (r != 1 || safe == nullptr) return; const auto nm = aw->getTextEditorContents ("n").trim(); if (nm.isEmpty()) return; safe->saveChain (nm);
        }), true);
    }
    void applyKnobSkin() { for (int p = 0; p < eltfx::pdCount; ++p) for (int k = 0; k < eltfx::kPedals[p].nKnobs; ++k) { if (eltfx::isRetro90 (p) || ownBody (p)) continue; knob[p][k].setLookAndFeel (eltlang::pedSkinRef() == 1 ? &capCream : nullptr); knob[p][k].repaint(); } }
    void mouseDown (const MouseEvent& ev) override
    {
        for (const auto& e : sl)
        {
            if (! e.r.contains (ev.getPosition())) continue; const auto p = ev.getPosition() - e.r.getPosition();
            if (e.kind == 1) { if (onGate) onGate(); return; } if (e.kind == 3) { if (onEq) onEq(); return; } if (e.kind == 2) return;
            if (e.kind == 6)
            {
                if (host == nullptr) return; const int i = e.pedal;
                if (! host->loaded (i)) { chooseVst (i); return; }
                if (p.y < 26 && std::abs (p.x - W / 2) < 16) { host->unload (i); relayout(); return; }
                if (p.y > H - 84) { host->setOn (i, ! host->isOn (i)); repaint(); return; }
                if (p.y >= 100 && p.y <= 138) host->showEditor (i, this);
                return;
            }
            if (e.kind >= 4) { showAddMenu (e.kind == 4, e.r); return; }
            if (p.y < 26 && e.pedal != eltfx::pdLimiter)
            {
                if (p.x < 30) s.move (e.pedal, -1); else if (p.x > W - 30) s.move (e.pedal, 1); else if (std::abs (p.x - W / 2) < 16) s.setPlaced (e.pedal, false);
                relayout(); return;
            }
            if (p.y > H - 84) { s.setOn (e.pedal, ! s.on[e.pedal].load()); repaint(); return; }
        }
    }
    // ---- SKORKA 2: butikowe obudowy kostek (kazda kostka inna: szczotkowany aluminiowy, mlotkowany, kremowy vintage, tweed, karbon, sunburst, kropki, pionowe paski).
    //      Kolory bez czerwieni (czerwien kostki przechodzi na granat); mosiezne wkrety, zlota ramka, kapitaliki.
    static Colour boutiqueBase (int pedal, juce::uint32 argb)
    {
        float h, sat, v; Colour (argb).getHSB (h, sat, v); if (h < 0.07f || h > 0.93f) h = 0.62f;
        static const float sats[8] = { 0.35f, 0.45f, 0.18f, 0.40f, 0.20f, 0.50f, 0.42f, 0.30f }, vals[8] = { 0.62f, 0.50f, 0.88f, 0.58f, 0.22f, 0.55f, 0.60f, 0.48f };
        return Colour::fromHSV (h, sats[pedal & 7], vals[pedal & 7], 1.0f);
    }
    static Colour paintBoutique (Graphics& g, juce::Rectangle<float> r, int pedal, juce::uint32 argb, bool on, int variant)
    {
        const int v = variant & 7; Colour body = boutiqueBase (v, argb).withMultipliedBrightness (on ? 1.0f : 0.6f);
        g.setGradientFill (ColourGradient (body.brighter (0.25f), r.getX(), r.getY(), body.darker (0.45f), r.getRight(), r.getBottom(), false)); g.fillRoundedRectangle (r, 14.0f);
        Graphics::ScopedSaveState ss (g); Path clip; clip.addRoundedRectangle (r, 14.0f); g.reduceClipRegion (clip);
        const float x = r.getX(), y = r.getY(), w = r.getWidth(), hgt = r.getHeight(); Random rnd (pedal * 977 + 13);
        switch (v)
        {
            case 0: for (float yy = y; yy < y + hgt; yy += 2.0f) { g.setColour ((((int) yy / 2) & 1) ? Colour (0x14ffffff) : Colour (0x12000000)); g.fillRect (x, yy, w, 1.0f); } break;                       // szczotkowany
            case 1: for (int i = 0; i < 520; ++i) { const float px = x + rnd.nextFloat() * w, py = y + rnd.nextFloat() * hgt; g.setColour (Colour (0x22000000)); g.fillEllipse (px, py, 6.0f, 6.0f); g.setColour (Colour (0x1cffffff)); g.fillEllipse (px - 1.0f, py - 1.0f, 4.0f, 4.0f); } break;   // mlotkowany
            case 2: g.setColour (Colour (0x18503010)); for (float yy = y + 6.0f; yy < y + hgt; yy += 7.0f) g.drawLine (x, yy + std::sin (yy * 0.3f) * 1.5f, x + w, yy + std::cos (yy * 0.2f) * 1.5f, 0.8f); break;   // kremowy, jak stara szlifowana lakierowana deska
            case 3: g.setColour (Colour (0x22000000)); for (float d = -hgt; d < w; d += 8.0f) g.drawLine (x + d, y, x + d + hgt, y + hgt, 1.4f); g.setColour (Colour (0x16ffffff)); for (float d = -hgt + 4.0f; d < w; d += 8.0f) g.drawLine (x + d + hgt, y, x + d, y + hgt, 1.0f); break;   // tweed
            case 4: for (float yy = y; yy < y + hgt; yy += 6.0f) for (float xx = x; xx < x + w; xx += 6.0f) { if ((((int) (xx - x) / 6) + ((int) (yy - y) / 6)) & 1) { g.setColour (Colour (0x1affffff)); g.fillRect (xx, yy, 6.0f, 6.0f); } } break;   // karbon
            case 5: for (int i = 0; i < 70; ++i) { g.setColour (Colour::fromHSV (0.52f + rnd.nextFloat() * 0.2f, 0.4f, 0.9f, 0.22f)); const float s = 1.5f + rnd.nextFloat() * 4.0f; g.fillEllipse (x + rnd.nextFloat() * w, y + rnd.nextFloat() * hgt, s, s); } break;   // malowany w kropki
            case 6: { ColourGradient sb (body.brighter (0.45f), r.getCentreX(), r.getCentreY() + 20.0f, body.darker (0.7f), r.getX(), r.getY(), true); g.setGradientFill (sb); g.fillRect (r); } break;   // sunburst
            default: g.setColour (Colour (0x20ffffff)); for (float xx = x + 5.0f; xx < x + w; xx += 6.0f) g.drawLine (xx, y, xx, y + hgt, 1.0f); break;               // pionowe paski
        }
        g.setGradientFill (ColourGradient (Colour (0x30ffffff), x, y, Colour (0x00ffffff), x, y + hgt * 0.35f, false)); g.fillRect (r);
        g.setColour (Colour (0xffc9a85a).withAlpha (on ? 0.95f : 0.6f)); g.drawRoundedRectangle (r.reduced (4.0f), 11.0f, 1.8f); g.setColour (Colours::black.withAlpha (0.5f)); g.drawRoundedRectangle (r.reduced (1.0f), 13.0f, 1.2f);
        for (int k = 0; k < 4; ++k) { const float sx = (k & 1) ? r.getRight() - 12.0f : x + 12.0f, sy = (k & 2) ? r.getBottom() - 12.0f : y + 12.0f; g.setColour (Colour (0xff3a2f18)); g.fillEllipse (sx - 4.5f, sy - 4.5f, 9.0f, 9.0f); g.setGradientFill (ColourGradient (Colour (0xffe8cf8a), sx - 3.0f, sy - 3.0f, Colour (0xff7a6228), sx + 3.0f, sy + 3.0f, false)); g.fillEllipse (sx - 3.5f, sy - 3.5f, 7.0f, 7.0f); g.setColour (Colour (0xff2a2210)); g.drawLine (sx - 2.5f, sy + 1.0f, sx + 2.5f, sy - 1.0f, 1.0f); }
        return body.getPerceivedBrightness() > 0.55f ? Colour (0xff1c1608) : Colour (0xfff4ecd0);
    }
    static void softShadow (Graphics& g, juce::Rectangle<float> r) { for (int k = 5; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.13f)); g.fillRoundedRectangle (r.translated (2.5f, 4.0f).expanded ((float) k), 10.0f + (float) k); } }
    void addPedal (int id) { s.setPlaced (id, true); s.setOn (id, true); relayout(); }
    void refresh() { pull(); relayout(); }
    static String upper (const String& t) { return eltlang::upper (t); }
private:
    void chooseVst (int i)
    {
        File start;
       #if JUCE_WINDOWS
        start = File::getSpecialLocation (File::globalApplicationsDirectory).getChildFile ("Common Files").getChildFile ("VST3");
       #endif
        chooser = std::make_unique<FileChooser> (eltlang::tr ("Wybierz efekt VST3 (plik albo folder z końcówką .vst3)"), start, "*.vst3");
        Component::SafePointer<PedalPanel> safe (this); chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::canSelectDirectories, [safe, i] (const FileChooser& fc)
        {
            if (safe == nullptr || safe->host == nullptr) return; const auto f = fc.getResult(); if (f == File()) return;
            if (safe->host->trust) safe->host->trust (f.getFullPathName());                             // uzytkownik sam wskazal ten plik = zaufany na tym komputerze
            safe->host->load (i, f.getFullPathName()); safe->relayout();
        });
    }
    void showAddMenu (bool pre, juce::Rectangle<int> at)
    {
        PopupMenu m; m.addSectionHeader (eltlang::tr (pre ? "Kostki przed wzmacniacz" : "Kostki za wzmacniacz"));
        for (int i = 0; i < eltfx::pdCount; ++i) if (i != eltfx::pdLimiter && eltfx::kPedals[i].pre == pre && ! s.placed[i].load()) m.addItem (i + 1, eltlang::tr (eltfx::kPedals[i].name) + String::fromUTF8 ("  –  ") + eltlang::tr (eltfx::kPedals[i].hint));
        Component::SafePointer<PedalPanel> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (at)), [safe] (int r) { if (safe != nullptr && r > 0) safe->addPedal (r - 1); });
    }
    void relayout()
    {
        sl.clear(); int col = 0, y = TOP + 18; secY[0] = y;
        auto put = [&] (int kind, int pedal) { if (col >= COLS) { col = 0; y += H + GAP + 6; } sl.push_back ({ kind, pedal, juce::Rectangle<int> (X0 + col * (W + GAP), y, W, H) }); ++col; };
        bool morePre = false, morePost = false;
        auto putHost = [&] (bool pre) { if (host == nullptr) return; bool freeShown = false; for (int i = 0; i < host->numSlots(); ++i) if (host->isPre (i) == pre) { if (host->loaded (i)) put (6, i); else if (! freeShown) { put (6, i); freeShown = true; } } };   // zajete miejsca + jedno wolne
        put (1, -1); for (int i = 0; i < eltfx::kNumPre; ++i) { const int id = s.orderPre[i].load(); if (s.placed[id].load()) put (0, id); else morePre = true; } if (morePre) put (4, -1); putHost (true); put (2, -1);
        col = 0; y += H + SEC + 14; secY[1] = y;
        for (int i = 0; i < eltfx::kNumPost; ++i) { const int id = s.orderPost[i].load(); if (s.placed[id].load()) put (0, id); else morePost = true; } if (morePost) put (5, -1); putHost (false); put (3, -1); put (0, eltfx::pdLimiter);
        for (int p = 0; p < eltfx::pdCount; ++p) { for (int k = 0; k < eltfx::kPedals[p].nKnobs; ++k) knob[p][k].setVisible (false); typeBox[p].setVisible (false); }
        for (const auto& e : sl) if (e.kind == 0)
        {
            const auto& d = eltfx::kPedals[e.pedal]; const bool ty = eltfx::numTypes (e.pedal) > 0; const int x = e.r.getX(), y0 = e.r.getY();
            for (int k = 0; k < d.nKnobs; ++k)
            {
                juce::Rectangle<int> b;
                if (eltfx::isRetro90 (e.pedal)) { if (d.nKnobs == 4) b = { x + 5 + k * 30, y0 + 33, 28, 28 }; else b = { x + 9 + k * 38, y0 + 30, 34, 34 }; }
                else if (d.nKnobs > 6) b = { x + 7 + k * 14, y0 + 48, 16, 84 };
                else if (e.pedal == eltfx::pdMetal2) b = { x + 7 + (k % 3) * 40, y0 + 27 + (k / 3) * 42, 34, 34 };
                else if (d.nKnobs > 4) b = { x + 4 + (k % 3) * 41, y0 + 44 + (k / 3) * 52, 38, 38 };
                else if (d.nKnobs == 4 && ty) b = { x + 18 + (k % 2) * 56, y0 + 42 + (k / 2) * 45, 36, 36 };
                else if (d.nKnobs == 4) b = { x + 14 + (k % 2) * 56, y0 + 46 + (k / 2) * 52, 44, 44 };
                else if (d.nKnobs == 3) b = { x + 3 + k * 41, y0 + (ty ? 50 : 62) + (k == 1 ? (ty ? 28 : 26) : 0), 40, 40 };
                else b = { x + 14 + k * 56, y0 + 64, 44, 44 };
                knob[e.pedal][k].setBounds (b); knob[e.pedal][k].setVisible (true);
            }
            if (ty) { if (e.pedal == eltfx::pdMetal2) typeBox[e.pedal].setBounds (x + 24, y0 + 137, W - 48, 18); else typeBox[e.pedal].setBounds (x + 9, y0 + 132, W - 18, 20); typeBox[e.pedal].setVisible (true); }
        }
        const int w = 2 * X0 + COLS * (W + GAP) - GAP, h = y + H + 16; if (w != getWidth() || h != getHeight()) { setSize (w, h); if (onSize) onSize(); }
        repaint();
    }
    void pull()
    {
        loading = true; seen = s.version.load();
        for (int p = 0; p < eltfx::pdCount; ++p) { for (int k = 0; k < eltfx::kPedals[p].nKnobs; ++k) knob[p][k].setValue (s.v[p][k].load(), dontSendNotification); if (eltfx::numTypes (p) > 0) typeBox[p].setSelectedId (s.type[p].load() + 1, dontSendNotification); }
        loading = false;
    }
    void timerCallback() override
    {
        if (! isShowing()) return; if (s.version.load() != seen) { pull(); relayout(); }
        if (host != nullptr && host->version() != hostSeen) { hostSeen = host->version(); relayout(); }
        const float gr = s.limGr.load(); if (std::abs (gr - shownGr) > 0.05f) { shownGr = gr; repaint(); }
        if (s.on[eltfx::pdPhaser2].load() && std::abs (s.swirl.load() - shownSwirl) > 0.03f) { shownSwirl = s.swirl.load(); for (const auto& e : sl) if (e.kind == 0 && e.pedal == eltfx::pdPhaser2) repaint (e.r.getCentreX() - 16, e.r.getBottom() - 80, 32, 32); }
    }
    HostRackUI* host = nullptr; int hostSeen = -1; std::unique_ptr<FileChooser> chooser;
    CapKnobLAF capBlue { Colour (0xffa9b5e2) }, capMint { Colour (0xff80d8b4) }, capCream { Colour (0xffe9dcb4) };
    eltfx::Settings& s; Slider knob[eltfx::pdCount][eltfx::kMaxKnobs]; ComboBox typeBox[eltfx::pdCount]; TextButton resetBtn, skinBtn, chainSave, chainDel; ComboBox chainBox; std::vector<std::pair<String, String>> chains; bool loading = false; int seen = -1, secY[2] { 0, 0 }; float shownGr = 0.0f, shownSwirl = 0.0f; elt3::Use img; std::vector<Slot> sl;
};

class PedalWindow : public DocumentWindow
{
public:
    PedalWindow (eltfx::Settings& ps, std::function<void()> openGate, std::function<void()> openEq, LookAndFeel* lf, HostRackUI* hostRack = nullptr)
        : DocumentWindow (String ("NAPIERDALATOR") + String::fromUTF8 (" \xe2\x80\x93 Pedalboard"), Colour (0xff121214), DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true); panel = new PedalPanel (ps); panel->onGate = std::move (openGate); panel->onEq = std::move (openEq); if (lf != nullptr) panel->setLookAndFeel (lf); panel->setHost (hostRack);
        view.setViewedComponent (panel, true); view.setScrollBarsShown (true, false); view.setScrollBarThickness (12); fit();
        setContentNonOwned (&view, true); setResizable (false, false); setAlwaysOnTop (true);
        panel->onSize = [this] { fit(); setContentComponentSize (view.getWidth(), view.getHeight()); };
    }
    ~PedalWindow() override { panel->onSize = nullptr; panel->setLookAndFeel (nullptr); clearContentComponent(); }
    void closeButtonPressed() override { setVisible (false); }
private:
    void fit()
    {
        int maxH = 700; if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay()) maxH = jmax (420, d->userArea.getHeight() - 90);
        const int h = jmin (panel->getHeight(), maxH); view.setSize (panel->getWidth() + (h < panel->getHeight() ? 12 : 0), h);
    }
    Viewport view; PedalPanel* panel = nullptr;
};
} // namespace eltpedal
