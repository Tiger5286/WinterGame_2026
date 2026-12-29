# チュートリアル用の箱型の地形とバリアをFBXで書き出すスクリプト
# 使い方: blender -b --factory-startup --python make_tutorial_stage.py
# 書き出した後、convert_mv1.ps1 でmv1に変換する
import bpy, os
import numpy as np

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
STAGES = os.path.join(ROOT, "Project", "data", "stages")
MODELS = os.path.join(STAGES, "tutorial", "models")
TEX = os.path.join(MODELS, "TutorialTex")
GRID = os.path.join(STAGES, "colTex", "GridBox_Default.png")
os.makedirs(TEX, exist_ok=True)

# 座標はすべてゲーム内の座標(x, 高さy, 奥行きz)
# コースは+z方向に進み、段差を登った先で右(+x方向)に曲がる
# (カメラのfarは5000なので、まっすぐ見通せる距離がそれより長くならないようにする)
BOTTOM = -600       # 足場と壁の下端(穴の底は作らない)
WALL_TOP = 700
HALF_W = 300        # 通路の幅の半分
ARENA_HALF_W = 800  # 戦闘エリアの幅の半分
WALL = 50           # 壁の厚さ

# 曲がり角の前(zの値)
START_Z = -1200
STEP1_Z = 1600      # 1段目(高さ70)
STEP2_Z = 2000      # 2段目(高さ140)
# 曲がり角の後の通路の中心と両端(zの値)
TURN_Z = 2400
TURN_Z0 = TURN_Z - HALF_W
TURN_Z1 = TURN_Z + HALF_W
ARENA_Z0 = TURN_Z - ARENA_HALF_W
ARENA_Z1 = TURN_Z + ARENA_HALF_W
# 曲がり角の後(xの値)
PIT_X = 900         # 穴の始まり
LAND_X = 1800       # 穴の終わり
ARENA_X = 2200      # 戦闘エリアの入口
END_X = 3800
OVERLAP = 10        # 同じ高さの床の継ぎ目に隙間が見えないように重ねる幅

# (マテリアル, x0, y0, z0, x1, y1, z1, 作らない面)
# 隣の床に隠れる側面は、縁が線になって見えてしまうので作らない
STAGE_BOXES = [
    ("Floor", -HALF_W, BOTTOM, START_Z, HALF_W, 0, STEP1_Z),
    ("Step", -HALF_W, BOTTOM, STEP1_Z, HALF_W, 70, STEP2_Z),
    ("Step", -HALF_W, BOTTOM, STEP2_Z, HALF_W + OVERLAP, 140, TURN_Z1, "+x"),
    ("Step", HALF_W, BOTTOM, TURN_Z0, PIT_X, 140, TURN_Z1, "-x"),
    ("Floor", LAND_X, BOTTOM, TURN_Z0, ARENA_X + OVERLAP, 40, TURN_Z1, "+x"),
    ("Floor", ARENA_X, BOTTOM, ARENA_Z0, END_X, 40, ARENA_Z1, "-x"),
    # 曲がり角の前の通路の壁
    ("Wall", -HALF_W - WALL, BOTTOM, START_Z - WALL, HALF_W + WALL, WALL_TOP, START_Z),
    ("Wall", -HALF_W - WALL, BOTTOM, START_Z, -HALF_W, WALL_TOP, TURN_Z1),
    ("Wall", HALF_W, BOTTOM, START_Z, HALF_W + WALL, WALL_TOP, TURN_Z0),
    # 曲がり角の後の通路の壁
    ("Wall", -HALF_W - WALL, BOTTOM, TURN_Z1, ARENA_X, WALL_TOP, TURN_Z1 + WALL),
    ("Wall", HALF_W + WALL, BOTTOM, TURN_Z0 - WALL, ARENA_X, WALL_TOP, TURN_Z0),
    # 戦闘エリアの壁
    ("Wall", ARENA_X - WALL, BOTTOM, ARENA_Z0 - WALL, ARENA_X, WALL_TOP, TURN_Z0 - WALL),
    ("Wall", ARENA_X - WALL, BOTTOM, TURN_Z1 + WALL, ARENA_X, WALL_TOP, ARENA_Z1 + WALL),
    ("Wall", ARENA_X, BOTTOM, ARENA_Z0 - WALL, END_X, WALL_TOP, ARENA_Z0),
    ("Wall", ARENA_X, BOTTOM, ARENA_Z1, END_X, WALL_TOP, ARENA_Z1 + WALL),
    ("Wall", END_X, BOTTOM, ARENA_Z0 - WALL, END_X + WALL, WALL_TOP, ARENA_Z1 + WALL),
]
# 戦闘エリアの入口をふさぐバリア
BARRIER_BOXES = [("Barrier", ARENA_X - 40, 40, TURN_Z0, ARENA_X - 10, WALL_TOP, TURN_Z1)]

COLORS = {
    "Floor": (0.50, 0.58, 0.66),
    "Step": (0.25, 0.75, 0.85),
    "Wall": (0.85, 0.87, 0.90),
    "Barrier": (1.00, 0.45, 0.20),
}

# 光が当たらない面の明るさ
GLOW = {"Floor": 0.4, "Step": 0.4, "Wall": 0.75, "Barrier": 0.4}
# 光が当たった面がさらに明るくなる量(壁は白飛びしないように小さくする)
DIFFUSE = {"Floor": 0.8, "Step": 0.8, "Wall": 0.2, "Barrier": 0.6}


def make_texture(name):
    """グリッド画像に色を付けた画像を作る"""
    src = bpy.data.images.load(GRID, check_existing=True)
    w, h = src.size
    a = np.empty(w * h * 4, dtype=np.float32)
    src.pixels.foreach_get(a)
    a = a.reshape(-1, 4)
    a[:, :3] *= np.array(COLORS[name], dtype=np.float32)
    a[:, 3] = 1.0
    img = bpy.data.images.new("Tutorial" + name, w, h, alpha=False)
    img.pixels.foreach_set(a.ravel())
    img.filepath_raw = os.path.join(TEX, "Tutorial" + name + ".png")
    img.file_format = 'PNG'
    img.save()
    return img


def make_material(name):
    mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    tex = nodes.new("ShaderNodeTexImage")
    tex.image = make_texture(name)
    # 光が当たらない面が真っ黒にならないように、少しだけ自分で光らせる
    bsdf = nodes["Principled BSDF"]
    bsdf.inputs["Emission Color"].default_value = (1.0, 1.0, 1.0, 1.0)
    bsdf.inputs["Emission Strength"].default_value = GLOW[name]
    d = DIFFUSE[name]
    bsdf.inputs["Base Color"].default_value = (d, d, d, 1.0)
    mat.node_tree.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    return mat


def export(boxes, file_name):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    names = sorted({b[0] for b in boxes})
    verts, faces, uvs, mats = [], [], [], []
    for name, x0, y0, z0, x1, y1, z1, *skip in boxes:
        # Blenderはzが上でメートル単位なので、yとzを入れ替えて1/100にする
        lo, hi = (x0 / 100, z0 / 100, y0 / 100), (x1 / 100, z1 / 100, y1 / 100)
        base = len(verts)
        for i in range(8):
            verts.append(tuple(hi[k] if i >> k & 1 else lo[k] for k in range(3)))
        # (面の向き, 頂点, UVに使う軸, 画像が鏡写しにならないようにUの向きを逆にするか)
        for side, face, (u, v), flip in (("-x", (0, 4, 6, 2), (1, 2), True), ("+x", (1, 3, 7, 5), (1, 2), False),
                                         ("-z", (0, 1, 5, 4), (0, 2), False), ("+z", (2, 6, 7, 3), (0, 2), True),
                                         ("-y", (0, 2, 3, 1), (0, 1), False), ("+y", (4, 5, 7, 6), (0, 1), False)):
            if side in skip:
                continue
            faces.append([base + i for i in face])
            uvs += [(-verts[base + i][u] if flip else verts[base + i][u], verts[base + i][v]) for i in face]     # 1mで画像1枚分
            mats.append(names.index(name))
    mesh = bpy.data.meshes.new(file_name)
    mesh.from_pydata(verts, [], faces)
    layer = mesh.uv_layers.new(name="UVMap")
    for i, uv in enumerate(uvs):
        layer.data[i].uv = uv
    for name in names:
        mesh.materials.append(make_material(name))
    mesh.polygons.foreach_set("material_index", mats)
    mesh.validate()
    # mv1に変換すると法線の奥行きの向きだけが逆になるので、先に逆にしておく
    normals = [c.vector.copy() for c in mesh.corner_normals]
    for n in normals:
        n.y = -n.y
    mesh.normals_split_custom_set(normals)
    bpy.context.collection.objects.link(bpy.data.objects.new(file_name, mesh))
    bpy.ops.export_scene.fbx(filepath=os.path.join(MODELS, file_name + ".fbx"), object_types={'MESH'},
                             bake_space_transform=True, apply_unit_scale=False,
                             apply_scale_options='FBX_SCALE_NONE', path_mode='RELATIVE',
                             embed_textures=False, mesh_smooth_type='FACE', add_leaf_bones=False)


export(STAGE_BOXES, "TutorialStage")
export(BARRIER_BOXES, "TutorialBarrier")
