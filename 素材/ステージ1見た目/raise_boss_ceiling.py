# ステージ1最後の部屋（ボス部屋）の天井を 2 倍の高さにする後処理。
# 入力: バックアップ（無ければ現在の FBX をバックアップしてから使う）。何度実行しても結果は同じ。
# usage: blender -b --factory-startup --python raise_boss_ceiling.py
import bpy, bmesh, os, shutil
import numpy as np
from mathutils import Vector

MODELS = r"C:\Users\SasakiTaiga\Documents\GitHub\WinterGame_2026\Project\data\stages\stage1\models"
BACKUP = os.path.join(os.path.dirname(os.path.abspath(__file__)), "backup_before_boss_ceiling")
os.makedirs(BACKUP, exist_ok=True)
for f in ["Stage1StaticCol.fbx", "Stage1StaticCol.mv1", "Stage1VisualDetail.fbx", "Stage1VisualDetail.mv1"]:
    if not os.path.exists(os.path.join(BACKUP, f)):
        shutil.copy2(os.path.join(MODELS, f), os.path.join(BACKUP, f))

FLOOR, OLD_TOP = 1.0, 7.01
RAISE = 6.0                                   # 床から天井まで 6m → 12m
IX0, IX1, IY0, IY1 = 56.04, 80.0, -9.0, 14.0  # 部屋の内側（Blender 座標, m）
DOOR_Y0, DOOR_Y1 = 0.01, 4.98                 # 西側入口
EPS = 0.12

def in_room(p, e=EPS):
    return IX0 - e <= p.x <= IX1 + e and IY0 - e <= p.y <= IY1 + e

def export(path):
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.export_scene.fbx(filepath=path, use_selection=False, object_types={'EMPTY', 'MESH'},
                             bake_space_transform=True, apply_unit_scale=False, apply_scale_options='FBX_SCALE_NONE',
                             path_mode='RELATIVE', embed_textures=False, use_tspace=True, mesh_smooth_type='FACE',
                             add_leaf_bones=False)

def world_bm(o):
    bm = bmesh.new(); bm.from_mesh(o.data); bm.transform(o.matrix_world)
    return bm

def write_bm(o, bm):
    bm.transform(o.matrix_world.inverted())
    bm.to_mesh(o.data); o.data.update(); bm.free()

def loose_parts(bm):
    seen, parts = set(), []
    for f in bm.faces:
        if f in seen:
            continue
        stack, comp = [f], []
        seen.add(f)
        while stack:
            g = stack.pop(); comp.append(g)
            for e in g.edges:
                for h in e.link_faces:
                    if h not in seen:
                        seen.add(h); stack.append(h)
        parts.append(comp)
    return parts

def part_info(comp):
    vs = {v for f in comp for v in f.verts}
    mn = Vector([min(v.co[i] for v in vs) for i in range(3)])
    mx = Vector([max(v.co[i] for v in vs) for i in range(3)])
    return vs, mn, mx, (mn + mx) / 2

# ================================================================ 見た目
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(BACKUP, "Stage1VisualDetail.fbx"))
obj = {o.name: o for o in bpy.data.objects}
root = next(o for o in bpy.data.objects if o.type == 'EMPTY')
# バックアップから読むとテクスチャがバックアップ側を指すので、FBX と同じ場所の Stage1VisualDetailTex に付け替える
for img in bpy.data.images:
    if img.filepath:
        img.filepath = os.path.join(MODELS, "Stage1VisualDetailTex", os.path.basename(bpy.path.abspath(img.filepath)))
        img.reload()

# 天井: 部屋の内側の面だけ切り離して持ち上げる
o = obj["Ceiling"]; bm = world_bm(o)
for co, no in [((IX0, 0, 0), (1, 0, 0)), ((IX1, 0, 0), (1, 0, 0)), ((0, IY0, 0), (0, 1, 0)), ((0, IY1, 0), (0, 1, 0))]:
    geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
    bmesh.ops.bisect_plane(bm, geom=geom, plane_co=co, plane_no=no)
region = {f for f in bm.faces if in_room(f.calc_center_median(), 0.0)}
border = [e for e in bm.edges if sum(f in region for f in e.link_faces) == 1]
bmesh.ops.split_edges(bm, edges=border)
region = {f for f in bm.faces if in_room(f.calc_center_median(), 0.0)}
for v in {v for f in region for v in f.verts}:
    v.co.z += RAISE
write_bm(o, bm)

# 天井付近の部品（照明・パイプ・LED帯）: 部屋の中にある部品を丸ごと上げる
for name in ["Lamp_Frame", "LED_White", "Pipe_Gray", "Pipe_Orange"]:
    o = obj[name]; bm = world_bm(o)
    for comp in loose_parts(bm):
        vs, mn, mx, c = part_info(comp)
        if in_room(c) and mn.z > FLOOR + 3.0:
            for v in vs:
                v.co.z += RAISE
    # 入口の通路側の照明が部屋側にはみ出している分を切り落とす
    geom = bm.verts[:] + bm.edges[:] + bm.faces[:]
    bmesh.ops.bisect_plane(bm, geom=geom, plane_co=(IX0, 0, 0), plane_no=(1, 0, 0))
    kill = [f for f in bm.faces if in_room(f.calc_center_median(), 0.0) and f.calc_center_median().x > IX0 + 0.01
            and FLOOR + 3.0 < f.calc_center_median().z < OLD_TOP + 0.1]
    print(name, "trimmed faces", len(kill))
    bmesh.ops.delete(bm, geom=kill, context='FACES')
    write_bm(o, bm)

# 壁の上端キャップ（部屋の南・北・東の壁）
o = obj["Top"]; bm = world_bm(o)
for comp in loose_parts(bm):
    vs, mn, mx, c = part_info(comp)
    if 56.0 < c.x < 81.1 and -10.1 < c.y < 15.1:
        for v in vs:
            v.co.z += RAISE
write_bm(o, bm)

# 壁: 部屋に面した壁面を 6m 上にもう 1 段積む（UV は縦 6m で 1 周するので継ぎ目なし）
o = obj["Wall"]; bm = world_bm(o)
uv = bm.loops.layers.uv.active
src = []
for comp in loose_parts(bm):
    vs, mn, mx, c = part_info(comp)
    if c.x > 55.9 and -10.1 < c.y < 15.1 and mn.z < FLOOR + 0.5:
        src += comp
dup = bmesh.ops.duplicate(bm, geom=src)
new_verts = [g for g in dup["geom"] if isinstance(g, bmesh.types.BMVert)]
for v in new_verts:
    v.co.z += RAISE
new_faces = [g for g in dup["geom"] if isinstance(g, bmesh.types.BMFace)]
for f in new_faces:
    for l in f.loops:
        l[uv].uv.y += 1.0
# 2 段目の下端（元の壁と重なる部分）を切り落とす
res = bmesh.ops.bisect_plane(bm, geom=new_faces + list({e for f in new_faces for e in f.edges}) + new_verts,
                             plane_co=(0, 0, OLD_TOP), plane_no=(0, 0, 1))
cand = set()
nv = {v for v in new_verts if v.is_valid} | {g for g in res["geom_cut"] if isinstance(g, bmesh.types.BMVert)}
for v in nv:
    cand |= set(v.link_faces)
kill = [f for f in cand if max(v.co.z for v in f.verts) <= OLD_TOP + 1e-4]
bmesh.ops.delete(bm, geom=kill, context='FACES')

# 入口の上の壁（x=IX0 の面, 両面）。UV は部屋の西面から最小二乗で求める
rows, us, vs_ = [], [], []
for f in bm.faces:
    if all(abs(v.co.x - IX0) < 0.02 for v in f.verts) and all(FLOOR - 0.5 < v.co.z < OLD_TOP + 0.1 for v in f.verts):
        for l in f.loops:
            rows.append((l.vert.co.y, l.vert.co.z, 1.0)); us.append(l[uv].uv.x); vs_.append(l[uv].uv.y)
A = np.array(rows)
cu = np.linalg.lstsq(A, np.array(us), rcond=None)[0]
cv = np.linalg.lstsq(A, np.array(vs_), rcond=None)[0]
print("door UV fit", cu, cv, "samples", len(rows))
z0, z1 = OLD_TOP - 0.05, OLD_TOP + RAISE + 0.05
pts = [(DOOR_Y0 - 0.02, z0), (DOOR_Y1 + 0.02, z0), (DOOR_Y1 + 0.02, z1), (DOOR_Y0 - 0.02, z1)]
for order in (pts, pts[::-1]):
    verts = [bm.verts.new((IX0, y, z)) for y, z in order]
    f = bm.faces.new(verts)
    f.material_index = 0
    for l, (y, z) in zip(f.loops, order):
        l[uv].uv = (cu[0] * y + cu[1] * z + cu[2], cv[0] * y + cv[1] * z + cv[2])
bm.normal_update()
write_bm(o, bm)

# 柱（床から天井まで伸びている小物）: 部屋の中のものを天井まで伸ばす
o = obj["Props"]; bm = world_bm(o)
n = 0
for comp in loose_parts(bm):
    vs, mn, mx, c = part_info(comp)
    if in_room(c) and mn.z < FLOOR + 0.02 and mx.z > OLD_TOP - 0.1:
        for v in vs:
            v.co.z = FLOOR + (v.co.z - FLOOR) * (OLD_TOP + RAISE - FLOOR) / (mx.z - FLOOR)
        n += 1
print("stretched pillar parts", n)
write_bm(o, bm)

export(os.path.join(MODELS, "Stage1VisualDetail.fbx"))
print("EXPORTED visual")

# ================================================================ 当たり判定
# 見た目 FBX と同じ親（root）・同じ書き出し設定に揃えて書き出す
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(BACKUP, "Stage1StaticCol.fbx"))
cols = []
for o in bpy.data.objects:
    if o.type != 'MESH':
        continue
    me = o.data.copy()
    me.transform(o.matrix_world)
    cols.append((o.name, me))
WALLS = {"Cube_1", "Cube__1_", "Cube__2_", "Cube__23_", "Cube__24_"}
for name, me in cols:
    if name in WALLS:
        for v in me.vertices:
            if v.co.z > OLD_TOP - 0.5:
                v.co.z += RAISE
# 入口の上を塞ぐ箱
bmb = bmesh.new()
bmesh.ops.create_cube(bmb, size=1.0)
for v in bmb.verts:
    v.co.x = 55.0 if v.co.x < 0 else IX0
    v.co.y = DOOR_Y0 - 0.05 if v.co.y < 0 else DOOR_Y1 + 0.05
    v.co.z = OLD_TOP - 0.05 if v.co.z < 0 else OLD_TOP + RAISE
lint = bpy.data.meshes.new("BossDoorLintel"); bmb.to_mesh(lint); bmb.free()
cols.append(("BossDoorLintel", lint))
# シーンを作り直すとメッシュが消えるので、座標と面を Python のリストに写しておく
cols = [(name, [tuple(v.co) for v in me.vertices], [tuple(p.vertices) for p in me.polygons]) for name, me in cols]

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(BACKUP, "Stage1VisualDetail.fbx"))
root = next(o for o in bpy.data.objects if o.type == 'EMPTY')
for o in [o for o in bpy.data.objects if o.type == 'MESH']:
    bpy.data.objects.remove(o, do_unlink=True)
inv = root.matrix_world.inverted()
colmat = bpy.data.materials.new("ProBuilderDefault")
for name, verts, faces in cols:
    me2 = bpy.data.meshes.new(name)
    me2.from_pydata(verts, [], faces)
    me2.materials.append(colmat)
    ob = bpy.data.objects.new(name, me2)
    bpy.context.scene.collection.objects.link(ob)
    ob.parent = root
    ob.matrix_parent_inverse = inv
export(os.path.join(MODELS, "Stage1StaticCol.fbx"))
print("EXPORTED collision")
