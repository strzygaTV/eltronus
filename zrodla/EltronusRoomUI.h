// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// 2.1.0: okno modulu ROOM - obraz pomieszczenia (EltronusRoomView.h), pomiar odpowiedzi, moduly z suwakami. Silnik: EltronusRoom.h.
#pragma once
#include "EltronusRoom.h"
#include "EltronusRoomView.h"
#include "EltronusSkin.h"

namespace eltroomui
{
using namespace juce; using eltroom::Room; using eltroom::kSpecs; namespace rv = eltroomview;
static const Colour cBg (0xff070a13), cPan (0xff0e1526), cPan2 (0xff0a0f1c), cLine (0xff22396e), cText (0xffe6edff), cDim (0xff8ea3cf), cAcc (0xff3d8bff), cHi (0xff8fd2ff);
static inline String T (const char* s) { return eltlang::tr (s); }
static inline Font fnt (float h, bool b = true) { return Font (FontOptions (h, b ? Font::bold : Font::plain)); }

// ---- wyglad: suwaki jak w stole mikserskim, listwa swiecaca z boku
struct RoomLAF : eltskin::KnobLAF
{
    RoomLAF()
    {
        setColour (Slider::textBoxTextColourId, cHi); setColour (Slider::textBoxBackgroundColourId, Colour (0xff04070f)); setColour (Slider::textBoxOutlineColourId, Colour (0xff1b2c55)); setColour (Slider::textBoxHighlightColourId, cAcc.withAlpha (0.5f));
        setColour (ComboBox::backgroundColourId, Colour (0xff0a1120)); setColour (ComboBox::outlineColourId, cLine); setColour (ComboBox::textColourId, cText); setColour (ComboBox::arrowColourId, cAcc); setColour (PopupMenu::backgroundColourId, Colour (0xff0b1222));
        setColour (TextButton::buttonColourId, Colour (0xff101b36)); setColour (TextButton::buttonOnColourId, Colour (0xff1c58c8)); setColour (TextButton::textColourOffId, cDim); setColour (TextButton::textColourOnId, Colours::white); setColour (ComboBox::focusedOutlineColourId, cAcc);
    }
    Font getComboBoxFont (ComboBox& b) override { return fnt (jmin (13.0f, (float) b.getHeight() * 0.6f), false); }
    Font getTextButtonFont (TextButton&, int h) override { return fnt (jmin (12.5f, (float) h * 0.55f)); }
    Label* createSliderTextBox (Slider& s) override { auto* l = KnobLAF::createSliderTextBox (s); l->setFont (fnt (11.0f)); l->setMinimumHorizontalScale (0.7f); l->setBorderSize ({ 0, 1, 0, 1 }); return l; }
    void drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (0.5f); const bool on = b.getToggleState(); Colour a = on ? Colour (0xff3b82f2) : Colour (0xff1a2747), c = on ? Colour (0xff123a92) : Colour (0xff0c1427); if (over) a = a.brighter (0.15f); if (down) std::swap (a, c);
        g.setGradientFill (ColourGradient (a, 0, r.getY(), c, 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 4.0f); g.setColour (on ? cHi.withAlpha (0.8f) : cLine); g.drawRoundedRectangle (r, 4.0f, 1.0f); g.setColour (Colours::white.withAlpha (0.10f)); g.drawLine (r.getX() + 4, r.getY() + 1.5f, r.getRight() - 4, r.getY() + 1.5f);
    }
    int getSliderThumbRadius (Slider&) override { return 14; }
    void drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider& s) override
    {
        const float cx = (float) x + (float) w * 0.5f, t = (float) y, b = (float) (y + h); const bool act = s.isMouseOverOrDragging(), en = s.isEnabled();
        for (int k = 0; k <= 20; ++k) { const float yy = t + (b - t) * (float) k / 20.0f; const bool big = k % 5 == 0; g.setColour (cDim.withAlpha (big ? 0.65f : 0.28f)); g.fillRect (cx + 9.0f, yy - 0.5f, big ? 8.0f : 5.0f, 1.0f); }                          // podzialka
        g.setColour (Colour (0xff020409)); g.fillRoundedRectangle (cx - 3.0f, t - 5.0f, 6.0f, b - t + 10.0f, 3.0f); g.setColour (Colour (0xff2a3c69)); g.drawRoundedRectangle (cx - 3.0f, t - 5.0f, 6.0f, b - t + 10.0f, 3.0f, 1.0f);                       // szczelina
        const bool bip = (bool) s.getProperties().getWithDefault ("srodek", false); const float z = bip ? 0.5f * (t + b) : b + 3.0f; const float ya = jmin (pos, z), yb = jmax (pos, z);
        if (en && yb - ya > 1.0f) { g.setColour (cAcc.withAlpha (0.20f)); g.fillRoundedRectangle (cx - 6.5f, ya, 13.0f, yb - ya, 6.0f); g.setGradientFill (ColourGradient (cHi, 0, ya, Colour (0xff1b5be0), 0, yb, false)); g.fillRoundedRectangle (cx - 1.8f, ya, 3.6f, yb - ya, 1.8f); }
        const Rectangle<float> cap (cx - 13.0f, pos - 14.0f, 26.0f, 28.0f); for (int k = 3; k >= 1; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillRoundedRectangle (cap.expanded ((float) k * 0.8f).translated (0, 1.5f + (float) k), 5.0f); }    // cien
        ColourGradient cg (Colour (act ? 0xff7d8aa8 : 0xff66718c), 0, cap.getY(), Colour (0xff161c2b), 0, cap.getBottom(), false); cg.addColour (0.10, Colour (0xff48536d)); cg.addColour (0.40, Colour (0xff222b40)); cg.addColour (0.52, Colour (0xff0b101c)); cg.addColour (0.62, Colour (0xff3b4763)); g.setGradientFill (cg); g.fillRoundedRectangle (cap, 4.0f);
        for (float q : { 5.0f, 8.0f, 20.0f, 23.0f }) { g.setColour (Colours::black.withAlpha (0.45f)); g.fillRect (cap.getX() + 4, cap.getY() + q, 18.0f, 1.0f); g.setColour (Colours::white.withAlpha (0.10f)); g.fillRect (cap.getX() + 4, cap.getY() + q + 1, 18.0f, 1.0f); }
        g.setColour (Colour (0xff04060b)); g.drawRoundedRectangle (cap, 4.0f, 1.0f); g.setColour (Colours::white.withAlpha (0.22f)); g.drawLine (cap.getX() + 4, cap.getY() + 1.3f, cap.getRight() - 4, cap.getY() + 1.3f);
        if (en) { g.setColour (cAcc.withAlpha (act ? 0.55f : 0.30f)); g.fillRoundedRectangle (cap.getX() + 1, pos - 3.0f, 24.0f, 6.0f, 3.0f); } g.setColour (en ? (act ? Colours::white : cHi) : cDim.withAlpha (0.4f)); g.fillRect (cap.getX() + 3, pos - 1.0f, 20.0f, 2.0f);
    }
};

// ---- watek liczacy obraz i pomiar odpowiedzi pomieszczenia
struct Curve { std::vector<float> db; float secs = 1.0f; bool ok = false; };
class Worker : private Thread
{
public:
    Worker() : Thread ("Eltronus ROOM obraz") { startThread (Thread::Priority::low); }
    ~Worker() override { signalThreadShouldExit(); ev.signal(); stopThread (4000); }
    void ask (const float* p, int spk, const rv::View& v, int w, int h, float sc, bool img, bool crv)
    { { const ScopedLock l (cs); std::memcpy (job.p, p, sizeof (job.p)); job.spk = spk; job.v = v; job.w = w; job.h = h; job.sc = sc; wantImg = wantImg || img; wantCrv = wantCrv || crv; if (img) ++serial; if (crv) ++cSerial; } ev.signal(); }
    bool take (Image& i, Curve& c) { const ScopedLock l (cs); bool r = false; if (outImg.isValid()) { i = outImg; outImg = {}; r = true; } if (outCrv.ok) { c = outCrv; outCrv.ok = false; r = true; } return r; }
    bool idle() { const ScopedLock l (cs); return ! wantImg && ! wantCrv && ! working; }
    static Curve measure (const float* p, const std::function<bool()>& stop)      // prawdziwy silnik pobudzony jednym impulsem
    {
        Curve c; const double fs = 24000.0; nr::RoomDSP d; d.levelComp = true; float q[nr::pCount]; std::memcpy (q, p, sizeof (q)); q[nr::pMix] = 1.0f; q[nr::pMod] = 0.0f; nr::Info in; nr::roomInfo (q, in); c.secs = jlimit (0.12f, 6.0f, 0.75f * jmax (in.rt[0], in.rt[1]) + q[nr::pPre] * 0.001f + 0.02f);
        d.prepare (fs); d.setParams (q); float l[256], r[256]; for (int k = 0; k < 16; ++k) { zeromem (l, sizeof (l)); zeromem (r, sizeof (r)); d.process (l, r, 256); }
        const int nb = 220; const double tot = c.secs * fs; std::vector<double> e ((size_t) nb, 0.0); const int n = (int) tot; for (int o = 0; o < n; o += 256) { if (stop && stop()) return {}; zeromem (l, sizeof (l)); zeromem (r, sizeof (r)); if (o == 0) l[0] = r[0] = 1.0f; d.process (l, r, 256); for (int i = 0; i < 256 && o + i < n; ++i) e[(size_t) jmin (nb - 1, (int) ((o + i) * nb / tot))] += (double) l[i] * l[i] + (double) r[i] * r[i]; }
        double mx = 1e-20; for (double v : e) mx = jmax (mx, v); for (double v : e) c.db.push_back ((float) jmax (-60.0, 10.0 * std::log10 (v / mx + 1e-12))); c.ok = true; return c;
    }
private:
    struct Job { float p[nr::pCount] {}; int spk = 4; rv::View v; int w = 100, h = 100; float sc = 1; } job;
    void run() override
    {
        while (! threadShouldExit())
        {
            ev.wait (500); if (threadShouldExit()) return;
            for (;;)
            {
                Job j; bool im, cv; int my, myC; { const ScopedLock l (cs); im = wantImg; cv = wantCrv; wantImg = wantCrv = false; j = job; my = serial; myC = cSerial; working = im || cv; } if (! im && ! cv) break;
                std::function<bool()> stop = [this, my] { return threadShouldExit() || serial.load() != my; }; bool cut = false;
                if (im && (int) (j.p[nr::pType] + 0.5f) == 0)
                {
                    const auto sc = rv::makeScene (j.p, j.spk); const auto cam = rv::makeCamera (sc, j.v, (float) j.w, (float) j.h); const bool in = j.v.mode == rv::mInside;
                    const float scs[3] = { 0.42f, 1.0f, j.sc }; const int sp[3] = { 1, 1, 4 };
                    for (int k = 0; k < 3 && ! cut; ++k)
                    {
                        Image i; auto st = stop; if (k == 0) st = [this] { return threadShouldExit(); };      // szybki szkic zawsze dochodzi do konca (podglad w trakcie przeciagania)
                        if (rv::render (i, sc, cam, in, j.w, j.h, scs[k], sp[k], st)) { const ScopedLock l (cs); outImg = i; } cut = stop();
                        if (k == 0 && cv && ! cut) { auto c = measure (j.p, [this, myC] { return threadShouldExit() || cSerial.load() != myC; }); cv = false; const ScopedLock l (cs); if (c.ok) outCrv = std::move (c); }
                    }
                }
                if (cv) { auto c = measure (j.p, [this, myC] { return threadShouldExit() || cSerial.load() != myC; }); const ScopedLock l (cs); if (c.ok) outCrv = std::move (c); }
                { const ScopedLock l (cs); working = false; }
                if (threadShouldExit()) return;
            }
        }
    }
    CriticalSection cs; WaitableEvent ev; bool wantImg = false, wantCrv = false, working = false; std::atomic<int> serial { 0 }, cSerial { 0 }; Image outImg; Curve outCrv;
};

// ---- obraz pomieszczenia: przeciaganie paczki i mikrofonow, obracanie, kolko = przyblizenie
class RoomStage : public Component, public SettableTooltipClient
{
public:
    RoomStage (Room& r, std::function<int()> sp) : room (r), speakers (std::move (sp)) { setOpaque (true); }
    Worker worker; Curve curve; rv::View view; float phase = 0, glow = 0; bool gotCurve = false;

    void update (bool force = false)                                               // wola okno, 30 razy na sekunde
    {
        float p[nr::pCount]; room.now (p); const int sp = speakers ? speakers() : 4; const bool img = force || sp != lastSpk || ! same (p, last, true) || std::memcmp (&view, &lastV, sizeof (view)) != 0, crv = force || ! same (p, last, false);
        if (img || crv) { std::memcpy (last, p, sizeof (p)); lastSpk = sp; lastV = view; worker.ask (p, sp, view, getWidth(), getHeight(), jlimit (1.0f, 1.5f, scaleNow), img, crv); }
        Image i; Curve c; if (worker.take (i, c)) { if (i.isValid()) pic = i; if (c.ok) { curve = c; gotCurve = true; } }
        const float lv = room.isOn() ? jlimit (0.0f, 1.0f, room.level.exchange (0.0f) * 1.6f) : 0.0f; glow = lv > glow ? lv : glow + (lv - glow) * 0.12f; phase += 0.010f; if (phase >= 1.0f) phase -= 1.0f; repaint();
    }
    void paint (Graphics& g) override
    {
        scaleNow = g.getInternalContext().getPhysicalPixelScaleFactor(); float p[nr::pCount]; room.now (p); const int ty = (int) (p[nr::pType] + 0.5f); const auto b = getLocalBounds().toFloat();
        if (ty == 1) paintPlate (g, b, p); else if (ty == 2) paintSpring (g, b, p);
        else { g.fillAll (Colour (0xff04060c)); if (pic.isValid()) { g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (pic, b); } overlay (g, p); }
        if (! room.isOn()) { g.setColour (Colour (0x8c04060c)); g.fillRect (b); const auto r = b.withSizeKeepingCentre (330, 54); g.setColour (Colour (0xe00b1430)); g.fillRoundedRectangle (r, 8.0f); g.setColour (cAcc); g.drawRoundedRectangle (r, 8.0f, 1.5f); g.setColour (Colours::white); g.setFont (fnt (16.0f)); g.drawText (T ("ROOM wyłączony – kliknij, żeby włączyć"), r, Justification::centred); }
        g.setColour (cLine); g.drawRect (b, 1.0f);
    }
    void mouseMove (const MouseEvent& e) override { const int h = pick (e.position); if (h != hover) { hover = h; setMouseCursor (h > 0 ? MouseCursor::DraggingHandCursor : MouseCursor::NormalCursor); } }
    void mouseExit (const MouseEvent&) override { hover = 0; }
    void mouseDown (const MouseEvent& e) override { if (! room.isOn()) { room.setOn (true); grab = -1; return; } grab = pick (e.position); v0 = view; off = {}; if (grab > 0) { float x, y; if (floorAt (e.position, x, y)) { const auto s = scene(); const auto c = grab == 1 ? srcMid (s) : micMid (s); off = { c.x - x, c.y - y }; } } }
    void mouseUp (const MouseEvent&) override { grab = 0; }
    void mouseDrag (const MouseEvent& e) override
    {
        if (grab < 0 || (int) (room01 (nr::pType) + 0.5f) != 0) return; const auto d = e.getOffsetFromDragStart().toFloat();
        if (grab == 0)
        {
            if (view.mode == rv::m3D) { view.az = v0.az + d.x * 0.008f; view.el = jlimit (0.12f, 1.45f, v0.el + d.y * 0.006f); } else if (view.mode == rv::mInside) { view.yaw = v0.yaw - d.x * 0.0035f; view.pitch = jlimit (-1.0f, 1.0f, v0.pitch + d.y * 0.003f); }
            return;
        }
        float x, y; if (! floorAt (e.position, x, y)) return; x += off.x; y += off.y; const float W = room01 (nr::pW), L = room01 (nr::pL);
        if (grab == 1) { room.set (nr::pSrcX, x / W); room.set (nr::pSrcY, y / L); return; }
        // mikrofony: odleglosc i kat wzgledem kierunku kolumna -> srodek pokoju
        const float sx = jlimit (0.03f, 0.97f, room01 (nr::pSrcX)) * W, sy = jlimit (0.03f, 0.97f, room01 (nr::pSrcY)) * L; x = jlimit (0.25f, jmax (0.3f, W - 0.25f), x); y = jlimit (0.25f, jmax (0.3f, L - 0.25f), y);
        float cx = W * 0.5f - sx, cy = L * 0.5f - sy; if (std::sqrt (cx * cx + cy * cy) < 0.2f) { cx = 0; cy = 1; } const float dist = std::sqrt ((x - sx) * (x - sx) + (y - sy) * (y - sy)); if (dist < 0.2f) return;
        float a = radiansToDegrees (std::atan2 (y - sy, x - sx) - std::atan2 (cy, cx)); while (a > 180.0f) a -= 360.0f; while (a < -180.0f) a += 360.0f; room.set (nr::pMicD, dist); room.set (nr::pMicA, std::abs (a) < 2.0f ? 0.0f : a);
    }
    void mouseDoubleClick (const MouseEvent&) override { const int m = view.mode; view = {}; view.mode = m; }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { view.zoom = jlimit (0.7f, 3.2f, view.zoom * std::exp (w.deltaY * 0.6f)); }
private:
    float room01 (int i) const { float p[nr::pCount]; room.now (p); return p[i]; }
    static bool same (const float* a, const float* b, bool geoOnly)
    {
        using namespace nr; for (int i : { (int) pType, (int) pW, (int) pL, (int) pH, (int) pFloor, (int) pCeil, (int) pWall, (int) pSrcX, (int) pSrcY, (int) pMicD, (int) pMicSp, (int) pSrcW, (int) pMicA }) if (std::abs (a[i] - b[i]) > 1e-6f) return false;
        if (! geoOnly) for (int i : { (int) pPre, (int) pDecay, (int) pEr, (int) pTail, (int) pDamp, (int) pLow, (int) pHigh, (int) pGate, (int) pHold, (int) pRel, (int) pWidth }) if (std::abs (a[i] - b[i]) > 1e-6f) return false; return true;
    }
    rv::Scene scene() const { float p[nr::pCount]; room.now (p); return rv::makeScene (p, speakers ? speakers() : 4); }
    rv::Camera camera (const rv::Scene& s) const { return rv::makeCamera (s, view, (float) getWidth(), (float) getHeight()); }
    static Point<float> srcMid (const rv::Scene& s) { return { 0.5f * (s.g.sx[0] + s.g.sx[1]), 0.5f * (s.g.sy[0] + s.g.sy[1]) }; }
    static Point<float> micMid (const rv::Scene& s) { return { 0.5f * (s.mic[0].x + s.mic[1].x), 0.5f * (s.mic[0].y + s.mic[1].y) }; }
    bool floorAt (Point<float> m, float& x, float& y) const { const auto s = scene(); const auto c = camera (s); const auto d = c.ray (m.x, m.y); if (d.z > -1.0e-3f) return false; const float t = -c.pos.z / d.z; x = c.pos.x + d.x * t; y = c.pos.y + d.y * t; return true; }
    int pick (Point<float> m) const                                                // 1 = kolumna, 2 = mikrofony
    {
        if ((int) (room01 (nr::pType) + 0.5f) != 0) return 0; const auto s = scene(); const auto c = camera (s); float bx = 1e9f; int r = 0;
        for (int i = 0; i < 2; ++i) for (float k : { 0.0f, 0.5f, 1.0f }) { float x, y; if (c.project ({ s.mic[i].x, s.mic[i].y, s.mic[i].z * k }, x, y)) { const float d = m.getDistanceFrom ({ x, y }); if (d < 15.0f && d < bx) { bx = d; r = 2; } } }
        if (r == 0) for (int i = 0; i < s.nCab; ++i) { Rectangle<float> q; bool any = false; for (int k = 0; k < 8; ++k) { const auto v = s.cab[i] + s.side * ((k & 1 ? 0.5f : -0.5f) * s.cw) + s.face * ((k & 2 ? 0.5f : -0.5f) * s.cd) + rv::V { 0, 0, k & 4 ? s.ch + s.hh : 0 }; float x, y; if (c.project (v, x, y)) { const Rectangle<float> o (x - 0.5f, y - 0.5f, 1, 1); q = any ? q.getUnion (o) : o; any = true; } } if (any && q.expanded (4).contains (m)) r = 1; }
        return r;
    }
    static void glowLine (Graphics& g, Point<float> a, Point<float> b, float al, float w) { g.setColour (cAcc.withAlpha (al * 0.22f)); g.drawLine ({ a, b }, w * 4.0f); g.setColour (cHi.withAlpha (al)); g.drawLine ({ a, b }, w); }
    void tag (Graphics& g, Point<float> at, const String& t, bool hot, float dx, float dy)
    {
        g.setFont (fnt (11.0f)); const float w = (float) GlyphArrangement::getStringWidthInt (g.getCurrentFont(), t) + 14.0f; Rectangle<float> r (at.x + dx - (dx < 0 ? w : 0), at.y + dy - 9.0f, w, 18.0f); r = r.constrainedWithin (getLocalBounds().toFloat().reduced (6));
        g.setColour ((hot ? cHi : cDim).withAlpha (0.8f)); g.drawLine ({ at, { dx < 0 ? r.getRight() : r.getX(), r.getCentreY() } }, 1.0f); g.fillEllipse (at.x - 2, at.y - 2, 4, 4); g.setColour (Colour (0xd00a1226)); g.fillRoundedRectangle (r, 4.0f); g.setColour (hot ? cHi : cLine.brighter (0.4f)); g.drawRoundedRectangle (r, 4.0f, 1.0f); g.setColour (hot ? Colours::white : cText); g.drawText (t, r, Justification::centred);
    }
    void overlay (Graphics& g, const float* p)
    {
        const auto s = rv::makeScene (p, speakers ? speakers() : 4); const auto c = camera (s); auto P = [&c] (rv::V v, Point<float>& o) { return c.project (v, o.x, o.y); }; Graphics::ScopedSaveState ss (g); g.reduceClipRegion (getLocalBounds());
        // pierwsze odbicia: droga dzwieku kolumna -> powierzchnia -> mikrofon (im bardziej tlumi material, tym slabsza linia)
        const float zs = jmin (s.g.sz, s.H * 0.9f); const rv::V S[2] = { { s.g.sx[0], s.g.sy[0], zs }, { s.g.sx[1], s.g.sy[1], zs } }; auto refl = [] (int m) { return std::sqrt (jmax (0.0f, 1.0f - nr::kAbs[m][1] - nr::kAddAbs)); }; const float er = jlimit (0.0f, 1.0f, p[nr::pEr]);
        for (int ch = 0; ch < 2; ++ch)
        {
            const rv::V a = S[ch], m = s.mic[ch]; Point<float> pa, pm; if (! P (a, pa) || ! P (m, pm)) continue; const float direct = rv::len (m - a), tMax = jmax (0.5f, direct + 2.2f * jmax (s.W, jmax (s.L, s.H)));
            glowLine (g, pa, pm, 0.55f, 1.3f); const float run = phase * tMax; auto pulse = [&] (Point<float> x, float al) { const float r = 3.0f + 4.0f * glow; g.setColour (cAcc.withAlpha (0.35f * al)); g.fillEllipse (x.x - r * 1.9f, x.y - r * 1.9f, r * 3.8f, r * 3.8f); g.setColour (Colours::white.withAlpha (al)); g.fillEllipse (x.x - r * 0.6f, x.y - r * 0.6f, r * 1.2f, r * 1.2f); };
            const bool play = glow > 0.02f; if (play && run < direct) { Point<float> x; if (P (rv::mix (a, m, run / direct), x)) pulse (x, 0.9f); }
            for (int w = 0; w < 6; ++w)
            {
                rv::V i = a; float t, pl, al = refl (w < 4 ? s.mw : w == 4 ? s.mf : s.mc) * er; if (w == 5 && view.mode != rv::mInside) al *= 0.35f;
                if (w == 0) { i.x = -a.x; pl = 0; t = (pl - i.x) / (m.x - i.x); } else if (w == 1) { i.x = 2 * s.W - a.x; pl = s.W; t = (pl - i.x) / (m.x - i.x); } else if (w == 2) { i.y = -a.y; t = -i.y / (m.y - i.y); } else if (w == 3) { i.y = 2 * s.L - a.y; t = (s.L - i.y) / (m.y - i.y); } else if (w == 4) { i.z = -a.z; t = -i.z / (m.z - i.z); } else { i.z = 2 * s.H - a.z; t = (s.H - i.z) / (m.z - i.z); }
                if (! (t > 0 && t < 1)) continue; const rv::V h = i + (m - i) * t; Point<float> ph; if (! P (h, ph)) continue; const float l1 = rv::len (h - a), l2 = rv::len (m - h); al *= 0.62f * jlimit (0.25f, 1.0f, 1.6f * direct / (l1 + l2));
                glowLine (g, pa, ph, al * 0.75f, 1.0f); glowLine (g, ph, pm, al * 0.55f, 1.0f); g.setColour (cHi.withAlpha (al)); g.drawEllipse (ph.x - 3, ph.y - 3, 6, 6, 1.2f);
                if (play && run < l1 + l2) { Point<float> x; const rv::V q = run < l1 ? rv::mix (a, h, run / l1) : rv::mix (h, m, (run - l1) / l2); if (P (q, x)) pulse (x, jlimit (0.15f, 0.85f, al * 1.6f)); }
            }
        }
        // zasieg "wiecej gitary niz pokoju" (odleglosc krytyczna) na podlodze
        nr::Info in; nr::roomInfo (p, in); const auto sm = srcMid (s); { Path q; bool pen = false; for (int k = 0; k <= 72; ++k) { const float a = (float) k / 72.0f * MathConstants<float>::twoPi, x = sm.x + in.crit * std::cos (a), y = sm.y + in.crit * std::sin (a); Point<float> o; if (x < 0 || y < 0 || x > s.W || y > s.L || ! P ({ x, y, 0.01f }, o)) { pen = false; continue; } if (pen) q.lineTo (o); else q.startNewSubPath (o); pen = true; } Path ds; const float dl[] = { 6.0f, 5.0f }; PathStrokeType (1.4f).createDashedStroke (ds, q, dl, 2); g.setColour (Colour (0xff6fe0d0).withAlpha (0.75f)); g.fillPath (ds); }
        // wymiary
        if (view.mode != rv::mInside)
        {
            auto dim = [&] (rv::V a, rv::V b, const String& t) { Point<float> x, y; if (! P (a, x) || ! P (b, y)) return; const auto md = (x + y) * 0.5f; Point<float> ctr; P ({ s.W * 0.5f, s.L * 0.5f, s.H * 0.4f }, ctr); auto o = md - ctr; const float l = jmax (1.0f, o.getDistanceFromOrigin()); const auto q = md + o * (20.0f / l); g.setFont (fnt (12.0f)); g.setColour (Colour (0xff04060c).withAlpha (0.7f)); g.drawText (t, Rectangle<float> (q.x - 39, q.y - 7, 80, 16), Justification::centred); g.setColour (cHi); g.drawText (t, Rectangle<float> (q.x - 40, q.y - 8, 80, 16), Justification::centred); };
            const bool nx = c.pos.x > s.W * 0.5f, ny = c.pos.y > s.L * 0.5f; const float wx = nx ? s.W : 0, wy = ny ? s.L : 0; if (view.mode == rv::mTop) { dim ({ 0, s.L, 0 }, { s.W, s.L, 0 }, eltroom::text (nr::pW, s.W)); dim ({ s.W, 0, 0 }, { s.W, s.L, 0 }, eltroom::text (nr::pL, s.L)); }
            else { dim ({ 0, wy, 0 }, { s.W, wy, 0 }, eltroom::text (nr::pW, s.W)); dim ({ wx, 0, 0 }, { wx, s.L, 0 }, eltroom::text (nr::pL, s.L)); dim ({ nx ? 0 : s.W, wy, 0 }, { nx ? 0 : s.W, wy, s.H }, eltroom::text (nr::pH, s.H)); }
        }
        // podpisy
        { Point<float> o; const auto tp = (s.cab[0] + s.cab[1]) * 0.5f; if (P ({ tp.x, tp.y, s.ch + s.hh }, o)) tag (g, o, s.nCab == 2 ? T ("GŁOŚNIKI L + P") : T ("KOLUMNA") + "  " + (s.speakers == 1 ? String ("1x12") : s.speakers == 2 ? String ("2x12") : s.speakers == 8 ? String ("8x10") : String ("4x12")), hover == 1 || grab == 1, -34, -26);
          for (int i = 0; i < 2; ++i) if (P (s.mic[i], o)) { const bool left = i == 0; Point<float> o2; P (s.mic[1 - i], o2); const float sd = o.x < o2.x || (o.x == o2.x && left) ? -1.0f : 1.0f; tag (g, o, left ? T ("MIKR. L") : T ("MIKR. P"), hover == 2 || grab == 2, sd * 24, 24); } }
        { const auto bb = getLocalBounds().toFloat(); g.setGradientFill (ColourGradient (Colour (0x0004060c), 0, bb.getBottom() - 60, Colour (0xd804060c), 0, bb.getBottom() - 14, false)); g.fillRect (bb.withTop (bb.getBottom() - 60)); }
        g.setFont (fnt (11.0f, false)); g.setColour (cDim); auto ft = getLocalBounds().reduced (10, 7).removeFromBottom (15); g.drawText (T ("Przeciągnij kolumnę albo mikrofony. Tło obraca pokój, kółko przybliża."), ft, Justification::centredLeft); g.setColour (Colour (0xff6fe0d0)); g.drawText (T ("- - -  w środku okręgu więcej gitary niż pokoju"), ft, Justification::centredRight);
        if (s.s > 1.6f) { g.setColour (cDim); g.drawText (T ("sprzęt narysowany większy niż w skali"), ft.translated (0, -15), Justification::centredLeft); }
    }
    void paintPlate (Graphics& g, Rectangle<float> b, const float*)
    {
        g.setGradientFill (ColourGradient (Colour (0xff0b1224), 0, 0, Colour (0xff03050b), 0, b.getHeight(), false)); g.fillRect (b); const auto fr = b.reduced (b.getWidth() * 0.13f, 62.0f); g.setColour (Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (fr.translated (8, 14).expanded (8), 10.0f);
        auto bar = [&g] (Rectangle<float> r, bool h) { ColourGradient cg (Colour (0xff5b6a90), r.getX(), r.getY(), Colour (0xff141b2e), h ? r.getX() : r.getRight(), h ? r.getBottom() : r.getY(), false); cg.addColour (0.3, Colour (0xff2b3857)); g.setGradientFill (cg); g.fillRoundedRectangle (r, 5.0f); g.setColour (Colour (0xff04060c)); g.drawRoundedRectangle (r, 5.0f, 1.0f); };
        bar ({ fr.getX() - 8, fr.getY() - 8, fr.getWidth() + 16, 17 }, true); bar ({ fr.getX() - 8, fr.getBottom() - 9, fr.getWidth() + 16, 17 }, true); bar ({ fr.getX() - 8, fr.getY() - 8, 17, fr.getHeight() + 16 }, false); bar ({ fr.getRight() - 9, fr.getY() - 8, 17, fr.getHeight() + 16 }, false);
        const auto pl = fr.reduced (34, 32); g.setColour (Colours::black.withAlpha (0.55f)); g.fillRect (pl.translated (6, 9)); ColourGradient mg (Colour (0xff8d9bb8), pl.getX(), pl.getY(), Colour (0xff4a5673), pl.getRight(), pl.getBottom(), false); mg.addColour (0.28, Colour (0xffc9d3e6)); mg.addColour (0.42, Colour (0xff7c89a8)); mg.addColour (0.63, Colour (0xffaab7d1)); mg.addColour (0.80, Colour (0xff5e6b8a)); g.setGradientFill (mg); g.fillRect (pl);
        Random rnd (5); for (int i = 0; i < 420; ++i) { const float y = pl.getY() + rnd.nextFloat() * pl.getHeight(), x = pl.getX() + rnd.nextFloat() * pl.getWidth() * 0.7f, w = pl.getWidth() * (0.1f + 0.3f * rnd.nextFloat()); g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.045f)); g.fillRect (x, y, jmin (w, pl.getRight() - x), 1.0f); }
        for (float x : { pl.getX() + 12, pl.getCentreX(), pl.getRight() - 12 }) for (int k = 0; k < 2; ++k) { const float y0 = k ? fr.getBottom() - 8 : fr.getY() + 8, y1 = k ? pl.getBottom() - 7 : pl.getY() + 7; Path sp; for (int i = 0; i <= 40; ++i) { const float t = (float) i / 40; const Point<float> q (x + 4.5f * std::sin (t * 44), y0 + (y1 - y0) * t); if (i == 0) sp.startNewSubPath (q); else sp.lineTo (q); } g.setColour (Colour (0xffb4c0da)); g.strokePath (sp, PathStrokeType (1.6f)); g.setColour (Colour (0xff1a2236)); g.fillEllipse (x - 4, y1 - 4, 8, 8); }
        const Point<float> dr (pl.getX() + pl.getWidth() * 0.42f, pl.getCentreY() + 14); { Graphics::ScopedSaveState ss (g); g.reduceClipRegion (pl.toNearestInt()); for (int k = 0; k < 7; ++k) { const float t = fr1 (phase * 2.0f + (float) k / 7.0f), r = t * pl.getWidth() * 0.62f; g.setColour (Colour (0xff1454d8).withAlpha ((0.10f + 0.50f * glow) * (1 - t))); g.drawEllipse (dr.x - r, dr.y - r, r * 2, r * 2, 2.5f + 3.0f * (1 - t)); } }
        auto dev = [&g] (Point<float> c, float r, const String& t) { g.setColour (Colours::black.withAlpha (0.4f)); g.fillEllipse (c.x - r + 3, c.y - r + 5, r * 2, r * 2); g.setGradientFill (ColourGradient (Colour (0xff3b63b8), c.x - r, c.y - r, Colour (0xff091330), c.x + r, c.y + r, false)); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2); g.setColour (Colour (0xffb8c8ec)); g.drawEllipse (c.x - r, c.y - r, r * 2, r * 2, 1.4f); g.setColour (Colour (0xff0a1226)); g.fillEllipse (c.x - r * 0.35f, c.y - r * 0.35f, r * 0.7f, r * 0.7f); g.setFont (fnt (11.0f)); const Rectangle<float> tr (c.x - 55, c.y + r + 5, 110, 16); g.setColour (Colour (0xc00a1226)); g.fillRoundedRectangle (tr, 4.0f); g.setColour (Colours::white); g.drawText (t, tr, Justification::centred); };
        dev (dr, 21, T ("WZBUDNIK")); dev ({ pl.getX() + pl.getWidth() * 0.13f, pl.getY() + pl.getHeight() * 0.36f }, 12, T ("PRZETWORNIK L")); dev ({ pl.getX() + pl.getWidth() * 0.86f, pl.getY() + pl.getHeight() * 0.36f }, 12, T ("PRZETWORNIK P"));
        foot (g, T ("Pogłos płytowy: stalowa blacha w ramie. Gęsty i jasny, bez odbić od ścian, więc wymiary pokoju nie działają."));
    }
    void paintSpring (Graphics& g, Rectangle<float> b, const float*)
    {
        g.setGradientFill (ColourGradient (Colour (0xff0b1224), 0, 0, Colour (0xff03050b), 0, b.getHeight(), false)); g.fillRect (b); const auto tk = b.reduced (b.getWidth() * 0.07f, 92.0f); g.setColour (Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (tk.translated (6, 14), 10.0f); ColourGradient cg (Colour (0xff74809c), 0, tk.getY(), Colour (0xff1c2438), 0, tk.getBottom(), false); cg.addColour (0.12, Colour (0xff414e6d)); g.setGradientFill (cg); g.fillRoundedRectangle (tk, 9.0f);
        const auto in = tk.reduced (20, 20); g.setGradientFill (ColourGradient (Colour (0xff04070f), 0, in.getY(), Colour (0xff131b30), 0, in.getBottom(), false)); g.fillRoundedRectangle (in, 5.0f); g.setColour (Colour (0xff05080f)); g.drawRoundedRectangle (in, 5.0f, 2.0f);
        for (int s = 0; s < 2; ++s)
        {
            const float y = in.getY() + in.getHeight() * (s == 0 ? 0.32f : 0.68f), x0 = in.getX() + 58, x1 = in.getRight() - 58, R = in.getHeight() * 0.095f; const int turns = s == 0 ? 62 : 52;
            for (int pass = 0; pass < 2; ++pass) for (int i = 0; i < turns * 2; ++i)
            { const float t = ((float) i * 0.5f) / (float) turns, wb = std::sin (t * 21.0f - phase * 6.2831f * 4.0f) * glow * 7.0f * std::sin (t * 3.1416f), xx = x0 + (x1 - x0) * t + std::sin (t * 21.0f - phase * 25.13f + 1.0f) * glow * 4.0f, sl = (x1 - x0) / (float) turns * 0.5f; const bool front = (i & 1) == 0; if (front != (pass == 1)) continue; const Line<float> l (xx - (front ? 0 : sl * 0.1f), y + wb + (front ? -R : R), xx + sl, y + wb + (front ? R : -R)); g.setColour (Colours::black.withAlpha (0.5f)); g.drawLine (l, 3.8f); g.setColour (front ? Colour (0xffb9c6e2) : Colour (0xff3c4866)); g.drawLine (l, front ? 2.2f : 1.8f); if (front) { g.setColour (Colours::white.withAlpha (0.8f)); const auto c = l.getPointAlongLineProportionally (0.42f); g.fillEllipse (c.x - 1.1f, c.y - 2.4f, 2.2f, 4.8f); } }
            for (float x : { x0 - 30, x1 + 30 }) { g.setGradientFill (ColourGradient (Colour (0xff3b63b8), x - 15, y - 18, Colour (0xff091330), x + 15, y + 18, false)); g.fillRoundedRectangle (x - 16, y - 19, 32, 38, 4.0f); g.setColour (Colour (0xffb8c8ec)); g.drawRoundedRectangle (x - 16, y - 19, 32, 38, 4.0f, 1.2f); g.setColour (Colour (0xffb9c6e2)); g.drawLine (x < in.getCentreX() ? x + 16 : x - 16, y, x < in.getCentreX() ? x0 : x1, y, 2.0f); }
            g.setColour (cText); g.setFont (fnt (12.0f)); g.drawText (s == 0 ? "L" : eltlang::lang() == eltlang::langPl ? "P" : "R", Rectangle<float> (x0 - 46, y - 19, 32, 38), Justification::centred);
        }
        foot (g, T ("Pogłos sprężynowy: dwie różne sprężyny, jak w starym piecu. Wymiary pokoju nie działają."));
    }
    static float fr1 (float v) { return v - std::floor (v); }
    void foot (Graphics& g, const String& t) { g.setFont (fnt (12.0f, false)); g.setColour (cDim); g.drawText (t, getLocalBounds().reduced (10, 8).removeFromBottom (18), Justification::centred); }

    Room& room; std::function<int()> speakers; Image pic; float last[nr::pCount] {}; rv::View lastV, v0; int lastSpk = -1, hover = 0, grab = 0; Point<float> off; float scaleNow = 1.0f;
};

class RoomPanel : public Component, private Timer
{
public:
    RoomPanel (Room& r, std::function<int()> sp, const String& brandText = String::fromUTF8 ("NAPIERDALATOR Eltronus™")) : brand (brandText), room (r), stage (r, std::move (sp))
    {
        setLookAndFeel (&laf); addAndMakeVisible (stage); for (int k = 0; k < nr::kNumPresets; ++k) presets.addItem (T (nr::kPresets[k].name), k + 1); presets.setTextWhenNothingSelected (T ("Własne ustawienia")); presets.onChange = [this] { if (presets.getSelectedId() > 0) room.applyPreset (presets.getSelectedId() - 1); }; addAndMakeVisible (presets);
        prev.setButtonText ("<"); next.setButtonText (">"); prev.onClick = [this] { step (-1); }; next.onClick = [this] { step (1); }; power.setClickingTogglesState (true); power.onClick = [this] { room.setOn (power.getToggleState()); }; power.setTooltip (T ("Włącza i wyłącza cały moduł. Wyłączony nie zmienia dźwięku i nie obciąża komputera."));
        gate.setClickingTogglesState (true); gate.onClick = [this] { room.set (nr::pGate, gate.getToggleState() ? 1.0f : 0.0f); }; gate.setTooltip (T ("Brama ucina pogłos po uderzeniu, jak na płytach z lat 80."));
        for (auto* b : { &prev, &next, &power, &gate }) addAndMakeVisible (b); power.setVisible (room.hasSwitch());
        const char* tn[3] = { "POKÓJ", "PŁYTA", "SPRĘŻYNA" }; for (int i = 0; i < 3; ++i) { auto& b = type[i]; b.setButtonText (T (tn[i])); b.onClick = [this, i] { room.set (nr::pType, (float) i); }; b.setConnectedEdges ((i > 0 ? Button::ConnectedOnLeft : 0) | (i < 2 ? Button::ConnectedOnRight : 0)); addAndMakeVisible (b); }
        const char* vn[3] = { "3D", "WNĘTRZE", "Z GÓRY" }; for (int i = 0; i < 3; ++i) { auto& b = vb[i]; b.setButtonText (T (vn[i])); b.onClick = [this, i] { setView (i); }; addAndMakeVisible (b); }
        const int ms[3] = { nr::pWall, nr::pFloor, nr::pCeil }; for (int k = 0; k < 3; ++k) { auto& c = mat[k]; for (int m = 0; m < nr::kNumMats; ++m) c.addItem (T (nr::kMatNames[m]), m + 1); const int id = ms[k]; c.onChange = [this, k, id] { room.set (id, (float) (mat[k].getSelectedId() - 1)); }; addAndMakeVisible (c); }
        for (int i = 0; i < nr::pCount; ++i)
        {
            if (kSpecs[i].kind == 1) continue; auto& s = fader[i]; addAndMakeVisible (s); s.setSliderStyle (Slider::LinearVertical); s.setTextBoxStyle (Slider::TextBoxBelow, false, 42, 17); NormalisableRange<double> nr2 (kSpecs[i].lo, kSpecs[i].hi); if (kSpecs[i].mid > kSpecs[i].lo && i != nr::pMicA && i != nr::pSrcX && i != nr::pSrcY) nr2.setSkewForCentre (kSpecs[i].mid); s.setNormalisableRange (nr2);
            s.textFromValueFunction = [i] (double v) { return eltroom::text (i, (float) v); }; s.valueFromTextFunction = [i] (const String& t) { return (double) eltroom::parse (i, t); }; s.onValueChange = [this, i] { room.set (i, (float) fader[i].getValue()); };
            const float df = i == nr::pMicA ? 0.0f : i == nr::pEr || i == nr::pTail || i == nr::pDecay || i == nr::pDamp || i == nr::pWidth ? 1.0f : nr::kPresets[0].v[i]; s.setDoubleClickReturnValue (true, df); s.setTooltip (T (eltroom::kTips[i]) + "\n" + T ("Podwójne kliknięcie = ustawienie fabryczne.")); s.setPopupMenuEnabled (false); s.setVelocityModeParameters (0.6, 1, 0.06, true, ModifierKeys::shiftModifier);
            if (i == nr::pMicA || i == nr::pSrcX || i == nr::pSrcY) s.getProperties().set ("srodek", true); s.updateText();
        }
        for (int m = 0; m < nr::kNumMats; ++m) for (int f = 0; f < 3; ++f) sw[f][m] = rv::swatch (m, f, 24);
        setSize (1240, 748); pull(); stage.update (true); startTimerHz (30);
    }
    ~RoomPanel() override { stopTimer(); setLookAndFeel (nullptr); }
    void setView (int i) { stage.view = {}; stage.view.mode = i; }
    RoomStage& getStage() { return stage; }
    void tick() { timerCallback(); }                                              // (testy) bez petli komunikatow
    void paint (Graphics& g) override
    {
        g.setGradientFill (ColourGradient (Colour (0xff10182c), 0, 0, cBg, 0, 420.0f, false)); g.fillAll();
        g.setGradientFill (ColourGradient (Colour (0xff16213e), 0, 0, Colour (0xff0a1020), 0, 50.0f, false)); g.fillRect (0, 0, getWidth(), 50); g.setColour (cAcc.withAlpha (0.7f)); g.fillRect (0, 50, getWidth(), 1);
        g.setColour (Colours::white); g.setFont (fnt (27.0f)); g.drawText ("ROOM", 16, 8, 100, 34, Justification::centredLeft); g.setColour (cDim); g.setFont (fnt (11.0f, false)); g.drawFittedText (brand + "\n" + T ("piec w prawdziwym pomieszczeniu"), 104, 9, 200, 32, Justification::centredLeft, 2);
        float p[nr::pCount]; room.now (p); nr::Info in; nr::roomInfo (p, in); const bool rm = (int) (p[nr::pType] + 0.5f) == 0; paintCurve (g, curveR, p, in, rm); paintRt (g, rtR, in, rm);
        static const char* names[6] = { "POMIESZCZENIE", "USTAWIENIE", "POGŁOS", "BARWA", "BRAMA", "WYJŚCIE" };
        for (int k = 0; k < 6; ++k)
        {
            const auto r = mod[k].toFloat(); g.setColour (Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (r.translated (0, 3), 7.0f); g.setGradientFill (ColourGradient (Colour (0xff17223f), 0, r.getY(), cPan2, 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 7.0f); g.setColour (cLine); g.drawRoundedRectangle (r.reduced (0.5f), 7.0f, 1.0f); g.setColour (Colours::white.withAlpha (0.07f)); g.drawLine (r.getX() + 7, r.getY() + 1.5f, r.getRight() - 7, r.getY() + 1.5f);
            g.setColour (Colour (0x55000000)); g.fillRect (r.getX() + 1, r.getY() + 25.0f, r.getWidth() - 2, 1.0f); const bool live = room.isOn() && (k > 1 || rm) && (k != 4 || p[nr::pGate] > 0.5f); g.setColour (live ? cAcc.withAlpha (0.35f) : Colours::transparentBlack); g.fillEllipse (r.getX() + 7, r.getY() + 7, 12, 12); g.setColour (live ? cHi : Colour (0xff2b385a)); g.fillEllipse (r.getX() + 10, r.getY() + 10, 6, 6);
            g.setColour (live ? cText : cDim); g.setFont (fnt (12.0f)); g.drawFittedText (T (names[k]), mod[k].withTrimmedLeft (22).withHeight (26).withTrimmedRight (k == 4 ? 41 : 4), Justification::centredLeft, 1, 0.65f);
        }
        for (int i = 0; i < nr::pCount; ++i) if (kSpecs[i].kind == 0) { const auto b = fader[i].getBounds(); g.setColour (fader[i].isMouseOverOrDragging (true) ? Colours::white : cDim); g.setFont (fnt (9.2f)); auto ln = StringArray::fromTokens (T (kSpecs[i].lab), " ", ""); for (int q = 0; q < ln.size(); ++q) g.drawFittedText (ln[q], b.getX() + 2, b.getY() - 17 - 11 * (ln.size() - 1 - q), b.getWidth() - 4, 11, Justification::centred, 1, 0.6f); }
        const char* mn[3] = { "ŚCIANY", "PODŁOGA", "SUFIT" }; const int fc[3] = { 2, 0, 1 }, id[3] = { nr::pWall, nr::pFloor, nr::pCeil }; for (int k = 0; k < 3; ++k) { const auto b = mat[k].getBounds(); g.setColour (cDim); g.setFont (fnt (9.5f)); g.drawText (T (mn[k]), b.getX() - 28, b.getY() - 15, 150, 13, Justification::centredLeft); const Rectangle<float> q ((float) b.getX() - 28, (float) b.getY() + 1, 24, 24); g.drawImage (sw[fc[k]][nr::matIdx (p[id[k]])], q); g.setColour (cLine.brighter (0.3f)); g.drawRect (q, 1.0f); }
    }
    void resized() override
    {
        power.setBounds (getWidth() - 116, 11, 102, 29); prev.setBounds (720, 11, 30, 29); presets.setBounds (380, 11, 334, 29); next.setBounds (754, 11, 30, 29); stage.setBounds (12, 60, 790, 432); curveR = { 812, 60, 416, 232 }; rtR = { 812, 300, 416, 192 };
        for (int i = 0; i < 3; ++i) type[i].setBounds (12 + 10 + i * 82, 70, 82, 25); for (int i = 0; i < 3; ++i) vb[i].setBounds (12 + 790 - 10 - (3 - i) * 74, 70, 72, 25);
        const int y = 502, h = 236, fw = 44; int x = 12; auto place = [&] (int k, int w) { mod[k] = { x, y, w, h }; x += w + 8; }; place (0, 3 * fw + 188); place (1, 6 * fw + 14); place (2, 6 * fw + 14); place (3, 2 * fw + 12); place (4, 2 * fw + 12); place (5, getWidth() - 12 - x);
        auto col = [&] (int m, int x0, std::initializer_list<int> ids, int w) { int xx = mod[m].getX() + x0; for (int i : ids) { fader[i].setBounds (xx, y + 58, w, h - 66); xx += w; } };
        col (0, 6, { nr::pW, nr::pL, nr::pH }, fw); col (1, 7, { nr::pSrcX, nr::pSrcY, nr::pSrcW, nr::pMicD, nr::pMicA, nr::pMicSp }, fw); col (2, 7, { nr::pPre, nr::pDecay, nr::pEr, nr::pTail, nr::pDamp, nr::pMod }, fw); col (3, 6, { nr::pLow, nr::pHigh }, fw); col (4, 6, { nr::pHold, nr::pRel }, fw); col (5, (mod[5].getWidth() - 2 * 46) / 2, { nr::pWidth, nr::pMix }, 46);
        for (int k = 0; k < 3; ++k) mat[k].setBounds (mod[0].getX() + 6 + 3 * fw + 34, y + 54 + k * 58, 142, 26); gate.setBounds (mod[4].getRight() - 38, y + 4, 34, 18);
    }
private:
    void step (int d) { int k = room.matchPreset(); if (k < 0) k = d > 0 ? -1 : 0; room.applyPreset ((k + d + nr::kNumPresets) % nr::kNumPresets); }
    void pull()
    {
        float p[nr::pCount]; room.now (p); for (int i = 0; i < nr::pCount; ++i) if (kSpecs[i].kind == 0 && ! fader[i].isMouseButtonDown()) { if (std::abs (fader[i].getValue() - p[i]) > 1e-6) fader[i].setValue (p[i], dontSendNotification); }
        const int ty = (int) (p[nr::pType] + 0.5f), id[3] = { nr::pWall, nr::pFloor, nr::pCeil }; for (int i = 0; i < 3; ++i) { type[i].setToggleState (i == ty, dontSendNotification); vb[i].setToggleState (i == stage.view.mode, dontSendNotification); vb[i].setVisible (ty == 0); if (! mat[i].isPopupActive()) mat[i].setSelectedId (nr::matIdx (p[id[i]]) + 1, dontSendNotification); mat[i].setEnabled (ty == 0); }
        for (int i : { (int) nr::pW, (int) nr::pL, (int) nr::pH, (int) nr::pSrcX, (int) nr::pSrcY, (int) nr::pSrcW, (int) nr::pMicD, (int) nr::pMicA, (int) nr::pMicSp, (int) nr::pEr }) { fader[i].setEnabled (ty == 0); fader[i].setAlpha (ty == 0 ? 1.0f : 0.4f); }
        const bool gt = p[nr::pGate] > 0.5f, on = room.isOn(); gate.setToggleState (gt, dontSendNotification); gate.setButtonText (gt ? T ("WŁ.") : T ("WYŁ.")); for (int i : { (int) nr::pHold, (int) nr::pRel }) fader[i].setAlpha (gt ? 1.0f : 0.45f);
        power.setToggleState (on, dontSendNotification); power.setButtonText (on ? T ("WŁĄCZONY") : T ("WYŁĄCZONY")); if (! presets.isPopupActive()) { const int k = room.matchPreset(); if (k + 1 != presets.getSelectedId()) presets.setSelectedId (k + 1, dontSendNotification); }
    }
    void timerCallback() override { if (isShowing() || ! isOnDesktopAtAll()) { pull(); stage.update(); if (++tickN % 3 == 0) repaint (0, 50, getWidth(), getHeight() - 50); } }
    bool isOnDesktopAtAll() const { return getTopLevelComponent() != nullptr && getTopLevelComponent()->isOnDesktop(); }
    static void card (Graphics& g, Rectangle<int> rc, const String& t) { const auto r = rc.toFloat(); g.setGradientFill (ColourGradient (cPan, 0, r.getY(), cPan2, 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 6.0f); g.setColour (cLine); g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f); g.setColour (cText); g.setFont (fnt (12.0f)); g.drawText (t, rc.reduced (12, 6).withHeight (16), Justification::centredLeft); }
    void paintCurve (Graphics& g, Rectangle<int> rc, const float* p, const nr::Info&, bool rm)
    {
        card (g, rc, T ("ODPOWIEDŹ POMIESZCZENIA")); g.setColour (cDim); g.setFont (fnt (10.5f, false)); g.drawText (T ("zmierzona jednym impulsem"), rc.reduced (12, 6).withHeight (16), Justification::centredRight); const auto a = rc.toFloat().withTrimmedLeft (38).withTrimmedRight (14).withTrimmedTop (32).withTrimmedBottom (26); const auto& c = stage.curve;
        for (int db = 0; db >= -60; db -= 20) { const float y = a.getY() + a.getHeight() * (float) -db / 60.0f; g.setColour (cLine.withAlpha (0.5f)); g.fillRect (a.getX(), y, a.getWidth(), 1.0f); g.setColour (cDim); g.setFont (fnt (10.0f, false)); g.drawText (String (db), (int) a.getX() - 34, (int) y - 7, 29, 14, Justification::centredRight); }
        const float sec = jmax (0.05f, c.secs); float st = 0.02f; for (float q : { 0.02f, 0.05f, 0.1f, 0.2f, 0.5f, 1.0f, 2.0f }) if (sec / q <= 6.5f) { st = q; break; }
        for (float t = 0; t <= sec; t += st) { const float x = a.getX() + a.getWidth() * t / sec; g.setColour (cLine.withAlpha (0.35f)); g.fillRect (x, a.getY(), 1.0f, a.getHeight()); g.setColour (cDim); g.drawText (st < 0.5f ? String (roundToInt (t * 1000)) + " ms" : String (t, 1) + " s", (int) x - 25, (int) a.getBottom() + 5, 50, 13, Justification::centred); }
        if (c.db.empty()) return; const float bw = a.getWidth() / (float) c.db.size(), tE = 0.08f + p[nr::pPre] * 0.001f;
        for (size_t i = 0; i < c.db.size(); ++i) { const float h = a.getHeight() * (c.db[i] + 60.0f) / 60.0f; if (h <= 0.5f) continue; const bool early = rm && (float) i / (float) c.db.size() * sec < tE; const float x = a.getX() + (float) i * bw; g.setGradientFill (ColourGradient (early ? cHi : cAcc, 0, a.getBottom() - h, (early ? cAcc : Colour (0xff123a92)).withAlpha (0.35f), 0, a.getBottom(), false)); g.fillRect (x, a.getBottom() - h, jmax (0.8f, bw - 0.4f), h); }
        if (rm) { g.setFont (fnt (10.5f)); g.setColour (cHi); g.fillRect (a.getRight() - 168, a.getY() + 5, 8.0f, 8.0f); g.drawText (T ("wczesne odbicia"), (int) a.getRight() - 156, (int) a.getY() + 2, 100, 14, Justification::centredLeft); g.setColour (cAcc); g.fillRect (a.getRight() - 48, a.getY() + 5, 8.0f, 8.0f); g.drawText (T ("ogon"), (int) a.getRight() - 36, (int) a.getY() + 2, 40, 14, Justification::centredLeft); }
    }
    void paintRt (Graphics& g, Rectangle<int> rc, const nr::Info& in, bool rm)
    {
        card (g, rc, T ("CZAS WYBRZMIEWANIA")); auto a = rc.toFloat().withTrimmedTop (44).withTrimmedBottom (24).withTrimmedLeft (12).withWidth (190); const char* nm[4] = { "125 Hz", "500 Hz", "2 kHz", "8 kHz" }; float mx = 0.3f; for (float v : in.rt) mx = jmax (mx, v); const float bw = a.getWidth() / 4;
        for (int i = 0; i < 4; ++i) { const float h = (a.getHeight() - 4) * in.rt[i] / mx; const Rectangle<float> t (a.getX() + (float) i * bw + 9, a.getY(), bw - 18, a.getHeight()), b = t.withTop (t.getBottom() - h); g.setColour (Colour (0xff050912)); g.fillRoundedRectangle (t, 3.0f); g.setGradientFill (ColourGradient (cHi, 0, b.getY(), Colour (0xff1646b0), 0, t.getBottom(), false)); g.fillRoundedRectangle (b, 3.0f); g.setColour (cText); g.setFont (fnt (11.5f)); g.drawText (String (in.rt[i], 2) + " s", t.withY (a.getY() - 16).withHeight (14).expanded (10, 0), Justification::centred); g.setColour (cDim); g.setFont (fnt (10.5f, false)); g.drawText (nm[i], t.withY (t.getBottom() + 3).withHeight (14).expanded (10, 0), Justification::centred); }
        const int x = rc.getX() + 214, w = rc.getWidth() - 226; int y = rc.getY() + 30; auto row = [&] (const String& l, const String& v) { g.setColour (cDim); g.setFont (fnt (11.0f, false)); g.drawText (l, x, y, w, 13, Justification::centredLeft); g.setColour (cHi); g.setFont (fnt (16.0f)); g.drawText (v, x, y + 13, w, 20, Justification::centredLeft); y += 39; };
        if (! rm) { row (T ("pogłos średnich tonów"), String (in.rt[1], 2) + " s"); return; }
        row (T ("objętość pomieszczenia"), String (in.V, in.V < 100 ? 1 : 0) + String::fromUTF8 (" m\xc2\xb3")); row (T ("mikrofony od głośnika"), String (in.r0, 2) + " m"); row (T ("równowaga gitara/pokój"), String (in.crit, 2) + " m"); const float r = 10.0f * std::log10 (jmax (1e-6f, in.ratio)); row (T ("pokój względem gitary"), (r > 0 ? "+" : "") + String (r, 1) + " dB");
    }
    const String brand; RoomLAF laf; Room& room; RoomStage stage; ComboBox presets, mat[3]; TextButton prev, next, power, gate, type[3], vb[3]; Slider fader[nr::pCount]; Rectangle<int> mod[6], curveR, rtR; Image sw[3][nr::kNumMats]; int tickN = 0;
};

class RoomWindow : public DocumentWindow
{
public:
    RoomWindow (Room& r, std::function<int()> sp, LookAndFeel*) : DocumentWindow (String::fromUTF8 ("NAPIERDALATOR – ROOM"), cBg, DocumentWindow::closeButton)
    { setUsingNativeTitleBar (true); eltlang::eltfit::setContent (*this, new RoomPanel (r, std::move (sp)), true); setResizable (false, false); setAlwaysOnTop (true); }
    void closeButtonPressed() override { setVisible (false); }
};

// ---- kafel ROOM w glownym oknie: miniatura pokoju, dioda, nazwa ustawienia
class RoomButton : public Button, private Timer
{
public:
    explicit RoomButton (Room& r) : Button ("room"), room (r) { setMouseCursor (MouseCursor::PointingHandCursor); startTimerHz (5); }
    void paintButton (Graphics& g, bool over, bool down) override
    {
        const auto b = getLocalBounds().toFloat().reduced (1.0f); const bool on = room.isOn(); { Path cp; cp.addRoundedRectangle (b, 6.0f); Graphics::ScopedSaveState ss (g); g.reduceClipRegion (cp); g.setColour (Colour (0xff04060c)); g.fillRect (b); float p[nr::pCount]; room.now (p);
            if (! pic.isValid() || std::memcmp (p, shown, sizeof (p)) != 0) { std::memcpy (shown, p, sizeof (p)); auto s = rv::makeScene (p, 4); rv::View v; v.zoom = 1.75f; v.el = 0.45f; const int w = getWidth(), h = getHeight(); const auto cam = rv::makeCamera (s, v, (float) w, (float) h - 20); rv::render (pic, s, cam, false, w, h, 1.0f, 1, {}); }
            g.drawImage (pic, getLocalBounds().toFloat()); if (! on) { g.setColour (Colour (0x9004060c)); g.fillRect (b); } g.setGradientFill (ColourGradient (Colour (0x0004060c), 0, b.getBottom() - 52, Colour (0xf004060c), 0, b.getBottom() - 22, false)); g.fillRect (b.withTop (b.getBottom() - 52)); }
        const float ly = b.getBottom() - 27; g.setColour (on ? cAcc.withAlpha (0.4f) : Colours::transparentBlack); g.fillEllipse (b.getX() + 6, ly - 3, 14, 14); g.setColour (on ? cHi : Colour (0xff33425f)); g.fillEllipse (b.getX() + 9, ly, 8, 8); g.setColour (Colours::white); g.setFont (fnt (18.0f)); g.drawText ("ROOM", b.withTrimmedLeft (25).withTop (b.getBottom() - 35).withHeight (22), Justification::centredLeft);
        g.setColour (cDim); g.setFont (fnt (10.0f, false)); const int k = room.matchPreset(); g.drawFittedText (! on ? T ("pogłos pomieszczenia") : k >= 0 ? T (nr::kPresets[k].name) : T ("Własne ustawienia"), b.withTop (b.getBottom() - 15).withHeight (13).reduced (7, 0).toNearestInt(), Justification::centredLeft, 1, 0.7f);
        g.setColour (over ? cHi : on ? cAcc : Colour (0xff2c4a8c)); g.drawRoundedRectangle (b, 6.0f, down ? 2.6f : over || on ? 1.8f : 1.2f);
    }
private:
    void timerCallback() override { float p[nr::pCount]; room.now (p); if (room.isOn() != was || std::memcmp (p, shown, sizeof (p)) != 0) { was = room.isOn(); repaint(); } }
    Room& room; Image pic; float shown[nr::pCount] {}; bool was = false;
};
} // namespace eltroomui
