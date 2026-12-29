# Wspolne: scena, materialy i swiatla (Blender/Cycles). 1 jednostka = 100 pikseli okna, x w prawo, y w dol okna = -y sceny, z do patrzacego.
import bpy, math, sys, os
from mathutils import Vector
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'out')
def reset(w, h, scale, samples, transparent=False, cx=0, cy=0):
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene
    s.render.engine = 'CYCLES'; s.cycles.samples = samples; s.cycles.use_denoising = True; s.cycles.max_bounces = 6; s.cycles.use_adaptive_sampling = True; s.cycles.adaptive_threshold = 0.015
    s.render.resolution_x = w; s.render.resolution_y = h; s.render.film_transparent = transparent; s.render.image_settings.file_format = 'PNG'; s.render.image_settings.color_mode = 'RGBA' if transparent else 'RGB'
    s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'
    c = bpy.data.cameras.new('c'); c.type = 'ORTHO'; c.ortho_scale = scale; o = bpy.data.objects.new('c', c); o.location = (cx, cy, 20); s.collection.objects.link(o); s.camera = o
    w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; bg = w.node_tree.nodes.get('Background') or w.node_tree.nodes.new('ShaderNodeBackground'); bg.inputs[0].default_value = (0.02, 0.03, 0.055, 1); bg.inputs[1].default_value = 0.6
    return s
def area(x, y, z, sx, sy, power, col=(1, 1, 1), at=(0, 0, 0), vis=True):
    l = bpy.data.lights.new('a', 'AREA'); l.shape = 'RECTANGLE'; l.size = sx; l.size_y = sy; l.energy = power; l.color = col; o = bpy.data.objects.new('a', l); o.location = (x, y, z)
    o.rotation_euler = (Vector(at) - Vector((x, y, z))).to_track_quat('-Z', 'Y').to_euler(); bpy.context.scene.collection.objects.link(o); o.visible_camera = False; return o
class M:
    def __init__(s, name, col, metal=0.0, rough=0.5, **k):
        s.m = bpy.data.materials.new(name); s.m.use_nodes = True; s.t = s.m.node_tree; s.p = next((n for n in s.t.nodes if n.type == 'BSDF_PRINCIPLED'), None)
        i = s.p.inputs; i['Base Color'].default_value = (*col, 1); i['Metallic'].default_value = metal; i['Roughness'].default_value = rough
        for a, v in k.items(): i[a.replace('_', ' ')].default_value = v
    def node(s, t, **k):
        n = s.t.nodes.new(t)
        for a, v in k.items():
            if a in n.inputs: n.inputs[a].default_value = v
            else: setattr(n, a, v)
        return n
    def coord(s, sc=(1, 1, 1), kind='Object'):
        c = s.node('ShaderNodeTexCoord'); mp = s.node('ShaderNodeMapping'); mp.inputs['Scale'].default_value = sc; s.t.links.new(c.outputs[kind], mp.inputs[0]); return mp.outputs[0]
    def bump(s, h, strength, dist=0.02):
        b = s.node('ShaderNodeBump'); b.inputs['Strength'].default_value = strength; b.inputs['Distance'].default_value = dist; s.t.links.new(h, b.inputs['Height']); s.t.links.new(b.outputs[0], s.p.inputs['Normal']); return s
    def noise(s, sc, scale=5.0, detail=3.0, kind='Object'):
        n = s.node('ShaderNodeTexNoise'); n.inputs['Scale'].default_value = scale; n.inputs['Detail'].default_value = detail; s.t.links.new(s.coord(sc, kind), n.inputs['Vector']); return n.outputs[0]
    def ramp(s, v, stops, to):
        r = s.node('ShaderNodeValToRGB'); e = r.color_ramp.elements
        while len(e) < len(stops): e.new(0.5)
        for q, (p, c) in zip(e, stops): q.position = p; q.color = (*c, 1) if len(c) == 3 else c
        s.t.links.new(v, r.inputs[0]); s.t.links.new(r.outputs[0], s.p.inputs[to]); return s
def tolex(name='tolex', col=(0.012, 0.014, 0.022)):
    m = M(name, col, 0, 0.42, **{'Coat_Weight': 0.15, 'Coat_Roughness': 0.3}); v = m.node('ShaderNodeTexVoronoi'); v.feature = 'DISTANCE_TO_EDGE'; v.inputs['Scale'].default_value = 26; v.inputs['Randomness'].default_value = 1
    m.t.links.new(m.coord((1, 1, 1)), v.inputs['Vector']); r = m.node('ShaderNodeValToRGB'); r.color_ramp.elements[0].position = 0.0; r.color_ramp.elements[1].position = 0.22; m.t.links.new(v.outputs[0], r.inputs[0]); m.bump(r.outputs[0], 0.55, 0.02); return m.m
def brushed(name, col, rough=0.32, sc=(0.35, 60, 1), k=0.10, aniso=0.6, metal=1.0):
    m = M(name, col, metal, rough, Anisotropic=aniso); n = m.noise(sc, 4, 4); m.bump(n, k, 0.01); tv = m.node('ShaderNodeCombineXYZ'); tv.inputs[0].default_value = 1.0; m.t.links.new(tv.outputs[0], m.p.inputs['Tangent']); m.ramp(n, [(0.25, (rough - 0.08,) * 3), (0.75, (rough + 0.14,) * 3)], 'Roughness'); return m.m
def emit(name, col, power):
    m = M(name, (0, 0, 0)); m.p.inputs['Emission Color'].default_value = (*col, 1); m.p.inputs['Emission Strength'].default_value = power; return m.m
def add(o, mat):
    bpy.context.scene.collection.objects.link(o) if o.name not in bpy.context.scene.collection.objects else None
    if mat: o.data.materials.append(mat)
    return o
def rbox(x, y, w, h, z0, z1, r, bev, mat, seg=5):
    """prostokat okna (piksele) wyciagniety od z0 do z1, naroza r, faza bev"""
    pts = []; x0, y0, x1, y1 = x / 100, -y / 100, (x + w) / 100, -(y + h) / 100; r /= 100; r = max(r, 0.001)
    for cx, cy, a in ((x1 - r, y0 - r, 0), (x0 + r, y0 - r, 90), (x0 + r, y1 + r, 180), (x1 - r, y1 + r, 270)):
        for k in range(9): t = math.radians(a + k * 90 / 8); pts.append((cx + r * math.cos(t), cy + r * math.sin(t)))
    n = len(pts); v = [(px, py, z1) for px, py in pts] + [(px, py, z0) for px, py in pts]; f = [list(range(n)), list(range(2 * n - 1, n - 1, -1))] + [[k, n + k, n + (k + 1) % n, (k + 1) % n] for k in range(n)]
    me = bpy.data.meshes.new('b'); me.from_pydata(v, [], f); me.update(); o = bpy.data.objects.new('b', me); add(o, mat)
    if bev: b = o.modifiers.new('b', 'BEVEL'); b.width = bev / 100; b.segments = seg; b.limit_method = 'ANGLE'; b.angle_limit = math.radians(40)
    smooth(o); return o
def smooth(o, ang=38):
    for p in o.data.polygons: p.use_smooth = True
    try:
        with bpy.context.temp_override(object=o, active_object=o, selected_objects=[o], selected_editable_objects=[o]): bpy.ops.object.shade_auto_smooth(angle=math.radians(ang))
    except Exception: pass
def cut(o, x, y, w, h, z0, z1, r=3):
    c = rbox(x, y, w, h, z0, z1, r, 0, None); c.hide_render = True; c.display_type = 'WIRE'; m = o.modifiers.new('c', 'BOOLEAN'); m.operation = 'DIFFERENCE'; m.object = c; m.solver = 'EXACT'
    ms = o.modifiers; ms.move(len(ms) - 1, 0); return c
def lathe(profile, x, y, mat, steps=96, mats=None, cap=False):
    """profil: lista (promien px, z px) albo (r, z, indeks materialu od tego punktu)"""
    v, f, mi = [], [], []; n = len(profile)
    for (p) in profile:
        for s in range(steps): t = 2 * math.pi * s / steps; v.append((x / 100 + p[0] / 100 * math.cos(t), -y / 100 + p[0] / 100 * math.sin(t), p[1] / 100))
    for i in range(n - 1):
        for s in range(steps): a, b = i * steps + s, i * steps + (s + 1) % steps; f.append((a, b, b + steps, a + steps)); mi.append(profile[i][2] if len(profile[i]) > 2 else 0)
    if cap and profile[-1][0] > 0.01: f.append([(n - 1) * steps + s for s in range(steps)]); mi.append(mi[-1])
    me = bpy.data.meshes.new('l'); me.from_pydata(v, [], f); me.update(); o = bpy.data.objects.new('l', me); bpy.context.scene.collection.objects.link(o)
    for m in (mats or [mat]): me.materials.append(m)
    for p, k in zip(me.polygons, mi): p.material_index = k
    me.validate(); bm = __import__('bmesh').new(); bm.from_mesh(me); __import__('bmesh').ops.recalc_face_normals(bm, faces=bm.faces); bm.to_mesh(me); bm.free(); smooth(o, 32); return o
def text(s, font, size, x, y, z, ext, bev, mat, align='LEFT', spacing=1.0):
    c = bpy.data.curves.new('t', 'FONT'); c.body = s; c.font = bpy.data.fonts.load(font); c.size = size / 100; c.extrude = ext / 100; c.bevel_depth = bev / 100; c.bevel_resolution = 3; c.align_x = align; c.align_y = 'CENTER'; c.space_character = spacing; c.resolution_u = 12
    o = bpy.data.objects.new('t', c); o.location = (x / 100, -y / 100, z); return add(o, mat)
def screw(x, y, z, r, mat, dark, ang=30, hexa=False):
    lathe([(r, z * 100), (r, z * 100 + r * 0.35), (r * 0.8, z * 100 + r * 0.62), (0.01, z * 100 + r * 0.72)], x, y, mat, 40)
    a = math.radians(ang)
    for k in ((0, 90) if not hexa else (0,)):
        o = rbox(-r * 0.62, -r * 0.11, r * 1.24, r * 0.22, z + r * 0.0055, z + r * 0.0076, 0.2, 0, dark); o.location = (x / 100, -y / 100, 0); o.rotation_euler = (0, 0, a + math.radians(k))
def render(name): bpy.context.scene.render.filepath = os.path.join(OUT, name); bpy.ops.render.render(write_still=True)
