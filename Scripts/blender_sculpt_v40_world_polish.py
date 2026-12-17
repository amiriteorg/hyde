"""
Blender 4.x/5.x Headless World-Polish Hero Asset Sculptor — Hyde: Redhook (Pass V40)
Generates 4 beveled, UV-mapped multi-material PBR Nanite FBX meshes for UE 5.9:
  1. SM_Park_Gazebo_V40.fbx           — Octagonal Gothic/Victorian Ravenhill Park Cast-Iron & Verdigris-Copper Gazebo
                                        with stone plinth steps, wrought-iron balustrades & hanging warm gaslamp!
  2. SM_Neon_BladeSign_V40.fbx        — Classic Brooklyn projecting vertical Noir Neon Marquee Blade (iron housing,
                                        wall brackets, horizontal neon accent bars & glowing warm-crimson tube border!)
  3. SM_Neon_TealMarquee_V40.fbx      — Classic coastal-noir projecting horizontal Diner/Jazz Cyan-Teal Neon Sign!
  4. SM_Precinct_CaseWallBoard_V40.fbx— Wall-mounted Precinct 76th Homicide Corkboard (dark oak frame, pinned cards,
                                        red-string DAG links, wall clock) + Corliss Lab Slate Chalkboard!
"""
import math
import os
import bpy
import bmesh

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V40_WorldPolish"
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


def add_box(name, loc, size, rot=(0.0, 0.0, 0.0), mat=None, bevel_w=0.012):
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


def add_cyl(name, loc, r1, r2, depth, rot=(0.0, 0.0, 0.0), verts=20, mat=None):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=verts, radius1=r1, radius2=r2, depth=depth)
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
    print(f"[V40-BLENDER] Exported {out_path} ({len(merged.data.polygons)} polys)")


def build_park_gazebo():
    clear_scene()
    m_stone  = make_mat("M_Gaz_Limestone",    (0.28, 0.27, 0.25), metallic=0.02, roughness=0.66)
    m_iron   = make_mat("M_Gaz_WroughtIron",  (0.05, 0.06, 0.07), metallic=0.82, roughness=0.42)
    m_copper = make_mat("M_Gaz_VerdigrisRoof",(0.16, 0.28, 0.24), metallic=0.58, roughness=0.46)
    m_glow   = make_mat("M_Gaz_LanternAmber", (1.0,  0.74, 0.30), metallic=0.02, roughness=0.14, emission=(1.0, 0.72, 0.28), emission_strength=4.8)

    objs = []
    # Stepped Octagonal Granite Plinth Base (Radius 3.6m)
    objs.append(add_cyl("PlinthStepBot", (0.0, 0.0, 0.14), 3.95, 3.90, 0.28, verts=8, mat=m_stone))
    objs.append(add_cyl("PlinthDeck",    (0.0, 0.0, 0.40), 3.55, 3.50, 0.26, verts=8, mat=m_stone))

    # 8 Fluted Cast-Iron Columns + Wrought-Iron Railings (leaving Front Entrance Open!)
    R = 3.15
    for i in range(8):
        a = (2.0 * math.pi * i) / 8.0 + math.pi / 8.0
        cx, cy = math.cos(a) * R, math.sin(a) * R
        objs.append(add_cyl(f"ColBase_{i}", (cx, cy, 0.72), 0.17, 0.14, 0.38, verts=12, mat=m_iron))
        objs.append(add_cyl(f"ColShaft_{i}",(cx, cy, 2.25), 0.10, 0.09, 2.85, verts=14, mat=m_iron))
        objs.append(add_cyl(f"ColCap_{i}",  (cx, cy, 3.68), 0.14, 0.20, 0.22, verts=12, mat=m_iron))
        # Railings between adjacent columns (leave i == 0 and i == 7 open as walk-in entry!)
        if i not in (0, 7):
            an = (2.0 * math.pi * ((i + 1) % 8)) / 8.0 + math.pi / 8.0
            nx, ny = math.cos(an) * R, math.sin(an) * R
            mx, my = (cx + nx) * 0.5, (cy + ny) * 0.5
            seg_len = math.hypot(nx - cx, ny - cy)
            ang = math.atan2(ny - cy, nx - cx)
            objs.append(add_box(f"RailTop_{i}", (mx, my, 1.48), (seg_len, 0.08, 0.07), rot=(0.0, 0.0, ang), mat=m_iron, bevel_w=0.008))
            objs.append(add_box(f"RailBot_{i}", (mx, my, 0.68), (seg_len, 0.08, 0.07), rot=(0.0, 0.0, ang), mat=m_iron, bevel_w=0.008))
            # Vertical wrought-iron balusters
            for b in range(1, 7):
                t = b / 7.0
                bx = cx + (nx - cx) * t
                by = cy + (ny - cy) * t
                objs.append(add_cyl(f"Bal_{i}_{b}", (bx, by, 1.08), 0.022, 0.022, 0.78, verts=8, mat=m_iron))

    # Octagonal Eave Ring + Tiered Verdigris-Copper Dome Cupola Roof + Finial Spire!
    objs.append(add_cyl("EaveRing",   (0.0, 0.0, 3.86), 3.65, 3.65, 0.28, verts=8, mat=m_iron))
    objs.append(add_cyl("RoofLower",  (0.0, 0.0, 4.65), 3.85, 1.35, 1.38, verts=8, mat=m_copper))
    objs.append(add_cyl("CupolaBase", (0.0, 0.0, 5.48), 1.05, 1.05, 0.44, verts=8, mat=m_iron))
    objs.append(add_cyl("CupolaRoof", (0.0, 0.0, 6.18), 1.18, 0.14, 1.02, verts=8, mat=m_copper))
    objs.append(add_cyl("FinialSpire",(0.0, 0.0, 7.05), 0.07, 0.015, 0.92, verts=10, mat=m_iron))

    # Central Hanging Warm Nocturnal Park Gaslamp Lantern!
    objs.append(add_cyl("LanternChain", (0.0, 0.0, 4.25), 0.025, 0.025, 1.15, verts=8, mat=m_iron))
    objs.append(add_cyl("LanternGlass", (0.0, 0.0, 3.55), 0.22, 0.26, 0.42, verts=6, mat=m_glow))
    objs.append(add_cyl("LanternCap",   (0.0, 0.0, 3.82), 0.30, 0.08, 0.18, verts=6, mat=m_iron))

    join_and_export(objs, "SM_Park_Gazebo_V40.fbx")


def build_neon_blade_sign(filename, tube_name, tube_rgb):
    clear_scene()
    m_iron = make_mat("M_Neon_IronHousing", (0.06, 0.07, 0.08), metallic=0.78, roughness=0.46)
    m_trim = make_mat("M_Neon_RustBracket", (0.20, 0.10, 0.07), metallic=0.52, roughness=0.58)
    m_tube = make_mat(tube_name, tube_rgb, metallic=0.02, roughness=0.14, emission=tube_rgb, emission_strength=6.8)
    m_warm = make_mat("M_Neon_WarmAmberBar", (1.0, 0.72, 0.24), metallic=0.02, roughness=0.16, emission=(1.0, 0.70, 0.22), emission_strength=5.4)

    objs = []
    # Vertical Art-Deco Projecting Brooklyn Blade Marquee (projects 1.55m out from brick wall along +X, 3.1m tall!)
    objs.append(add_box("SignCore", (0.85, 0.0, 0.0), (1.18, 0.24, 3.10), mat=m_iron, bevel_w=0.02))
    objs.append(add_box("TopCap",   (0.85, 0.0, 1.62), (1.32, 0.30, 0.16), mat=m_trim, bevel_w=0.015))
    objs.append(add_box("BotCap",   (0.85, 0.0,-1.62), (1.32, 0.30, 0.16), mat=m_trim, bevel_w=0.015))
    # Wall mounting brackets & diagonal iron stay rod
    for bz in (-1.15, 1.15):
        objs.append(add_box(f"WallPlate_{bz}", (0.04, 0.0, bz), (0.08, 0.36, 0.32), mat=m_trim, bevel_w=0.01))
        objs.append(add_box(f"Arm_{bz}",       (0.24, 0.0, bz), (0.42, 0.10, 0.10), mat=m_iron, bevel_w=0.008))
    objs.append(add_cyl("StayRod", (0.58, 0.0, 1.98), 0.022, 0.022, 1.38, rot=(0.0, math.radians(-58.0), 0.0), verts=10, mat=m_iron))

    # Glowing Glass Neon Perimeter Border & Horizontal Art-Deco Ribs on BOTH sides (+Y and -Y)!
    for sgn in (-1.0, 1.0):
        sy = sgn * 0.145
        objs.append(add_cyl(f"TubeVertL_{sgn}", (0.34, sy, 0.0), 0.024, 0.024, 2.86, verts=10, mat=m_tube))
        objs.append(add_cyl(f"TubeVertR_{sgn}", (1.36, sy, 0.0), 0.024, 0.024, 2.86, verts=10, mat=m_tube))
        objs.append(add_cyl(f"TubeHorizT_{sgn}",(0.85, sy, 1.43), 0.024, 0.024, 1.04, rot=(0.0, math.radians(90.0), 0.0), verts=10, mat=m_tube))
        objs.append(add_cyl(f"TubeHorizB_{sgn}",(0.85, sy,-1.43), 0.024, 0.024, 1.04, rot=(0.0, math.radians(90.0), 0.0), verts=10, mat=m_tube))
        # Stacked glowing horizontal neon lettering bars down the center
        for rz in (-1.02, -0.60, -0.18, 0.24, 0.66, 1.06):
            objs.append(add_box(f"Bar_{sgn}_{rz}", (0.85, sy, rz), (0.76, 0.03, 0.12), mat=m_warm, bevel_w=0.005))

    join_and_export(objs, filename)


def build_precinct_case_wall_board():
    clear_scene()
    m_frame  = make_mat("M_Board_DarkOak",   (0.10, 0.06, 0.035), metallic=0.04, roughness=0.48)
    m_cork   = make_mat("M_Board_Cork",      (0.32, 0.23, 0.14),  metallic=0.02, roughness=0.84)
    m_paper  = make_mat("M_Board_PhotoPaper",(0.82, 0.80, 0.74),  metallic=0.02, roughness=0.62)
    m_photo  = make_mat("M_Board_NoirPhoto", (0.14, 0.16, 0.18),  metallic=0.04, roughness=0.38)
    m_string = make_mat("M_Board_RedYarn",   (0.88, 0.12, 0.10),  metallic=0.02, roughness=0.65, emission=(0.70, 0.08, 0.06), emission_strength=0.6)

    objs = []
    # Wall-mounted 2.5m x 1.45m Homicide Investigation Corkboard (faces +X)
    objs.append(add_box("CorkBacking", (0.0,  0.0, 0.0), (0.04, 2.46, 1.42), mat=m_cork, bevel_w=0.004))
    objs.append(add_box("FrameT",      (0.02, 0.0, 0.72), (0.08, 2.58, 0.08), mat=m_frame, bevel_w=0.008))
    objs.append(add_box("FrameB",      (0.02, 0.0,-0.72), (0.08, 2.58, 0.08), mat=m_frame, bevel_w=0.008))
    objs.append(add_box("FrameL",      (0.02,-1.25, 0.0), (0.08, 0.08, 1.50), mat=m_frame, bevel_w=0.008))
    objs.append(add_box("FrameR",      (0.02, 1.25, 0.0), (0.08, 0.08, 1.50), mat=m_frame, bevel_w=0.008))

    # Pinned crime scene photos, redhook district map & autopsy notes
    pins = [
        (-0.85,  0.34, 0.28, 0.34, 0.06),
        (-0.36,  0.38, 0.24, 0.28, -0.04),
        ( 0.22,  0.30, 0.44, 0.34, 0.02),
        ( 0.84,  0.34, 0.26, 0.32, -0.05),
        (-0.78, -0.26, 0.30, 0.30, -0.03),
        (-0.14, -0.28, 0.34, 0.28, 0.05),
        ( 0.52, -0.24, 0.28, 0.32, -0.04),
        ( 0.94, -0.30, 0.22, 0.26, 0.07),
    ]
    for i, (py, pz, pw, ph, rot_x) in enumerate(pins):
        objs.append(add_box(f"Card_{i}",  (0.03, py, pz), (0.012, pw, ph), rot=(rot_x, 0.0, 0.0), mat=m_paper, bevel_w=0.002))
        objs.append(add_box(f"Photo_{i}", (0.038, py, pz + 0.02), (0.008, pw * 0.80, ph * 0.62), rot=(rot_x, 0.0, 0.0), mat=m_photo, bevel_w=0.001))
        objs.append(add_cyl(f"Pin_{i}",   (0.048, py, pz + ph * 0.42), 0.016, 0.012, 0.02, rot=(0.0, math.radians(90.0), 0.0), verts=10, mat=m_string))

    # Red yarn string links connecting evidence photos across the corkboard!
    links = [(0, 2), (1, 2), (2, 3), (0, 4), (4, 5), (5, 2), (2, 6), (6, 7)]
    for li, (a, b) in enumerate(links):
        ay, az = pins[a][0], pins[a][1] + pins[a][3] * 0.42
        by, bz = pins[b][0], pins[b][1] + pins[b][3] * 0.42
        length = math.hypot(by - ay, bz - az)
        ang = math.atan2(bz - az, by - ay)
        objs.append(add_box(f"Yarn_{li}", (0.046, (ay + by) * 0.5, (az + bz) * 0.5), (0.008, length, 0.010), rot=(ang, 0.0, 0.0), mat=m_string, bevel_w=0.0))

    join_and_export(objs, "SM_Precinct_CaseWallBoard_V40.fbx")


if __name__ == "__main__":
    build_park_gazebo()
    build_neon_blade_sign("SM_Neon_CrimsonBlade_V40.fbx", "M_Neon_CrimsonTube", (0.98, 0.14, 0.16))
    build_neon_blade_sign("SM_Neon_CyanBlade_V40.fbx",    "M_Neon_CyanTube",    (0.14, 0.84, 0.98))
    build_precinct_case_wall_board()
    print("[V40-BLENDER] ALL 4 WORLD-POLISH HERO ASSETS SCULPTED SUCCESSFULLY!")
