"""
Blender 5.3 Headless Sculptor — Hyde: Redhook Pass V41 Hero Open-World Props
Generates 3 crisp PBR Nanite-ready FBX hero assets for Pier 14 Harbor Disposal,
Redhook Underground Subway Express, and NYC Nocturnal Street Atmosphere:
  1. SM_Harbor_WeightedBundle_V41.fbx  — Wet weighted canvas body bundle wrapped in hemp rope + iron anchor weight & buoy marker
  2. SM_Subway_SignalBoard_V41.fbx     — Suspended NYC steel LED next-train arrival board + dual tunnel track signal housing
  3. SM_Street_SteamVent_V41.fbx       — Iconic NYC Con-Edison orange/white striped street steam stack + cast-iron manhole ring
"""
import math
import os
import bpy
import bmesh
from mathutils import Vector, Matrix

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V41_SandboxWorld"
os.makedirs(OUT_DIR, exist_ok=True)


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, color, metallic=0.0, roughness=0.5, emission=None, emission_strength=0.0):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*color, 1.0)
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if emission and emission_strength > 0.0:
            bsdf.inputs["Emission Color"].default_value = (*emission, 1.0)
            bsdf.inputs["Emission Strength"].default_value = emission_strength
    return mat


def add_box(name, loc, scale, rot=(0.0, 0.0, 0.0), mat=None, bevel=0.015):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=scale, verts=bm.verts)
    if bevel > 0.0:
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel, segments=2, affect='EDGES', clamp_overlap=True)
    bm.to_mesh(mesh)
    bm.free()
    obj.location = loc
    obj.rotation_euler = rot
    if mat:
        obj.data.materials.append(mat)
    return obj


def add_cyl(name, loc, radius, depth, segs=20, rot=(0.0, 0.0, 0.0), mat=None, r2=None):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_cone(
        bm, cap_ends=True, cap_tris=False, segments=segs,
        radius1=radius, radius2=(r2 if r2 is not None else radius), depth=depth
    )
    bm.to_mesh(mesh)
    bm.free()
    obj.location = loc
    obj.rotation_euler = rot
    if mat:
        obj.data.materials.append(mat)
    return obj


def add_uv_sphere(name, loc, scale=(1.0, 1.0, 1.0), segs=18, rings=12, rot=(0.0, 0.0, 0.0), mat=None):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=1.0)
    bmesh.ops.scale(bm, vec=scale, verts=bm.verts)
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
    bpy.ops.object.join()
    joined = bpy.context.active_object
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    for p in joined.data.polygons:
        p.use_smooth = True
    out_path = os.path.join(OUT_DIR, filename)
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options='FBX_SCALE_ALL',
        axis_forward='Y',
        axis_up='Z',
        mesh_smooth_type='FACE',
        use_mesh_modifiers=True,
    )
    print(f"[V41-SCULPT] Exported {out_path} ({len(joined.data.polygons)} polys)")


def build_harbor_weighted_bundle():
    """Weathered rain-soaked canvas parcel bound in 5 tight hemp rope coils + heavy rusted iron anchor plate."""
    reset_scene()
    m_canvas = make_mat("M_Harbor_WetCanvas", (0.14, 0.13, 0.11), metallic=0.02, roughness=0.42)
    m_rope   = make_mat("M_Harbor_HempRope",  (0.32, 0.24, 0.14), metallic=0.00, roughness=0.78)
    m_iron   = make_mat("M_Harbor_AnchorIron",(0.12, 0.11, 0.10), metallic=0.88, roughness=0.46)
    m_foam   = make_mat("M_Harbor_DriftRing", (0.28, 0.46, 0.52), metallic=0.05, roughness=0.22,
                        emission=(0.14, 0.34, 0.42), emission_strength=0.45)

    objs = []
    # Organic tapered 1.72m wet canvas wrapped bundle resting half-submerged at Z=0
    objs.append(add_uv_sphere("CanvasTorso", (0.0, 0.0, 0.14), scale=(0.86, 0.27, 0.21), segs=24, rings=16, mat=m_canvas))
    objs.append(add_uv_sphere("CanvasUpper", (0.48, 0.01, 0.15), scale=(0.34, 0.24, 0.19), segs=20, rings=12, mat=m_canvas))
    objs.append(add_uv_sphere("CanvasLower", (-0.54, -0.01, 0.12), scale=(0.38, 0.20, 0.16), segs=20, rings=12, mat=m_canvas))

    # 5 taut hemp rope lashings cinching the canvas bundle
    for rx in (-0.52, -0.26, 0.0, 0.26, 0.50):
        rad = 0.21 if abs(rx) < 0.35 else 0.17
        for i in range(18):
            a0 = (i / 18.0) * math.tau
            a1 = ((i + 1) / 18.0) * math.tau
            am = 0.5 * (a0 + a1)
            cy = math.cos(am) * (rad * 1.15)
            cz = 0.14 + math.sin(am) * (rad * 0.92)
            seg_len = 2.0 * rad * math.sin(math.pi / 18.0) * 1.25
            objs.append(add_cyl(f"Rope_{rx}_{i}", (rx, cy, cz), 0.016, seg_len, segs=8,
                                rot=(am, 0.0, 0.0), mat=m_rope))

    # Rusted iron ballast chain + shackle weight strapped to the side
    objs.append(add_box("IronBallastBlock", (0.04, 0.26, 0.08), (0.34, 0.14, 0.12), rot=(0.1, 0.05, 0.12), mat=m_iron, bevel=0.015))
    for ci in range(5):
        objs.append(add_cyl(f"ChainLink_{ci}", (-0.16 + ci * 0.09, 0.25, 0.15), 0.022, 0.06, segs=8,
                            rot=(0.0, math.pi * 0.5, 0.2 * (ci % 2)), mat=m_iron))

    # Subtle glowing water disturbance ripple ring around waterline
    for ri in range(28):
        a0 = (ri / 28.0) * math.tau
        a1 = ((ri + 1) / 28.0) * math.tau
        am = 0.5 * (a0 + a1)
        wx = math.cos(am) * 1.08
        wy = math.sin(am) * 0.58
        objs.append(add_box(f"Ripple_{ri}", (wx, wy, 0.01), (0.18, 0.035, 0.012), rot=(0.0, 0.0, am + math.pi * 0.5), mat=m_foam, bevel=0.002))

    join_and_export(objs, "SM_Harbor_WeightedBundle_V41.fbx")


def build_subway_signal_board():
    """Suspended NYC riveted steel LED Next-Train Arrival Display + twin red/green tunnel block signal."""
    reset_scene()
    m_steel = make_mat("M_Subway_DarkSteel",  (0.08, 0.09, 0.10), metallic=0.82, roughness=0.38)
    m_face  = make_mat("M_Subway_BoardGlass", (0.02, 0.025, 0.03), metallic=0.12, roughness=0.14)
    m_amber = make_mat("M_Subway_LedAmber",   (1.0, 0.62, 0.10), metallic=0.0, roughness=0.18,
                       emission=(1.0, 0.58, 0.08), emission_strength=3.6)
    m_green = make_mat("M_Subway_SigGreen",   (0.10, 0.92, 0.36), metallic=0.0, roughness=0.15,
                       emission=(0.12, 0.96, 0.38), emission_strength=4.2)
    m_red   = make_mat("M_Subway_SigRed",     (0.95, 0.12, 0.08), metallic=0.0, roughness=0.15,
                       emission=(0.98, 0.10, 0.08), emission_strength=1.2)

    objs = []
    # Main double-sided overhead arrival box (2.4m wide x 0.42m tall x 0.24m deep)
    objs.append(add_box("BoardHousing", (0.0, 0.0, 0.0), (2.40, 0.24, 0.42), mat=m_steel, bevel=0.018))
    objs.append(add_box("BoardGlassF",  (0.0, -0.122, 0.0), (2.24, 0.015, 0.32), mat=m_face, bevel=0.004))
    objs.append(add_box("BoardGlassB",  (0.0,  0.122, 0.0), (2.24, 0.015, 0.32), mat=m_face, bevel=0.004))

    # Crisp glowing amber dot-matrix LED readout bars on both faces ("A EXPRESS · 1 MIN")
    for fy in (-0.132, 0.132):
        # Route bullet circle + two lines of illuminated amber arrival bars
        objs.append(add_cyl(f"Bullet_{fy}", (-0.94, fy, 0.01), 0.095, 0.014, segs=18, rot=(math.pi * 0.5, 0.0, 0.0), mat=m_amber))
        for bx, bw in ((-0.42, 0.72), (0.34, 0.52), (0.86, 0.24)):
            objs.append(add_box(f"LedTop_{fy}_{bx}", (bx, fy, 0.065), (bw, 0.012, 0.045), mat=m_amber, bevel=0.002))
        for bx, bw in ((-0.48, 0.58), (0.28, 0.64), (0.88, 0.20)):
            objs.append(add_box(f"LedBot_{fy}_{bx}", (bx, fy, -0.055), (bw, 0.012, 0.036), mat=m_amber, bevel=0.002))

    # Twin ceiling steel hanger rods + flange plates
    for hx in (-0.92, 0.92):
        objs.append(add_cyl(f"HangerRod_{hx}", (hx, 0.0, 0.68), 0.022, 0.96, segs=12, mat=m_steel))
        objs.append(add_box(f"CeilingPlate_{hx}", (hx, 0.0, 1.15), (0.16, 0.16, 0.03), mat=m_steel, bevel=0.005))

    # End-mounted NYC Tunnel Block Signal Hood (Green Proceed / Red Hold lenses!)
    objs.append(add_box("SignalBox", (1.36, 0.0, -0.04), (0.24, 0.26, 0.56), mat=m_steel, bevel=0.016))
    objs.append(add_cyl("LensGreen", (1.36, -0.135, 0.09), 0.072, 0.024, segs=16, rot=(math.pi * 0.5, 0.0, 0.0), mat=m_green))
    objs.append(add_cyl("LensRed",   (1.36, -0.135, -0.13), 0.072, 0.024, segs=16, rot=(math.pi * 0.5, 0.0, 0.0), mat=m_red))
    objs.append(add_cyl("VisorTop",  (1.36, -0.18, 0.12), 0.082, 0.12, segs=16, rot=(math.pi * 0.5, 0.0, 0.0), mat=m_steel))
    objs.append(add_cyl("VisorBot",  (1.36, -0.18, -0.10), 0.082, 0.12, segs=16, rot=(math.pi * 0.5, 0.0, 0.0), mat=m_steel))

    join_and_export(objs, "SM_Subway_SignalBoard_V41.fbx")


def build_nyc_steam_vent():
    """Iconic NYC Con-Edison orange-and-white striped street steam chimney + heavy cast-iron manhole ring."""
    reset_scene()
    m_iron   = make_mat("M_Steam_CastIron",    (0.09, 0.095, 0.10), metallic=0.84, roughness=0.44)
    m_orange = make_mat("M_Steam_ConEdOrange", (0.76, 0.24, 0.05), metallic=0.06, roughness=0.46)
    m_white  = make_mat("M_Steam_ConEdWhite",  (0.74, 0.72, 0.68), metallic=0.04, roughness=0.52)

    objs = []
    # Heavy bolted cast-iron manhole base plate & collar flange
    objs.append(add_cyl("ManholeRing", (0.0, 0.0, 0.03), 0.44, 0.06, segs=24, mat=m_iron))
    objs.append(add_cyl("StackCollar", (0.0, 0.0, 0.14), 0.24, 0.18, segs=20, mat=m_iron))
    # 7 alternating orange/white Con-Ed fiberglass steam chimney bands (total height ~2.35m)
    for bi in range(7):
        z_mid = 0.34 + bi * 0.28
        mat_b = m_orange if (bi % 2 == 0) else m_white
        objs.append(add_cyl(f"Band_{bi}", (0.0, 0.0, z_mid), 0.195, 0.282, segs=22, mat=mat_b))
    # Top flared steel rim + 3 angled guy-brace feet gripping the manhole cover
    objs.append(add_cyl("TopRim", (0.0, 0.0, 2.24), 0.22, 0.08, segs=22, mat=m_iron))
    for si in range(3):
        ang = (si / 3.0) * math.tau + 0.35
        bx = math.cos(ang) * 0.29
        by = math.sin(ang) * 0.29
        objs.append(add_box(f"BraceFoot_{si}", (bx, by, 0.16), (0.05, 0.26, 0.28), rot=(0.0, 0.0, ang + math.pi * 0.5), mat=m_iron, bevel=0.008))

    join_and_export(objs, "SM_Street_SteamVent_V41.fbx")


if __name__ == "__main__":
    build_harbor_weighted_bundle()
    build_subway_signal_board()
    build_nyc_steam_vent()
    print("[V41-SCULPT] ALL 3 PASS V41 HERO ASSETS EXPORTED CLEANLY!")
