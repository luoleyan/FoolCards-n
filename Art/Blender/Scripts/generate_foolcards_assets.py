"""
FoolCards-n M4 Blender 5.3 Asset Generator
==========================================
Generates 5 traceable, game-ready, UV-unwrapped, beveled 3D assets for Unreal Engine 5.9:
  1. SM_FoolCard           (10.0 x 14.6 x 0.28 cm; 3 material slots: MI_CardFront, MI_CardBack, MI_CardEdgeGold)
  2. SM_FoolTabletop       (240.0 x 140.0 x 14.0 cm; top surface at Z=0; 4 material slots)
  3. SM_FoolDeckShoe       (12.5 x 17.5 x 6.0 cm; bottom at Z=0; 3 material slots)
  4. SM_FoolDiscardTray    (13.0 x 18.0 x 2.8 cm; bottom at Z=0; 2 material slots)
  5. SM_ArenaPedestalPlaque(58.0 x 36.0 x 1.6 cm; bottom at Z=0; 3 material slots)

Coordinate & Scale Convention (Blender 5.3 -> UE 5.9):
  - Metric centimeters (unit_scale = 0.01 -> 1.0 Blender unit = 1.0 cm in UE 5.9)
  - Z-Up, +X Forward (away from player toward opponent), +Y Right (Left->Center->Right arenas)
  - Card front face (+Z) UV maps top-of-card to +X, right-of-card to +Y so cards read upright from player camera.
  - Exports both source .blend files (Art/Blender/Source/) and .fbx files (Art/Blender/Exports/),
    plus a deterministic ASSET_MANIFEST.md traceability ledger.

Run:
  blender --background --factory-startup --python Art/Blender/Scripts/generate_foolcards_assets.py
"""

import os
import math
import json
import bpy
import bmesh
from mathutils import Vector, Matrix

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
BLENDER_ROOT = os.path.dirname(SCRIPT_DIR)
SOURCE_DIR = os.path.join(BLENDER_ROOT, "Source")
EXPORT_DIR = os.path.join(BLENDER_ROOT, "Exports")
PROJECT_ROOT = os.path.dirname(os.path.dirname(BLENDER_ROOT))
SAMPLE_FRONT_TEX = os.path.join(PROJECT_ROOT, "ui", "prototype", "cards", "joker_big.png")
SAMPLE_BACK_TEX = os.path.join(PROJECT_ROOT, "ui", "prototype", "cards", "card_back.png")

os.makedirs(SOURCE_DIR, exist_ok=True)
os.makedirs(EXPORT_DIR, exist_ok=True)


def reset_scene_cm():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = 0.01  # 1 Blender unit == 1 Unreal cm
    scene.unit_settings.length_unit = 'CENTIMETERS'
    return scene


def make_pbr_material(name, base_color, metallic=0.0, roughness=0.5, emission_color=None, emission_strength=0.0, image_path=None):
    mat = bpy.data.materials.new(name=name)
    if bpy.app.version < (5, 0, 0):
        mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*base_color, 1.0)
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if emission_color and "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = (*emission_color, 1.0)
            bsdf.inputs["Emission Strength"].default_value = emission_strength

        if image_path and os.path.exists(image_path):
            tex_node = nt.nodes.new("ShaderNodeTexImage")
            img = bpy.data.images.load(image_path, check_existing=True)
            tex_node.image = img
            tex_node.location = (-360, 260)
            nt.links.new(tex_node.outputs["Color"], bsdf.inputs["Base Color"])
    return mat


def add_beveled_box(bm, center, size, bevel_width=0.0, bevel_segments=2, mat_index=0):
    """Create a box in bmesh centered at `center` with extents `size=(sx, sy, sz)`."""
    mat = Matrix.Translation(Vector(center)) @ Matrix.Diagonal((size[0], size[1], size[2], 1.0))
    ret = bmesh.ops.create_cube(bm, size=1.0, matrix=mat)
    verts = ret["verts"]
    faces = list({f for v in verts for f in v.link_faces})
    edges = list({e for v in verts for e in v.link_edges})
    for f in faces:
        f.material_index = mat_index

    if bevel_width > 0.0:
        bev = bmesh.ops.bevel(
            bm,
            geom=edges,
            offset=bevel_width,
            offset_type='OFFSET',
            segments=bevel_segments,
            profile=0.5,
            affect='EDGES',
            clamp_overlap=True,
        )
        for f in bev.get("faces", []):
            f.material_index = mat_index
        all_faces = list({f for v in bm.verts for f in v.link_faces})
        return all_faces
    return faces


def box_project_uvs(bm, scale=0.02):
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        n = f.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for loop in f.loops:
            co = loop.vert.co
            if az >= ax and az >= ay:
                u, v = co.y * scale + 0.5, co.x * scale + 0.5
            elif ax >= ay:
                u, v = co.y * scale + 0.5, co.z * scale + 0.5
            else:
                u, v = co.x * scale + 0.5, co.z * scale + 0.5
            loop[uv_layer].uv = (u, v)


def finalize_and_export(obj, asset_name, notes):
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)

    # Smooth normals on beveled edges with sharp angle threshold via mesh smoothing
    mesh = obj.data
    for poly in mesh.polygons:
        poly.use_smooth = False

    # Recompute normals outward cleanly
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()

    # Gather stats before saving/exporting
    depsgraph = bpy.context.evaluated_depsgraph_get()
    eval_obj = obj.evaluated_get(depsgraph)
    eval_mesh = eval_obj.to_mesh()
    eval_mesh.calc_loop_triangles()
    tri_count = len(eval_mesh.loop_triangles)
    vert_count = len(eval_mesh.vertices)
    uv_count = len(eval_mesh.uv_layers)
    mat_names = [m.name for m in eval_mesh.materials if m]
    bbox_corners = [obj.matrix_world @ Vector(c) for c in obj.bound_box]
    min_v = Vector((min(v.x for v in bbox_corners), min(v.y for v in bbox_corners), min(v.z for v in bbox_corners)))
    max_v = Vector((max(v.x for v in bbox_corners), max(v.y for v in bbox_corners), max(v.z for v in bbox_corners)))
    dims = max_v - min_v
    eval_obj.to_mesh_clear()

    blend_path = os.path.join(SOURCE_DIR, f"{asset_name}.blend")
    fbx_path = os.path.join(EXPORT_DIR, f"{asset_name}.fbx")

    bpy.ops.wm.save_as_mainfile(filepath=blend_path)
    bpy.ops.export_scene.fbx(
        filepath=fbx_path,
        use_selection=True,
        object_types={'MESH'},
        apply_unit_scale=True,
        apply_scale_options='FBX_SCALE_ALL',
        global_scale=1.0,
        axis_forward='X',
        axis_up='Z',
        mesh_smooth_type='FACE',
        use_mesh_modifiers=True,
        add_leaf_bones=False,
        path_mode='AUTO',
        embed_textures=False,
    )

    return {
        "asset_name": asset_name,
        "blend_rel": f"Art/Blender/Source/{asset_name}.blend",
        "fbx_rel": f"Art/Blender/Exports/{asset_name}.fbx",
        "ue_path": f"/Game/Meshes/{asset_name}",
        "vertices": vert_count,
        "triangles": tri_count,
        "uv_channels": uv_count,
        "materials": mat_names,
        "dims_cm": [round(dims.x, 3), round(dims.y, 3), round(dims.z, 3)],
        "bounds_min_cm": [round(min_v.x, 3), round(min_v.y, 3), round(min_v.z, 3)],
        "bounds_max_cm": [round(max_v.x, 3), round(max_v.y, 3), round(max_v.z, 3)],
        "notes": notes,
    }


def build_sm_fool_card():
    """
    SM_FoolCard: 14.6 cm (X, top-to-bottom height) x 10.0 cm (Y, left-to-right width) x 0.28 cm (Z, thickness)
    Rounded-corner tarot card with chamfered gilded rim and crisp planar [0,1] UVs on front (+Z) and back (-Z).
    """
    reset_scene_cm()
    half_x = 7.3   # Height 14.6 cm (+X is card top!)
    half_y = 5.0   # Width 10.0 cm (+Y is card right!)
    half_z = 0.14  # Thickness 0.28 cm
    corner_r = 0.55
    corner_segs = 5

    # Build 2D rounded rectangle outline in XY plane
    outline = []
    corners = [
        (half_x - corner_r, half_y - corner_r, 0.0, math.pi * 0.5),
        (-half_x + corner_r, half_y - corner_r, math.pi * 0.5, math.pi),
        (-half_x + corner_r, -half_y + corner_r, math.pi, math.pi * 1.5),
        (half_x - corner_r, -half_y + corner_r, math.pi * 1.5, math.pi * 2.0),
    ]
    for cx, cy, a0, a1 in corners:
        for s in range(corner_segs + 1):
            t = s / corner_segs
            ang = a0 + (a1 - a0) * t
            px = cx + math.cos(ang) * corner_r
            py = cy + math.sin(ang) * corner_r
            if not outline or (Vector((px, py)) - Vector(outline[-1])).length > 1e-4:
                outline.append((px, py))

    # Build 4 z-rings: bottom face, lower rim bevel, upper rim bevel, top face
    inset = 0.06
    bm = bmesh.new()

    def make_ring(z_val, shrink):
        verts = []
        for px, py in outline:
            sx = px * (1.0 - shrink / half_x)
            sy = py * (1.0 - shrink / half_y)
            verts.append(bm.verts.new((sx, sy, z_val)))
        return verts

    r_bot = make_ring(-half_z, inset)
    r_mid_bot = make_ring(-half_z * 0.55, 0.0)
    r_mid_top = make_ring(half_z * 0.55, 0.0)
    r_top = make_ring(half_z, inset)

    n = len(outline)
    # Connect rim strips -> Material slot 2 (MI_CardEdgeGold)
    for ring_a, ring_b in ((r_bot, r_mid_bot), (r_mid_bot, r_mid_top), (r_mid_top, r_top)):
        for i in range(n):
            j = (i + 1) % n
            f = bm.faces.new((ring_a[i], ring_a[j], ring_b[j], ring_b[i]))
            f.material_index = 2

    # Top face (+Z) -> Material slot 0 (MI_CardFront)
    center_top = bm.verts.new((0.0, 0.0, half_z))
    for i in range(n):
        j = (i + 1) % n
        f = bm.faces.new((center_top, r_top[i], r_top[j]))
        f.material_index = 0

    # Bottom face (-Z) -> Material slot 1 (MI_CardBack)
    center_bot = bm.verts.new((0.0, 0.0, -half_z))
    for i in range(n):
        j = (i + 1) % n
        f = bm.faces.new((center_bot, r_bot[j], r_bot[i]))
        f.material_index = 1

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)

    # Assign exact planar UVs compensating for Blender right-handed -> UE left-handed Y flip
    # so front (+Z) and back (-Z) tarot PNGs read 100% upright & non-mirrored left-to-right in UE 5.9!
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        for loop in f.loops:
            co = loop.vert.co
            if f.material_index == 0:
                # Front (+Z): Blender +Y becomes UE -Y (screen left), Blender -Y becomes UE +Y (screen right)
                u = 1.0 - (co.y + half_y) / (2.0 * half_y)
                v = (co.x + half_x) / (2.0 * half_x)
                loop[uv_layer].uv = (max(0.0, min(1.0, u)), max(0.0, min(1.0, v)))
            elif f.material_index == 1:
                # Back (-Z): mirrored opposite front so when flipped 180 deg it reads upright
                u = (co.y + half_y) / (2.0 * half_y)
                v = (co.x + half_x) / (2.0 * half_x)
                loop[uv_layer].uv = (max(0.0, min(1.0, u)), max(0.0, min(1.0, v)))
            else:
                u = (co.y + half_y) / (2.0 * half_y)
                v = (co.z + half_z) / (2.0 * half_z)
                loop[uv_layer].uv = (u, v)

    mesh = bpy.data.meshes.new("SM_FoolCard_Mesh")
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new("SM_FoolCard", mesh)
    bpy.context.collection.objects.link(obj)

    mat_front = make_pbr_material("MI_CardFront", (0.95, 0.93, 0.88), metallic=0.02, roughness=0.32, image_path=SAMPLE_FRONT_TEX)
    mat_back = make_pbr_material("MI_CardBack", (0.09, 0.16, 0.24), metallic=0.10, roughness=0.38, image_path=SAMPLE_BACK_TEX)
    mat_edge = make_pbr_material("MI_CardEdgeGold", (0.78, 0.62, 0.28), metallic=0.82, roughness=0.28)
    mesh.materials.append(mat_front)
    mesh.materials.append(mat_back)
    mesh.materials.append(mat_edge)

    return finalize_and_export(
        obj,
        "SM_FoolCard",
        "Rounded Tarot playing card (14.6x10.0x0.28 cm), planar edge-to-edge front/back UVs + beveled gilded rim."
    )


def build_sm_fool_tabletop():
    """
    SM_FoolTabletop: Ornate Fate Theater 2.5D Tabletop (140 cm depth X x 240 cm width Y x 14 cm height Z).
    Playing velvet felt surface sits strictly at Z = 0.0 cm.
    """
    reset_scene_cm()
    bm = bmesh.new()

    # 1. Recessed velvet playing felt surface (Z from -2.0 to 0.0) -> mat 1
    add_beveled_box(bm, (0.0, 0.0, -1.0), (124.0, 224.0, 2.0), bevel_width=0.2, bevel_segments=1, mat_index=1)

    # 2. Structural mahogany/dark-teal wood underbody -> mat 0
    add_beveled_box(bm, (0.0, 0.0, -8.0), (138.0, 238.0, 12.0), bevel_width=1.2, bevel_segments=2, mat_index=0)

    # 3. Four raised ornate beveled tabletop rail borders (Z from -2.0 to +2.4) -> mat 0
    # Front/Back rails (along Y)
    add_beveled_box(bm, (-66.0, 0.0, 0.2), (8.0, 240.0, 4.4), bevel_width=0.9, bevel_segments=2, mat_index=0)
    add_beveled_box(bm, (66.0, 0.0, 0.2), (8.0, 240.0, 4.4), bevel_width=0.9, bevel_segments=2, mat_index=0)
    # Left/Right rails (along X)
    add_beveled_box(bm, (0.0, -116.0, 0.2), (126.0, 8.0, 4.4), bevel_width=0.9, bevel_segments=2, mat_index=0)
    add_beveled_box(bm, (0.0, 116.0, 0.2), (126.0, 8.0, 4.4), bevel_width=0.9, bevel_segments=2, mat_index=0)

    # 4. Antique brass inlay strips along inner felt perimeter & lane dividers -> mat 2
    add_beveled_box(bm, (-61.5, 0.0, 0.15), (1.0, 223.0, 0.35), bevel_width=0.08, bevel_segments=1, mat_index=2)
    add_beveled_box(bm, (61.5, 0.0, 0.15), (1.0, 223.0, 0.35), bevel_width=0.08, bevel_segments=1, mat_index=2)
    add_beveled_box(bm, (0.0, -111.5, 0.15), (123.0, 1.0, 0.35), bevel_width=0.08, bevel_segments=1, mat_index=2)
    add_beveled_box(bm, (0.0, 111.5, 0.15), (123.0, 1.0, 0.35), bevel_width=0.08, bevel_segments=1, mat_index=2)

    # Two subtle vertical brass lane divider rails separating Left / Center / Right arenas
    add_beveled_box(bm, (0.0, -36.0, 0.12), (118.0, 0.7, 0.25), bevel_width=0.06, bevel_segments=1, mat_index=2)
    add_beveled_box(bm, (0.0, 36.0, 0.12), (118.0, 0.7, 0.25), bevel_width=0.06, bevel_segments=1, mat_index=2)

    # Corner brass cap plates
    for sx in (-66.0, 66.0):
        for sy in (-116.0, 116.0):
            add_beveled_box(bm, (sx, sy, 2.55), (9.2, 9.2, 0.6), bevel_width=0.18, bevel_segments=2, mat_index=2)

    # 5. Subtle sunken arena inlay mats under each of the 3 lanes -> mat 3
    for ay in (-72.0, 0.0, 72.0):
        add_beveled_box(bm, (0.0, ay, 0.05), (96.0, 62.0, 0.12), bevel_width=0.04, bevel_segments=1, mat_index=3)

    box_project_uvs(bm, scale=0.01)

    mesh = bpy.data.meshes.new("SM_FoolTabletop_Mesh")
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new("SM_FoolTabletop", mesh)
    bpy.context.collection.objects.link(obj)

    mesh.materials.append(make_pbr_material("MI_TableWoodFrame", (0.06, 0.08, 0.10), metallic=0.08, roughness=0.42))
    mesh.materials.append(make_pbr_material("MI_TableVelvetFelt", (0.03, 0.13, 0.18), metallic=0.0, roughness=0.86))
    mesh.materials.append(make_pbr_material("MI_TableBrassTrim", (0.76, 0.60, 0.28), metallic=0.88, roughness=0.26))
    mesh.materials.append(make_pbr_material("MI_ArenaPlateInlay", (0.05, 0.19, 0.25), metallic=0.05, roughness=0.72))

    return finalize_and_export(
        obj,
        "SM_FoolTabletop",
        "2.5D Fate Theater tabletop (140x240x14 cm), playing felt at Z=0, brass lane dividers and 3 recessed lane inlays."
    )


def build_sm_fool_deck_shoe():
    """
    SM_FoolDeckShoe: Ornate dark wood & brass Tarot card shoe holding the shared 54-card deck (17.5x12.5x6.0 cm).
    Bottom rests strictly at Z = 0.0 cm.
    """
    reset_scene_cm()
    bm = bmesh.new()

    # Base plinth (mat 0: dark wood)
    add_beveled_box(bm, (0.0, 0.0, 0.5), (17.5, 12.5, 1.0), bevel_width=0.22, bevel_segments=2, mat_index=0)
    # Left & Right side walls
    add_beveled_box(bm, (0.0, -5.7, 3.0), (16.8, 1.1, 4.6), bevel_width=0.2, bevel_segments=2, mat_index=0)
    add_beveled_box(bm, (0.0, 5.7, 3.0), (16.8, 1.1, 4.6), bevel_width=0.2, bevel_segments=2, mat_index=0)
    # Back stop wall (+X)
    add_beveled_box(bm, (8.1, 0.0, 3.2), (1.2, 12.4, 5.2), bevel_width=0.2, bevel_segments=2, mat_index=0)
    # Brass corner brackets & front lip (mat 1: brass)
    add_beveled_box(bm, (-8.1, 0.0, 1.3), (1.0, 12.5, 0.8), bevel_width=0.12, bevel_segments=2, mat_index=1)
    add_beveled_box(bm, (8.1, 0.0, 5.75), (1.3, 12.6, 0.45), bevel_width=0.1, bevel_segments=1, mat_index=1)
    # Recessed stacked deck body inside shoe (mat 2: gilded ivory card stack)
    add_beveled_box(bm, (-0.1, 0.0, 2.7), (14.4, 9.9, 3.4), bevel_width=0.14, bevel_segments=1, mat_index=2)

    box_project_uvs(bm, scale=0.05)

    mesh = bpy.data.meshes.new("SM_FoolDeckShoe_Mesh")
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new("SM_FoolDeckShoe", mesh)
    bpy.context.collection.objects.link(obj)

    mesh.materials.append(make_pbr_material("MI_ShoeWood", (0.08, 0.06, 0.06), metallic=0.05, roughness=0.40))
    mesh.materials.append(make_pbr_material("MI_ShoeBrass", (0.80, 0.64, 0.30), metallic=0.88, roughness=0.25))
    mesh.materials.append(make_pbr_material("MI_DeckStackSide", (0.84, 0.78, 0.64), metallic=0.25, roughness=0.48))

    return finalize_and_export(
        obj,
        "SM_FoolDeckShoe",
        "Theater wooden & brass card deck shoe (17.5x12.5x6.0 cm) with gilded internal deck block, bottom at Z=0."
    )


def build_sm_fool_discard_tray():
    """
    SM_FoolDiscardTray: Low-profile recessed brass & slate discard tray (18.0x13.0x2.8 cm). Bottom at Z=0.
    """
    reset_scene_cm()
    bm = bmesh.new()

    # Recessed floor (mat 0: dark slate velvet)
    add_beveled_box(bm, (0.0, 0.0, 0.35), (17.6, 12.6, 0.7), bevel_width=0.15, bevel_segments=1, mat_index=0)
    # 4 low rim walls (mat 1: brass/wood rim)
    add_beveled_box(bm, (-8.5, 0.0, 1.3), (1.0, 13.0, 2.2), bevel_width=0.18, bevel_segments=2, mat_index=1)
    add_beveled_box(bm, (8.5, 0.0, 1.3), (1.0, 13.0, 2.2), bevel_width=0.18, bevel_segments=2, mat_index=1)
    add_beveled_box(bm, (0.0, -6.0, 1.3), (16.4, 1.0, 2.2), bevel_width=0.18, bevel_segments=2, mat_index=1)
    add_beveled_box(bm, (0.0, 6.0, 1.3), (16.4, 1.0, 2.2), bevel_width=0.18, bevel_segments=2, mat_index=1)

    box_project_uvs(bm, scale=0.05)

    mesh = bpy.data.meshes.new("SM_FoolDiscardTray_Mesh")
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new("SM_FoolDiscardTray", mesh)
    bpy.context.collection.objects.link(obj)

    mesh.materials.append(make_pbr_material("MI_DiscardSlate", (0.05, 0.11, 0.15), metallic=0.10, roughness=0.68))
    mesh.materials.append(make_pbr_material("MI_DiscardBrass", (0.72, 0.56, 0.26), metallic=0.84, roughness=0.30))

    return finalize_and_export(
        obj,
        "SM_FoolDiscardTray",
        "Low-profile public discard pile tray (18.0x13.0x2.8 cm) with recessed slate floor and beveled brass walls."
    )


def build_sm_arena_pedestal_plaque():
    """
    SM_ArenaPedestalPlaque: Ornate beveled stage plaque for each of the 3 arenas (36.0x58.0x1.6 cm).
    Bottom at Z=0; top surface holds the 2 public cards cleanly at Z=1.2 cm.
    """
    reset_scene_cm()
    bm = bmesh.new()

    # Stepped dark slate base (mat 0)
    add_beveled_box(bm, (0.0, 0.0, 0.45), (36.0, 58.0, 0.9), bevel_width=0.25, bevel_segments=2, mat_index=0)
    # Recessed inner public-card plinth (mat 1)
    add_beveled_box(bm, (0.0, 0.0, 0.95), (31.0, 52.0, 0.5), bevel_width=0.15, bevel_segments=1, mat_index=1)
    # Decorative antique brass corner clasps + glowing rim bars (mat 2)
    add_beveled_box(bm, (-16.8, 0.0, 1.15), (1.2, 54.0, 0.45), bevel_width=0.10, bevel_segments=1, mat_index=2)
    add_beveled_box(bm, (16.8, 0.0, 1.15), (1.2, 54.0, 0.45), bevel_width=0.10, bevel_segments=1, mat_index=2)
    add_beveled_box(bm, (0.0, -27.4, 1.15), (33.0, 1.2, 0.45), bevel_width=0.10, bevel_segments=1, mat_index=2)
    add_beveled_box(bm, (0.0, 27.4, 1.15), (33.0, 1.2, 0.45), bevel_width=0.10, bevel_segments=1, mat_index=2)

    box_project_uvs(bm, scale=0.025)

    mesh = bpy.data.meshes.new("SM_ArenaPedestalPlaque_Mesh")
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new("SM_ArenaPedestalPlaque", mesh)
    bpy.context.collection.objects.link(obj)

    mesh.materials.append(make_pbr_material("MI_PlaqueSlate", (0.04, 0.14, 0.20), metallic=0.12, roughness=0.46))
    mesh.materials.append(make_pbr_material("MI_PlaqueInnerGlow", (0.08, 0.26, 0.34), metallic=0.08, roughness=0.58,
                                            emission_color=(0.18, 0.55, 0.58), emission_strength=0.35))
    mesh.materials.append(make_pbr_material("MI_PlaqueBrass", (0.82, 0.66, 0.32), metallic=0.88, roughness=0.24))

    return finalize_and_export(
        obj,
        "SM_ArenaPedestalPlaque",
        "Arena center stage pedestal plaque (36.0x58.0x1.6 cm) framing the 2 public cards with brass rim and subtle cyan glow."
    )


def write_manifest(records):
    blender_ver = bpy.app.version_string
    json_path = os.path.join(BLENDER_ROOT, "asset_manifest.json")
    with open(json_path, "w", encoding="utf-8") as f:
        json.dump({
            "blender_version": blender_ver,
            "unit_convention": "Metric Centimeters (scale_length=0.01, 1 BU = 1 UE cm)",
            "axis_convention": "Z-Up, +X Forward (towards opponent), +Y Right (Left->Center->Right)",
            "fbx_export_settings": {
                "apply_unit_scale": True,
                "apply_scale_options": "FBX_SCALE_ALL",
                "global_scale": 1.0,
                "axis_forward": "X",
                "axis_up": "Z",
                "mesh_smooth_type": "FACE",
                "embed_textures": False,
            },
            "assets": records,
        }, f, ensure_ascii=False, indent=2)

    md_lines = [
        "# FoolCards-n Blender 5.3 3D 资产追踪清单（M4 / G4）",
        "",
        f"- **生成工具版本**：`Blender {blender_ver}`",
        "- **生成脚本**：[generate_foolcards_assets.py](Scripts/generate_foolcards_assets.py)",
        "- **单位与朝向规范**：Metric Centimeters（`scale_length = 0.01`，1 Blender Unit = 1 UE cm）；`+Z` 向上、`+X` 朝向对手方、`+Y` 向右（左→中→右三场地）。",
        "- **FBX 导出参数**：`apply_unit_scale=True`, `apply_scale_options='FBX_SCALE_ALL'`, `global_scale=1.0`, `axis_forward='X'`, `axis_up='Z'`, `mesh_smooth_type='FACE'`, `embed_textures=False`。",
        "",
        "| 资产名 | 源文件 (`.blend`) | 导出文件 (`.fbx`) | UE 目标路径 | 尺寸 (X×Y×Z cm) | 顶点数 | 三角面数 | UV 通道 | 材质槽 | 说明 |",
        "| --- | --- | --- | --- | --- | ---: | ---: | ---: | --- | --- |",
    ]
    for r in records:
        d = r["dims_cm"]
        mats = ", ".join(r["materials"])
        md_lines.append(
            f"| `{r['asset_name']}` | `{r['blend_rel']}` | `{r['fbx_rel']}` | `{r['ue_path']}` | "
            f"{d[0]} × {d[1]} × {d[2]} | {r['vertices']} | {r['triangles']} | {r['uv_channels']} | `{mats}` | {r['notes']} |"
        )

    md_path = os.path.join(BLENDER_ROOT, "ASSET_MANIFEST.md")
    with open(md_path, "w", encoding="utf-8") as f:
        f.write("\n".join(md_lines) + "\n")


def main():
    records = [
        build_sm_fool_card(),
        build_sm_fool_tabletop(),
        build_sm_fool_deck_shoe(),
        build_sm_fool_discard_tray(),
        build_sm_arena_pedestal_plaque(),
    ]
    write_manifest(records)
    print(f"[FoolCards-M4] Generated {len(records)} Blender 5.3 assets successfully:")
    for r in records:
        print(f"  - {r['asset_name']}: {r['dims_cm']} cm, {r['triangles']} tris, {len(r['materials'])} mats -> {r['fbx_rel']}")


if __name__ == "__main__":
    main()
