"""
FoolCards-n Luxury Desktop Application Icon 3D Renderer (Blender 5.3.1 Cycles).
Generates:
  - Art/Blender/Source/AppIcon_Emblem.blend
  - Art/UI/app_icon_master_1024.png (1024x1024 transparent RGBA squircle emblem)

Visual Identity:
  Directly honors FoolCards-n's Fate Theater / Celestial Tarot motif (card_back.png):
  - Deep midnight-teal lacquered squircle medallion with beveled brushed antique-gold frame
  - Subtle crimson-velvet & ivory gilded Tarot card silhouettes crossed behind the compass
  - Sculpted 3D faceted 8-point golden Fate Compass Star + astrolabe ring + 24 orbital beads
  - Luminous faceted turquoise Fate Prism Diamond core (#69F0DF) casting teal light onto the gold ridges
  - ZERO text so silhouette stays jewel-sharp from 16x16 taskbar to 256x256 desktop!
"""

import math
import os
import bpy
import bmesh
from mathutils import Vector, Euler

PROJECT_ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
BLEND_OUT = os.path.join(PROJECT_ROOT, "Art", "Blender", "Source", "AppIcon_Emblem.blend")
PNG_OUT = os.path.join(PROJECT_ROOT, "Art", "UI", "app_icon_master_1024.png")
os.makedirs(os.path.dirname(BLEND_OUT), exist_ok=True)
os.makedirs(os.path.dirname(PNG_OUT), exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_principled_mat(
    name,
    base_color,
    metallic=0.0,
    roughness=0.35,
    coat_weight=0.0,
    coat_roughness=0.1,
    emission_color=None,
    emission_strength=0.0,
):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    nt = mat.node_tree
    bsdf = nt.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*base_color, 1.0)
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness
    if "Coat Weight" in bsdf.inputs:
        bsdf.inputs["Coat Weight"].default_value = coat_weight
        bsdf.inputs["Coat Roughness"].default_value = coat_roughness
    if emission_color is not None and emission_strength > 0.0:
        bsdf.inputs["Emission Color"].default_value = (*emission_color, 1.0)
        bsdf.inputs["Emission Strength"].default_value = emission_strength
    return mat


def make_radial_teal_enamel_mat():
    mat = bpy.data.materials.new(name="M_IconTealEnamel")
    mat.use_nodes = True
    nt = mat.node_tree
    nodes = nt.nodes
    links = nt.links
    bsdf = nodes.get("Principled BSDF")

    tex_coord = nodes.new("ShaderNodeTexCoord")
    vec_math = nodes.new("ShaderNodeVectorMath")
    vec_math.operation = "LENGTH"

    map_range = nodes.new("ShaderNodeMapRange")
    map_range.inputs["From Min"].default_value = 0.0
    map_range.inputs["From Max"].default_value = 0.96
    map_range.inputs["To Min"].default_value = 0.0
    map_range.inputs["To Max"].default_value = 1.0

    ramp = nodes.new("ShaderNodeValToRGB")
    ramp.color_ramp.elements[0].position = 0.0
    ramp.color_ramp.elements[0].color = (0.032, 0.165, 0.215, 1.0)  # Deep jewel teal center
    e_mid = ramp.color_ramp.elements.new(0.55)
    e_mid.color = (0.010, 0.052, 0.088, 1.0)  # Midnight marine
    ramp.color_ramp.elements[1].position = 1.0
    ramp.color_ramp.elements[1].color = (0.004, 0.016, 0.034, 1.0)  # Abyssal obsidian border

    links.new(tex_coord.outputs["Object"], vec_math.inputs[0])
    links.new(vec_math.outputs["Value"], map_range.inputs["Value"])
    links.new(map_range.outputs["Result"], ramp.inputs["Fac"])
    links.new(ramp.outputs["Color"], bsdf.inputs["Base Color"])

    bsdf.inputs["Metallic"].default_value = 0.14
    bsdf.inputs["Roughness"].default_value = 0.36
    if "Coat Weight" in bsdf.inputs:
        bsdf.inputs["Coat Weight"].default_value = 0.55
        bsdf.inputs["Coat Roughness"].default_value = 0.28
    return mat


def squircle_points(radius, n_exp=4.4, segments=128):
    pts = []
    for i in range(segments):
        t = (2.0 * math.pi * i) / segments
        ct = math.cos(t)
        st = math.sin(t)
        x = radius * math.copysign(abs(ct) ** (2.0 / n_exp), ct)
        y = radius * math.copysign(abs(st) ** (2.0 / n_exp), st)
        pts.append((x, y))
    return pts


def create_squircle_slab(name, radius, z_bot, z_top, bevel_width, mat, n_exp=4.4, segments=128):
    bm = bmesh.new()
    pts = squircle_points(radius, n_exp=n_exp, segments=segments)
    bot_verts = [bm.verts.new((x, y, z_bot)) for (x, y) in pts]
    top_verts = [bm.verts.new((x, y, z_top)) for (x, y) in pts]
    bm.verts.ensure_lookup_table()

    bm.faces.new(list(reversed(bot_verts)))
    bm.faces.new(top_verts)
    for i in range(segments):
        j = (i + 1) % segments
        bm.faces.new([bot_verts[i], bot_verts[j], top_verts[j], top_verts[i]])

    if bevel_width > 0.0:
        bmesh.ops.bevel(
            bm,
            geom=list(bm.edges),
            offset=bevel_width,
            segments=4,
            profile=0.5,
            affect="EDGES",
            clamp_overlap=True,
        )

    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for p in mesh.polygons:
        p.use_smooth = True

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(mat)
    return obj


def create_squircle_frame_ring(name, r_outer, r_inner, z_bot, z_top, bevel_width, mat, n_exp=4.4, segments=128):
    bm = bmesh.new()
    out_pts = squircle_points(r_outer, n_exp=n_exp, segments=segments)
    in_pts = squircle_points(r_inner, n_exp=n_exp, segments=segments)

    ob = [bm.verts.new((x, y, z_bot)) for (x, y) in out_pts]
    ot = [bm.verts.new((x, y, z_top)) for (x, y) in out_pts]
    ib = [bm.verts.new((x, y, z_bot)) for (x, y) in in_pts]
    it = [bm.verts.new((x, y, z_top)) for (x, y) in in_pts]

    for i in range(segments):
        j = (i + 1) % segments
        bm.faces.new([ob[i], ob[j], ot[j], ot[i]])  # outer wall
        bm.faces.new([ib[j], ib[i], it[i], it[j]])  # inner wall
        bm.faces.new([ot[i], ot[j], it[j], it[i]])  # top cap
        bm.faces.new([ob[j], ob[i], ib[i], ib[j]])  # bottom cap

    if bevel_width > 0.0:
        bmesh.ops.bevel(
            bm,
            geom=list(bm.edges),
            offset=bevel_width,
            segments=3,
            profile=0.55,
            affect="EDGES",
            clamp_overlap=True,
        )

    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for p in mesh.polygons:
        p.use_smooth = True

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(mat)
    return obj


def create_rounded_card(name, w, h, thickness, corner_r, face_mat, rim_mat, loc, rot_deg):
    bm = bmesh.new()
    hw = w * 0.5
    hh = h * 0.5
    cr = min(corner_r, hw * 0.4, hh * 0.4)
    corner_segs = 6
    pts = []
    corners = [
        (hw - cr, hh - cr, 0.0, math.pi * 0.5),
        (-hw + cr, hh - cr, math.pi * 0.5, math.pi),
        (-hw + cr, -hh + cr, math.pi, math.pi * 1.5),
        (hw - cr, -hh + cr, math.pi * 1.5, math.pi * 2.0),
    ]
    for cx, cy, a0, a1 in corners:
        for s in range(corner_segs + 1):
            a = a0 + (a1 - a0) * (s / corner_segs)
            pts.append((cx + cr * math.cos(a), cy + cr * math.sin(a)))

    n = len(pts)
    bv = [bm.verts.new((x, y, -thickness * 0.5)) for (x, y) in pts]
    tv = [bm.verts.new((x, y, thickness * 0.5)) for (x, y) in pts]

    f_bot = bm.faces.new(list(reversed(bv)))
    f_bot.material_index = 0
    f_top = bm.faces.new(tv)
    f_top.material_index = 0
    for i in range(n):
        j = (i + 1) % n
        f = bm.faces.new([bv[i], bv[j], tv[j], tv[i]])
        f.material_index = 1

    # Add thin raised gold border trim on top face
    inset = 0.036
    inner_pts = []
    hw2 = hw - inset
    hh2 = hh - inset
    cr2 = max(0.01, cr - inset * 0.7)
    corners2 = [
        (hw2 - cr2, hh2 - cr2, 0.0, math.pi * 0.5),
        (-hw2 + cr2, hh2 - cr2, math.pi * 0.5, math.pi),
        (-hw2 + cr2, -hh2 + cr2, math.pi, math.pi * 1.5),
        (hw2 - cr2, -hh2 + cr2, math.pi * 1.5, math.pi * 2.0),
    ]
    for cx, cy, a0, a1 in corners2:
        for s in range(corner_segs + 1):
            a = a0 + (a1 - a0) * (s / corner_segs)
            inner_pts.append((cx + cr2 * math.cos(a), cy + cr2 * math.sin(a)))

    zt0 = thickness * 0.5
    zt1 = thickness * 0.5 + 0.012
    ro_b = [bm.verts.new((x, y, zt0)) for (x, y) in pts]
    ro_t = [bm.verts.new((x, y, zt1)) for (x, y) in pts]
    ri_b = [bm.verts.new((x, y, zt0)) for (x, y) in inner_pts]
    ri_t = [bm.verts.new((x, y, zt1)) for (x, y) in inner_pts]
    for i in range(n):
        j = (i + 1) % n
        for quad in (
            [ro_b[i], ro_b[j], ro_t[j], ro_t[i]],
            [ri_b[j], ri_b[i], ri_t[i], ri_t[j]],
            [ro_t[i], ro_t[j], ri_t[j], ri_t[i]],
        ):
            f = bm.faces.new(quad)
            f.material_index = 1

    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(face_mat)
    obj.data.materials.append(rim_mat)
    obj.location = Vector(loc)
    obj.rotation_euler = Euler([math.radians(a) for a in rot_deg], "XYZ")
    return obj


def create_faceted_compass_star(
    name, num_points, r_tip, r_valley, z_base, z_ridge, mat_bright, mat_shade, angle_offset_deg=0.0
):
    """Sculpted luxury watchmaker faceted star with crisp alternating champagne/bronze bevel planes."""
    bm = bmesh.new()
    v_center_top = bm.verts.new((0.0, 0.0, z_ridge))
    v_center_bot = bm.verts.new((0.0, 0.0, z_base))

    tips = []
    valleys = []
    step = (2.0 * math.pi) / num_points
    offset = math.radians(angle_offset_deg)

    for i in range(num_points):
        a_tip = offset + i * step
        a_val = offset + (i + 0.5) * step
        tips.append(bm.verts.new((r_tip * math.cos(a_tip), r_tip * math.sin(a_tip), z_base + 0.008)))
        valleys.append(bm.verts.new((r_valley * math.cos(a_val), r_valley * math.sin(a_val), z_base + 0.025)))

    for i in range(num_points):
        prev_v = valleys[(i - 1) % num_points]
        curr_t = tips[i]
        curr_v = valleys[i]
        # Left facet of spire (bright specular)
        f1 = bm.faces.new([v_center_top, prev_v, curr_t])
        f1.material_index = 0
        # Right facet of spire (deeper burnished gold for crisp jewel contrast!)
        f2 = bm.faces.new([v_center_top, curr_t, curr_v])
        f2.material_index = 1
        # Underside
        bm.faces.new([v_center_bot, curr_t, prev_v]).material_index = 1
        bm.faces.new([v_center_bot, curr_v, curr_t]).material_index = 1

    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    # Flat-shaded faceted star makes metallic ridges look razor sharp!
    for p in mesh.polygons:
        p.use_smooth = False

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(mat_bright)
    obj.data.materials.append(mat_shade)
    return obj


def create_faceted_diamond_gem(name, rx, ry, z_base, z_girdle, z_table, table_scale, mat):
    """High-craft elongated Fate Diamond Prism with crisp crown facets & luminous table."""
    bm = bmesh.new()
    # 8-vertex octagonal diamond outline stretched vertically like card_back's turquoise diamond
    angles = [0, 35, 90, 145, 180, 215, 270, 325]
    girdle = []
    table = []
    for a_deg in angles:
        a = math.radians(a_deg)
        ca = math.cos(a)
        sa = math.sin(a)
        # Sharpen top/bottom/left/right diamond points
        scale = 1.0 if (a_deg % 90 == 0) else 0.72
        gx = rx * scale * ca
        gy = ry * scale * sa
        girdle.append(bm.verts.new((gx, gy, z_girdle)))
        table.append(bm.verts.new((gx * table_scale, gy * table_scale, z_table)))

    v_bot = bm.verts.new((0.0, 0.0, z_base))
    n = len(angles)
    bm.faces.new(table)
    for i in range(n):
        j = (i + 1) % n
        bm.faces.new([girdle[i], girdle[j], table[j], table[i]])
        bm.faces.new([v_bot, girdle[j], girdle[i]])

    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for p in mesh.polygons:
        p.use_smooth = False

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(mat)
    return obj


def build_icon_scene():
    clear_scene()
    scene = bpy.context.scene

    # Materials (18k warm champagne gold, silky royal crimson & midnight indigo cards, faceted cyan gem)
    m_enamel = make_radial_teal_enamel_mat()
    m_gold_bright = make_principled_mat("M_GoldBright", (0.96, 0.69, 0.25), metallic=0.97, roughness=0.22)
    m_gold_antique = make_principled_mat("M_GoldAntique", (0.64, 0.42, 0.13), metallic=0.96, roughness=0.29)
    m_gold_deep = make_principled_mat("M_GoldDeep", (0.40, 0.25, 0.08), metallic=0.95, roughness=0.33)
    m_cyan_glow = make_principled_mat(
        "M_CyanHairline", (0.16, 0.85, 0.80), metallic=0.25, roughness=0.24,
        emission_color=(0.18, 0.88, 0.82), emission_strength=0.45
    )
    m_obsidian = make_principled_mat("M_ObsidianSocket", (0.008, 0.020, 0.036), metallic=0.12, roughness=0.22, coat_weight=0.5)
    m_crimson_card = make_principled_mat("M_CrimsonVelvetCard", (0.24, 0.024, 0.042), metallic=0.06, roughness=0.50, coat_weight=0.15)
    m_ivory_card = make_principled_mat("M_MidnightIndigoCard", (0.032, 0.072, 0.145), metallic=0.08, roughness=0.46, coat_weight=0.18)
    m_gem = make_principled_mat(
        "M_TurquoiseFateGem", (0.12, 0.92, 0.88), metallic=0.20, roughness=0.06, coat_weight=1.0,
        emission_color=(0.14, 0.94, 0.88), emission_strength=0.65
    )

    # 1. Squircle Medallion Base
    create_squircle_slab("IconBaseEnamel", 0.92, -0.08, 0.0, 0.025, m_enamel, n_exp=4.4, segments=144)

    # 2. Sleek Double Beveled 18k Gold Squircle Frame + Subtle Luminous Teal Groove
    create_squircle_frame_ring("OuterGoldBezel", 0.95, 0.878, -0.07, 0.056, 0.015, m_gold_bright, n_exp=4.4, segments=144)
    create_squircle_frame_ring("InnerCyanGroove", 0.858, 0.844, -0.01, 0.016, 0.003, m_cyan_glow, n_exp=4.4, segments=144)
    create_squircle_frame_ring("InnerGoldRim", 0.828, 0.808, -0.01, 0.026, 0.005, m_gold_antique, n_exp=4.4, segments=144)

    # 3. Delicate Inscribed Diamond Frame (homage to card_back.png's tall diamond geometry)
    create_squircle_frame_ring("DiamondFiligree", 0.72, 0.696, 0.0, 0.022, 0.004, m_gold_antique, n_exp=1.0, segments=4)

    # 4. Twin Crossed Gilded Tarot Cards behind the Fate Compass (Royal Crimson & Midnight Indigo Velvet!)
    create_rounded_card(
        "TarotCardLeft_Crimson", 0.56, 0.82, 0.020, 0.062,
        m_crimson_card, m_gold_bright, (-0.165, 0.01, 0.024), (0.0, 0.0, 17.0)
    )
    create_rounded_card(
        "TarotCardRight_Indigo", 0.56, 0.82, 0.020, 0.062,
        m_ivory_card, m_gold_bright, (0.165, 0.01, 0.044), (0.0, 0.0, -17.0)
    )

    # 5. Celestial Astrolabe Gold Ring + 24 Orbital Gold Beads cleanly above cards
    bpy.ops.mesh.primitive_torus_add(
        major_radius=0.525, minor_radius=0.022, major_segments=96, minor_segments=24, location=(0.0, 0.0, 0.088)
    )
    ring = bpy.context.active_object
    ring.name = "AstrolabeRing"
    ring.scale = (1.0, 1.0, 0.75)
    ring.data.materials.append(m_gold_bright)
    bpy.ops.object.shade_smooth()

    for i in range(24):
        a = (2.0 * math.pi * i) / 24.0
        bx = 0.440 * math.cos(a)
        by = 0.440 * math.sin(a)
        bpy.ops.mesh.primitive_uv_sphere_add(segments=14, ring_count=10, radius=0.013, location=(bx, by, 0.095))
        bead = bpy.context.active_object
        bead.name = f"OrbitBead_{i:02d}"
        bead.data.materials.append(m_cyan_glow if (i % 6 == 0) else m_gold_bright)
        bpy.ops.object.shade_smooth()

    # 6. Secondary 4-Point Diagonal Compass Rays
    create_faceted_compass_star(
        "FateStar_Secondary", 4, 0.46, 0.145, 0.092, 0.155, m_gold_antique, m_gold_deep, angle_offset_deg=45.0
    )

    # 7. Primary High-Relief 4-Point Celestial Fate Compass Star (gleaming 18k gold contrast!)
    create_faceted_compass_star(
        "FateStar_Primary", 4, 0.74, 0.172, 0.105, 0.235, m_gold_bright, m_gold_antique, angle_offset_deg=0.0
    )

    # 8. Center Obsidian Socket + Gold Bezel Collar + Faceted Luminous Turquoise Fate Diamond Gem!
    bpy.ops.mesh.primitive_cylinder_add(vertices=64, radius=0.172, depth=0.06, location=(0.0, 0.0, 0.195))
    socket = bpy.context.active_object
    socket.name = "CenterObsidianSocket"
    socket.data.materials.append(m_obsidian)
    bpy.ops.object.shade_smooth()

    bpy.ops.mesh.primitive_torus_add(
        major_radius=0.180, minor_radius=0.022, major_segments=64, minor_segments=20, location=(0.0, 0.0, 0.225)
    )
    collar = bpy.context.active_object
    collar.name = "CenterGoldCollar"
    collar.data.materials.append(m_gold_bright)
    bpy.ops.object.shade_smooth()

    create_faceted_diamond_gem(
        "FatePrismDiamondGem", rx=0.098, ry=0.142, z_base=0.215, z_girdle=0.248, z_table=0.295, table_scale=0.42, mat=m_gem
    )

    # 9. Four Subtle Art-Deco Corner Gold Jewels inside the squircle corners
    for cx, cy in ((-0.65, 0.65), (0.65, 0.65), (-0.65, -0.65), (0.65, -0.65)):
        create_faceted_diamond_gem(
            f"CornerPin_{cx}_{cy}", rx=0.042, ry=0.042, z_base=0.0, z_girdle=0.022, z_table=0.042, table_scale=0.45, mat=m_gold_bright
        ).location = Vector((cx, cy, 0.0))

    # 10. Orthographic Top-Down Camera (perfect pixel symmetry & crisp icon framing!)
    cam_data = bpy.data.cameras.new("IconCamera")
    cam_data.type = "ORTHO"
    cam_data.ortho_scale = 2.02
    cam_obj = bpy.data.objects.new("IconCamera", cam_data)
    bpy.context.collection.objects.link(cam_obj)
    cam_obj.location = Vector((0.0, 0.0, 4.0))
    cam_obj.rotation_euler = Euler((0.0, 0.0, 0.0), "XYZ")
    scene.camera = cam_obj

    # 11. Luxury Watchmaker Studio Lighting
    world = bpy.data.worlds.new("IconWorld")
    scene.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    bg.inputs["Color"].default_value = (0.04, 0.08, 0.12, 1.0)
    bg.inputs["Strength"].default_value = 0.65

    def add_area_light(name, loc, rot_deg, energy, size, color):
        ld = bpy.data.lights.new(name, type="AREA")
        ld.energy = energy
        ld.size = size
        ld.color = color
        lo = bpy.data.objects.new(name, ld)
        bpy.context.collection.objects.link(lo)
        lo.location = Vector(loc)
        lo.rotation_euler = Euler([math.radians(a) for a in rot_deg], "XYZ")

    # Warm champagne key from upper-left (larger softer diffuser for smooth luxury metallic gradients!)
    add_area_light("KeyChampagne", (-2.2, 2.3, 3.0), (-34, -32, 0), 210.0, 3.2, (1.0, 0.90, 0.72))
    # Cool celestial cyan rim from lower-right
    add_area_light("RimCyan", (2.4, -2.1, 2.2), (40, 40, 0), 120.0, 3.0, (0.36, 0.94, 0.90))
    # Overhead subtle warm specular kicker catching gold star top ridges
    add_area_light("TopKicker", (0.5, 0.8, 3.4), (-14, 10, 0), 85.0, 2.4, (1.0, 0.84, 0.56))

    # Central turquoise prism glow casting real teal illumination onto the sculpted gold star facets
    pl_data = bpy.data.lights.new("GemGlowLight", type="POINT")
    pl_data.energy = 10.0
    pl_data.shadow_soft_size = 0.15
    pl_data.color = (0.28, 0.96, 0.90)
    pl_obj = bpy.data.objects.new("GemGlowLight", pl_data)
    bpy.context.collection.objects.link(pl_obj)
    pl_obj.location = Vector((0.0, 0.0, 0.34))

    # 12. Render Config (Cycles CPU, AgX Punchy, Transparent Background, 1024x1024 RGBA)
    scene.render.engine = "CYCLES"
    scene.cycles.device = "CPU"
    scene.cycles.samples = 96
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 1024
    scene.render.resolution_y = 1024
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.render.image_settings.color_depth = "8"
    scene.render.filepath = PNG_OUT

    scene.view_settings.view_transform = "AgX"
    try:
        scene.view_settings.look = "AgX - Punchy"
    except Exception:
        pass
    scene.view_settings.exposure = 0.05

    bpy.ops.wm.save_as_mainfile(filepath=BLEND_OUT)
    bpy.ops.render.render(write_still=True)
    print(f"[FoolCards-Icon] Saved blend={BLEND_OUT} and rendered master PNG={PNG_OUT}")


if __name__ == "__main__":
    build_icon_scene()
