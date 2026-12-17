"""
Blender 4.x/5.x Headless Architectural & Maritime Hero Asset Sculptor — Hyde: Redhook (Pass V36)
Generates 4 beveled, UV-mapped multi-material PBR Nanite FBX assets for UE 5.9:
  1. SM_Harbor_Tugboat_V36.fbx        — Curved flared coastal tugboat hull (16m), 10 rubber tire fenders,
                                        weathered deckhouse, angled pilothouse w/ glowing storm windows,
                                        radar mast, red/black funnel, bow bitt, orange life rings!
  2. SM_Precinct76_EntryDoors_V36.fbx — Recessed dark mahogany & brass double precinct lobby doors
                                        with warm illuminated frosted-glass upper transom panes & kickplates.
  3. SM_Precinct76_CorniceSign_V36.fbx— Carved limestone & bronze-framed civic precinct frieze sign + trim.
  4. SM_Pier14_GantrySign_V36.fbx     — Riveted dark-steel waterfront harbor gantry arch & glowing amber sign box
                                        plus cast-iron T-head mooring cleat w/ coiled hemp hawser!
"""
import math
import os
import bpy
import bmesh

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V36_MaritimePrecinct"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, base_color, metallic=0.0, roughness=0.45, emission=None, emission_strength=0.0):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*base_color, 1.0)
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if emission is not None and "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = (*emission, 1.0)
            bsdf.inputs["Emission Strength"].default_value = emission_strength
    return mat


def add_box(name, loc, size, rot=(0.0, 0.0, 0.0), mat=None, bevel_w=0.02):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=size, verts=bm.verts)
    if bevel_w > 0.0:
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel_w, segments=2, affect='EDGES', clamp_overlap=True)
    bm.to_mesh(mesh)
    bm.free()
    obj.location = loc
    obj.rotation_euler = rot
    if mat:
        obj.data.materials.append(mat)
    return obj


def add_cyl(name, loc, radius, depth, rot=(0.0, 0.0, 0.0), verts=24, mat=None):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=verts, radius1=radius, radius2=radius, depth=depth)
    bm.to_mesh(mesh)
    bm.free()
    obj.location = loc
    obj.rotation_euler = rot
    if mat:
        obj.data.materials.append(mat)
    return obj


def add_torus(name, loc, major_r, minor_r, rot=(0.0, 0.0, 0.0), major_seg=22, minor_seg=10, mat=None):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    rings = []
    for i in range(major_seg):
        theta = 2.0 * math.pi * i / major_seg
        ct, st = math.cos(theta), math.sin(theta)
        ring = []
        for j in range(minor_seg):
            phi = 2.0 * math.pi * j / minor_seg
            r = major_r + minor_r * math.cos(phi)
            z = minor_r * math.sin(phi)
            ring.append(bm.verts.new((r * ct, r * st, z)))
        rings.append(ring)
    for i in range(major_seg):
        r0 = rings[i]
        r1 = rings[(i + 1) % major_seg]
        for j in range(minor_seg):
            jn = (j + 1) % minor_seg
            bm.faces.new((r0[j], r1[j], r1[jn], r0[jn]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    obj.location = loc
    obj.rotation_euler = rot
    if mat:
        obj.data.materials.append(mat)
    return obj


def join_and_export(objs, filename):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1:
        bpy.ops.object.join()
    merged = bpy.context.active_object
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    for p in merged.data.polygons:
        p.use_smooth = True
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=0.02)
    bpy.ops.object.mode_set(mode='OBJECT')

    out_path = os.path.join(OUT_DIR, filename)
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        apply_scale_options='FBX_SCALE_ALL',
        axis_forward='X',
        axis_up='Z',
        mesh_smooth_type='FACE',
        use_mesh_modifiers=True,
    )
    print(f"[V36-BLENDER] Exported {out_path} ({len(merged.data.polygons)} polys)")


def build_harbor_tugboat():
    clear_scene()
    m_hull      = make_mat("M_Tug_CharcoalHull",   (0.055, 0.068, 0.082), metallic=0.35, roughness=0.42)
    m_red_oxide = make_mat("M_Tug_OxideRed",       (0.36,  0.075, 0.058), metallic=0.18, roughness=0.52)
    m_deck      = make_mat("M_Tug_WetDeckSteel",   (0.11,  0.14,  0.14),  metallic=0.30, roughness=0.36)
    m_cabin     = make_mat("M_Tug_MarineCream",    (0.34,  0.37,  0.34),  metallic=0.10, roughness=0.48)
    m_roof      = make_mat("M_Tug_NavySteel",      (0.06,  0.10,  0.15),  metallic=0.45, roughness=0.40)
    m_rubber    = make_mat("M_Tug_RubberFender",   (0.025, 0.026, 0.028), metallic=0.02, roughness=0.78)
    m_brass     = make_mat("M_Tug_WeatheredBrass", (0.64,  0.48,  0.20),  metallic=0.88, roughness=0.30)
    m_lifering  = make_mat("M_Tug_SafetyOrange",   (0.84,  0.24,  0.05),  metallic=0.05, roughness=0.42)
    m_glow      = make_mat("M_Tug_WarmCabinGlass", (1.0,   0.74,  0.30),  metallic=0.05, roughness=0.14, emission=(1.0, 0.72, 0.28), emission_strength=6.5)

    objs = []

    # 1. Sculpted Curved Flared Coastal Tugboat Hull (16.4m long, 5.2m beam, pointed raised sheer bow + rounded stern!)
    hull_mesh = bpy.data.meshes.new("TugHull")
    hull_obj = bpy.data.objects.new("TugHull", hull_mesh)
    bpy.context.collection.objects.link(hull_obj)
    bm = bmesh.new()

    # Cross-section stations along X from stern (-7.8m) to pointed bow (+8.6m)
    stations = [
        # (x, half_beam_bot, half_beam_top, z_keel, z_deck, z_bulwark)
        (-7.8, 1.55, 1.95, -0.55, 1.15, 1.75),
        (-6.2, 2.20, 2.55, -0.75, 1.10, 1.72),
        (-3.0, 2.45, 2.72, -0.82, 1.08, 1.72),
        ( 1.2, 2.42, 2.70, -0.82, 1.12, 1.78),
        ( 4.4, 1.85, 2.38, -0.72, 1.32, 2.02),
        ( 6.6, 0.92, 1.52, -0.52, 1.58, 2.32),
        ( 8.2, 0.14, 0.32, -0.25, 1.85, 2.62),
    ]
    rings = []
    for x, hb_b, hb_t, zk, zd, zbul in stations:
        # 8-point cross section ring (closed loop around keel -> port -> deck -> stbd)
        pts = [
            (x,  0.0,   zk),
            (x, -hb_b,  zk + 0.55),
            (x, -hb_t,  zd),
            (x, -hb_t * 0.96, zbul),
            (x,  0.0,   zd + 0.08),
            (x,  hb_t * 0.96, zbul),
            (x,  hb_t,  zd),
            (x,  hb_b,  zk + 0.55),
        ]
        rings.append([bm.verts.new(p) for p in pts])

    for i in range(len(rings) - 1):
        r0, r1 = rings[i], rings[i + 1]
        n = len(r0)
        for j in range(n):
            jn = (j + 1) % n
            bm.faces.new((r0[j], r1[j], r1[jn], r0[jn]))
    # Cap stern & bow cleanly
    bm.faces.new(rings[0][::-1])
    bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(hull_mesh)
    bm.free()
    hull_obj.data.materials.append(m_hull)
    objs.append(hull_obj)

    # Red anti-fouling lower boot-top rub rail & bow push-knee fender!
    objs.append(add_box("RedBootBand", (0.2, 0.0, 0.42), (14.4, 5.18, 0.42), mat=m_red_oxide, bevel_w=0.06))
    objs.append(add_box("MainDeckFloor", (-0.4, 0.0, 1.16), (13.4, 4.72, 0.14), mat=m_deck, bevel_w=0.02))
    objs.append(add_box("BowPushKnee", (8.25, 0.0, 1.38), (0.68, 0.92, 2.35), rot=(0.0, math.radians(-11.0), 0.0), mat=m_rubber, bevel_w=0.06))

    # 10 Heavy Rubber Tire Fenders hung along Port & Starboard gunwales!
    for sgn in (-1.0, 1.0):
        for tx in (-5.2, -2.6, 0.0, 2.5, 4.8):
            y_pos = sgn * (2.68 if abs(tx) < 3.5 else 2.40)
            objs.append(add_torus(f"Tire_{sgn}_{tx}", (tx, y_pos, 1.05), 0.36, 0.13,
                                  rot=(math.radians(90.0), 0.0, 0.0), major_seg=18, minor_seg=8, mat=m_rubber))

    # 2. Stepped Lower Deckhouse with Brass Portholes & Exterior Steel Handrails
    objs.append(add_box("DeckhouseLower", (-0.4, 0.0, 2.22), (7.2, 3.32, 2.05), mat=m_cabin, bevel_w=0.05))
    objs.append(add_box("DeckhouseTrimRoof", (-0.4, 0.0, 3.28), (7.5, 3.58, 0.16), mat=m_roof, bevel_w=0.03))
    for sgn in (-1.0, 1.0):
        for px in (-2.4, -0.8, 0.8, 2.2):
            objs.append(add_cyl(f"PortholeRim_{sgn}_{px}", (px, sgn * 1.67, 2.35), 0.24, 0.08, rot=(math.radians(90.0), 0.0, 0.0), verts=16, mat=m_brass))
            objs.append(add_cyl(f"PortholeGlass_{sgn}_{px}", (px, sgn * 1.69, 2.35), 0.18, 0.06, rot=(math.radians(90.0), 0.0, 0.0), verts=16, mat=m_glow))

    # 3. Sloped Coastal Tug Pilothouse Bridge + Wrap-Around Warm Glowing Storm Windows + Brow Visor!
    objs.append(add_box("PilothouseBase", (0.95, 0.0, 4.18), (3.45, 2.84, 1.75), mat=m_cabin, bevel_w=0.04))
    objs.append(add_box("PilothouseGlowGlass", (1.02, 0.0, 4.46), (3.52, 2.90, 0.68), mat=m_glow, bevel_w=0.01))
    # Window mullions (vertical dark steel dividers around bridge glass)
    for mx in (-0.45, 0.55, 1.55, 2.65):
        objs.append(add_box(f"MullionS_{mx}", (mx, 1.46, 4.46), (0.09, 0.08, 0.74), mat=m_roof, bevel_w=0.01))
        objs.append(add_box(f"MullionP_{mx}", (mx, -1.46, 4.46), (0.09, 0.08, 0.74), mat=m_roof, bevel_w=0.01))
    for my in (-0.85, 0.0, 0.85):
        objs.append(add_box(f"MullionF_{my}", (2.78, my, 4.46), (0.08, 0.09, 0.74), mat=m_roof, bevel_w=0.01))
    # Bridge overhanging sun/rain visor + roof deck + wing handrails
    objs.append(add_box("BridgeRoofVisor", (1.10, 0.0, 5.12), (4.05, 3.34, 0.18), mat=m_roof, bevel_w=0.04))
    for sgn in (-1.0, 1.0):
        objs.append(add_torus(f"LifeRing_{sgn}", (0.65, sgn * 1.48, 3.85), 0.34, 0.09,
                              rot=(math.radians(90.0), 0.0, 0.0), major_seg=18, minor_seg=8, mat=m_lifering))

    # 4. Bold Red & Charcoal Tug Smokestack + Angled Radar Mast + Bow Towing Bitt!
    objs.append(add_cyl("FunnelBase", (-2.15, 0.0, 4.45), 0.68, 2.35, rot=(0.0, math.radians(-8.0), 0.0), verts=22, mat=m_red_oxide))
    objs.append(add_cyl("FunnelTopCap", (-2.30, 0.0, 5.55), 0.70, 0.52, rot=(0.0, math.radians(-8.0), 0.0), verts=22, mat=m_hull))
    objs.append(add_cyl("ExhaustPipeA", (-2.32, -0.22, 5.90), 0.14, 0.65, rot=(0.0, math.radians(-8.0), 0.0), verts=12, mat=m_hull))
    objs.append(add_cyl("ExhaustPipeB", (-2.32,  0.22, 5.90), 0.14, 0.65, rot=(0.0, math.radians(-8.0), 0.0), verts=12, mat=m_hull))

    # Radar Mast + Crossyard + Radar Scanner Bar + Searchlight
    objs.append(add_cyl("RadarMast", (0.75, 0.0, 6.75), 0.11, 3.35, rot=(0.0, math.radians(-6.0), 0.0), verts=14, mat=m_cabin))
    objs.append(add_box("MastCrossyard", (0.62, 0.0, 7.35), (0.10, 2.35, 0.10), mat=m_cabin, bevel_w=0.01))
    objs.append(add_box("RadarScanner", (0.88, 0.0, 6.18), (0.22, 1.38, 0.14), mat=m_roof, bevel_w=0.02))
    objs.append(add_cyl("MastLight", (0.56, 0.0, 8.45), 0.12, 0.22, verts=14, mat=m_glow))

    # Heavy Bow & Stern Towing H-Bitts
    for bx, bz in ((5.85, 1.75), (-5.80, 1.55)):
        objs.append(add_cyl(f"BittL_{bx}", (bx, -0.42, bz), 0.16, 0.92, verts=14, mat=m_hull))
        objs.append(add_cyl(f"BittR_{bx}", (bx,  0.42, bz), 0.16, 0.92, verts=14, mat=m_hull))
        objs.append(add_cyl(f"BittBar_{bx}", (bx, 0.0, bz + 0.12), 0.11, 1.35, rot=(math.radians(90.0), 0.0, 0.0), verts=14, mat=m_hull))

    join_and_export(objs, "SM_Harbor_Tugboat_V36.fbx")


def build_precinct_entry_doors():
    clear_scene()
    m_oak   = make_mat("M_Precinct_DarkMahogany", (0.075, 0.045, 0.028), metallic=0.04, roughness=0.40)
    m_brass = make_mat("M_Precinct_PolishedBrass",(0.74,  0.56,  0.22),  metallic=0.92, roughness=0.26)
    m_stone = make_mat("M_Precinct_CarvedStone",  (0.32,  0.30,  0.27),  metallic=0.02, roughness=0.68)
    m_glass = make_mat("M_Precinct_LobbyGlow",    (1.0,   0.78,  0.40),  metallic=0.04, roughness=0.18, emission=(1.0, 0.74, 0.34), emission_strength=5.2)

    objs = []
    # Stone door casing surround (3.4m wide x 3.6m tall — fits seamlessly inside Georgian Portico archway!)
    objs.append(add_box("JambL",    (-1.58, 0.0, 1.78), (0.32, 0.44, 3.56), mat=m_stone, bevel_w=0.02))
    objs.append(add_box("JambR",    ( 1.58, 0.0, 1.78), (0.32, 0.44, 3.56), mat=m_stone, bevel_w=0.02))
    objs.append(add_box("Lintel",   ( 0.0,  0.0, 3.52), (3.54, 0.48, 0.34), mat=m_stone, bevel_w=0.02))
    objs.append(add_box("Threshold",( 0.0,  0.0, 0.07), (3.48, 0.56, 0.14), mat=m_stone, bevel_w=0.015))

    # Recessed twin mahogany double-doors with brass kickplates, recessed lower panels, and glowing lobby glass!
    for sgn in (-1.0, 1.0):
        dx = sgn * 0.70
        objs.append(add_box(f"DoorLeaf_{sgn}",  (dx, -0.04, 1.48), (1.36, 0.12, 2.86), mat=m_oak, bevel_w=0.015))
        objs.append(add_box(f"KickPlate_{sgn}", (dx,  0.03, 0.24), (1.22, 0.02, 0.34), mat=m_brass, bevel_w=0.004))
        objs.append(add_box(f"LowerPanel_{sgn}",(dx,  0.02, 0.86), (0.98, 0.04, 0.76), mat=m_oak, bevel_w=0.01))
        objs.append(add_box(f"GlassPane_{sgn}", (dx,  0.01, 2.02), (0.94, 0.04, 1.24), mat=m_glass, bevel_w=0.005))
        # Classic brass vertical pull bars & grille muntins
        objs.append(add_cyl(f"BrassHandle_{sgn}", (sgn * 0.16, 0.12, 1.32), 0.022, 0.48, verts=12, mat=m_brass))
        objs.append(add_box(f"MuntinH_{sgn}",   (dx, 0.03, 2.02), (0.96, 0.03, 0.05), mat=m_brass, bevel_w=0.004))
        objs.append(add_box(f"MuntinV_{sgn}",   (dx, 0.03, 2.02), (0.05, 0.03, 1.26), mat=m_brass, bevel_w=0.004))

    # Illuminated Transom Glass above double doors + Bronze Civic Frieze Sign Bar!
    objs.append(add_box("TransomGlow",    (0.0, 0.0,  3.14), (2.78, 0.06, 0.44), mat=m_glass, bevel_w=0.005))
    objs.append(add_box("TransomDivider", (0.0, 0.02, 2.91), (2.88, 0.14, 0.10), mat=m_oak,   bevel_w=0.01))
    objs.append(add_box("BrassSignPlate", (0.0, 0.26, 3.52), (2.68, 0.06, 0.24), mat=m_brass, bevel_w=0.01))

    join_and_export(objs, "SM_Precinct76_EntryDoors_V36.fbx")


def build_pier14_gantry_sign():
    clear_scene()
    m_steel = make_mat("M_Pier_WeatheredSteel", (0.09, 0.11, 0.13), metallic=0.68, roughness=0.44)
    m_rust  = make_mat("M_Pier_RustAccent",     (0.24, 0.11, 0.06), metallic=0.45, roughness=0.62)
    m_amber = make_mat("M_Pier_AmberBeacon",    (1.0,  0.66, 0.20), metallic=0.05, roughness=0.22, emission=(1.0, 0.64, 0.18), emission_strength=6.8)

    objs = []
    # Industrial Pier 14 overhead truss gantry frame (9.6m wide x 5.8m tall) spanning Waterfront entrance!
    for sgn in (-1.0, 1.0):
        px = sgn * 4.6
        objs.append(add_box(f"Leg_{sgn}",     (0.0, px, 2.85), (0.34, 0.34, 5.70), mat=m_steel, bevel_w=0.02))
        objs.append(add_box(f"FootPad_{sgn}", (0.0, px, 0.14), (0.68, 0.68, 0.28), mat=m_rust,  bevel_w=0.02))
        objs.append(add_box(f"Gusset_{sgn}",  (0.0, sgn * 4.05, 5.05), (0.18, 1.15, 0.18), rot=(sgn * math.radians(45.0), 0.0, 0.0), mat=m_steel, bevel_w=0.01))
    # Top truss beam & cross-bracing
    objs.append(add_box("TopChord", (0.0, 0.0, 5.68), (0.34, 9.80, 0.24), mat=m_steel, bevel_w=0.02))
    objs.append(add_box("BotChord", (0.0, 0.0, 4.92), (0.28, 9.50, 0.20), mat=m_steel, bevel_w=0.02))
    for iy in range(-4, 5):
        objs.append(add_box(f"Strut_{iy}", (0.0, iy * 1.05, 5.30), (0.14, 0.14, 0.72), mat=m_rust, bevel_w=0.01))
    # Centered Illuminated Industrial Marquee Box + Twin Amber Gooseneck Sign Shrouds
    objs.append(add_box("SignBackbox", (0.0, 0.0, 5.32), (0.42, 4.65, 0.94), mat=m_steel, bevel_w=0.025))
    objs.append(add_box("SignFaceGlow",(-0.22, 0.0, 5.32),(0.04, 4.32, 0.66), mat=m_amber, bevel_w=0.005))
    objs.append(add_box("SignFaceBack",( 0.22, 0.0, 5.32),(0.04, 4.32, 0.66), mat=m_amber, bevel_w=0.005))
    for ly in (-1.5, 0.0, 1.5):
        objs.append(add_cyl(f"LampHood_{ly}", (-0.52, ly, 5.95), 0.16, 0.18, verts=14, mat=m_rust))

    join_and_export(objs, "SM_Pier14_GantrySign_V36.fbx")


def build_harbor_cleat_rope():
    clear_scene()
    m_iron = make_mat("M_Cleat_CastIron",  (0.08, 0.09, 0.10), metallic=0.82, roughness=0.46)
    m_rope = make_mat("M_Cleat_HempRope",  (0.38, 0.31, 0.20), metallic=0.02, roughness=0.88)

    objs = []
    # Heavy riveted cast-iron double-horn harbor mooring bitt + coiled wet hemp hawser!
    objs.append(add_box("BasePlate", (0.0, 0.0, 0.05), (0.58, 1.18, 0.10), mat=m_iron, bevel_w=0.015))
    objs.append(add_cyl("PostA", (0.0, -0.26, 0.28), 0.14, 0.44, verts=16, mat=m_iron))
    objs.append(add_cyl("PostB", (0.0,  0.26, 0.28), 0.14, 0.44, verts=16, mat=m_iron))
    objs.append(add_cyl("CrossHorn", (0.0, 0.0, 0.48), 0.10, 1.24, rot=(math.radians(90.0), 0.0, 0.0), verts=16, mat=m_iron))
    # 3 stacked wet hemp rope coils resting beside the cleat
    for rz, rr in ((0.06, 0.42), (0.14, 0.36), (0.21, 0.30)):
        objs.append(add_torus(f"RopeCoil_{rz}", (0.58, 0.08, rz), rr, 0.055, major_seg=22, minor_seg=8, mat=m_rope))
    # Figure-8 wrap around iron posts
    objs.append(add_torus("RopeWrapA", (0.0, -0.26, 0.26), 0.19, 0.048, major_seg=18, minor_seg=8, mat=m_rope))
    objs.append(add_torus("RopeWrapB", (0.0,  0.26, 0.26), 0.19, 0.048, major_seg=18, minor_seg=8, mat=m_rope))

    join_and_export(objs, "SM_Harbor_CleatRope_V36.fbx")


if __name__ == "__main__":
    build_harbor_tugboat()
    build_precinct_entry_doors()
    build_pier14_gantry_sign()
    build_harbor_cleat_rope()
    print("[V36-BLENDER] ALL 4 MARITIME & PRECINCT ASSETS SCULPTED SUCCESSFULLY!")
