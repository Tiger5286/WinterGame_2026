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
def metal_mat(name, base, wear, metal, rough, wear_amt=1.0, grime=0.6):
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
    L.new(dirty.outputs[2], bsdf.inputs["Base Color"])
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

M_ARMOR  = metal_mat("Armor",  (0.80, 0.81, 0.82), (0.50, 0.52, 0.55), 0.25, 0.42, wear_amt=1.1)
M_SILVER = metal_mat("Silver", (0.48, 0.50, 0.53), (0.78, 0.79, 0.81), 0.90, 0.30, wear_amt=0.7, grime=0.5)
M_FRAME  = metal_mat("Frame",  (0.20, 0.03, 0.03), (0.40, 0.12, 0.09), 0.60, 0.40, wear_amt=0.8, grime=0.7)
M_CABLE  = metal_mat("Cable",  (0.025, 0.025, 0.03), (0.08, 0.08, 0.09), 0.10, 0.60, wear_amt=0.3, grime=0.4)
M_GLOW   = glow_mat("Glow", (1.0, 0.05, 0.03), 8.0)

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
# --- hips
box((0.66, 0.42, 0.26), (0, 0.05, 1.10), M_SILVER, "Hips", bevel=0.04)
box((0.46, 0.07, 0.24), (0, -0.20, 1.08), M_ARMOR, "Hips", rot=(R(10), 0, 0), bevel=0.025)
box((0.40, 0.03, 0.04), (0, -0.245, 1.08), M_FRAME, "Hips", rot=(R(10), 0, 0), bevel=0)
for s in (-1, 1):
    box((0.06, 0.30, 0.24), (0.36 * s, 0.04, 1.06), M_ARMOR, "Hips", bevel=0.02)
    cyl(0.14, 0.16, (0.30 * s, 0.08, 1.02), M_FRAME, "Hips", rot=ALONG_X)

# --- abdomen: exposed red-black frame, cables and pistons
SF, SL = limb(SPINE0, CHEST0)
SF.cyl(0.17, SL + 0.1, (0, 0, SL / 2), M_FRAME, "Spine", verts=12)
for z in (0.10, 0.22, 0.34):
    SF.cyl(0.20, 0.045, (0, 0, z), M_SILVER, "Spine", verts=16)
for z in (0.08, 0.20, 0.32):
    SF.box((0.32, 0.08, 0.11), (0, 0.17, z), M_ARMOR, "Spine", bevel=0.02)    # back plates (+y = back for an upward frame)
for s in (-1, 1):
    pipe([(0.10 * s, -0.08, 1.16), (0.17 * s, -0.19, 1.42), (0.12 * s, -0.24, 1.72)], 0.032, M_CABLE, "Spine")
    pipe([(0.19 * s, 0.04, 1.18), (0.25 * s, -0.03, 1.45), (0.22 * s, -0.12, 1.72)], 0.026, M_CABLE, "Spine")
    a, b = Vector((0.21 * s, 0.15, 1.18)), Vector((0.23 * s, 0.10, 1.66))
    pf, pl = limb(a, b)
    pf.cyl(0.035, pl, (0, 0, pl / 2), M_SILVER, "Spine", verts=10)
    pf.cyl(0.05, pl * 0.45, (0, 0, pl * 0.25), M_FRAME, "Spine", verts=10)

# --- chest: big barrel of layered armour, leaning forward 30 deg (-y local = front)
CF = Frame((0, -0.20, 1.85), (R(30), 0, 0))
CF.box((0.78, 0.66, 0.72), (0, 0, 0), M_ARMOR, "Chest", bevel=0.07)
CF.box((0.66, 0.08, 0.34), (0, -0.36, 0.16), M_ARMOR, "Chest", bevel=0.03)
CF.box((0.60, 0.08, 0.30), (0, -0.35, -0.18), M_ARMOR, "Chest", extra=(R(-8), 0, 0), bevel=0.03)
CF.box((0.56, 0.03, 0.04), (0, -0.40, -0.01), M_FRAME, "Chest", bevel=0)
CF.box((0.70, 0.56, 0.07), (0, 0.02, 0.38), M_ARMOR, "Chest", bevel=0.025)
CF.box((0.40, 0.25, 0.12), (0, -0.26, 0.37), M_FRAME, "Chest", bevel=0.02)          # collar the head sits in
for s in (-1, 1):
    CF.box((0.07, 0.50, 0.56), (0.42 * s, 0, 0), M_SILVER, "Chest", bevel=0.02)
    CF.box((0.03, 0.40, 0.04), (0.46 * s, 0, 0.12), M_FRAME, "Chest", bevel=0)
    CF.box((0.03, 0.40, 0.04), (0.46 * s, 0, -0.12), M_FRAME, "Chest", bevel=0)
# back: reactor with glowing slits behind a grille + cooling fins
CF.box((0.52, 0.30, 0.56), (0, 0.46, 0.02), M_SILVER, "Chest", bevel=0.04)
for z in (-0.14, 0.0, 0.14):
    CF.box((0.34, 0.02, 0.045), (0, 0.615, z), M_GLOW, "Chest", bevel=0)
for x in (-0.18, -0.06, 0.06, 0.18):
    CF.box((0.03, 0.04, 0.46), (x, 0.625, 0.0), M_SILVER, "Chest", bevel=0)
for x in (-0.20, -0.10, 0.0, 0.10, 0.20):
    CF.box((0.04, 0.24, 0.14), (x, 0.42, 0.36), M_SILVER, "Chest", bevel=0.01)
for s in (-1, 1):   # power cables from the reactor up into the shoulders
    pipe([CF.p(0.20 * s, 0.40, 0.30), CF.p(0.42 * s, 0.25, 0.48), (0.62 * s, -0.08, 2.24)], 0.04, M_CABLE, "Chest")
    pipe([CF.p(0.12 * s, 0.40, 0.32), CF.p(0.30 * s, 0.30, 0.52), (0.50 * s, -0.02, 2.28)], 0.03, M_CABLE, "Chest")

# --- head: small sensor block sunk between the shoulders
HF = Frame((0, -0.56, 2.10), (R(10), 0, 0))
HF.box((0.30, 0.28, 0.22), (0, 0, 0), M_SILVER, "Head", bevel=0.04)
HF.box((0.26, 0.04, 0.09), (0, -0.13, 0.01), M_FRAME, "Head", bevel=0.01)
HF.box((0.22, 0.02, 0.045), (0, -0.152, 0.01), M_GLOW, "Head", bevel=0)
HF.box((0.36, 0.16, 0.07), (0, -0.06, 0.13), M_ARMOR, "Head", extra=(R(-15), 0, 0), bevel=0.02)
HF.box((0.20, 0.10, 0.07), (0, -0.10, -0.12), M_FRAME, "Head", bevel=0.015)
for s in (-1, 1):
    HF.box((0.05, 0.24, 0.18), (0.17 * s, -0.02, -0.02), M_ARMOR, "Head", bevel=0.015)

# =====================================================================
# ARMS and LEGS
# =====================================================================
for s in (-1, 1):
    j = J(s); S = SIDE(s)
    # --- shoulder joint + huge layered pauldron
    cyl(0.20, 0.36, (0.60 * s, -0.22, 2.08), M_FRAME, S + "Shoulder", rot=ALONG_X)
    box((0.30, 0.30, 0.25), (0.40 * s, -0.20, 2.02), M_FRAME, S + "Shoulder", bevel=0.03)
    box((0.62, 0.78, 0.24), (0.72 * s, -0.22, 2.44), M_ARMOR, S + "Shoulder", rot=(0, R(18) * s, 0), bevel=0.07)
    box((0.56, 0.72, 0.22), (0.96 * s, -0.22, 2.26), M_ARMOR, S + "Shoulder", rot=(0, R(48) * s, 0), bevel=0.06)
    box((0.46, 0.64, 0.20), (1.12 * s, -0.22, 2.00), M_ARMOR, S + "Shoulder", rot=(0, R(75) * s, 0), bevel=0.05)
    box((0.58, 0.05, 0.16), (0.80 * s, -0.62, 2.36), M_SILVER, S + "Shoulder", rot=(0, R(30) * s, 0), bevel=0.015)
    box((0.50, 0.04, 0.035), (0.84 * s, -0.20, 2.58), M_FRAME, S + "Shoulder", rot=(0, R(18) * s, 0), bevel=0)

    # --- upper arm
    UF, UL = limb(j["SHO1"], j["ELB"])
    UF.cyl(0.13, UL, (0, 0, UL / 2), M_FRAME, S + "Arm", verts=12)
    UF.box((0.34, 0.36, 0.44), (0, 0, 0.36), M_ARMOR, S + "Arm", bevel=0.05)
    UF.box((0.26, 0.06, 0.34), (0, 0.20, 0.38), M_SILVER, S + "Arm", bevel=0.015)
    UF.cyl(0.03, 0.50, (0.08 * s, -0.20, 0.40), M_SILVER, S + "Arm", verts=10)
    UF.cyl(0.03, 0.50, (-0.08 * s, -0.20, 0.40), M_SILVER, S + "Arm", verts=10)

    # --- elbow + massive hammer forearm
    cyl(0.15, 0.30, j["ELB"], M_FRAME, S + "ForeArm", rot=ALONG_X)
    FF, FL = limb(j["ELB"], j["WRI"])
    FF.box((0.48, 0.50, 0.62), (0, 0.02, 0.44), M_ARMOR, S + "ForeArm", bevel=0.07)
    FF.box((0.07, 0.44, 0.56), (0.27 * s, 0.02, 0.44), M_SILVER, S + "ForeArm", bevel=0.02)
    for z in (0.26, 0.44, 0.62):
        FF.box((0.38, 0.05, 0.07), (0, 0.28, z), M_SILVER, S + "ForeArm", bevel=0.01)
    FF.cyl(0.035, 0.62, (-0.18 * s, -0.24, 0.44), M_CABLE, S + "ForeArm", verts=8)
    FF.cyl(0.035, 0.62, (-0.06 * s, -0.26, 0.44), M_CABLE, S + "ForeArm", verts=8)
    FF.cyl(0.20, 0.10, (0, 0, FL - 0.02), M_FRAME, S + "ForeArm", verts=16)

    # --- fist (rests near the ground like a gorilla's knuckles)
    hx = j["KNK"].x
    box((0.46, 0.44, 0.36), (hx, -0.49, 0.33), M_SILVER, S + "Hand", bevel=0.04)
    box((0.40, 0.30, 0.06), (hx, -0.46, 0.53), M_ARMOR, S + "Hand", bevel=0.015)
    for dx in (-0.15, -0.05, 0.05, 0.15):
        box((0.10, 0.12, 0.12), (hx + dx, -0.66, 0.24), M_ARMOR, S + "Hand", bevel=0.02)
    box((0.10, 0.18, 0.12), (hx - 0.25 * s, -0.55, 0.32), M_ARMOR, S + "Hand", bevel=0.02)

    # --- thigh (short and thick)
    TF, TL = limb(j["HIP"], j["KNEE"])
    TF.cyl(0.10, TL, (0, 0, TL / 2), M_FRAME, S + "UpLeg", verts=12)
    TF.box((0.32, 0.34, 0.34), (0, 0, 0.22), M_ARMOR, S + "UpLeg", bevel=0.04)
    TF.box((0.05, 0.26, 0.28), (0.18 * s, 0, 0.20), M_SILVER, S + "UpLeg", bevel=0.015)

    # --- knee + shin
    cyl(0.13, 0.26, j["KNEE"], M_FRAME, S + "Leg", rot=ALONG_X)
    KF, KL = limb(j["KNEE"], j["ANK"])
    KF.box((0.26, 0.10, 0.22), (0, 0.16, 0.0), M_ARMOR, S + "Leg", extra=(R(-15), 0, 0), bevel=0.03)
    KF.cyl(0.09, KL, (0, 0, KL / 2), M_FRAME, S + "Leg", verts=12)
    KF.box((0.32, 0.30, 0.30), (0, 0.03, 0.24), M_ARMOR, S + "Leg", bevel=0.04)
    KF.cyl(0.035, 0.36, (0, -0.19, 0.20), M_SILVER, S + "Leg", verts=10)
    KF.cyl(0.05, 0.14, (0, -0.19, 0.08), M_FRAME, S + "Leg", verts=10)

    # --- foot: wide flat block, three toes
    fx = j["ANK"].x
    cyl(0.10, 0.24, j["ANK"], M_FRAME, S + "Foot", rot=ALONG_X)
    box((0.42, 0.56, 0.12), (fx, -0.06, 0.07), M_SILVER, S + "Foot", bevel=0.03)
    box((0.30, 0.30, 0.06), (fx, -0.12, 0.15), M_ARMOR, S + "Foot", bevel=0.015)
    box((0.28, 0.14, 0.14), (fx, 0.24, 0.09), M_ARMOR, S + "Foot", bevel=0.02)
    for dx in (-0.14, 0.0, 0.14):
        box((0.12, 0.16, 0.10), (fx + dx, -0.40, 0.055), M_ARMOR, S + "Foot", bevel=0.02)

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
SRC_MATS = [M_ARMOR, M_SILVER, M_FRAME, M_CABLE, M_GLOW]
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

# two materials only: the baked texture, and the red glow
baked = bpy.data.materials.new(NAME + "_Metal")
if baked.node_tree is None:
    baked.use_nodes = True
bn_ = baked.node_tree.nodes; b = bn_.get("Principled BSDF")
t = bn_.new("ShaderNodeTexImage"); t.image = img
baked.node_tree.links.new(t.outputs["Color"], b.inputs["Base Color"])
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
def attack(f):
    return blend([(0, A_NEUTRAL), (16, A_WINDUP), (24, A_SLAM), (34, A_HOLD), (48, A_NEUTRAL)], f)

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
make_action("Attack", 48, attack)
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
ramp.color_ramp.elements[1].position = 0.8; ramp.color_ramp.elements[1].color = (0.35, 0.45, 0.55, 1)
wmr = wn.new("ShaderNodeMapRange"); wmr.inputs["From Min"].default_value = -1
wl.new(wsep.outputs["Z"], wmr.inputs["Value"]); wl.new(wmr.outputs["Result"], ramp.inputs["Fac"])
wl.new(ramp.outputs["Color"], bg.inputs["Color"]); bg.inputs["Strength"].default_value = 0.8
for name, loc, e, c in (("Key", (4, -5, 6), 3000, (1, 0.95, 0.9)), ("Rim", (-3, 5, 3), 2000, (0.6, 0.8, 1)),
                        ("Fill", (-5, -3, 1), 600, (1, 1, 1)), ("Top", (0, 0, 6), 800, (1, 1, 1))):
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
cam.data.lens = 45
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
for suffix, pos in (("", (-3.6, -6.4, 2.4)), ("_rear", (3.6, 6.4, 2.4))):
    aim(pos)
    scene.render.filepath = os.path.join(OUT, NAME + "_preview" + suffix + ".png")
    scene.render.image_settings.file_format = 'PNG'
    bpy.ops.render.render(write_still=True)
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
