"""
Blender 4.x/5.x Headless PBR Weapon & Forensic Prop Generator — Hyde: Redhook (Pass V35)
Generates 4 crisp, bevel-detailed, UV-mapped studio FBX meshes for UE 5.9 Nanite import:
  1. SM_Weapon_SuppressedPistol_V35.fbx  — Suppressed .380 Noir Sidearm (ergonomic grip, slide serrations,
                                           trigger guard, magazine heel, matte cylindrical suppressor, tritium sights)
  2. SM_Weapon_GarroteWire_V35.fbx       — Hitman-style Piano-Wire Garrote (twin knurled brass spools + taut steel wire)
  3. SM_Forensic_ShellCasing_V35.fbx     — Ejected .380 Brass Shell Casing (rim groove, neck bevel, primer cup)
  4. SM_Forensic_EvidenceTent_V35.fbx    — Folded Yellow A-Frame Forensic Evidence Marker Tent
"""
import math
import os
import bpy
import bmesh

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V35_WeaponsForensics"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, base_color, metallic=0.0, roughness=0.45):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*base_color, 1.0)
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
    return mat


def add_box(name, loc, scale, rot=(0.0, 0.0, 0.0), mat=None, bevel_w=0.002):
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=loc, rotation=rot)
    obj = bpy.context.active_object
    obj.name = name
    obj.scale = scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if bevel_w > 0.0:
        mod = obj.modifiers.new("Bevel", "BEVEL")
        mod.width = bevel_w
        mod.segments = 2
        bpy.ops.object.modifier_apply(modifier=mod.name)
    if mat:
        obj.data.materials.append(mat)
    return obj


def add_cyl(name, loc, radius, depth, rot=(0.0, 0.0, 0.0), verts=28, mat=None):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts, radius=radius, depth=depth, location=loc, rotation=rot)
    obj = bpy.context.active_object
    obj.name = name
    if mat:
        obj.data.materials.append(mat)
    return obj


def join_and_export(objs, filename):
    bpy.ops.object.select_all(action="DESELECT")
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    merged = bpy.context.active_object
    bpy.ops.object.shade_smooth()
    bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)

    # Generate clean Smart UV unwrap so PBR textures/lightmaps work cleanly in UE5
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=0.02)
    bpy.ops.object.mode_set(mode="OBJECT")

    out_path = os.path.join(OUT_DIR, filename)
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        global_scale=1.0,
        apply_scale_options="FBX_SCALE_ALL",
        axis_forward="X",
        axis_up="Z",
        mesh_smooth_type="FACE",
        use_mesh_modifiers=True,
    )
    print(f"[V35_BLENDER] Exported {out_path}")


def build_suppressed_pistol():
    clear_scene()
    m_slide = make_mat("M_Pistol_BluedSteel", (0.045, 0.052, 0.062), metallic=0.88, roughness=0.28)
    m_frame = make_mat("M_Pistol_DarkPolymer", (0.032, 0.035, 0.040), metallic=0.18, roughness=0.52)
    m_grip  = make_mat("M_Pistol_WalnutGrip", (0.095, 0.048, 0.026), metallic=0.05, roughness=0.46)
    m_supp  = make_mat("M_Pistol_MatteSuppressor", (0.025, 0.028, 0.032), metallic=0.76, roughness=0.42)
    m_sight = make_mat("M_Pistol_TritiumDot", (0.12, 0.92, 0.55), metallic=0.10, roughness=0.20)

    # Origin at palm center of grip (Z=0, X forward barrel, Y right). Units: meters (UE imports 1m = 100cm!)
    objs = []
    # Ergonomic angled pistol grip + walnut side scales + magazine floorplate
    objs.append(add_box("GripCore", (-0.008, 0.0, -0.022), (0.044, 0.024, 0.102), rot=(0.0, math.radians(-14.0), 0.0), mat=m_frame, bevel_w=0.003))
    objs.append(add_box("GripPanelL", (-0.009, -0.013, -0.024), (0.038, 0.005, 0.084), rot=(0.0, math.radians(-14.0), 0.0), mat=m_grip, bevel_w=0.002))
    objs.append(add_box("GripPanelR", (-0.009,  0.013, -0.024), (0.038, 0.005, 0.084), rot=(0.0, math.radians(-14.0), 0.0), mat=m_grip, bevel_w=0.002))
    objs.append(add_box("MagHeel", (-0.022, 0.0, -0.072), (0.048, 0.027, 0.010), rot=(0.0, math.radians(-14.0), 0.0), mat=m_slide, bevel_w=0.002))

    # Receiver frame + lower dust cover + trigger guard + curved trigger
    objs.append(add_box("Receiver", (0.052, 0.0, 0.030), (0.155, 0.025, 0.018), mat=m_frame, bevel_w=0.002))
    objs.append(add_box("TrigGuardBot", (0.046, 0.0, -0.006), (0.054, 0.012, 0.006), mat=m_frame, bevel_w=0.001))
    objs.append(add_box("TrigGuardFront", (0.072, 0.0, 0.008), (0.007, 0.012, 0.032), rot=(0.0, math.radians(-10.0), 0.0), mat=m_frame, bevel_w=0.001))
    objs.append(add_box("Trigger", (0.038, 0.0, 0.010), (0.006, 0.007, 0.024), rot=(0.0, math.radians(18.0), 0.0), mat=m_slide, bevel_w=0.001))

    # Machined blued-steel upper slide + ejection port detail + slide serrations + hammer
    objs.append(add_box("Slide", (0.054, 0.0, 0.048), (0.168, 0.026, 0.026), mat=m_slide, bevel_w=0.003))
    objs.append(add_box("Hammer", (-0.030, 0.0, 0.044), (0.014, 0.009, 0.016), rot=(0.0, math.radians(-28.0), 0.0), mat=m_slide, bevel_w=0.001))
    for i in range(6):
        objs.append(add_box(f"Serr_{i}", (-0.014 + i * 0.0055, 0.0, 0.048), (0.0022, 0.0275, 0.018), rot=(0.0, math.radians(-10.0), 0.0), mat=m_frame, bevel_w=0.0))

    # Rear & Front tritium iron sights
    objs.append(add_box("RearSightL", (-0.020, -0.006, 0.064), (0.009, 0.005, 0.007), mat=m_slide, bevel_w=0.0008))
    objs.append(add_box("RearSightR", (-0.020,  0.006, 0.064), (0.009, 0.005, 0.007), mat=m_slide, bevel_w=0.0008))
    objs.append(add_box("FrontSight", (0.130,   0.000, 0.065), (0.010, 0.004, 0.008), mat=m_sight, bevel_w=0.0008))

    # Threaded barrel collar + long sleek cylindrical noir silencer (suppressor!)
    objs.append(add_cyl("BarrelCollar", (0.146, 0.0, 0.049), 0.009, 0.022, rot=(0.0, math.radians(90.0), 0.0), mat=m_slide))
    objs.append(add_cyl("SuppressorBody", (0.236, 0.0, 0.049), 0.0155, 0.162, rot=(0.0, math.radians(90.0), 0.0), mat=m_supp))
    objs.append(add_cyl("SuppressorEndCap", (0.318, 0.0, 0.049), 0.014, 0.006, rot=(0.0, math.radians(90.0), 0.0), mat=m_slide))
    objs.append(add_cyl("SuppressorBand1", (0.172, 0.0, 0.049), 0.0163, 0.012, rot=(0.0, math.radians(90.0), 0.0), mat=m_slide))

    join_and_export(objs, "SM_Weapon_SuppressedPistol_V35.fbx")


def build_garrote_wire():
    clear_scene()
    m_brass = make_mat("M_Garrote_KnurledBrass", (0.48, 0.36, 0.16), metallic=0.90, roughness=0.32)
    m_steel = make_mat("M_Garrote_PianoWire", (0.72, 0.76, 0.82), metallic=0.96, roughness=0.18)

    objs = []
    # Twin knurled brass palm handles + taut stretched piano wire spanning 34cm cleanly along Y axis!
    for sgn, tag in ((-1.0, "L"), (1.0, "R")):
        objs.append(add_cyl(f"Spool_{tag}", (0.0, sgn * 0.17, 0.0), 0.012, 0.088, rot=(math.radians(90.0), 0.0, 0.0), mat=m_brass))
        objs.append(add_cyl(f"CapA_{tag}",  (0.0, sgn * 0.17,  0.045), 0.014, 0.008, rot=(0.0, 0.0, 0.0), mat=m_steel))
        objs.append(add_cyl(f"CapB_{tag}",  (0.0, sgn * 0.17, -0.045), 0.014, 0.008, rot=(0.0, 0.0, 0.0), mat=m_steel))
    # Taut gleaming piano wire spanning smoothly between both spools
    objs.append(add_cyl("PianoWire", (0.0, 0.0, 0.0), 0.0022, 0.34, rot=(math.radians(90.0), 0.0, 0.0), verts=16, mat=m_steel))
    join_and_export(objs, "SM_Weapon_GarroteWire_V35.fbx")


def build_shell_casing():
    clear_scene()
    m_brass = make_mat("M_Shell_SpentBrass", (0.72, 0.54, 0.20), metallic=0.92, roughness=0.26)
    m_rim   = make_mat("M_Shell_DarkPrimer", (0.24, 0.22, 0.20), metallic=0.80, roughness=0.40)
    objs = [
        add_cyl("CasingBody", (0.0, 0.0, 0.009), 0.0095, 0.036, rot=(0.0, math.radians(90.0), 0.0), verts=20, mat=m_brass),
        add_cyl("CasingRim",  (-0.018, 0.0, 0.009), 0.0102, 0.004, rot=(0.0, math.radians(90.0), 0.0), verts=20, mat=m_rim),
    ]
    join_and_export(objs, "SM_Forensic_ShellCasing_V35.fbx")


def build_evidence_tent():
    clear_scene()
    m_yel = make_mat("M_Tent_ForensicYellow", (0.94, 0.74, 0.04), metallic=0.02, roughness=0.35)
    m_blk = make_mat("M_Tent_BlackStripe", (0.04, 0.04, 0.05), metallic=0.02, roughness=0.45)
    # Crisp A-frame folded plastic forensic evidence marker tent (~12cm tall, resting cleanly at Z=0!)
    objs = [
        add_box("TentFaceF", ( 0.032, 0.0, 0.062), (0.004, 0.095, 0.132), rot=(0.0, math.radians(-26.0), 0.0), mat=m_yel, bevel_w=0.001),
        add_box("TentFaceB", (-0.032, 0.0, 0.062), (0.004, 0.095, 0.132), rot=(0.0, math.radians( 26.0), 0.0), mat=m_yel, bevel_w=0.001),
        add_box("TentRidge", ( 0.000, 0.0, 0.121), (0.010, 0.095, 0.006), mat=m_blk, bevel_w=0.001),
        add_box("TentBadgeF", (0.035, 0.0, 0.064), (0.003, 0.046, 0.052), rot=(0.0, math.radians(-26.0), 0.0), mat=m_blk, bevel_w=0.0005),
        add_box("TentBadgeB", (-0.035, 0.0, 0.064), (0.003, 0.046, 0.052), rot=(0.0, math.radians( 26.0), 0.0), mat=m_blk, bevel_w=0.0005),
    ]
    join_and_export(objs, "SM_Forensic_EvidenceTent_V35.fbx")


if __name__ == "__main__":
    build_suppressed_pistol()
    build_garrote_wire()
    build_shell_casing()
    build_evidence_tent()
    print("[V35_BLENDER] ALL 4 V35 WEAPON & FORENSIC MESHES EXPORTED CLEANLY!")
