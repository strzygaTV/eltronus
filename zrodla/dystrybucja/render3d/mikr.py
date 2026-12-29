from lib import *
# mikrofony widziane od strony grajacego: glowica u gory (przy membranie), korpus opada do patrzacego
i = int(sys.argv[1]); Q = float(sys.argv[2]) if len(sys.argv) > 2 else 1
s = reset(int(180 * Q), int(420 * Q), 2.52, 150, True, 0, -0.93); s.world.node_tree.nodes['Background'].inputs[0].default_value = (0.07, 0.09, 0.14, 1); s.world.node_tree.nodes['Background'].inputs[1].default_value = 1.2
area(-2.4, 2.4, 4, 1.6, 1.6, 330, (1, .95, .88), (0, -0.9, 0)); area(3, -1.6, 2, 0.5, 3, 170, (0.22, 0.45, 1.0), (0, -0.9, 0)); area(-2.2, -1.5, 1.2, 0.3, 2.4, 50, (0.85, .92, 1), (0, -0.9, 0))
GR = M('gr', (0.07, 0.075, 0.09), 0.75, 0.38).m; BK = M('bk', (0.012, 0.013, 0.017), 0.3, 0.32, Coat_Weight=0.3).m; CH = M('ch', (0.72, 0.75, 0.82), 1, 0.16).m; NI = M('ni', (0.42, 0.44, 0.50), 1, 0.28).m; DK = M('dk', (0.004, 0.004, 0.006), 0, 0.6).m; LB = emit('lb', (0.05, 0.25, 1), 1.5)
def mesh(col, sc):                                                      # plecionka siatki
    m = M('me', col, 1.0, 0.3); a = m.node('ShaderNodeTexWave'); a.bands_direction = 'X'; a.inputs['Scale'].default_value = sc; b = m.node('ShaderNodeTexWave'); b.bands_direction = 'Z'; b.inputs['Scale'].default_value = sc; c = m.coord((1, 1, 1))
    [m.t.links.new(c, n.inputs['Vector']) for n in (a, b)]; mx = m.node('ShaderNodeMath', operation='MULTIPLY'); m.t.links.new(a.outputs[1], mx.inputs[0]); m.t.links.new(b.outputs[1], mx.inputs[1]); m.bump(mx.outputs[0], 1.0, 0.012); m.ramp(mx.outputs[0], [(0.12, tuple(q * .12 for q in col)), (0.5, col)], 'Base Color'); return m.m
def tube(prof, mats, flat=1.0, x=0, y=0):                                          # os mikrofonu = -y (w dol okna), lekko ku patrzacemu
    o = lathe([(p[0], p[1]) + tuple(p[2:]) for p in prof], 0, 0, None, 96, mats, cap=False); o.rotation_euler = (math.radians(90 - 16), 0, 0); o.scale = (1, flat, 1); o.location = (x / 100, -y / 100, 0.2); return o
B = [mesh((0.60, 0.63, 0.70), 17), BK, GR, CH, NI, DK, LB]
if i == 0:   tube([(0.01, -8, 4), (7, -8, 4), (8, -6, 4), (8, 30, 3), (8.6, 31, 3), (8.6, 34, 4), (11, 60, 4), (11, 150, 3), (11.6, 151, 3), (11.6, 156, 1), (10, 158, 1), (10, 196, 1), (0.01, 196, 1)], B)              # pomiarowy
elif i == 1:                                                              # dynamiczny z plaska glowica
    tube([(0.01, -13, 0), (12, -13, 0), (15, -11, 1), (15.6, -8, 1), (15.6, -1, 1), (14.4, 0, 5), (14.4, 2, 5), (15.6, 3, 1), (15.6, 9, 1), (14.4, 10, 5), (14.4, 12, 5), (15.6, 13, 1), (15.6, 24, 1), (14.4, 27, 2), (13.4, 50, 2), (14.2, 95, 2), (15.8, 104, 2), (16.2, 112, 2), (16.2, 158, 1), (13.5, 162, 1), (13.5, 200, 1), (0.01, 200, 1)], B)
elif i == 2:                                                              # duzy dynamiczny, splaszczony
    tube([(0.01, -20, 0), (12, -19, 0), (18, -13, 0), (20, -4, 0), (20, 26, 3), (21.2, 27, 3), (21.2, 33, 1), (20.6, 34, 1), (19.6, 110, 1), (17, 134, 1), (14, 142, 3), (14, 147, 1), (12, 150, 1), (12, 200, 1), (0.01, 200, 1)], B, 0.8)
elif i == 3:                                                              # wstegowy: pudelko z siatka po calosci
    tube([(0.01, -20, 3), (12, -20, 3), (15, -17, 3), (15.5, -14, 0), (15.5, 60, 3), (16.4, 61, 3), (16.4, 66, 4), (15.5, 67, 4), (15.5, 116, 4), (12, 122, 3), (9, 124, 1), (9, 200, 1), (0.01, 200, 1)], B, 0.9)
else:                                                                      # pojemnosciowy, duza membrana
    tube([(0.01, -24, 0), (14, -22, 0), (21, -15, 0), (23, -4, 0), (23.5, 34, 3), (24.6, 35, 3), (24.6, 42, 4), (22.6, 43, 4), (22.6, 128, 4), (18, 136, 3), (12, 138, 1), (12, 200, 1), (0.01, 200, 1)], B, 0.85)
# uchwyt statywu
z = 0.2 + 0.9 * math.sin(math.radians(16)); o = rbox(-19, 122, 38, 17, 0.25, 0.72, 5, 3, BK); o = rbox(-15.5, 128, 31, 3, 0.7, 0.74, 1, 0.5, NI)
if i != 0: o = rbox(-3, 100, 6, 6, 0.40 if i != 3 else 0.42, 0.50, 3, 1, LB)
render(f'mic{i}.png')
