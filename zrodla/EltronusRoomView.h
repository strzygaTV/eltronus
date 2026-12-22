// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// 2.1.0: obraz pomieszczenia modulu ROOM. Maly program sledzacy promienie (na procesorze, bez OpenGL): sciany z materialow, paczka z glosnikami,
// glowa, mikrofony na statywach, cienie, odbicia w podlodze. Liczy w osobnym watku o niskim priorytecie, wiec nie przeszkadza w graniu.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>
#include "EltronusRoomDSP.h"

namespace eltroomview
{
struct V { float x = 0, y = 0, z = 0; };
static inline V operator+ (V a, V b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static inline V operator- (V a, V b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static inline V operator* (V a, float s) { return { a.x * s, a.y * s, a.z * s }; }
static inline V operator* (V a, V b) { return { a.x * b.x, a.y * b.y, a.z * b.z }; }
static inline float dot (V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V cross (V a, V b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static inline float len (V a) { return std::sqrt (dot (a, a)); }
static inline V norm (V a) { const float l = len (a); return l > 1.0e-9f ? a * (1.0f / l) : V { 0, 0, 1 }; }
static inline V mix (V a, V b, float t) { return a * (1.0f - t) + b * t; }
static inline float cl (float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static inline float sstep (float a, float b, float x) { const float t = cl ((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline float fr (float x) { return x - std::floor (x); }
static inline float hash (int x, int y) { juce::uint32 h = (juce::uint32) x * 374761393u + (juce::uint32) y * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return (float) ((h ^ (h >> 16)) & 0xffffff) / 16777215.0f; }
static inline float noise (float x, float y)
{ const float fx = std::floor (x), fy = std::floor (y); const int ix = (int) fx, iy = (int) fy; float u = x - fx, v = y - fy; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
  return (hash (ix, iy) * (1 - u) + hash (ix + 1, iy) * u) * (1 - v) + (hash (ix, iy + 1) * (1 - u) + hash (ix + 1, iy + 1) * u) * v; }
static inline float fbm (float x, float y) { return 0.5f * noise (x, y) + 0.27f * noise (x * 2.1f + 7, y * 2.1f) + 0.15f * noise (x * 4.3f, y * 4.3f + 3) + 0.08f * noise (x * 8.7f, y * 8.7f); }

struct Surf { V col { 0.5f, 0.5f, 0.5f }; float bu = 0, bv = 0, refl = 0, spec = 0.05f, gloss = 24.0f, glow = 0; };          // bu/bv = pochylenie powierzchni (wypuklosci)
// Material sciany/podlogi/sufitu; u, v w metrach; fp = wielkosc piksela na powierzchni (drobny wzor znika z daleka zamiast migotac)
static Surf material (int m, float u, float v, int face, float fp)          // face: 0 podloga, 1 sufit, 2 sciana
{
    Surf s; auto det = [fp] (float size) { return cl (1.6f - fp * 3.0f / size, 0.0f, 1.0f); };
    switch (m)
    {
        case 0:
            if (face == 2)
            {   // cegla
                const float bw = 0.25f, bh = 0.075f, d = det (bh), row = std::floor (v / bh), uu = u / bw + 0.5f * fr (row * 0.5f) * 2.0f, a = fr (uu), b = fr (v / bh), h = hash ((int) std::floor (uu), (int) row);
                const float mort = 1.0f - sstep (0.0f, 0.05f, juce::jmin (a, 1 - a)) * sstep (0.0f, 0.13f, juce::jmin (b, 1 - b)); const V br = mix (V { 0.30f, 0.20f, 0.17f }, V { 0.47f, 0.33f, 0.27f }, h) * (0.8f + 0.4f * fbm (u * 30, v * 30));
                s.col = mix (mix (V { 0.38f, 0.27f, 0.23f }, V { 0.42f, 0.40f, 0.38f }, 0.25f), mix (br, V { 0.45f, 0.44f, 0.42f }, mort), d); s.bv = d * 0.7f * (sstep (0.13f, 0.0f, 1 - b) - sstep (0.13f, 0.0f, b)); s.bu = d * 0.7f * (sstep (0.05f, 0.0f, 1 - a) - sstep (0.05f, 0.0f, a)); s.col = s.col * (0.85f + 0.3f * noise (u * 0.9f, v * 0.9f)); s.spec = 0.03f;
            }
            else
            {   // beton
                const float n = fbm (u * 1.7f, v * 1.7f), k = fbm (u * 14, v * 14); s.col = V { 0.42f, 0.43f, 0.45f } * (0.68f + 0.5f * n + 0.16f * (k - 0.5f)); const float a = fr (u / 2.4f), b = fr (v / 2.4f), e = juce::jmin (juce::jmin (a, 1 - a), juce::jmin (b, 1 - b)) * 2.4f; s.col = s.col * (0.6f + 0.4f * sstep (0.004f, 0.02f, e));
                s.refl = 0.05f; s.spec = 0.10f;
            }
            break;
        case 1:
        {   // kafelki / marmur
            const float t = 0.30f, d = det (t), a = fr (u / t), b = fr (v / t), h = hash ((int) std::floor (u / t), (int) std::floor (v / t)), e = juce::jmin (juce::jmin (a, 1 - a), juce::jmin (b, 1 - b)); const float ve = std::abs (fbm (u * 3 + h * 9, v * 3) - 0.5f);
            s.col = mix (V { 0.62f, 0.67f, 0.74f }, V { 0.80f, 0.83f, 0.88f }, h) * (0.78f + 0.22f * sstep (0.0f, 0.09f, ve)); s.col = mix (s.col, V { 0.30f, 0.33f, 0.38f }, d * (1 - sstep (0.012f, 0.035f, e))); s.bu = d * 0.3f * (sstep (0.05f, 0.0f, 1 - a) - sstep (0.05f, 0.0f, a)); s.bv = d * 0.3f * (sstep (0.05f, 0.0f, 1 - b) - sstep (0.05f, 0.0f, b)); s.refl = 0.24f; s.spec = 0.5f; s.gloss = 90;
            break;
        }
        case 2:
        {   // szklo w ramach
            const float t = 1.2f, a = fr (u / t), b = fr (v / t), e = juce::jmin (juce::jmin (a, 1 - a), juce::jmin (b, 1 - b)) * t; const float f = 1 - sstep (0.028f, 0.034f + fp, e);
            s.col = mix (V { 0.05f, 0.11f, 0.20f } * (0.8f + 0.5f * b), V { 0.13f, 0.14f, 0.17f }, f); const float st = sstep (0.02f, 0.0f, std::abs (fr ((u + v * 0.7f) * 0.42f) - 0.5f) - 0.05f); s.col = s.col + V { 0.05f, 0.09f, 0.14f } * (st * (1 - f)); s.refl = 0.34f * (1 - f) + 0.05f; s.spec = 0.8f; s.gloss = 160;
            break;
        }
        case 3:
        {   // parkiet: deski w cegielke
            const float w = 0.11f, l = 0.85f, d = det (w), row = std::floor (v / w), uu = u / l + hash ((int) row, 5) * 3, a = fr (uu), b = fr (v / w), h = hash ((int) std::floor (uu), (int) row + 91); const float gr = fbm (u * 2.2f + h * 40, v * 42 + h * 9);
            s.col = mix (V { 0.34f, 0.20f, 0.105f }, V { 0.55f, 0.36f, 0.20f }, 0.15f + 0.7f * h) * (0.74f + 0.5f * gr); const float e = juce::jmin (juce::jmin (a, 1 - a) * l, juce::jmin (b, 1 - b) * w); s.col = mix (V { 0.43f, 0.27f, 0.15f }, s.col * (0.45f + 0.55f * sstep (0.0f, 0.006f, e)), 0.25f + 0.75f * d); s.refl = 0.15f; s.spec = 0.32f; s.gloss = 60;
            break;
        }
        case 4:
        {   // boazeria pionowa
            const float w = 0.13f, d = det (w), a = fr (u / w), h = hash ((int) std::floor (u / w), 17), gr = fbm (u * 36 + h * 20, v * 1.6f + h * 7); s.col = mix (V { 0.30f, 0.17f, 0.085f }, V { 0.46f, 0.28f, 0.15f }, h) * (0.72f + 0.55f * gr);
            const float g = 1 - sstep (0.0f, 0.09f, juce::jmin (a, 1 - a)); s.col = s.col * (1 - 0.75f * d * g); s.bu = d * (sstep (0.14f, 0.0f, 1 - a) - sstep (0.14f, 0.0f, a)) * 0.9f; s.spec = 0.14f; s.gloss = 34; s.refl = 0.03f;
            break;
        }
        case 5:
        {   // gladka sciana
            const float a = fr (u / 1.2f), e = juce::jmin (a, 1 - a) * 1.2f; s.col = V { 0.56f, 0.59f, 0.65f } * (0.93f + 0.09f * fbm (u * 2, v * 2) + 0.03f * noise (u * 60, v * 60)); s.col = s.col * (0.92f + 0.08f * sstep (0.0f, 0.012f, e)); s.spec = 0.03f;
            break;
        }
        case 6:
        {   // wykladzina
            const float d = det (0.03f), n = noise (u * 95, v * 95), n2 = noise (u * 210, v * 210); s.col = V { 0.115f, 0.145f, 0.23f } * (0.80f + d * 0.5f * (n + n2 - 1.0f) + 0.35f * fbm (u * 1.3f, v * 1.3f)); s.bu = d * (n - 0.5f) * 0.7f; s.bv = d * (n2 - 0.5f) * 0.7f; s.spec = 0;
            break;
        }
        case 7:
        {   // pianka: panele 50 cm z klinami, na przemian pionowo i poziomo
            const float t = 0.5f; const int pu = (int) std::floor (u / t), pv = (int) std::floor (v / t); const bool alt = ((pu + pv) & 1) != 0; const float a = fr (u / t), b = fr (v / t), q = fr ((alt ? a : b) * 6.0f), d = det (0.083f), sl = q < 0.5f ? 1.0f : -1.0f;
            s.col = (alt ? V { 0.125f, 0.145f, 0.19f } : V { 0.095f, 0.12f, 0.18f }) * (0.88f + 0.24f * noise (u * 70, v * 70)); s.col = s.col * (1 - 0.55f * d * (1 - sstep (0.0f, 0.22f, juce::jmin (q, 1 - q)))); (alt ? s.bu : s.bv) = -d * sl * 0.85f;
            const float e = juce::jmin (juce::jmin (a, 1 - a), juce::jmin (b, 1 - b)); s.col = s.col * (0.35f + 0.65f * sstep (0.0f, 0.03f, e)); s.spec = 0;
            break;
        }
        case 8:
        {   // ciezkie kotary: faldy
            const float k = u * 21.0f + 1.6f * noise (u * 2.3f, v * 0.5f) * 2.0f, d = det (0.15f); const float c = std::cos (k), w = std::sin (k); s.bu = -c * 1.05f * d; s.col = V { 0.085f, 0.13f, 0.31f } * (0.62f + 0.42f * w * d + 0.16f * noise (u * 80, v * 26)); s.spec = 0.06f; s.gloss = 8;
            break;
        }
        default:
        {   // rzedy foteli (podloga) albo tapicerka (sciany)
            const float w = face == 0 ? 0.56f : 0.6f, l = face == 0 ? 0.95f : 0.6f, d = det (0.3f), a = fr (u / w), b = fr (v / l), h = hash ((int) std::floor (u / w), (int) std::floor (v / l)); const float ex = juce::jmin (a, 1 - a), top = face == 0 ? 0.62f : 1.0f; const bool in = b < top; const float bb = b / top, ey = juce::jmin (bb, 1 - bb);
            const float sh = sstep (0.0f, 0.10f, ex) * sstep (0.0f, 0.12f, ey); const V seat = V { 0.10f, 0.17f, 0.40f } * (0.72f + 0.35f * h) * (face == 0 ? (bb < 0.34f ? 1.35f : 0.85f) : 1.0f);
            s.col = in ? mix (V { 0.03f, 0.035f, 0.05f }, seat, sh) : V { 0.075f, 0.08f, 0.10f }; s.col = mix (V { 0.075f, 0.115f, 0.24f }, s.col, d); if (in) { s.bu = d * 0.8f * (sstep (0.18f, 0.0f, 1 - a) - sstep (0.18f, 0.0f, a)); s.bv = d * 0.8f * (sstep (0.2f, 0.0f, 1 - bb) - sstep (0.2f, 0.0f, bb)); } s.spec = 0.04f;
        }
    }
    auto lin = [] (float x) { return std::pow (juce::jmax (0.0f, x), 1.75f) * 0.92f; }; s.col = { lin (s.col.x), lin (s.col.y), lin (s.col.z) };      // kolory z palety ekranowej -> liniowe
    return s;
}

struct Camera
{
    V pos, right, up, fwd; float f = 1, cx = 0, cy = 0;                          // piksele widoku logicznego
    bool project (V p, float& x, float& y) const { const V d = p - pos; const float z = dot (d, fwd); if (z < 0.02f) return false; x = cx + f * dot (d, right) / z; y = cy - f * dot (d, up) / z; return true; }
    V ray (float x, float y) const { return norm (fwd + right * ((x - cx) / f) + up * ((cy - y) / f)); }
};
enum Mode { m3D = 0, mInside, mTop };
struct View { int mode = m3D; float az = 0.52f, el = 0.52f, zoom = 1.0f, yaw = 0, pitch = 0; };

struct Scene
{
    float W = 5, L = 5, H = 3; int mf = 3, mc = 5, mw = 4; nr::Geo g {}; int speakers = 4; float s = 1; bool twoCabs = false;
    V cab[2]; int nCab = 1; float cw = 0.76f, ch = 0.76f, cd = 0.36f, hh = 0.25f; V face { 0, 1, 0 }, side { 1, 0, 0 };       // srodek podstawy, wymiary, kierunek przodu i prawej strony (widzianej z przodu)
    V mic[2], mdir; float mr = 0.04f, ml = 0.2f;
};
static Scene makeScene (const float* p, int speakers)
{
    Scene s; s.W = p[nr::pW]; s.L = p[nr::pL]; s.H = p[nr::pH]; s.mf = nr::matIdx (p[nr::pFloor]); s.mc = nr::matIdx (p[nr::pCeil]); s.mw = nr::matIdx (p[nr::pWall]); s.g = nr::makeGeo (p); s.speakers = juce::jlimit (1, 8, speakers);
    const float md = juce::jmax (s.W, s.L); s.s = juce::jmin (juce::jmax (1.0f, std::pow (md / 5.2f, 0.78f)), s.H * 0.5f);            // w wielkich salach sprzet jest rysowany wiekszy niz w rzeczywistosci (inaczej bylby kropka)
    if (md < 3.2f) s.s = 0.82f;
    const int n = s.speakers; const float k = s.s; s.cw = k * (n == 1 ? 0.52f : 0.76f); s.ch = k * (n == 1 ? 0.52f : n == 2 ? 0.46f : n == 8 ? 1.22f : 0.76f); s.cd = k * 0.36f; s.hh = k * (n == 8 ? 0.26f : 0.25f);
    const float sx = 0.5f * (s.g.sx[0] + s.g.sx[1]), sy = 0.5f * (s.g.sy[0] + s.g.sy[1]), mx = 0.5f * (s.g.mx[0] + s.g.mx[1]), my = 0.5f * (s.g.my[0] + s.g.my[1]);
    s.face = norm (V { mx - sx, my - sy, 0 }); if (std::abs (mx - sx) + std::abs (my - sy) < 0.01f) s.face = { 0, 1, 0 }; s.side = { s.face.y, -s.face.x, 0 };
    const float sep = std::abs (s.g.sx[1] - s.g.sx[0]); s.twoCabs = sep > s.cw * 1.04f; s.nCab = s.twoCabs ? 2 : 1;
    auto put = [&] (float x, float y) { const float q = 0.5f * (std::abs (s.face.x) * s.cd + std::abs (s.side.x) * s.cw) + 0.02f, w = 0.5f * (std::abs (s.face.y) * s.cd + std::abs (s.side.y) * s.cw) + 0.02f; return V { cl (x, juce::jmin (q, s.W * 0.5f), juce::jmax (s.W - q, s.W * 0.5f)), cl (y - 0.0f, juce::jmin (w, s.L * 0.5f), juce::jmax (s.L - w, s.L * 0.5f)), 0 }; };
    if (s.twoCabs) { s.cab[0] = put (s.g.sx[0], s.g.sy[0]); s.cab[1] = put (s.g.sx[1], s.g.sy[1]); } else s.cab[0] = s.cab[1] = put (sx, sy);
    for (int i = 0; i < 2; ++i) s.mic[i] = { s.g.mx[i], s.g.my[i], juce::jmax (s.g.mz, juce::jmin (s.H * 0.55f, s.ch * 0.8f)) };
    s.mdir = norm (V { -s.face.x, -s.face.y, -0.12f }); s.mr = 0.045f * k * 1.25f; s.ml = 0.21f * k * 1.25f; return s;
}
static Camera makeCamera (const Scene& s, const View& v, float w, float h)
{
    Camera c; c.cx = w * 0.5f; c.cy = h * 0.5f; const V mid { s.W * 0.5f, s.L * 0.5f, s.H * 0.5f };
    if (v.mode == mInside)
    {
        const float sx = 0.5f * (s.g.sx[0] + s.g.sx[1]), sy = 0.5f * (s.g.sy[0] + s.g.sy[1]); c.pos = { s.W * (sx > s.W * 0.5f ? 0.10f : 0.90f), s.L * (sy > s.L * 0.55f ? 0.05f : 0.95f), juce::jmin (s.H * 0.62f, juce::jmax (1.65f, s.H * 0.30f)) };
        const V tg { sx, sy, s.ch * 0.7f }; const V d = norm (tg - c.pos); const float yaw = std::atan2 (d.x, d.y) + v.yaw, pit = cl (std::asin (d.z) * 0.6f + v.pitch, -1.2f, 1.2f);
        c.fwd = { std::sin (yaw) * std::cos (pit), std::cos (yaw) * std::cos (pit), std::sin (pit) }; c.f = 0.62f * w * v.zoom;
    }
    else
    {
        const float az = v.mode == mTop ? 0.0f : v.az, el = v.mode == mTop ? 1.5690f : v.el; const V dir { std::sin (az) * std::cos (el), std::cos (az) * std::cos (el), std::sin (el) };      // od srodka pokoju do kamery
        c.fwd = dir * -1.0f; const float R = 0.5f * len (V { s.W, s.L, s.H }); c.pos = mid + dir * (R * 4.2f); c.f = 1000.0f;
    }
    c.right = v.mode == mTop ? V { 1, 0, 0 } : norm (cross (c.fwd, V { 0, 0, 1 })); if (v.mode == mTop) { c.fwd = norm (V { 0, -0.0018f, -1 }); c.right = { -1, 0, 0 }; } c.up = cross (c.right, c.fwd);
    if (v.mode != mInside)
    {   // dopasuj caly pokoj do kadru
        float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (int i = 0; i < 8; ++i) { float x, y; if (c.project ({ i & 1 ? s.W : 0, i & 2 ? s.L : 0, i & 4 ? s.H : 0 }, x, y)) { x0 = juce::jmin (x0, x); x1 = juce::jmax (x1, x); y0 = juce::jmin (y0, y); y1 = juce::jmax (y1, y); } }
        const float k = juce::jmin ((w - juce::jmin (90.0f, w * 0.10f)) / juce::jmax (1.0f, x1 - x0), (h - (h > 200.0f ? 104.0f : h * 0.12f)) / juce::jmax (1.0f, y1 - y0)) * v.zoom; const float mx = 0.5f * (x0 + x1) - c.cx, my = 0.5f * (y0 + y1) - c.cy; c.f *= k; c.cx -= mx * k; c.cy -= my * k - 4.0f;
    }
    return c;
}

struct Box { V c, h; int kind; };                                                // srodek, polowy wymiarow (osie pokoju); kind: 0 podloga, 1 sufit, 2..5 sciany x0 x1 y0 y1
static inline bool hitBox (V o, V d, V c, V h, float& t, V& n)
{
    float tn = -1e9f, tf = 1e9f; int ax = 0; const float oo[3] = { o.x - c.x, o.y - c.y, o.z - c.z }, dd[3] = { d.x, d.y, d.z }, hh[3] = { h.x, h.y, h.z };
    for (int i = 0; i < 3; ++i) { const float iv = 1.0f / (std::abs (dd[i]) < 1e-7f ? (dd[i] < 0 ? -1e-7f : 1e-7f) : dd[i]); float a = (-hh[i] - oo[i]) * iv, b = (hh[i] - oo[i]) * iv; if (a > b) std::swap (a, b); if (a > tn) { tn = a; ax = i; } tf = juce::jmin (tf, b); }
    if (tn > tf || tn < 1e-4f || tn >= t) return false; t = tn; n = { 0, 0, 0 }; const float sg = dd[ax] > 0 ? -1.0f : 1.0f; if (ax == 0) n.x = sg; else if (ax == 1) n.y = sg; else n.z = sg; return true;
}
static inline bool hitCapsule (V o, V d, V a, V b, float r, float& t, V& n)
{
    const V ba = b - a, oa = o - a; const float bb = dot (ba, ba), bd = dot (ba, d), bo = dot (ba, oa), rd = dot (d, oa), oo = dot (oa, oa); const float A = bb - bd * bd; float B = bb * rd - bo * bd, C = bb * oo - bo * bo - r * r * bb, h = B * B - A * C;
    if (h < 0) return false; float q = (-B - std::sqrt (h)) / (A > 1e-9f ? A : 1e-9f); const float y = bo + q * bd; if (! (y > 0 && y < bb)) { const V oc = y <= 0 ? oa : o - b; B = dot (d, oc); C = dot (oc, oc) - r * r; h = B * B - C; if (h < 0) return false; q = -B - std::sqrt (h); }
    if (q < 1e-4f || q >= t) return false; t = q; const V p = o + d * q; n = norm (p - (a + ba * cl (dot (p - a, ba) / bb, 0, 1))); return true;
}

class Renderer
{
public:
    Scene s; Camera cam; std::vector<Box> room; V light[12]; V lightMid; float ref = 5, pix = 0.002f;
    void setup (const Scene& sc, const Camera& c, bool inside)
    {
        s = sc; cam = c; room.clear(); ref = juce::jmax (s.W, juce::jmax (s.L, s.H)); const float th = juce::jmax (0.07f, ref * 0.014f); pix = 1.0f / cam.f; const V m { s.W * 0.5f, s.L * 0.5f, s.H * 0.5f };
        const float e = th * 2; room.push_back ({ { m.x, m.y, -th }, { m.x + e, m.y + e, th }, 0 });
        if (cam.pos.z < s.H) room.push_back ({ { m.x, m.y, s.H + th }, { m.x + e, m.y + e, th }, 1 });
        if (cam.pos.x > 0) room.push_back ({ { -th, m.y, m.z }, { th, m.y + e, m.z }, 2 }); if (cam.pos.x < s.W) room.push_back ({ { s.W + th, m.y, m.z }, { th, m.y + e, m.z }, 3 });
        if (cam.pos.y > 0) room.push_back ({ { m.x, -th, m.z }, { m.x + e, th, m.z }, 4 }); if (cam.pos.y < s.L) room.push_back ({ { m.x, s.L + th, m.z }, { m.x + e, th, m.z }, 5 });
        const V cb = (s.cab[0] + s.cab[1]) * 0.5f, mm = (s.mic[0] + s.mic[1]) * 0.5f; V lp = mix (cb, mm, 0.75f); lp = mix (lp, m, 0.35f); lp = lp + s.side * (0.12f * juce::jmin (s.W, s.L)); lp.z = s.H * 0.965f; lp.x = cl (lp.x, 0.1f * s.W, 0.9f * s.W); lp.y = cl (lp.y, 0.1f * s.L, 0.9f * s.L); lightMid = lp;
        const float lr = juce::jmin (0.09f * juce::jmin (s.W, s.L), 0.16f * s.H); for (int i = 0; i < 12; ++i) { const float a = (float) i * 2.39996f, r = lr * std::sqrt (((float) i + 0.5f) / 12.0f); light[i] = { lp.x + r * std::cos (a), lp.y + r * std::sin (a), lp.z }; }
        juce::ignoreUnused (inside);
    }
    V local (V p, int i) const { const V d = p - s.cab[i]; return { dot (d, s.side), dot (d, s.face), d.z }; }
    V localD (V d) const { return { dot (d, s.side), dot (d, s.face), d.z }; }
    bool blocked (V p, V to) const
    {
        const V d = to - p; const float l = len (d); const V r = d * (1.0f / l); float t = l; V n;
        for (int i = 0; i < s.nCab; ++i) { t = l; if (hitBox (local (p, i), localD (r), { 0, 0, 0.5f * (s.ch + s.hh * 0.9f) }, { s.cw * 0.5f, s.cd * 0.5f, 0.5f * (s.ch + s.hh * 0.9f) }, t, n)) return true; }
        for (int i = 0; i < 2; ++i) { t = l; if (hitCapsule (p, r, s.mic[i], s.mic[i] - s.mdir * s.ml, s.mr * 0.8f, t, n)) return true; t = l; if (hitCapsule (p, r, { s.mic[i].x - s.mdir.x * s.ml * 0.6f, s.mic[i].y - s.mdir.y * s.ml * 0.6f, 0 }, s.mic[i] - s.mdir * (s.ml * 0.6f), s.mr * 0.3f, t, n)) return true; }
        return false;
    }
    float corners (V p, V n) const                                                // cien w katach pokoju
    {
        const float r = 0.10f * juce::jmin (juce::jmin (s.W, s.L), s.H) + 0.05f; auto k = [r] (float d) { return 1.0f - 0.52f * std::exp (-juce::jmax (0.0f, d) / r); }; float a = 1;
        if (std::abs (n.x) < 0.5f) a *= k (p.x) * k (s.W - p.x); if (std::abs (n.y) < 0.5f) a *= k (p.y) * k (s.L - p.y); if (std::abs (n.z) < 0.5f) a *= k (p.z) * k ((s.H - p.z) * 1.6f);
        for (int i = 0; i < s.nCab; ++i) { const V q = local (p, i); const float dx = juce::jmax (0.0f, std::abs (q.x) - s.cw * 0.5f), dy = juce::jmax (0.0f, std::abs (q.y) - s.cd * 0.5f), dz = juce::jmax (0.0f, q.z - s.ch); a *= 1.0f - 0.62f * std::exp (-std::sqrt (dx * dx + dy * dy + dz * dz) / (0.13f * s.s)); }
        return a;
    }
    V shade (const Surf& m, V p, V n, V d, float ao, bool shadows) const
    {
        float vis = 0; const V po = p + n * (0.002f * ref); if (shadows) { for (auto& l : light) vis += blocked (po, l) ? 0.0f : 1.0f; vis /= 12.0f; } else vis = blocked (po, lightMid) ? 0.0f : 1.0f;
        V l = lightMid - p; const float dist = len (l); l = l * (1.0f / dist); const float fall = 1.55f / (0.30f + 2.6f * (dist / ref) * (dist / ref)); const float nl = juce::jmax (0.0f, dot (n, l)); const float cone = 0.26f + 0.74f * sstep (0.10f, 0.92f, l.z);
        V c = m.col * V { 1.0f, 0.93f, 0.82f } * (nl * fall * vis * cone * 1.25f);
        const V fl = norm (V { cam.fwd.x * -0.6f, cam.fwd.y * -0.6f, 0.75f }); c = c + m.col * V { 0.30f, 0.44f, 0.85f } * (ao * (0.17f + 0.30f * juce::jmax (0.0f, dot (n, fl))));                          // chlodne swiatlo otoczenia
        c = c + m.col * V { 0.9f, 0.8f, 0.68f } * (ao * 0.13f * fall * (0.6f - 0.4f * n.z));                                                                                                                        // swiatlo odbite od podlogi
        const V hv = norm (l - d); c = c + V { 1.0f, 0.95f, 0.88f } * (m.spec * std::pow (juce::jmax (0.0f, dot (n, hv)), m.gloss) * fall * vis * 1.2f);
        return c + m.col * m.glow;
    }
    Surf cabSurf (V q, V n, float fp) const                                         // paczka: tolex, material maskownicy, glosniki
    {
        Surf m; const float k = s.s, hw = s.cw * 0.5f; m.col = V { 0.030f, 0.034f, 0.044f } * (0.75f + 0.5f * noise ((q.x + q.y) * 260 / k, q.z * 260 / k)); m.bu = (noise (q.x * 300 / k + q.y * 300 / k, q.z * 300 / k) - 0.5f) * 0.5f; m.spec = 0.16f; m.gloss = 20;
        const float cr = 0.055f * k; if ((hw - std::abs (q.x)) < cr && (q.z < cr || s.ch - q.z < cr)) { m.col = { 0.50f, 0.53f, 0.60f }; m.spec = 0.9f; m.gloss = 40; m.bu = 0; }           // metalowe narozniki
        if (n.y < 0.5f) return m;
        const float ix = hw - std::abs (q.x), iz = juce::jmin (q.z, s.ch - q.z), e = juce::jmin (ix, iz), b0 = 0.034f * k;
        if (e < b0) return m; if (e < b0 + 0.008f * k) { m.col = { 0.16f, 0.36f, 0.95f }; m.glow = 0.7f; m.spec = 0.4f; m.bu = 0; return m; }                             // granatowa lamowka
        const int nsp = s.speakers, cols = nsp == 1 ? 1 : 2, rows = nsp == 8 ? 4 : nsp >= 3 ? 2 : 1; const float gw = s.cw - 2 * b0, gh = s.ch - 2 * b0, cw = gw / (float) cols, chh = gh / (float) rows; const float lx = fr ((q.x + gw * 0.5f) / cw) * cw - cw * 0.5f, lz = fr ((q.z - b0) / chh) * chh - chh * 0.5f; const float R = 0.455f * juce::jmin (cw, chh), r = std::sqrt (lx * lx + lz * lz) / R;
        V c { 0.030f, 0.036f, 0.052f }; float bu = 0, bv = 0;
        if (r < 1.0f)
        {
            const float nx = lx / R, nz = lz / R; if (r > 0.93f) { c = { 0.26f, 0.29f, 0.36f }; m.spec = 0.7f; } else if (r > 0.80f) { const float w = (r - 0.80f) / 0.13f; c = V { 0.055f, 0.06f, 0.075f }; const float sl = std::cos (w * 6.2831f); bu = nx * sl * 0.9f; bv = nz * sl * 0.9f; m.spec = 0.35f; }
            else if (r > 0.27f) { c = V { 0.125f, 0.135f, 0.165f } * (0.55f + 0.75f * r) * (0.93f + 0.14f * noise (std::atan2 (nz, nx) * 24, r * 5)); bu = -nx * 1.25f; bv = -nz * 1.25f; m.spec = 0.22f; m.gloss = 9; } else { c = { 0.17f, 0.19f, 0.24f }; bu = nx * 3.4f; bv = nz * 3.4f; m.spec = 0.7f; m.gloss = 22; }
        }
        const float wv = 0.0065f * k, d = cl (1.5f - fp * 2.5f / wv, 0, 1); const float g = 0.5f + 0.5f * std::sin (q.x / wv * 6.2831f) * std::sin (q.z / wv * 6.2831f); c = c * (1.0f - 0.42f * d * g) + V { 0.010f, 0.012f, 0.018f }; m.col = c * 0.95f; m.bu = bu; m.bv = bv;
        const float pw = 0.13f * k, ph = 0.021f * k, pz = s.ch - b0 - 0.040f * k; if (nsp != 8 && std::abs (q.x) < pw && std::abs (q.z - pz) < ph) { m.col = { 0.70f, 0.74f, 0.82f }; m.bu = m.bv = 0; m.spec = 0.8f; m.gloss = 30; if (std::abs (q.z - pz) < ph * 0.42f && std::abs (q.x) < pw * 0.84f && fr (q.x / (0.021f * k)) < 0.62f) m.col = { 0.03f, 0.07f, 0.22f }; }
        return m;
    }
    Surf headSurf (V q, V n) const
    {
        Surf m; const float k = s.s; m.col = V { 0.032f, 0.036f, 0.046f } * (0.75f + 0.5f * noise ((q.x + q.y) * 260 / k, q.z * 260 / k)); m.spec = 0.16f; m.gloss = 20; if (n.y < 0.5f) return m; const float hw = s.cw * 0.49f, z = q.z - s.ch, e = juce::jmin (hw - std::abs (q.x), juce::jmin (z, s.hh - z)); if (e < 0.022f * k) return m;
        if (e < 0.028f * k) { m.col = { 0.6f, 0.63f, 0.7f }; m.spec = 0.8f; return m; } m.col = { 0.045f, 0.05f, 0.065f }; m.spec = 0.35f;
        const float kz = z - s.hh * 0.36f, st = hw * 2 * 0.108f, kx = fr (q.x / st + 0.5f) * st - st * 0.5f, r = std::sqrt (kx * kx + kz * kz); const float kr = 0.022f * k; if (std::abs (q.x) < hw * 0.86f && r < kr) { m.col = r < kr * 0.7f ? V { 0.80f, 0.80f, 0.77f } : V { 0.05f, 0.05f, 0.06f }; m.spec = 0.6f; if (std::abs (kx) < kr * 0.12f && kz > 0) m.col = { 0.05f, 0.05f, 0.06f }; return m; }
        const float tz = z - s.hh * 0.70f; if (tz > -0.020f * k && tz < 0.020f * k) { if (q.x > -hw * 0.86f && q.x < -hw * 0.18f && fr (q.x / (0.030f * k)) < 0.66f) m.col = { 0.85f, 0.88f, 0.95f }; if (q.x > hw * 0.70f && q.x < hw * 0.82f) { m.col = { 0.25f, 0.55f, 1.0f }; m.glow = 2.6f; } if (q.x > hw * 0.38f && q.x < hw * 0.62f) { m.col = { 0.95f, 0.88f, 0.66f }; m.glow = 0.9f; } }
        return m;
    }
    V trace (V o, V d, int depth, bool shadows) const
    {
        float t = 1e8f; V n, nn; int what = -1, idx = 0;
        for (size_t i = 0; i < room.size(); ++i) if (hitBox (o, d, room[i].c, room[i].h, t, n)) { what = 0; idx = (int) i; }
        for (int i = 0; i < s.nCab; ++i)
        {
            const V lo = local (o, i), ld = localD (d); if (hitBox (lo, ld, { 0, 0, s.ch * 0.5f }, { s.cw * 0.5f, s.cd * 0.5f, s.ch * 0.5f }, t, nn)) { what = 1; idx = i; n = nn; }
            if (hitBox (lo, ld, { 0, -0.02f * s.s, s.ch + s.hh * 0.5f }, { s.cw * 0.49f, s.cd * 0.38f, s.hh * 0.5f }, t, nn)) { what = 2; idx = i; n = nn; }
            if (hitCapsule (lo, ld, { -s.cw * 0.16f, 0, s.ch + s.hh + 0.012f * s.s }, { s.cw * 0.16f, 0, s.ch + s.hh + 0.012f * s.s }, 0.013f * s.s, t, nn)) { what = 3; n = { nn.x * s.side.x + nn.y * s.face.x, nn.x * s.side.y + nn.y * s.face.y, nn.z }; }
        }
        for (int i = 0; i < 2; ++i)
        {
            const V m = s.mic[i], e = m - s.mdir * s.ml, j = m - s.mdir * (s.ml * 0.6f); if (hitCapsule (o, d, m, m - s.mdir * (s.mr * 0.7f), s.mr, t, nn)) { what = 4; idx = i; n = nn; } if (hitCapsule (o, d, m - s.mdir * s.mr, e, s.mr * 0.62f, t, nn)) { what = 5; n = nn; }
            if (hitCapsule (o, d, { j.x, j.y, 0 }, j, s.mr * 0.26f, t, nn)) { what = 6; n = nn; } if (hitCapsule (o, d, { j.x, j.y, -s.mr * 0.5f }, { j.x, j.y, s.mr * 0.10f }, s.mr * 1.9f, t, nn)) { if (nn.z > 0) { what = 6; n = nn; } }
        }
        if (what < 0) return bg (d); const V p = o + d * t; const float fp = t * pix;
        if (what == 0)
        {
            const Box& b = room[(size_t) idx]; Surf m; const float ts = juce::jmax (1.0f, s.s * 0.62f); V tu, tv; const float eps = 0.004f * ref; const bool in = p.x > -eps && p.x < s.W + eps && p.y > -eps && p.y < s.L + eps && p.z > -eps && p.z < s.H + eps; bool inner = false;
            if (b.kind == 0 && n.z > 0.5f && in) { m = material (s.mf, p.x / ts, p.y / ts, 0, fp / ts); tu = { 1, 0, 0 }; tv = { 0, 1, 0 }; inner = true; } else if (b.kind == 1 && n.z < -0.5f && in) { m = material (s.mc, p.x / ts, p.y / ts, 1, fp / ts); tu = { 1, 0, 0 }; tv = { 0, 1, 0 }; inner = true; }
            else if (b.kind >= 2 && b.kind <= 3 && in && std::abs (n.x) > 0.5f) { m = material (s.mw, p.y / ts, p.z / ts, 2, fp / ts); tu = { 0, 1, 0 }; tv = { 0, 0, 1 }; inner = true; } else if (b.kind >= 4 && in && std::abs (n.y) > 0.5f) { m = material (s.mw, p.x / ts, p.z / ts, 2, fp / ts); tu = { 1, 0, 0 }; tv = { 0, 0, 1 }; inner = true; }
            if (! inner) { const float e = n.z > 0.5f ? 1.0f : 0.30f + 0.22f * juce::jmax (0.0f, -dot (n, cam.fwd)); return V { 0.016f, 0.031f, 0.098f } * (e * (0.85f + 0.3f * noise (p.x * 40 / ref * 5, p.y * 40 / ref * 5 + p.z * 30))); }           // przekroj muru
            if (b.kind >= 2) { const float bz = p.z / ts; if (bz < 0.10f && s.mw != 1 && s.mw != 8 && s.mw != 0) { m = {}; m.col = { 0.055f, 0.065f, 0.095f }; m.spec = 0.25f; if (bz > 0.09f) m.col = m.col * 2.0f; } }                // listwa przy podlodze
            const V nb = norm (n + tu * (m.bu * 0.55f) + tv * (m.bv * 0.55f)); V c = shade (m, p, nb, d, corners (p, n), shadows);
            if (m.refl > 0.01f && depth < 1) { const float f = m.refl + (1 - m.refl) * std::pow (1 - juce::jmax (0.0f, -dot (d, n)), 5.0f) * 0.55f; const V rd = d - n * (2 * dot (d, n)); c = c * (1 - f * 0.6f) + trace (p + n * (0.003f * ref), norm (rd + tu * (m.bu * 0.05f)), depth + 1, false) * f; }
            return c;
        }
        if (what == 1 || what == 2)
        {
            const V q = local (p, idx); const Surf m = what == 1 ? cabSurf (q, n, fp) : headSurf (q, n); V nw { n.x * s.side.x + n.y * s.face.x, n.x * s.side.y + n.y * s.face.y, n.z }; const V tu = n.y > 0.5f || n.y < -0.5f ? s.side : s.face; nw = norm (nw + tu * (m.bu * 0.5f) + V { 0, 0, 1 } * (m.bv * 0.5f));
            return shade (m, p, nw, d, 0.55f + 0.45f * cl (q.z / (0.3f * s.s), 0, 1), shadows);
        }
        Surf m; if (what == 3) { m.col = { 0.5f, 0.52f, 0.58f }; m.spec = 0.9f; } else if (what == 4) { const V q = p - s.mic[idx]; const float w = s.mr * 0.24f, g = 0.5f + 0.5f * std::sin (q.z / w * 6.28f) * std::sin (dot (q, s.side) / w * 6.28f); m.col = V { 0.34f, 0.37f, 0.44f } * (0.65f + 0.35f * g); m.spec = 0.8f; m.gloss = 26; m.glow = 0.12f; } else if (what == 5) { m.col = { 0.10f, 0.12f, 0.17f }; m.spec = 0.7f; m.gloss = 34; } else { m.col = { 0.09f, 0.10f, 0.13f }; m.spec = 0.8f; m.gloss = 30; }
        return shade (m, p, n, d, 0.9f, false);
    }
    V bg (V d) const { const float k = 0.5f + 0.5f * d.z; return mix (V { 0.0030f, 0.0050f, 0.0125f }, V { 0.0090f, 0.0150f, 0.036f }, cl (k, 0, 1)); }
    static juce::uint8 tone (float v) { v = juce::jmax (0.0f, v) * 1.18f; v = (v * (2.51f * v + 0.03f)) / (v * (2.43f * v + 0.59f) + 0.14f); return (juce::uint8) juce::roundToInt (255.0f * std::pow (cl (v, 0, 1), 1.0f / 2.2f)); }
};
// Liczy obraz; stop() przerywa (nowsze ustawienia). div = pomniejszenie, spp = 1 albo 4 probki na piksel.
static bool render (juce::Image& out, const Scene& sc, const Camera& cam, bool inside, int w, int h, float scale, int spp, const std::function<bool()>& stop)
{
    const int iw = juce::jmax (8, juce::roundToInt ((float) w * scale)), ih = juce::jmax (8, juce::roundToInt ((float) h * scale)); juce::Image im (juce::Image::RGB, iw, ih, false, juce::SoftwareImageType()); Renderer r; r.setup (sc, cam, inside); if (scale < 0.9f) r.pix /= scale; else r.pix = r.pix / scale;
    {
        juce::Image::BitmapData bd (im, juce::Image::BitmapData::writeOnly); static const float ox[4] = { 0.375f, 0.875f, 0.125f, 0.625f }, oy[4] = { 0.125f, 0.375f, 0.625f, 0.875f };
        for (int y = 0; y < ih; ++y)
        {
            if (stop && stop()) return false;
            for (int x = 0; x < iw; ++x)
            {
                V c; for (int k = 0; k < spp; ++k) { const float px = ((float) x + (spp == 1 ? 0.5f : ox[k])) / scale, py = ((float) y + (spp == 1 ? 0.5f : oy[k])) / scale; const V v = r.trace (cam.pos, cam.ray (px, py), 0, scale > 0.6f); c = c + V { juce::jmin (v.x, 4.0f), juce::jmin (v.y, 4.0f), juce::jmin (v.z, 4.0f) }; }
                c = c * (1.0f / (float) spp); const float vx = ((float) x / (float) iw - 0.5f), vy = ((float) y / (float) ih - 0.5f), vg = 1.0f - 0.55f * (vx * vx + vy * vy); bd.setPixelColour (x, y, juce::Colour (Renderer::tone (c.x * vg), Renderer::tone (c.y * vg), Renderer::tone (c.z * vg)));
            }
        }
    }
    out = im; return true;
}
static juce::Image swatch (int m, int face, int size)                              // probka materialu przy liscie wyboru
{
    juce::Image im (juce::Image::RGB, size, size, false, juce::SoftwareImageType()); const float span = m == 9 ? 1.2f : m == 2 || m == 5 ? 1.5f : m == 0 && face == 2 ? 0.34f : m == 6 ? 0.25f : 0.62f; const V l = norm (V { -0.5f, 0.5f, 0.8f });
    for (int y = 0; y < size; ++y) for (int x = 0; x < size; ++x) { V c; for (int k = 0; k < 4; ++k) { const float u = ((float) x + (k & 1 ? 0.75f : 0.25f)) / (float) size * span, v = (1 - ((float) y + (k & 2 ? 0.75f : 0.25f)) / (float) size) * span; const Surf s = material (m, u + 3.03f, v + 3.01f, face, span / (float) size * 0.5f); c = c + s.col * (0.25f + 1.0f * juce::jmax (0.0f, dot (norm (V { s.bu * 0.55f, s.bv * 0.55f, 1 }), l))); } c = c * 0.25f; im.setPixelAt (x, y, juce::Colour (Renderer::tone (c.x), Renderer::tone (c.y), Renderer::tone (c.z))); }
    return im;
}
} // namespace eltroomview
