// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// ELTRONUS - skorka analogowa 3.0: obrazki z wlasnego renderu 3D (wzmacniacz, glosnik, galka, mikrofony, obudowy kostek) i to, co rysuje na nich program.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include "EltronusGfx3.h"
namespace elt3
{
using namespace juce;
// Wszystkie obrazki trzymane w pamieci raz (dopoki otwarte jest ktores okno), rozpakowywane dopiero przy pierwszym uzyciu.
class Assets
{
public:
    enum Id { bg, spk, knob, foot, ledOn, ledOff, body0, body1, body2, body3, mic0, mic1, mic2, mic3, mic4, kCount };
    const Image& get (int id)
    {
        auto& i = im[id]; if (i.isValid()) return i;
        #define ELT_A(n) i = join (eltgfx::n, eltgfx::n##Size, eltgfx::n##M, eltgfx::n##MSize); break
        switch (id)
        {
            case bg: i = ImageFileFormat::loadFrom (eltgfx::bg3, (size_t) eltgfx::bg3Size); break;
            case spk: ELT_A (spk3); case knob: ELT_A (knob3); case foot: ELT_A (foot3); case ledOn: ELT_A (ledOn3); case ledOff: ELT_A (ledOff3);
            case body0: ELT_A (kostka0_); case body1: ELT_A (kostka1_); case body2: ELT_A (kostka2_); case body3: ELT_A (kostka3_);
            case mic0: ELT_A (mic0_); case mic1: ELT_A (mic1_); case mic2: ELT_A (mic2_); case mic3: ELT_A (mic3_); default: ELT_A (mic4_);
        }
        #undef ELT_A
        return i;
    }
    // Obudowa kostki zabarwiona na jej kolor (jasna obudowa razy kolor); dim = kostka wylaczona
    const Image& tinted (juce::uint32 argb, bool dim)
    {
        auto& t = tint[argb ^ (dim ? 0x01000000u : 0u)]; if (t.isValid()) return t; t = get (body0).createCopy(); const Colour c (argb); const float k = dim ? 0.62f : 1.18f, f[3] = { c.getFloatRed() * k, c.getFloatGreen() * k, c.getFloatBlue() * k };
        Image::BitmapData d (t, Image::BitmapData::readWrite);
        for (int y = 0; y < d.height; ++y) for (int x = 0; x < d.width; ++x)
        {
            auto* p = reinterpret_cast<PixelARGB*> (d.getPixelPointer (x, y)); const float a = (float) p->getAlpha(), v = 0.0039216f * (float) p->getGreen(), hi = v > 0.80f ? (v - 0.80f) * 1.5f * 255.0f * (dim ? 0.4f : 1.0f) : 0.0f;       // odblask lakieru zostaje bialy
            auto q = [a, hi] (float n) { return (uint8) jlimit (0.0f, a, n + hi); }; p->setARGB (p->getAlpha(), q (f[0] * (float) p->getRed()), q (f[1] * (float) p->getGreen()), q (f[2] * (float) p->getBlue()));
        }
        return t;
    }
private:
    static Image join (const void* jpg, int nj, const void* png, int np)                        // kolor (JPG) + przezroczystosc (PNG w odcieniach szarosci)
    {
        const auto c = ImageFileFormat::loadFrom (jpg, (size_t) nj), m = ImageFileFormat::loadFrom (png, (size_t) np); if (! c.isValid() || ! m.isValid()) return {};
        Image o (Image::ARGB, c.getWidth(), c.getHeight(), true, SoftwareImageType()); Image::BitmapData dc (c, Image::BitmapData::readOnly), dm (m, Image::BitmapData::readOnly), d (o, Image::BitmapData::writeOnly);
        for (int y = 0; y < d.height; ++y) for (int x = 0; x < d.width; ++x) d.setPixelColour (x, y, dc.getPixelColour (x, y).withAlpha (dm.getPixelColour (x, y).getRed()));
        return o;
    }
    Image im[kCount]; std::map<juce::uint32, Image> tint;
};
struct Use { SharedResourcePointer<Assets> a; const Image& operator() (int id) { return a->get (id); } };
inline const Colour kGlow (0xff3d8bff);
inline void glow (Graphics& g, float cx, float cy, float r, float k, Colour c = kGlow)
{ if (k <= 0.0f) return; ColourGradient gr (c.withAlpha (jmin (1.0f, 0.75f * k)), cx, cy, c.withAlpha (0.0f), cx + r, cy, true); gr.addColour (0.35, c.withAlpha (jmin (1.0f, 0.28f * k))); g.setGradientFill (gr); g.fillEllipse (cx - r, cy - r, 2.0f * r, 2.0f * r); }
inline void sprite (Graphics& g, const Image& i, float cx, float cy, float size, float alpha = 1.0f)
{ g.setImageResamplingQuality (Graphics::highResamplingQuality); g.setOpacity (alpha); g.drawImage (i, { cx - size * 0.5f, cy - size * 0.5f, size, size }); g.setOpacity (1.0f); }
// Galka: czarny kolnierz z karbami i szczotkowane aluminium z renderu; podzialka swieci na niebiesko do miejsca, gdzie stoi wskaznik.
inline void drawKnob (Graphics& g, float x, float y, float w, float h, float pos, float a0, float a1)
{
    Use u; const float mg = jmin (14.0f, 0.27f * jmin (w, h)), q = mg / 14.0f, d = jmin (w, h) - mg, cx = x + w * 0.5f, cy = y + h * 0.5f, r = d * 0.5f, a = a0 + pos * (a1 - a0);
    for (int k = 0; k <= 10; ++k)
    {
        const float t = a0 + (a1 - a0) * (float) k / 10.0f, s = std::sin (t), c = -std::cos (t); const bool big = k % 5 == 0, on = (float) k <= pos * 10.0f + 0.001f; const float e = r + (big ? 6.5f : 4.8f) * q;
        if (on) { g.setColour (kGlow.withAlpha (0.28f)); g.drawLine (cx + s * (r + 1.0f), cy + c * (r + 1.0f), cx + s * (e + 0.6f), cy + c * (e + 0.6f), (big ? 4.6f : 3.8f) * q); }
        g.setColour (on ? Colour (0xffa9ceff) : Colour (0xffc6ccd8).withAlpha (big ? 0.55f : 0.34f)); g.drawLine (cx + s * (r + 1.0f), cy + c * (r + 1.0f), cx + s * e, cy + c * e, (big ? 1.7f : 1.2f) * q);
    }
    sprite (g, u (Assets::knob), cx, cy, d / 0.82f);
    const float s = std::sin (a), c = -std::cos (a), lw = jmax (1.8f, r * 0.085f), i0 = r * 0.16f, i1 = r * 0.93f;            // wskaznik: frezowany rowek z biala farba
    g.setColour (Colours::black.withAlpha (0.55f)); g.drawLine (cx + s * i0 + 0.6f, cy + c * i0 + 0.8f, cx + s * i1 + 0.6f, cy + c * i1 + 0.8f, lw + 1.6f);
    g.setColour (Colour (0xfff6f9ff)); g.drawLine (cx + s * i0, cy + c * i0, cx + s * i1, cy + c * i1, lw);
}
inline void drawFoot (Graphics& g, float cx, float cy, float size) { Use u; sprite (g, u (Assets::foot), cx, cy, size * 1.29f); }
inline void drawLed (Graphics& g, float cx, float cy, float size, float k)                       // k: 0 zgaszona, 1 pelna
{ Use u; glow (g, cx, cy, size * 1.7f, k); sprite (g, u (Assets::ledOff), cx, cy, size * 1.33f); if (k > 0.0f) sprite (g, u (Assets::ledOn), cx, cy, size * 1.33f, jmin (1.0f, k)); }
inline void drawBody (Graphics& g, const Image& i, juce::Rectangle<float> r, bool dim) { g.setOpacity (1.0f); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (i, r.expanded (6.0f * r.getWidth() / 128.0f, 6.0f * r.getHeight() / 240.0f)); if (dim) { g.setColour (Colours::black.withAlpha (0.38f)); g.fillRoundedRectangle (r, 10.0f); } }
// Przyciski i listy w skorce analogowej: wypukly klawisz z odblaskiem, wlaczony albo niebieski swieci dookola
inline void drawButton (Graphics& g, juce::Rectangle<float> r, Colour c, bool over, bool down)
{
    r = r.reduced (1.5f); const float cr = 5.0f; const bool blue = c.getFloatBlue() > c.getFloatRed() * 1.7f && c.getFloatBlue() > 0.25f; if (over) c = c.brighter (0.14f); if (down) c = c.darker (0.3f);
    if (blue) for (int k = 3; k > 0; --k) { g.setColour (kGlow.withAlpha (0.085f)); g.fillRoundedRectangle (r.expanded ((float) k * 0.8f), cr + (float) k * 0.8f); }
    g.setColour (Colours::black.withAlpha (0.65f)); g.fillRoundedRectangle (r.translated (0.0f, 1.2f), cr);
    ColourGradient gr (c.brighter (down ? 0.0f : 0.38f), 0, r.getY(), c.darker (0.55f), 0, r.getBottom(), false); gr.addColour (0.48, c.brighter (0.08f)); gr.addColour (0.52, c.darker (0.12f)); g.setGradientFill (gr); g.fillRoundedRectangle (r, cr);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.34f), 0, r.getY(), Colours::white.withAlpha (0.03f), 0, r.getBottom(), false)); g.drawRoundedRectangle (r.reduced (0.6f), cr - 0.6f, 1.0f);
    g.setColour (Colours::black.withAlpha (0.8f)); g.drawRoundedRectangle (r.expanded (0.3f), cr, 0.8f);
}
inline void drawWell (Graphics& g, juce::Rectangle<float> r)                                     // wglebione okienko listy
{
    r = r.reduced (0.5f); g.setGradientFill (ColourGradient (Colour (0xff05070c), 0, r.getY(), Colour (0xff141a28), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 4.0f);
    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.9f), 0, r.getY(), Colour (0x607f9cd0), 0, r.getBottom(), false)); g.drawRoundedRectangle (r, 4.0f, 1.2f);
    g.setColour (Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (r.reduced (1.5f).withHeight (3.0f), 2.0f);
}

//==============================================================================
// Mikrofony przed paczka. Os pozioma: 0-10 = od srodka do brzegu membrany (strona z osobnego bitu), os pionowa: im dalej od membrany, tym nizej i wiekszy (blizej patrzacego).
struct MicPlace { float x = 0, y = 0, scale = 1; };
inline MicPlace micPlace (float cx, float cy, float r, float pos, float dist, bool left, bool centre) { return { centre ? cx : cx + (left ? -1.0f : 1.0f) * r * 0.86f * pos * 0.1f, cy + dist * 0.1f * r * 0.62f, 0.86f + 0.034f * dist }; }
inline void drawMic (Graphics& g, MicPlace p, float r, int type, float floorY, bool second, bool hot)
{
    Use u; const Image& im = u (Assets::mic0 + jlimit (0, 4, type)); const float hgt = r * 1.95f * p.scale, wid = hgt * (float) im.getWidth() / (float) im.getHeight(), headY = 0.131f * hgt; const float tilt = second ? -0.30f : 0.0f;
    const auto tr = AffineTransform::rotation (tilt).translated (p.x, p.y); Graphics::ScopedSaveState ss (g);
    float tx = 0.0f, ty = 0.70f * hgt; tr.transformPoint (tx, ty);
    if (floorY > ty) { const float w = 4.6f * p.scale; ColourGradient gr (Colour (0xff050608), tx - w * 0.5f, 0, Colour (0xff050608), tx + w * 0.5f, 0, false); gr.addColour (0.35, Colour (0xff8b93a6)); gr.addColour (0.6, Colour (0xff23262f)); g.setColour (Colours::black.withAlpha (0.35f)); g.fillRect (tx - w * 0.5f + 6.0f, ty, w, floorY - ty); g.setGradientFill (gr); g.fillRect (tx - w * 0.5f, ty, w, floorY - ty); }      // statyw
    g.setImageResamplingQuality (Graphics::highResamplingQuality); const float depth = 3.0f + 9.0f * (p.scale - 0.86f) / 0.34f;
    auto at = [&] (float ox, float oy) { return AffineTransform::scale (wid / (float) im.getWidth(), hgt / (float) im.getHeight()).translated (-wid * 0.5f, -headY).followedBy (tr).translated (ox, oy); };
    g.setColour (Colours::black.withAlpha (0.34f)); g.drawImageTransformed (im, at (depth, depth * 0.9f), true); g.setColour (Colours::black.withAlpha (0.22f)); g.drawImageTransformed (im, at (depth + 2.5f, depth * 0.9f + 2.0f), true);         // cien na membranie: dalszy mikrofon = cien odsuniety
    if (hot) glow (g, p.x, p.y, r * 0.42f, 0.9f);
    g.setOpacity (1.0f); g.drawImageTransformed (im, at (0, 0));
}
} // namespace elt3
