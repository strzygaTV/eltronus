from lib import *
what = sys.argv[1]; Q = float(sys.argv[2]) if len(sys.argv) > 2 else 1.0
KEY = (1.0, 0.95, 0.88); BLUE = (0.10, 0.32, 1.0)
def lights(k=1.0, R=1.0):
    area(-3 * R, 4.5 * R, 6 * R, 3 * R, 2 * R, 260 * k * R * R, KEY); area(4.5 * R, -2.5 * R, 3.0 * R, 0.8 * R, 4 * R, 130 * k * R * R, (0.25, 0.48, 1.0)); area(0, 6 * R, 2.2 * R, 6 * R, 0.6 * R, 70 * k * R * R, (0.8, 0.88, 1.0))
def spk():
    N = int(560 * Q); s = reset(N, N, 2.08, 160, True); lights(3.2, 0.62)
    cast = M('c', (0.10, 0.11, 0.135), 0.85, 0.34).m; steel = M('s', (0.7, 0.72, 0.78), 1, 0.22).m; dark = M('d', (0.004, 0.004, 0.006), 0, 0.6).m
    rub = M('r', (0.010, 0.010, 0.013), 0, 0.42, Coat_Weight=0.25, Coat_Roughness=0.25).m
    pap = M('p', (0.034, 0.036, 0.045), 0, 0.62, Sheen_Weight=0.25); pap.bump(pap.noise((1, 1, 1), 55, 6), 0.35, 0.008); 
    dome = M('k', (0.03, 0.032, 0.042), 0, 0.38, Coat_Weight=0.35, Coat_Roughness=0.2); dome.bump(dome.noise((1, 1, 1), 90, 4), 0.12, 0.004)
    lathe([(103, 0), (103, 5), (101.5, 7), (96, 7.4), (92.5, 7.2), (91.5, 5.5), (91, 1)], 0, 0, cast, 160)                      # kosz
    lathe([(91.5, 1.5), (90.5, 5.8), (86.5, 6.2), (85.5, 3)], 0, 0, dark, 160)                                                        # uszczelka
    pr = []                                                                                                                          # zawieszenie: trzy fale
    for k in range(37): t = k / 36; pr.append((86 - 14 * t, 1.5 - 2.0 * t + 2.6 * abs(math.sin(t * math.pi * 3)) ** 0.8))
    lathe(pr, 0, 0, rub, 160)
    pc = []                                                                                                                          # stozek z przetloczeniami
    for k in range(121):
        t = k / 120; r = 72 - 45 * t; z = 0 - 27 * (t ** 0.86); 
        for c in (0.18, 0.34, 0.50, 0.66): z += 1.1 * math.exp(-((t - c) / 0.016) ** 2)
        pc.append((r, z))
    lathe(pc, 0, 0, pap.m, 160)
    lathe([(29, -25.4), (28.4, -23.6), (27.3, -23.4)] + [(27 * math.cos(a * math.pi / 40), -23.6 + 11.5 * math.sin(a * math.pi / 40)) for a in range(0, 20)] + [(0.01, -12.1)], 0, 0, dome.m, 128, cap=False)
    for k in range(8): a = math.radians(22.5 + 45 * k); screw(97 * math.cos(a), 97 * math.sin(a), 0.072, 3.6, steel, dark, 17 + 53 * k)
    render('spk.png')
def knob():
    N = int(288 * Q); s = reset(N, N, 2.0, 220, True); area(-2.6, 4.2, 5, 2.2, 1.2, 420, KEY); area(3.6, -2.4, 1.6, 0.6, 3, 130, (0.22, 0.45, 1.0)); area(0, 5, 0.9, 4, 0.4, 90, (0.8, 0.9, 1)); area(-4, -1, 3, 0.6, 3, 90, (0.9, 0.95, 1))
    blk = M('b', (0.010, 0.011, 0.015), 0, 0.30, Coat_Weight=0.5, Coat_Roughness=0.12).m
    # bakelitowy kolnierz z karbami
    me = bpy.data.meshes.new('k'); v, f = [], []; n = 48 * 8
    prof = [(82, 0, 0), (82, 6, 0), (79, 9, 0), (71, 11, 0), (69.5, 13, 0.6), (67.5, 16, 1), (64.5, 44, 1), (62.5, 48, 0.8), (60, 50, 0.2), (57, 50.5, 0)]
    for r, z, kn in prof:
        for i in range(n): t = 2 * math.pi * i / n; rr = r - kn * 2.6 * (0.5 - 0.5 * math.cos(t * 48)) ** 2; v.append((rr / 100 * math.cos(t), rr / 100 * math.sin(t), z / 100))
    for a in range(len(prof) - 1):
        for i in range(n): f.append((a * n + i, a * n + (i + 1) % n, (a + 1) * n + (i + 1) % n, (a + 1) * n + i))
    me.from_pydata(v, [], f); me.update(); o = bpy.data.objects.new('k', me); add(o, blk); smooth(o, 50)
    al = M('al', (0.62, 0.65, 0.72), 1.0, 0.27, Anisotropic=0.85); tg = al.node('ShaderNodeTangent'); tg.direction_type = 'RADIAL'; tg.axis = 'Z'; al.t.links.new(tg.outputs[0], al.p.inputs['Tangent'])
    ring = al.node('ShaderNodeTexWave'); ring.wave_type = 'RINGS'; ring.rings_direction = 'SPHERICAL'; ring.inputs['Scale'].default_value = 26; al.t.links.new(al.coord((1, 1, 0)), ring.inputs['Vector']); al.bump(ring.outputs[1], 0.05, 0.004)
    ch = M('ch', (0.8, 0.83, 0.9), 1.0, 0.10).m
    lathe([(58, 49, 0), (58, 51.5, 0), (56.5, 53.2, 0), (54.5, 53.4, 1), (52, 52.6, 1), (0.01, 51.6, 1)], 0, 0, None, 128, [ch, al.m], cap=False)
    # cien na plycie
    p = rbox(-150, -150, 300, 300, -0.02, 0.0, 1, 0, M('p', (0.05, 0.05, 0.05), 0, 0.8).m); p.is_shadow_catcher = True
    render('knob.png')
def foot():
    N = int(192 * Q); s = reset(N, N, 0.62, 160, True); s.world.node_tree.nodes['Background'].inputs[0].default_value = (0.16, 0.20, 0.28, 1); s.world.node_tree.nodes['Background'].inputs[1].default_value = 1.3; area(-1.2, 2, 2.4, 1.8, 1.2, 150, KEY); area(1.6, -1.2, 0.8, 0.3, 1.4, 60, (0.22, 0.45, 1.0)); area(0, 2.2, 0.5, 2, 0.2, 50, (0.8, 0.9, 1))
    ch = M('ch', (0.75, 0.77, 0.82), 1.0, 0.13).m; dk = M('dk', (0.02, 0.02, 0.024), 0.6, 0.4).m
    rr = 24; me = bpy.data.meshes.new('h'); a = [math.radians(60 * k + 12) for k in range(6)]; v = [(rr / 100 * math.cos(t), rr / 100 * math.sin(t), z) for z in (0.0, 0.05) for t in a]; me.from_pydata(v, [], [[6, 7, 8, 9, 10, 11], [5, 4, 3, 2, 1, 0]] + [[k, (k + 1) % 6, 6 + (k + 1) % 6, 6 + k] for k in range(6)]); o = bpy.data.objects.new('h', me); add(o, ch); b = o.modifiers.new('b', 'BEVEL'); b.width = 0.008; b.segments = 3
    lathe([(18.5, 5), (18.5, 7), (17.5, 8), (15.5, 8)], 0, 0, dk, 96); lathe([(15.5, 5), (15.5, 17), (14.9, 18.6), (13.2, 19.6), (9, 20.4), (0.01, 20.8)], 0, 0, ch, 96, cap=False)
    p = rbox(-80, -80, 160, 160, -0.02, 0.0, 1, 0, M('p', (0.05, 0.05, 0.05), 0, 0.8).m); p.is_shadow_catcher = True
    render('foot.png')
def led(on):
    N = int(96 * Q); s = reset(N, N, 0.24, 200, True); area(-0.5, 0.9, 1.0, 0.4, 0.25, 24, (1, 1, 1)); area(0.7, -0.5, 0.4, 0.15, 0.6, 8, (0.4, 0.6, 1.0))
    ch = M('ch', (0.75, 0.77, 0.82), 1.0, 0.14).m; g = M('g', (0.03, 0.10, 0.45) if on else (0.004, 0.012, 0.05), 0, 0.06, Coat_Weight=1.0, Coat_Roughness=0.03)
    if on: g.p.inputs['Emission Color'].default_value = (0.03, 0.20, 1, 1); g.p.inputs['Emission Strength'].default_value = 1.1
    lathe([(9, 0), (9, 1.6), (8.2, 2.4), (7, 2.5), (6.6, 1.5)], 0, 0, ch, 96); lathe([(6.6, 0)] + [(6.6 * math.cos(t * math.pi / 40), 1 + 4.6 * math.sin(t * math.pi / 40)) for t in range(20)] + [(0.01, 5.6)], 0, 0, g.m, 96, cap=False)
    render('led_on.png' if on else 'led_off.png')
{'spk': spk, 'knob': knob, 'foot': foot, 'led1': lambda: led(True), 'led0': lambda: led(False)}[what]()
