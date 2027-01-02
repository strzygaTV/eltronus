// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// 1.7.0: okno MAGNETOFONU WIELOSLADOWEGO (sciezki, os czasu z falami, edycja) i przycisk z kaseta. Silnik: EltronusMulti.h.
#pragma once
#include "EltronusMulti.h"

namespace eltmultiui
{
using namespace juce; using eltmulti::Multitrack; using eltmulti::Project; using eltmulti::Track; using eltmulti::Clip;
static const Colour cBg (0xff070a14), cPanel (0xff0d1426), cLine (0xff1e3a78), cText (0xffdce6ff), cDim (0xff8fa6d8), cAcc (0xff3d8bff), cHi (0xff7fd0ff);
static inline Colour kindColour (int k) { static const uint32 c[4] = { 0xff2f6fd6, 0xff1fa6c9, 0xff5a5bd6, 0xff4a8fa8 }; return Colour (c[jlimit (0, 3, k)]); }
static inline String timeText (int64 s, double sr) { const double t = (double) s / jmax (1.0, sr); const int m = (int) (t / 60.0); return String (m) + ":" + String (t - m * 60.0, 1).paddedLeft ('0', 4); }
static inline String T (const char* s) { return eltlang::tr (s); }
static inline bool analog() { return eltlang::skin() == eltlang::skinEltronus; }          // skorka analogowa (realistyczna) albo nowoczesna

// ---- analogowa skorka: szczotkowany metal, sruby, drewno, szpule, wskazniki wychylowe
static void brushed (Graphics& g, Rectangle<float> r, Colour top, Colour bot, int seed)
{
    g.setGradientFill (ColourGradient (top, r.getX(), r.getY(), bot, r.getX(), r.getBottom(), false)); g.fillRect (r);
    Random rnd (seed); for (float y = r.getY(); y < r.getBottom(); y += 1.5f) { g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.015f + rnd.nextFloat() * 0.03f)); g.drawHorizontalLine ((int) y, r.getX(), r.getRight()); }
}
static void screw (Graphics& g, float cx, float cy, float ph = 0.6f)
{
    g.setGradientFill (ColourGradient (Colour (0xffb9c1cf), cx - 3, cy - 3, Colour (0xff4b525e), cx + 3, cy + 3, false)); g.fillEllipse (cx - 4, cy - 4, 8, 8);
    g.setColour (Colour (0xff10141c)); g.drawEllipse (cx - 4, cy - 4, 8, 8, 0.8f); g.drawLine (cx - 2.6f * std::cos (ph), cy - 2.6f * std::sin (ph), cx + 2.6f * std::cos (ph), cy + 2.6f * std::sin (ph), 1.3f);
}
static void wood (Graphics& g, Rectangle<float> r)
{
    g.setGradientFill (ColourGradient (Colour (0xff5a3a20), r.getX(), r.getY(), Colour (0xff2c1a0c), r.getX(), r.getBottom(), false)); g.fillRect (r);
    Random rnd (77); for (int k = 0; k < 26; ++k) { const float y = r.getY() + rnd.nextFloat() * r.getHeight(); g.setColour (Colour (rnd.nextBool() ? 0x30000000 : 0x18ffd9a0)); g.drawHorizontalLine ((int) y, r.getX(), r.getRight()); }
    g.setColour (Colour (0x66000000)); g.drawHorizontalLine ((int) r.getY(), r.getX(), r.getRight());
}
static void drawReel (Graphics& g, float cx, float cy, float R, float pack, float phase)
{
    g.setColour (Colour (0x66000000)); g.fillEllipse (cx - R + 2, cy - R + 3, R * 2, R * 2);
    g.setGradientFill (ColourGradient (Colour (0xffc4ccda), cx - R * 0.6f, cy - R * 0.7f, Colour (0xff4a505c), cx + R, cy + R, true)); g.fillEllipse (cx - R, cy - R, R * 2, R * 2);
    g.setColour (Colour (0xff10141c)); g.drawEllipse (cx - R, cy - R, R * 2, R * 2, 1.4f);
    for (int k = 0; k < 3; ++k) { const float a = phase + k * MathConstants<float>::twoPi / 3.0f + 0.52f, hx = cx + std::cos (a) * R * 0.66f, hy = cy + std::sin (a) * R * 0.66f, hr = R * 0.2f; g.setColour (Colour (0xff06090f)); g.fillEllipse (hx - hr, hy - hr, hr * 2, hr * 2); }
    g.setGradientFill (ColourGradient (Colour (0xff1c2748), cx - pack, cy - pack, Colour (0xff060a16), cx + pack, cy + pack, false)); g.fillEllipse (cx - pack, cy - pack, pack * 2, pack * 2);
    g.setColour (Colour (0x4a7fa6ff)); g.drawEllipse (cx - pack + 1.5f, cy - pack + 1.5f, pack * 2 - 3, pack * 2 - 3, 1.0f);
    const float hr = R * 0.24f; g.setGradientFill (ColourGradient (Colour (0xffe3e9f4), cx - hr, cy - hr, Colour (0xff7d8696), cx + hr, cy + hr, false)); g.fillEllipse (cx - hr, cy - hr, hr * 2, hr * 2);
    g.setColour (Colour (0xff10141c)); for (int k = 0; k < 3; ++k) { const float a = phase + k * MathConstants<float>::twoPi / 3.0f; g.drawLine (cx, cy, cx + std::cos (a) * hr * 0.95f, cy + std::sin (a) * hr * 0.95f, 2.0f); }
    g.fillEllipse (cx - 2.5f, cy - 2.5f, 5, 5);
}
static void drawVu (Graphics& g, Rectangle<float> r, float v01, const String& label)
{
    g.setColour (Colour (0xff05080f)); g.fillRoundedRectangle (r.expanded (3.0f), 6.0f); auto f = r;
    g.setGradientFill (ColourGradient (Colour (0xfff5f0dc), f.getX(), f.getY(), Colour (0xffd2cbad), f.getX(), f.getBottom(), false)); g.fillRoundedRectangle (f, 4.0f);
    const float cx = f.getCentreX(), py = f.getBottom() - 8.0f, rad = f.getHeight() - 20.0f; auto ang = [] (float n) { return (n - 0.5f) * 1.75f; };
    g.setColour (Colour (0xff0b1634));
    for (int k = 0; k <= 22; ++k) { const float n = k / 22.0f, a = ang (n), l = (k % 2 == 0) ? 9.0f : 5.0f, c = std::sin (a), s = -std::cos (a); g.drawLine (cx + c * (rad - l), py + s * (rad - l), cx + c * rad, py + s * rad, (k % 2 == 0) ? 1.4f : 0.8f); }
    { Path band; const float n0 = 30.0f / 33.0f; for (int k = 0; k <= 8; ++k) { const float a = ang (n0 + (1.0f - n0) * k / 8.0f); const float x = cx + std::sin (a) * (rad - 4), y = py - std::cos (a) * (rad - 4); if (k == 0) band.startNewSubPath (x, y); else band.lineTo (x, y); } g.setColour (Colour (0xff1c3f9a)); g.strokePath (band, PathStrokeType (3.0f)); }
    g.setFont (Font (FontOptions (9.0f, Font::bold))); const char* nums[] = { "-30", "-20", "-10", "-5", "0", "+3" }; const float pos[] = { 0.0f, 10.0f / 33, 20.0f / 33, 25.0f / 33, 30.0f / 33, 1.0f };
    for (int k = 0; k < 6; ++k) { const float a = ang (pos[k]); g.drawText (nums[k], Rectangle<float> (cx + std::sin (a) * (rad - 17) - 12, py - std::cos (a) * (rad - 17) - 6, 24, 12), Justification::centred, false); }
    g.setFont (Font (FontOptions (11.0f, Font::bold))); g.drawText (label, f.withTrimmedTop (f.getHeight() * 0.52f).withTrimmedBottom (14.0f), Justification::centred, false); g.setFont (Font (FontOptions (8.0f))); g.drawText ("VU", f.reduced (6, 3), Justification::topLeft, false);
    const float a = ang (jlimit (0.0f, 1.0f, v01)); g.setColour (Colour (0x44000000)); g.drawLine (cx + 1.5f, py + 1.5f, cx + std::sin (a) * (rad - 3) + 1.5f, py - std::cos (a) * (rad - 3) + 1.5f, 1.6f);
    g.setColour (Colour (0xff0a0e1a)); g.drawLine (cx, py, cx + std::sin (a) * (rad - 3), py - std::cos (a) * (rad - 3), 1.5f); g.fillEllipse (cx - 5, py - 5, 10, 10);
    g.setColour (Colour (0x20ffffff)); g.fillRoundedRectangle (f.withHeight (f.getHeight() * 0.4f).reduced (2.0f), 3.0f); g.setColour (Colour (0xff4a4636)); g.drawRoundedRectangle (f, 4.0f, 1.0f);
}
struct AnalogLAF : eltskin::KnobLAF
{
    AnalogLAF() { setColour (TextButton::textColourOffId, Colour (0xfff0f4ff)); setColour (TextButton::textColourOnId, Colours::white); setColour (Label::textColourId, Colour (0xffe9e4d2)); }
    void drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f); const bool on = b.getToggleState(), pr = down; Colour t = on ? Colour (0xff5a9bff) : Colour (0xff737b89), bt = on ? Colour (0xff1b4aa8) : Colour (0xff30353d); if (over) t = t.brighter (0.12f);
        if (pr) std::swap (t, bt); g.setGradientFill (ColourGradient (t, r.getX(), r.getY(), bt, r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, 4.0f);
        if (on) { g.setColour (Colour (0x403d8bff)); g.drawRoundedRectangle (r.expanded (1.0f), 5.0f, 2.0f); }
        g.setColour (Colour (0xff0b0f1a)); g.drawRoundedRectangle (r, 4.0f, 1.2f); if (! pr) { g.setColour (Colours::white.withAlpha (0.28f)); g.drawLine (r.getX() + 4, r.getY() + 1.6f, r.getRight() - 4, r.getY() + 1.6f); }
        if (! b.isEnabled()) { g.setColour (Colour (0x80060a14)); g.fillRoundedRectangle (r, 4.0f); }
    }
    void drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float mn, float mx, Slider::SliderStyle st, Slider& s) override
    {
        if (st != Slider::LinearHorizontal) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, mn, mx, st, s); return; }
        const float cy = y + h * 0.5f; g.setColour (Colour (0xff04070d)); g.fillRoundedRectangle ((float) x, cy - 3, (float) w, 6, 3.0f); g.setColour (Colour (0xff3a4458)); g.drawRoundedRectangle ((float) x, cy - 3, (float) w, 6, 3.0f, 1.0f);
        g.setColour (Colour (0x80aab8d8)); for (int k = 0; k <= 10; ++k) g.drawVerticalLine (x + (int) (w * k / 10.0f), cy - 8, cy - 5);
        const float cw = 13.0f, ch = 22.0f; Rectangle<float> cap (pos - cw / 2, cy - ch / 2, cw, ch); g.setColour (Colour (0x66000000)); g.fillRoundedRectangle (cap.translated (1.5f, 2.0f), 2.0f);
        g.setGradientFill (ColourGradient (Colour (0xffdfe5f0), cap.getX(), cap.getY(), Colour (0xff6a7282), cap.getX(), cap.getBottom(), false)); g.fillRoundedRectangle (cap, 2.0f); g.setColour (Colour (0xff0c101a)); g.drawRoundedRectangle (cap, 2.0f, 1.0f);
        g.setColour (Colour (0xff1c3f9a)); g.fillRect (cap.getCentreX() - 1.0f, cap.getY() + 3, 2.0f, ch - 6);
    }
};

// ---- Przycisk "MAGNETOFON" z kaseta (w glownym oknie wtyczki): szpule kreca sie, gdy magnetofon gra albo nagrywa
class CassetteButton : public Button, private Timer
{
public:
    explicit CassetteButton (Multitrack& mm) : Button ("magnetofon"), m (mm) { setMouseCursor (MouseCursor::PointingHandCursor); startTimerHz (25); }
    void paintButton (Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.0f); const bool act = m.playing.load() || m.recording.load();
        ColourGradient gr (Colour (over ? 0xff2a5fc0 : 0xff1d4796), b.getX(), b.getY(), Colour (0xff081a45), b.getX(), b.getBottom(), false); g.setGradientFill (gr); g.fillRoundedRectangle (b, 5.0f);
        g.setColour (Colour (act ? 0xff7fd0ff : 0xff4f86e0)); g.drawRoundedRectangle (b, 5.0f, down ? 2.4f : 1.6f);
        if (act) { g.setColour (Colour (0x337fd0ff)); g.drawRoundedRectangle (b.expanded (1.5f), 6.0f, 2.0f); }
        const float cy = b.getCentreY(), r = jmin (7.5f, b.getHeight() * 0.3f); auto reel = [&] (float cx, float ph)
        {
            g.setColour (Colour (0xff050c20)); g.fillEllipse (cx - r, cy - r, r * 2, r * 2); g.setColour (Colour (0xffbcd6ff)); g.drawEllipse (cx - r, cy - r, r * 2, r * 2, 1.2f);
            for (int k = 0; k < 3; ++k) { const float a = ph + k * MathConstants<float>::twoPi / 3.0f; g.drawLine (cx, cy, cx + std::cos (a) * (r - 1.5f), cy + std::sin (a) * (r - 1.5f), 1.6f); }
            g.fillEllipse (cx - 1.8f, cy - 1.8f, 3.6f, 3.6f);
        };
        reel (b.getX() + 15.0f, phase); reel (b.getRight() - 15.0f, phase * 0.8f + 1.0f);
        g.setColour (Colour (0xfff2f7ff)); g.setFont (Font (FontOptions (12.5f, Font::bold))); g.drawText ("MAGNETOFON", b.reduced (26.0f, 0.0f), Justification::centred, false);
    }
private:
    void timerCallback() override { const bool act = m.playing.load() || m.recording.load(); if (act) { phase += 0.28f; if (phase > 100.0f) phase -= 100.0f; repaint(); } else if (wasAct) repaint(); wasAct = act; }
    Multitrack& m; float phase = 0.0f; bool wasAct = false;
};

// ---- naglowek sciezki (lewa kolumna)
class Header : public Component
{
public:
    Header (Multitrack& mm, int idx, const Track& t, bool an) : m (mm), i (idx), analogLook (an)
    {
        auto tb = [this] (TextButton& b, const char* txt, uint32 on) { b.setButtonText (txt); b.setClickingTogglesState (true); b.setColour (TextButton::buttonColourId, Colour (0xff12224a)); b.setColour (TextButton::buttonOnColourId, Colour (on)); b.setColour (TextButton::textColourOffId, cDim); b.setColour (TextButton::textColourOnId, Colours::white); addAndMakeVisible (b); };
        tb (armB, "R", 0xff2a7fff); tb (muteB, "M", 0xff4d5f8a); tb (soloB, "S", 0xff18a8c8); armB.setTooltip (T ("Gotowa do nagrywania: nagra się tutaj to, co gra z wtyczki")); muteB.setTooltip (T ("Wycisz ścieżkę")); soloB.setTooltip (T ("Tylko ta ścieżka"));
        name.setEditable (false, true, false); name.setColour (Label::textColourId, cText); name.setFont (Font (FontOptions (12.0f, Font::bold))); name.setMinimumHorizontalScale (0.6f); addAndMakeVisible (name);
        for (auto* s : { &vol, &pan }) { s->setSliderStyle (Slider::LinearHorizontal); s->setTextBoxStyle (Slider::NoTextBox, false, 0, 0); s->setColour (Slider::trackColourId, cAcc); s->setColour (Slider::thumbColourId, cHi); addAndMakeVisible (*s); }
        vol.setRange (0.0, 1.5, 0.01); vol.setDoubleClickReturnValue (true, 1.0); pan.setRange (-1.0, 1.0, 0.01); pan.setDoubleClickReturnValue (true, 0.0);
        vol.setTooltip (T ("Głośność ścieżki")); pan.setTooltip (T ("Położenie w panoramie (lewo – prawo)"));
        kindL.setColour (Label::textColourId, analogLook ? Colour (0xffb9b49c) : cDim); kindL.setFont (Font (FontOptions (9.5f))); addAndMakeVisible (kindL);
        if (analogLook) { name.setColour (Label::textColourId, Colour (0xfff2eddb)); for (auto* sl : { &vol, &pan }) { sl->setSliderStyle (Slider::RotaryHorizontalVerticalDrag); sl->setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true); sl->setPopupDisplayEnabled (true, true, nullptr); } }
        armB.onClick = [this] { m.setTrack (i, [v = armB.getToggleState()] (Track& t) { t.arm = v; }); };
        muteB.onClick = [this] { m.setTrack (i, [v = muteB.getToggleState()] (Track& t) { t.mute = v; }); };
        soloB.onClick = [this] { m.setTrack (i, [v = soloB.getToggleState()] (Track& t) { t.solo = v; }); };
        vol.onValueChange = [this] { m.setTrack (i, [v = (float) vol.getValue()] (Track& t) { t.vol = v; }); };
        pan.onValueChange = [this] { m.setTrack (i, [v = (float) pan.getValue()] (Track& t) { t.pan = v; }); };
        name.onTextChange = [this] { m.setTrack (i, [v = name.getText().substring (0, 24)] (Track& t) { t.name = v; }); };
        refresh (t);
    }
    void refresh (const Track& t)
    {
        armB.setToggleState (t.arm, dontSendNotification); muteB.setToggleState (t.mute, dontSendNotification); soloB.setToggleState (t.solo, dontSendNotification);
        if (! name.isBeingEdited()) name.setText (t.name, dontSendNotification);
        if (! vol.isMouseButtonDown()) vol.setValue (t.vol, dontSendNotification); if (! pan.isMouseButtonDown()) pan.setValue (t.pan, dontSendNotification);
        kindL.setText (T (eltmulti::kKindNames[jlimit (0, 3, t.kind)]), dontSendNotification); kind = t.kind;
    }
    void paint (Graphics& g) override
    {
        if (analogLook)
        {
            auto b = getLocalBounds().toFloat().reduced (1.0f); Graphics::ScopedSaveState ss (g); Path rp; rp.addRoundedRectangle (b, 4.0f); g.reduceClipRegion (rp);
            brushed (g, b, selected ? Colour (0xff6a7fa6) : Colour (0xff5b6272), selected ? Colour (0xff35466a) : Colour (0xff2c313b), 100 + i);
            g.setColour (kindColour (kind)); g.fillRect (b.withWidth (5.0f)); g.setColour (Colour (0x55ffffff)); g.drawLine (b.getX() + 6, b.getY() + 1, b.getRight() - 2, b.getY() + 1);
            g.setColour (Colour (0xff0a0e18)); g.setFont (Font (FontOptions (8.0f, Font::bold))); g.drawText ("VOL", volR.getX() - 4, volR.getBottom() + 1, volR.getWidth() + 8, 9, Justification::centred, false); g.drawText ("PAN", panR.getX() - 4, panR.getBottom() + 1, panR.getWidth() + 8, 9, Justification::centred, false);
            screw (g, b.getX() + 10, b.getBottom() - 8, 0.3f + i); g.setColour (selected ? Colour (0xff7fd0ff) : Colour (0xff0a0e18)); g.drawRoundedRectangle (b, 4.0f, selected ? 1.6f : 1.0f); return;
        }
        auto b = getLocalBounds().toFloat().reduced (1.0f); g.setColour (selected ? Colour (0xff142a5a) : cPanel); g.fillRoundedRectangle (b, 4.0f);
        g.setColour (kindColour (kind)); g.fillRoundedRectangle (b.removeFromLeft (4.0f), 2.0f); g.setColour (selected ? cAcc : cLine); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 4.0f, 1.0f);
        g.setColour (cDim); g.setFont (Font (FontOptions (9.5f, Font::bold))); g.drawText ("VOL", volR.withWidth (26), Justification::centredLeft, false); g.drawText ("PAN", panR.withWidth (26), Justification::centredLeft, false);
    }
    void resized() override
    {
        if (analogLook)
        {
            const int w = getWidth(), kn = jlimit (24, 34, getHeight() - 34); name.setBounds (12, 4, 84, 20); kindL.setBounds (12, 24, 84, 12); armB.setBounds (w - 78, 5, 22, 20); muteB.setBounds (w - 53, 5, 22, 20); soloB.setBounds (w - 28, 5, 22, 20);
            volR = Rectangle<int> (w - 86, 28, kn, kn); panR = Rectangle<int> (w - 86 + kn + 8, 28, kn, kn); vol.setBounds (volR); pan.setBounds (panR); return;
        }
        auto r = getLocalBounds().reduced (8, 3); auto top = r.removeFromTop (20); soloB.setBounds (top.removeFromRight (22)); top.removeFromRight (2); muteB.setBounds (top.removeFromRight (22)); top.removeFromRight (2); armB.setBounds (top.removeFromRight (22)); top.removeFromRight (3); name.setBounds (top);
        auto k = r.removeFromTop (12); kindL.setBounds (k); r.removeFromTop (1); const int h = jmax (12, r.getHeight() / 2); volR = r.removeFromTop (h); panR = r; vol.setBounds (volR.withTrimmedLeft (26)); pan.setBounds (panR.withTrimmedLeft (26));
    }
    bool selected = false;
private:
    Multitrack& m; int i, kind = 0; bool analogLook = false; Rectangle<int> volR, panR; TextButton armB, muteB, soloB; Label name, kindL; Slider vol, pan;
};

// ---- os czasu: linijka, klipy z fala, kursor, zaznaczenie
class Timeline : public Component
{
public:
    explicit Timeline (Multitrack& mm) : m (mm) { setWantsKeyboardFocus (false); }
    static constexpr int kRuler = 22;
    double pps = 60.0; int64 viewStart = 0; int rowH = 74; int selT = -1, selC = -1; int64 selA = -1, selB = -1; std::function<void()> onSelect;
    double spp() const { return m.rate() / pps; }
    int64 sampleAt (int x) const { return jmax ((int64) 0, viewStart + (int64) std::llround (x * spp())); }
    int xOf (int64 s) const { return (int) std::llround ((double) (s - viewStart) / spp()); }
    int64 totalLen() const { return jmax ((int64) (m.rate() * 30.0), m.project()->length() + (int64) (m.rate() * 20.0)); }
    bool hasRegion() const { return selA >= 0 && selB >= 0 && std::abs (selB - selA) > 64; }
    int64 regA() const { return jmin (selA, selB); } int64 regB() const { return jmax (selA, selB); }
    void paint (Graphics& g) override
    {
        auto p = m.project(); g.fillAll (cBg); const int W = getWidth(); const double sr = m.rate(), s = spp();
        const bool an = analog(); if (an) { brushed (g, Rectangle<float> (0, 0, (float) W, (float) kRuler), Colour (0xffb9c1ce), Colour (0xff7a8392), 5); } else { g.setColour (cPanel); g.fillRect (0, 0, W, kRuler); } g.setColour (an ? Colour (0xff10141c) : cLine); g.drawHorizontalLine (kRuler - 1, 0.0f, (float) W);
        double step = 1.0; for (double c : { 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 30.0, 60.0, 120.0, 300.0 }) { step = c; if (c * pps >= 70.0) break; }
        g.setFont (Font (FontOptions (10.5f))); for (double t = std::floor ((double) viewStart / sr / step) * step; ; t += step) { const int x = xOf ((int64) (t * sr)); if (x > W) break; if (x < -80) continue;
            g.setColour (an ? Colour (0x3326314a) : cLine); g.drawVerticalLine (x, (float) (kRuler - 8), (float) getHeight()); if (an) { g.setColour (Colour (0xff0d1424)); g.drawVerticalLine (x, (float) (kRuler - 8), (float) kRuler - 1); } g.setColour (an ? Colour (0xff0d1424) : cDim); g.drawText (timeText ((int64) (t * sr), sr), x + 3, 2, 60, 14, Justification::left, false); }
        for (size_t ti = 0; ti < p->tracks.size(); ++ti)
        {
            const int y0 = kRuler + (int) ti * rowH; auto& t = p->tracks[ti]; if (an) { g.setGradientFill (ColourGradient (Colour (0xff0d1428), 0, (float) y0, Colour (0xff070b18), 0, (float) (y0 + rowH), false)); g.fillRect (0, y0, W, rowH - 1); g.setColour (Colour (0x0affffff)); for (int yy = y0 + 3; yy < y0 + rowH - 1; yy += 4) g.drawHorizontalLine (yy, 0.0f, (float) W); } else { g.setColour (ti % 2 ? Colour (0xff0a1022) : Colour (0xff0c132a)); g.fillRect (0, y0, W, rowH - 1); }
            if ((int) ti == selT && selC < 0) { g.setColour (Colour (0x181f4fb0)); g.fillRect (0, y0, W, rowH - 1); }
            for (size_t ci = 0; ci < t.clips.size(); ++ci)
            {
                auto c = t.clips[ci]; if (c.a == nullptr) continue; if (moving && (int) ti == selT && (int) ci == selC) c.start = jmax ((int64) 0, c.start + moveDelta);
                const int x0 = xOf (c.start), x1 = xOf (c.end()); if (x1 < 0 || x0 > W) continue; const bool sel = (int) ti == selT && (int) ci == selC; const Rectangle<int> cr (x0, y0 + 2, jmax (2, x1 - x0), rowH - 5);
                if (an) { g.setGradientFill (ColourGradient (kindColour (t.kind).darker (0.55f), 0, (float) cr.getY(), Colour (0xff050914), 0, (float) cr.getBottom(), false)); g.fillRoundedRectangle (cr.toFloat(), 3.0f); g.setColour (Colour (0xffe9e2cc)); g.fillRect (cr.withHeight (13).reduced (1, 0)); g.setColour (Colour (0x55000000)); g.drawHorizontalLine (cr.getY() + 13, (float) cr.getX(), (float) cr.getRight()); }
                else { g.setColour (kindColour (t.kind).withAlpha (0.28f)); g.fillRoundedRectangle (cr.toFloat(), 3.0f); g.setColour (kindColour (t.kind).withAlpha (0.95f)); g.fillRect (cr.withHeight (13).withTrimmedBottom (0).reduced (1, 0)); }
                g.setColour (an ? Colour (0xff0b1430) : Colours::white.withAlpha (0.9f)); g.setFont (Font (FontOptions (9.5f, Font::bold))); g.drawText (t.name, cr.withHeight (13).reduced (4, 0), Justification::centredLeft, true);
                const float mid = (float) cr.getY() + 13.0f + (cr.getHeight() - 13) * 0.5f, hh = (cr.getHeight() - 15) * 0.5f; g.setColour (an ? Colour (0xffbfe0ff) : Colour (0xffcfe3ff));
                const int xa = jmax (cr.getX(), 0), xb = jmin (cr.getRight(), W);
                for (int x = xa; x < xb; ++x)
                {
                    const int sa = c.off + (int) ((double) (x - x0) * s), sb = c.off + (int) ((double) (x + 1 - x0) * s) + 1; if (sa >= c.off + c.len) break;
                    float pk = c.a->peakIn (sa, jmin (sb, c.off + c.len)) * c.gain; const int k = (int) ((double) (x - x0) * s);
                    if (c.fadeIn > 0 && k < c.fadeIn) pk *= (float) k / (float) c.fadeIn; if (c.fadeOut > 0 && k > c.len - c.fadeOut) pk *= (float) (c.len - k) / (float) c.fadeOut;
                    const float h = jmin (hh, pk * hh); g.drawVerticalLine (x, mid - h, mid + h + 0.5f);
                }
                g.setColour (sel ? Colour (0xff9fd6ff) : kindColour (t.kind)); g.drawRoundedRectangle (cr.toFloat(), 3.0f, sel ? 2.0f : 1.0f);
                if (sel && hasRegion()) { const int a = xOf (regA()), b = xOf (regB()); g.setColour (Colour (0x553d8bff)); g.fillRect (jmax (a, cr.getX()), cr.getY() + 13, jmin (b, cr.getRight()) - jmax (a, cr.getX()), cr.getHeight() - 13); g.setColour (cHi); g.drawVerticalLine (a, (float) cr.getY(), (float) cr.getBottom()); g.drawVerticalLine (b, (float) cr.getY(), (float) cr.getBottom()); }
            }
        }
        if (m.loop.load()) { const int a = xOf (m.loopStart.load()), b = xOf (m.loopEnd.load()); g.setColour (Colour (0x2230a0ff)); g.fillRect (a, 0, b - a, kRuler); }
        const int px = xOf (m.pos.load()); if (px >= 0 && px < W) { if (an) { g.setColour (Colour (0x337fd0ff)); g.fillRect (px - 2, 0, 5, getHeight()); } g.setColour (m.recording.load() ? Colour (0xffbfe6ff) : Colour (0xffffffff)); g.drawVerticalLine (px, 0.0f, (float) getHeight()); g.fillRect (px - 4, 0, 9, 4); }
        if (p->tracks.empty()) { g.setColour (cDim); g.drawText (T ("Dodaj ścieżkę przyciskiem „+ Ścieżka”"), getLocalBounds(), Justification::centred); }
    }
    void mouseDown (const MouseEvent& e) override
    {
        auto p = m.project(); const int64 at = sampleAt (e.x); drag = 0; moving = false; moveDelta = 0;
        if (e.y < kRuler) { drag = 1; m.setPos (at); return; }
        const int ti = (e.y - kRuler) / rowH; if (ti < 0 || ti >= (int) p->tracks.size()) return; selT = ti; selC = -1; selA = selB = -1; const int yIn = (e.y - kRuler) % rowH;
        auto& cs = p->tracks[(size_t) ti].clips; for (int ci = (int) cs.size() - 1; ci >= 0; --ci) if (at >= cs[(size_t) ci].start && at < cs[(size_t) ci].end()) { selC = ci; break; }
        if (selC >= 0) { if (yIn < 15) { drag = 2; moveGrab = at; } else { drag = 3; selA = selB = at; } }
        m.setPos (at); if (onSelect) onSelect(); repaint();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        const int64 at = sampleAt (e.x); auto p = m.project();
        if (drag == 1) m.setPos (at);
        else if (drag == 2) { moving = true; moveDelta = at - moveGrab; repaint(); }
        else if (drag == 3 && selT >= 0 && selT < (int) p->tracks.size() && selC >= 0 && selC < (int) p->tracks[(size_t) selT].clips.size()) { auto& c = p->tracks[(size_t) selT].clips[(size_t) selC]; selB = jlimit (c.start, c.end(), at); if (onSelect) onSelect(); repaint(); }
    }
    void mouseUp (const MouseEvent&) override
    {
        if (drag == 2 && moving) { auto p = m.project(); if (selT >= 0 && selT < (int) p->tracks.size() && selC >= 0 && selC < (int) p->tracks[(size_t) selT].clips.size()) m.moveClip (selT, selC, p->tracks[(size_t) selT].clips[(size_t) selC].start + moveDelta); }
        drag = 0; moving = false; moveDelta = 0; if (! hasRegion()) selA = selB = -1; if (onSelect) onSelect(); repaint();
    }
    void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override
    {
        if (e.mods.isCtrlDown() || e.mods.isCommandDown()) { const int64 at = sampleAt (e.x); pps = jlimit (4.0, 1500.0, pps * (w.deltaY > 0 ? 1.25 : 0.8)); viewStart = jmax ((int64) 0, at - (int64) (e.x * spp())); if (onZoom) onZoom(); }
        else { viewStart = jmax ((int64) 0, viewStart - (int64) ((w.deltaX != 0 ? w.deltaX : w.deltaY) * 600.0 * spp())); if (onZoom) onZoom(); }
        repaint();
    }
    std::function<void()> onZoom;
private:
    Multitrack& m; int drag = 0; bool moving = false; int64 moveDelta = 0, moveGrab = 0;
};

// ---- panel magnetofonu
class MultiPanel : public Component, private Timer, private ScrollBar::Listener
{
public:
    MultiPanel (Multitrack& mm, LookAndFeel* lf) : m (mm), tl (mm), sb (false)
    {
        extLaf = lf; lastSkin = eltlang::skin(); applyLook ();
        auto btn = [this] (TextButton& b, const String& txt, const String& tip, uint32 col = 0xff17306e) { b.setButtonText (txt); b.setTooltip (tip); b.setColour (TextButton::buttonColourId, Colour (col)); b.setColour (TextButton::textColourOffId, cText); b.setColour (TextButton::buttonOnColourId, Colour (0xff2a7fff)); addAndMakeVisible (b); };
        btn (undoB, T ("Cofnij"), T ("Cofnij ostatnią zmianę (Ctrl+Z)")); btn (redoB, T ("Ponów"), T ("Ponów cofniętą zmianę (Ctrl+Y)"));
        btn (homeB, String::fromUTF8 ("|\xe2\x97\x80"), T ("Na początek")); btn (playB, String::fromUTF8 ("\xe2\x96\xb6"), T ("Odtwarzaj / zatrzymaj (spacja)"), 0xff1d4796); btn (recB, String::fromUTF8 ("\xe2\x97\x8f"), T ("Nagrywaj na uzbrojonych ścieżkach (R)"), 0xff1d4796);
        btn (metroB, T ("Metronom"), T ("Metronom (klik) przy nagrywaniu")); metroB.setClickingTogglesState (true); btn (loopB, T ("Pętla"), T ("Zapętl zaznaczony fragment (albo pierwsze 8 sekund)")); loopB.setClickingTogglesState (true);
        btn (addB, T ("+ Ścieżka") + String::fromUTF8 (" \xe2\x96\xbe"), T ("Dodaj ścieżkę (najwyżej 8)")); btn (fileB, T ("Plik") + String::fromUTF8 (" \xe2\x96\xbe"), T ("Projekt, wczytanie dźwięku, eksport miksu"));
        btn (trimB, T ("Przytnij"), T ("Zostaw tylko zaznaczony fragment klipu (zaznacz go myszą w klipie)")); btn (cutB, T ("Wytnij"), T ("Wytnij zaznaczony fragment (zostaje cisza)")); btn (splitB, T ("Podziel"), T ("Podziel klip w miejscu kursora"));
        btn (delB, T ("Usuń klip"), T ("Usuń zaznaczony klip (Delete)")); btn (normB, T ("Normalizuj"), T ("Podgłośnij klip tak, by najgłośniejszy szczyt miał −1 dB"));
        for (auto* s : { &bpmS, &zoomS, &gainS, &fiS, &foS }) { s->setSliderStyle (Slider::LinearHorizontal); s->setColour (Slider::trackColourId, cAcc); s->setColour (Slider::thumbColourId, cHi); s->setColour (Slider::textBoxTextColourId, cText); s->setColour (Slider::textBoxOutlineColourId, cLine); addAndMakeVisible (*s); }
        bpmS.setRange (40.0, 240.0, 1.0); bpmS.setValue (m.project()->bpm, dontSendNotification); bpmS.setTextBoxStyle (Slider::TextBoxLeft, false, 40, 20); bpmS.setTooltip (T ("Tempo metronomu (uderzeń na minutę)"));
        zoomS.setRange (4.0, 400.0, 1.0); zoomS.setSkewFactorFromMidPoint (60.0); zoomS.setValue (60.0, dontSendNotification); zoomS.setTextBoxStyle (Slider::NoTextBox, false, 0, 0); zoomS.setTooltip (T ("Powiększenie osi czasu (Ctrl + kółko myszy)"));
        gainS.setRange (-30.0, 24.0, 0.1); gainS.setTextValueSuffix (" dB"); gainS.setTextBoxStyle (Slider::TextBoxLeft, false, 64, 20); gainS.setTooltip (T ("Głośność zaznaczonego klipu (ściszanie / podgłaśnianie)")); gainS.setDoubleClickReturnValue (true, 0.0);
        for (auto* s : { &fiS, &foS }) { s->setRange (0.0, 3000.0, 10.0); s->setTextValueSuffix (" ms"); s->setTextBoxStyle (Slider::TextBoxLeft, false, 64, 20); s->setDoubleClickReturnValue (true, 0.0); }
        fiS.setTooltip (T ("Narastanie na początku klipu")); foS.setTooltip (T ("Wyciszanie na końcu klipu"));
        for (auto* l : { &gainL, &fiL, &foL, &zoomL }) { l->setColour (Label::textColourId, cDim); l->setFont (Font (FontOptions (11.0f, Font::bold))); addAndMakeVisible (*l); }
        gainL.setText (T ("Głośność klipu"), dontSendNotification); fiL.setText (T ("Wejście dźwięku"), dontSendNotification); foL.setText (T ("Wyciszanie"), dontSendNotification); zoomL.setText (T ("Zoom"), dontSendNotification);
        timeL.setColour (Label::textColourId, analog() ? Colour (0xff7fe3ff) : cHi); timeL.setFont (Font (FontOptions (analog() ? 26.0f : 22.0f, Font::bold))); timeL.setJustificationType (Justification::centred); addAndMakeVisible (timeL);
        hint.setColour (Label::textColourId, cDim); hint.setFont (Font (FontOptions (11.5f))); hint.setMinimumHorizontalScale (0.7f); addAndMakeVisible (hint); projL.setColour (Label::textColourId, cText); projL.setFont (Font (FontOptions (12.0f, Font::bold))); addAndMakeVisible (projL);
        addAndMakeVisible (tl); addAndMakeVisible (sb); sb.addListener (this); sb.setAutoHide (false);
        tl.onSelect = [this] { refreshEdit(); }; tl.onZoom = [this] { syncScroll(); zoomS.setValue (tl.pps, dontSendNotification); };
        undoB.onClick = [this] { m.doUndo(); tl.selC = -1; tl.selA = tl.selB = -1; refreshEdit(); }; redoB.onClick = [this] { m.doRedo(); tl.selC = -1; tl.selA = tl.selB = -1; refreshEdit(); };
        homeB.onClick = [this] { m.rewind(); tl.viewStart = 0; syncScroll(); };
        playB.onClick = [this] { if (m.playing.load()) m.stop(); else m.play(); };
        recB.onClick = [this] { if (m.isRecording()) m.stop(); else if (! m.startRecording()) say (T ("Najpierw uzbrój ścieżkę przyciskiem R (po lewej), potem nagrywaj.")); };
        metroB.onClick = [this] { m.metronome = metroB.getToggleState(); };
        loopB.onClick = [this] { if (loopB.getToggleState()) { if (tl.hasRegion()) { m.loopStart = tl.regA(); m.loopEnd = tl.regB(); } else { m.loopStart = 0; m.loopEnd = (int64) (m.rate() * 8.0); } m.loop = true; } else m.loop = false; };
        bpmS.onValueChange = [this] { m.clickBpm = (float) bpmS.getValue(); m.editNoUndo ([v = bpmS.getValue()] (Project& p) { p.bpm = v; }); };
        zoomS.onValueChange = [this] { tl.pps = zoomS.getValue(); syncScroll(); tl.repaint(); };
        trimB.onClick = [this] { if (! needRegion()) return; m.trimTo (tl.selT, tl.selC, tl.regA(), tl.regB()); tl.selA = tl.selB = -1; tl.selC = -1; refreshEdit(); };
        cutB.onClick = [this] { if (! needRegion()) return; m.cutOut (tl.selT, tl.selC, tl.regA(), tl.regB()); tl.selA = tl.selB = -1; tl.selC = -1; refreshEdit(); };
        splitB.onClick = [this] { splitNow(); }; delB.onClick = [this] { deleteNow(); };
        normB.onClick = [this] { if (! needClip()) return; m.normalizeClip (tl.selT, tl.selC); refreshEdit(); };
        gainS.onDragStart = [this] { m.edit ([] (Project&) {}); }; fiS.onDragStart = foS.onDragStart = gainS.onDragStart;
        gainS.onValueChange = [this] { if (updating || ! clipOk()) return; const int t = tl.selT, c = tl.selC; const float g = (float) Decibels::decibelsToGain (gainS.getValue()); m.editNoUndo ([=] (Project& p) { p.tracks[(size_t) t].clips[(size_t) c].gain = g; }); tl.repaint(); };
        auto fades = [this] { if (updating || ! clipOk()) return; const int t = tl.selT, c = tl.selC; const int a = (int) (fiS.getValue() * 0.001 * m.rate()), b = (int) (foS.getValue() * 0.001 * m.rate());
                              m.editNoUndo ([=] (Project& p) { auto& cl = p.tracks[(size_t) t].clips[(size_t) c]; cl.fadeIn = jlimit (0, cl.len, a); cl.fadeOut = jlimit (0, cl.len, b); }); tl.repaint(); };
        fiS.onValueChange = fades; foS.onValueChange = fades;
        addB.onClick = [this] { SafePointer<MultiPanel> safe (this); PopupMenu pm; for (int k = 0; k < eltmulti::kNumKinds; ++k) pm.addItem (k + 1, T (eltmulti::kKindNames[k])); pm.showMenuAsync (PopupMenu::Options().withTargetComponent (&addB), [safe] (int r) { if (safe != nullptr && r > 0 && ! safe->m.addTrack (r - 1)) safe->say (T ("Jest już maksymalna liczba ścieżek (8).")); }); };
        fileB.onClick = [this] { fileMenu(); };
        setWantsKeyboardFocus (true); setSize (1020, analog() ? 800 : 660); rebuildHeaders(); refreshEdit(); startTimerHz (30);
    }
    ~MultiPanel() override { stopTimer(); setLookAndFeel (nullptr); }
    static float dbToNeedle (float lin) { const float db = 20.0f * std::log10 (jmax (lin, 1.0e-4f)); return jlimit (0.0f, 1.0f, (db + 30.0f) / 33.0f); }
    void paint (Graphics& g) override
    {
        if (analog()) { paintAnalog (g); return; }
        g.fillAll (cBg); g.setColour (cPanel); g.fillRect (0, 0, getWidth(), 48); g.fillRect (0, getHeight() - 56, getWidth(), 56); g.setColour (cLine); g.drawHorizontalLine (47, 0.0f, (float) getWidth()); g.drawHorizontalLine (getHeight() - 56, 0.0f, (float) getWidth());
        const float lv = jlimit (0.0f, 1.0f, m.recLevelMilli.load() * 0.001f); g.setColour (Colour (0xff050c20)); g.fillRect (levelR); g.setColour (lv > 0.95f ? Colour (0xffffffff) : cAcc); g.fillRect (levelR.withWidth ((int) (levelR.getWidth() * lv)));
        g.setColour (cLine); g.drawRect (levelR);
    }
    void resized() override
    {
        auto r = getLocalBounds(); if (analog()) layoutDeck (r.removeFromTop (134)); auto top = analog() ? Rectangle<int>() : r.removeFromTop (48).reduced (8, 7); auto place = [&] (Component& c, int w) { c.setBounds (top.removeFromLeft (w)); top.removeFromLeft (4); };
        if (! analog()) {
        place (fileB, 62); place (addB, 96); place (undoB, 58); place (redoB, 58); top.removeFromLeft (10); place (homeB, 38); place (playB, 44); place (recB, 44); place (metroB, 82); place (loopB, 58);
        zoomS.setBounds (top.removeFromRight (100)); zoomL.setBounds (top.removeFromRight (44)); place (timeL, 112); levelR = top.removeFromLeft (60).withSizeKeepingCentre (60, 8); top.removeFromLeft (10); place (bpmS, 120); projL.setBounds (top); }
        auto bot = r.removeFromBottom (56).reduced (8, 6); auto row1 = bot.removeFromTop (22); bot.removeFromTop (2); auto row2 = bot;
        auto p2 = [&] (Rectangle<int>& row, Component& c, int w) { c.setBounds (row.removeFromLeft (w)); row.removeFromLeft (4); };
        p2 (row1, trimB, 74); p2 (row1, cutB, 62); p2 (row1, splitB, 68); p2 (row1, delB, 82); p2 (row1, normB, 92); row1.removeFromLeft (8); p2 (row1, gainL, 96); p2 (row1, gainS, 200); p2 (row1, fiL, 70); p2 (row1, fiS, 150); p2 (row1, foL, 76); foS.setBounds (row1.removeFromLeft (150));
        hint.setBounds (row2);
        const int hw = 200; headerX = 0; auto sbr = r.removeFromBottom (14); sb.setBounds (sbr.withTrimmedLeft (hw)); area = r; tl.setBounds (r.withTrimmedLeft (hw)); layoutHeaders (hw); syncScroll();
    }
    bool keyPressed (const KeyPress& k) override
    {
        if (k == KeyPress::spaceKey) { playB.triggerClick(); return true; } if (k == KeyPress::deleteKey || k == KeyPress::backspaceKey) { deleteNow(); return true; }
        if (k == KeyPress ('z', ModifierKeys::ctrlModifier, 0)) { undoB.triggerClick(); return true; } if (k == KeyPress ('y', ModifierKeys::ctrlModifier, 0)) { redoB.triggerClick(); return true; }
        if (k == KeyPress ('r', 0, 0)) { recB.triggerClick(); return true; } return false;
    }
    void mouseDown (const MouseEvent&) override { grabKeyboardFocus(); }
    // tryb pokazowy (reklama, testy): reczne ustawienie szpul, wskaznikow i zaznaczenia
    void setDemo (float phase, float vi, float vo) { demo = true; reelPhase = phase; vuIn = vi; vuOut = vo; timerCallback(); }
    void demoSelect (int t, int c, int64 a, int64 b) { tl.selT = t; tl.selC = c; tl.selA = a; tl.selB = b; refreshEdit(); }
    bool saveIfDirty() { String e; return ! m.dirty.load() || m.saveProject (e); }
    // przed wymiana projektu na inny: gdy obecnego nie da sie zapisac (np. pelny dysk), zostaje otwarty, zeby nagranie nie przepadlo
    bool leaveProject()
    {
        if (saveIfDirty()) return true;
        eltlang::alertBox (MessageBoxIconType::WarningIcon, T ("Magnetofon (dodatek)"), T ("Nie udało się zapisać obecnego projektu, więc zostaje otwarty, żeby nagranie nie przepadło. Sprawdź wolne miejsce na dysku i spróbuj jeszcze raz.")); return false;
    }
private:
    void applyLook() { setLookAndFeel (analog() ? static_cast<LookAndFeel*> (&alaf) : extLaf); }
    void layoutDeck (Rectangle<int> d)
    {
        const int W = d.getWidth(); auto mid = Rectangle<int> (262, 10, W - 262 - 336, 118);
        auto row = [&] (int y, int h) { return Rectangle<int> (mid.getX(), y, mid.getWidth(), h); };
        auto A = row (12, 40); auto put = [&] (Rectangle<int>& rr, Component& c, int w) { c.setBounds (rr.removeFromLeft (w)); rr.removeFromLeft (5); };
        timeBox = A.removeFromLeft (130); timeL.setBounds (timeBox.reduced (4, 2)); A.removeFromLeft (6); put (A, fileB, 56); put (A, addB, 92); put (A, undoB, 56); put (A, redoB, 56);
        auto B = row (58, 40); put (B, homeB, 56); put (B, playB, 76); put (B, recB, 76); put (B, metroB, 96); put (B, loopB, 66);
        auto C = row (104, 22); put (C, bpmS, 130); C.removeFromLeft (4); projL.setBounds (C.removeFromLeft (118)); zoomL.setBounds (C.removeFromLeft (38)); zoomS.setBounds (C.removeFromLeft (84));
        vuInR = Rectangle<int> (W - 326, 14, 150, 104); vuOutR = Rectangle<int> (W - 166, 14, 150, 104); levelR = {};
    }
    void paintAnalog (Graphics& g)
    {
        const int W = getWidth(), H = getHeight(); g.fillAll (Colour (0xff060912)); auto deck = Rectangle<float> (0, 0, (float) W, 134);
        brushed (g, deck, Colour (0xff4a515e), Colour (0xff222730), 1); g.setColour (Colour (0xff0a0e18)); g.drawHorizontalLine (133, 0.0f, (float) W); g.setColour (Colour (0x55ffffff)); g.drawHorizontalLine (0, 0.0f, (float) W);
        for (auto pt : { Point<float> (8, 8), Point<float> (W - 8.0f, 8), Point<float> (8, 126), Point<float> (W - 8.0f, 126) }) screw (g, pt.x, pt.y, pt.x + pt.y);
        auto pr = m.project(); const double len = jmax ((double) pr->length(), (double) m.pos.load(), m.rate() * 10.0); const float prog = jlimit (0.0f, 1.0f, (float) ((double) m.pos.load() / len));
        const float pl = 40.0f - 24.0f * prog, prr = 16.0f + 24.0f * prog, cy = 58.0f, c1 = 62.0f, c2 = 190.0f;
        g.setColour (Colour (0xff05080f)); g.fillRoundedRectangle (14, 8, 236, 118, 8.0f); g.setColour (Colour (0xff2c3445)); g.drawRoundedRectangle (14, 8, 236, 118, 8.0f, 1.2f);
        { Path tp; tp.startNewSubPath (c1, cy + pl); tp.lineTo (c1 + 28, 112.0f); tp.lineTo (c2 - 28, 112.0f); tp.lineTo (c2, cy + prr); g.setColour (Colour (0xff1b2442)); g.strokePath (tp, PathStrokeType (3.0f)); g.setColour (Colour (0x558fb3ff)); g.strokePath (tp, PathStrokeType (0.8f)); }
        drawReel (g, c1, cy, 46.0f, pl, reelPhase); drawReel (g, c2, cy, 46.0f, prr, reelPhase);
        for (float rx : { c1 + 28.0f, c2 - 28.0f }) { g.setGradientFill (ColourGradient (Colour (0xffdfe5f0), rx - 4, 108, Colour (0xff59616f), rx + 4, 116, false)); g.fillEllipse (rx - 4, 108, 8, 8); g.setColour (Colour (0xff0c101a)); g.drawEllipse (rx - 4, 108, 8, 8, 0.8f); }
        g.setGradientFill (ColourGradient (Colour (0xffc7cfdc), 0, 106, Colour (0xff4b5260), 0, 120, false)); g.fillRoundedRectangle (c1 + 40, 106.0f, c2 - c1 - 80, 11.0f, 2.0f); g.setColour (Colour (0xff10141c)); g.drawRoundedRectangle (c1 + 40, 106.0f, c2 - c1 - 80, 11.0f, 2.0f, 0.8f);
        g.setColour (m.recording.load() ? Colour (0xff7fd0ff) : Colour (0xff1c3f9a)); g.fillEllipse ((c1 + c2) * 0.5f - 3, 108.0f, 6, 6);
        g.setColour (Colour (0xff040810)); g.fillRoundedRectangle (timeBox.toFloat(), 5.0f); g.setColour (Colour (0xff59616f)); g.drawRoundedRectangle (timeBox.toFloat().expanded (1.0f), 6.0f, 2.0f); g.setColour (Colour (0x1affffff)); g.fillRoundedRectangle (timeBox.toFloat().reduced (3.0f).withHeight (timeBox.getHeight() * 0.4f), 3.0f);
        drawVu (g, vuInR.toFloat(), vuIn, "IN"); drawVu (g, vuOutR.toFloat(), vuOut, "OUT");
        wood (g, Rectangle<float> (0, (float) H - 26.0f, (float) W, 26.0f)); g.setColour (Colour (0xff0a0e18)); g.drawHorizontalLine (H - 56, 0.0f, (float) W);
        brushed (g, Rectangle<float> (0, (float) H - 56.0f, (float) W, 30.0f), Colour (0xff434a57), Colour (0xff23282f), 9);
    }
private:
    void say (const String& s) { hint.setText (s, dontSendNotification); hintTicks = 150; }
    bool clipOk() const { auto p = m.project(); return tl.selT >= 0 && tl.selT < (int) p->tracks.size() && tl.selC >= 0 && tl.selC < (int) p->tracks[(size_t) tl.selT].clips.size(); }
    bool needClip() { if (clipOk()) return true; say (T ("Najpierw kliknij klip, który chcesz zmienić.")); return false; }
    bool needRegion() { if (! needClip()) return false; if (tl.hasRegion()) return true; say (T ("Zaznacz myszą fragment w klipie (przeciągnij po fali), potem kliknij.")); return false; }
    void splitNow() { auto p = m.project(); int t = tl.selT, c = tl.selC; const int64 at = m.pos.load();
        if (t < 0 || t >= (int) p->tracks.size()) { say (T ("Najpierw kliknij klip, który chcesz podzielić.")); return; }
        if (c < 0 || c >= (int) p->tracks[(size_t) t].clips.size() || at <= p->tracks[(size_t) t].clips[(size_t) c].start || at >= p->tracks[(size_t) t].clips[(size_t) c].end()) { c = -1; auto& cs = p->tracks[(size_t) t].clips; for (int i = 0; i < (int) cs.size(); ++i) if (at > cs[(size_t) i].start && at < cs[(size_t) i].end()) c = i; }
        if (c < 0) { say (T ("Ustaw kursor (kliknij w klipie) w miejscu podziału.")); return; } m.splitAt (t, c, at); tl.selC = -1; tl.selA = tl.selB = -1; refreshEdit(); }
    void deleteNow() { if (! needClip()) return; m.deleteClip (tl.selT, tl.selC); tl.selC = -1; tl.selA = tl.selB = -1; refreshEdit(); }
    void refreshEdit()
    {
        updating = true; const bool ok = clipOk(); for (auto* c : std::initializer_list<Component*> { &trimB, &cutB, &splitB, &delB, &normB, &gainS, &fiS, &foS }) c->setEnabled (ok || c == &splitB);
        if (ok) { auto p = m.project(); auto& c = p->tracks[(size_t) tl.selT].clips[(size_t) tl.selC]; gainS.setValue (Decibels::gainToDecibels (c.gain, -30.0f), dontSendNotification); fiS.setValue (1000.0 * c.fadeIn / m.rate(), dontSendNotification); foS.setValue (1000.0 * c.fadeOut / m.rate(), dontSendNotification);
            hint.setText (String (c.a != nullptr ? timeText (c.len, m.rate()) : String()) + (tl.hasRegion() ? "   " + T ("zaznaczono") + " " + timeText (tl.regB() - tl.regA(), m.rate()) : String()), dontSendNotification); }
        else hint.setText (T ("Kliknij klip, by go zaznaczyć. Przeciągnij po fali, by zaznaczyć fragment; za pasek z nazwą – by przesunąć klip."), dontSendNotification);
        updating = false; for (size_t i = 0; i < headers.size(); ++i) headers[i]->selected = (int) i == tl.selT; repaint();
    }
    void fileMenu()
    {
        SafePointer<MultiPanel> safe (this); PopupMenu pm; pm.addItem (1, T ("Nowy projekt…")); PopupMenu op; auto names = Multitrack::projectNames(); for (int i = 0; i < names.size(); ++i) op.addItem (100 + i, names[i], true, names[i] == m.currentName()); if (names.isEmpty()) op.addItem (99, T ("(brak zapisanych projektów)"), false);
        pm.addSubMenu (T ("Otwórz projekt"), op); pm.addItem (2, T ("Zapisz")); pm.addItem (3, T ("Zapisz jako…")); pm.addSeparator(); pm.addItem (4, T ("Wczytaj plik dźwiękowy na ścieżkę…")); pm.addItem (5, T ("Eksportuj miks do pliku WAV…")); pm.addItem (6, T ("Eksportuj miks do WAV (znormalizowany)…")); pm.addSeparator(); pm.addItem (7, T ("Otwórz folder projektów"));
        pm.showMenuAsync (PopupMenu::Options().withTargetComponent (&fileB), [safe, names] (int r)
        {
            if (safe == nullptr || r <= 0) return; auto& s = *safe; String e;
            if (r == 1) s.askName (T ("Nowy projekt"), "", [safe] (String n) { if (safe != nullptr && safe->leaveProject()) { safe->m.newProject (n); safe->tl.selT = safe->tl.selC = -1; safe->rebuildHeaders(); } });
            else if (r == 2) { if (! s.m.saveProject (e)) s.say (T (e.toRawUTF8())); else s.say (T ("Zapisano projekt.")); }
            else if (r == 3) s.askName (T ("Zapisz jako"), s.m.currentName(), [safe] (String n) { if (safe != nullptr) { safe->m.renameProject (n); String e2; if (! safe->m.saveProject (e2)) safe->say (T (e2.toRawUTF8())); else safe->say (T ("Zapisano projekt.")); } });
            else if (r == 4) s.pickAudio();
            else if (r == 5 || r == 6) s.exportMix (r == 6);
            else if (r == 7) Multitrack::root().revealToUser();
            else if (r >= 100 && r - 100 < names.size()) { if (! s.leaveProject()) return; if (! s.m.loadProject (names[r - 100], e)) s.say (T (e.toRawUTF8())); s.tl.selT = s.tl.selC = -1; s.rebuildHeaders(); }
        });
    }
    void askName (const String& title, const String& def, std::function<void (String)> done)
    {
        auto* aw = new AlertWindow (title, T ("Nazwa projektu:"), MessageBoxIconType::NoIcon); aw->addTextEditor ("n", def); aw->addButton (T ("OK"), 1, KeyPress (KeyPress::returnKey)); aw->addButton (T ("Anuluj"), 0, KeyPress (KeyPress::escapeKey));
        aw->enterModalState (true, ModalCallbackFunction::create ([aw, done] (int r) { if (r == 1) { const String n = aw->getTextEditorContents ("n").trim(); if (n.isNotEmpty()) done (n); } }), true);
    }
    void pickAudio()
    {
        SafePointer<MultiPanel> safe (this); chooser = std::make_unique<FileChooser> (T ("Wczytaj plik dźwiękowy"), File::getSpecialLocation (File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.wma");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe] (const FileChooser& fc)
        { if (safe == nullptr) return; auto f = fc.getResult(); if (! f.existsAsFile()) return; String e; const int t = safe->tl.selT; if (! safe->m.importFile (t, f, safe->m.pos.load(), e)) safe->say (e.isEmpty() ? T ("Nie udało się wczytać pliku.") : T (e.toRawUTF8())); else { safe->say (T ("Wczytano plik dźwiękowy.")); safe->rebuildHeaders(); } });
    }
    void exportMix (bool norm)
    {
        SafePointer<MultiPanel> safe (this); chooser = std::make_unique<FileChooser> (T ("Eksportuj miks"), File::getSpecialLocation (File::userMusicDirectory).getChildFile (Multitrack::cleanName (m.currentName()) + ".wav"), "*.wav");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [safe, norm] (const FileChooser& fc)
        { if (safe == nullptr) return; auto f = fc.getResult(); if (f == File()) return; if (! f.hasFileExtension ("wav")) f = f.withFileExtension ("wav"); String e; if (! safe->m.exportMix (f, norm, e)) safe->say (T (e.toRawUTF8())); else safe->say (T ("Zapisano miks:") + " " + f.getFileName() + (safe->m.mixClipped ? " - " + T ("za głośno, szczyty obcięte. Wybierz eksport znormalizowany.") : String())); });
    }
    void rebuildHeaders()
    {
        headers.clear(); auto p = m.project(); for (size_t i = 0; i < p->tracks.size(); ++i) { headers.push_back (std::make_unique<Header> (m, (int) i, p->tracks[i], analog())); addAndMakeVisible (*headers.back()); }
        tl.rowH = headers.empty() ? 74 : jlimit (analog() ? 68 : 62, 110, (area.getHeight() - Timeline::kRuler) / (int) headers.size()); layoutHeaders (200); lastCount = (int) p->tracks.size(); refreshEdit(); tl.repaint();
        projL.setText (m.currentName() + (m.dirty.load() ? " *" : ""), dontSendNotification);
    }
    void layoutHeaders (int hw)
    {
        if (! headers.empty()) tl.rowH = jlimit (analog() ? 68 : 62, 110, (area.getHeight() - Timeline::kRuler) / (int) headers.size());
        for (size_t i = 0; i < headers.size(); ++i) headers[i]->setBounds (area.getX(), area.getY() + Timeline::kRuler + (int) i * tl.rowH, hw - 2, tl.rowH - 1);
    }
    void syncScroll() { const double total = (double) tl.totalLen() / tl.spp(); sb.setRangeLimits (0.0, jmax (total, (double) tl.getWidth())); sb.setCurrentRange ((double) tl.viewStart / tl.spp(), (double) tl.getWidth(), dontSendNotification); }
    void scrollBarMoved (ScrollBar*, double start) override { tl.viewStart = (int64) (start * tl.spp()); tl.repaint(); }
    void timerCallback() override
    {
        if (lastSkin != eltlang::skin()) { lastSkin = eltlang::skin(); applyLook(); timeL.setFont (Font (FontOptions (analog() ? 26.0f : 22.0f, Font::bold))); timeL.setColour (Label::textColourId, analog() ? Colour (0xff7fe3ff) : cHi); rebuildHeaders(); resized(); repaint(); }
        if (! demo) { const bool act = m.playing.load() || m.recording.load(); if (act) reelPhase += 0.32f; const float ti = dbToNeedle (m.recLevelMilli.load() * 0.001f), to = act ? dbToNeedle (m.outLevelMilli.load() * 0.001f) : 0.0f; vuIn += (ti - vuIn) * 0.35f; vuOut += (to - vuOut) * 0.35f; if (analog()) repaint (0, 0, getWidth(), 134); }
        auto p = m.project(); if (lastCount != (int) p->tracks.size()) { if (tl.selT >= (int) p->tracks.size()) tl.selT = tl.selC = -1; rebuildHeaders(); }
        const int v = m.version.load(); if (v != lastVer) { lastVer = v; for (size_t i = 0; i < headers.size() && i < p->tracks.size(); ++i) headers[i]->refresh (p->tracks[i]); if (tl.selC >= 0 && ! clipOk()) { tl.selC = -1; tl.selA = tl.selB = -1; } if (! m.recording.load()) refreshEdit(); syncScroll(); tl.repaint(); projL.setText (m.currentName() + (m.dirty.load() ? " *" : ""), dontSendNotification); }
        const bool pl = m.playing.load(), rc = m.recording.load(); playB.setButtonText (pl ? String::fromUTF8 ("\xe2\x96\xa0") : String::fromUTF8 ("\xe2\x96\xb6")); recB.setColour (TextButton::buttonColourId, Colour (rc ? 0xff3d8bff : 0xff1d4796)); playB.setColour (TextButton::buttonColourId, Colour (pl ? 0xff3d8bff : 0xff1d4796));
        if (m.hitLimit.load() && ! m.isRecording()) { m.hitLimit = false; say (T ("Nagranie doszło do najdłuższej możliwej długości i zostało zakończone. Jest na ścieżce.")); }
        undoB.setEnabled (m.canUndo()); redoB.setEnabled (m.canRedo()); timeL.setText (timeText (m.pos.load(), m.rate()), dontSendNotification);
        if (pl || rc) { const int px = tl.xOf (m.pos.load()); if (px > tl.getWidth() - 20 || px < 0) { tl.viewStart = jmax ((int64) 0, m.pos.load() - (int64) (40 * tl.spp())); syncScroll(); } tl.repaint(); }
        if (hintTicks > 0 && --hintTicks == 0) refreshEdit(); repaint (levelR.expanded (2));
    }
    bool demo = false; AnalogLAF alaf; LookAndFeel* extLaf = nullptr; int lastSkin = 0; float reelPhase = 0.0f, vuIn = 0.0f, vuOut = 0.0f; Rectangle<int> timeBox, vuInR, vuOutR; Multitrack& m; Timeline tl; ScrollBar sb; std::vector<std::unique_ptr<Header>> headers; Rectangle<int> area, levelR; int headerX = 0, lastCount = -1, lastVer = -1, hintTicks = 0; bool updating = false;
    TextButton undoB, redoB, homeB, playB, recB, metroB, loopB, addB, fileB, trimB, cutB, splitB, delB, normB; Slider bpmS, zoomS, gainS, fiS, foS; Label timeL, hint, projL, gainL, fiL, foL, zoomL; std::unique_ptr<FileChooser> chooser;
};

class MultiWindow : public DocumentWindow
{
public:
    MultiWindow (Multitrack& mm, LookAndFeel* lf)
        : DocumentWindow (String ("NAPIERDALATOR") + String::fromUTF8 (" \xe2\x80\x93 ") + T ("Magnetofon (dodatek)"), cBg, DocumentWindow::closeButton | DocumentWindow::minimiseButton), m (mm)
    {
        setUsingNativeTitleBar (true); panel = std::make_unique<MultiPanel> (mm, lf); setContentNonOwned (panel.get(), true); setResizable (true, false); setResizeLimits (900, 580, 2000, 1100); setSize (panel->getWidth(), panel->getHeight());
    }
    ~MultiWindow() override { panel->saveIfDirty(); clearContentComponent(); }
    void closeButtonPressed() override { panel->saveIfDirty(); setVisible (false); }
    std::unique_ptr<MultiPanel> panel; Multitrack& m;
};
} // namespace eltmultiui
