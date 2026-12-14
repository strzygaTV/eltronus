# Tlo ekranu powitalnego: gryf gitary widziany w strone glowki, szesc strun, ktore z lewej przechodza w zapis tabulaturowy.
# Rysunek proceduralny (wlasny ksztalt glowki, zadnej marki). Zwraca jasnosc 0..1.
import math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

def _font(size):
    for p in ['/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf', '/usr/share/fonts/truetype/freefont/FreeMonoBold.ttf']:
        try: return ImageFont.truetype(p, int(size))
        except Exception: pass
    return ImageFont.load_default()
def _blur(im, r): return im.filter(ImageFilter.GaussianBlur(r))
def _arr(im): return np.asarray(im).astype(np.float32)/255.0

def neck_scene(w, h, seed=5):
    rnd = random.Random(seed); np.random.seed(seed)
    xl, xn = 0.205*w, 0.79*w                                   # lewy koniec tabulatury, siodelko
    def sy(i, x):                                             # wysokosc struny i (0 = gorna) w miejscu x: z lewej szeroko (tabulatura), ku glowce wezej (perspektywa)
        t = (x-xl)/(xn-xl); return h*((0.505+0.046*i)*(1-t)+(0.585+0.024*i)*t)
    L = (xn-0.53*w)/(1-2**(-5/12.0))                          # 7 progow miedzy siodelkiem a poczatkiem podstrunnicy
    fx = lambda k: xn-L*(1-2**(-k/12.0))
    xb = fx(5.7)                                              # tu podstrunnica wylania sie z mroku
    base = Image.new('L', (w, h), 0); d = ImageDraw.Draw(base)
    # --- podstrunnica
    top = lambda x: sy(0, x)-(sy(1, x)-sy(0, x))*0.62; bot = lambda x: sy(5, x)+(sy(1, x)-sy(0, x))*0.62
    d.polygon([(xb, top(xb)), (xn, top(xn)), (xn, bot(xn)), (xb, bot(xb))], fill=30)
    wood = np.zeros((h, w), np.float32); g = np.random.rand(h//3+1, w//40+1).astype(np.float32)
    wood = np.asarray(Image.fromarray((g*255).astype(np.uint8)).resize((w, h), Image.BICUBIC)).astype(np.float32)/255.0
    fb = _arr(base) > 0.05
    lum = np.zeros((h, w), np.float32); lum[fb] = 0.17+0.10*wood[fb]
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    lum *= np.clip((xx-xb)/(0.10*w), 0, 1)                    # wylania sie z ciemnosci od lewej
    lum *= 0.75+0.5*np.clip((xx-xb)/(xn-xb), 0, 1)            # blizej glowki jasniej (swiatlo z prawej)
    # bok gryfu (dolna krawedz, cien)
    side = Image.new('L', (w, h), 0); ds = ImageDraw.Draw(side); ds.polygon([(xb, bot(xb)), (xn, bot(xn)), (xn, bot(xn)+0.022*h), (xb, bot(xb)+0.034*h)], fill=255)
    sm = _arr(side); lum += sm*0.09*np.clip((xx-xb)/(0.2*w), 0, 1)
    # --- znaczniki (kropki) i progi
    ov = Image.new('L', (w, h), 0); do = ImageDraw.Draw(ov)
    for k in (3, 5):
        cx = (fx(k)+fx(k-1))/2; cy = (sy(2, cx)+sy(3, cx))/2; r = (sy(1, cx)-sy(0, cx))*0.30
        do.ellipse([cx-r*1.15, cy-r, cx+r*1.15, cy+r], fill=150)
    for k in range(1, 6):
        x = fx(k); do.line([(x, top(x)), (x, bot(x))], fill=235, width=max(3, int(w*0.0042))); do.line([(x+max(2, w*0.003), top(x)), (x+max(2, w*0.003), bot(x))], fill=60, width=2)
    do.rectangle([xn-w*0.004, top(xn)-1, xn+w*0.007, bot(xn)+1], fill=240)                                  # siodelko
    o = _arr(_blur(ov, 0.8)); lum = np.maximum(lum, o*np.clip((xx-xb)/(0.09*w), 0, 1)*0.92)
    # --- glowka: wlasny, ostry ksztalt, szesc kolkow w jednym rzedzie
    yt, yb = top(xn), bot(xn)
    hp = [(xn, yt-0.004*h), (xn+0.035*w, yt-0.040*h), (0.975*w, yt-0.105*h), (0.998*w, yt-0.035*h), (0.93*w, yb+0.085*h), (0.84*w, yb+0.070*h), (xn+0.012*w, yb+0.012*h), (xn, yb+0.004*h)]
    hd = Image.new('L', (w, h), 0); dh = ImageDraw.Draw(hd); dh.polygon(hp, fill=255); hm = _arr(_blur(hd, 0.8))
    band = np.clip(1-np.abs((yy-(yt-0.045*h))-(xx-xn)*(-0.22))/(0.030*h), 0, 1)**2                          # polysk lakieru: jasna smuga wzdluz gornej krawedzi
    gloss = 0.13+0.09*wood+0.30*band+0.10*np.clip((xx-xn)/(0.2*w), 0, 1)
    posts = []
    for i in range(6):
        t = i/5.0; posts.append(((0.958-0.0235*i)*w, (yt-0.050*h)*(1-t)+(yb+0.040*h)*t))
    kd = Image.new('L', (w, h), 0); dk = ImageDraw.Draw(kd)                                                 # klucze: trzpien i motylek pod dolna krawedzia glowki
    for i, (px, py) in enumerate(posts):
        ex, ey = px+0.030*w, py+0.085*h
        dk.line([(px+0.004*w, py+0.012*h), (ex, ey)], fill=110, width=max(3, int(w*0.006))); dk.rounded_rectangle([ex-0.011*w, ey-0.006*h, ex+0.013*w, ey+0.030*h], radius=int(w*0.006), fill=200)
    lum = np.maximum(lum, _arr(_blur(kd, 0.9))*0.8)
    lum = lum*(1-hm)+gloss*hm
    edge = np.clip(hm-_arr(_blur(hd, 3.0)), 0, 1)*2.2; lum += edge*0.60                                     # jasna krawedz (faza)
    hw = Image.new('L', (w, h), 0); dw = ImageDraw.Draw(hw)
    for (px, py) in posts:
        r = 0.0135*w; dw.ellipse([px-r, py-r, px+r, py+r], fill=110); dw.ellipse([px-r*0.66, py-r*0.66, px+r*0.66, py+r*0.66], fill=250); dw.ellipse([px-r*0.26, py-r*0.26, px+r*0.26, py+r*0.26], fill=30)
    lum = np.maximum(lum, _arr(_blur(hw, 0.7))*0.95)
    # --- struny: na tabulaturze cienkie, rowne linie; nad podstrunnica metal o roznej grubosci; za siodelkiem do kolkow
    st = Image.new('L', (w, h), 0); dsn = ImageDraw.Draw(st); thick = [1.6, 1.9, 2.3, 3.0, 3.7, 4.5]
    for i in range(6):
        n = 60; pts = [(xl+(xn-xl)*k/n, sy(i, xl+(xn-xl)*k/n)) for k in range(n+1)]
        for k in range(n):
            x = pts[k][0]; t = np.clip((x-xb)/(0.10*w), 0, 1); wd = 1.6*(1-t)+thick[i]*t*(w/1000.0+0.4)
            dsn.line([pts[k], pts[k+1]], fill=int(175+70*t), width=max(2, int(round(wd))))
        dsn.line([(xn, sy(i, xn)), posts[i]], fill=235, width=max(2, int(round(thick[i]*(w/1000.0+0.4)))))
    # --- tabulatura: litery TAB, kreski taktowe, cyfry progow na liniach
    sp = sy(1, xl)-sy(0, xl); f1 = _font(sp*1.2)
    for j, ch in enumerate("TAB"): dsn.text((xl+0.012*w, sy(0, xl)+j*sp*1.72+sp*0.15), ch, font=f1, fill=215)
    dsn.line([(xl, sy(0, xl)), (xl, sy(5, xl))], fill=230, width=max(3, int(w*0.004)))
    for bxr in (0.345, 0.455):
        bx = bxr*w; dsn.line([(bx, sy(0, bx)), (bx, sy(5, bx))], fill=170, width=2)
    riff = [(0.262, 5, "0"), (0.290, 5, "0"), (0.318, 5, "3"), (0.262, 4, "2"), (0.318, 4, "5"),
            (0.372, 5, "0"), (0.400, 5, "1"), (0.428, 4, "3"), (0.400, 3, "2"),
            (0.482, 5, "0"), (0.510, 4, "7"), (0.538, 3, "7"), (0.566, 2, "6")]
    gaps = Image.new('L', (w, h), 0); dg = ImageDraw.Draw(gaps)
    for (xr, s, tx) in riff:
        x = xr*w; y = sy(s, x); spx = sy(1, x)-sy(0, x); dg.ellipse([x-spx*0.36, y-spx*0.42, x+spx*0.36, y+spx*0.42], fill=255)
    sa = _arr(st)*(1-_arr(_blur(gaps, 1.0)))
    nm = Image.new('L', (w, h), 0); dn = ImageDraw.Draw(nm)
    for (xr, s, tx) in riff:
        x = xr*w; y = sy(s, x); spx = sy(1, x)-sy(0, x); f = _font(spx*0.86); bb = dn.textbbox((0, 0), tx, font=f)
        dn.text((x-(bb[2]+bb[0])/2, y-(bb[3]+bb[1])/2), tx, font=f, fill=255)
    na = _arr(nm)*1.0
    sa = np.maximum(sa, na)
    glow = _arr(_blur(Image.fromarray((np.clip(sa, 0, 1)*255).astype(np.uint8)), max(2, w*0.006)))
    lum = np.maximum(lum, sa*0.95)+glow*0.30
    # cien strun na podstrunnicy + swiatlo punktowe z prawej, lekkie ziarno
    lum *= 0.55+0.6*np.exp(-(((xx-0.86*w)/(0.75*w))**2+((yy-0.63*h)/(0.42*h))**2))
    lum += (np.random.rand(h, w).astype(np.float32)-0.5)*0.025
    return np.clip(lum, 0, 1)

if __name__ == '__main__':
    import sys
    Image.fromarray((neck_scene(900, 880)*255).astype(np.uint8)).save(sys.argv[1] if len(sys.argv) > 1 else '/tmp/neck.png')
