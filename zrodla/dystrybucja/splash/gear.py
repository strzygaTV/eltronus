# Scena "sprzet przed koncertem": dwie gitary oparte o paczke 4x12 (rysowane od zera, bez zdjec i znakow innych firm).
import math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter

def _blur(a, r):
    return np.asarray(Image.fromarray(np.clip(a*255, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(r))).astype(np.float32)/255.0
def _noise(shape, scale, seed):
    rs = np.random.RandomState(seed); h, w = shape; sm = rs.rand(max(2, h//scale+2), max(2, w//scale+2)).astype(np.float32)
    return np.asarray(Image.fromarray((sm*255).astype(np.uint8)).resize((w, h), Image.BICUBIC)).astype(np.float32)/255.0
def _shift(a, dx, dy):
    return np.roll(np.roll(a, int(dy), 0), int(dx), 1)
def _spline(pts, n=14):
    out = []; m = len(pts)
    for i in range(m):
        p0, p1, p2, p3 = pts[(i-1) % m], pts[i], pts[(i+1) % m], pts[(i+2) % m]
        for k in range(n):
            t = k/n; t2 = t*t; t3 = t2*t
            out.append(tuple(0.5*((2*p1[j])+(-p0[j]+p2[j])*t+(2*p0[j]-5*p1[j]+4*p2[j]-p3[j])*t2+(-p0[j]+3*p1[j]-3*p2[j]+p3[j])*t3) for j in (0, 1)))
    return out

def gear_scene(w, h, seed=3):
    rnd = random.Random(seed); AA = 2; W2, H2 = w*AA, h*AA
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    def mask(poly=None, ell=None, line=None, width=1.0, rect=None):
        im = Image.new('L', (W2, H2), 0); d = ImageDraw.Draw(im)
        if poly is not None: d.polygon([(x*AA, y*AA) for x, y in poly], fill=255)
        if ell is not None: d.ellipse([v*AA for v in ell], fill=255)
        if rect is not None: d.rectangle([v*AA for v in rect], fill=255)
        if line is not None: d.line([(x*AA, y*AA) for x, y in line], fill=255, width=max(1, int(round(width*AA))))
        return np.asarray(im.resize((w, h), Image.LANCZOS)).astype(np.float32)/255.0
    def emboss(m, d=2.0, r=1.6):                                  # jasna krawedz od strony swiatla (gora-lewo), ciemna po przeciwnej
        b = _blur(m, r); return (_shift(b, d, d)-_shift(b, -d, -d))
    L = np.zeros((h, w), np.float32)+0.015
    # ---------- swiatlo sceniczne
    spot = 0.30+1.0*np.exp(-(((xx-0.36*w)/(0.62*w))**2+((yy-0.60*h)/(0.42*h))**2))
    floor_y = 0.805*h
    # ---------- paczki 4x12
    def cab(x0, y0, cw, ch, sd):
        nonlocal L
        fr = 0.050*ch; x1, y1 = x0+cw, y0+ch
        body = mask(rect=(x0, y0, x1, y1)); tol = _noise((h, w), 2, sd)*0.6+_noise((h, w), 5, sd+1)*0.4
        tolex = 0.060+0.05*(tol-0.5)+0.10*np.clip(emboss(tol, 1, 0.8), -1, 1)
        tolex += 0.10*np.clip(emboss(body, 3, 2.5), 0, 1)                                   # rant obudowy lapie swiatlo
        L = L*(1-body)+tolex*body
        gx0, gy0, gx1, gy1 = x0+fr, y0+fr, x1-fr, y1-fr; gm = mask(rect=(gx0, gy0, gx1, gy1))
        # plotno: splot koszykowy + pojedyncze jasne nitki, lekko pofalowane
        p = 6.4; wv = 0.5+0.5*np.sin(2*np.pi*(xx+1.5*np.sin(yy/37.0))/p)*np.sin(2*np.pi*(yy+1.5*np.sin(xx/41.0))/p)
        thr = (np.sin(2*np.pi*xx/p*0.5+3*_noise((h, w), 90, sd+2)) > 0.93)*(_noise((h, w), 3, sd+3) > 0.45)
        cloth = 0.060+0.075*wv+0.10*thr+0.03*(_noise((h, w), 40, sd+4)-0.5)
        # glosniki za plotnem
        spk = np.zeros((h, w), np.float32); R = 0.205*ch
        for cx, cy in ((x0+0.27*cw, y0+0.27*ch), (x0+0.73*cw, y0+0.27*ch), (x0+0.27*cw, y0+0.73*ch), (x0+0.73*cw, y0+0.73*ch)):
            r = np.sqrt((xx-cx)**2+(yy-cy)**2)/R; inside = np.clip((1.0-r)*R/2.0, 0, 1)
            ang = np.arctan2(yy-cy, xx-cx)
            cone = 0.030+0.070*np.clip(r, 0, 1)**1.5+0.045*np.clip(np.cos(ang+2.3), 0, 1)*np.clip(r, 0, 1)        # stozek: jasniej od strony swiatla
            cone += 0.018*np.sin(r*R/3.2)*(r > 0.34)*(r < 0.86)                                                    # zebrowanie membrany
            sur = np.exp(-((r-0.92)/0.045)**2); cone += 0.085*sur*(0.6+0.4*np.cos(ang+2.3))                        # zawieszenie
            cap = np.clip((0.30-r)*R/2.0, 0, 1); dome = 0.085+0.11*np.exp(-(((xx-cx+0.07*R)/(0.11*R))**2+((yy-cy+0.09*R)/(0.09*R))**2))-0.05*(r/0.30)**2
            cone = cone*(1-cap)+dome*cap
            rim = np.exp(-((r-1.03)/0.025)**2)*0.05                                                                # kosz
            spk = np.maximum(spk, cone*inside+rim)
            for k in range(8):                                                                                      # sruby kosza
                a = k*math.pi/4+0.39; bx, by = cx+1.06*R*math.cos(a), cy+1.06*R*math.sin(a)
                spk += 0.10*np.exp(-(((xx-bx)**2+(yy-by)**2)/(0.018*R)**2))
        hole = _blur(np.clip(spk*30, 0, 1), 1.5)
        cl = cloth*(0.42+0.58*(1-hole))+spk*1.25*(0.55+0.45*wv)                                                    # glosnik przeswituje przez splot
        L = L*(1-gm)+cl*gm
        # bialy kedzior wokol plotna
        pm = np.clip(mask(rect=(gx0-3.2, gy0-3.2, gx1+3.2, gy1+3.2))-gm, 0, 1); L = L*(1-pm)+(0.36+0.30*np.clip(emboss(pm, 1.2, 1.0)*3, -0.6, 1))*pm
        # metalowe narozniki
        for (cx, cy, sx, sy) in ((x0, y0, 1, 1), (x1, y0, -1, 1), (x0, y1, 1, -1), (x1, y1, -1, -1)):
            c = 0.085*ch; cm = mask(poly=[(cx, cy), (cx+sx*c, cy), (cx+sx*c, cy+sy*c*0.34), (cx+sx*c*0.34, cy+sy*c), (cx, cy+sy*c)])
            met = 0.20+0.35*np.clip(emboss(cm, 2, 1.6)*2.5, -0.5, 1)+0.10*_noise((h, w), 30, sd+9)
            L = L*(1-cm)+met*cm; sx2, sy2 = cx+sx*c*0.32, cy+sy*c*0.32
            L += 0.30*np.exp(-(((xx-sx2+1)**2+(yy-sy2+1)**2)/7.0))-0.10*np.exp(-(((xx-sx2)**2+(yy-sy2)**2)/16.0))*cm
        # tabliczka
        bw, bh = 0.20*cw, 0.050*ch; bx, by = gx0+0.045*cw, gy0+0.035*ch
        bm = mask(rect=(bx, by, bx+bw, by+bh)); plate = 0.42+0.20*np.clip((yy-by)/bh, 0, 1)+0.25*np.clip(emboss(bm, 1.5, 1.2)*2, -0.6, 1)
        L = L*(1-bm)+plate*bm
        try:
            f = ImageFont.truetype('/usr/share/fonts/opentype/bebas-neue/BebasNeue-Bold.otf', int(bh*0.82*AA)); ti = Image.new('L', (W2, H2), 0)
            ImageDraw.Draw(ti).text(((bx+bw*0.10)*AA, (by+bh*0.10)*AA), "UNITROS", font=f, fill=255); tm = np.asarray(ti.resize((w, h), Image.LANCZOS)).astype(np.float32)/255.0; L = L*(1-tm*0.92)
        except Exception: pass
        return body
    ch = 0.60*h; cw = ch*1.02; cy0 = floor_y-ch-0.012*h
    c1 = cab(0.07*w, cy0, cw, ch, 11); c2 = cab(0.07*w+cw+0.012*w, cy0, cw, ch, 31)
    # glowa wzmacniacza na paczce (w cieniu, pod napisami)
    hx0, hy0, hx1, hy1 = 0.11*w, cy0-0.215*h, 0.07*w+cw-0.04*w, cy0-0.004*h; hm = mask(rect=(hx0, hy0, hx1, hy1)); tol = _noise((h, w), 2, 77)
    L = L*(1-hm)+(0.055+0.05*(tol-0.5)+0.10*np.clip(emboss(hm, 3, 2.5), 0, 1))*hm
    py0, py1 = hy0+0.60*(hy1-hy0), hy0+0.86*(hy1-hy0); pm = mask(rect=(hx0+0.03*w, py0, hx1-0.03*w, py1)); L = L*(1-pm)+(0.20+0.10*np.clip((yy-py0)/(py1-py0), 0, 1)+0.08*_noise((h, w), 60, 5))*pm
    for k in range(9):
        kx = hx0+0.09*w+k*(hx1-hx0-0.16*w)/8.0; ky = (py0+py1)/2; kr = 0.30*(py1-py0)
        r = np.sqrt((xx-kx)**2+(yy-ky)**2)/kr; km = np.clip((1-r)*kr/1.5, 0, 1); kn = 0.05+0.22*np.exp(-(((xx-kx+0.35*kr)/(0.45*kr))**2+((yy-ky+0.4*kr)/(0.4*kr))**2))
        L = L*(1-km)+kn*km; a = -2.2+rnd.random()*3.2; L += 0.5*mask(line=[(kx, ky), (kx+0.85*kr*math.cos(a), ky+0.85*kr*math.sin(a))], width=1.2)*km
    # podloga sceny: deski z polyskiem
    fm = (yy > floor_y).astype(np.float32); planks = 0.030+0.025*_noise((h, w), 3, 8)+0.07*np.exp(-((yy-floor_y)/(0.035*h)))+0.02*(np.sin(xx/ (0.055*w)*2*np.pi) > 0.985)
    L = L*(1-fm)+planks*fm
    L *= spot
    L = _blur(np.clip(L, 0, 1), 0.9)                                                        # tlo minimalnie nieostre (glebia ostrosci)
    # ---------- gitary
    def guitar(cx, cy, unit, tilt, kind, finish, sd):
        nonlocal L
        ca, sa = math.cos(tilt), math.sin(tilt)
        def T(x, y): return (cx+(x*ca-y*sa)*unit, cy+(x*sa+y*ca)*unit)
        if kind == 'strat':
            pts = [(-0.085, -0.40), (-0.17, -0.50), (-0.27, -0.69), (-0.345, -0.63), (-0.36, -0.44), (-0.325, -0.24), (-0.345, -0.05), (-0.405, 0.17), (-0.395, 0.37), (-0.29, 0.50),
                   (-0.06, 0.555), (0.17, 0.525), (0.335, 0.42), (0.40, 0.25), (0.365, 0.06), (0.305, -0.10), (0.31, -0.27), (0.28, -0.46), (0.215, -0.505), (0.14, -0.415), (0.085, -0.40)]
            poly = [T(*p) for p in _spline(pts, 12)]; neck_y = -0.40
        else:
            pts = [(-0.085, -0.50), (0.085, -0.50), (0.56, 0.50), (0.50, 0.565), (0.30, 0.545), (0.0, 0.06), (-0.30, 0.545), (-0.50, 0.565), (-0.56, 0.50)]
            poly = [T(*p) for p in pts]; neck_y = -0.50
        bm = mask(poly=poly)
        if kind != 'strat': bm = np.clip((_blur(bm, 2.2)-0.5)*6+0.5, 0, 1)                    # zaokraglone rogi
        nw0, nw1 = 0.064, 0.050; nl = 2.6
        nm = mask(poly=[T(-nw0, neck_y+0.24), T(nw0, neck_y+0.24), T(nw1, neck_y-nl), T(-nw1, neck_y-nl)])
        allm = np.clip(bm+nm, 0, 1)
        # cien na paczce i podlodze
        sh = _blur(_shift(allm, 0.075*unit, 0.03*unit), 0.035*unit); L *= (1-0.72*sh*(1-allm))
        # lakier
        lx = (xx-cx)*ca+(yy-cy)*sa; ly = -(xx-cx)*sa+(yy-cy)*ca; lx /= unit; ly /= unit
        base, gloss = (0.035, 1.0) if finish == 'black' else (0.50, 0.55)
        e = emboss(bm, 2.5, 2.2)
        body = base*(0.75+0.5*np.clip(0.6-ly*0.5-lx*0.4, 0, 1.5))
        body += gloss*(0.36*np.exp(-((lx*0.8+ly*0.6+0.16)/0.060)**2)+0.16*np.exp(-((lx*0.8+ly*0.6-0.20)/0.14)**2))*(0.75+0.5*_noise((h, w), 50, sd))   # odbicie reflektora w lakierze
        body += (0.55 if finish == 'black' else 0.40)*np.clip(e, 0, 1)*1.6-0.25*np.clip(-e, 0, 1)*(1 if finish != 'black' else 0.2)             # sfazowana krawedz
        body += 0.012*(_noise((h, w), 1, sd+1)-0.5)
        Lg = body
        def put(m, val): 
            nonlocal Lg
            Lg = Lg*(1-m)+val*m
        # przetworniki (dwa humbuckery) z ramkami
        for py in (-0.17, 0.10):
            ring = mask(poly=[T(-0.115, py-0.068), T(0.115, py-0.068), T(0.115, py+0.068), T(-0.115, py+0.068)]); put(ring, 0.10+0.25*np.clip(emboss(ring, 1.5, 1.2), -0.3, 1))
            pk = mask(poly=[T(-0.092, py-0.048), T(0.092, py-0.048), T(0.092, py+0.048), T(-0.092, py+0.048)]); put(pk, 0.028+0.10*np.clip(emboss(pk, 1.2, 1.0), 0, 1))
            for row in (-0.022, 0.022):
                for i in range(6):
                    qx, qy = T(-0.065+i*0.026, py+row); Lg += 0.42*np.exp(-(((xx-qx+0.6)**2+(yy-qy+0.6)**2)/(0.0085*unit)**2))*pk
        # mostek (chromowany blok z siodelkami) i strunociag
        for (y0, y1, x, br) in ((0.245, 0.305, 0.125, 0.55), (0.345, 0.385, 0.13, 0.50)) if kind == 'strat' else ((0.20, 0.25, 0.115, 0.55), (0.02, 0.05, 0.0, 0.0)):
            if x <= 0: continue
            m = mask(poly=[T(-x, y0), T(x, y0), T(x, y1), T(-x, y1)])
            put(m, br*(0.45+0.9*np.clip(emboss(m, 1.6, 1.2)*1.5+0.35+0.3*np.sin(lx*190), -0.3, 1.1)))
        # galki i przelacznik
        for (kx, ky) in (((0.22, 0.30), (0.29, 0.14)) if kind == 'strat' else ((0.30, 0.34), (0.37, 0.44))):
            qx, qy = T(kx, ky); kr = 0.048*unit; r = np.sqrt((xx-qx)**2+(yy-qy)**2)/kr; km = np.clip((1-r)*kr/1.5, 0, 1)
            sh2 = np.clip((1-np.sqrt((xx-qx-0.4*kr)**2+(yy-qy-0.4*kr)**2)/(1.25*kr))*3, 0, 1); Lg *= (1-0.5*sh2*(1-km))
            put(km, 0.16+0.55*np.exp(-(((xx-qx+0.35*kr)/(0.42*kr))**2+((yy-qy+0.40*kr)/(0.36*kr))**2))+0.10*np.exp(-((r-0.85)/0.10)**2))
        Lb = L*(1-bm)+Lg*bm
        # gryf: podstrunnica, progi, znaczniki, lamowka
        fb = 0.055+0.03*_noise((h, w), 2, sd+5)+0.05*np.clip(emboss(nm, 1.5, 1.2), 0, 1)
        y = neck_y+0.22; step = 0.030
        while y > neck_y-nl:
            wn = nw0+(nw1-nw0)*((neck_y+0.24-y)/(nl+0.24)); fr = mask(line=[T(-wn, y), T(wn, y)], width=max(1.0, 0.0065*unit)); fb = fb*(1-fr*0.8)+(0.33+0.12*np.sin(lx*60))*fr*0.8; y -= step; step *= 1.0595
        for iy in (neck_y+0.115, neck_y-0.02, neck_y-0.21, neck_y-0.39):
            qx, qy = T(0, iy); fb += 0.30*np.exp(-(((xx-qx)**2+(yy-qy)**2)/(0.014*unit)**2))
        Lb = Lb*(1-nm)+fb*nm
        # struny: od strunociagu po gryfie w gore
        ys = (0.365 if kind == 'strat' else 0.225)
        for i in range(6):
            x0 = (-0.065+i*0.026); x1 = x0*0.62; sm = mask(line=[T(x0, ys), T(x1, neck_y-nl)], width=max(0.8, (0.0075-0.0008*i)*unit))
            Lb = Lb*(1-sm*0.6)+(0.50+0.30*np.sin(ly*23+i))*sm*0.6
        L = Lb
    guitar(0.350*w, 0.652*h, 0.268*h, math.radians(13), 'strat', 'black', 101)
    guitar(0.740*w, 0.640*h, 0.285*h, math.radians(-9), 'v', 'ivory', 202)
    # ---------- "aparat": winieta, ziarno, lekki kontrast
    L *= 0.55+0.45*np.exp(-(((xx-0.50*w)/(0.80*w))**4+((yy-0.58*h)/(0.62*h))**4))
    L = np.clip(L, 0, 1.4); L = L/(1+0.35*L)*1.35                                            # miekkie przepalenia
    L += (np.random.RandomState(seed).rand(h, w).astype(np.float32)-0.5)*0.035
    return np.clip(L, 0, 1)

if __name__ == '__main__':
    import sys
    a = gear_scene(800, 880); Image.fromarray((np.clip(a**0.8, 0, 1)*255).astype(np.uint8)).save(sys.argv[1])
