# Ekran powitalny NAPIERDALATOR - Eltronus: rzezba autora postarzona (pekniecia, ubytki) i wydrukowana grubym rastrem gazetowym,
# styl kserowanego zina z lat 90., kolory granatowo-czarne. Uzycie: python3 splash.py <zdjecie> <wersja> <wyjscie.png>
import sys, math, random, os
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageOps
src, ver, out = sys.argv[1], sys.argv[2], sys.argv[3]
W, H, S = 720, 440, 2                      # rozmiar koncowy, liczymy w 2x
random.seed(1990); np.random.seed(1990)
im = Image.open(src).convert('L')
# kadr: popiersie
w0, h0 = im.size; box = (int(w0*0.06), int(h0*0.05), int(w0*0.94), int(h0*0.90)); im = im.crop(box)
ph = H*S; pw = int(im.size[0]*ph/im.size[1]); im = im.resize((pw, ph), Image.LANCZOS)
im = ImageOps.autocontrast(im, cutoff=1)
a = np.asarray(im).astype(np.float32)/255.0
# --- zab czasu: wzery, plamy, pekniecia, ubytki
def blobs(shape, scale, seed):
    rs = np.random.RandomState(seed); small = rs.rand(shape[0]//scale+2, shape[1]//scale+2).astype(np.float32)
    return np.asarray(Image.fromarray((small*255).astype(np.uint8)).resize((shape[1], shape[0]), Image.BICUBIC)).astype(np.float32)/255.0
n1 = blobs(a.shape, 90, 1); n2 = blobs(a.shape, 28, 2); n3 = blobs(a.shape, 7, 3)
stain = np.clip((n1*0.6+n2*0.4-0.5)*2.2, 0, 1)
a = a*(1-0.26*stain)                                                    # zacieki, brud
pit = (n3*0.6+n2*0.4) > 0.74; a = np.where(pit, a*0.62, a)               # wzery w kamieniu
chip = (n1*0.45+n2*0.55) > 0.72; a = np.where(chip, a*0.28+0.03, a)      # odpryski / ubytki
img = Image.fromarray((np.clip(a,0,1)*255).astype(np.uint8)); d = ImageDraw.Draw(img)
def crack(x, y, ang, length, width):
    pts = [(x, y)]
    for i in range(length):
        ang += random.uniform(-0.45, 0.45); x += math.cos(ang)*random.uniform(5, 11); y += math.sin(ang)*random.uniform(5, 11); pts.append((x, y))
        if random.random() < 0.07 and width > 1: crack(x, y, ang+random.choice([-1, 1])*random.uniform(0.5, 1.1), length//3, max(1, width-1))
    d.line(pts, fill=8, width=width); d.line([(px+width, py+1) for px, py in pts], fill=150, width=1)
for (fx, fy, ang, ln, wd) in [(0.48, 0.02, 1.45, 46, 4), (0.30, 0.30, 0.6, 30, 3), (0.72, 0.42, 2.3, 34, 3), (0.20, 0.62, -0.3, 40, 4), (0.62, 0.70, 1.9, 26, 3), (0.50, 0.50, 1.2, 18, 2)]:
    crack(pw*fx, ph*fy, ang, ln, wd*S//2+1)
a = np.asarray(img.filter(ImageFilter.GaussianBlur(0.8))).astype(np.float32)/255.0
a = np.clip((a-0.45)*1.45+0.56, 0, 1)                                     # mocny kontrast jak na ksero
# --- gruby raster gazetowy (punkty na siatce obroconej o 45 stopni)
cell = 7.4
yy, xx = np.mgrid[0:a.shape[0], 0:a.shape[1]].astype(np.float32)
c, s = math.cos(math.radians(45)), math.sin(math.radians(45))
u = (xx*c+yy*s)/cell; v = (-xx*s+yy*c)/cell
du = u-np.floor(u)-0.5; dv = v-np.floor(v)-0.5; dist = np.sqrt(du*du+dv*dv)
dark = 1.0-np.asarray(Image.fromarray((a*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(2.0))).astype(np.float32)/255.0
rad = np.sqrt(np.clip(dark, 0, 1))*0.72
dots = np.clip((rad-dist)*cell*0.9+0.5, 0, 1)                           # 1 = farba
def F(name, size):
    for p in ['/usr/share/fonts/truetype/bebas-neue/BebasNeue-Bold.ttf', '/usr/share/fonts/truetype/bebas-neue/BebasNeue-Regular.ttf']:
        if name == 'bebas':
            try: return ImageFont.truetype(p, size)
            except Exception: pass
    for p in ['/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf', '/usr/share/fonts/truetype/freefont/FreeMonoBold.ttf']:
        try: return ImageFont.truetype(p, size)
        except Exception: pass
    return ImageFont.load_default()
import glob
bb = [p for p in glob.glob('/usr/share/fonts/**/*ebas*', recursive=True)]
def FB(size):
    for p in sorted(bb, key=lambda q: ('Bold' not in q, q)):
        try: return ImageFont.truetype(p, size)
        except Exception: pass
    return F('mono', size)
# --- kartka z ksero: zniszczony, podarty papier, lezy krzywo na tle i rzuca cien (bez zadnej ramki)
ink = np.array([6, 10, 28], np.float32); paper = np.array([196, 214, 240], np.float32); navy = np.array([14, 30, 84], np.float32)
def make_sheet():
    hh, ww = dots.shape; ww = min(ww, int(W*S*0.47)); sub = dots[:, :ww].copy()
    # smugi tonera (pionowe pasy jak z zuzytego ksero) i pieprz
    streak = blobs((1, ww), 9, 21)[0]; sub = np.clip(sub+np.clip(streak-0.80, 0, 1)[None, :]*1.6*(np.random.rand(hh, ww) > 0.35), 0, 1)
    sub = np.where(np.random.rand(hh, ww) > 0.9965, 1.0, sub)
    # papier: pozolkle/brudne plamy, zagniecenia (zalamania swiatla), slad zlozenia na cztery
    tone = 1.0-0.16*np.clip((blobs((hh, ww), 60, 31)-0.45)*2.5, 0, 1)-0.07*blobs((hh, ww), 5, 32)
    yy2, xx2 = np.mgrid[0:hh, 0:ww].astype(np.float32)
    for k in range(9):
        ang = random.uniform(0, math.pi); off = random.uniform(0.15, 0.85)*(ww*abs(math.cos(ang))+hh*abs(math.sin(ang)))
        dline = xx2*math.cos(ang)+yy2*math.sin(ang)-off; tone += np.where(dline > 0, 0.05, -0.05)*np.exp(-np.abs(dline)/(5.0*S))*random.uniform(0.6, 1.3)
    for pos, ax in [(hh*0.51, 0), (ww*0.49, 1)]:
        dl = (yy2-pos) if ax == 0 else (xx2-pos); tone += np.where(dl > 0, 0.07, -0.09)*np.exp(-np.abs(dl)/(3.0*S)); sub = np.where((np.abs(dl) < 1.2*S) & (np.random.rand(hh, ww) > 0.55), sub*0.25, sub)
    col = paper[None, None, :]*np.clip(tone, 0.55, 1.08)[:, :, None]; col = col*(1-sub[:, :, None])+ink[None, None, :]*sub[:, :, None]
    t = Image.fromarray(np.clip(col, 0, 255).astype(np.uint8)); dd = ImageDraw.Draw(t)
    col = np.asarray(t).astype(np.float32)
    # podarte brzegi: grube szarpniecia + drobne wloski, urwany rog, naddarcie z boku
    def edge(n, sc, seed, amp): return blobs((1, n), sc, seed)[0]*amp
    L = 6*S+edge(hh, 20, 41, 14*S)+edge(hh, 3, 42, 4*S); R = ww-6*S-edge(hh, 16, 43, 18*S)-edge(hh, 3, 44, 4*S)
    T = 6*S+edge(ww, 18, 45, 12*S)+edge(ww, 3, 46, 4*S); Bm = hh-6*S-edge(ww, 22, 47, 16*S)-edge(ww, 3, 48, 4*S)
    m = (xx2 > L[:, None]) & (xx2 < R[:, None]) & (yy2 > T[None, :]) & (yy2 < Bm[None, :])
    m &= ((ww-xx2)+yy2) > 46*S+edge(hh, 4, 49, 10*S)[:, None]                        # urwany prawy gorny rog
    m &= (xx2+(hh-yy2)*1.3) > 30*S+edge(hh, 4, 50, 8*S)[:, None]                       # nadgryziony lewy dolny rog
    tear = np.abs(yy2-hh*0.33-(ww-xx2)*0.35) < (2.2*S*np.clip((xx2-ww*0.72)/(ww*0.28), 0, 1)); m &= ~tear   # naddarcie od prawej krawedzi
    alpha = np.asarray(Image.fromarray((m*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.7))).astype(np.float32)
    # jasne wlokna papieru na samym rozdarciu
    inner = np.asarray(Image.fromarray((m*255).astype(np.uint8)).filter(ImageFilter.MinFilter(2*S+1))).astype(np.float32)/255.0
    rim = (alpha/255.0)*(1-inner); col = col*(1-rim[:, :, None])+np.array([232, 238, 248], np.float32)[None, None, :]*rim[:, :, None]
    # kartka wyjeta z ognia: brzegi wypalone dookola (nierowne jezory), zweglony rant, przypalony papier, dziury po iskrach
    de = np.minimum(np.minimum(xx2, ww-xx2), np.minimum(yy2, hh-yy2))
    bite = 3*S+blobs((hh, ww), 70, 61)*26*S+blobs((hh, ww), 22, 62)*13*S+blobs((hh, ww), 6, 63)*5*S
    depth = de-bite                                                                    # >0 = papier ocalal
    holes = (blobs((hh, ww), 14, 64)*0.6+blobs((hh, ww), 5, 65)*0.4) > (0.84+0.12*np.clip(de/(90.0*S), 0, 1))
    hole_d = np.asarray(Image.fromarray((holes*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(3*S))).astype(np.float32)/255.0
    depth = np.minimum(depth, (0.32-hole_d)*60*S)
    m = m & (depth > 0)
    alpha = np.asarray(Image.fromarray((m*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8))).astype(np.float32)
    col = col*0.80+navy[None, None, :]*0.20*(col.mean(axis=2, keepdims=True)/255.0+0.35)   # lekko wtopiona w granat
    scorch = np.clip(1.0-depth/(30.0*S), 0, 1)**1.8                                     # przypalenie: ciemnieje ku brzegowi
    col = col*(1-0.78*scorch[:, :, None])+np.array([30, 30, 44], np.float32)[None, None, :]*0.5*scorch[:, :, None]
    char = np.clip(1.0-depth/(6.0*S), 0, 1)**1.3                                             # zweglony rant
    col = col*(1-char[:, :, None])+np.array([5, 5, 9], np.float32)[None, None, :]*char[:, :, None]
    ashrim = np.clip(1.0-np.abs(depth-2.0*S)/(1.6*S), 0, 1)*(blobs((hh, ww), 3, 66) > 0.55)  # siwy popiol na samej krawedzi
    col = col*(1-0.7*ashrim[:, :, None])+np.array([150, 160, 182], np.float32)[None, None, :]*0.7*ashrim[:, :, None]
    return Image.fromarray(np.dstack([np.clip(col, 0, 255), alpha]).astype(np.uint8), 'RGBA').rotate(-3.5, resample=Image.BICUBIC, expand=True)
def lay(bg, sheet, x, y):
    al = sheet.split()[3]; sh = Image.new('RGBA', bg.size, (0, 0, 0, 0)); blk = Image.new('RGBA', sheet.size, (0, 0, 4, 255)); blk.putalpha(al.point(lambda v: int(v*0.45)))
    sh.paste(blk, (x+7*S, y+9*S), blk); sh = sh.filter(ImageFilter.GaussianBlur(5*S)); bg = Image.alpha_composite(bg.convert('RGBA'), sh); bg.paste(sheet, (x, y), sheet); return bg.convert('RGB')
sheet = make_sheet(); sc = (H*S*0.98)/sheet.size[1]; sheet = sheet.resize((int(sheet.size[0]*sc), int(sheet.size[1]*sc)), Image.LANCZOS)
canvas = np.zeros((H*S, W*S, 3), np.float32); canvas[:] = ink
gy, gx = np.mgrid[0:H*S, 0:W*S].astype(np.float32); glow = np.exp(-(((gx-W*S*0.30)/(W*S*0.45))**2+((gy-H*S*0.5)/(H*S*0.7))**2))
canvas += (navy-ink)[None, None, :]*glow[:, :, None]*0.9
x0 = int(4*S); x1 = x0+sheet.size[0]-int(6*S)
# tlo z prawej: koncert z lat 80. (rysowany, same sylwetki bez twarzy): swiatla, dym, kapela z gitarami, perkusja, piece, publika
def concert():
    ws, hs = W*S, H*S; rr = random.Random(1987)
    Lg = Image.new('L', (ws, hs), 0); dl = ImageDraw.Draw(Lg)
    for cx, sp, br in [(0.50, 0.10, 120), (0.62, -0.06, 170), (0.74, 0.03, 200), (0.86, -0.09, 150), (0.96, 0.05, 110), (0.68, 0.16, 90)]:
        x_top = cx*ws; x_bot = (cx+sp)*ws; wb = rr.uniform(34, 60)*S
        dl.polygon([(x_top-3*S, 0), (x_top+3*S, 0), (x_bot+wb, hs*0.80), (x_bot-wb, hs*0.80)], fill=br)
    Lg = np.asarray(Lg.filter(ImageFilter.GaussianBlur(9*S))).astype(np.float32)/255.0
    smoke = np.clip(blobs((hs, ws), 60, 81)*0.7+blobs((hs, ws), 18, 82)*0.3, 0, 1)
    band = np.exp(-((gy-hs*0.60)/(hs*0.22))**2)                                         # jasna mgla za kapela
    light = np.clip(Lg*(0.55+0.6*smoke)+band*smoke*0.75, 0, 1)
    M = Image.new('L', (ws, hs), 0); d2 = ImageDraw.Draw(M); fl_y = hs*0.76
    def amp(x, w, h):                                                                  # sciana piecow
        d2.rectangle([x, fl_y-h, x+w, fl_y], fill=205)
    for x in (0.455, 0.525, 0.875, 0.945): amp(x*ws, 0.066*ws, hs*0.27)
    def player(cx, h, lean, gdir):
        u = h/100.0; top = fl_y-h; hx = cx+lean*1.6*u                                      # hx: glowa wysunieta (headbanging)
        sh = top+26*u; hip = top+58*u
        d2.polygon([(cx-13*u, sh), (cx+13*u, sh), (cx+7*u, hip), (cx-7*u, hip)], fill=255)                                             # szerokie barki, waski pas
        d2.polygon([(cx-7*u, hip-2*u), (cx+7*u, hip-2*u), (cx+6*u, hip+6*u), (cx-6*u, hip+6*u)], fill=255)                             # biodra
        for sgn in (-1, 1):                                                                                                         # nogi szeroko, ciezkie buty
            kx = cx+sgn*11*u; ky = hip+21*u; fx = cx+sgn*15*u
            d2.line([(cx+sgn*5*u, hip+2*u), (kx, ky)], fill=255, width=int(8*u)); d2.line([(kx, ky), (fx, fl_y-2*u)], fill=255, width=int(6.5*u))
            d2.polygon([(fx-5*u, fl_y-6*u), (fx+sgn*11*u, fl_y-4*u), (fx+sgn*11*u, fl_y), (fx-5*u, fl_y)], fill=255)
        d2.ellipse([hx-6.5*u, top+6*u, hx+6.5*u, top+22*u], fill=255)                                                                   # glowa
        d2.polygon([(hx-7*u, top+9*u), (hx+7*u, top+9*u), (hx+9*u+lean*0.5*u, top+30*u), (hx+4*u+lean*1.0*u, top+43*u), (hx-1*u+lean*0.6*u, top+34*u), (hx-6*u+lean*1.0*u, top+41*u), (hx-9*u+lean*0.5*u, top+29*u)], fill=255)  # wlosy lecace w dol
        d2.line([(cx, sh+1*u), (hx, top+20*u)], fill=255, width=int(7*u))                                                              # szyja
        # gitara V nisko na pasku, gryf skosnie w gore
        bx = cx-gdir*3*u; by = hip-3*u; nx = cx+gdir*40*u; ny = top+26*u
        d2.line([(bx, by), (nx, ny)], fill=255, width=int(3.4*u))
        d2.polygon([(nx-2*u, ny-2*u), (nx+gdir*9*u, ny-7*u), (nx+gdir*7*u, ny+2*u)], fill=255)                                          # glowka
        d2.polygon([(bx+gdir*8*u, by-9*u), (bx-gdir*24*u, by-10*u), (bx-gdir*9*u, by+2*u), (bx-gdir*18*u, by+19*u), (bx+gdir*10*u, by+3*u)], fill=255)  # korpus V
        d2.line([(cx+gdir*11*u, sh+3*u), (cx+gdir*20*u, sh+16*u)], fill=255, width=int(5*u)); d2.line([(cx+gdir*20*u, sh+16*u), (cx+gdir*26*u, top+37*u)], fill=255, width=int(4.5*u))  # reka na gryfie
        d2.line([(cx-gdir*11*u, sh+3*u), (cx-gdir*15*u, sh+18*u)], fill=255, width=int(5*u)); d2.line([(cx-gdir*15*u, sh+18*u), (bx-gdir*2*u, by-2*u)], fill=255, width=int(4.5*u))    # reka kostkujaca
    # perkusja z tylu, na podescie
    dx = 0.70*ws; dy = fl_y-hs*0.10
    d2.rectangle([dx-0.075*ws, dy, dx+0.075*ws, fl_y], fill=215)
    d2.ellipse([dx-0.034*ws, dy-0.10*hs, dx+0.034*ws, dy+0.015*hs], fill=235)                                                        # jedna duza centrala
    for ox in (-0.058, 0.058): d2.rectangle([dx+ox*ws-0.016*ws, dy-0.075*hs, dx+ox*ws+0.016*ws, dy], fill=235)                        # kotly po bokach
    for ox in (-0.022, 0.022): d2.rectangle([dx+ox*ws-0.014*ws, dy-0.135*hs, dx+ox*ws+0.014*ws, dy-0.10*hs], fill=235)                # tomy
    for ox, oy, rw in ((-0.075, -0.20, 0.028), (0.078, -0.21, 0.03), (-0.045, -0.245, 0.02), (0.05, -0.24, 0.02)):
        d2.ellipse([dx+ox*ws-rw*ws, dy+oy*hs-3*S, dx+ox*ws+rw*ws, dy+oy*hs+3*S], fill=235); d2.line([(dx+ox*ws, dy+oy*hs), (dx+ox*ws, dy)], fill=225, width=2*S)  # talerze na statywach
    d2.ellipse([dx-0.012*ws, dy-0.235*hs, dx+0.012*ws, dy-0.185*hs], fill=235)                                                        # perkusista: glowa, barki, rece z palkami
    d2.polygon([(dx-0.03*ws, dy-0.18*hs), (dx+0.03*ws, dy-0.18*hs), (dx+0.02*ws, dy-0.12*hs), (dx-0.02*ws, dy-0.12*hs)], fill=235)
    d2.line([(dx-0.028*ws, dy-0.175*hs), (dx-0.05*ws, dy-0.22*hs), (dx-0.066*ws, dy-0.27*hs)], fill=235, width=3*S); d2.line([(dx+0.028*ws, dy-0.175*hs), (dx+0.052*ws, dy-0.16*hs), (dx+0.07*ws, dy-0.20*hs)], fill=235, width=3*S)
    player(0.575*ws, hs*0.40, -4, 1); player(0.825*ws, hs*0.41, 4, -1); player(0.95*ws, hs*0.36, -3, -1)
    d2.rectangle([0.44*ws, fl_y, ws, fl_y+5*S], fill=255)                                                                             # krawedz sceny
    # publika: glowy, rece w gorze, rogi
    for k in range(64):
        px = rr.uniform(0.43, 1.02)*ws; py = hs*rr.uniform(0.90, 1.03); r0 = rr.uniform(9, 15)*S
        d2.ellipse([px-r0, py-r0, px+r0, py+r0*1.3], fill=255); d2.polygon([(px-r0*1.25, py-r0*0.4), (px+r0*1.25, py-r0*0.4), (px+r0*1.9, hs), (px-r0*1.9, hs)], fill=255)
        if rr.random() < 0.55:
            ax = px+rr.uniform(-10, 10)*S; ay = py-rr.uniform(34, 70)*S; hx = ax+rr.uniform(-9, 9)*S
            d2.line([(px+rr.choice((-1, 1))*r0, py), (hx, ay)], fill=255, width=int(5*S)); d2.ellipse([hx-5*S, ay-6*S, hx+5*S, ay+5*S], fill=255)
            if rr.random() < 0.6: d2.line([(hx-3*S, ay-3*S), (hx-5*S, ay-15*S)], fill=255, width=int(2.4*S)); d2.line([(hx+3*S, ay-3*S), (hx+5*S, ay-15*S)], fill=255, width=int(2.4*S))
    M = np.asarray(M.filter(ImageFilter.GaussianBlur(1.1*S))).astype(np.float32)/255.0
    # ziarno jak z odbitki: gruby raster
    cell2 = 5.0*S; uu = (gx*0.8+gy*0.6)/cell2; vv = (-gx*0.6+gy*0.8)/cell2; dd2 = np.sqrt((uu-np.floor(uu)-0.5)**2+(vv-np.floor(vv)-0.5)**2)
    val = np.clip(light*(1-M*0.93)+0.05*(1-M), 0, 1); ht = np.clip((np.sqrt(val)*0.74-dd2)*cell2*0.7+0.5, 0, 1)
    img = val*0.55+ht*val*0.6
    # widac tylko z prawej, przechodzi miekko w kartke i w ciemne brzegi
    win = np.clip((gx-(x1-40*S))/(150.0*S), 0, 1)**1.3*np.clip((ws-gx)/(60.0*S)+0.55, 0, 1)*np.clip(gy/(50.0*S)+0.5, 0, 1)
    return img*win
# tlo z prawej: sprzet przed koncertem - dwie gitary oparte o paczki (gear.py), jak zdjecie w zimnym swietle
from roman import roman_scene                                                          # rzymskie cesarstwo: marmur, kolumny, wieniec laurowy, meander
SK = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'czaszka.png'); FULL = os.path.exists(SK)
if FULL:                                                                                # 1.6.14: grafika autora (czaszka) + rzezba polaczone w jedno tlo na calym ekranie (podwojna ekspozycja)
    cw_, ch_ = W*S, H*S
    sk = ImageOps.autocontrast(Image.open(SK).convert('L'), cutoff=0.5); sw, sh = sk.size; skw = int(sw*ch_/sh)
    sk = sk.resize((skw, ch_), Image.LANCZOS).filter(ImageFilter.UnsharpMask(radius=2*S, percent=70, threshold=2))
    left = int(np.clip(skw*0.53-cw_*0.45, 0, skw-cw_)); skA = np.asarray(sk.crop((left, 0, left+cw_, ch_))).astype(np.float32)/255.0
    bu = ImageOps.autocontrast(Image.open(src).convert('L').crop(box), cutoff=1); bh = int(ch_*1.02); bw = int(bu.size[0]*bh/bu.size[1]); bu = bu.resize((bw, bh), Image.LANCZOS)
    buA = np.zeros((ch_, cw_), np.float32); bx = int(-bw*0.08); by = -int(ch_*0.01)
    sx0, sx1 = max(0, bx), min(cw_, bx+bw); sy1 = min(ch_, by+bh); buA[0:sy1, sx0:sx1] = (np.asarray(bu).astype(np.float32)/255.0)[-by:-by+sy1, sx0-bx:sx1-bx]
    bm = np.clip(1.0-(gx-(bx+bw*0.62))/(bw*0.42), 0, 1)**1.4*np.clip(1.0-(gy-ch_*0.88)/(ch_*0.14), 0, 1)      # rzezba miekko przechodzi w czaszke
    bmix = np.clip((buA-0.10)/0.9, 0, 1)**1.1*bm
    gl = 1.0-(1.0-skA*(0.62+0.20*(1-bm)))*(1.0-bmix*0.92)                               # "screen": jasne partie obu obrazow sie sumuja
    xr = W*S*0.47; txt = np.clip((gx-xr)/(40.0*S), 0, 1)                                 # pod napisami ciemniej, zeby byly czytelne
    band = np.clip((gy/ch_-0.47)/0.05, 0, 1)*np.clip((0.80-gy/ch_)/0.05, 0, 1)
    gl *= 1.0-txt*(0.66-0.30*band)
else:
    gx0 = max(0, x1-70*S); gl = np.zeros((H*S, W*S), np.float32); gl[:, gx0:] = roman_scene(W*S-gx0, H*S)
gwin = np.ones_like(gx) if FULL else np.clip((gx-(x1-46*S))/(90.0*S), 0, 1)**1.2
if not FULL: gl *= 0.50+0.50*np.clip((gy-H*S*0.40)/(H*S*0.12), 0, 1)                                 # pod napisami u gory ciemniej, zeby byly czytelne
duo = np.zeros((H*S, W*S, 3), np.float32)                                              # dwukolorowa odbitka: czern -> granat -> blekit -> prawie biel
for c, (c0, c1, c2, c3) in enumerate(((3, 12, 60, 205), (6, 34, 120, 226), (16, 96, 235, 255))):
    duo[:, :, c] = np.interp(gl, [0.0, 0.18, 0.55, 1.0], [c0, c1, c2, c3])
canvas = canvas*(1-gwin[:, :, None])+duo*gwin[:, :, None]
if not FULL: canvas = np.asarray(lay(Image.fromarray(np.clip(canvas, 0, 255).astype(np.uint8)), sheet, x0, int(H*S*0.01))).astype(np.float32)
# osobny obrazek samej kartki (okna "O wtyczce", zgloszenie bledu): na jednolitym tle okna
if len(sys.argv) > 4:
    pb = Image.new('RGB', (sheet.size[0]+24*S, sheet.size[1]+24*S), (4, 6, 14)); pb = lay(pb, sheet, 8*S, 6*S); pb.resize((pb.size[0]//S, pb.size[1]//S), Image.LANCZOS).save(sys.argv[4], quality=90)
# rozsypany popiol: platki i pyl, najgesciej przy kartce i u dolu
ys, xs = H*S, W*S; near = np.exp(-np.clip(gx-x1+34*S, 0, None)/(38.0*S))*(0.30+0.70*(gy/ys)**1.5)+0.6*np.exp(-(ys-gy)/(20.0*S))*np.exp(-np.clip(gx-x1, 0, None)/(70.0*S))
dust = (np.random.rand(ys, xs) < 0.020*near); canvas[dust] = canvas[dust]*0.4+np.array([120, 130, 152], np.float32)*0.6
fl = Image.new('L', (xs, ys), 0); fd = ImageDraw.Draw(fl); rr = random.Random(77)
for k in range(900):
    px = rr.uniform(0, xs); py = rr.uniform(0, ys)
    if rr.random() > float(near[int(py), int(px)])*1.15: continue
    r1 = rr.uniform(1.0, 4.2)*S; r2 = r1*rr.uniform(0.35, 0.9); fd.ellipse([px-r1, py-r2, px+r1, py+r2], fill=rr.randint(90, 255))
fl = np.asarray(fl.filter(ImageFilter.GaussianBlur(0.6))).astype(np.float32)/255.0
tint = np.where(blobs((ys, xs), 4, 71) > 0.5, 1.0, 0.12)[:, :, None]                    # czesc platkow siwa, czesc zweglona
canvas = canvas*(1-fl[:, :, None]*0.85)+np.array([138, 148, 170], np.float32)[None, None, :]*tint*fl[:, :, None]*0.85
noise = np.random.rand(H*S, W*S).astype(np.float32); canvas *= (0.90+0.2*noise)[:, :, None]
speck = np.random.rand(H*S, W*S) > 0.9985; canvas[speck] = paper*0.8

import os
V = 0                                   # (dawne warianty tla 1-3 zostawione do prob; 0 = samo zdjecie sprzetu)
if False: V = 2                         # wybrany wariant: gotyk z ksiezycem (1 = snopy swiatla, 3 = rysy i zacieki; zostawione do prob)
FD = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'fonts', ''); TF = 'PirataOne-Regular.ttf'; VT = 2   # kroj Pirata One (licencja OFL)
tx = x1+int(10*S); P = tuple(int(v) for v in paper); B = (70, 140, 255); R = W*S-22*S
ys, xs = H*S, W*S
# --- klimat: ciemniej, mgla, swiatla
vg = 1-0.75*np.clip((((gx-xs*0.5)/(xs*0.5))**2+((gy-ys*0.5)/(ys*0.5))**2), 0, 1.4)**1.5
canvas *= np.clip(vg, 0.30, 1)[:, :, None]
fog = blobs((ys, xs), 90, 5)*0.6+blobs((ys, xs), 34, 6)*0.4
rightm = np.clip((gx-x1)/(80.0*S), 0, 1)
if V == 1:   # snopy zimnego swiatla ze sceny + dym
    for (ox, ang, wd, st) in ((0.62, 0.32, 0.05, 0.50), (0.80, -0.10, 0.045, 0.60), (0.96, -0.42, 0.05, 0.45)):
        dxb = (gx-xs*ox)-(gy+ys*0.05)*math.tan(ang); beam = np.exp(-(dxb/(xs*wd*(0.35+gy/ys)))**2)*np.clip(1.1-gy/ys*0.75, 0, 1)
        canvas += np.array([40, 96, 230], np.float32)[None, None, :]*(beam*st*rightm)[:, :, None]
    canvas += np.array([30, 60, 140], np.float32)[None, None, :]*(fog*np.clip((gy/ys-0.45)*1.6, 0, 1)*rightm*0.55)[:, :, None]
elif V == 2: # ksiezyc za napisem, mgla cmentarna
    mx, my, mr = xs*0.83, ys*0.50, ys*0.26; dm = np.sqrt((gx-mx)**2+(gy-my)**2)
    moon = np.clip(1-(dm-mr)/(3.0*S), 0, 1)*(0.55+0.45*blobs((ys, xs), 26, 9)); halo = np.exp(-np.clip(dm-mr, 0, None)/(60.0*S))
    canvas += np.array([70, 110, 200], np.float32)[None, None, :]*(moon*0.34*rightm)[:, :, None]+np.array([24, 52, 130], np.float32)[None, None, :]*(halo*0.6*rightm)[:, :, None]
    canvas += np.array([60, 90, 160], np.float32)[None, None, :]*(fog*np.clip((gy/ys-0.52)*2.2, 0, 1)*0.75)[:, :, None]*np.clip((gx-x1+60*S)/(60.0*S), 0, 1)[:, :, None]
elif V == 3: # rzeznia: zimna stal, rysy, zacieki
    canvas *= (0.62+0.5*blobs((ys, xs), 50, 12))[:, :, None]
    sl = Image.new('L', (xs, ys), 0); sd = ImageDraw.Draw(sl); r3 = random.Random(13)
    for k in range(150):
        px = r3.uniform(x1, xs); py = r3.uniform(0, ys); ln = r3.uniform(30, 260)*S; an = r3.gauss(1.15, 0.18)
        sd.line([(px, py), (px+math.cos(an)*ln, py+math.sin(an)*ln)], fill=r3.randint(40, 170), width=r3.choice((1, 1, 2, 3)))
    for k in range(26):                                                                  # zacieki splywajace z gory
        px = r3.uniform(x1+20*S, xs); ln = r3.uniform(40, 330)*S; w0 = r3.uniform(2, 6)*S
        sd.line([(px, 0), (px, ln)], fill=r3.randint(60, 140), width=int(w0)); sd.ellipse([px-w0, ln-w0, px+w0, ln+w0*1.6], fill=150)
    sl = np.asarray(sl.filter(ImageFilter.GaussianBlur(0.8))).astype(np.float32)/255.0
    canvas = canvas*(1-sl[:, :, None]*0.55)+np.array([60, 96, 180], np.float32)[None, None, :]*sl[:, :, None]*0.5
res = Image.fromarray(np.clip(canvas, 0, 255).astype(np.uint8))
# --- napisy: agresywny kroj, poswiata, zdarcie
def fitf(txt, maxw, start):
    sz = start
    while sz > 10:
        f = ImageFont.truetype(FD+TF, sz); b = f.getbbox(txt)
        if b[2]-b[0] <= maxw: return f, b
        sz -= 2
    return f, b
lay_t = Image.new('L', (xs, ys), 0); lay_b = Image.new('L', (xs, ys), 0); dt = ImageDraw.Draw(lay_t); db = ImageDraw.Draw(lay_b)
maxw = R-tx-16*S
f1, b1 = fitf("NAPIERDALATOR", maxw, 120*S); y1 = 34*S
dt.text((tx-b1[0], y1-b1[1]), "NAPIERDALATOR", font=f1, fill=255); h1 = b1[3]-b1[1]
dt.text((tx+(b1[2]-b1[0])+3*S, y1), "TM", font=F('mono', 10*S), fill=255)
yb = y1+h1+12*S
f2, b2 = fitf("ELTRONUS", maxw*(0.80 if VT != 2 else 0.62), 120*S); y2 = yb+14*S
db.text((tx-b2[0], y2-b2[1]), "ELTRONUS", font=f2, fill=255); h2 = b2[3]-b2[1]
if VT == 3:                                                                               # krople z belki
    r4 = random.Random(5)
    for k in range(22):
        px = r4.uniform(tx+6*S, R-6*S); ln = r4.uniform(5, 30)*S; w0 = r4.uniform(1.2, 3.0)*S
        db.line([(px, yb+3*S), (px, yb+ln)], fill=255, width=int(w0*1.4)); db.ellipse([px-w0, yb+ln-w0, px+w0, yb+ln+w0*1.7], fill=255)
db.rectangle([tx, yb, R, yb+4*S], fill=255)
wear = np.clip((blobs((ys, xs), 3, 31)*0.5+blobs((ys, xs), 9, 32)*0.5-0.20)*6, 0, 1)       # zdarta farba
T = np.asarray(lay_t).astype(np.float32)/255.0*wear; Bm = np.asarray(lay_b).astype(np.float32)/255.0*wear
gl = np.asarray(Image.fromarray((np.clip(T+Bm, 0, 1)*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(9*S))).astype(np.float32)/255.0
shd = np.asarray(Image.fromarray((np.clip(T+Bm, 0, 1)*255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(2.5*S))).astype(np.float32)/255.0
arr = np.asarray(res).astype(np.float32)
arr = arr*(1-np.roll(np.roll(shd, 3*S, 0), 3*S, 1)[:, :, None]*0.8)                       # cien pod literami
arr += np.array([30, 80, 220], np.float32)[None, None, :]*gl[:, :, None]*0.9             # zimna poswiata
grad = (1.0-0.30*np.clip((gy-y1)/max(1, h1), 0, 1))[:, :, None]                          # litery: jasna gora, ciemniejszy dol
arr = arr*(1-T[:, :, None])+np.array(P, np.float32)[None, None, :]*grad*T[:, :, None]
arr = arr*(1-Bm[:, :, None])+np.array(B, np.float32)[None, None, :]*Bm[:, :, None]
res = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8)); d = ImageDraw.Draw(res)
yt = y2+h2+18*S
def RF(size, wght=600):                                                                 # 1.6.14: sredniowieczne pismo reczne (MedievalSharp, licencja OFL); dawniej Cinzel
    if os.path.exists(FD+'MedievalSharp.ttf'): return ImageFont.truetype(FD+'MedievalSharp.ttf', int(size*1.18))
    f = ImageFont.truetype(FD+'Cinzel.ttf', int(size))
    try: f.set_variation_by_axes([wght])
    except Exception: pass
    return f
def spaced(xy, txt, font, fill, sp):                                                    # napis z rozstrzelonymi literami, jak kuty w kamieniu
    x, y = xy
    for ch in txt: d.text((x, y), ch, font=font, fill=fill); x += d.textlength(ch, font=font)+sp
G = (214, 226, 250)
spaced((tx, yt-2*S), "Imperator Brzmienia Death Metalu", RF(13.5*S, 700), G, 0.9*S)
spaced((tx, yt+19*S), "Wzmacniacz · Pedalboard · Automat perkusyjny · Tabulatury", RF(9.2*S, 700), (156, 184, 236), 0.4*S)
if ver: spaced((tx, 344*S), "Wersja " + ver, RF(13*S, 700), P, 0.8*S)
spaced((tx, 366*S), "Underground od lat 80. · Anno MMXXVI · GNU GPL 3", RF(9.2*S, 700), (156, 184, 236), 0.4*S)
spaced((tx, 382*S), "Autor: Ron Cyanide / Fekalia Diabła · Zrobione w Polsce", RF(8.8*S, 700), (124, 152, 204), 0.3*S)
spaced((tx, 399*S), "Dedykowane Sękaczowi – mojemu zajebistemu druhowi i przyjacielowi", RF(8.8*S, 700), (166, 190, 236), 0.2*S)
spaced((tx, 415*S), "/ spoczywaj w pokoju", RF(8.8*S, 700), (166, 190, 236), 0.2*S)
# linie skanowania (monitor CRT)
arr = np.asarray(res).astype(np.float32); arr[::4*S//2] *= 0.90; res = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8))
res = res.resize((W, H), Image.LANCZOS); res.save(out)
