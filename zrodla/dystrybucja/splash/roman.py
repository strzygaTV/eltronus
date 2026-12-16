# Tlo ekranu powitalnego w klimacie rzymskiego cesarstwa: zylkowany marmur, dwie zlobkowane kolumny, wieniec laurowy, pas meandra.
# Rysunek proceduralny. Zwraca jasnosc 0..1.
import math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

def _blur(im, r): return im.filter(ImageFilter.GaussianBlur(r))
def _arr(im): return np.asarray(im).astype(np.float32)/255.0
def _noise(shape, sx, sy, seed):
    h, w = shape; r = np.random.RandomState(seed); sm = r.rand(max(2, h//sy+2), max(2, w//sx+2)).astype(np.float32)
    return np.asarray(Image.fromarray((sm*255).astype(np.uint8)).resize((w, h), Image.BICUBIC)).astype(np.float32)/255.0

def meander(d, x0, x1, y0, hgt, fill, wd):
    u = hgt; x = x0
    d.line([(x0, y0), (x1, y0)], fill=fill, width=wd); d.line([(x0, y0+hgt), (x1, y0+hgt)], fill=fill, width=wd)
    a, b = y0+hgt*0.22, y0+hgt*0.78
    while x+u*1.25 <= x1:
        pts = [(x, b), (x, a), (x+u, a), (x+u, b-(b-a)*0.02), (x+u*0.34, b), (x+u*0.34, a+(b-a)*0.36), (x+u*0.67, a+(b-a)*0.36), (x+u*0.67, a+(b-a)*0.66)]
        pts[3] = (x+u, b); pts[4] = (x+u*0.34, b)
        d.line(pts[:4], fill=fill, width=wd, joint='curve'); d.line([(x+u, b), (x+u*0.34, b), (x+u*0.34, a+(b-a)*0.36), (x+u*0.67, a+(b-a)*0.36), (x+u*0.67, a+(b-a)*0.68)], fill=fill, width=wd)
        d.line([(x+u, b), (x+u*1.25, b)], fill=fill, width=wd); x += u*1.25

def wreath(d, cx, cy, r, fill, hi):
    for side in (-1, 1):
        n = 13
        for k in range(n):
            ang = math.radians(90+side*(14+k*(148.0/(n-1))))                 # od dolu (90 st. = dol w ukladzie obrazu) ku gorze
            px, py = cx+r*math.cos(ang), cy+r*math.sin(ang); tx, ty = -math.sin(ang)*side, math.cos(ang)*side      # kierunek "w gore galazki"
            sc = 1.0-0.45*(k/(n-1.0))**2
            for off in (-0.62, 0.62):
                a = math.atan2(ty, tx)+off; L = r*0.36*sc; Wd = r*0.085*sc; ex, ey = px+math.cos(a)*L, py+math.sin(a)*L; nx, ny = -math.sin(a)*Wd, math.cos(a)*Wd
                mx, my = px+math.cos(a)*L*0.45, py+math.sin(a)*L*0.45
                d.polygon([(px, py), (mx+nx, my+ny), (ex, ey), (mx-nx, my-ny)], fill=fill); d.line([(px, py), (ex, ey)], fill=hi, width=1)
    for side in (-1, 1):                                                     # wstazka u dolu
        d.line([(cx, cy+r), (cx+side*r*0.22, cy+r*1.22)], fill=fill, width=max(2, int(r*0.05)))

def roman_scene(w, h, seed=11, wreathOn=True):
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    # marmurowa sciana: chmury + ukosne zylki
    m = _noise((h, w), 90, 60, seed)*0.6+_noise((h, w), 24, 18, seed+1)*0.4
    v = _noise((h, w), 50, 50, seed+2); vein = np.clip(1-np.abs(np.sin((xx*0.6+yy)*0.012+v*7.0))*9.0, 0, 1)*_noise((h, w), 70, 70, seed+3)
    lum = 0.10+0.10*m+0.16*vein
    floor = 0.765*h; colTop = 0.085*h
    # kolumny
    for (cxr, wr) in ((0.50, 0.105), (0.905, 0.105)):
        cx, cw = cxr*w, wr*w; u = (xx-cx)/(cw*0.5); inside = (np.abs(u) < 1) & (yy > colTop) & (yy < floor)
        cyl = np.sqrt(np.clip(1-u*u, 0, 1)); th = np.arcsin(np.clip(u, -1, 1)); fl = np.abs(np.sin(th*7.0))**0.6      # zlobki gestnieja ku brzegom jak na walcu
        light = 0.30+0.70*np.clip(0.55+0.55*u, 0, 1)                                                                   # swiatlo z prawej
        col = (0.16+0.50*fl*cyl)*light*(0.85+0.3*m); lum = np.where(inside, col, lum)
        im = Image.new('L', (w, h), 0); d = ImageDraw.Draw(im)
        d.rectangle([cx-cw*0.72, colTop-0.040*h, cx+cw*0.72, colTop-0.012*h], fill=150)                                # abakus
        d.polygon([(cx-cw*0.5, colTop+0.012*h), (cx-cw*0.68, colTop-0.012*h), (cx+cw*0.68, colTop-0.012*h), (cx+cw*0.5, colTop+0.012*h)], fill=120)   # echinus
        d.rectangle([cx-cw*0.56, floor-0.030*h, cx+cw*0.56, floor-0.016*h], fill=140); d.rectangle([cx-cw*0.66, floor-0.016*h, cx+cw*0.66, floor], fill=110)    # baza
        a = _arr(_blur(im, 0.8)); lum = np.where(a > 0.03, a*(0.5+0.5*np.clip(0.5+(xx-cx)/cw, 0, 1)), lum)
        sh = np.clip(1-np.abs((xx-(cx-cw*0.80))/(cw*0.5)), 0, 1)*((yy > colTop) & (yy < floor)); lum *= 1-0.45*sh*(np.abs(u) >= 1)      # cien kolumny na scianie
    # posadzka / stopien z meandrem
    lum = np.where(yy >= floor, 0.07+0.05*m, lum)
    ov = Image.new('L', (w, h), 0); d = ImageDraw.Draw(ov)
    meander(d, 0.44*w, 0.985*w, floor+0.012*h, 0.040*h, 190, max(2, int(h*0.0045)))
    if wreathOn: wreath(d, 0.705*w, 0.60*h, 0.115*h, 150, 215)
    o = _arr(_blur(ov, 0.7)); glow = _arr(_blur(ov, max(2, w*0.008)))
    lum = np.maximum(lum, o*0.85)+glow*0.18
    # rysy i wyszczerbienia w kamieniu
    r = random.Random(seed); ck = Image.new('L', (w, h), 0); dc = ImageDraw.Draw(ck)
    for k in range(9):
        x, y = r.uniform(0.3*w, w), r.uniform(0, floor); a = r.uniform(0, 6.28)
        for s in range(r.randint(5, 12)):
            a += r.gauss(0, 0.5); nx, ny = x+math.cos(a)*r.uniform(6, 22), y+math.sin(a)*r.uniform(6, 22); dc.line([(x, y), (nx, ny)], fill=255, width=r.choice((1, 1, 2))); x, y = nx, ny
    lum *= 1-0.75*_arr(_blur(ck, 0.6))
    lum *= 0.60+0.55*np.exp(-(((xx-0.80*w)/(0.70*w))**2+((yy-0.50*h)/(0.60*h))**2))
    lum += (np.random.RandomState(seed+9).rand(h, w).astype(np.float32)-0.5)*0.03
    return np.clip(lum, 0, 1)

if __name__ == '__main__':
    import sys
    Image.fromarray((roman_scene(900, 880)*255).astype(np.uint8)).save(sys.argv[1] if len(sys.argv) > 1 else '/tmp/roman.png')
