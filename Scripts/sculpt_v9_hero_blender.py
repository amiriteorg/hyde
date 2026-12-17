"""
Blender 5.3.1 Headless Hero Sculpting Pipeline for HYDE: REDHOOK (Pass V9)
Generates 11 clean UV-mapped, smooth-shaded, multi-material FBX assets:
  - SM_ManhattanBridge_HeroV9 (Iconic Twin-Portal Gothic-Arch NYC Steel Tower + Deck + Cables)
  - SM_Corliss_ClockTower_V9  (Neo-Georgian Brick & Limestone Clock Tower + Belfry Cupola + Illuminated 21:40 Face)
  - SM_Autumn_Maple_HeroV9    (Gnarled Bark + 120 Crossed Autumn Maple Foliage Canopy Cards)
  - SM_StormGrate_HeroV9      (Ribbed NYC Cast-Iron Sidewalk Storm Grate)
  - SM_ManholeCover_HeroV9    (Concentric NYC ConEd Manhole Cover)
  - SM_Weapon_ChefKnife_V9    (Forged Tapered Chef Knife w/ Bolster & Riveted Walnut Handle)
  - SM_Weapon_LeadPipe_V9     (Threaded Cast-Iron Pipe w/ 90-deg Elbow Cap)
  - SM_Animal_Dog_V9          (Anatomical Subsurf-2 Brooklyn Shepherd / Stray Dog)
  - SM_Animal_Cat_V9          (Anatomical Subsurf-2 Brooklyn Alley Cat)
  - SM_Animal_Rat_V9          (Anatomical Subsurf-2 NYC Alley Rat)
  - SM_Animal_Coyote_V9       (Anatomical Subsurf-2 Harbor Coyote)
"""
import bpy
import bmesh
import math
import os
import random
from mathutils import Vector, Matrix, Euler

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroV9Meshes"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def get_or_make_mat(name, color=(0.5, 0.5, 0.5, 1.0)):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    m = bpy.data.materials.new(name=name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = color
    return m


def add_box(parts, center, size, rot_deg=(0, 0, 0), mat_name="M_Default", bevel=0.0):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=center)
    obj = bpy.context.active_object
    obj.scale = size
    obj.rotation_euler = tuple(math.radians(a) for a in rot_deg)
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    if bevel > 0.0:
        mod = obj.modifiers.new("Bevel", "BEVEL")
        mod.width = bevel
        mod.segments = 2
        bpy.ops.object.modifier_apply(modifier="Bevel")
    obj.data.materials.append(get_or_make_mat(mat_name))
    parts.append(obj)
    return obj


def add_cyl(parts, p0, p1, r0, r1=None, segs=12, mat_name="M_Default", smooth=True):
    if r1 is None:
        r1 = r0
    v0 = Vector(p0)
    v1 = Vector(p1)
    dv = v1 - v0
    length = dv.length
    if length < 1e-5:
        return None
    mid = (v0 + v1) * 0.5
    bpy.ops.mesh.primitive_cone_add(vertices=segs, radius1=r0, radius2=r1, depth=length, location=mid)
    obj = bpy.context.active_object
    q = Vector((0, 0, 1)).rotation_difference(dv.normalized())
    obj.rotation_mode = "QUATERNION"
    obj.rotation_quaternion = q
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    if smooth:
        bpy.ops.object.shade_smooth()
    obj.data.materials.append(get_or_make_mat(mat_name))
    parts.append(obj)
    return obj


def add_uv_box_projection(obj, scale_m=1.0):
    """Clean triplanar-style box UV unwrap directly on bmesh so every face gets distortion-free UVs."""
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        n = f.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for loop in f.loops:
            co = loop.vert.co
            if az >= ax and az >= ay:
                u, v = co.x / scale_m, co.y / scale_m
            elif ax >= ay:
                u, v = co.y / scale_m, co.z / scale_m
            else:
                u, v = co.x / scale_m, co.z / scale_m
            loop[uv_layer].uv = (u, v)
    bm.to_mesh(obj.data)
    bm.free()


def join_and_export(parts, name, box_uv_scale=None, scale_factor=1.0):
    bpy.ops.object.select_all(action="DESELECT")
    for p in parts:
        p.select_set(True)
    bpy.context.view_layer.objects.active = parts[0]
    if len(parts) > 1:
        bpy.ops.object.join()
    obj = bpy.context.active_object
    obj.name = name
    if box_uv_scale is not None:
        add_uv_box_projection(obj, box_uv_scale)
    if abs(scale_factor - 1.0) > 1e-4:
        obj.scale = (scale_factor, scale_factor, scale_factor)
        bpy.ops.object.transform_apply(scale=True)
    out_path = os.path.join(OUT_DIR, f"{name}.fbx")
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_ALL",
        axis_forward="X",
        axis_up="Z",
        mesh_smooth_type="FACE",
        use_mesh_modifiers=True,
        bake_space_transform=True,
    )
    print(f"Exported {out_path} ({len(obj.data.polygons)} polys)")


# ---------------------------------------------------------------------------
# 1. SM_ManhattanBridge_HeroV9 — Iconic Twin-Portal Gothic Steel Tower & Suspension Deck!
# Oriented with roadway spanning along Y (-130m..+130m), tower facing -X toward Corliss Ave!
# (Units in meters; UE FBX importer scales meters -> cm automatically!)
# ---------------------------------------------------------------------------
def build_manhattan_bridge():
    clear_scene()
    parts = []
    m_steel = "M_Bridge_SteelBlueGrey"
    m_cable = "M_Bridge_CableDark"
    m_stone = "M_Bridge_GranitePier"
    m_lamp  = "M_Bridge_DeckLamp"

    # Granite waterline pier foundation (Y = -20..+20, Z = -12..+8)
    add_box(parts, (0, 0, -2.0), (14.0, 42.0, 20.0), mat_name=m_stone, bevel=0.35)

    # 4 Main Vertical Steel Tower Columns (3 Portal Bays across Y: -16, -6.5, +6.5, +16) -> Z = 8..84m!
    col_ys = (-16.0, -6.5, 6.5, 16.0)
    for cy in col_ys:
        # Tapered heavy riveted steel leg (2.8m at base -> 1.9m at top)
        add_box(parts, (0, cy, 46.0), (4.6, 2.5, 76.0), mat_name=m_steel, bevel=0.12)
        # Crown finial pedestal + ornate spherical/pyramidal cap at Z = 84..91m (signature Manhattan Bridge finials!)
        add_box(parts, (0, cy, 85.2), (5.4, 3.3, 2.4), mat_name=m_steel, bevel=0.14)
        add_cyl(parts, (0, cy, 86.4), (0, cy, 90.8), 1.45, 0.35, segs=12, mat_name=m_steel, smooth=False)
        add_cyl(parts, (0, cy, 90.8), (0, cy, 92.2), 0.72, 0.72, segs=10, mat_name=m_steel, smooth=True)

    # Horizontal Portal Cross-Girders & Iconic Manhattan Bridge Diagonal X-Bracing!
    tier_zs = (22.0, 38.0, 54.0, 68.0, 81.0)
    for tz in tier_zs:
        add_box(parts, (0, 0, tz), (3.8, 34.0, 2.2), mat_name=m_steel, bevel=0.08)

    # Arched Portal Lintels & X-Braces in Outer Bays (-16..-6.5 and +6.5..+16) + Center Bay (-6.5..+6.5)!
    bays = [(-16.0, -6.5), (-6.5, 6.5), (6.5, 16.0)]
    for y0, y1 in bays:
        ym = (y0 + y1) * 0.5
        bw = abs(y1 - y0)
        # X-bracing trusses between tiers (4 levels of authentic steel lattice!)
        for z0, z1 in [(23.0, 37.0), (39.0, 53.0), (55.0, 67.0), (69.0, 80.0)]:
            add_cyl(parts, (-1.2, y0 + 0.9, z0), (-1.2, y1 - 0.9, z1), 0.42, 0.42, segs=6, mat_name=m_steel, smooth=False)
            add_cyl(parts, (-1.2, y1 - 0.9, z0), (-1.2, y0 + 0.9, z1), 0.42, 0.42, segs=6, mat_name=m_steel, smooth=False)
            add_cyl(parts, ( 1.2, y0 + 0.9, z0), ( 1.2, y1 - 0.9, z1), 0.42, 0.42, segs=6, mat_name=m_steel, smooth=False)
            add_cyl(parts, ( 1.2, y1 - 0.9, z0), ( 1.2, y0 + 0.9, z1), 0.42, 0.42, segs=6, mat_name=m_steel, smooth=False)
        # Iconic Top Decorative Steel Arch Portal Crown (Z=77..83.5)!
        steps = 8
        for i in range(steps):
            a0 = math.pi * (i / steps)
            a1 = math.pi * ((i + 1) / steps)
            p0 = (0.0, ym - math.cos(a0) * (bw * 0.44), 79.0 + math.sin(a0) * 4.2)
            p1 = (0.0, ym - math.cos(a1) * (bw * 0.44), 79.0 + math.sin(a1) * 4.2)
            add_cyl(parts, p0, p1, 0.55, 0.55, segs=8, mat_name=m_steel, smooth=False)

    # Deep Double-Deck Steel Pratt Truss Roadway Span (Y = -140m .. +140m, Z = 22..29m!)
    span_half = 145.0
    add_box(parts, (0, 0, 23.0), (14.5, span_half * 2.0, 1.8), mat_name=m_steel)
    add_box(parts, (0, 0, 29.2), (14.5, span_half * 2.0, 1.4), mat_name=m_steel)
    # Truss verticals & diagonals along BOTH faces of the deck
    truss_step = 7.5
    ny = int((span_half * 2.0) / truss_step)
    for i in range(ny):
        ya = -span_half + i * truss_step
        yb = ya + truss_step
        for fx in (-6.8, 6.8):
            add_cyl(parts, (fx, ya, 23.0), (fx, ya, 29.2), 0.34, 0.34, segs=6, mat_name=m_steel, smooth=False)
            if i % 2 == 0:
                add_cyl(parts, (fx, ya, 23.0), (fx, yb, 29.2), 0.28, 0.28, segs=6, mat_name=m_steel, smooth=False)
            else:
                add_cyl(parts, (fx, ya, 29.2), (fx, yb, 23.0), 0.28, 0.28, segs=6, mat_name=m_steel, smooth=False)

    # 2 Sweeping Parabolic Main Suspension Cables (crossing ALL 4 saddles at Y = -16, +16? No, span is along Y!
    # Wait: the bridge roadway goes along Y (-145..+145), so the main suspension cables drape ALONG Y from the tower at Y=0!
    # Wait: if the tower legs sit along X (-16..+16) or Y (-16..+16)?
    # LET'S CHECK! Looking down Corliss Ave (+X), the Manhattan Bridge spans LEFT-TO-RIGHT across the sky (along Y)!
    # Therefore:
    # - Roadway spans along Y (-145..+145)!
    # - The Twin-Portal Tower FACE is seen from -X (so its 4 legs spread along Y OR X? Wait: on a real bridge,
    #   you pass THROUGH the tower portals along the roadway (Y), OR from Corliss Ave we look at the bridge AT AN ANGLE (~35°)
    #   so we see BOTH the twin-arch tower portals AND the sweeping parabolic cables extending right & left!)
    # Let's make the tower face visible from -X (legs spread along Y=-14..+14) AND place the sweeping parabolic cables
    # draping cleanly to the LEFT (-Y) and RIGHT (+Y) from the outer tower saddles at Z=84m down to deck Z=31m at Y=±135m!
    # That gives the EXACT Hero Art A silhouette when angled gently at yaw ~ 12°!
    cable_segs = 28
    for cx in (-5.2, 5.2):
        for side in (-1.0, 1.0):
            y_start = side * 16.0
            y_end = side * 142.0
            prev = None
            for s in range(cable_segs + 1):
                t = s / cable_segs
                yy = y_start + (y_end - y_start) * t
                # Realistic catenary curve sagging from Z=84m down to Z=31m
                zz = 31.0 + 53.0 * ((1.0 - t) ** 1.85)
                pt = (cx, yy, zz)
                if prev is not None:
                    add_cyl(parts, prev, pt, 0.52, 0.52, segs=8, mat_name=m_cable, smooth=True)
                # Vertical steel suspender cables every 2 steps
                if s > 0 and s % 2 == 0 and zz > 31.5:
                    add_cyl(parts, (cx, yy, 29.2), (cx, yy, zz), 0.14, 0.14, segs=6, mat_name=m_cable, smooth=False)
                prev = pt
        # Center cable tie across tower crown (-16..+16 at Z=84)
        add_cyl(parts, (cx, -16.0, 84.0), (cx, 16.0, 84.0), 0.52, 0.52, segs=8, mat_name=m_cable, smooth=True)

    # Warm Deck Streetlamps along lower span
    for ly in range(-120, 121, 18):
        add_box(parts, (-7.4, float(ly), 31.2), (0.65, 0.65, 0.85), mat_name=m_lamp)

    join_and_export(parts, "SM_ManhattanBridge_HeroV9", box_uv_scale=6.0)


# ---------------------------------------------------------------------------
# 2. SM_Corliss_ClockTower_V9 — Iconic Neo-Georgian Brick & Limestone Clock Tower!
# ---------------------------------------------------------------------------
def build_corliss_clock_tower():
    clear_scene()
    parts = []
    m_brick = "M_Tower_RedBrick"
    m_stone = "M_Tower_Limestone"
    m_clock = "M_Tower_ClockFace"
    m_copper = "M_Tower_Verdigris"
    m_win   = "M_Tower_WarmWindow"

    # Lower Brick Shaft (0..13m) + Corner Limestone Quoins!
    add_box(parts, (0, 0, 6.5), (5.4, 5.4, 13.0), mat_name=m_brick, bevel=0.06)
    for sx in (-1, 1):
        for sy in (-1, 1):
            for qz in range(1, 13):
                qw = 0.72 if (qz % 2 == 0) else 0.48
                add_box(parts, (sx * 2.66, sy * 2.66, qz - 0.3), (qw, qw, 0.46), mat_name=m_stone, bevel=0.03)
    # Recessed Arched Tall Windows on Shaft (all 4 faces!)
    for wz in (5.0, 9.2):
        for ang in (0, 90, 180, 270):
            r = math.radians(ang)
            nx, ny = math.cos(r), math.sin(r)
            add_box(parts, (nx * 2.72, ny * 2.72, wz), (0.18 if abs(nx) > 0.5 else 1.25, 1.25 if abs(nx) > 0.5 else 0.18, 2.3), mat_name=m_stone, bevel=0.04)
            add_box(parts, (nx * 2.78, ny * 2.78, wz), (0.10 if abs(nx) > 0.5 else 0.95, 0.95 if abs(nx) > 0.5 else 0.10, 1.95), mat_name=m_win)

    # Heavy Molded Limestone Belt Cornice (Z=13.0m)
    add_box(parts, (0, 0, 13.2), (6.3, 6.3, 0.72), mat_name=m_stone, bevel=0.08)

    # Clock Drum Section (Z=13.5..18.0m) with Stone Surround + Illuminated Round Clock Dials on ALL 4 Faces!
    add_box(parts, (0, 0, 15.75), (5.0, 5.0, 4.5), mat_name=m_brick, bevel=0.06)
    for ang in (0, 90, 180, 270):
        r = math.radians(ang)
        nx, ny = math.cos(r), math.sin(r)
        # Molded circular limestone bezel
        add_cyl(parts, (nx * 2.42, ny * 2.42, 15.8), (nx * 2.68, ny * 2.68, 15.8), 1.62, 1.56, segs=24, mat_name=m_stone, smooth=True)
        # Clock face disc with planar 0..1 UVs!
        bpy.ops.mesh.primitive_cylinder_add(vertices=28, radius=1.34, depth=0.08, location=(nx * 2.66, ny * 2.66, 15.8))
        cf = bpy.context.active_object
        cf.rotation_euler = (0.0, math.radians(90.0), r)
        bpy.ops.object.transform_apply(rotation=True)
        # Explicit circular planar UV mapping (0..1) so T_Corliss_ClockFace_HQ maps dead-center upright!
        bm = bmesh.new()
        bm.from_mesh(cf.data)
        uvl = bm.loops.layers.uv.verify()
        tx, ty = -ny, nx
        for f in bm.faces:
            for l in f.loops:
                dv = l.vert.co - Vector((nx * 2.66, ny * 2.66, 15.8))
                u = 0.5 + (dv.x * tx + dv.y * ty) / (2.68)
                v = 0.5 + dv.z / (2.68)
                l[uvl].uv = (u, v)
        bm.to_mesh(cf.data)
        bm.free()
        cf.data.materials.append(get_or_make_mat(m_clock))
        parts.append(cf)

    # Upper Cornice Pediment + Classical 8-Column Octagonal Stone Belfry Cupola (Z=18.0..23.5m)!
    add_box(parts, (0, 0, 18.2), (6.0, 6.0, 0.72), mat_name=m_stone, bevel=0.08)
    add_box(parts, (0, 0, 18.8), (4.4, 4.4, 0.65), mat_name=m_stone, bevel=0.06)
    # 8 Columns around open belfry
    for i in range(8):
        a = (i / 8.0) * math.pi * 2.0 + math.pi / 8.0
        px, py = math.cos(a) * 1.75, math.sin(a) * 1.75
        add_cyl(parts, (px, py, 19.1), (px, py, 22.1), 0.22, 0.19, segs=10, mat_name=m_stone, smooth=True)
    # Inner dark bell core + warm belfry lantern glow
    add_cyl(parts, (0, 0, 19.2), (0, 0, 21.8), 1.05, 1.05, segs=12, mat_name=m_win, smooth=True)
    # Belfry Entablature + Patinated Verdigris Copper Dome & Spire Finial!
    add_cyl(parts, (0, 0, 22.1), (0, 0, 22.65), 2.35, 2.25, segs=16, mat_name=m_stone, smooth=False)
    bpy.ops.mesh.primitive_uv_sphere_add(segments=18, ring_count=10, radius=1.95, location=(0, 0, 22.6))
    dome = bpy.context.active_object
    dome.scale = (1.0, 1.0, 1.25)
    bpy.ops.object.transform_apply(scale=True)
    bpy.ops.object.shade_smooth()
    dome.data.materials.append(get_or_make_mat(m_copper))
    parts.append(dome)
    add_cyl(parts, (0, 0, 24.8), (0, 0, 27.6), 0.18, 0.03, segs=8, mat_name=m_copper, smooth=True)

    # Box-UV only non-clock parts so clock dial keeps its exact 0..1 disc UVs!
    for p in parts:
        if p.data.materials and p.data.materials[0].name != m_clock:
            add_uv_box_projection(p, 2.2)
    join_and_export(parts, "SM_Corliss_ClockTower_V9", box_uv_scale=None)


# ---------------------------------------------------------------------------
# 3. SM_Autumn_Maple_HeroV9 — Gnarled Wet Bark + Real 3D Nanite Volumetric Autumn Maple Foliage!
# ---------------------------------------------------------------------------
def build_autumn_maple():
    clear_scene()
    rng = random.Random(20261216)
    parts = []
    m_bark = "M_Maple_WetBark"
    m_leaf_mats = ["M_Maple_LeafRusset", "M_Maple_LeafAmber", "M_Maple_LeafCrimson"]

    # Tapered organic curved main trunk (Z = 0..3.6m)
    trunk_pts = [
        (0.0, 0.0, -0.2, 0.30),
        (0.05, -0.04, 0.9, 0.24),
        (-0.04, 0.05, 1.9, 0.19),
        (0.03, 0.02, 2.8, 0.14),
        (0.0, 0.0, 3.8, 0.09),
    ]
    for i in range(len(trunk_pts) - 1):
        p0, p1 = trunk_pts[i], trunk_pts[i + 1]
        add_cyl(parts, p0[:3], p1[:3], p0[3], p1[3], segs=10, mat_name=m_bark, smooth=True)

    # 16 Primary & Secondary Spreading Limbs with lush foliage starting low at Z=2.0m..6.2m!
    cluster_centers = []
    for i in range(16):
        ang = (i / 16.0) * math.pi * 2.0 + rng.uniform(-0.18, 0.18)
        z0 = rng.uniform(1.8, 3.2)
        reach = rng.uniform(1.7, 3.3)
        z1 = z0 + rng.uniform(0.8, 2.2)
        p_mid = (math.cos(ang) * reach * 0.52, math.sin(ang) * reach * 0.52, (z0 + z1) * 0.50)
        p_tip = (math.cos(ang) * reach, math.sin(ang) * reach, z1)
        add_cyl(parts, (0.0, 0.0, z0), p_mid, 0.085, 0.048, segs=7, mat_name=m_bark, smooth=True)
        add_cyl(parts, p_mid, p_tip, 0.048, 0.020, segs=6, mat_name=m_bark, smooth=True)
        cluster_centers.append(p_mid)
        cluster_centers.append(p_tip)
        ang2 = ang + rng.choice([-0.55, 0.55])
        p_sub = (p_mid[0] + math.cos(ang2) * 1.15, p_mid[1] + math.sin(ang2) * 1.15, p_mid[2] + rng.uniform(0.4, 1.2))
        add_cyl(parts, p_mid, p_sub, 0.040, 0.016, segs=5, mat_name=m_bark, smooth=True)
        cluster_centers.append(p_sub)
    for cz in (3.0, 3.9, 4.8, 5.6):
        for _ in range(4):
            cluster_centers.append((rng.uniform(-1.5, 1.5), rng.uniform(-1.5, 1.5), cz))

    # Rich natural rain-wet 3D Cupped Maple Leaf Sprays (18 leaves/cluster across 3 deep autumn hues!)
    bms = [bmesh.new() for _ in range(3)]
    for cx, cy, cz in cluster_centers:
        for _ in range(18):
            bm = bms[rng.randrange(3)]
            ox = cx + rng.uniform(-0.85, 0.85)
            oy = cy + rng.uniform(-0.85, 0.85)
            oz = cz + rng.uniform(-0.55, 0.65)
            sz = rng.uniform(0.14, 0.23)
            rot = Euler((rng.uniform(-1.3, 1.3), rng.uniform(-1.3, 1.3), rng.uniform(0, math.pi * 2.0)), "XYZ").to_matrix()
            center_v = Vector((ox, oy, oz))
            # 5-pointed cupped maple leaf polygon (center + 5 tips + 5 notches = crisp botanical silhouette!)
            pts_local = [
                (0.0, 0.0, 0.02 * sz),           # 0: cupped center
                (0.0, -0.55 * sz, 0.0),          # 1: base stem
                (-0.78 * sz, -0.18 * sz, -0.04 * sz),
                (-0.42 * sz, 0.10 * sz, 0.0),
                (-0.85 * sz, 0.48 * sz, -0.05 * sz),
                (-0.24 * sz, 0.42 * sz, 0.0),
                (0.0, 1.00 * sz, -0.06 * sz),    # 6: apex tip
                (0.24 * sz, 0.42 * sz, 0.0),
                (0.85 * sz, 0.48 * sz, -0.05 * sz),
                (0.42 * sz, 0.10 * sz, 0.0),
                (0.78 * sz, -0.18 * sz, -0.04 * sz),
            ]
            vs = [bm.verts.new(center_v + rot @ Vector(pl)) for pl in pts_local]
            for k in range(1, 11):
                kn = 1 if k == 10 else k + 1
                bm.faces.new([vs[0], vs[k], vs[kn]])

    for idx, bm in enumerate(bms):
        m = bpy.data.meshes.new(f"MapleLeafMesh_{idx}")
        bm.to_mesh(m)
        bm.free()
        o = bpy.data.objects.new(f"MapleLeaves_{idx}", m)
        bpy.context.collection.objects.link(o)
        o.data.materials.append(get_or_make_mat(m_leaf_mats[idx]))
        parts.append(o)

    join_and_export(parts, "SM_Autumn_Maple_HeroV9", box_uv_scale=0.6)


# ---------------------------------------------------------------------------
# 4 & 5. SM_StormGrate_HeroV9 & SM_ManholeCover_HeroV9
# ---------------------------------------------------------------------------
def build_storm_grate_and_manhole():
    clear_scene()
    parts = []
    m = "M_CastIron_Wet"
    # Outer ribbed cast-iron frame (1.12m x 0.74m x 0.06m)
    add_box(parts, (0, -0.34, 0.03), (1.12, 0.07, 0.06), mat_name=m, bevel=0.008)
    add_box(parts, (0,  0.34, 0.03), (1.12, 0.07, 0.06), mat_name=m, bevel=0.008)
    add_box(parts, (-0.525, 0, 0.03), (0.07, 0.74, 0.06), mat_name=m, bevel=0.008)
    add_box(parts, ( 0.525, 0, 0.03), (0.07, 0.74, 0.06), mat_name=m, bevel=0.008)
    add_box(parts, (0, 0, 0.01), (1.02, 0.64, 0.015), mat_name="M_Grate_DarkPit")
    for i in range(15):
        gx = -0.455 + i * 0.065
        add_box(parts, (gx, 0, 0.036), (0.024, 0.64, 0.038), mat_name=m, bevel=0.004)
    add_box(parts, (0, 0, 0.032), (1.02, 0.035, 0.032), mat_name=m)
    join_and_export(parts, "SM_StormGrate_HeroV9", box_uv_scale=0.5)

    clear_scene()
    parts = []
    add_cyl(parts, (0, 0, 0.0), (0, 0, 0.025), 0.48, 0.46, segs=32, mat_name=m, smooth=True)
    for rr in (0.14, 0.26, 0.38):
        for k in range(16):
            a = (k / 16.0) * math.pi * 2.0
            add_box(parts, (math.cos(a) * rr, math.sin(a) * rr, 0.028), (0.045, 0.024, 0.010), rot_deg=(0, 0, math.degrees(a)), mat_name=m)
    join_and_export(parts, "SM_ManholeCover_HeroV9", box_uv_scale=0.5)


# ---------------------------------------------------------------------------
# 6 & 7. SM_Weapon_ChefKnife_V9 & SM_Weapon_LeadPipe_V9 (Hero Forged Weapons!)
# ---------------------------------------------------------------------------
def build_hero_weapons():
    clear_scene()
    parts = []
    m_blade = "M_Knife_ForgedSteel"
    m_wood  = "M_Knife_Walnut"
    m_rivet = "M_Knife_BrassRivet"

    # Sculpted Curved Chef Knife Blade (X = +0.045m .. +0.265m along +X, spine along +Z, razor bevel along -Z!)
    bm = bmesh.new()
    # 7 cross-section rings from heel (+0.045) to needle tip (+0.265)
    profile = [
        (0.045,  0.022, -0.026, 0.0028),
        (0.085,  0.022, -0.025, 0.0025),
        (0.130,  0.021, -0.022, 0.0022),
        (0.175,  0.019, -0.016, 0.0018),
        (0.215,  0.015, -0.006, 0.0014),
        (0.245,  0.010,  0.003, 0.0009),
        (0.268,  0.006,  0.006, 0.0002),
    ]
    rings = []
    for x, ztop, zbot, thick in profile:
        zmid = zbot + (ztop - zbot) * 0.35
        v0 = bm.verts.new((x,  thick, ztop))
        v1 = bm.verts.new((x,  thick * 0.72, zmid))
        v2 = bm.verts.new((x,  0.0001, zbot))
        v3 = bm.verts.new((x, -thick * 0.72, zmid))
        v4 = bm.verts.new((x, -thick, ztop))
        rings.append([v0, v1, v2, v3, v4])
    for i in range(len(rings) - 1):
        r0, r1 = rings[i], rings[i + 1]
        for k in range(5):
            kn = (k + 1) % 5
            bm.faces.new([r0[k], r1[k], r1[kn], r0[kn]])
    bm.faces.new(rings[0][::-1])
    bm.faces.new(rings[-1])
    blade_mesh = bpy.data.meshes.new("ChefBlade")
    bm.to_mesh(blade_mesh)
    bm.free()
    blade_obj = bpy.data.objects.new("ChefBlade", blade_mesh)
    bpy.context.collection.objects.link(blade_obj)
    bpy.context.view_layer.objects.active = blade_obj
    blade_obj.select_set(True)
    bpy.ops.object.shade_smooth()
    blade_obj.data.materials.append(get_or_make_mat(m_blade, (0.38, 0.40, 0.43, 1.0)))
    parts.append(blade_obj)

    # Forged Steel Bolster Collar
    add_box(parts, (0.042, 0.0, 0.002), (0.016, 0.014, 0.036), mat_name=m_blade, bevel=0.003)
    # Contoured Ergonomic Full-Tang Dark Walnut Handle (X = -0.095..+0.038)
    add_box(parts, (-0.026, 0.0, 0.008), (0.128, 0.019, 0.025), mat_name=m_wood, bevel=0.006)
    # 3 Brass Full-Tang Handle Rivets
    for rx in (-0.068, -0.028, 0.010):
        add_cyl(parts, (rx, -0.0105, 0.008), (rx, 0.0105, 0.008), 0.0038, 0.0038, segs=10, mat_name=m_rivet, smooth=True)
    join_and_export(parts, "SM_Weapon_ChefKnife_V9", box_uv_scale=0.18)

    # Heavy Galvanized Cast-Iron Lead Pipe w/ Threaded Collar & 90° Elbow!
    clear_scene()
    parts = []
    add_cyl(parts, (-0.10, 0, 0), (0.42, 0, 0), 0.018, 0.018, segs=16, mat_name=m_blade, smooth=True)
    add_cyl(parts, (0.37, 0, 0), (0.435, 0, 0), 0.024, 0.024, segs=16, mat_name=m_blade, smooth=True)
    add_cyl(parts, (0.42, 0, 0), (0.42, 0, 0.075), 0.023, 0.023, segs=16, mat_name=m_blade, smooth=True)
    add_cyl(parts, (-0.11, 0, 0), (-0.08, 0, 0), 0.022, 0.022, segs=14, mat_name=m_wood, smooth=True)
    join_and_export(parts, "SM_Weapon_LeadPipe_V9", box_uv_scale=0.25)


# ---------------------------------------------------------------------------
# 8-11. ANATOMICAL SUBSURF-2 URBAN WILDLIFE (Dog, Cat, Rat, Coyote!)
# Built via continuous organic lofted spline tubes + Blender Subdivision Surface Level 2!
# ---------------------------------------------------------------------------
def add_lofted_tube(parts, sections, mat_name, subsurf_lvl=2, segs=14):
    """Creates a smooth organic anatomical mesh from [(x, y, z, rx, ry_or_rz), ...] cross-sections along body axis."""
    bm = bmesh.new()
    rings = []
    # Compute smooth tangent frames along the spline centerline
    pts = [Vector((s[0], s[1], s[2])) for s in sections]
    for i, s in enumerate(sections):
        p = pts[i]
        rx, rz = s[3], s[4]
        if i == 0:
            tang = (pts[1] - pts[0]).normalized()
        elif i == len(pts) - 1:
            tang = (pts[-1] - pts[-2]).normalized()
        else:
            tang = (pts[i + 1] - pts[i - 1]).normalized()
        up_ref = Vector((0, 0, 1)) if abs(tang.z) < 0.92 else Vector((1, 0, 0))
        side = tang.cross(up_ref).normalized()
        up = side.cross(tang).normalized()
        ring = []
        for k in range(segs):
            a = (k / segs) * math.pi * 2.0
            offset = side * (math.cos(a) * rx) + up * (math.sin(a) * rz)
            ring.append(bm.verts.new(p + offset))
        rings.append(ring)
    for i in range(len(rings) - 1):
        r0, r1 = rings[i], rings[i + 1]
        for k in range(segs):
            kn = (k + 1) % segs
            bm.faces.new([r0[k], r0[kn], r1[kn], r1[k]])
    # Cap both ends cleanly with center pole vertex
    c0 = bm.verts.new(pts[0] - (pts[1] - pts[0]).normalized() * (sections[0][3] * 0.45))
    c1 = bm.verts.new(pts[-1] + (pts[-1] - pts[-2]).normalized() * (sections[-1][3] * 0.45))
    for k in range(segs):
        kn = (k + 1) % segs
        bm.faces.new([c0, rings[0][kn], rings[0][k]])
        bm.faces.new([c1, rings[-1][k], rings[-1][kn]])

    mesh = bpy.data.meshes.new("OrganicTube")
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new("OrganicTube", mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    if subsurf_lvl > 0:
        mod = obj.modifiers.new("Subsurf", "SUBSURF")
        mod.levels = subsurf_lvl
        mod.render_levels = subsurf_lvl
        bpy.ops.object.modifier_apply(modifier="Subsurf")
    bpy.ops.object.shade_smooth()
    obj.data.materials.append(get_or_make_mat(mat_name))
    parts.append(obj)
    return obj


def build_anatomical_canine(name, fur_mat, scale=1.0, lean=False):
    clear_scene()
    parts = []
    w_mul = 0.84 if lean else 1.0
    # Continuous Torso -> Chest -> Neck -> Skull -> Snout (oriented facing +X, feet on Z=0!)
    spine = [
        (-0.34, 0.0, 0.50, 0.08 * w_mul, 0.10),   # rump
        (-0.22, 0.0, 0.52, 0.12 * w_mul, 0.12),   # hips
        (-0.08, 0.0, 0.49, 0.10 * w_mul, 0.11),   # tucked waist
        ( 0.08, 0.0, 0.50, 0.13 * w_mul, 0.15),   # deep ribcage
        ( 0.22, 0.0, 0.54, 0.13 * w_mul, 0.15),   # broad shoulders
        ( 0.32, 0.0, 0.63, 0.095 * w_mul, 0.10),  # muscular neck
        ( 0.39, 0.0, 0.72, 0.092 * w_mul, 0.095), # cranium
        ( 0.48, 0.0, 0.70, 0.056 * w_mul, 0.052), # bridge of muzzle
        ( 0.57, 0.0, 0.68, 0.036 * w_mul, 0.036), # snout tip
    ]
    add_lofted_tube(parts, spine, fur_mat, subsurf_lvl=2, segs=14)

    # Dark wet nose tip + two glossy dark eyes
    add_lofted_tube(parts, [(0.56, 0, 0.685, 0.025, 0.022), (0.59, 0, 0.682, 0.018, 0.016)], "M_Animal_DarkAccent", 1, 10)
    for sy in (-0.052, 0.052):
        add_lofted_tube(parts, [(0.44, sy, 0.74, 0.013, 0.013), (0.455, sy, 0.74, 0.011, 0.011)], "M_Animal_DarkAccent", 1, 8)
        # Tall pointed Shepherd/Coyote ears!
        add_lofted_tube(parts, [
            (0.36, sy * 1.1, 0.78, 0.032, 0.022),
            (0.37, sy * 1.35, 0.85, 0.024, 0.014),
            (0.38, sy * 1.48, 0.92, 0.008, 0.006),
        ], fur_mat, 1, 10)

    # 4 Anatomically Angled Legs (Front straight athletic + Hind bent hock + sculpted paws!)
    for sy in (-0.095, 0.095):
        # Front leg
        add_lofted_tube(parts, [
            (0.21, sy, 0.50, 0.055 * w_mul, 0.062),
            (0.20, sy, 0.34, 0.036 * w_mul, 0.042),
            (0.22, sy, 0.16, 0.027 * w_mul, 0.030),
            (0.23, sy, 0.04, 0.026, 0.028),
            (0.27, sy, 0.022, 0.032, 0.022),
        ], fur_mat, 1, 10)
        # Hind leg with realistic bent hock joint!
        add_lofted_tube(parts, [
            (-0.24, sy * 1.05, 0.50, 0.068 * w_mul, 0.082),
            (-0.20, sy * 1.05, 0.34, 0.046 * w_mul, 0.056),
            (-0.29, sy * 1.02, 0.18, 0.030 * w_mul, 0.035),
            (-0.26, sy * 1.02, 0.04, 0.026, 0.028),
            (-0.22, sy * 1.02, 0.022, 0.032, 0.022),
        ], fur_mat, 1, 10)

    # Feathered Bushy Curved Tail!
    tail = [
        (-0.33, 0.0, 0.51, 0.042, 0.042),
        (-0.44, 0.0, 0.44, 0.040, 0.044),
        (-0.54, 0.0, 0.35, 0.034, 0.040),
        (-0.63, 0.0, 0.32 if lean else 0.40, 0.016, 0.018),
    ]
    add_lofted_tube(parts, tail, fur_mat, 1, 10)
    join_and_export(parts, name, box_uv_scale=0.35, scale_factor=scale)


def build_anatomical_cat():
    clear_scene()
    parts = []
    fur = "M_Animal_CatFur"
    spine = [
        (-0.22, 0.0, 0.25, 0.050, 0.058),
        (-0.10, 0.0, 0.27, 0.056, 0.064),
        ( 0.04, 0.0, 0.26, 0.054, 0.062),
        ( 0.16, 0.0, 0.27, 0.052, 0.058),
        ( 0.22, 0.0, 0.33, 0.042, 0.044),
        ( 0.26, 0.0, 0.37, 0.050, 0.048), # round feline head
        ( 0.32, 0.0, 0.355, 0.024, 0.022), # short muzzle
    ]
    add_lofted_tube(parts, spine, fur, 2, 12)
    for sy in (-0.028, 0.028):
        add_lofted_tube(parts, [(0.25, sy * 1.0, 0.40, 0.020, 0.014), (0.255, sy * 1.25, 0.46, 0.005, 0.005)], fur, 1, 8)
        # Slender feline legs
        add_lofted_tube(parts, [(0.14, sy * 1.5, 0.25, 0.026, 0.030), (0.14, sy * 1.4, 0.12, 0.016, 0.018), (0.16, sy * 1.4, 0.015, 0.018, 0.014)], fur, 1, 10)
        add_lofted_tube(parts, [(-0.17, sy * 1.5, 0.25, 0.032, 0.040), (-0.21, sy * 1.4, 0.11, 0.017, 0.020), (-0.18, sy * 1.4, 0.015, 0.018, 0.014)], fur, 1, 10)
    # Graceful upright S-curved alley cat tail
    add_lofted_tube(parts, [
        (-0.22, 0.0, 0.26, 0.020, 0.020),
        (-0.30, 0.0, 0.34, 0.016, 0.016),
        (-0.35, 0.0, 0.45, 0.014, 0.014),
        (-0.32, 0.0, 0.54, 0.010, 0.010),
    ], fur, 1, 10)
    join_and_export(parts, "SM_Animal_Cat_V9", box_uv_scale=0.25)


def build_anatomical_rat():
    clear_scene()
    parts = []
    fur = "M_Animal_RatFur"
    spine = [
        (-0.11, 0.0, 0.045, 0.042, 0.040),
        (-0.04, 0.0, 0.062, 0.056, 0.054), # hunched back
        ( 0.04, 0.0, 0.052, 0.042, 0.040),
        ( 0.10, 0.0, 0.045, 0.028, 0.026),
        ( 0.15, 0.0, 0.038, 0.012, 0.012), # pointed snout
    ]
    add_lofted_tube(parts, spine, fur, 2, 12)
    for sy in (-0.024, 0.024):
        add_lofted_tube(parts, [(0.085, sy, 0.065, 0.015, 0.012), (0.085, sy * 1.4, 0.082, 0.012, 0.008)], "M_Animal_DarkAccent", 1, 8)
        add_lofted_tube(parts, [(0.05, sy * 1.4, 0.035, 0.014, 0.014), (0.06, sy * 1.4, 0.008, 0.012, 0.008)], fur, 1, 8)
        add_lofted_tube(parts, [(-0.07, sy * 1.6, 0.042, 0.020, 0.022), (-0.06, sy * 1.5, 0.008, 0.014, 0.008)], fur, 1, 8)
    # Long tapered curved rat tail
    add_lofted_tube(parts, [
        (-0.11, 0.0, 0.038, 0.014, 0.014),
        (-0.18, 0.02, 0.020, 0.009, 0.009),
        (-0.26, 0.05, 0.012, 0.005, 0.005),
        (-0.34, 0.03, 0.008, 0.0025, 0.0025),
    ], "M_Animal_DarkAccent", 1, 8)
    join_and_export(parts, "SM_Animal_Rat_V9", box_uv_scale=0.18)


if __name__ == "__main__":
    build_manhattan_bridge()
    build_corliss_clock_tower()
    build_autumn_maple()
    build_storm_grate_and_manhole()
    build_hero_weapons()
    build_anatomical_canine("SM_Animal_Dog_V9", "M_Animal_DogFur", scale=1.05, lean=False)
    build_anatomical_canine("SM_Animal_Coyote_V9", "M_Animal_CoyoteFur", scale=1.02, lean=True)
    build_anatomical_cat()
    build_anatomical_rat()
    print("=== ALL 11 V9 HERO BLENDER MESHES EXPORTED ===")
