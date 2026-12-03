"""Original heavy brute robot "Crasher" - hunched, gorilla-like biped, rigid-skinned to an armature.
Z-up metres, front = -Y (same as the Mixamo enemies). Player = 1.8 m, Crasher = about 2.7 m.
blender -b --factory-startup --python make_crasher.py -- <outdir> [--no-video]

Every part is 100% weighted to one bone, so joints never deform (good for a hard-surface robot).
Animations are exported as "Crasher|Idle", "Crasher|Walk", "Crasher|Charge", "Crasher|Attack", "Crasher|Death".
"""
import bpy, sys, os, math
import numpy as np
from mathutils import Vector, Matrix, Euler

argv = sys.argv[sys.argv.index("--") + 1:]
OUT = argv[0]
VIDEO = "--no-video" not in argv
NAME = "Crasher"
P = NAME + ":"            # bone name prefix (Walker uses "mixamorig1:")
TEX_RES = 2048
os.makedirs(OUT, exist_ok=True)
R = math.radians

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene

# =====================================================================
# procedural materials (baked to one BaseColor texture later)
# =====================================================================
# ---- "hacked" look (baked to a second BaseColor): armour breaks open in patches, showing dark
# machinery with cyan glowing cores and circuit lines (same idea as Walker / Mutant *_open textures).
# The patches come from object-space Voronoi cells, so they stay continuous across UV seams.
HACK_SWITCHES = []                    # Value nodes: 0 = normal bake, 1 = hacked bake
HACK_INNER = (0.030, 0.040, 0.050)    # dark machinery inside the openings
HACK_CYAN = (0.0, 0.80, 1.00)
HACK_CYAN_HOT = (0.60, 1.00, 1.00)

def add_hack(N, L, tc, src, amount):
    """amount: how much of this material breaks open (1 = most). Returns a Mix node (Result = outputs[2])."""
    sw = N.new("ShaderNodeValue"); sw.outputs[0].default_value = 0.0
    HACK_SWITCHES.append(sw)
    # broken plates: Voronoi cells (~15 cm), a random subset of them is opened, inset from the cell border.
    # A little noise warps the coordinates so the edges look torn instead of perfectly straight.
    nz = N.new("ShaderNodeTexNoise"); nz.inputs["Scale"].default_value = 9.0; nz.inputs["Detail"].default_value = 3
    L.new(tc.outputs["Object"], nz.inputs["Vector"])
    off = N.new("ShaderNodeVectorMath"); off.operation = 'SUBTRACT'; off.inputs[1].default_value = (0.5, 0.5, 0.5)
    L.new(nz.outputs["Color"], off.inputs[0])
    sc = N.new("ShaderNodeVectorMath"); sc.operation = 'SCALE'; sc.inputs["Scale"].default_value = 0.05
    L.new(off.outputs[0], sc.inputs[0])
    warp = N.new("ShaderNodeVectorMath"); warp.operation = 'ADD'
    L.new(tc.outputs["Object"], warp.inputs[0]); L.new(sc.outputs[0], warp.inputs[1])
    cell = N.new("ShaderNodeTexVoronoi"); cell.feature = 'F1'; cell.inputs["Scale"].default_value = 6.5
    edge = N.new("ShaderNodeTexVoronoi"); edge.feature = 'DISTANCE_TO_EDGE'; edge.inputs["Scale"].default_value = 6.5
    L.new(warp.outputs[0], cell.inputs["Vector"]); L.new(warp.outputs[0], edge.inputs["Vector"])
    rnd = N.new("ShaderNodeSeparateColor"); L.new(cell.outputs["Color"], rnd.inputs[0])
    cover = 0.45 * amount             # share of cells that break open

    def rng(a, b, lo=0.0, hi=1.0, src_socket=None):
        mr = N.new("ShaderNodeMapRange"); mr.clamp = True
        mr.inputs["From Min"].default_value = a; mr.inputs["From Max"].default_value = b
        mr.inputs["To Min"].default_value = lo; mr.inputs["To Max"].default_value = hi
        L.new(src_socket if src_socket is not None else edge.outputs["Distance"], mr.inputs["Value"])
        return mr.outputs["Result"]

    def mul(a, b):
        m = N.new("ShaderNodeMath"); m.operation = 'MULTIPLY'
        L.new(a, m.inputs[0])
        if isinstance(b, float):
            m.inputs[1].default_value = b
        else:
            L.new(b, m.inputs[1])
        return m.outputs[0]

    def mix(fac, a, b):
        m = N.new("ShaderNodeMix"); m.data_type = 'RGBA'
        L.new(fac, m.inputs["Factor"])
        if isinstance(a, tuple):
            m.inputs[6].default_value = (*a, 1)
        else:
            L.new(a, m.inputs[6])
        m.inputs[7].default_value = (*b, 1)
        return m

    sel = rng(1.0 - cover, 1.0 - cover + 0.001, src_socket=rnd.outputs["Red"])   # 1 = this cell opens
    rim = mul(rng(0.02, 0.05), sel)    # scorched, chipped edge around each opening
    hole = mul(rng(0.055, 0.065), sel) # the opening itself (sharp edge)
    core = rng(0.07, 0.25)             # glow grows towards the middle of the opening
    # circuit traces: Voronoi cell borders, brighter towards the core
    vor = N.new("ShaderNodeTexVoronoi"); vor.feature = 'DISTANCE_TO_EDGE'
    vor.inputs["Scale"].default_value = 22
    L.new(tc.outputs["Object"], vor.inputs["Vector"])
    line = N.new("ShaderNodeMapRange"); line.clamp = True
    line.inputs["From Min"].default_value = 0.0; line.inputs["From Max"].default_value = 0.035
    line.inputs["To Min"].default_value = 1.0; line.inputs["To Max"].default_value = 0.0
    L.new(vor.outputs["Distance"], line.inputs["Value"])

    inner = mix(core, HACK_INNER, HACK_CYAN)
    lit = N.new("ShaderNodeMath"); lit.operation = 'ADD'; lit.inputs[1].default_value = 0.25
    L.new(core, lit.inputs[0])
    inner = mix(mul(line.outputs["Result"], lit.outputs[0]), inner.outputs[2], HACK_CYAN_HOT)
    hot = rng(0.22, 0.36)              # white-hot centre
    inner = mix(hot, inner.outputs[2], HACK_CYAN_HOT)

    out = mix(mul(rim, mul(sw.outputs[0], 0.85)), src.outputs[2], (0.07, 0.08, 0.09))
    out = mix(mul(hole, sw.outputs[0]), out.outputs[2], (0, 0, 0))
    L.new(inner.outputs[2], out.inputs[7])
    return out

def metal_mat(name, base, wear, metal, rough, wear_amt=1.0, grime=0.6, panels=0.0, hack=0.0):
    """panels: Voronoi scale for panel seams (0 = none). Larger = smaller plates.
    hack: how much of this material breaks open in the hacked texture (0 = never)."""
    m = bpy.data.materials.new(name)
    if m.node_tree is None:
        m.use_nodes = True
    nt = m.node_tree
    N, L = nt.nodes, nt.links
    bsdf = N.get("Principled BSDF")
    tc = N.new("ShaderNodeTexCoord")
    # large-scale colour variation x brushed streaks
    n1 = N.new("ShaderNodeTexNoise"); n1.inputs["Scale"].default_value = 2.5; n1.inputs["Detail"].default_value = 8
    L.new(tc.outputs["Object"], n1.inputs["Vector"])
    mp = N.new("ShaderNodeMapping"); mp.inputs["Scale"].default_value = (2, 2, 40)
    L.new(tc.outputs["Object"], mp.inputs["Vector"])
    n2 = N.new("ShaderNodeTexNoise"); n2.inputs["Scale"].default_value = 7; n2.inputs["Detail"].default_value = 4
    L.new(mp.outputs["Vector"], n2.inputs["Vector"])
    var = N.new("ShaderNodeMath"); var.operation = 'MULTIPLY'
    L.new(n1.outputs["Fac"], var.inputs[0]); L.new(n2.outputs["Fac"], var.inputs[1])
    vr = N.new("ShaderNodeMapRange"); vr.inputs["From Min"].default_value = 0.1; vr.inputs["From Max"].default_value = 0.5
    vr.inputs["To Min"].default_value = 0.82; vr.inputs["To Max"].default_value = 1.08
    L.new(var.outputs[0], vr.inputs["Value"])
    col = N.new("ShaderNodeMix"); col.data_type = 'RGBA'; col.blend_type = 'MULTIPLY'
    col.inputs["Factor"].default_value = 1.0
    col.inputs[6].default_value = (*base, 1)
    L.new(vr.outputs["Result"], col.inputs[7])
    # worn edges: bevel normal vs real normal, broken up by noise
    bev = N.new("ShaderNodeBevel"); bev.inputs["Radius"].default_value = 0.015; bev.samples = 8
    geo = N.new("ShaderNodeNewGeometry")
    dot = N.new("ShaderNodeVectorMath"); dot.operation = 'DOT_PRODUCT'
    L.new(bev.outputs["Normal"], dot.inputs[0]); L.new(geo.outputs["Normal"], dot.inputs[1])
    edge = N.new("ShaderNodeMapRange"); edge.inputs["From Min"].default_value = 0.995; edge.inputs["From Max"].default_value = 0.93
    L.new(dot.outputs["Value"], edge.inputs["Value"])
    chip = N.new("ShaderNodeTexNoise"); chip.inputs["Scale"].default_value = 7; chip.inputs["Detail"].default_value = 10
    chip.inputs["Roughness"].default_value = 0.7
    L.new(tc.outputs["Object"], chip.inputs["Vector"])
    cm = N.new("ShaderNodeMath"); cm.operation = 'MULTIPLY'
    L.new(edge.outputs["Result"], cm.inputs[0]); L.new(chip.outputs["Fac"], cm.inputs[1])
    wr = N.new("ShaderNodeMapRange"); wr.inputs["From Min"].default_value = 0.22; wr.inputs["From Max"].default_value = 0.32
    L.new(cm.outputs[0], wr.inputs["Value"])
    wm = N.new("ShaderNodeMath"); wm.operation = 'MULTIPLY'; wm.inputs[1].default_value = wear_amt
    L.new(wr.outputs["Result"], wm.inputs[0])
    worn = N.new("ShaderNodeMix"); worn.data_type = 'RGBA'
    L.new(wm.outputs[0], worn.inputs["Factor"])
    L.new(col.outputs[2], worn.inputs[6]); worn.inputs[7].default_value = (*wear, 1)
    # grime: AO in crevices + darker towards the ground
    ao = N.new("ShaderNodeAmbientOcclusion"); ao.samples = 16; ao.inputs["Distance"].default_value = 0.15
    aor = N.new("ShaderNodeMapRange"); aor.inputs["To Min"].default_value = 1 - grime
    L.new(ao.outputs["AO"], aor.inputs["Value"])
    sep = N.new("ShaderNodeSeparateXYZ"); L.new(tc.outputs["Object"], sep.inputs[0])
    bot = N.new("ShaderNodeMapRange"); bot.inputs["From Min"].default_value = 0.0; bot.inputs["From Max"].default_value = 0.6
    bot.inputs["To Min"].default_value = 0.72; bot.inputs["To Max"].default_value = 1.0
    L.new(sep.outputs["Z"], bot.inputs["Value"])
    gm = N.new("ShaderNodeMath"); gm.operation = 'MULTIPLY'
    L.new(aor.outputs["Result"], gm.inputs[0]); L.new(bot.outputs["Result"], gm.inputs[1])
    dirty = N.new("ShaderNodeMix"); dirty.data_type = 'RGBA'; dirty.blend_type = 'MULTIPLY'
    dirty.inputs["Factor"].default_value = 1.0
    L.new(worn.outputs[2], dirty.inputs[6]); L.new(gm.outputs[0], dirty.inputs[7])

    # ---- surface relief for the normal map --------------------------------------------
    # panel seams: Chebyshev Voronoi cell borders give rectangular-ish plates
    height = N.new("ShaderNodeMath"); height.operation = 'ADD'
    fine = N.new("ShaderNodeTexNoise"); fine.inputs["Scale"].default_value = 60; fine.inputs["Detail"].default_value = 6
    L.new(tc.outputs["Object"], fine.inputs["Vector"])
    fs = N.new("ShaderNodeMath"); fs.operation = 'MULTIPLY'; fs.inputs[1].default_value = 0.15
    L.new(fine.outputs["Fac"], fs.inputs[0]); L.new(fs.outputs[0], height.inputs[0])
    final_col = dirty
    if panels:
        vor = N.new("ShaderNodeTexVoronoi"); vor.feature = 'DISTANCE_TO_EDGE'; vor.distance = 'CHEBYCHEV'
        vor.inputs["Scale"].default_value = panels; vor.inputs["Randomness"].default_value = 0.1   # low = near-rectangular plates
        L.new(tc.outputs["Object"], vor.inputs["Vector"])
        groove = N.new("ShaderNodeMapRange")       # 1 on the seam line, 0 on the plate
        groove.inputs["From Min"].default_value = 0.0; groove.inputs["From Max"].default_value = 0.022
        groove.inputs["To Min"].default_value = 1.0; groove.inputs["To Max"].default_value = 0.0
        L.new(vor.outputs["Distance"], groove.inputs["Value"])
        neg = N.new("ShaderNodeMath"); neg.operation = 'MULTIPLY'; neg.inputs[1].default_value = -1.0
        L.new(groove.outputs["Result"], neg.inputs[0]); L.new(neg.outputs[0], height.inputs[1])
        # dirt collects in the seams
        seamcol = N.new("ShaderNodeMix"); seamcol.data_type = 'RGBA'; seamcol.blend_type = 'MULTIPLY'
        sf = N.new("ShaderNodeMath"); sf.operation = 'MULTIPLY'; sf.inputs[1].default_value = 0.75
        L.new(groove.outputs["Result"], sf.inputs[0]); L.new(sf.outputs[0], seamcol.inputs["Factor"])
        L.new(dirty.outputs[2], seamcol.inputs[6]); seamcol.inputs[7].default_value = (0.12, 0.12, 0.12, 1)
        final_col = seamcol
    else:
        height.inputs[1].default_value = 0.0
    if hack > 0:
        final_col = add_hack(N, L, tc, final_col, hack)
    L.new(final_col.outputs[2], bsdf.inputs["Base Color"])
    # rounded edges (bevel normal) + seams / fine roughness (bump)
    bevn = N.new("ShaderNodeBevel"); bevn.inputs["Radius"].default_value = 0.012; bevn.samples = 8
    bump = N.new("ShaderNodeBump"); bump.inputs["Strength"].default_value = 0.6; bump.inputs["Distance"].default_value = 0.006
    L.new(height.outputs[0], bump.inputs["Height"]); L.new(bevn.outputs["Normal"], bump.inputs["Normal"])
    L.new(bump.outputs["Normal"], bsdf.inputs["Normal"])

    bsdf.inputs["Metallic"].default_value = metal
    bsdf.inputs["Roughness"].default_value = rough
    m.diffuse_color = (*base, 1)
    return m

def glow_mat(name, col, strength):
    m = bpy.data.materials.new(name)
    if m.node_tree is None:
        m.use_nodes = True
    b = m.node_tree.nodes.get("Principled BSDF")
    b.inputs["Base Color"].default_value = (*col, 1)
    b.inputs["Emission Color"].default_value = (*col, 1)
    b.inputs["Emission Strength"].default_value = strength
    m.diffuse_color = (*col, 1)
    return m

# dull, dirty off-white armour (not clean plastic), near-black red frame, dark gunmetal recesses
M_ARMOR  = metal_mat("Armor",  (0.58, 0.59, 0.58), (0.30, 0.31, 0.32), 0.25, 0.50, wear_amt=1.5, grime=0.85, panels=3.0, hack=1.0)
M_SILVER = metal_mat("Silver", (0.34, 0.35, 0.37), (0.70, 0.70, 0.72), 0.95, 0.32, wear_amt=0.9, grime=0.7, panels=4.5, hack=0.8)
M_FRAME  = metal_mat("Frame",  (0.10, 0.018, 0.018), (0.26, 0.08, 0.06), 0.60, 0.45, wear_amt=0.9, grime=0.8, hack=0.5)
M_DARK   = metal_mat("Gunmetal", (0.055, 0.06, 0.065), (0.30, 0.30, 0.32), 0.85, 0.40, wear_amt=0.8, grime=0.7, hack=0.4)
M_CABLE  = metal_mat("Cable",  (0.02, 0.02, 0.022), (0.07, 0.07, 0.08), 0.10, 0.60, wear_amt=0.3, grime=0.4)
M_WARN   = metal_mat("Warning", (0.60, 0.36, 0.05), (0.30, 0.28, 0.25), 0.20, 0.50, wear_amt=1.6, grime=0.8, hack=0.6)
M_GLOW   = glow_mat("Glow", (1.0, 0.05, 0.03), 10.0)

# =====================================================================
# part helpers - every part is tagged with the bone that moves it
# =====================================================================
parts = []   # (object, bone name without prefix)

def finish(o, m, bone, bevel=0.0):
    o.data.materials.append(m)
    if bevel > 0:
        md = o.modifiers.new("Bevel", "BEVEL")
        md.width = bevel; md.segments = 1
        md.limit_method = 'ANGLE'; md.angle_limit = R(40)
    parts.append((o, bone))
    return o

def box(size, loc, m, bone, rot=(0, 0, 0), bevel=0.02):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc, rotation=rot)
    o = bpy.context.active_object
    o.scale = size; bpy.ops.object.transform_apply(scale=True)
    return finish(o, m, bone, min(bevel, min(size) * 0.45) if bevel else 0)

def tbox(size, loc, m, bone, rot=(0, 0, 0), top=(1, 1), bot=(1, 1), shift=(0, 0), bevel=0.02):
    """tapered / wedge box. top / bot scale the +z / -z face in x, y; shift slides the +z face (metres)"""
    bpy.ops.mesh.primitive_cube_add(size=1)
    o = bpy.context.active_object
    for v in o.data.vertices:
        x, y, z = v.co.x * size[0], v.co.y * size[1], v.co.z * size[2]
        if z > 0:
            x, y = x * top[0] + shift[0], y * top[1] + shift[1]
        else:
            x, y = x * bot[0], y * bot[1]
        v.co = (x, y, z)
    o.location = loc; o.rotation_euler = rot
    return finish(o, m, bone, min(bevel, min(size) * 0.4) if bevel else 0)

def bolt(loc, rot, bone, r=0.018):
    """small hex bolt head; rot points its axis (cylinder Z) along the surface normal"""
    return cyl(r, 0.022, loc, M_SILVER, bone, rot=rot, verts=6)

def cyl(r, depth, loc, m, bone, rot=(0, 0, 0), verts=16, bevel=0.0):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=r, depth=depth, location=loc, rotation=rot)
    return finish(o := bpy.context.active_object, m, bone, bevel)

def pipe(points, r, m, bone):
    cu = bpy.data.curves.new("pipe", 'CURVE'); cu.dimensions = '3D'
    cu.bevel_depth = r; cu.use_fill_caps = True
    cu.bevel_resolution = 1; cu.resolution_u = 5
    sp = cu.splines.new('BEZIER'); sp.bezier_points.add(len(points) - 1)
    for bp, p in zip(sp.bezier_points, points):
        bp.co = p; bp.handle_left_type = bp.handle_right_type = 'AUTO'
    o = bpy.data.objects.new("pipe", cu); scene.collection.objects.link(o)
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    bpy.context.view_layer.objects.active = o
    bpy.ops.object.convert(target='MESH')
    return finish(bpy.context.active_object, m, bone)

def frame_z(d):
    """rotation whose local Z points along d, local X stays as close to world X as possible"""
    z = Vector(d).normalized()
    x = Vector((1, 0, 0)); x = (x - z * x.dot(z)).normalized()
    y = z.cross(x)
    return Matrix((x, y, z)).transposed().to_euler()

class Frame:
    """local placement frame: p(x, y, z) -> world point, rot(extra) -> world rotation"""
    def __init__(s, origin, rot):
        s.o = Vector(origin); s.M = Euler(rot).to_matrix()
    def p(s, x, y, z):
        return s.o + s.M @ Vector((x, y, z))
    def rot(s, extra=(0, 0, 0)):
        return (s.M @ Euler(extra).to_matrix()).to_euler()
    def box(s, size, local, m, bone, extra=(0, 0, 0), bevel=0.02):
        return box(size, s.p(*local), m, bone, s.rot(extra), bevel)
    def cyl(s, r, depth, local, m, bone, extra=(0, 0, 0), verts=16, bevel=0.0):
        return cyl(r, depth, s.p(*local), m, bone, s.rot(extra), verts, bevel)
    def tbox(s, size, local, m, bone, extra=(0, 0, 0), **kw):
        return tbox(size, s.p(*local), m, bone, s.rot(extra), **kw)
    def bolt(s, local, axis, bone, r=0.018):
        ax = {"x": ALONG_X, "y": (R(90), 0, 0), "z": (0, 0, 0)}[axis]
        return bolt(s.p(*local), s.rot(ax), bone, r)
    def seam(s, size, local, bone, extra=(0, 0, 0)):
        """thin dark strip standing 2-3 mm proud of a surface = panel line"""
        return box(size, s.p(*local), M_DARK, bone, s.rot(extra), bevel=0)
    def hazard(s, center, length, width, bone, n=5, axis="x"):
        """warning band on a +z facing surface: dark backing with diagonal amber stripes"""
        cx, cy, cz = center
        s.box((length, width, 0.008) if axis == "x" else (width, length, 0.008), (cx, cy, cz), M_DARK, bone, bevel=0)
        step = length / n
        for i in range(n):
            off = -length / 2 + step * (i + 0.5)
            loc = (cx + off, cy, cz + 0.004) if axis == "x" else (cx, cy + off, cz + 0.004)
            s.box((step * 0.42, width * 1.25, 0.008) if axis == "x" else (width * 1.25, step * 0.42, 0.008),
                  loc, M_WARN, bone, extra=(0, 0, R(40)), bevel=0)

def limb(p0, p1):
    """limb frame: origin p0, +z towards p1, +y = forward (-Y world) for downward limbs"""
    return Frame(p0, frame_z(Vector(p1) - Vector(p0))), (Vector(p1) - Vector(p0)).length

ALONG_X = (0, R(90), 0)   # cylinder axis -> world/local X

# =====================================================================
# joint positions (rest pose)
# =====================================================================
HIP_C  = Vector((0, 0.05, 1.00))
SPINE0 = Vector((0, 0.05, 1.22))
CHEST0 = Vector((0, -0.02, 1.58))
CHEST1 = Vector((0, -0.38, 2.08))
HEAD0, HEAD1 = Vector((0, -0.46, 2.06)), Vector((0, -0.62, 2.16))

def J(s):
    return dict(
        SHO0=Vector((0.20 * s, -0.20, 2.00)), SHO1=Vector((0.76 * s, -0.22, 2.12)),
        ELB=Vector((0.86 * s, -0.36, 1.42)), WRI=Vector((0.90 * s, -0.46, 0.58)), KNK=Vector((0.90 * s, -0.50, 0.16)),
        HIP=Vector((0.30 * s, 0.08, 1.02)), KNEE=Vector((0.36 * s, -0.02, 0.58)),
        ANK=Vector((0.37 * s, 0.08, 0.16)), TOE=Vector((0.37 * s, -0.30, 0.05)))

def SIDE(s):
    return "Left" if s > 0 else "Right"   # character's left = +X when facing -Y

# =====================================================================
# TORSO
# =====================================================================
WORLD = Frame((0, 0, 0), (0, 0, 0))

# --- hips: dark core, wedge codpiece, side tassets hiding the hip joints
tbox((0.62, 0.40, 0.26), (0, 0.05, 1.10), M_DARK, "Hips", bot=(0.8, 0.9), bevel=0.03)
tbox((0.44, 0.10, 0.30), (0, -0.19, 1.06), M_ARMOR, "Hips", rot=(R(12), 0, 0), bot=(0.55, 1), bevel=0.03)
box((0.30, 0.012, 0.012), (0, -0.247, 1.12), M_DARK, "Hips", rot=(R(12), 0, 0), bevel=0)
for s in (-1, 1):
    tbox((0.08, 0.34, 0.30), (0.37 * s, 0.03, 1.04), M_ARMOR, "Hips", rot=(0, R(8) * s, 0), bot=(1, 0.75), bevel=0.02)
    cyl(0.12, 0.20, (0.30 * s, 0.08, 1.02), M_FRAME, "Hips", rot=ALONG_X)
    bolt((0.415 * s, -0.06, 1.10), ALONG_X, "Hips"); bolt((0.415 * s, 0.10, 1.10), ALONG_X, "Hips")

# --- abdomen: narrow waist of exposed red-black frame, cables and pistons
SF, SL = limb(SPINE0, CHEST0)          # upward frame: +y = back, -y = front
SF.cyl(0.14, SL + 0.1, (0, 0, SL / 2), M_FRAME, "Spine", verts=12)
for z in (0.10, 0.22, 0.34):
    SF.cyl(0.185, 0.04, (0, 0, z), M_DARK, "Spine", verts=12)
for z in (0.08, 0.20, 0.32):
    SF.tbox((0.30, 0.08, 0.11), (0, 0.17, z), M_ARMOR, "Spine", top=(1.1, 1), bevel=0.02)
for z in (0.12, 0.27):
    SF.tbox((0.24, 0.06, 0.12), (0, -0.18, z), M_ARMOR, "Spine", top=(1.15, 1), bevel=0.02)
for s in (-1, 1):
    pipe([(0.10 * s, -0.08, 1.16), (0.17 * s, -0.19, 1.42), (0.12 * s, -0.24, 1.72)], 0.030, M_CABLE, "Spine")
    pipe([(0.19 * s, 0.04, 1.18), (0.25 * s, -0.03, 1.45), (0.22 * s, -0.12, 1.72)], 0.024, M_CABLE, "Spine")
    pipe([(0.15 * s, 0.10, 1.18), (0.21 * s, 0.10, 1.45), (0.18 * s, 0.02, 1.72)], 0.016, M_FRAME, "Spine")
    a, b = Vector((0.21 * s, 0.15, 1.18)), Vector((0.23 * s, 0.10, 1.66))
    pf, pl = limb(a, b)
    pf.cyl(0.032, pl, (0, 0, pl / 2), M_SILVER, "Spine", verts=10)
    pf.cyl(0.05, pl * 0.45, (0, 0, pl * 0.25), M_DARK, "Spine", verts=10)

# --- chest: wide at the shoulders, narrow at the waist, leaning forward 30 deg (-y local = front)
CF = Frame((0, -0.20, 1.85), (R(30), 0, 0))
C = "Chest"
CF.tbox((0.80, 0.66, 0.74), (0, 0, 0), M_ARMOR, C, bot=(0.70, 0.85), bevel=0.06)
for s in (-1, 1):   # two angled pectoral plates with a seam between them
    CF.tbox((0.40, 0.10, 0.36), (0.205 * s, -0.36, 0.13), M_ARMOR, C, extra=(R(-4), 0, R(-10) * s),
            bot=(0.8, 1), bevel=0.03)
    CF.seam((0.28, 0.012, 0.012), (0.20 * s, -0.418, 0.03), C, extra=(R(-4), 0, R(-10) * s))
    for dx in (-0.10, 0.0, 0.10):
        CF.bolt((0.205 * s + dx, -0.415, 0.27), "y", C)
    # side plates with vents
    CF.tbox((0.07, 0.50, 0.56), (0.42 * s, 0, 0.02), M_SILVER, C, bot=(1, 0.8), bevel=0.02)
    for z in (-0.12, -0.04, 0.04, 0.12):
        CF.box((0.02, 0.30, 0.03), (0.46 * s, -0.02, z), M_DARK, C, bevel=0)
CF.tbox((0.52, 0.09, 0.26), (0, -0.34, -0.21), M_ARMOR, C, extra=(R(-12), 0, 0), bot=(0.65, 1), bevel=0.025)
CF.seam((0.02, 0.02, 0.38), (0, -0.418, 0.12), C)
CF.tbox((0.72, 0.58, 0.08), (0, 0.03, 0.39), M_ARMOR, C, top=(0.9, 0.9), bevel=0.02)
CF.box((0.42, 0.26, 0.14), (0, -0.28, 0.33), M_DARK, C, bevel=0.02)          # collar around the head
CF.box((0.10, 0.02, 0.03), (0.28, -0.42, 0.26), M_GLOW, C, bevel=0)           # small status light
# brow / hood that juts out over the sunken head
tbox((0.50, 0.32, 0.10), (0, -0.60, 2.25), M_ARMOR, C, rot=(R(15), 0, 0), top=(0.8, 0.85), bot=(1, 1), bevel=0.025)
tbox((0.44, 0.06, 0.08), (0, -0.77, 2.20), M_SILVER, C, rot=(R(15), 0, 0), bevel=0.015)
for s in (-1, 1):
    pipe([CF.p(0.10 * s, -0.25, 0.30), (0.12 * s, -0.48, 2.10), (0.09 * s, -0.50, 1.98)], 0.022, M_CABLE, C)
# back: reactor with glowing slits behind a grille, cooling fins, warning band
CF.tbox((0.52, 0.30, 0.56), (0, 0.46, 0.02), M_SILVER, C, top=(0.85, 0.8), bevel=0.04)
for z in (-0.14, 0.0, 0.14):
    CF.box((0.34, 0.02, 0.045), (0, 0.615, z), M_GLOW, C, bevel=0)
for x in (-0.20, -0.10, 0.0, 0.10, 0.20):
    CF.tbox((0.035, 0.22, 0.14), (x, 0.40, 0.36), M_DARK, C, top=(1, 0.6), bevel=0.008)
CF.hazard((0, 0.20, 0.435), 0.50, 0.08, C, n=7)
# hatch over the reactor (weak point): hinged on its top edge, swings up and away from the back.
# Its own bone "BackHatch" (pivot = HATCH_PIVOT) is rotated by the game when the Crasher is hacked.
HB = "BackHatch"
HATCH_PIVOT = (0, 0.655, 0.25)              # CF local: top edge of the plate, middle of its thickness
HATCH_OPEN_DEG = 100                        # preview only: how far the hatch swings open
CF.box((0.44, 0.03, 0.50), (0, 0.655, 0.0), M_SILVER, HB, bevel=0.012)
for x in (-0.12, -0.04, 0.04, 0.12):        # ribs on the outside of the plate
    CF.box((0.03, 0.03, 0.38), (x, 0.685, 0.02), M_DARK, HB, bevel=0)
for s in (-1, 1):
    for z in (-0.21, 0.21):
        CF.bolt((0.19 * s, 0.672, z), "y", HB)
    # hinge knuckles fixed to the reactor (chest)
    CF.cyl(0.022, 0.07, (0.16 * s, 0.655, 0.25), M_FRAME, C, extra=ALONG_X, verts=10)
    CF.box((0.06, 0.09, 0.03), (0.16 * s, 0.61, 0.25), M_FRAME, C, bevel=0)
CF.box((0.30, 0.012, 0.05), (0, 0.672, -0.215), M_GLOW, HB, bevel=0)   # status strip on the hatch's lower edge
for s in (-1, 1):
    pipe([CF.p(0.20 * s, 0.40, 0.30), CF.p(0.42 * s, 0.25, 0.48), (0.62 * s, -0.08, 2.24)], 0.04, M_CABLE, C)
    pipe([CF.p(0.12 * s, 0.40, 0.32), CF.p(0.30 * s, 0.30, 0.52), (0.50 * s, -0.02, 2.28)], 0.03, M_CABLE, C)

# --- head: dark face sunk under the brow, V-shaped face plates, two hard red eyes
HF = Frame((0, -0.58, 2.06), (R(10), 0, 0))
H = "Head"
HF.tbox((0.30, 0.26, 0.22), (0, 0, 0), M_DARK, H, bot=(0.85, 0.9), bevel=0.03)
for s in (-1, 1):
    HF.tbox((0.12, 0.06, 0.20), (0.095 * s, -0.13, -0.03), M_ARMOR, H, extra=(0, 0, R(25) * s), bot=(0.7, 1), bevel=0.012)
    HF.box((0.055, 0.02, 0.035), (0.055 * s, -0.142, 0.055), M_GLOW, H, bevel=0)
HF.box((0.20, 0.012, 0.022), (0, -0.136, 0.055), M_GLOW, H, bevel=0)
for z in (-0.07, -0.10, -0.13):
    HF.box((0.10, 0.02, 0.014), (0, -0.142, z), M_SILVER, H, bevel=0)
HF.cyl(0.025, 0.10, (0.17, 0.02, 0.06), M_SILVER, H, extra=ALONG_X, verts=8)

# =====================================================================
# ARMS and LEGS
# =====================================================================
for s in (-1, 1):
    j = J(s); S = SIDE(s)
    SH, AR, FA, HA = S + "Shoulder", S + "Arm", S + "ForeArm", S + "Hand"
    UL_, LG, FT = S + "UpLeg", S + "Leg", S + "Foot"

    # --- shoulder: joint hidden under a faceted 3-layer pauldron
    cyl(0.17, 0.32, (0.60 * s, -0.22, 2.08), M_FRAME, SH, rot=ALONG_X)
    box((0.30, 0.30, 0.25), (0.40 * s, -0.20, 2.02), M_DARK, SH, bevel=0.03)
    for y in (-0.08, -0.34):
        pf, pl = limb((0.32 * s, y, 2.18), (0.72 * s, y, 2.02))
        pf.cyl(0.03, pl, (0, 0, pl / 2), M_SILVER, SH, verts=8)
        pf.cyl(0.045, pl * 0.4, (0, 0, pl * 0.2), M_DARK, SH, verts=8)
    P1 = Frame((0.74 * s, -0.20, 2.42), (R(-6), R(16) * s, 0))
    P1.tbox((0.70, 0.86, 0.26), (0, 0, 0), M_ARMOR, SH, top=(0.82, 0.8), bevel=0.05)
    P1.seam((0.012, 0.62, 0.012), (0.10 * s, 0, 0.131), SH)
    P1.seam((0.40, 0.012, 0.012), (0.0, 0.14, 0.131), SH)
    for dy in (-0.28, -0.14, 0.0, 0.14, 0.28):
        P1.bolt((-0.22 * s, dy, 0.13), "z", SH)
    P2 = Frame((1.00 * s, -0.20, 2.22), (0, R(50) * s, 0))
    P2.tbox((0.58, 0.80, 0.22), (0, 0, 0), M_ARMOR, SH, top=(0.88, 0.85), bevel=0.045)
    P2.hazard((0.0, -0.22, 0.112), 0.30, 0.09, SH, n=5)
    P3 = Frame((1.13 * s, -0.20, 1.98), (0, R(78) * s, 0))
    P3.tbox((0.44, 0.70, 0.18), (0, 0, 0), M_SILVER, SH, top=(0.88, 0.85), bevel=0.04)
    for dy in (-0.22, 0.0, 0.22):
        P3.bolt((0.0, dy, 0.092), "z", SH)
    tbox((0.62, 0.09, 0.20), (0.84 * s, -0.64, 2.30), M_SILVER, SH, rot=(R(-20), R(30) * s, 0), top=(0.8, 1), bevel=0.02)

    # --- upper arm: tapers towards the elbow
    UF, UL = limb(j["SHO1"], j["ELB"])        # +z = towards elbow, +y = front
    UF.cyl(0.11, UL, (0, 0, UL / 2), M_FRAME, AR, verts=12)
    UF.tbox((0.36, 0.38, 0.46), (0, 0.02, 0.34), M_ARMOR, AR, top=(0.78, 0.8), bevel=0.05)
    UF.tbox((0.06, 0.30, 0.36), (0.20 * s, 0, 0.32), M_SILVER, AR, top=(1, 0.75), bevel=0.015)
    UF.seam((0.30, 0.012, 0.012), (0, 0.215, 0.30), AR)
    for x in (0.09, -0.09):
        UF.cyl(0.028, 0.50, (x * s, -0.20, 0.42), M_SILVER, AR, verts=8)
        UF.cyl(0.042, 0.20, (x * s, -0.20, 0.25), M_DARK, AR, verts=8)

    # --- elbow (mostly hidden by a guard plate) + hammer forearm that widens towards the fist
    FF, FL = limb(j["ELB"], j["WRI"])
    cyl(0.12, 0.28, j["ELB"], M_FRAME, FA, rot=ALONG_X)
    FF.tbox((0.40, 0.16, 0.30), (0, -0.20, 0.04), M_ARMOR, FA, extra=(R(25), 0, 0), top=(1, 1), bot=(0.75, 0.6), bevel=0.03)
    FF.tbox((0.42, 0.44, 0.62), (0, 0.02, 0.44), M_ARMOR, FA, top=(1.2, 1.15), bevel=0.06)
    FF.tbox((0.08, 0.46, 0.56), (0.27 * s, 0.02, 0.46), M_SILVER, FA, top=(1, 1.18), bevel=0.02)
    for z in (0.28, 0.46, 0.64):
        FF.bolt((0.315 * s, 0.17, z), "x", FA); FF.bolt((0.315 * s, -0.13, z), "x", FA)
    for i, z in enumerate((0.24, 0.42, 0.60)):   # overlapping knuckle-side plates
        FF.tbox((0.40 + 0.04 * i, 0.06, 0.20), (0, 0.26 + 0.02 * i, z), M_SILVER, FA, extra=(R(-10), 0, 0),
                top=(1, 1), bot=(0.9, 1), bevel=0.012)
    FF.seam((0.012, 0.40, 0.012), (-0.215 * s, 0.02, 0.44), FA, extra=(R(90), 0, 0))
    FF.cyl(0.032, 0.62, (-0.17 * s, -0.24, 0.44), M_CABLE, FA, verts=8)
    FF.cyl(0.032, 0.62, (-0.06 * s, -0.26, 0.44), M_CABLE, FA, verts=8)
    FF.cyl(0.19, 0.09, (0, 0, FL - 0.03), M_DARK, FA, verts=16)
    pipe([UF.p(-0.12 * s, -0.12, 0.55), j["ELB"] + Vector((-0.16 * s, 0.10, -0.02)), FF.p(-0.16 * s, -0.20, 0.22)],
         0.025, M_CABLE, FA)

    # --- fist: dark palm, one heavy sloped knuckle guard, three thick fingers
    hx = j["KNK"].x
    tbox((0.42, 0.40, 0.32), (hx, -0.47, 0.34), M_DARK, HA, bot=(0.95, 0.9), bevel=0.03)
    tbox((0.50, 0.20, 0.30), (hx, -0.62, 0.26), M_ARMOR, HA, rot=(R(-15), 0, 0), top=(0.92, 0.55), bevel=0.03)
    for dx in (-0.15, 0.0, 0.15):
        tbox((0.13, 0.18, 0.12), (hx + dx, -0.60, 0.11), M_SILVER, HA, top=(1, 0.8), bevel=0.02)
        bolt((hx + dx, -0.725, 0.30), (R(90) - R(15), 0, 0), HA)
    tbox((0.44, 0.32, 0.08), (hx, -0.44, 0.53), M_ARMOR, HA, top=(0.8, 0.8), bevel=0.02)
    tbox((0.12, 0.20, 0.14), (hx - 0.25 * s, -0.55, 0.30), M_ARMOR, HA, top=(0.8, 0.8), bevel=0.02)

    # --- thigh: short, thick, tapering to the knee
    TF, TL = limb(j["HIP"], j["KNEE"])
    TF.cyl(0.10, TL, (0, 0, TL / 2), M_FRAME, UL_, verts=12)
    TF.tbox((0.34, 0.36, 0.38), (0, 0, 0.22), M_ARMOR, UL_, top=(0.85, 0.85), bevel=0.04)
    TF.tbox((0.05, 0.28, 0.30), (0.19 * s, 0, 0.20), M_SILVER, UL_, top=(1, 0.8), bevel=0.015)
    TF.seam((0.26, 0.012, 0.012), (0, 0.185, 0.16), UL_)
    TF.bolt((0.215 * s, 0.08, 0.12), "x", UL_); TF.bolt((0.215 * s, -0.08, 0.12), "x", UL_)

    # --- knee (big cap hides the joint) + shin widening to the ankle
    KF, KL = limb(j["KNEE"], j["ANK"])
    cyl(0.10, 0.24, j["KNEE"], M_FRAME, LG, rot=ALONG_X)
    KF.tbox((0.30, 0.14, 0.28), (0, 0.17, 0.0), M_ARMOR, LG, extra=(R(-15), 0, 0), top=(0.8, 0.8), bot=(0.7, 0.8), bevel=0.03)
    KF.cyl(0.09, KL, (0, 0, KL / 2), M_FRAME, LG, verts=12)
    KF.tbox((0.32, 0.30, 0.32), (0, 0.03, 0.24), M_ARMOR, LG, top=(1.12, 1.1), bevel=0.04)
    KF.tbox((0.22, 0.06, 0.26), (0, 0.20, 0.25), M_SILVER, LG, top=(1.15, 1), bevel=0.015)
    KF.cyl(0.032, 0.36, (0, -0.19, 0.20), M_SILVER, LG, verts=8)
    KF.cyl(0.05, 0.14, (0, -0.19, 0.08), M_DARK, LG, verts=8)

    # --- foot: dark sole, sloped armour top, one wedge toe cap
    fx = j["ANK"].x
    cyl(0.09, 0.24, j["ANK"], M_FRAME, FT, rot=ALONG_X)
    tbox((0.44, 0.58, 0.10), (fx, -0.08, 0.06), M_DARK, FT, bevel=0.02)
    tbox((0.40, 0.48, 0.10), (fx, -0.10, 0.16), M_ARMOR, FT, top=(0.75, 0.7), bevel=0.02)
    tbox((0.46, 0.20, 0.14), (fx, -0.42, 0.08), M_SILVER, FT, top=(0.85, 0.45), shift=(0, 0.03), bevel=0.02)
    tbox((0.28, 0.14, 0.14), (fx, 0.24, 0.09), M_ARMOR, FT, top=(0.8, 0.7), bevel=0.02)
    for dx in (-0.12, 0.12):
        bolt((fx + dx, -0.12, 0.215), (0, 0, 0), FT)

# =====================================================================
# armature
# =====================================================================
arm_data = bpy.data.armatures.new(NAME)
arm = bpy.data.objects.new(NAME, arm_data)
scene.collection.objects.link(arm)
bpy.ops.object.select_all(action='DESELECT')
bpy.context.view_layer.objects.active = arm; arm.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
EB = arm_data.edit_bones

def bone(name, head, tail, parent=None):
    eb = EB.new(P + name); eb.head = head; eb.tail = tail
    d = (Vector(tail) - Vector(head)).normalized()
    eb.align_roll(Vector((0, -1, 0)) if abs(d.y) < 0.7 else Vector((0, 0, 1)))
    if parent:
        eb.parent = EB[P + parent]; eb.use_connect = False
    return eb

bone("Hips", HIP_C, SPINE0)
bone("Spine", SPINE0, CHEST0, "Hips")
bone("Chest", CHEST0, CHEST1, "Spine")
bone("Head", HEAD0, HEAD1, "Chest")
# back hatch: head = hinge, tail along the hinge line (+X) -> the hatch opens by rotating around the bone's own axis
bone("BackHatch", CF.p(*HATCH_PIVOT), CF.p(0.10, HATCH_PIVOT[1], HATCH_PIVOT[2]), "Chest")
# weak point marker (no mesh): centre of the glowing reactor under the hatch, tail points out of the back
bone("BackCore", CF.p(0, 0.62, 0.0), CF.p(0, 0.72, 0.0), "Chest")
for s in (-1, 1):
    j = J(s); S = SIDE(s)
    bone(S + "Shoulder", j["SHO0"], j["SHO1"], "Chest")
    bone(S + "Arm", j["SHO1"], j["ELB"], S + "Shoulder")
    bone(S + "ForeArm", j["ELB"], j["WRI"], S + "Arm")
    bone(S + "Hand", j["WRI"], j["KNK"], S + "ForeArm")
    bone(S + "UpLeg", j["HIP"], j["KNEE"], "Hips")
    bone(S + "Leg", j["KNEE"], j["ANK"], S + "UpLeg")
    bone(S + "Foot", j["ANK"], j["TOE"], S + "Leg")
bpy.ops.object.mode_set(mode='OBJECT')

# =====================================================================
# apply modifiers, weight each part 100% to its bone, join into one mesh
# =====================================================================
objs = []
for o, bn in parts:
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = o; o.select_set(True)
    for md in list(o.modifiers):
        bpy.ops.object.modifier_apply(modifier=md.name)
    vg = o.vertex_groups.new(name=P + bn)
    vg.add(list(range(len(o.data.vertices))), 1.0, 'REPLACE')
    objs.append(o)
bpy.ops.object.select_all(action='DESELECT')
for o in objs: o.select_set(True)
bpy.context.view_layer.objects.active = objs[0]
bpy.ops.object.join()
mesh = bpy.context.active_object
mesh.name = mesh.data.name = NAME + "Mesh"
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
mesh.data.shade_smooth()
mesh.data.set_sharp_from_angle(angle=R(35))
mesh.parent = arm
mod = mesh.modifiers.new("Armature", "ARMATURE"); mod.object = arm

tris = sum(len(p.vertices) - 2 for p in mesh.data.polygons)
print("TRIS", tris, "DIMS", tuple(round(d, 3) for d in mesh.dimensions))

# =====================================================================
# UV + bake base colour (wear / grime included) into one texture
# =====================================================================
bpy.ops.object.select_all(action='DESELECT')
mesh.select_set(True); bpy.context.view_layer.objects.active = mesh
bpy.ops.object.mode_set(mode='EDIT')
bpy.ops.mesh.select_all(action='SELECT')
bpy.ops.uv.smart_project(angle_limit=R(60), island_margin=0.003, scale_to_bounds=True)
bpy.ops.object.mode_set(mode='OBJECT')

img = bpy.data.images.new(NAME + "_BaseColor", TEX_RES, TEX_RES, alpha=False)
SRC_MATS = [M_ARMOR, M_SILVER, M_FRAME, M_DARK, M_CABLE, M_WARN, M_GLOW]
for m in SRC_MATS:
    n = m.node_tree.nodes.new("ShaderNodeTexImage"); n.image = img
    m.node_tree.nodes.active = n
scene.render.engine = 'CYCLES'
scene.cycles.samples = 24
scene.cycles.device = 'CPU'
bpy.ops.object.bake(type='DIFFUSE', pass_filter={'COLOR'}, margin=6, use_clear=True)
img.filepath_raw = os.path.join(OUT, NAME + "_BaseColor.png"); img.file_format = 'PNG'
img.save()
print("BAKED")

# same UVs, armour broken open with cyan glow: swapped in by the game after the Crasher is hacked
img_h = bpy.data.images.new(NAME + "_BaseColor_Hacked", TEX_RES, TEX_RES, alpha=False)
for sw in HACK_SWITCHES:
    sw.outputs[0].default_value = 1.0
for m in SRC_MATS:
    n = m.node_tree.nodes.new("ShaderNodeTexImage"); n.image = img_h
    m.node_tree.nodes.active = n
bpy.ops.object.bake(type='DIFFUSE', pass_filter={'COLOR'}, margin=6, use_clear=True)
img_h.filepath_raw = os.path.join(OUT, NAME + "_BaseColor_Hacked.png"); img_h.file_format = 'PNG'
img_h.save()
for sw in HACK_SWITCHES:
    sw.outputs[0].default_value = 0.0
print("BAKED HACKED")

# tangent-space normal map: rounded edges + panel seams + fine surface roughness
img_n = bpy.data.images.new(NAME + "_Normal", TEX_RES, TEX_RES, alpha=False, is_data=True)
img_n.colorspace_settings.name = 'Non-Color'
for m in SRC_MATS:
    n = m.node_tree.nodes.new("ShaderNodeTexImage"); n.image = img_n
    m.node_tree.nodes.active = n
scene.render.bake.normal_space = 'TANGENT'
bpy.ops.object.bake(type='NORMAL', normal_space='TANGENT', margin=6, use_clear=True)
img_n.filepath_raw = os.path.join(OUT, NAME + "_Normal.png"); img_n.file_format = 'PNG'
img_n.save()
print("BAKED NORMAL")

# two materials only: the baked textures, and the red glow
baked = bpy.data.materials.new(NAME + "_Metal")
if baked.node_tree is None:
    baked.use_nodes = True
bn_ = baked.node_tree.nodes; b = bn_.get("Principled BSDF")
t = bn_.new("ShaderNodeTexImage"); t.image = img
baked.node_tree.links.new(t.outputs["Color"], b.inputs["Base Color"])
tn = bn_.new("ShaderNodeTexImage"); tn.image = img_n
nm = bn_.new("ShaderNodeNormalMap"); nm.space = 'TANGENT'
baked.node_tree.links.new(tn.outputs["Color"], nm.inputs["Color"])
baked.node_tree.links.new(nm.outputs["Normal"], b.inputs["Normal"])
b.inputs["Metallic"].default_value = 0.6
b.inputs["Roughness"].default_value = 0.38
for n in [n for n in M_GLOW.node_tree.nodes if n.type == 'TEX_IMAGE']:
    M_GLOW.node_tree.nodes.remove(n)
old = [s.material for s in mesh.material_slots]
idx = [1 if m == M_GLOW else 0 for m in old]
new_idx = [idx[p.material_index] for p in mesh.data.polygons]
mesh.data.materials.clear()
mesh.data.materials.append(baked); mesh.data.materials.append(M_GLOW)
mesh.data.polygons.foreach_set("material_index", new_idx)
mesh.data.update()

# =====================================================================
# animation helpers
#   rotations are given in WORLD axes (degrees) relative to the parent:
#   rx > 0 : torso leans forward / a hanging limb swings backward
#   ry     : given as "out" = sideways away from the body (mirrored per side)
# =====================================================================
scene.render.fps = 30
arm.animation_data_create()
PB = arm.pose.bones
REST = {pb.name: pb.bone.matrix_local.to_3x3() for pb in PB}
for pb in PB:
    pb.rotation_mode = 'QUATERNION'

def q_world(name, rx=0.0, ry=0.0, rz=0.0):
    Rw = Matrix.Rotation(R(rz), 3, 'Z') @ Matrix.Rotation(R(ry), 3, 'Y') @ Matrix.Rotation(R(rx), 3, 'X')
    M = REST[name]
    return (M.inverted() @ Rw @ M).to_quaternion()

def lerp(a, b, t):
    return a + (b - a) * t

def smooth(t):
    return t * t * (3 - 2 * t)

def mesh_min_z():
    dg = bpy.context.evaluated_depsgraph_get()
    ev = mesh.evaluated_get(dg)
    me = ev.to_mesh()
    co = np.empty(len(me.vertices) * 3, dtype=np.float32)
    me.vertices.foreach_get("co", co)
    ev.to_mesh_clear()
    return float(co[2::3].min())

def apply_pose(pose):
    """pose: {"bone": (rx, ry, rz), "Left*" mirrored automatically via side keys, "_loc": (x, y, z)}"""
    for pb in PB:
        pb.rotation_quaternion = (1, 0, 0, 0); pb.location = (0, 0, 0)
    for key, (rx, ry, rz) in pose.items():
        if key.startswith("_"):
            continue
        if key.startswith("*"):          # "*Arm" -> both sides, ry = outward, rz mirrored
            for s in (-1, 1):
                nm = P + SIDE(s) + key[1:]
                PB[nm].rotation_quaternion = q_world(nm, rx, -ry * s, rz * s)
        else:
            nm = P + key
            PB[nm].rotation_quaternion = q_world(nm, rx, ry, rz)
    loc = Vector(pose.get("_loc", (0, 0, 0)))
    PB[P + "Hips"].location = REST[P + "Hips"].inverted() @ loc

def key_all(frame):
    for pb in PB:
        pb.keyframe_insert("rotation_quaternion", frame=frame)
        pb.keyframe_insert("location", frame=frame)

def make_action(name, length, pose_fn, ground="lift"):
    """pose_fn(frame) -> pose dict. ground: 'lift' keeps the mesh above z=0, 'snap' also pulls it down to z=0"""
    act = bpy.data.actions.new(name); act.use_fake_user = True
    arm.animation_data.action = act
    lowest = 9.0
    for f in range(length + 1):
        pose = pose_fn(f)
        apply_pose(pose)
        bpy.context.view_layer.update()
        mz = mesh_min_z()
        snap = ground == "snap" or (callable(ground) and ground(f))
        if mz < 0 or snap:
            loc = Vector(pose.get("_loc", (0, 0, 0))); loc.z -= mz
            PB[P + "Hips"].location = REST[P + "Hips"].inverted() @ loc
            bpy.context.view_layer.update()
            mz = mesh_min_z()
        lowest = min(lowest, mz)
        key_all(f)
    print("ACTION", name, "frames", length, "lowest z", round(lowest, 3))
    return act

def blend(poses, f):
    """poses: [(frame, pose)], smoothstep between neighbours"""
    for (f0, a), (f1, b) in zip(poses, poses[1:]):
        if f0 <= f <= f1:
            t = smooth((f - f0) / (f1 - f0))
            keys = set(a) | set(b)
            out = {}
            for k in keys:
                va = a.get(k, (0, 0, 0)); vb = b.get(k, (0, 0, 0))
                out[k] = tuple(lerp(x, y, t) for x, y in zip(va, vb))
            return out
    return poses[-1][1]

TAU = 2 * math.pi

# ---------- Idle: heavy breathing, 60 f loop
def idle(f):
    t = TAU * f / 60
    br = math.sin(t)
    return {"Spine": (1.5 * br, 0, 0), "Chest": (2.0 * math.sin(t + 0.5), 0, 0),
            "Head": (-1.5 * br, 0, 4 * math.sin(t * 1)),
            "*Shoulder": (0, 1.5 * br, 0),
            "*Arm": (3 * math.sin(t + 1), 0, 0), "*ForeArm": (-3 - 3 * math.sin(t + 1.5), 0, 0),
            "*UpLeg": (-2 * (1 + br) / 2, 0, 0), "*Leg": (4 * (1 + br) / 2, 0, 0), "*Foot": (-2 * (1 + br) / 2, 0, 0),
            "_loc": (0, 0, -0.012 * (1 + br) / 2)}

# ---------- Walk: heavy stomping stride, 40 f loop (in place)
def walk_pose(f, length, stride, knee, lean, arm_back, arm_swing, bob):
    ph = TAU * f / length
    pose = {"Hips": (lean, 4 * math.sin(ph), 5 * math.sin(ph)),
            "Spine": (lean * 0.5, 0, -3 * math.sin(ph)),
            "Chest": (lean * 0.4 + 2 * math.cos(2 * ph), 0, -2 * math.sin(ph)),
            "Head": (-lean * 1.6, 0, 3 * math.sin(ph))}
    for s in (-1, 1):
        p = ph + (0 if s > 0 else math.pi)
        S = SIDE(s)
        up = -lean - stride * math.sin(p)
        kn = knee * max(0.0, math.cos(p)) + 8
        pose[S + "UpLeg"] = (up, 0, 0)
        pose[S + "Leg"] = (kn, 0, 0)
        pose[S + "Foot"] = (-(up + kn + lean) * 0.85, 0, 0)
        pose[S + "Arm"] = (arm_back + arm_swing * math.sin(p), -6 * s, 0)
        pose[S + "ForeArm"] = (-10 - 10 * max(0.0, -math.sin(p)), 0, 0)
    pose["_loc"] = (0, 0, -bob * math.sin(ph) ** 2 - 0.02)
    return pose

def walk(f):
    return walk_pose(f, 40, stride=22, knee=35, lean=4, arm_back=0, arm_swing=15, bob=0.06)

# ---------- Charge: low, leaning sprint with arms pulled back, 24 f loop
def charge(f):
    return walk_pose(f, 24, stride=32, knee=55, lean=18, arm_back=-20, arm_swing=12, bob=0.08)

# ---------- Attack: double-fist overhead slam, 48 f (one shot)
A_NEUTRAL = idle(0)
A_WINDUP = {"Spine": (-8, 0, 0), "Chest": (-15, 0, 0), "Head": (12, 0, 0),
            "*Shoulder": (0, -4, 0), "*Arm": (-150, 12, 0), "*ForeArm": (-40, 0, 0), "*Hand": (-10, 0, 0),
            "*UpLeg": (-4, 0, 0), "*Leg": (6, 0, 0), "*Foot": (-2, 0, 0), "_loc": (0, 0.06, 0.03)}
A_SLAM = {"Hips": (8, 0, 0), "Spine": (15, 0, 0), "Chest": (30, 0, 0), "Head": (-30, 0, 0),
          "*Shoulder": (0, 2, 0), "*Arm": (-100, 4, 0), "*ForeArm": (-10, 0, 0), "*Hand": (15, 0, 0),
          "*UpLeg": (-38, 0, 0), "*Leg": (50, 0, 0), "*Foot": (-20, 0, 0), "_loc": (0, -0.10, -0.18)}
A_HOLD = dict(A_SLAM); A_HOLD["Chest"] = (33, 0, 0); A_HOLD["_loc"] = (0, -0.10, -0.20)
# end of the long wind-up: pulled back a little further and lower, about to burst
A_WINDUP2 = dict(A_WINDUP); A_WINDUP2["Chest"] = (-19, 0, 0); A_WINDUP2["*Arm"] = (-158, 12, 0)
A_WINDUP2["*UpLeg"] = (-10, 0, 0); A_WINDUP2["*Leg"] = (14, 0, 0); A_WINDUP2["*Foot"] = (-4, 0, 0)
A_WINDUP2["_loc"] = (0, 0.08, -0.02)
# end of the recovery: still stuck in the slam, the chest has sagged slightly
A_HOLD2 = dict(A_HOLD); A_HOLD2["Chest"] = (35, 0, 0); A_HOLD2["Head"] = (-26, 0, 0)
# keyframes are 30 fps; the game plays them at 0.5 per frame (60 fps), so 1 key = 2 game frames
ATK_WINDUP_IN = 30      # reach the wind-up pose
ATK_WINDUP_END = 60     # wind-up done (= 120 game frames)
ATK_SLAM = 68           # fists hit the ground
ATK_SETTLE = 78         # impact settles
ATK_HOLD_END = ATK_SLAM + 90   # stay down (= 180 game frames after the hit)
ATK_LEN = ATK_HOLD_END + 14    # back to neutral
def attack(f):
    return blend([(0, A_NEUTRAL), (ATK_WINDUP_IN, A_WINDUP), (ATK_WINDUP_END, A_WINDUP2), (ATK_SLAM, A_SLAM),
                  (ATK_SETTLE, A_HOLD), (ATK_HOLD_END, A_HOLD2), (ATK_LEN, A_NEUTRAL)], f)

# ---------- Death: recoil, knees buckle, topple forward, 72 f (one shot)
D_RECOIL = {"Spine": (-10, 0, 0), "Chest": (-20, 0, 5), "Head": (20, 0, -10),
            "*Arm": (25, 20, 0), "*ForeArm": (-15, 0, 0), "_loc": (0, 0.08, 0.02)}
D_BUCKLE = {"Hips": (10, 0, 0), "Spine": (10, 0, 0), "Chest": (25, 0, 0), "Head": (25, 0, 0),
            "*Arm": (-45, 15, 0), "*ForeArm": (-20, 0, 0),
            "*UpLeg": (-70, 0, 0), "*Leg": (110, 0, 0), "*Foot": (-45, 0, 0), "_loc": (0, 0, -0.45)}
# face down on the floor: the hips pitch carries the legs backwards, so the legs only need a slight bend
D_FALL = {"Hips": (85, 0, 5), "Spine": (5, 0, 0), "Chest": (5, 0, 0), "Head": (-30, 0, 15),
          "*Arm": (-170, 30, 0), "*ForeArm": (-10, 0, 0), "*Hand": (20, 0, 0),
          "*UpLeg": (-10, 0, 0), "*Leg": (20, 0, 0), "*Foot": (20, 0, 0), "_loc": (0, -0.9, -0.8)}
D_REST = dict(D_FALL); D_REST["Head"] = (-25, 0, 25); D_REST["*Arm"] = (-165, 40, 0)
def death(f):
    return blend([(0, idle(0)), (10, D_RECOIL), (30, D_BUCKLE), (52, D_FALL), (72, D_REST)], f)

make_action("Idle", 60, idle)
make_action("Walk", 40, walk)
make_action("Charge", 24, charge)
make_action("Attack", ATK_LEN, attack)
make_action("Death", 72, death, ground=lambda f: f >= 30)   # once the knees give way, keep the body on the floor
arm.animation_data.action = bpy.data.actions["Idle"]
scene.frame_start, scene.frame_end = 0, 60
scene.frame_set(0)

bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, NAME + ".blend"))

# =====================================================================
# FBX export - same axis / unit settings as Mutant / Walker / Drone
# =====================================================================
bpy.ops.object.select_all(action='DESELECT')
arm.select_set(True); mesh.select_set(True)
bpy.context.view_layer.objects.active = arm
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, NAME + ".fbx"), use_selection=True, global_scale=1.0,
                         apply_unit_scale=False, apply_scale_options='FBX_SCALE_NONE',
                         axis_forward='-Z', axis_up='Y',
                         use_mesh_modifiers=False, mesh_smooth_type='FACE', path_mode='RELATIVE',
                         object_types={'ARMATURE', 'MESH'}, add_leaf_bones=False,
                         bake_anim=True, bake_anim_use_all_actions=True, bake_anim_use_nla_strips=False,
                         bake_anim_step=1.0, bake_anim_simplify_factor=0.0, bake_anim_force_startend_keying=True)
print("EXPORTED")

# =====================================================================
# previews (EEVEE): front / rear stills with a 1.8 m player-sized marker, plus an animation reel
# =====================================================================
world = bpy.data.worlds.new("W"); scene.world = world
if world.node_tree is None:
    world.use_nodes = True
wn, wl = world.node_tree.nodes, world.node_tree.links
bg = wn.get("Background")
wtc = wn.new("ShaderNodeTexCoord"); wsep = wn.new("ShaderNodeSeparateXYZ")
wl.new(wtc.outputs["Generated"], wsep.inputs[0])
ramp = wn.new("ShaderNodeValToRGB")
ramp.color_ramp.elements[0].position = 0.35; ramp.color_ramp.elements[0].color = (0.01, 0.015, 0.02, 1)
ramp.color_ramp.elements[1].position = 0.8; ramp.color_ramp.elements[1].color = (0.10, 0.12, 0.15, 1)
wmr = wn.new("ShaderNodeMapRange"); wmr.inputs["From Min"].default_value = -1
wl.new(wsep.outputs["Z"], wmr.inputs["Value"]); wl.new(wmr.outputs["Result"], ramp.inputs["Fac"])
wl.new(ramp.outputs["Color"], bg.inputs["Color"]); bg.inputs["Strength"].default_value = 0.8
for name, loc, e, c in (("Key", (4, -5, 6), 1300, (1, 0.95, 0.9)), ("Rim", (-3, 5, 3), 2200, (0.6, 0.8, 1)),
                        ("Fill", (-5, -3, 1), 180, (1, 1, 1)), ("Top", (0, 0, 6), 300, (1, 1, 1))):
    l = bpy.data.lights.new(name, "AREA"); l.energy = e; l.size = 3; l.color = c
    lo = bpy.data.objects.new(name, l); scene.collection.objects.link(lo)
    lo.location = loc
    lo.rotation_euler = (Vector((0, 0, 1.2)) - Vector(loc)).to_track_quat('-Z', 'Y').to_euler()
# floor + player-height marker (preview only, not exported)
bpy.ops.mesh.primitive_plane_add(size=12, location=(0, 0, 0))
floor = bpy.context.active_object
fm = bpy.data.materials.new("Floor")
if fm.node_tree is None:
    fm.use_nodes = True
fm.node_tree.nodes.get("Principled BSDF").inputs["Base Color"].default_value = (0.05, 0.055, 0.06, 1)
floor.data.materials.append(fm)
bpy.ops.mesh.primitive_cylinder_add(vertices=24, radius=0.25, depth=1.8, location=(1.9, 0.3, 0.9))
marker = bpy.context.active_object
mm = bpy.data.materials.new("Marker")
if mm.node_tree is None:
    mm.use_nodes = True
mb = mm.node_tree.nodes.get("Principled BSDF")
mb.inputs["Base Color"].default_value = (0.2, 0.45, 0.9, 1)
mb.inputs["Alpha"].default_value = 0.35
marker.data.materials.append(mm)

cam = bpy.data.objects.new("Cam", bpy.data.cameras.new("Cam")); scene.collection.objects.link(cam)
cam.data.lens = 32
scene.camera = cam
for eng in ("BLENDER_EEVEE", "BLENDER_EEVEE_NEXT"):
    try:
        scene.render.engine = eng; break
    except TypeError:
        pass
try:
    scene.view_settings.look = 'AgX - Medium High Contrast'
except Exception:
    pass

def aim(pos, target=(0, 0, 1.3)):
    cam.location = pos
    cam.rotation_euler = (Vector(target) - Vector(pos)).to_track_quat('-Z', 'Y').to_euler()

scene.render.resolution_x, scene.render.resolution_y = 1000, 1000
arm.animation_data.action = bpy.data.actions["Idle"]
scene.frame_set(0)
for suffix, pos in (("", (-2.0, -3.6, 0.9)), ("_rear", (2.0, 3.6, 0.9))):   # low angle, like the player looks up at it
    aim(pos, (0, 0, 1.45))
    scene.render.filepath = os.path.join(OUT, NAME + "_preview" + suffix + ".png")
    scene.render.image_settings.file_format = 'PNG'
    bpy.ops.render.render(write_still=True)
# rear view with the hatch open (preview only; the game opens it by rotating the BackHatch frame)
arm.animation_data.action = None
apply_pose(idle(0))
PB[P + "BackHatch"].rotation_quaternion = q_world(P + "BackHatch", HATCH_OPEN_DEG, 0, 0)
bpy.context.view_layer.update()
aim((2.0, 3.6, 0.9), (0, 0, 1.45))
scene.render.filepath = os.path.join(OUT, NAME + "_preview_rear_open.png")
bpy.ops.render.render(write_still=True)
aim((1.2, 2.2, 3.2), (0, 0.3, 1.9))
scene.render.filepath = os.path.join(OUT, NAME + "_preview_rear_open_top.png")
bpy.ops.render.render(write_still=True)
PB[P + "BackHatch"].rotation_quaternion = (1, 0, 0, 0)
arm.animation_data.action = bpy.data.actions["Idle"]
scene.frame_set(0)
# hacked look: hacked texture + glow material turned cyan (the game does the same swap)
t.image = img_h
glow_b = M_GLOW.node_tree.nodes.get("Principled BSDF")
glow_b.inputs["Base Color"].default_value = (*HACK_CYAN, 1); glow_b.inputs["Emission Color"].default_value = (*HACK_CYAN, 1)
for suffix, pos in (("_hacked", (-2.0, -3.6, 0.9)), ("_hacked_rear", (2.0, 3.6, 0.9))):
    aim(pos, (0, 0, 1.45))
    scene.render.filepath = os.path.join(OUT, NAME + "_preview" + suffix + ".png")
    bpy.ops.render.render(write_still=True)
t.image = img
glow_b.inputs["Base Color"].default_value = (1.0, 0.05, 0.03, 1); glow_b.inputs["Emission Color"].default_value = (1.0, 0.05, 0.03, 1)
print("STILLS")

if VIDEO:
    # play every action one after another (Walk / Charge twice) via NLA
    marker.hide_render = True
    arm.animation_data.action = None
    trk = arm.animation_data.nla_tracks.new()
    start = 0
    for nm, rep in (("Idle", 1), ("Walk", 2), ("Charge", 3), ("Attack", 1), ("Death", 1)):
        act = bpy.data.actions[nm]
        st = trk.strips.new(nm, start, act)
        st.repeat = rep
        start = int(st.frame_end) + 1
    scene.frame_start, scene.frame_end = 0, start - 1
    aim((-4.6, -5.6, 2.2))
    scene.render.resolution_x, scene.render.resolution_y = 800, 600
    try:
        scene.render.image_settings.media_type = 'VIDEO'
    except Exception:
        pass
    scene.render.image_settings.file_format = 'FFMPEG'
    scene.render.ffmpeg.format = 'MPEG4'
    scene.render.ffmpeg.codec = 'H264'
    scene.render.ffmpeg.constant_rate_factor = 'HIGH'
    scene.render.filepath = os.path.join(OUT, NAME + "_anim_preview.mp4")
    bpy.ops.render.render(animation=True)
print("DONE")
