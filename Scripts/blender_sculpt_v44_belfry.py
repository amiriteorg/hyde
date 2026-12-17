"""
Blender 5.3 Headless Sculptor — Hyde: Redhook Pass V44 Hero Architecture
Generates SM_ClockTower_BelfryDeck_V44.fbx:
  Walkable 6.4m x 6.4m Gothic Limestone & Wrought-Iron Belfry Observation Balcony
  atop Corliss College Clock Tower, featuring:
  - Heavy beveled limestone deck slab + corner Gothic buttress stone piers
  - Open wrought-iron Gothic balustrade railings (low enough for crisp 360° city vistas!)
  - Overhead cast-iron belfry bell frame + weathered bronze sanctuary bell
  - Precision brass & matte-black observation recon telescope on a mahogany tripod
"""
import math
import os
import bpy
import bmesh

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V44_ClockTowerBelfry"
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


def add_box(name, loc, scale, rot=(0.0, 0.0, 0.0), mat=None, bevel=0.02):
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


def build_belfry_deck():
    reset_scene()
    m_stone  = make_mat("M_Belfry_Limestone",   (0.28, 0.26, 0.23), metallic=0.04, roughness=0.68)
    m_iron   = make_mat("M_Belfry_WroughtIron", (0.06, 0.065, 0.07), metallic=0.88, roughness=0.38)
    m_bronze = make_mat("M_Belfry_BellBronze",  (0.32, 0.36, 0.28), metallic=0.84, roughness=0.36)
    m_brass  = make_mat("M_Belfry_ScopeBrass",  (0.76, 0.56, 0.22), metallic=0.92, roughness=0.22)
    m_wood   = make_mat("M_Belfry_DarkOak",     (0.10, 0.06, 0.035), metallic=0.04, roughness=0.48)
    m_lantern= make_mat("M_Belfry_WarmLantern", (1.0, 0.72, 0.32), metallic=0.0, roughness=0.18,
                        emission=(1.0, 0.70, 0.28), emission_strength=2.8)

    objs = []
    # 1. Monumental 6.4m x 6.4m Walkable Wet Flagstone & Limestone Observation Floor Slab (top at Z=0.0!)
    objs.append(add_box("DeckFloorMain", (0.0, 0.0, -0.22), (6.4, 6.4, 0.44), mat=m_stone, bevel=0.04))
    objs.append(add_box("DeckCornice",   (0.0, 0.0, -0.52), (6.8, 6.8, 0.24), mat=m_stone, bevel=0.03))
    # Subtle stepped limestone parapet curb around perimeter
    for sx in (-3.06, 3.06):
        objs.append(add_box(f"CurbX_{sx}", (sx, 0.0, 0.14), (0.28, 6.4, 0.28), mat=m_stone, bevel=0.02))
    for sy in (-3.06, 3.06):
        objs.append(add_box(f"CurbY_{sy}", (0.0, sy, 0.14), (6.4, 0.28, 0.28), mat=m_stone, bevel=0.02))

    # 2. Four Carved Gothic Limestone Corner Piers + Crenellated Caps + Hanging Iron Lantern Brackets
    for cx in (-2.92, 2.92):
        for cy in (-2.92, 2.92):
            objs.append(add_box(f"CornerPierBase_{cx}_{cy}", (cx, cy, 0.65), (0.64, 0.64, 1.30), mat=m_stone, bevel=0.03))
            objs.append(add_box(f"CornerPierShaft_{cx}_{cy}", (cx, cy, 2.25), (0.50, 0.50, 3.30), mat=m_stone, bevel=0.025))
            objs.append(add_box(f"CornerPierCap_{cx}_{cy}", (cx, cy, 3.98), (0.68, 0.68, 0.24), mat=m_stone, bevel=0.03))
            # Corner wrought-iron Gothic wall lantern glowing warmly inside the belfry!
            in_x = cx * 0.84
            in_y = cy * 0.84
            objs.append(add_cyl(f"LanternCage_{cx}_{cy}", (in_x, in_y, 2.55), 0.13, 0.28, segs=6, mat=m_lantern))
            objs.append(add_cyl(f"LanternCap_{cx}_{cy}",  (in_x, in_y, 2.74), 0.18, 0.12, segs=6, r2=0.04, mat=m_iron))

    # 3. Open Wrought-Iron Balustrade Railings (Z = 0.28..1.08m — clean waist-height framing for 360° city views!)
    for side in (-3.04, 3.04):
        objs.append(add_box(f"RailTopX_{side}", (side, 0.0, 1.06), (0.08, 5.20, 0.06), mat=m_iron, bevel=0.01))
        objs.append(add_box(f"RailMidX_{side}", (side, 0.0, 0.68), (0.05, 5.20, 0.04), mat=m_iron, bevel=0.008))
        objs.append(add_box(f"RailTopY_{side}", (0.0, side, 1.06), (5.20, 0.08, 0.06), mat=m_iron, bevel=0.01))
        objs.append(add_box(f"RailMidY_{side}", (0.0, side, 0.68), (5.20, 0.05, 0.04), mat=m_iron, bevel=0.008))
        for b in range(-10, 11):
            pos = b * 0.24
            objs.append(add_cyl(f"BalX_{side}_{b}", (side, pos, 0.66), 0.018, 0.78, segs=8, mat=m_iron))
            objs.append(add_cyl(f"BalY_{side}_{b}", (pos, side, 0.66), 0.018, 0.78, segs=8, mat=m_iron))

    # 4. Overhead Timber & Cast-Iron Belfry Truss + Weathered Patinated Bronze Sanctuary Bell (hanging high at Z=3.1..4.2m!)
    objs.append(add_box("BellBeamMain",  (0.0, 0.0, 4.02), (6.1, 0.30, 0.34), mat=m_wood, bevel=0.02))
    objs.append(add_box("BellBeamCross", (0.0, 0.0, 4.02), (0.30, 6.1, 0.34), mat=m_wood, bevel=0.02))
    objs.append(add_cyl("BellYoke",      (0.0, 0.0, 3.74), 0.24, 0.36, segs=16, mat=m_iron))
    objs.append(add_cyl("BellCrown",     (0.0, 0.0, 3.40), 0.38, 0.38, segs=24, r2=0.22, mat=m_bronze))
    objs.append(add_cyl("BellSkirt",     (0.0, 0.0, 3.04), 0.64, 0.42, segs=28, r2=0.38, mat=m_bronze))
    objs.append(add_cyl("BellClapper",   (0.0, 0.0, 2.78), 0.09, 0.28, segs=12, mat=m_iron))

    # 5. Sleek Brass & Matte-Iron Recon Observation Telescope mounted near the North-East parapet overlooking Corliss Ave & Bridge!
    tx, ty = 1.95, 1.55
    objs.append(add_cyl("ScopeHub", (tx, ty, 1.24), 0.09, 0.14, segs=14, mat=m_iron))
    for li in range(3):
        ang = (li / 3.0) * math.tau + 0.4
        lx = tx + math.cos(ang) * 0.28
        ly = ty + math.sin(ang) * 0.28
        objs.append(add_cyl(f"TripodLeg_{li}", (lx, ly, 0.62), 0.026, 1.32, segs=10,
                            rot=(math.sin(ang) * 0.36, -math.cos(ang) * 0.36, 0.0), mat=m_wood))
    # Tilted brass optical tube aimed down-street along -X/+Y toward Corliss Ave & Pier 14!
    objs.append(add_cyl("ScopeTubeMain", (tx - 0.18, ty + 0.08, 1.34), 0.068, 0.92, segs=18,
                        rot=(0.14, 1.42, -0.35), mat=m_brass, r2=0.044))
    objs.append(add_cyl("ScopeHood",     (tx - 0.54, ty + 0.22, 1.28), 0.078, 0.20, segs=18,
                        rot=(0.14, 1.42, -0.35), mat=m_iron))

    # 6. Access Stairwell Hatch Shelter on South-West deck corner (grounds the portal cleanly!)
    objs.append(add_box("HatchFrame", (-2.05, -2.05, 0.42), (1.35, 1.55, 0.84), mat=m_iron, bevel=0.02))
    objs.append(add_box("HatchRoof",  (-2.05, -2.05, 0.90), (1.48, 1.68, 0.14), rot=(0.12, 0.0, 0.0), mat=m_bronze, bevel=0.02))

    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    joined = bpy.context.active_object
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    for p in joined.data.polygons:
        p.use_smooth = True

    out_path = os.path.join(OUT_DIR, "SM_ClockTower_BelfryDeck_V44.fbx")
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
    print(f"[V44-SCULPT] Exported {out_path} ({len(joined.data.polygons)} polys)")


if __name__ == "__main__":
    build_belfry_deck()
