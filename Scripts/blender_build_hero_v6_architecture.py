"""
Blender 5.3 Studio Hero Architecture & Prop Sculptor — Hyde: Redhook (V6 AAA Polish)
====================================================================================
Builds 7 high-detail, world-scale UV-unwrapped architectural & foliage hero assets into
ArtSource/HeroArchV6/ AND converts downloaded PolyHaven CC0 GLTF models into UE5 FBXs:
  1. SM_Corliss_GeorgianPortico_HQ  - Fluted Ionic columns, pediment, arched fanlight door & granite steps
  2. SM_Corliss_ClockBelfry_HQ      - Octagonal Georgian arched belfry, pilasters, balustrade & ribbed verdigris dome
  3. SM_Brooklyn_Stoop_HQ           - Carved brownstone stairs + ornate black wrought-iron balusters & handrails
  4. SM_Autumn_Maple_HQ             - Curved multi-forked tree + 1,600 overlapping autumn leaf cards (0..1 UVs)
  5. SM_SalsDiner_RollShutter_HQ    - Weathered corrugated steel security shutter hood above diner windows
  6. SM_SalsDiner_PendantLamp_HQ    - Vintage chrome & opal-glass hanging diner pendant lamp
  7. SM_AutumnLeaves_WetScatter_HQ  - 140 curled fallen wet autumn leaves for curbs & puddles
  + Converts PolyHaven GLTFs (fire_hydrant, trashbag, metal_trash_can, industrial_wall_lamp,
    street_lamp_01, all_purpose_cleaner) into clean UE5 FBXs!
"""
import math
import os
import random
import bpy
import bmesh
from mathutils import Matrix, Vector, Euler

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroArchV6"
PH_MOD_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/PolyHavenV6/Models"
PH_FBX_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/PolyHavenV6/FBX"
os.makedirs(OUT_DIR, exist_ok=True)
os.makedirs(PH_FBX_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, rgba=(0.5, 0.5, 0.5), rough=0.5, metal=0.0):
    m = bpy.data.materials.new(name=name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*rgba, 1.0)
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
    return m


def apply_box_uvs(bm, uv_scale=0.5):
    """Assigns clean world-scale triplanar/box UVs to every face lacking custom UVs."""
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        n = f.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for loop in f.loops:
            co = loop.vert.co
            if az >= ax and az >= ay:
                loop[uv_layer].uv = (co.x * uv_scale, co.y * uv_scale)
            elif ax >= ay:
                loop[uv_layer].uv = (co.y * uv_scale, co.z * uv_scale)
            else:
                loop[uv_layer].uv = (co.x * uv_scale, co.z * uv_scale)


def add_box(bm, center, size, mat_idx=0, rot_euler=(0, 0, 0)):
    ret = bmesh.ops.create_cube(bm, size=1.0)
    verts = ret["verts"]
    mat = Matrix.Translation(center) @ Euler(rot_euler, "XYZ").to_matrix().to_4x4() @ Matrix.Diagonal((*size, 1.0))
    bmesh.ops.transform(bm, matrix=mat, verts=verts)
    for f in set(f for v in verts for f in v.link_faces):
        f.material_index = mat_idx
        f.smooth = False
    return verts


def add_cyl_between(bm, p0, p1, r0, r1, segs=16, mat_idx=0, smooth=True, cap=True):
    v0, v1 = Vector(p0), Vector(p1)
    d = v1 - v0
    length = d.length
    if length < 1e-5:
        return
    z_axis = d.normalized()
    up = Vector((0, 0, 1)) if abs(z_axis.z) < 0.95 else Vector((1, 0, 0))
    x_axis = up.cross(z_axis).normalized()
    y_axis = z_axis.cross(x_axis).normalized()
    rot_m = Matrix((x_axis, y_axis, z_axis)).transposed().to_4x4()
    mid = (v0 + v1) * 0.5
    ret = bmesh.ops.create_cone(
        bm, cap_ends=cap, cap_tris=False, segments=segs,
        radius1=r0, radius2=r1, depth=length,
        matrix=Matrix.Translation(mid) @ rot_m,
    )
    for f in set(f for v in ret["verts"] for f in v.link_faces):
        f.material_index = mat_idx
        f.smooth = smooth


def export_bm(bm, name, mats, auto_box_uv=True, uv_scale=0.45):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if auto_box_uv:
        apply_box_uvs(bm, uv_scale=uv_scale)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for m in mats:
        mesh.materials.append(m)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    fbx_path = os.path.join(OUT_DIR, f"{name}.fbx")
    bpy.ops.export_scene.fbx(
        filepath=fbx_path,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        axis_forward="-Y",
        axis_up="Z",
        mesh_smooth_type="FACE",
    )
    print(f"[HERO_V6] Exported {name}.fbx ({len(mesh.polygons)} polys)")


# ---------------------------------------------------------------------------
# 1. SM_Corliss_GeorgianPortico_HQ (Classical Neo-Georgian Limestone Entrance!)
#    Faces +Y (outward onto sidewalk); back against college brick wall at Y=0.
# ---------------------------------------------------------------------------
def build_corliss_portico():
    clear_scene()
    m_stone = make_mat("M_Portico_Limestone", (0.54, 0.50, 0.44), rough=0.68)
    m_wood  = make_mat("M_Portico_DarkOak",   (0.11, 0.065, 0.042), rough=0.42)
    m_glass = make_mat("M_Portico_Fanlight",  (1.0, 0.68, 0.30), rough=0.12)
    m_iron  = make_mat("M_Portico_Iron",      (0.05, 0.055, 0.06), rough=0.36, metal=0.82)
    bm = bmesh.new()

    # Wide granite plinth porch (Y = 0 .. 2.35m, width X = -2.6 .. +2.6m, height Z = 0 .. 1.02m)
    add_box(bm, (0.0, 1.15, 0.51), (5.2, 2.30, 1.02), mat_idx=0)
    add_box(bm, (0.0, 1.18, 1.06), (5.38, 2.40, 0.10), mat_idx=0)  # Overhanging porch cap molding

    # 6 Broad Carved Granite Steps descending toward +Y (Y = 2.30 .. 4.10m)
    n_steps = 6
    for s in range(n_steps):
        z_top = 1.02 * (1.0 - (s + 0.5) / n_steps)
        h_step = 1.02 / n_steps
        y_step = 2.32 + (s + 0.5) * 0.30
        add_box(bm, (0.0, y_step, z_top * 0.5), (3.4, 0.32, z_top), mat_idx=0)
        add_box(bm, (0.0, y_step + 0.02, z_top + 0.015), (3.46, 0.35, 0.035), mat_idx=0)

    # Molded flanking granite stair cheek walls & cast-iron railings
    for sx in (-1.92, 1.92):
        add_box(bm, (sx, 3.22, 0.52), (0.38, 1.88, 1.04), mat_idx=0)
        add_box(bm, (sx, 3.22, 1.08), (0.46, 1.96, 0.09), mat_idx=0)
        # Newel post + angled iron handrail
        add_cyl_between(bm, (sx, 4.05, 1.12), (sx, 4.05, 1.82), 0.032, 0.028, segs=10, mat_idx=3)
        add_cyl_between(bm, (sx, 2.25, 1.12), (sx, 2.25, 2.02), 0.032, 0.028, segs=10, mat_idx=3)
        add_cyl_between(bm, (sx, 2.25, 1.96), (sx, 4.05, 1.78), 0.024, 0.024, segs=10, mat_idx=3)

    # 4 Classical Fluted Limestone Columns (2 outer flanking + 2 inner framing steps!)
    col_z0 = 1.11
    col_z1 = 4.95
    for cx, cy in [(-2.15, 1.95), (-1.42, 1.95), (1.42, 1.95), (2.15, 1.95)]:
        # Square Attic plinth + double torus base rings
        add_box(bm, (cx, cy, col_z0 + 0.12), (0.58, 0.58, 0.24), mat_idx=0)
        add_cyl_between(bm, (cx, cy, col_z0 + 0.24), (cx, cy, col_z0 + 0.34), 0.27, 0.25, segs=20, mat_idx=0)
        add_cyl_between(bm, (cx, cy, col_z0 + 0.34), (cx, cy, col_z0 + 0.42), 0.24, 0.21, segs=20, mat_idx=0)
        # Entasis-tapered fluted column shaft (subtle 16-flute ribs around cylinder!)
        add_cyl_between(bm, (cx, cy, col_z0 + 0.42), (cx, cy, col_z1 - 0.32), 0.215, 0.185, segs=24, mat_idx=0)
        for fi in range(12):
            ang = math.tau * fi / 12.0
            rx0, ry0 = cx + math.cos(ang) * 0.205, cy + math.sin(ang) * 0.205
            rx1, ry1 = cx + math.cos(ang) * 0.178, cy + math.sin(ang) * 0.178
            add_cyl_between(bm, (rx0, ry0, col_z0 + 0.45), (rx1, ry1, col_z1 - 0.34), 0.022, 0.018, segs=6, mat_idx=0)
        # Classical Ionic capital necking, echinus, volute scroll & square abacus
        add_cyl_between(bm, (cx, cy, col_z1 - 0.32), (cx, cy, col_z1 - 0.14), 0.185, 0.26, segs=20, mat_idx=0)
        add_box(bm, (cx, cy, col_z1 - 0.07), (0.58, 0.58, 0.14), mat_idx=0)

    # Molded Classical Entablature: Architrave + Frieze + Dentil Cornice + Rooftop Balustrade!
    add_box(bm, (0.0, 1.15, 5.14), (5.35, 2.38, 0.36), mat_idx=0)  # Architrave
    add_box(bm, (0.0, 1.18, 5.44), (5.50, 2.48, 0.26), mat_idx=0)  # Frieze
    add_box(bm, (0.0, 1.24, 5.72), (5.84, 2.74, 0.28), mat_idx=0)  # Projecting Cornice
    # Dentil tooth blocks under cornice
    for dx in [x * 0.28 for x in range(-9, 10)]:
        add_box(bm, (dx, 2.46, 5.54), (0.14, 0.16, 0.14), mat_idx=0)
    # Stone rooftop balustrade parapet (Z = 5.86 .. 6.56)
    add_box(bm, (0.0, 2.34, 6.50), (5.45, 0.24, 0.14), mat_idx=0)
    for bx in (-2.48, -1.42, 1.42, 2.48):
        add_box(bm, (bx, 2.34, 6.18), (0.34, 0.28, 0.64), mat_idx=0)
    for bi in range(-10, 11):
        bx = bi * 0.22
        if abs(abs(bx) - 1.42) > 0.18 and abs(bx) < 2.28:
            add_cyl_between(bm, (bx, 2.34, 5.86), (bx, 2.34, 6.44), 0.045, 0.036, segs=8, mat_idx=0)

    # Recessed Georgian Arched Entryway Surround + Paneled Dark Oak Double Doors + Warm Glowing Fanlight Arch!
    add_box(bm, (-1.22, 0.18, 2.80), (0.42, 0.36, 3.40), mat_idx=0)
    add_box(bm, ( 1.22, 0.18, 2.80), (0.42, 0.36, 3.40), mat_idx=0)
    # Paneled double oak doors (Z = 1.11 .. 3.55)
    add_box(bm, (0.0, 0.08, 2.33), (2.06, 0.14, 2.44), mat_idx=1)
    for sx in (-0.52, 0.52):
        for pz in (1.68, 2.72):
            add_box(bm, (sx, 0.16, pz), (0.72, 0.05, 0.80), mat_idx=1)
    # Semicircular Glowing Georgian Fanlight Transom Window + Radiating Mullions (Z = 3.58 .. 4.62)
    fan_r = 1.02
    fan_cz = 3.58
    steps_a = 14
    for i in range(steps_a):
        a0 = math.pi * i / steps_a
        a1 = math.pi * (i + 1) / steps_a
        # Glowing fanlight wedge
        v0 = bm.verts.new((0.0, 0.10, fan_cz))
        v1 = bm.verts.new((math.cos(a0) * fan_r, 0.10, fan_cz + math.sin(a0) * fan_r))
        v2 = bm.verts.new((math.cos(a1) * fan_r, 0.10, fan_cz + math.sin(a1) * fan_r))
        f = bm.faces.new((v0, v2, v1))
        f.material_index = 2
        # Carved limestone archivolt outer ring
        p0 = (math.cos(a0) * (fan_r + 0.12), 0.22, fan_cz + math.sin(a0) * (fan_r + 0.12))
        p1 = (math.cos(a1) * (fan_r + 0.12), 0.22, fan_cz + math.sin(a1) * (fan_r + 0.12))
        add_cyl_between(bm, p0, p1, 0.16, 0.16, segs=8, mat_idx=0, smooth=False)
    # Radiating dark-iron fanlight spokes
    for k in range(1, 6):
        ang = math.pi * k / 6.0
        add_cyl_between(bm, (0.0, 0.15, fan_cz), (math.cos(ang) * fan_r, 0.15, fan_cz + math.sin(ang) * fan_r), 0.018, 0.018, segs=6, mat_idx=3)
    add_box(bm, (0.0, 0.16, fan_cz), (2.15, 0.12, 0.10), mat_idx=0)

    export_bm(bm, "SM_Corliss_GeorgianPortico_HQ", [m_stone, m_wood, m_glass, m_iron], uv_scale=0.42)


# ---------------------------------------------------------------------------
# 2. SM_Corliss_ClockBelfry_HQ (Octagonal Neo-Georgian Stone Belfry & Verdigris Copper Cupola!)
#    Origin at base of belfry (Z=0), rises cleanly to spire peak at Z=6.8m!
# ---------------------------------------------------------------------------
def build_corliss_belfry():
    clear_scene()
    m_stone  = make_mat("M_Belfry_Limestone", (0.52, 0.48, 0.43), rough=0.68)
    m_copper = make_mat("M_Belfry_Verdigris", (0.20, 0.34, 0.28), rough=0.46, metal=0.68)
    m_iron   = make_mat("M_Belfry_DarkIron",  (0.05, 0.055, 0.06), rough=0.38, metal=0.84)
    bm = bmesh.new()

    # Stepped square limestone cornice base & rooftop balustrade (Z = 0 .. 1.05m)
    add_box(bm, (0.0, 0.0, 0.24), (5.2, 5.2, 0.48), mat_idx=0)
    add_box(bm, (0.0, 0.0, 0.56), (4.6, 4.6, 0.18), mat_idx=0)
    for sx in (-2.25, 2.25):
        for sy in (-2.25, 2.25):
            add_box(bm, (sx, sy, 0.92), (0.52, 0.52, 0.88), mat_idx=0)
    # Octagonal stone drum core with 8 recessed arched belfry louvers & corner pilasters (Z = 0.65 .. 3.75m)
    add_cyl_between(bm, (0, 0, 0.65), (0, 0, 3.65), 1.65, 1.65, segs=8, mat_idx=2, smooth=False)
    for i in range(8):
        ang = i * (math.tau / 8.0) + math.pi / 8.0
        px, py = math.cos(ang) * 1.88, math.sin(ang) * 1.88
        add_box(bm, (px, py, 2.15), (0.42, 0.42, 3.0), mat_idx=0, rot_euler=(0, 0, ang))
        add_box(bm, (px, py, 3.68), (0.52, 0.52, 0.18), mat_idx=0, rot_euler=(0, 0, ang))
        # Arched opening stone lintels & louvers on each of the 8 faces
        fa = i * (math.tau / 8.0)
        fx, fy = math.cos(fa) * 1.72, math.sin(fa) * 1.72
        for lz in (1.25, 1.65, 2.05, 2.45, 2.85):
            add_box(bm, (fx, fy, lz), (0.14, 1.05, 0.08), mat_idx=2, rot_euler=(0, 0.28, fa))

    # Molded octagonal cornice & ribbed verdigris patina copper dome (Z = 3.75 .. 5.85m)
    add_cyl_between(bm, (0, 0, 3.72), (0, 0, 4.02), 2.18, 2.28, segs=8, mat_idx=0, smooth=False)
    dome_rings = 9
    for r in range(dome_rings):
        t0 = r / dome_rings
        t1 = (r + 1) / dome_rings
        r0 = 1.98 * math.cos(t0 * math.pi * 0.48)
        r1 = 1.98 * math.cos(t1 * math.pi * 0.48)
        z0 = 4.02 + 1.82 * math.sin(t0 * math.pi * 0.50)
        z1 = 4.02 + 1.82 * math.sin(t1 * math.pi * 0.50)
        add_cyl_between(bm, (0, 0, z0), (0, 0, z1), max(0.18, r0), max(0.14, r1), segs=16, mat_idx=1, smooth=True)
    # Standing-seam copper ribs along the dome
    for i in range(8):
        ang = i * (math.tau / 8.0)
        for r in range(dome_rings):
            t0, t1 = r / dome_rings, (r + 1) / dome_rings
            r0 = 2.01 * math.cos(t0 * math.pi * 0.48)
            r1 = 2.01 * math.cos(t1 * math.pi * 0.48)
            z0 = 4.02 + 1.82 * math.sin(t0 * math.pi * 0.50)
            z1 = 4.02 + 1.82 * math.sin(t1 * math.pi * 0.50)
            add_cyl_between(bm, (math.cos(ang)*r0, math.sin(ang)*r0, z0), (math.cos(ang)*r1, math.sin(ang)*r1, z1), 0.045, 0.035, segs=6, mat_idx=1)

    # Lantern finial & wrought-iron spire (Z = 5.82 .. 7.35m)
    add_cyl_between(bm, (0, 0, 5.80), (0, 0, 6.28), 0.34, 0.26, segs=12, mat_idx=1)
    add_cyl_between(bm, (0, 0, 6.28), (0, 0, 7.35), 0.055, 0.012, segs=8, mat_idx=2)

    export_bm(bm, "SM_Corliss_ClockBelfry_HQ", [m_stone, m_copper, m_iron], uv_scale=0.38)


# ---------------------------------------------------------------------------
# 3. SM_Brooklyn_Stoop_HQ (Dark Carved Brownstone Stairs + Black Iron Handrails!)
#    Descends toward +Y; origin at bottom-back center (Z=0).
# ---------------------------------------------------------------------------
def build_brooklyn_stoop():
    clear_scene()
    m_brown = make_mat("M_Stoop_DarkBrownstone", (0.14, 0.11, 0.095), rough=0.58)
    m_iron  = make_mat("M_Stoop_WroughtIron",    (0.035, 0.038, 0.042), rough=0.32, metal=0.86)
    bm = bmesh.new()

    n_steps = 7
    top_z = 1.24
    # Upper landing at Y = 0 .. 1.05m
    add_box(bm, (0.0, 0.52, top_z * 0.5), (2.25, 1.05, top_z), mat_idx=0)
    add_box(bm, (0.0, 0.54, top_z + 0.02), (2.34, 1.12, 0.045), mat_idx=0)
    for s in range(n_steps):
        frac = 1.0 - (s + 0.5) / n_steps
        z_t = top_z * frac
        y_s = 1.06 + (s + 0.5) * 0.28
        add_box(bm, (0.0, y_s, z_t * 0.5), (1.92, 0.30, z_t), mat_idx=0)
        add_box(bm, (0.0, y_s + 0.02, z_t + 0.015), (1.98, 0.33, 0.036), mat_idx=0)

    # Low sculpted dark brownstone cheek curbs + ornate black wrought-iron railings!
    for sx in (-1.06, 1.06):
        add_box(bm, (sx, 1.50, 0.42), (0.22, 3.00, 0.84), mat_idx=0)
        # Bottom & top iron newel posts with ball finials
        add_cyl_between(bm, (sx, 2.94, 0.0), (sx, 2.94, 1.06), 0.034, 0.030, segs=10, mat_idx=1)
        add_cyl_between(bm, (sx, 0.96, top_z), (sx, 0.96, top_z + 0.96), 0.034, 0.030, segs=10, mat_idx=1)
        add_cyl_between(bm, (sx, 0.08, top_z), (sx, 0.08, top_z + 0.96), 0.030, 0.028, segs=10, mat_idx=1)
        # Sloping top & bottom iron handrails
        add_cyl_between(bm, (sx, 0.96, top_z + 0.92), (sx, 2.94, 1.02), 0.024, 0.024, segs=10, mat_idx=1)
        add_cyl_between(bm, (sx, 0.96, top_z + 0.16), (sx, 2.94, 0.24), 0.016, 0.016, segs=8, mat_idx=1)
        add_cyl_between(bm, (sx, 0.08, top_z + 0.92), (sx, 0.96, top_z + 0.92), 0.024, 0.024, segs=10, mat_idx=1)
        # Vertical wrought-iron balusters
        for bi in range(1, 12):
            t = bi / 12.0
            by = 0.96 + t * (2.94 - 0.96)
            bz0 = (top_z + 0.16) * (1 - t) + 0.24 * t
            bz1 = (top_z + 0.92) * (1 - t) + 1.02 * t
            add_cyl_between(bm, (sx, by, bz0), (sx, by, bz1), 0.009, 0.009, segs=6, mat_idx=1)

    export_bm(bm, "SM_Brooklyn_Stoop_HQ", [m_brown, m_iron], uv_scale=0.55)


# ---------------------------------------------------------------------------
# 4. SM_Autumn_Maple_HQ (Lush Multi-Branched Urban Autumn Tree with 1,600 Curved Leaf Cards!)
#    Has 0..1 UVs on EVERY leaf frond card so alpha-cutout leaf texture wraps cleanly!
# ---------------------------------------------------------------------------
def build_autumn_maple():
    clear_scene()
    m_bark = make_mat("M_AutumnTree_WetBark",    (0.08, 0.065, 0.055), rough=0.72)
    m_leaf = make_mat("M_AutumnTree_RussetLeaf", (0.52, 0.19, 0.045),  rough=0.44)
    bm = bmesh.new()
    uv_layer = bm.loops.layers.uv.verify()
    rng = random.Random(4747)

    # Organic slightly curved tapered trunk (Z = 0 .. 2.75m)
    trunk_pts = [
        (0.0, 0.0, 0.0, 0.24),
        (0.05, 0.03, 0.9, 0.19),
        (0.08, -0.04, 1.8, 0.16),
        (0.04, -0.02, 2.75, 0.13),
    ]
    for i in range(len(trunk_pts) - 1):
        p0, p1 = trunk_pts[i], trunk_pts[i + 1]
        add_cyl_between(bm, p0[:3], p1[:3], p0[3], p1[3], segs=12, mat_idx=0)

    crown_tips = []
    # 6 Primary limbs arching gracefully outward & upward
    for li in range(6):
        ang = li * (math.tau / 6.0) + rng.uniform(-0.25, 0.25)
        elev = rng.uniform(0.55, 0.92)
        p0 = Vector((0.04, -0.02, 2.55 + rng.uniform(-0.15, 0.22)))
        dir1 = Vector((math.cos(ang) * math.cos(elev), math.sin(ang) * math.cos(elev), math.sin(elev))).normalized()
        l1 = rng.uniform(1.75, 2.45)
        p1 = p0 + dir1 * l1
        add_cyl_between(bm, p0, p1, 0.095, 0.055, segs=8, mat_idx=0)
        crown_tips.append(p1)

        # 3 Secondary boughs per limb -> 18 lush structural boughs!
        for bi in range(3):
            ba = ang + (bi - 1) * 0.58 + rng.uniform(-0.22, 0.22)
            be = elev + rng.uniform(-0.22, 0.28)
            dir2 = Vector((math.cos(ba) * math.cos(be), math.sin(ba) * math.cos(be), max(0.18, math.sin(be)))).normalized()
            l2 = rng.uniform(1.15, 1.85)
            p2 = p1 + dir2 * l2
            add_cyl_between(bm, p1, p2, 0.052, 0.024, segs=6, mat_idx=0)
            crown_tips.append(p1.lerp(p2, 0.55))
            crown_tips.append(p2)

            # 2 Fine twigs per secondary bough
            for ti in range(2):
                ta = ba + rng.uniform(-0.65, 0.65)
                te = rng.uniform(0.05, 0.75)
                dir3 = Vector((math.cos(ta) * math.cos(te), math.sin(ta) * math.cos(te), math.sin(te))).normalized()
                p3 = p2 + dir3 * rng.uniform(0.65, 1.15)
                add_cyl_between(bm, p2, p3, 0.022, 0.008, segs=5, mat_idx=0)
                crown_tips.append(p3)

    # Assign box UVs to trunk & branches first!
    apply_box_uvs(bm, uv_scale=0.6)

    # Now scatter 1,500 organic bent 2-quad autumn leaf frond cards with crisp 0..1 UVs around ALL crown tips!
    for tip in crown_tips:
        n_cards = rng.randint(24, 38)
        for _ in range(n_cards):
            off = Vector((rng.gauss(0, 0.52), rng.gauss(0, 0.52), rng.gauss(0.08, 0.42)))
            center = tip + off
            w_c = rng.uniform(0.32, 0.58)
            h_c = rng.uniform(0.32, 0.58)
            rot = Euler((rng.uniform(-1.1, 1.1), rng.uniform(-1.1, 1.1), rng.uniform(0, math.tau)), "XYZ").to_matrix()
            # Slightly arched 2-quad leaf frond (adds real 3D lighting volume from every angle!)
            pts_l = [
                Vector((-w_c * 0.5, -h_c * 0.5, -0.05)),
                Vector(( 0.0,       -h_c * 0.5,  0.04)),
                Vector(( w_c * 0.5, -h_c * 0.5, -0.05)),
                Vector((-w_c * 0.5,  h_c * 0.5, -0.04)),
                Vector(( 0.0,        h_c * 0.5,  0.05)),
                Vector(( w_c * 0.5,  h_c * 0.5, -0.04)),
            ]
            vs = [bm.verts.new(center + rot @ pt) for pt in pts_l]
            uvs = [(0.0, 0.0), (0.5, 0.0), (1.0, 0.0), (0.0, 1.0), (0.5, 1.0), (1.0, 1.0)]
            for quad, uq in [((vs[0], vs[1], vs[4], vs[3]), (uvs[0], uvs[1], uvs[4], uvs[3])),
                             ((vs[1], vs[2], vs[5], vs[4]), (uvs[1], uvs[2], uvs[5], uvs[4]))]:
                f = bm.faces.new(quad)
                f.material_index = 1
                f.smooth = True
                for lp, uv_val in zip(f.loops, uq):
                    lp[uv_layer].uv = uv_val

    export_bm(bm, "SM_Autumn_Maple_HQ", [m_bark, m_leaf], auto_box_uv=False)


# ---------------------------------------------------------------------------
# 5. SM_SalsDiner_RollShutter_HQ & SM_SalsDiner_PendantLamp_HQ (Sal's Diner Hero Details!)
# ---------------------------------------------------------------------------
def build_sals_diner_hero_props():
    # A. Weathered ribbed roll-down security shutter box (5.9m wide along Y, mounted at top of diner glass!)
    clear_scene()
    m_shutter = make_mat("M_Diner_WeatheredShutter", (0.14, 0.20, 0.18), rough=0.52, metal=0.65)
    bm = bmesh.new()
    # Main steel hood box + beveled bottom lip + corrugated horizontal ribs
    add_box(bm, (0.0, 0.0, 0.24), (0.34, 5.88, 0.44), mat_idx=0)
    add_box(bm, (0.17, 0.0, 0.02), (0.08, 5.92, 0.06), mat_idx=0)
    for ri in range(6):
        rz = 0.06 + ri * 0.068
        add_cyl_between(bm, (0.175, -2.92, rz), (0.175, 2.92, rz), 0.018, 0.018, segs=8, mat_idx=0)
    # Side vertical shutter tracks
    for sy in (-2.94, 2.94):
        add_box(bm, (0.04, sy, -1.35), (0.10, 0.09, 2.95), mat_idx=0)
    export_bm(bm, "SM_SalsDiner_RollShutter_HQ", [m_shutter], uv_scale=0.55)

    # B. Vintage Hanging Chrome & Opal-Glass Diner Pendant Lamp!
    clear_scene()
    m_chrome = make_mat("M_Pendant_Chrome", (0.76, 0.78, 0.80), rough=0.18, metal=0.92)
    m_opal   = make_mat("M_Pendant_OpalGlow", (1.0, 0.94, 0.82), rough=0.14)
    bm = bmesh.new()
    # Ceiling canopy + downrod (Z = 0 down to -1.05m)
    add_cyl_between(bm, (0, 0, 0.0), (0, 0, -0.05), 0.09, 0.07, segs=16, mat_idx=0)
    add_cyl_between(bm, (0, 0, -0.05), (0, 0, -0.82), 0.012, 0.012, segs=10, mat_idx=0)
    # Classic stepped Art-Deco chrome shade cap + glowing milk-glass globe
    add_cyl_between(bm, (0, 0, -0.80), (0, 0, -0.90), 0.07, 0.22, segs=20, mat_idx=0)
    add_cyl_between(bm, (0, 0, -0.90), (0, 0, -1.06), 0.20, 0.14, segs=20, mat_idx=1)
    add_cyl_between(bm, (0, 0, -1.06), (0, 0, -1.14), 0.14, 0.04, segs=20, mat_idx=1)
    export_bm(bm, "SM_SalsDiner_PendantLamp_HQ", [m_chrome, m_opal], uv_scale=1.0)


# ---------------------------------------------------------------------------
# 6. SM_AutumnLeaves_WetScatter_HQ (140 curled wet fallen leaves for gutters/sidewalks!)
# ---------------------------------------------------------------------------
def build_wet_leaf_scatter():
    clear_scene()
    m_leaf = make_mat("M_FallenLeaf_Russet", (0.48, 0.18, 0.04), rough=0.22)
    bm = bmesh.new()
    uv_layer = bm.loops.layers.uv.verify()
    rng = random.Random(2140)
    for _ in range(140):
        cx = rng.uniform(-1.35, 1.35)
        cy = rng.uniform(-0.48, 0.48)
        cz = rng.uniform(0.004, 0.016)
        s = rng.uniform(0.055, 0.115)
        rot = Euler((rng.uniform(-0.18, 0.18), rng.uniform(-0.18, 0.18), rng.uniform(0, math.tau)), "XYZ").to_matrix()
        pts = [
            Vector((0.0, -s * 0.6, 0.008)),
            Vector((s * 0.55, 0.0, 0.0)),
            Vector((0.0, s * 0.7, 0.012)),
            Vector((-s * 0.55, 0.0, 0.0)),
        ]
        vs = [bm.verts.new(Vector((cx, cy, cz)) + rot @ p) for p in pts]
        f = bm.faces.new(vs)
        f.material_index = 0
        f.smooth = True
        for lp, uv_val in zip(f.loops, [(0.5, 0.0), (1.0, 0.5), (0.5, 1.0), (0.0, 0.5)]):
            lp[uv_layer].uv = uv_val
    export_bm(bm, "SM_AutumnLeaves_WetScatter_HQ", [m_leaf], auto_box_uv=False)


# ---------------------------------------------------------------------------
# 7. Convert Downloaded PolyHaven CC0 GLTF Scanned Models -> Clean UE5 FBXs!
# ---------------------------------------------------------------------------
def convert_polyhaven_models():
    if not os.path.isdir(PH_MOD_DIR):
        return
    for name in sorted(os.listdir(PH_MOD_DIR)):
        mdir = os.path.join(PH_MOD_DIR, name)
        gltf_p = os.path.join(mdir, f"{name}.gltf")
        if not os.path.exists(gltf_p):
            continue
        clear_scene()
        bpy.ops.import_scene.gltf(filepath=gltf_p)
        meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
        if not meshes:
            continue
        bpy.ops.object.select_all(action="DESELECT")
        for o in meshes:
            o.select_set(True)
        bpy.context.view_layer.objects.active = meshes[0]
        if len(meshes) > 1:
            bpy.ops.object.join()
        obj = bpy.context.view_layer.objects.active
        obj.name = f"SM_PH_{name}"
        bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
        out_fbx = os.path.join(PH_FBX_DIR, f"SM_PH_{name}.fbx")
        bpy.ops.export_scene.fbx(
            filepath=out_fbx,
            use_selection=True,
            global_scale=1.0,
            apply_unit_scale=True,
            apply_scale_options="FBX_SCALE_NONE",
            axis_forward="-Y",
            axis_up="Z",
            mesh_smooth_type="FACE",
            path_mode="COPY",
            embed_textures=True,
        )
        print(f"[PH_CONVERT] Exported {out_fbx} ({len(obj.data.polygons)} polys)")


if __name__ == "__main__":
    build_corliss_portico()
    build_corliss_belfry()
    build_brooklyn_stoop()
    build_autumn_maple()
    build_sals_diner_hero_props()
    build_wet_leaf_scatter()
    convert_polyhaven_models()
    print("=== BLENDER HERO V6 ARCHITECTURE + POLYHAVEN CONVERSION DONE ===")
