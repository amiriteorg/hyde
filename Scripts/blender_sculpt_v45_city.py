"""
Blender 5.3 Headless Sculptor — Hyde: Redhook Pass V45 City Expansion Props
Generates 2 crisp Nanite-ready NYC skyline & rooftop architectural hero assets:
  1. SM_NYC_WaterTower_V45.fbx    — Classic Brooklyn wooden-stave rooftop water tank on cross-braced steel legs + conical roof
  2. SM_NYC_SkylineTower_V45.fbx  — Stepped Art-Deco Lower Manhattan skyscraper silhouette w/ lit window bands + red spire beacon
"""
import math
import os
import bpy
import bmesh

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V45_CityExpansion"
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
    print(f"[V45-SCULPT] Exported {out_path} ({len(joined.data.polygons)} polys)")


def build_nyc_water_tower():
    """Authentic Brooklyn cedar-stave rooftop water tank on steel trestle legs + iron hoops + dark wet slate conical roof (~6.6m tall)."""
    reset_scene()
    m_cedar = make_mat("M_WT_CedarWood",  (0.085, 0.052, 0.030), metallic=0.02, roughness=0.84)
    m_steel = make_mat("M_WT_RustSteel",  (0.045, 0.048, 0.052), metallic=0.82, roughness=0.54)
    m_roof  = make_mat("M_WT_SlateRoof",  (0.022, 0.026, 0.032), metallic=0.22, roughness=0.66)

    objs = []
    # 4 splayed steel support legs + steel cross-bracing + timber platform deck (Z=0..2.8m)
    for lx in (-1.05, 1.05):
        for ly in (-1.05, 1.05):
            objs.append(add_box(f"Leg_{lx}_{ly}", (lx, ly, 1.40), (0.14, 0.14, 2.80), mat=m_steel, bevel=0.01))
    objs.append(add_box("CrossBeamX1", (0.0, -1.05, 1.35), (2.25, 0.08, 0.10), rot=(0.0, 0.65, 0.0), mat=m_steel, bevel=0.005))
    objs.append(add_box("CrossBeamX2", (0.0,  1.05, 1.35), (2.25, 0.08, 0.10), rot=(0.0, -0.65, 0.0), mat=m_steel, bevel=0.005))
    objs.append(add_box("CrossBeamY1", (-1.05, 0.0, 1.35), (0.08, 2.25, 0.10), rot=(0.65, 0.0, 0.0), mat=m_steel, bevel=0.005))
    objs.append(add_box("CrossBeamY2", ( 1.05, 0.0, 1.35), (0.08, 2.25, 0.10), rot=(-0.65, 0.0, 0.0), mat=m_steel, bevel=0.005))
    objs.append(add_box("DeckSupport", (0.0, 0.0, 2.86), (2.75, 2.75, 0.16), mat=m_steel, bevel=0.015))
    # Central insulated riser pipe descending into rooftop
    objs.append(add_cyl("RiserPipe", (0.0, 0.0, 1.40), 0.24, 2.80, segs=14, mat=m_steel))

    # Cedar barrel tank body + 5 tensioned iron hoops + conical roof + finial spire (Z=2.95..6.55m)
    objs.append(add_cyl("CedarBarrel", (0.0, 0.0, 4.25), 1.38, 2.65, segs=24, mat=m_cedar))
    for hz in (3.15, 3.60, 4.10, 4.65, 5.20):
        objs.append(add_cyl(f"IronHoop_{hz}", (0.0, 0.0, hz), 1.41, 0.055, segs=24, mat=m_steel))
    objs.append(add_cyl("ConeRoof", (0.0, 0.0, 6.12), 1.56, 1.18, segs=24, r2=0.06, mat=m_roof))
    objs.append(add_cyl("Finial",   (0.0, 0.0, 6.85), 0.035, 0.42, segs=8, mat=m_steel))

    join_and_export(objs, "SM_NYC_WaterTower_V45.fbx")


def build_manhattan_skyline_tower():
    """Slender Art-Deco Lower Manhattan skyscraper silhouette (~98m tall at scale 1.0) with discrete organically scattered lit office windows (ZERO zebra bars!) + red spire beacon."""
    reset_scene()
    m_stone  = make_mat("M_Sky_DarkGranite", (0.016, 0.022, 0.034), metallic=0.16, roughness=0.56)
    # Night-exposure-calibrated subtle amber & midnight-blue office lights (glow richly without ever clipping white even if FBX ignores Emission Strength!)
    m_warm   = make_mat("M_Sky_WarmWindows", (0.34, 0.20, 0.06), metallic=0.0, roughness=0.28,
                        emission=(0.30, 0.17, 0.05), emission_strength=1.0)
    m_cool   = make_mat("M_Sky_CoolWindows", (0.09, 0.18, 0.32), metallic=0.0, roughness=0.28,
                        emission=(0.08, 0.15, 0.28), emission_strength=1.0)
    m_beacon = make_mat("M_Sky_RedBeacon",   (0.85, 0.05, 0.03), metallic=0.0, roughness=0.15,
                        emission=(0.78, 0.04, 0.02), emission_strength=1.0)

    objs = []
    # Slender 3-tier Art-Deco Lower Manhattan skyscraper silhouette (base 13.5x13.5x46m, mid 9.8x9.8x22m, crown 6.0x6.0x14m + needle spire!)
    objs.append(add_box("Tier1Base",  (0.0, 0.0, 23.0), (13.5, 13.5, 46.0), mat=m_stone, bevel=0.14))
    objs.append(add_box("Tier2Mid",   (0.0, 0.0, 57.0), (9.8,  9.8,  22.0), mat=m_stone, bevel=0.12))
    objs.append(add_box("Tier3Crown", (0.0, 0.0, 75.0), (6.0,  6.0,  14.0), mat=m_stone, bevel=0.10))
    objs.append(add_cyl("SpireMast",  (0.0, 0.0, 91.0), 0.44, 20.0, segs=10, r2=0.09, mat=m_stone))
    objs.append(add_cyl("RedBeacon",  (0.0, 0.0, 101.4), 0.55, 1.05, segs=10, mat=m_beacon))

    # Subtle discrete lit individual office window speckles (~24% lit organically — ZERO solid horizontal bands!)
    def add_discrete_windows(z_list, half_w, cols, tag_prefix):
        for fi, fz in enumerate(z_list):
            for ci in range(cols):
                offset = -half_w + 1.8 + ci * ((2.0 * half_w - 3.6) / max(1, cols - 1))
                for side_idx, (sx, sy, bw, bd) in enumerate([
                    (-half_w - 0.08, offset, 0.18, 1.15),  # West face (facing Brooklyn/Redhook!)
                    ( half_w + 0.08, offset, 0.18, 1.15),  # East face
                    (offset, -half_w - 0.08, 1.15, 0.18),  # South face
                    (offset,  half_w + 0.08, 1.15, 0.18),  # North face
                ]):
                    h = (fi * 31 + ci * 17 + side_idx * 13) % 100
                    if h < 24:
                        mat_w = m_warm if (h % 3 != 0) else m_cool
                        objs.append(add_box(f"{tag_prefix}_{fi}_{ci}_{side_idx}", (sx, sy, fz), (bw, bd, 1.05), mat=mat_w, bevel=0.0))

    add_discrete_windows([8.0, 13.0, 18.0, 23.0, 28.0, 33.0, 38.0, 42.5], 6.75, 4, "W1")
    add_discrete_windows([49.5, 54.5, 59.5, 64.5], 4.90, 3, "W2")
    add_discrete_windows([71.5, 76.5, 79.8], 3.00, 2, "W3")

    join_and_export(objs, "SM_NYC_SkylineTower_V45.fbx")


if __name__ == "__main__":
    build_nyc_water_tower()
    build_manhattan_skyline_tower()
    print("[V45-SCULPT] ALL PASS V45 CITY EXPANSION ASSETS EXPORTED!")
