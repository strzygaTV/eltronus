# Obrobka koncowa renderow: napisy sitodrukiem, poswiata swiatel, miekkie brzegi cieni, zapis jako EltronusGfx3.h (kolor JPG + maska PNG).
import sys, io, math, numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
O = 'out/'; F = '/home/user/eltronus/zrodla/dystrybucja/fonts/'; SB = '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf'; SR = '/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf'
S = 2; W, H = 1600, 1672; SS = 2
bg = Image.open(O + 'bg.png').convert('RGB').resize((W, H), Image.LANCZOS); a = np.asarray(bg, np.float32) / 255
class Silk:
    def __init__(s): s.i = Image.new('L', (W * SS, H * SS), 0); s.d = ImageDraw.Draw(s.i); s.k = S * SS
    def t(s, x, y, txt, font, size, anchor='lm', sp=0):
        f = ImageFont.truetype(font, int(size * s.k))
        if not sp: s.d.text((x * s.k, y * s.k), txt, 255, f, anchor)
        else:
            w = [s.d.textlength(c, font=f) for c in txt]; cx = x * s.k - ((sum(w) + sp * s.k * (len(txt) - 1)) / 2 if anchor[0] == 'm' else 0)
            for c, q in zip(txt, w): s.d.text((cx, y * s.k), c, 255, f, 'l' + anchor[1]); cx += q + sp * s.k
    def znak(s, x, y, z):
        q = lambda v: int(round(v * s.k)); d = s.d
        d.rounded_rectangle([q(x), q(y), q(x + z), q(y + z)], radius=q(z * .14), outline=255, width=q(z * .09)); d.line([(q(x + z * .62), q(y + z * .22)), (q(x + z * .62), q(y + z * .62))], 255, q(z * .13)); d.arc([q(x + z * .28), q(y + z * .36), q(x + z * .68), q(y + z * .80)], 0, 180, 255, q(z * .13))
        for k in range(3): yy = y + z * (.22 + .14 * k); d.line([(q(x + z * .20), q(yy)), (q(x + z * .40), q(yy))], 255, q(z * .07))
        s.t(x + z * 1.25, y + z * .34, 'UNITROS', SB, z * .62); s.t(x + z * 1.9, y + z * .86, 'ELTRUS', SR, z * .40)
    def on(s, img, col, k=.95): m = np.asarray(s.i.resize((W, H), Image.LANCZOS), np.float32)[..., None] / 255 * k; return img * (1 - m) + np.array(col, np.float32) * m
HY = 104
s = Silk(); s.t(318, HY + 38, 'eltronus', F + 'Righteous-Regular.ttf', 31); s.znak(500, HY + 26, 19); s.t(320, HY + 61, 'WZMACNIACZ GITAROWY  •  BY RON CYANIDE / FEKALIA DIABŁA', SB, 6.6)
s.t(634, HY + 65.5, 'KONTROLA MOCY', SB, 5.6, 'mm'); s.t(707, HY + 65.5, 'SIEĆ', SB, 5.6, 'mm'); s.t(741, HY + 65.5, 'PIK', SB, 5.6, 'mm'); a = s.on(a, (.90, .93, .98))
s = Silk(); s.znak(46, 352 + 27, 18); a = s.on(a, (.02, .03, .07), .92)
for dx, dy, c, k in ((.7, .9, (.95, .97, 1), .55), (-.5, -.6, (.0, .0, .02), .45), (0, 0, (.03, .10, .42), .97)):                                      # podpis wytloczony w blasze
    s = Silk(); [s.t(176 + dx + e, 352 + 38 + dy, 'Eltronus', F + 'Allura-Regular.ttf', 40) for e in (-.35, 0, .35)]; a = s.on(a, c, k)
# miernik: jasnoniebieska tarcza z biala podzialka
VX, VY, VW, VH = 592, HY + 21, 84, 37; yy, xx = np.mgrid[0:H, 0:W].astype(np.float32) / S; m = ((xx > VX + .8) & (xx < VX + VW - .8) & (yy > VY + .8) & (yy < VY + VH - .8)).astype(np.float32); m = np.asarray(Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1))) / 255.
r = np.hypot((xx - VX - VW / 2) / 46, (yy - VY - VH - 4) / 40); face = np.exp(-r ** 2 * 1.1)[..., None] * np.array([.12, .50, 1.05]) + np.array([.01, .05, .20]); face *= (.55 + .45 * np.clip((yy - VY) / 6, 0, 1))[..., None]; a = a * (1 - m[..., None]) + np.clip(face, 0, 1) * m[..., None]
s = Silk(); px, py = VX + VW / 2, VY + VH + 14; q = s.k
for k in range(11):
    t = math.radians(-42 + 84 * k / 10); big = k % 5 == 0; r0, r1 = 40, 45 if big else 43; s.d.line([((px + math.sin(t) * r0) * q, (py - math.cos(t) * r0) * q), ((px + math.sin(t) * r1) * q, (py - math.cos(t) * r1) * q)], 255, int((1.3 if big else .8) * q))
s.d.arc([(px - 40) * q, (py - 40) * q, (px + 40) * q, (py + 40) * q], 228, 312, 255, int(.8 * q)); s.d.arc([(px - 41) * q, (py - 41) * q, (px + 41) * q, (py + 41) * q], 295, 312, 255, int(2.2 * q)); a = s.on(a, (.93, .97, 1.0), .95)
g = np.clip(1.2 * (1 - (xx - VX) / VW - .9 * (yy - VY) / VH), 0, 1) * m; a += g[..., None] * .16
# poswiata swiatel
br = np.clip(a - .55, 0, 1) * np.array([.35, .8, 1.3]); br *= (a[..., 2:3] > a[..., 0:1] * 1.9)
def bl(x, r): return np.dstack([np.asarray(Image.fromarray((np.clip(x[..., c], 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r)), np.float32) / 255 for c in range(3)])
a += bl(br, 7) * .45 + bl(br, 26) * .55
lw = np.clip((20 - xx) / 14, 0, 1)[..., None]; rw = np.clip((xx - 782) / 14, 0, 1)[..., None]; w_ = np.maximum(lw, rw) * (yy > 86)[..., None]; lum = a.mean(2, keepdims=True); a = a * (1 - w_) + (lum * np.array([.26, .36, .62])) * w_    # deski z boku ciemne i granatowe
files = []
def jpg(im, q): b = io.BytesIO(); im.save(b, 'JPEG', quality=q, optimize=True, subsampling=0 if q > 88 else 2); return b.getvalue()
bgi = Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)); bgi.save(O + 'bg_final.png'); files.append(('bg3', jpg(bgi, 91)))
def spr(n, w, name, q=90, fade=0):
    im = Image.open(O + n + '.png').convert('RGBA'); h = round(im.height * w / im.width); p = np.asarray(im, np.float32).copy(); gain, gam = {'spk': (1.38, 1.08), 'mic': (1.55, .92)}.get(n[:3], (1, 1)); p[..., :3] = np.clip((p[..., :3] / 255) ** gam * gain, 0, 1) ** 1 * 255; al = p[..., 3:4] / 255
    if fade: rr = np.hypot(*np.meshgrid((np.arange(im.width) + .5) / im.width * 2 - 1, (np.arange(im.height) + .5) / im.height * 2 - 1)); k = np.clip((1.0 - rr) / .16, 0, 1) if fade > 8 else np.clip(np.minimum.reduce([*np.meshgrid(np.minimum(np.arange(im.width), np.arange(im.width)[::-1]), np.minimum(np.arange(im.height), np.arange(im.height)[::-1]))]) / fade, 0, 1); al = al * (k * k * (3 - 2 * k))[..., None]
    pm = Image.fromarray(np.dstack([p[..., :3] * al, al * 255]).clip(0, 255).astype(np.uint8), 'RGBA').resize((w, h), Image.LANCZOS); p = np.asarray(pm, np.float32); al = p[..., 3:4] / 255; col = np.where(al > .004, p[..., :3] / np.maximum(al, .004), 0)
    # pod przezroczystym tlem kolor rozlany od brzegu (JPG nie zostawia ciemnej obwodki)
    c = Image.fromarray(col.clip(0, 255).astype(np.uint8)); mm = np.asarray(Image.fromarray((al[..., 0] * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(4)), np.float32)[..., None]; bb = np.dstack([np.asarray(Image.fromarray((p[..., k]).clip(0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(4)), np.float32) for k in range(3)]) / np.maximum(mm / 255, .02)
    col = np.where(al > .3, col, bb.clip(0, 255)) if name not in ('knob3', 'foot3') else col
    files.append((name, jpg(Image.fromarray(col.clip(0, 255).astype(np.uint8)), q))); b = io.BytesIO(); Image.fromarray((al[..., 0] * 255 + .5).astype(np.uint8), 'L').save(b, 'PNG', optimize=True); files.append((name + 'M', b.getvalue()))
spr('spk', 440, 'spk3'); spr('knob', 220, 'knob3', 92, 14); spr('foot', 120, 'foot3', 92, 10); spr('led_on', 64, 'ledOn3', 92); spr('led_off', 64, 'ledOff3', 92)
for i in range(4): spr(f'kostka{i}', 350, f'kostka{i}_', 90, 6)
for i in range(5): spr(f'mic{i}', 126, f'mic{i}_', 91)
o = ['// NAPIERDALATOR - Eltronus: grafika 3.0 (wlasny render 3D, autor: Ron Cyanide / FEKALIA DIABLA). Plik generowany (dystrybucja/render3d) - nie edytowac recznie.', '#pragma once', 'namespace eltgfx', '{']
for n, d in files:
    o.append(f'static const unsigned char {n}[] = {{'); o += [','.join(map(str, d[i:i + 60])) + ',' for i in range(0, len(d), 60)]; o += ['};', f'static const int {n}Size = {len(d)};']; print(n, len(d))
o.append('}'); open(sys.argv[1], 'w').write('\n'.join(o) + '\n')
