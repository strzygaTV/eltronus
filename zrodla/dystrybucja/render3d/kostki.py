from lib import *
# obudowa kostki 128x240 (pelny obraz 140x252: margines 6 na cien). rodzaj: 0 = jasna, do barwienia w programie; 1 = STREFA METALU 2; 2 = MGLAWICA; 3 = drewno/ciemny blok (bramka, wzmacniacz, korektor)
i = int(sys.argv[1]); W, H = 128, 240; s = reset(140 * 3, 252 * 3, 2.52, 110, True, 0.64, -1.20); w = s.world.node_tree.nodes['Background']; w.inputs[0].default_value = (0.05, 0.065, 0.10, 1); w.inputs[1].default_value = 1.0
area(-1.6, 1.6, 4.2, 2.2, 1.4, 420, (1, .95, .88), (0.64, -1.1, 0)); area(3.4, -2.6, 2, 0.5, 3, 120, (0.3, 0.52, 1.0), (0.64, -1.3, 0)); area(0.64, 1.6, 1.0, 3, 0.4, 70, (0.85, .92, 1), (0.64, -1, 0))
CH = M('ch', (0.72, 0.75, 0.82), 1, 0.16).m; DK = M('dk', (0.004, 0.004, 0.006), 0, 0.6).m; ST = M('st', (0.35, 0.37, 0.43), 1, 0.26).m
if i == 0: m = M('l', (0.62, 0.62, 0.62), 0.15, 0.34, Coat_Weight=0.5, Coat_Roughness=0.12); m.bump(m.noise((1, 1, 1), 70, 5), 0.10, 0.006)
elif i == 1: m = M('m', (0.020, 0.024, 0.038), 0.55, 0.36, Coat_Weight=0.6, Coat_Roughness=0.10); n = m.noise((1, 1, 1), 160, 3); m.ramp(n, [(0.45, (0.010, 0.012, 0.022)), (0.75, (0.07, 0.085, 0.13))], 'Base Color')
elif i == 3: m = M('b', (0.03, 0.033, 0.042), 0.3, 0.38, Coat_Weight=0.2); m.bump(m.noise((1, 1, 1), 80, 5), 0.2, 0.008)
else:
    m = M('g', (0, 0, 0), 0.1, 0.25, Coat_Weight=1.0, Coat_Roughness=0.04); im = m.node('ShaderNodeTexImage'); im.image = bpy.data.images.load(os.path.join(OUT, 'mgla.png')); c = m.node('ShaderNodeTexCoord'); mp = m.node('ShaderNodeMapping'); mp.inputs['Scale'].default_value = (1 / 1.28, 1 / 2.40, 1); mp.inputs['Location'].default_value = (0, 1, 0)
    m.t.links.new(c.outputs['Object'], mp.inputs[0]); m.t.links.new(mp.outputs[0], im.inputs[0]); m.t.links.new(im.outputs[0], m.p.inputs['Base Color']); m.t.links.new(im.outputs[0], m.p.inputs['Emission Color']); m.p.inputs['Emission Strength'].default_value = 0.10
b = rbox(0, 0, W, H, -0.3, 0.30, 11, 6, m.m, 8)
for x in (-3.5, W - 5.5): [lathe([(5, 0), (5, 1)], x + 4.5, 60, CH, 8) for _ in (0,)]                                    # gniazda z boku (cien)
if i == 1:   # panel sterowania i wielka stopa z guma, jak w klasycznych kostkach stopowych
    rbox(5, 26, W - 10, 104, 0.29, 0.315, 4, 1.2, M('pl', (0.03, 0.035, 0.055), 0.8, 0.32).m)
    t = rbox(4, 160, W - 8, 74, 0.28, 0.46, 7, 5, m.m, 6); 
    r = M('gum', (0.010, 0.010, 0.013), 0, 0.6); r.bump(r.noise((1, 1, 1), 90, 4), 0.25, 0.006); rbox(13, 168, W - 26, 56, 0.45, 0.50, 5, 2, r.m)
    for k in range(9): rbox(19, 173.0 + k * 5.4, W - 38, 2.2, 0.49, 0.522, 1, 0.8, r.m, 2)
    for x in (14, W - 14): screw(x, 146, 0.30, 4.2, CH, DK, 25)
elif i == 2:
    e = M('e', (0.80, 0.62, 0.32), 1, 0.2).m
    for (x, y, w_, h) in ((7, 7, W - 14, 1.4), (7, H - 8.4, W - 14, 1.4), (7, 7, 1.4, H - 14), (W - 8.4, 7, 1.4, H - 14)): rbox(x, y, w_, h, 0.29, 0.318, 0.6, 0.5, M('sr', (0.6, 0.66, 0.8), 1, 0.2).m, 2)
    for x in (13.5, W - 13.5):
        for y in (13.5, H - 13.5): screw(x, y, 0.30, 2.6, CH, DK, 30 + x)
else:
    for x in (9, W - 9):
        for y in (9 if i == 3 else H - 9, H - 9): screw(x, y, 0.30, 2.6, CH, DK, 30 + x + y)
p = rbox(-60, -60, W + 120, H + 120, -0.32, -0.30, 1, 0, M('p', (0.05, 0.05, 0.05), 0, 0.8).m); p.is_shadow_catcher = True
render(f'kostka{i}.png')
