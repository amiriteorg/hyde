"""
Blender 5.3 Headless Sculptor — Hyde: Redhook Pass V48 South Redhook 24HR Bodega
Generates 2 crisp Nanite-ready NYC corner bodega hero props:
  1. SM_Bodega_AwningSign_V48.fbx      — Classic striped NYC corner bodega awning + backlit 24HR DELI lightbox sign
  2. SM_Bodega_ShelvingCounter_V48.fbx — Bodega checkout counter + glowing CRT security monitor + VHS recorder + stocked shelves
"""
import os
import bpy
import bmesh

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V48_Bodega"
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


def add_cyl(name, loc, radius, depth, segs=18, rot=(0.0, 0.0, 0.0), mat=None):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=radius, radius2=radius, depth=depth)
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
    print(f"[V48-SCULPT] Exported {out_path} ({len(joined.data.polygons)} polys)")


def build_bodega_awning_sign():
    """Weathered Brooklyn 24HR Bodega striped fabric awning + backlit amber-crimson deli lightbox sign (~5.4m wide)."""
    reset_scene()
    m_frame   = make_mat("M_Bod_DarkSteel",   (0.04, 0.045, 0.052), metallic=0.84, roughness=0.46)
    m_crimson = make_mat("M_Bod_AwningRed",   (0.28, 0.045, 0.042), metallic=0.02, roughness=0.76)
    m_emerald = make_mat("M_Bod_AwningGreen", (0.032, 0.16, 0.095), metallic=0.02, roughness=0.76)
    m_sign    = make_mat("M_Bod_SignAmber",   (0.46, 0.28, 0.09), metallic=0.0, roughness=0.25,
                         emission=(0.44, 0.26, 0.08), emission_strength=1.0)
    m_neon    = make_mat("M_Bod_OpenCrimson", (0.72, 0.08, 0.06), metallic=0.0, roughness=0.18,
                         emission=(0.70, 0.08, 0.05), emission_strength=1.0)

    objs = []
    # Main illuminated deli fascia lightbox mounted along wall (local +X faces outward onto Hicks St!)
    objs.append(add_box("SignHousing", (0.20, 0.0, 0.56), (0.34, 5.40, 0.86), mat=m_frame, bevel=0.02))
    objs.append(add_box("SignFaceGlow", (0.38, 0.0, 0.56), (0.04, 5.12, 0.66), mat=m_sign, bevel=0.008))
    # Subtle horizontal sign accent bar & crimson "24HR" side badge
    objs.append(add_box("SignAccentTop", (0.40, 0.0, 0.82), (0.04, 5.16, 0.06), mat=m_emerald, bevel=0.005))
    objs.append(add_box("SignAccentBot", (0.40, 0.0, 0.30), (0.04, 5.16, 0.06), mat=m_crimson, bevel=0.005))
    objs.append(add_box("Neon24HRBadge", (0.41, -2.05, 0.56), (0.05, 0.82, 0.44), mat=m_neon, bevel=0.01))

    # Sloped striped classic Brooklyn bodega canopy projecting +1.55m outward over sidewalk
    stripes = 12
    w_tot = 5.20
    sw = w_tot / stripes
    for i in range(stripes):
        sy = -w_tot * 0.5 + (i + 0.5) * sw
        mat_s = m_crimson if (i % 2 == 0) else m_emerald
        objs.append(add_box(f"AwningSlope_{i}", (0.86, sy, -0.18), (1.68, sw * 0.99, 0.06), rot=(0.0, 0.34, 0.0), mat=mat_s, bevel=0.006))
        objs.append(add_box(f"AwningValance_{i}", (1.65, sy, -0.58), (0.05, sw * 0.99, 0.30), mat=mat_s, bevel=0.005))

    # Steel support struts beneath awning
    for ly in (-2.45, 0.0, 2.45):
        objs.append(add_box(f"Strut_{ly}", (0.78, ly, -0.34), (1.48, 0.06, 0.06), mat=m_frame, bevel=0.005))

    join_and_export(objs, "SM_Bodega_AwningSign_V48.fbx")


def build_bodega_counter_vhs():
    """NYC Bodega checkout counter with wood paneling, stainless coffee urns, glowing CRT CCTV monitor & VHS deck (~3.2m wide)."""
    reset_scene()
    m_wood   = make_mat("M_Bod_CounterWood", (0.14, 0.085, 0.050), metallic=0.02, roughness=0.62)
    m_top    = make_mat("M_Bod_SteelTop",    (0.24, 0.26, 0.28), metallic=0.86, roughness=0.34)
    m_dark   = make_mat("M_Bod_ChassisBlk",  (0.038, 0.042, 0.048), metallic=0.45, roughness=0.48)
    m_crt    = make_mat("M_Bod_CRTMonitor",  (0.14, 0.38, 0.48), metallic=0.0, roughness=0.18,
                        emission=(0.14, 0.42, 0.52), emission_strength=1.0)
    m_led    = make_mat("M_Bod_VHSRecRed",   (0.85, 0.08, 0.06), metallic=0.0, roughness=0.15,
                        emission=(0.82, 0.08, 0.05), emission_strength=1.0)
    m_bottle = make_mat("M_Bod_AmberGlass",  (0.28, 0.14, 0.04), metallic=0.10, roughness=0.22)
    m_can    = make_mat("M_Bod_EmeraldCan",  (0.06, 0.24, 0.14), metallic=0.55, roughness=0.36)

    objs = []
    # Main counter cabinet + stainless steel counter top + glass display lip (Z=0..1.04m)
    objs.append(add_box("CounterBase", (0.0, 0.0, 0.48), (0.86, 3.20, 0.96), mat=m_wood, bevel=0.02))
    objs.append(add_box("CounterTop",  (0.02, 0.0, 1.00), (0.96, 3.30, 0.08), mat=m_top, bevel=0.015))
    objs.append(add_box("ToeKick",     (0.06, 0.0, 0.05), (0.78, 3.16, 0.10), mat=m_dark, bevel=0.005))

    # Vintage Cash Register (left-center)
    objs.append(add_box("RegisterBase", (0.0, -0.78, 1.15), (0.44, 0.46, 0.22), mat=m_dark, bevel=0.015))
    objs.append(add_box("RegisterTop",  (-0.06, -0.78, 1.32), (0.28, 0.40, 0.18), rot=(0.0, 0.35, 0.0), mat=m_top, bevel=0.01))

    # Surveillance CRT Security Monitor + VCR / VHS Tape Deck w/ glowing REC LED (right-center!)
    objs.append(add_box("VHSDeckBody",  (-0.04, 0.62, 1.12), (0.42, 0.56, 0.14), mat=m_dark, bevel=0.01))
    objs.append(add_box("VHSTapeSlot",  (0.18, 0.56, 1.13), (0.03, 0.24, 0.04), mat=m_top, bevel=0.004))
    objs.append(add_box("VHSRecLED",    (0.18, 0.80, 1.13), (0.03, 0.05, 0.03), mat=m_led, bevel=0.003))
    objs.append(add_box("CRTChassis",   (-0.08, 0.62, 1.40), (0.42, 0.46, 0.40), mat=m_dark, bevel=0.02))
    objs.append(add_box("CRTScreen",    (0.14, 0.62, 1.40), (0.03, 0.36, 0.30), mat=m_crt, bevel=0.006))

    # Twin Stainless Bodega Coffee Urns (far left!)
    for cy in (-1.38, -1.14):
        objs.append(add_cyl(f"CoffeeUrn_{cy}", (-0.06, cy, 1.28), 0.10, 0.46, segs=16, mat=m_top))
        objs.append(add_cyl(f"CoffeeLid_{cy}", (-0.06, cy, 1.53), 0.11, 0.04, segs=16, mat=m_dark))

    # Countertop display jars & canned goods along right end
    for idx, dy in enumerate((1.12, 1.26, 1.40)):
        objs.append(add_cyl(f"Jar_{idx}", (0.14, dy, 1.16), 0.055, 0.22, segs=12, mat=(m_bottle if idx % 2 == 0 else m_can)))

    join_and_export(objs, "SM_Bodega_ShelvingCounter_V48.fbx")


if __name__ == "__main__":
    build_bodega_awning_sign()
    build_bodega_counter_vhs()
    print("[V48-SCULPT] ALL PASS V48 BODEGA HERO ASSETS EXPORTED!")
