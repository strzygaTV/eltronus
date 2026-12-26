# Lampa w podstawce (galka LAMPA): render proceduralny dwoch obrazkow tej samej wneki - zgaszona i w pelni rozswietlona.
# Program rysuje zgaszona, a na niej swiecaca z przezroczystoscia wedlug galki. Uzycie: python3 render_lampy.py katalog_wyjsciowy EltronusLampGfx.h
import sys, io
import numpy as np
from PIL import Image
W0, H0, K, SS = 56, 132, 3, 2; S = K * SS; W, H = W0 * S, H0 * S
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32); X = (xx + .5) / S; Y = (yy + .5) / S; CX = 28.0; U = X - CX
rng = np.random.default_rng(5)
def st(a, b, v): t = np.clip((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def blur(a, s):                                                   # rozmycie Gaussa (osobno w poziomie i pionie)
    s = s * S; r = int(3 * s) + 1; k = np.exp(-0.5 * (np.arange(-r, r + 1) / s) ** 2); k /= k.sum(); a = np.asarray(a, np.float32)
    for ax in (0, 1):
        p = [(0, 0)] * a.ndim; p[ax] = (r, r); q = np.pad(a, p, mode='edge'); a = np.apply_along_axis(lambda v: np.convolve(v, k, 'valid'), ax, q)
    return a
AA = 0.5 / S * 1.6
def inside(d): return np.clip(0.5 - d / (2 * AA), 0, 1)              # maska z odleglosci (ujemna = w srodku)
def rbox(x0, y0, x1, y1, r):
    qx = np.abs(X - (x0 + x1) / 2) - (x1 - x0) / 2 + r; qy = np.abs(Y - (y0 + y1) / 2) - (y1 - y0) / 2 + r
    return np.hypot(np.maximum(qx, 0), np.maximum(qy, 0)) + np.minimum(np.maximum(qx, qy), 0) - r
def over(img, col, m): return img * (1 - m[..., None]) + np.asarray(col, np.float32) * m[..., None]
def cyl(r): return np.sqrt(np.clip(1 - (U / r) ** 2, 0, 1))          # skladowa normalnej walca ku patrzacemu
noise = blur(rng.random((H, W)), 0.25); noise = (noise - noise.mean()) / noise.std()
B = np.array([0.10, 0.36, 1.0]); BW = np.array([0.62, 0.84, 1.0])

# promien banki w zaleznosci od wysokosci
R, TOP, BOT = 18.0, 7.0, 95.0
def glassR(y):
    r = np.full_like(y, R); t = np.clip((TOP + 17 - y) / 17, 0, 1); r = np.where(y < TOP + 17, R * np.sqrt(np.clip(1 - t ** 2.3, 0, 1)), r)
    return np.where(y > 84, R - 4.5 * st(84, BOT, y), r) * (y >= TOP)
GR = glassR(Y); gm = np.clip((GR - np.abs(U)) * S / 1.6 + .5, 0, 1) * inside(Y - BOT) * (Y > TOP); gu = np.clip(np.abs(U) / np.maximum(GR, .01), 0, 1)

def render(on):
    # wneka: ciemna blacha w glebi
    img = np.ones((H, W, 3), np.float32) * np.array([0.034, 0.036, 0.042]) * (1 + 0.10 * noise[..., None]) * (1.15 - 0.55 * Y[..., None] / H0)
    d = np.minimum(np.minimum(X, W0 - X), np.minimum(Y * 0.8, H0 - Y)); img *= (0.25 + 0.75 * st(0, 9, d))[..., None]
    if on:                                                           # swiatlo lampy na sciankach wneki
        f = np.exp(-((U / 27) ** 2 + ((Y - 56) / 50) ** 2)); img += (0.42 * f * (0.45 + 0.55 * st(0, 5, d)) * (1 + 0.10 * noise))[..., None] * B
    # dno wneki
    fl = st(117, 119, Y); img = over(img, np.array([0.05, 0.052, 0.058]) + (0.30 * np.exp(-(U / 17) ** 2) * np.exp(-(Y - 117) / 7) * B if False else 0), fl)
    if on: img += (0.30 * fl * np.exp(-(U / 20) ** 2) * np.exp(-np.clip(Y - 118, 0, 99) / 6))[..., None] * B
    img *= (1 - 0.7 * np.exp(-((U / 22) ** 2 + ((Y - 124) / 5) ** 2)))[..., None]          # cien pod podstawka
    # podstawka: chromowany kolnierz i ceramika
    m = inside(rbox(CX - 21, 116, CX + 21, 124.5, 3)); n = cyl(21.5); c = np.array([0.60, 0.62, 0.66]) * (0.10 + 0.55 * np.exp(-((U + 9) / 4.0) ** 2) + 0.28 * np.exp(-((U - 12) / 3) ** 2) + 0.16 * n)[..., None] * (1.15 - 0.6 * st(117, 124, Y))[..., None]
    if on: c = c + (0.35 * n * np.exp(-(Y - 116) / 3.0))[..., None] * B
    img = over(img, c, m)
    for sx in (-16.5, 16.5): dd = np.hypot(U - sx, Y - 120.3) - 1.7; img = over(img, [0.03, 0.03, 0.035], inside(dd)); img = over(img, [0.35, 0.36, 0.39], inside(np.abs(dd) - 0.25))
    m = inside(rbox(CX - 15.5, 111, CX + 15.5, 118, 1.6)); c = np.array([0.80, 0.79, 0.75]) * (0.10 + 0.42 * cyl(15.8) * (1 - 0.45 * U / 16) * st(110, 113, Y) + 0.05)[..., None]
    if on: c = c + (0.38 * cyl(15.8) * np.exp(-(Y - 111) / 3.2))[..., None] * B
    img = over(img, c, m)
    # cokol bakelitowy
    m = inside(rbox(CX - 14, 93, CX + 14, 113, 1.5)); n = cyl(14.3); c = np.array([0.055, 0.050, 0.052]) * (0.35 + 0.9 * n)[..., None] + (0.30 * np.exp(-((U + 8.2) / 1.5) ** 2) + 0.09 * np.exp(-((U - 9.5) / 1.6) ** 2))[..., None] * np.array([0.75, 0.78, 0.85])
    c *= (1 - 0.35 * np.exp(-((Y - 109.5) / 0.6) ** 2))[..., None]
    if on: c = c + (0.40 * n * np.exp(-np.clip(Y - 93, 0, 99) / 3.5))[..., None] * B
    img = over(img, c, m)

    # --- wnetrze banki ---
    ins = img * (0.80 if not on else 0.95); em = np.zeros_like(img)
    if on:                                                           # niebieska poswiata gazu miedzy anoda a szklem
        g = np.exp(-((np.abs(U) - 11.5) / 4.6) ** 2) * st(20, 36, Y) * (1 - st(80, 94, Y)) + 0.55 * np.exp(-((U / 12) ** 2 + ((Y - 27) / 6) ** 2)) + 0.75 * np.exp(-((U / 11) ** 2 + ((Y - 87.5) / 4) ** 2))
        em += (0.85 * g)[..., None] * B
    def metal(m, base, sh):
        nonlocal ins
        ins = over(ins, np.array(base) * sh[..., None], m)
    for rx in (-9.8, 9.8, -4, 4): metal(inside(np.abs(U - rx) - 0.45) * (Y > 26) * (Y < 95), [0.55, 0.56, 0.58], 0.35 + 0.5 * np.exp(-((U - rx + .15) / .25) ** 2))    # druty nosne
    def mica(y):
        w = 15.2 + 0.7 * (np.sin(U * 5.2) > 0.2); m = inside(np.maximum(np.abs(U) - w, np.abs(Y - y) - 0.95 * np.sqrt(np.clip(1 - (U / 17) ** 2, .05, 1)))); return m
    # anoda: szara, zebrowana, z oknami
    pw = 11.2; pm = inside(rbox(CX - pw, 33, CX + pw, 82, 1.4)); a = U / pw
    rib = 0.20 + 0.36 * np.sqrt(np.clip(1 - a ** 2, 0, 1)) + 0.30 * np.exp(-((U + 6.6) / 1.1) ** 2) + 0.18 * np.exp(-((U - 6.9) / 1.0) ** 2) - 0.20 * np.exp(-((U + 4.6) / 0.6) ** 2) - 0.20 * np.exp(-((U - 5.0) / 0.6) ** 2)
    rib *= (1 + 0.05 * noise) * (1.12 - 0.35 * st(33, 82, Y)); 
    for y in (36.5, 78.5): rib *= 1 - 0.35 * np.exp(-((Y - y) / 0.45) ** 2)
    metal(pm, [0.42, 0.43, 0.46], np.clip(rib, 0.03, 1.2))
    if on: em *= (1 - 0.72 * pm)[..., None]; em += (pm * (0.14 + 0.50 * np.exp(-(pw - np.abs(U)) / 1.5) + 0.35 * np.exp(-(Y - 33) / 2.5) + 0.35 * np.exp(-(82 - Y) / 2.5)))[..., None] * B
    slot = np.zeros((H, W), np.float32)
    for (y0, y1) in ((40, 48.5), (52, 60.5), (64, 72.5)): slot = np.maximum(slot, inside(rbox(CX - 2.7, y0, CX + 2.7, y1, 2.2)))
    metal(slot, [0.02, 0.02, 0.025], np.ones_like(X))
    coil = inside(np.abs(U) - 1.0); grid = 0.55 + 0.45 * np.cos(Y * 2 * np.pi / 1.15)
    metal(slot * coil, [0.50, 0.50, 0.50], 0.35 + 0.35 * grid)
    if on: em *= (1 - 0.8 * slot)[..., None]; em += (slot * np.exp(-(U / 1.9) ** 2) * (0.75 + 0.35 * grid))[..., None] * BW * 1.5 + (slot * 0.5)[..., None] * B
    for y in (31, 84):
        m = mica(y); metal(m, [0.62, 0.60, 0.54], 0.45 + 0.35 * np.exp(-((U + 7) / 5) ** 2))
        if on: em *= (1 - 0.5 * m)[..., None]; em += (0.75 * m)[..., None] * (0.6 * B + 0.4 * BW)
    # getter: miseczka i srebrne lustro w kopule
    metal(inside(np.hypot(U / 5.0, (Y - 22.5) / 1.1) * 1.1 - 1.1), [0.6, 0.61, 0.64], 0.4 + 0.5 * np.exp(-((U + 2) / 1.5) ** 2)); metal(inside(np.abs(U) - 0.4) * (Y > 22.5) * (Y < 31), [0.5, 0.5, 0.52], np.full_like(X, 0.6))
    gf = (1 - st(13.5, 22.5, Y + 1.2 * np.sin(U * 0.5) + 0.035 * U ** 2 * 0.3)) * gm
    sil = 0.10 + 0.55 * np.exp(-((U + 6.5) / 3.2) ** 2 - ((Y - 14) / 4.5) ** 2) + 0.22 * np.exp(-((U - 8) / 2.4) ** 2 - ((Y - 16) / 4) ** 2) + 0.10 * (1 - gu)
    metal(gf * 0.93, [0.74, 0.77, 0.83], sil)
    if on: em *= (1 - 0.80 * gf)[..., None]; em += (gf * (0.10 + 0.5 * st(12, 22, Y)))[..., None] * B
    ins = ins + em
    # szklo: przyciemniony brzeg, odblaski
    edge = np.clip(gu, 0, 1) ** 9; ins *= (1 - 0.55 * edge)[..., None]
    if on: ins += (0.80 * edge * st(10, 30, Y))[..., None] * (0.75 * B + 0.25 * BW)
    k = 1.0; ins += (k * (0.13 * edge + 0.50 * np.exp(-((U + 0.66 * GR) / 1.25) ** 2) * st(15, 24, Y) * (1 - st(80, 92, Y)) + 0.13 * np.exp(-((U + 0.42 * GR) / 0.7) ** 2) * st(24, 30, Y) * (1 - st(58, 72, Y))
                     + 0.20 * np.exp(-((U - 0.80 * GR) / 0.8) ** 2) * st(20, 30, Y) * (1 - st(70, 90, Y)) + 0.55 * np.exp(-((U + 7.5) / 3.0) ** 2 - ((Y - 11.6 - 0.05 * (U + 7.5) ** 2 * -1) / 1.0) ** 2)))[..., None] * np.array([0.86, 0.92, 1.0])
    img = over(img, ins, gm)
    if on:                                                           # poswiata wokol jasnych miejsc
        hot = np.clip(img - 0.35, 0, None); img = img + 0.55 * blur(hot, 1.6) + 0.75 * blur(hot, 5.0) * np.array([0.5, 0.8, 1.0])
    # siatka ochronna przed lampa: skrzyzowane prety stalowe (na przemian nad i pod), plaska rama i cztery wkrety
    back = blur(img, 1.2)                                            # swiatlo zza preta zawija sie na jego brzegi
    P, HWD = 19.0, 0.75; Yc = Y - H0 / 2; ds = []
    for sg in (1, -1):
        t = (U * 1.28 + sg * Yc) / np.hypot(1.28, 1); q = (t + P / 2) % P - P / 2; ds.append((q, np.floor((t + P / 2) / P)))
    sh = np.zeros((H, W), np.float32)
    for q, _ in ds: sh = np.maximum(sh, np.exp(-((q - 1.0) / 1.1) ** 2))
    img = img * (1 - (0.16 if on else 0.35) * sh)[..., None]
    def rod(img, q):
        n = np.clip(q / HWD, -1, 1); c = np.array([0.62, 0.65, 0.70]) * (0.12 + 0.75 * np.exp(-((n + 0.35) / 0.38) ** 2) + 0.10 * (1 - n ** 2))[..., None] * (1.12 - 0.45 * Y / H0)[..., None]
        if on: c = 0.55 * c + 0.70 * back * (0.18 + 0.82 * np.abs(n) ** 2)[..., None]
        return over(img, c, inside(np.abs(q) - HWD))
    img = rod(img, ds[0][0]); img = rod(img, ds[1][0])
    topA = ((ds[0][1] + ds[1][1]) % 2 == 0) * (np.abs(ds[1][0]) < 2.6)        # splot: co drugie skrzyzowanie pierwszy pret idzie wierzchem
    img = np.where(topA[..., None], rod(img, ds[0][0]), img)
    fd = np.minimum(np.minimum(X, W0 - X), np.minimum(Y, H0 - Y)); fm = np.clip((3.4 - fd) * S / 1.6 + .5, 0, 1)
    fc = np.array([0.105, 0.110, 0.122]) * (1 + 0.10 * noise)[..., None] * (1 + 0.9 * np.exp(-((fd - 0.7) / 0.5) ** 2) + 0.4 * np.exp(-((fd - 3.0) / 0.35) ** 2))[..., None]
    if on: fc = fc + (0.34 * np.exp(-np.clip(3.4 - fd, 0, 9) / 1.0) * np.exp(-((Y - 58) / 52) ** 2))[..., None] * B
    img = over(img, fc, fm)
    for sx in (5.2, W0 - 5.2):
        for sy in (5.2, H0 - 5.2):
            r = np.hypot(X - sx, Y - sy); c = np.array([0.52, 0.54, 0.58]) * (0.35 + 0.65 * np.clip(0.5 - ((X - sx) + (Y - sy)) / 5.0, 0, 1))[..., None]; c = c * (1 - 0.8 * np.exp(-(((X - sx) * 0.8 - (Y - sy) * 0.6) / 0.42) ** 2) * (r < 2.2))[..., None]
            img = over(img, [0.02, 0.02, 0.024], inside(r - 3.3)); img = over(img, c, inside(r - 2.7))
    # ramka wneki: cien od gornej krawedzi
    img *= (1 - 0.65 * np.exp(-Y / 3.0))[..., None] * (1 - 0.35 * np.exp(-X / 1.6))[..., None]
    img = np.where(img > 0.75, 0.75 + 0.25 * np.tanh((img - 0.75) / 0.25), img); img = np.clip(img, 0, 1) ** (1 / 1.35)
    return Image.fromarray((img * 255).astype(np.uint8)).resize((W0 * K, H0 * K), Image.LANCZOS)

if __name__ == '__main__':
    out = sys.argv[1]; L = ['// NAPIERDALATOR - Eltronus: lampa w podstawce (render proceduralny: dystrybucja/render_lampy.py). Plik generowany - nie edytowac recznie.', '#pragma once', 'namespace eltgfx', '{']
    for name, on in (('lampOffJpg', False), ('lampOnJpg', True)):
        im = render(on); im.save(out + '/' + name + '.png'); b = io.BytesIO(); im.save(b, 'JPEG', quality=93, subsampling=0, optimize=True); d = b.getvalue()
        L.append(f'static const unsigned char {name}[] = {{'); L += [','.join(map(str, d[i:i + 40])) + ',' for i in range(0, len(d), 40)]; L += ['};', f'static const int {name}Size = {len(d)};']; print(name, len(d))
    L.append('}'); open(sys.argv[2], 'w').write('\n'.join(L) + '\n')
