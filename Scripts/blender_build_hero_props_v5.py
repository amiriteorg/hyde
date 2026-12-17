"""
Hyde: Redhook — High-Detail Hero Props & Iconic Landmarks Builder (Blender 4/5)
------------------------------------------------------------------------------
Builds ONLY the iconic Redhook props & landmarks that don't exist in Fab/CitySample packs:
  1. SM_Manhattan_SuspensionBridge  (True Manhattan Bridge twin X-braced gothic steel towers,
                                     arched portals, double-deck Warren lattice truss,
                                     catenary main cables, dense suspender rods, deck lamps)
  2. SM_BlackUmbrella_HQ            (8-panel taut scalloped dark-nylon umbrella, steel ribs,
                                     curved walnut J-handle — sized for CitySampleCrowd hands)
  3. SM_UV_Flashlight_HQ            (Knurled black anodized tactical 395nm UV torch + UV lens)
  4. SM_Luminol_SprayBottle_HQ      (Molded translucent white HDPE spray bottle + red trigger)
  5. SM_Diner_Booth_HQ              (Vintage NYC red-vinyl tufted booth + chrome table + condiments)
  6. SM_Diner_Counter_HQ            (Stainless diner counter, coffee urns, pie dome, chrome trim)
  7. SM_Diner_MenuBoard_HQ          (Vintage backlit wall menu board frame for Sal's Diner)
  8. SM_Gooseneck_Streetlamp_HQ     (Authentic NYC fluted cast-iron base, graceful goose-neck arm,
                                     cobra-head luminaire housing, warm sodium diffuser)
  9. SM_Brownstone_Stoop_HQ         (Weathered NYC granite/brownstone steps, cheek walls,
                                     newel posts, wrought-iron handrails — snaps to ModularBuildingSet)
 10. SM_WroughtIron_Fence_HQ        (Classic NYC spear-tip wrought-iron fence & stone curb plinth)

Zero procedural characters. Zero procedural box buildings. All characters come from
Epic Games CitySampleCrowd and all buildings come from PurePolygons ModularBuildingSet
+ Epic Games CitySampleBuildings.
"""
import math
import os
import bpy
import bmesh
from mathutils import Vector, Matrix

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroPropsV5"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, base_color, roughness=0.5, metallic=0.0, emission=None, emission_strength=0.0):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name=name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*base_color, 1.0)
        bsdf.inputs["Roughness"].default_value = roughness
        bsdf.inputs["Metallic"].default_value = metallic
        if emission is not None and "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = (*emission, 1.0)
            bsdf.inputs["Emission Strength"].default_value = emission_strength
    return m


def add_box(bm, center, size, mat_idx=0, rot_euler=None):
    sx, sy, sz = size
    mat = Matrix.Translation(Vector(center))
    if rot_euler is not None:
        rx, ry, rz = rot_euler
        mat = mat @ Matrix.Rotation(rz, 4, 'Z') @ Matrix.Rotation(ry, 4, 'Y') @ Matrix.Rotation(rx, 4, 'X')
    mat = mat @ Matrix.Diagonal((sx, sy, sz, 1.0))
    res = bmesh.ops.create_cube(bm, size=1.0, matrix=mat)
    verts = set(res["verts"])
    for f in bm.faces:
        if all(v in verts for v in f.verts):
            f.material_index = mat_idx
            f.smooth = False


def add_cyl_between(bm, p0, p1, r0, r1=None, segs=10, mat_idx=0, smooth=True):
    if r1 is None:
        r1 = r0
    v0, v1 = Vector(p0), Vector(p1)
    d = v1 - v0
    length = d.length
    if length < 1e-5:
        return
    mid = (v0 + v1) * 0.5
    q = Vector((0, 0, 1)).rotation_difference(d.normalized())
    mat = Matrix.Translation(mid) @ q.to_matrix().to_4x4()
    res = bmesh.ops.create_cone(
        bm,
        cap_ends=True,
        cap_tris=False,
        segments=segs,
        radius1=r0,
        radius2=r1,
        depth=length,
        matrix=mat,
    )
    verts = set(res["verts"])
    for f in bm.faces:
        if all(v in verts for v in f.verts):
            f.material_index = mat_idx
            f.smooth = smooth


def add_tube_path(bm, pts, radii, segs=12, mat_idx=0, smooth=True):
    for i in range(len(pts) - 1):
        r0 = radii[i] if isinstance(radii, (list, tuple)) else radii
        r1 = radii[i + 1] if isinstance(radii, (list, tuple)) else radii
        add_cyl_between(bm, pts[i], pts[i + 1], r0, r1, segs=segs, mat_idx=mat_idx, smooth=smooth)


def finish_and_export(bm, name, mats):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()

    # Auto box-project UVs cleanly for UE5 Lightmaps & tiling PBR materials
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    for m in mats:
        mesh.materials.append(m)

    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=0.02)
    bpy.ops.object.mode_set(mode='OBJECT')

    fbx_path = os.path.join(OUT_DIR, f"{name}.fbx")
    bpy.ops.export_scene.fbx(
        filepath=fbx_path,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options='FBX_SCALE_UNITS',
        axis_forward='-Y',
        axis_up='Z',
        mesh_smooth_type='FACE',
        use_mesh_modifiers=True,
        add_leaf_bones=False,
        bake_anim=False,
    )
    print(f"[EXPORTED] {fbx_path} ({len(mesh.polygons)} polys)")


# ---------------------------------------------------------------------------
# 1. SM_Manhattan_SuspensionBridge (Target Art A Horizon Icon!)
#    Span runs along Y (-130m .. +130m), viewing direction along X.
# ---------------------------------------------------------------------------
def build_manhattan_bridge():
    clear_scene()
    m_steel = make_mat("M_Bridge_SteelBlueGrey", (0.14, 0.17, 0.21), roughness=0.52, metallic=0.72)
    m_dark = make_mat("M_Bridge_CableDark", (0.09, 0.11, 0.14), roughness=0.45, metallic=0.80)
    m_stone = make_mat("M_Bridge_GranitePier", (0.24, 0.24, 0.23), roughness=0.82, metallic=0.0)
    m_light = make_mat("M_Bridge_DeckLamp", (1.0, 0.82, 0.48), roughness=0.2, emission=(1.0, 0.78, 0.40), emission_strength=18.0)

    bm = bmesh.new()

    span_half = 140.0
    tower_y = 44.0
    deck_z = 24.0
    tower_h = 84.0
    # Bridge width along X = 18m (roadway runs along Y so facing camera at -X sees full twin-tower silhouette!)
    # Wait: in Target Art A we look along +X toward the bridge angled slightly, seeing the FULL side-on/3-quarter twin tower span!
    # So running the span along Y (-140..+140) means looking from -X sees BOTH towers side-by-side across the frame!
    # Wait — look closely at Target Art A! The camera looks down Corliss Ave (+X) and sees the Manhattan Bridge
    # crossing the street LEFT-TO-RIGHT (span along Y), with TWO towering twin steel portals straddling the misty center-right!
    # Actually the Manhattan Bridge has ONE tower with 4 legs across the roadway width (2 outer + 2 inner legs, 3 openings —
    # wide center opening + 2 narrower side openings, with stacked X-bracing in the center bay and arches above!).
    # Wait: look at Target Art A closely! It is a single iconic Manhattan Bridge tower seen slightly angled (showing 4 vertical steel shafts,
    # 3 vertical bays of X-bracing, arched crowns at top, with the roadway running AWAY/DIAGONALLY across left-to-right)!
    # Let's build TWO full 4-leg Manhattan Bridge steel towers (at Y = -42m and Y = +42m) so whichever yaw we frame it at,
    # the silhouette matches Target Art A's exact X-braced gothic steel portals + catenary cables + vertical suspenders!

    def build_tower(ty):
        # Granite caisson base pier
        add_box(bm, (0.0, ty, 6.0), (22.0, 7.2, 12.0), mat_idx=2)
        add_box(bm, (0.0, ty, 12.6), (23.2, 8.0, 1.4), mat_idx=2)

        # 4 steel vertical legs across X: outer at +/-8.6m, inner at +/-3.2m (iconic Manhattan Bridge 3-bay tower!)
        leg_xs = (-8.6, -3.2, 3.2, 8.6)
        for lx in leg_xs:
            # Stepped/tapered steel column box + side flanges
            add_box(bm, (lx, ty, 12.0 + (tower_h - 12.0) * 0.5), (1.75, 2.8, tower_h - 12.0), mat_idx=0)
            # Decorative gothic crown finial & saddle cap on top of each leg!
            add_box(bm, (lx, ty, tower_h + 1.4), (2.35, 3.4, 2.6), mat_idx=0)
            add_cyl_between(bm, (lx, ty, tower_h + 2.7), (lx, ty, tower_h + 6.8), 1.05, 0.25, segs=8, mat_idx=0, smooth=False)

        # Horizontal tie beams & iconic X-bracing panels across the 3 bays
        bay_pairs = [(-8.6, -3.2), (-3.2, 3.2), (3.2, 8.6)]
        # Under-deck cross bracing (Z=14..23)
        for x0, x1 in bay_pairs:
            xm = 0.5 * (x0 + x1)
            bw = abs(x1 - x0)
            add_box(bm, (xm, ty, 22.8), (bw, 2.2, 1.6), mat_idx=0)
            add_cyl_between(bm, (x0, ty, 14.0), (x1, ty, 22.4), 0.35, 0.35, segs=6, mat_idx=0, smooth=False)
            add_cyl_between(bm, (x1, ty, 14.0), (x0, ty, 22.4), 0.35, 0.35, segs=6, mat_idx=0, smooth=False)

        # Upper tower X-bracing tiers (Z=36..80) — open roadway portals from Z=24..36!
        tiers = [(36.0, 47.0), (47.0, 58.0), (58.0, 69.0), (69.0, 79.0)]
        for z0, z1 in tiers:
            for idx, (x0, x1) in enumerate(bay_pairs):
                xm = 0.5 * (x0 + x1)
                bw = abs(x1 - x0)
                add_box(bm, (xm, ty, z0), (bw, 1.8, 1.3), mat_idx=0)
                add_box(bm, (xm, ty, z1), (bw, 1.8, 1.3), mat_idx=0)
                # Double X-bracing in outer bays & top center bay
                for dy in (-0.75, 0.75):
                    add_cyl_between(bm, (x0, ty + dy, z0 + 0.5), (x1, ty + dy, z1 - 0.5), 0.28, 0.28, segs=6, mat_idx=0, smooth=False)
                    add_cyl_between(bm, (x1, ty + dy, z0 + 0.5), (x0, ty + dy, z1 - 0.5), 0.28, 0.28, segs=6, mat_idx=0, smooth=False)

        # Ornate Manhattan Bridge crown cornice & arched top header across all 4 legs!
        add_box(bm, (0.0, ty, tower_h - 1.2), (19.8, 3.1, 2.4), mat_idx=0)
        # Roadway portal decorative arches at Z=34..37
        for x0, x1 in bay_pairs:
            xm = 0.5 * (x0 + x1)
            r = abs(x1 - x0) * 0.45
            steps = 7
            for k in range(steps):
                a0 = math.pi * k / steps
                a1 = math.pi * (k + 1) / steps
                p0 = (xm - r * math.cos(a0), ty, 33.2 + r * 0.55 * math.sin(a0))
                p1 = (xm - r * math.cos(a1), ty, 33.2 + r * 0.55 * math.sin(a1))
                add_cyl_between(bm, p0, p1, 0.42, 0.42, segs=6, mat_idx=0, smooth=False)

    build_tower(-tower_y)
    build_tower(tower_y)

    # Double-deck Warren steel lattice truss roadway along Y (-span_half .. +span_half)
    truss_h = 5.4
    add_box(bm, (0.0, 0.0, deck_z), (18.6, span_half * 2.0, 1.1), mat_idx=0)
    add_box(bm, (0.0, 0.0, deck_z + truss_h), (18.6, span_half * 2.0, 0.8), mat_idx=0)

    bay_len = 6.0
    n_bays = int((span_half * 2.0) / bay_len)
    for tx in (-9.0, -3.2, 3.2, 9.0):
        for i in range(n_bays):
            y0 = -span_half + i * bay_len
            y1 = y0 + bay_len
            add_cyl_between(bm, (tx, y0, deck_z), (tx, y0, deck_z + truss_h), 0.22, 0.22, segs=5, mat_idx=0, smooth=False)
            if i % 2 == 0:
                add_cyl_between(bm, (tx, y0, deck_z), (tx, y1, deck_z + truss_h), 0.20, 0.20, segs=5, mat_idx=0, smooth=False)
            else:
                add_cyl_between(bm, (tx, y0, deck_z + truss_h), (tx, y1, deck_z), 0.20, 0.20, segs=5, mat_idx=0, smooth=False)

    # Catenary main suspension cables (4 cables matching the 4 tower legs!) + dense vertical suspender ropes
    def cable_z(y):
        if abs(y) <= tower_y:
            # Main center span catenary dipping down to deck_z + 11.5 at center
            u = y / tower_y
            return (deck_z + 11.5) + (tower_h + 1.0 - (deck_z + 11.5)) * (u * u)
        else:
            # Side spans sweeping down toward anchorages
            u = (abs(y) - tower_y) / (span_half - tower_y)
            u = min(1.0, max(0.0, u))
            return (tower_h + 1.0) * ((1.0 - u) ** 1.45) + (deck_z + 4.5) * (1.0 - (1.0 - u) ** 1.45)

    y_samples = [-span_half + i * 3.5 for i in range(int((span_half * 2.0) / 3.5) + 1)]
    for cx in (-8.6, -3.2, 3.2, 8.6):
        pts = [(cx, y, cable_z(y)) for y in y_samples]
        add_tube_path(bm, pts, 0.42, segs=8, mat_idx=1, smooth=True)
        # Vertical suspender cables every 4.2m
        y_cur = -span_half + 6.0
        while y_cur < span_half - 4.0:
            if abs(abs(y_cur) - tower_y) > 3.5:
                cz = cable_z(y_cur)
                if cz > deck_z + truss_h + 1.0:
                    add_cyl_between(bm, (cx, y_cur, deck_z + truss_h), (cx, y_cur, cz), 0.10, 0.10, segs=5, mat_idx=1, smooth=False)
            y_cur += 4.2

    # Tiny warm amber bridge roadway lamps every 16m along outer rails
    for ly in range(-112, 113, 16):
        for lx in (-9.1, 9.1):
            add_box(bm, (lx, float(ly), deck_z + truss_h + 1.2), (0.45, 0.45, 0.45), mat_idx=3)

    finish_and_export(bm, "SM_Manhattan_SuspensionBridge", [m_steel, m_dark, m_stone, m_light])


# ---------------------------------------------------------------------------
# 2. SM_BlackUmbrella_HQ (Wet rain-taut black umbrella for CitySampleCrowd hands!)
#    Origin at grip handle (0,0,0), shaft goes UP along +Z to canopy at Z=0.86m.
# ---------------------------------------------------------------------------
def build_black_umbrella():
    clear_scene()
    m_canopy = make_mat("M_Umbrella_WetNylon", (0.025, 0.028, 0.034), roughness=0.22, metallic=0.05)
    m_metal = make_mat("M_Umbrella_Steel", (0.15, 0.16, 0.18), roughness=0.30, metallic=0.90)
    m_wood = make_mat("M_Umbrella_WalnutHandle", (0.14, 0.08, 0.04), roughness=0.35, metallic=0.0)

    bm = bmesh.new()
    # Shaft from Z=0.0 to Z=0.96
    add_cyl_between(bm, (0, 0, -0.02), (0, 0, 0.98), 0.007, 0.0055, segs=10, mat_idx=1)
    # Curved walnut J-handle below Z=0.0
    handle_pts = []
    for i in range(11):
        t = i / 10.0
        ang = t * math.pi
        handle_pts.append((0.0, 0.036 * (1.0 - math.cos(ang)), -0.02 - 0.055 * math.sin(ang)))
    add_tube_path(bm, [(0, 0, 0.03), (0, 0, -0.02)] + handle_pts, 0.011, segs=10, mat_idx=2)

    # 8-rib taut domed canopy (radius 0.56m, peak at Z=0.89m, rim at Z=0.66m)
    n_ribs = 8
    n_rings = 7
    peak_z = 0.89
    rim_r = 0.56
    rim_drop = 0.23
    ring_verts = []
    top_v = bm.verts.new((0.0, 0.0, peak_z))

    for ri in range(1, n_rings + 1):
        u = ri / n_rings
        r_base = rim_r * math.sin(u * math.pi * 0.52)
        z_base = peak_z - rim_drop * (u ** 1.75)
        row = []
        n_seg = n_ribs * 3  # 3 segments per gore for subtle scalloped tension!
        for si in range(n_seg):
            ang = 2.0 * math.pi * si / n_seg
            sub = (si % 3) / 3.0
            # Slight concave scallop between ribs
            scallop = math.sin(sub * math.pi)
            r = r_base * (1.0 - 0.028 * (u ** 1.4) * scallop)
            z = z_base + 0.014 * (u ** 1.6) * scallop
            row.append(bm.verts.new((r * math.cos(ang), r * math.sin(ang), z)))
        ring_verts.append(row)

    # Top fan
    for si in range(len(ring_verts[0])):
        s2 = (si + 1) % len(ring_verts[0])
        f = bm.faces.new((top_v, ring_verts[0][si], ring_verts[0][s2]))
        f.material_index = 0; f.smooth = True
    # Quads + subtle solidify thickness by duplicating downward 3mm
    for ri in range(len(ring_verts) - 1):
        r0, r1 = ring_verts[ri], ring_verts[ri + 1]
        for si in range(len(r0)):
            s2 = (si + 1) % len(r0)
            f = bm.faces.new((r0[si], r1[si], r1[s2], r0[s2]))
            f.material_index = 0; f.smooth = True
    # Underside duplicate faces so canopy is double-sided from low camera angles!
    bmesh.ops.solidify(bm, geom=list(bm.faces), thickness=0.004)

    # Interior steel ribs + stretchers
    for rib in range(n_ribs):
        ang = 2.0 * math.pi * rib / n_ribs
        ca, sa = math.cos(ang), math.sin(ang)
        mid_pt = (0.32 * ca, 0.32 * sa, 0.78)
        rim_pt = (rim_r * 0.98 * ca, rim_r * 0.98 * sa, peak_z - rim_drop - 0.005)
        add_cyl_between(bm, (0, 0, peak_z - 0.01), mid_pt, 0.003, 0.003, segs=6, mat_idx=1)
        add_cyl_between(bm, mid_pt, rim_pt, 0.003, 0.0025, segs=6, mat_idx=1)
        add_cyl_between(bm, (0, 0, 0.62), mid_pt, 0.0025, 0.0025, segs=6, mat_idx=1)

    finish_and_export(bm, "SM_BlackUmbrella_HQ", [m_canopy, m_metal, m_wood])


# ---------------------------------------------------------------------------
# 3. SM_UV_Flashlight_HQ (Knurled anodized 395nm tactical UV torch)
#    Origin at grip center; flashlight points along +X!
# ---------------------------------------------------------------------------
def build_uv_flashlight():
    clear_scene()
    m_body = make_mat("M_Torch_AnodizedBlack", (0.04, 0.045, 0.052), roughness=0.28, metallic=0.88)
    m_lens = make_mat("M_Torch_UVLens395nm", (0.42, 0.34, 1.0), roughness=0.10, metallic=0.0, emission=(0.48, 0.38, 1.0), emission_strength=32.0)
    m_btn = make_mat("M_Torch_RubberCap", (0.08, 0.08, 0.09), roughness=0.72, metallic=0.0)

    bm = bmesh.new()
    # Tail cap (-0.09..-0.07), grip tube (-0.07..+0.04), flared tactical head (+0.04..+0.095)
    add_cyl_between(bm, (-0.092, 0, 0), (-0.070, 0, 0), 0.017, 0.017, segs=18, mat_idx=0)
    add_cyl_between(bm, (-0.096, 0, 0), (-0.091, 0, 0), 0.011, 0.011, segs=14, mat_idx=2)
    add_cyl_between(bm, (-0.070, 0, 0), (0.042, 0, 0), 0.0155, 0.0155, segs=18, mat_idx=0)
    # Grip cooling rings
    for rx in (-0.055, -0.040, -0.025, 0.010, 0.025):
        add_cyl_between(bm, (rx, 0, 0), (rx + 0.005, 0, 0), 0.0168, 0.0168, segs=18, mat_idx=0)
    # Flared head bezel
    add_cyl_between(bm, (0.042, 0, 0), (0.062, 0, 0), 0.016, 0.024, segs=20, mat_idx=0)
    add_cyl_between(bm, (0.062, 0, 0), (0.096, 0, 0), 0.024, 0.0245, segs=20, mat_idx=0)
    # Glowing recessed 395nm violet LED emitter disk
    add_cyl_between(bm, (0.091, 0, 0), (0.097, 0, 0), 0.020, 0.020, segs=18, mat_idx=1)

    finish_and_export(bm, "SM_UV_Flashlight_HQ", [m_body, m_lens, m_btn])


# ---------------------------------------------------------------------------
# 4. SM_Luminol_SprayBottle_HQ (White translucent HDPE bottle + red trigger!)
#    Origin at neck grip (0,0,0), nozzle aims along +X, bottle hangs below to -0.17m!
# ---------------------------------------------------------------------------
def build_luminol_spray_bottle():
    clear_scene()
    m_bottle = make_mat("M_Luminol_WhiteHDPE", (0.86, 0.89, 0.93), roughness=0.32, metallic=0.0)
    m_red = make_mat("M_Luminol_RedTrigger", (0.68, 0.08, 0.08), roughness=0.30, metallic=0.05)
    m_label = make_mat("M_Luminol_BlueLabel", (0.14, 0.28, 0.46), roughness=0.45, metallic=0.0)

    bm = bmesh.new()
    # Bottle body Z = -0.175 .. -0.025
    add_cyl_between(bm, (0, 0, -0.175), (0, 0, -0.075), 0.041, 0.043, segs=20, mat_idx=0)
    # Tapered shoulder Z = -0.075 .. -0.018
    add_cyl_between(bm, (0, 0, -0.075), (0, 0, -0.025), 0.043, 0.017, segs=20, mat_idx=0)
    # Forensic blue wrap label band around middle of bottle
    add_cyl_between(bm, (0, 0, -0.150), (0, 0, -0.092), 0.0432, 0.0438, segs=20, mat_idx=2)
    # Threaded collar
    add_cyl_between(bm, (0, 0, -0.025), (0, 0, 0.002), 0.019, 0.019, segs=16, mat_idx=0)
    # Molded sprayer head + snout aiming +X
    add_box(bm, (0.016, 0.0, 0.026), (0.078, 0.028, 0.036), mat_idx=0)
    # Red twist nozzle tip at +X
    add_box(bm, (0.062, 0.0, 0.030), (0.020, 0.018, 0.018), mat_idx=1)
    # Red curved trigger lever
    add_box(bm, (0.044, 0.0, 0.000), (0.010, 0.014, 0.042), mat_idx=1, rot_euler=(0.0, 0.34, 0.0))

    finish_and_export(bm, "SM_Luminol_SprayBottle_HQ", [m_bottle, m_red, m_label])


# ---------------------------------------------------------------------------
# 5. SM_Diner_Booth_HQ & SM_Diner_Counter_HQ & SM_Diner_MenuBoard_HQ (Sal's Diner!)
# ---------------------------------------------------------------------------
def build_diner_interior_props():
    # A. Vintage Red-Leather Booth Pair + Formica Chrome Table + Condiments
    clear_scene()
    m_vinyl = make_mat("M_Diner_RedVinyl", (0.28, 0.055, 0.045), roughness=0.34, metallic=0.0)
    m_formica = make_mat("M_Diner_FormicaTop", (0.76, 0.74, 0.68), roughness=0.22, metallic=0.05)
    m_chrome = make_mat("M_Diner_Chrome", (0.78, 0.80, 0.82), roughness=0.14, metallic=0.95)
    m_wood = make_mat("M_Diner_DarkOak", (0.14, 0.08, 0.05), roughness=0.52, metallic=0.0)
    m_ketchup = make_mat("M_Diner_Ketchup", (0.62, 0.06, 0.04), roughness=0.22, metallic=0.0)

    bm = bmesh.new()
    # Two opposing booths along X = -0.82 and +0.82, bench width along Y = 1.25m
    for s in (-1.0, 1.0):
        # Dark oak plinth base
        add_box(bm, (s * 0.82, 0.0, 0.16), (0.56, 1.26, 0.32), mat_idx=3)
        # Cushioned red vinyl seat
        add_box(bm, (s * 0.78, 0.0, 0.38), (0.54, 1.24, 0.14), mat_idx=0)
        # Tufted vertical ribs on backrest
        add_box(bm, (s * 1.02, 0.0, 0.68), (0.14, 1.26, 0.72), mat_idx=3)
        for bi in range(5):
            by = -0.48 + bi * 0.24
            add_cyl_between(bm, (s * 0.94, by, 0.42), (s * 0.96, by, 1.02), 0.115, 0.105, segs=10, mat_idx=0)
        # Chrome top cap trim
        add_box(bm, (s * 1.00, 0.0, 1.05), (0.16, 1.28, 0.04), mat_idx=2)

    # Center diner table (Formica top + chrome edge band + pedestal leg)
    add_box(bm, (0.0, 0.0, 0.75), (0.76, 1.18, 0.045), mat_idx=1)
    add_box(bm, (0.0, 0.0, 0.75), (0.78, 1.20, 0.032), mat_idx=2)
    add_cyl_between(bm, (0.0, -0.25, 0.02), (0.0, -0.25, 0.74), 0.045, 0.045, segs=12, mat_idx=2)
    add_cyl_between(bm, (0.0,  0.25, 0.02), (0.0,  0.25, 0.74), 0.045, 0.045, segs=12, mat_idx=2)
    add_box(bm, (0.0, 0.0, 0.02), (0.46, 0.78, 0.04), mat_idx=2)

    # Tabletop condiment clutter (chrome napkin holder, ketchup bottle, coffee mugs!)
    add_box(bm, (0.05, 0.44, 0.85), (0.10, 0.13, 0.15), mat_idx=2)
    add_cyl_between(bm, (-0.12, 0.40, 0.77), (-0.12, 0.40, 0.94), 0.028, 0.015, segs=10, mat_idx=4)
    add_cyl_between(bm, (0.14, -0.22, 0.77), (0.14, -0.22, 0.87), 0.038, 0.040, segs=12, mat_idx=1)
    add_cyl_between(bm, (-0.16, -0.12, 0.77), (-0.16, -0.12, 0.87), 0.038, 0.040, segs=12, mat_idx=1)

    finish_and_export(bm, "SM_Diner_Booth_HQ", [m_vinyl, m_formica, m_chrome, m_wood, m_ketchup])

    # B. Stainless Diner Counter + Coffee Urns + Chrome Stools
    clear_scene()
    m_steel = make_mat("M_Counter_BrushedSteel", (0.58, 0.62, 0.63), roughness=0.26, metallic=0.88)
    m_top = make_mat("M_Counter_CreamTop", (0.78, 0.77, 0.72), roughness=0.20, metallic=0.05)
    m_vinyl = make_mat("M_Counter_RedStool", (0.30, 0.06, 0.05), roughness=0.32, metallic=0.0)
    m_chrome = make_mat("M_Counter_Chrome", (0.82, 0.84, 0.86), roughness=0.14, metallic=0.95)
    m_coffee = make_mat("M_Counter_CoffeePot", (0.06, 0.04, 0.03), roughness=0.12, metallic=0.1)

    bm = bmesh.new()
    # Long counter body (3.6m wide along Y, 0.72m deep, 1.02m tall)
    add_box(bm, (0.0, 0.0, 0.48), (0.66, 3.60, 0.96), mat_idx=0)
    add_box(bm, (0.04, 0.0, 0.99), (0.78, 3.66, 0.06), mat_idx=1)
    # Footrest chrome rail along customer side (+X)
    add_cyl_between(bm, (0.44, -1.75, 0.20), (0.44, 1.75, 0.20), 0.022, 0.022, segs=10, mat_idx=3)
    # Twin stainless coffee urns & glass pie display case on counter!
    for uy in (-1.05, -0.68):
        add_cyl_between(bm, (-0.08, uy, 1.02), (-0.08, uy, 1.54), 0.14, 0.135, segs=16, mat_idx=3)
        add_cyl_between(bm, (-0.08, uy, 1.54), (-0.08, uy, 1.60), 0.14, 0.04, segs=16, mat_idx=3)
    add_box(bm, (-0.06, 0.20, 1.24), (0.42, 0.72, 0.44), mat_idx=3)
    add_cyl_between(bm, (-0.06, 1.05, 1.02), (-0.06, 1.05, 1.24), 0.09, 0.06, segs=14, mat_idx=4)
    # 5 classic chrome swivel stools with red vinyl cushions
    for sy in (-1.40, -0.70, 0.0, 0.70, 1.40):
        add_cyl_between(bm, (0.68, sy, 0.0), (0.68, sy, 0.68), 0.032, 0.032, segs=10, mat_idx=3)
        add_cyl_between(bm, (0.68, sy, 0.0), (0.68, sy, 0.03), 0.16, 0.12, segs=14, mat_idx=3)
        add_cyl_between(bm, (0.68, sy, 0.68), (0.68, sy, 0.79), 0.19, 0.185, segs=16, mat_idx=2)

    finish_and_export(bm, "SM_Diner_Counter_HQ", [m_steel, m_top, m_vinyl, m_chrome, m_coffee])

    # C. Backlit Diner Menu Boards (3 framed cream/green panels side by side)
    clear_scene()
    m_frame = make_mat("M_Menu_MetalFrame", (0.14, 0.18, 0.17), roughness=0.45, metallic=0.75)
    m_panel = make_mat("M_Menu_WarmBacklit", (0.88, 0.92, 0.84), roughness=0.30, emission=(0.82, 0.90, 0.78), emission_strength=2.2)
    bm = bmesh.new()
    for mx in (-0.88, 0.0, 0.88):
        add_box(bm, (0.0, mx, 0.0), (0.06, 0.82, 0.68), mat_idx=0)
        add_box(bm, (0.032, mx, 0.0), (0.015, 0.74, 0.60), mat_idx=1)
    finish_and_export(bm, "SM_Diner_MenuBoard_HQ", [m_frame, m_panel])


# ---------------------------------------------------------------------------
# 6. SM_Gooseneck_Streetlamp_HQ (Authentic NYC Curved Goose-Neck Sodium Streetlamp!)
#    Arm curves out along +X to (+2.55m, 0, +7.85m), pole base at (0,0,0)!
# ---------------------------------------------------------------------------
def build_gooseneck_streetlamp():
    clear_scene()
    m_iron = make_mat("M_Lamp_CastIron", (0.065, 0.072, 0.078), roughness=0.42, metallic=0.82)
    m_alum = make_mat("M_Lamp_CobraHead", (0.14, 0.15, 0.16), roughness=0.35, metallic=0.88)
    m_bulb = make_mat("M_Lamp_SodiumGlow", (1.0, 0.78, 0.36), roughness=0.15, emission=(1.0, 0.74, 0.32), emission_strength=48.0)

    bm = bmesh.new()
    # Octagonal cast-iron NYC pedestal base with stepped moldings (Z=0..1.35m)
    add_cyl_between(bm, (0, 0, 0.0), (0, 0, 0.24), 0.24, 0.22, segs=8, mat_idx=0, smooth=False)
    add_cyl_between(bm, (0, 0, 0.24), (0, 0, 0.95), 0.19, 0.145, segs=8, mat_idx=0, smooth=False)
    add_cyl_between(bm, (0, 0, 0.95), (0, 0, 1.12), 0.175, 0.13, segs=12, mat_idx=0)
    # Tapered steel shaft (Z=1.12..6.55m)
    add_cyl_between(bm, (0, 0, 1.12), (0, 0, 6.55), 0.105, 0.068, segs=14, mat_idx=0)
    # Graceful NYC curved davit / goose-neck arm reaching to X=+2.55m, Z=7.85m
    arm_pts = []
    arm_rad = []
    for i in range(13):
        t = i / 12.0
        # Cubic curve sweeping smoothly up and out along +X
        ang = t * (math.pi * 0.56)
        x = 2.48 * (1.0 - math.cos(ang)) / (1.0 - math.cos(math.pi * 0.56))
        z = 6.50 + 1.48 * math.sin(t * math.pi * 0.65)
        arm_pts.append((x, 0.0, z))
        arm_rad.append(0.062 * (1.0 - 0.35 * t))
    add_tube_path(bm, arm_pts, arm_rad, segs=10, mat_idx=0)

    # Support strut brace
    add_cyl_between(bm, (0.04, 0.0, 6.05), (0.95, 0.0, 7.12), 0.025, 0.022, segs=8, mat_idx=0)

    # Cobra-head aluminum luminaire housing at end of arm
    ex, _, ez = arm_pts[-1]
    add_box(bm, (ex + 0.16, 0.0, ez + 0.02), (0.58, 0.28, 0.14), mat_idx=1, rot_euler=(0, 0.10, 0))
    add_cyl_between(bm, (ex + 0.20, 0.0, ez - 0.05), (ex + 0.20, 0.0, ez - 0.10), 0.14, 0.10, segs=14, mat_idx=2)

    finish_and_export(bm, "SM_Gooseneck_Streetlamp_HQ", [m_iron, m_alum, m_bulb])


# ---------------------------------------------------------------------------
# 7. SM_Brownstone_Stoop_HQ (Sculpted NYC Brownstone/Granite Entry Stoop + Iron Rails!)
#    Faces +Y (steps descend toward +Y), snaps right against ModularBuildingSet doorways!
# ---------------------------------------------------------------------------
def build_brownstone_stoop():
    clear_scene()
    m_stone = make_mat("M_Stoop_WeatheredGranite", (0.28, 0.26, 0.24), roughness=0.72, metallic=0.0)
    m_iron = make_mat("M_Stoop_WroughtIron", (0.045, 0.05, 0.055), roughness=0.38, metallic=0.85)

    bm = bmesh.new()
    width = 2.60
    n_steps = 7
    step_rise = 0.19
    step_run = 0.32
    top_z = n_steps * step_rise  # 1.33m high landing

    # Top landing platform
    add_box(bm, (0.0, 0.55, top_z * 0.5), (width, 1.10, top_z), mat_idx=0)
    # 7 steps descending toward +Y
    for i in range(n_steps):
        sz = (n_steps - 1 - i) * step_rise + step_rise
        sy = 1.10 + (i + 0.5) * step_run
        add_box(bm, (0.0, sy, sz * 0.5), (width - 0.36, step_run + 0.02, sz), mat_idx=0)
        # Subtle protruding bullnose tread lip
        add_box(bm, (0.0, sy + step_run * 0.45, sz - 0.025), (width - 0.32, 0.08, 0.05), mat_idx=0)

    # Sculpted stone cheek walls & stepped newel pillars flanking both sides
    end_y = 1.10 + n_steps * step_run
    for sx in (-width * 0.5 + 0.12, width * 0.5 - 0.12):
        # Upper cheek wall
        add_box(bm, (sx, 0.55, (top_z + 0.35) * 0.5), (0.24, 1.12, top_z + 0.35), mat_idx=0)
        # Sloped stepped side wall + bottom newel pillar
        for i in range(n_steps):
            sz = (n_steps - i) * step_rise + 0.22
            sy = 1.10 + (i + 0.5) * step_run
            add_box(bm, (sx, sy, sz * 0.5), (0.24, step_run + 0.02, sz), mat_idx=0)
        add_box(bm, (sx, end_y + 0.14, 0.48), (0.34, 0.34, 0.96), mat_idx=0)
        add_box(bm, (sx, end_y + 0.14, 0.99), (0.40, 0.40, 0.08), mat_idx=0)

        # Wrought-iron handrail + vertical balusters running cleanly down both sides!
        p_top = (sx, 0.20, top_z + 0.92)
        p_mid = (sx, 1.10, top_z + 0.92)
        p_bot = (sx, end_y + 0.10, 0.98)
        add_cyl_between(bm, p_top, p_mid, 0.026, 0.026, segs=8, mat_idx=1)
        add_cyl_between(bm, p_mid, p_bot, 0.026, 0.026, segs=8, mat_idx=1)
        add_cyl_between(bm, (sx, 0.20, top_z + 0.15), (sx, 0.20, top_z + 0.94), 0.028, 0.028, segs=8, mat_idx=1)
        add_cyl_between(bm, (sx, 1.10, top_z + 0.15), (sx, 1.10, top_z + 0.94), 0.028, 0.028, segs=8, mat_idx=1)
        for bi in range(1, 9):
            t = bi / 9.0
            by = 1.10 + t * (end_y - 1.00)
            bz_top = (top_z + 0.92) * (1.0 - t) + 0.98 * t
            bz_bot = (top_z + 0.12) * (1.0 - t) + 0.20 * t
            add_cyl_between(bm, (sx, by, bz_bot), (sx, by, bz_top), 0.012, 0.012, segs=6, mat_idx=1)

    finish_and_export(bm, "SM_Brownstone_Stoop_HQ", [m_stone, m_iron])


# ---------------------------------------------------------------------------
# 8. SM_WroughtIron_Fence_HQ (4m modular NYC spear-tip wrought-iron fence!)
# ---------------------------------------------------------------------------
def build_wrought_iron_fence():
    clear_scene()
    m_stone = make_mat("M_Fence_StoneCurb", (0.26, 0.25, 0.24), roughness=0.78, metallic=0.0)
    m_iron = make_mat("M_Fence_WroughtIron", (0.04, 0.045, 0.05), roughness=0.38, metallic=0.86)

    bm = bmesh.new()
    length = 4.0
    # Low weathered limestone plinth curb
    add_box(bm, (0.0, 0.0, 0.12), (length, 0.26, 0.24), mat_idx=0)
    # End posts with finial spheres
    for px in (-length * 0.5, length * 0.5):
        add_box(bm, (px, 0.0, 0.78), (0.07, 0.07, 1.14), mat_idx=1)
        add_cyl_between(bm, (px, 0.0, 1.35), (px, 0.0, 1.44), 0.045, 0.01, segs=8, mat_idx=1)
    # Horizontal top & bottom iron bars
    add_box(bm, (0.0, 0.0, 0.34), (length, 0.038, 0.038), mat_idx=1)
    add_box(bm, (0.0, 0.0, 1.18), (length, 0.038, 0.038), mat_idx=1)
    add_box(bm, (0.0, 0.0, 1.06), (length, 0.032, 0.032), mat_idx=1)
    # 25 spear-tip vertical pickets
    for i in range(1, 26):
        px = -length * 0.5 + i * (length / 26.0)
        add_cyl_between(bm, (px, 0.0, 0.24), (px, 0.0, 1.24), 0.011, 0.011, segs=6, mat_idx=1)
        add_cyl_between(bm, (px, 0.0, 1.24), (px, 0.0, 1.34), 0.018, 0.002, segs=4, mat_idx=1, smooth=False)

    finish_and_export(bm, "SM_WroughtIron_Fence_HQ", [m_stone, m_iron])


if __name__ == "__main__":
    build_manhattan_bridge()
    build_black_umbrella()
    build_uv_flashlight()
    build_luminol_spray_bottle()
    build_diner_interior_props()
    build_gooseneck_streetlamp()
    build_brownstone_stoop()
    build_wrought_iron_fence()
    print("[HYDE_PROPS_V5] ALL 10 HERO PROPS & LANDMARKS EXPORTED CLEANLY!")
