from lib import *
Q = float(sys.argv[1]) if len(sys.argv) > 1 else 1.0; SM = int(sys.argv[2]) if len(sys.argv) > 2 else 96
s = reset(int(800 * 2 * Q), int(836 * 2 * Q), 8.36, SM, False, 4.0, -4.18)
KEY = (1.0, 0.94, 0.86); BL = (0.12, 0.36, 1.0); F = '/home/user/eltronus/zrodla/dystrybucja/fonts/'
# swiatla: glowne z gory-lewej, niebieskie z prawej i zza sprzetu
area(-1.5, 3.5, 9, 6, 2.6, 2300, KEY, (4, -3.5, 0)); area(10.5, -5, 6, 1.2, 7, 260, (0.35, 0.55, 1.0), (4, -4.2, 0)); area(4, 2.5, 3.2, 8, 0.7, 240, (0.85, 0.91, 1), (4, -2, 0)); area(-3, -6, 4, 0.8, 5, 170, (0.75, 0.86, 1), (4, -5, 0))
TOL = tolex(); BLK = M('blk', (0.008, 0.009, 0.013), 0.2, 0.38).m; DARK = M('dark', (0.003, 0.003, 0.005), 0, 0.7).m
FACE = brushed('face', (0.045, 0.050, 0.066), 0.36, (0.35, 55, 1), 0.10); PAN = brushed('pan', (0.115, 0.125, 0.155), 0.34, (0.35, 55, 1), 0.11); PLATE = brushed('plate', (0.52, 0.55, 0.62), 0.28, (0.3, 60, 1), 0.08, 0.5, 0.55); NAVY = brushed('navy', (0.045, 0.075, 0.17), 0.33, (0.35, 55, 1), 0.10)
CHR = M('chr', (0.80, 0.83, 0.90), 1.0, 0.13).m; STEEL = M('st', (0.42, 0.45, 0.52), 1.0, 0.24).m; GLOW = emit('glow', (0.05, 0.25, 1.0), 4.0); GLOW2 = emit('glow2', (0.05, 0.25, 1.0), 1.3); LET = M('let', (0.86, 0.88, 0.93), 0.35, 0.30, Coat_Weight=0.4, Coat_Roughness=0.1).m
# sciana: ciemne, olejowane deski
W = M('wall', (0.02, 0.02, 0.03), 0, 0.42, Coat_Weight=0.15, Coat_Roughness=0.35); n = W.noise((0.9, 9, 1), 2.4, 8); W.ramp(n, [(0.28, (0.010, 0.010, 0.014)), (0.5, (0.030, 0.026, 0.028)), (0.75, (0.060, 0.050, 0.050))], 'Base Color'); W.bump(n, 0.25, 0.03)
for k in range(12): rbox(-20, 86 + k * 66, 840, 65, -1.2, -0.72 + 0.012 * ((k * 7) % 3), 1.5, 1.2, W.m, 2)
# gorny pasek
rbox(-10, -10, 820, 96, -0.2, 0.18, 2, 1.5, NAVY); rbox(-10, 86.5, 820, 1.2, -0.2, 0.17, 0.2, 0, GLOW2)
# ================= GLOWA (20,104,760,228)
HX, HY, HW, HH = 20, 104, 760, 228
body = rbox(HX, HY, HW, HH, -0.6, 0.62, 9, 6, TOL); cut(body, HX + 15, HY + 14, HW - 30, HH - 28, 0.18, 1.0, 4)
rbox(HX + 14, HY + 13, HW - 28, HH - 26, 0.0, 0.20, 3, 0.4, DARK)
for (x, y, w, h) in ((HX + 15, HY + 14, HW - 30, 2.2), (HX + 15, HY + HH - 16.2, HW - 30, 2.2), (HX + 15, HY + 14, 2.2, HH - 28), (HX + HW - 17.2, HY + 14, 2.2, HH - 28)): rbox(x, y, w, h, 0.1, 0.66, 0.8, 0.7, CHR, 3)      # srebrna wypustka
face = rbox(HX + 18, HY + 17, HW - 36, HH - 34, 0.1, 0.30, 3, 0.8, FACE)
VX, VY, VW, VH = 592, HY + 21, 84, 37
cut(face, VX, VY, VW, VH, 0.24, 0.5, 2)
for i in (0, 1): cut(face, 696 + 34 * i, HY + 24, 22, 32, 0.1, 0.5, 2)
cut(face, HX + HW - 20 - 160 + 7, HY + 77, 56, 132, 0.12, 0.5, 4)
for (x, y, a) in ((HX + 26, HY + 25, 20), (HX + HW - 26, HY + 25, 70), (HX + 26, HY + HH - 25, 50), (HX + HW - 26, HY + HH - 25, 8)): screw(x, y, 0.30, 3.4, STEEL, DARK, a)
# metalowe naroza
for cx in (0, 1):
    for cy in (0, 1):
        x = HX - 3 if cx == 0 else HX + HW - 31; y = HY - 3 if cy == 0 else HY + HH - 31
        c = rbox(x, y, 34, 34, -0.3, 0.69, 10, 5, STEEL); cut(c, x + (13 if cx == 0 else -12), y + (13 if cy == 0 else -12), 33, 33, 0.3, 1.2, 9)
        screw(x + (7 if cx == 0 else 27), y + (7 if cy == 0 else 27), 0.69, 2.9, CHR, DARK, 25 + 40 * cx + 70 * cy)
# uchwyt
rbox(HX + HW / 2 - 78, HY - 7, 156, 10, 0.1, 0.42, 4, 3, BLK); [rbox(HX + HW / 2 + q, HY - 8, 22, 12, 0.1, 0.47, 3, 2, CHR) for q in (-86, 64)]
# napis z chromu, podswietlony od tylu
text('NAPIERDALATOR', 'Bebas.ttf', 53, HX + 30, HY + 46.0, 0.345, 1.6, 0.30, LET, 'LEFT', 1.02)
text('NAPIERDALATOR', 'Bebas.ttf', 53, HX + 30, HY + 46.0, 0.315, 0.2, 0.30, GLOW, 'LEFT', 1.02)
rbox(HX + 24, HY + 71.2, HW - 48, 1.6, 0.29, 0.315, 0.3, 0, GLOW2)
# miernik
rbox(VX - 4, VY - 4, VW + 8, VH + 8, 0.29, 0.36, 4, 2, BLK); o = bpy.context.scene.collection.objects[-1]; cut(o, VX, VY, VW, VH, 0.2, 0.6, 2)
vf = M('vf', (0.03, 0.06, 0.14), 0, 0.6); vf.p.inputs['Emission Color'].default_value = (0.16, 0.42, 1.0, 1); vf.p.inputs['Emission Strength'].default_value = 0.5; rbox(VX - 1, VY - 1, VW + 2, VH + 2, 0.2, 0.25, 1, 0, vf.m)
# dwa klawisze: SIEC (swieci) i PIK (zgaszony, program zapala)
for i, lit in ((0, True), (1, False)):
    x = 696 + 34 * i; r_ = rbox(x - 2.5, HY + 21.5, 27, 37, 0.29, 0.35, 3, 1.4, BLK); cut(r_, x, HY + 24, 22, 32, 0.2, 0.6, 2)
    g = M('sw', (0.02, 0.10, 0.45) if lit else (0.006, 0.018, 0.075), 0, 0.16, Coat_Weight=1.0, Coat_Roughness=0.05)
    if lit: g.p.inputs['Emission Color'].default_value = (0.04, 0.24, 1, 1); g.p.inputs['Emission Strength'].default_value = 0.8
    k = rbox(x + 0.8, HY + 24.8, 20.4, 30.4, 0.1, 0.385, 2, 2.2, g.m); k.rotation_euler = (math.radians(0), 0, 0)
# ================= KOLUMNA (20,352,300,400)
CX, CY, CW, CH = 20, 352, 300, 400
cab = rbox(CX, CY, CW, CH, -0.6, 0.62, 9, 6, TOL); cut(cab, CX + 16, CY + 14, CW - 32, CH - 28, -0.3, 1.0, 4)
BAF = M('baf', (0.010, 0.011, 0.016), 0, 0.55); BAF.bump(BAF.noise((1, 1, 1), 60, 5), 0.25, 0.01); rbox(CX + 14, CY + 12, CW - 28, CH - 24, -0.3, -0.02, 1, 0, BAF.m)
for (x, y, w, h) in ((CX + 16, CY + 14, CW - 32, 2.2), (CX + 16, CY + CH - 16.2, CW - 32, 2.2), (CX + 16, CY + 14, 2.2, CH - 28), (CX + CW - 18.2, CY + 14, 2.2, CH - 28)): rbox(x, y, w, h, -0.1, 0.66, 0.8, 0.7, CHR, 3)
# ukryte paski LED w skrzyni
for (x, y, w, h) in ((CX + 20, CY + 57.5, CW - 40, 1.6), (CX + 20, CY + CH - 19.5, CW - 40, 1.4)): rbox(x, y, w, h, 0.02, 0.08, 0.4, 0, emit('ls', (0.06, 0.27, 1.0), 13.0))
rbox(CX + 18.5, CY + 16.5, CW - 37, 40, -0.1, 0.40, 2, 1.2, PLATE)
for (x, a) in ((CX + 24, 15), (CX + CW - 24, 60)): screw(x, CY + 36.5, 0.40, 2.6, CHR, DARK, a)
for cx in (0, 1):
    for cy in (0, 1):
        x = CX - 3 if cx == 0 else CX + CW - 31; y = CY - 3 if cy == 0 else CY + CH - 31
        c = rbox(x, y, 34, 34, -0.3, 0.69, 10, 5, STEEL); cut(c, x + (13 if cx == 0 else -12), y + (13 if cy == 0 else -12), 33, 33, 0.3, 1.2, 9)
        screw(x + (7 if cx == 0 else 27), y + (7 if cy == 0 else 27), 0.69, 2.9, CHR, DARK, 65 + 40 * cx + 20 * cy)
# ================= PANEL (336,352,444,400)
RX, RY, RW, RH = 336, 352, 444, 400
pan = rbox(RX, RY, RW, RH, -0.3, 0.40, 8, 3, PAN); cut(pan, RX + 11, RY + 247, RW - 22, RH - 258, 0.28, 0.6, 6)
rbox(RX + 8, RY + 243, RW - 16, RH - 250, 0.1, 0.30, 4, 0, DARK)
fr = rbox(RX + 8, RY + 244, RW - 16, RH - 252, 0.39, 0.46, 8, 2, BLK); cut(fr, RX + 12.5, RY + 248.5, RW - 25, RH - 261, 0.2, 0.8, 5)
for (x, y, a) in ((RX + 9.5, RY + 9.5, 35), (RX + RW - 9.5, RY + 9.5, 80), (RX + 9.5, RY + RH - 8, 10), (RX + RW - 9.5, RY + RH - 8, 55)): screw(x, y, 0.40, 4.2, CHR, DARK, a)
rbox(RX + 16, RY + 38.5, RW - 32, 1.3, 0.39, 0.42, 0.3, 0, GLOW2)
# ================= TABLICZKA (20,762,760,66)
rbox(20, 762, 760, 66, -0.3, 0.36, 7, 3, NAVY); [screw(x, 795, 0.36, 4.0, CHR, DARK, a) for x, a in ((29, 20), (771, 65))]
rbox(26, 824.2, 748, 1.2, 0.34, 0.375, 0.3, 0, GLOW2)
render('bg.png')
