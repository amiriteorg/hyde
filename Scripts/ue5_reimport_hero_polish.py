"""
Fast UE 5.9 Polish Reimporter — Hyde: Redhook
---------------------------------------------
1. Reimports ONLY the 3 upgraded seamless anatomical/foliage meshes:
   - /Game/ArtKit/Characters/SKM_Hyde_Killer_Coat (+ Anim_Killer_Idle, Anim_Killer_Walk)
   - /Game/ArtKit/Characters/SM_Hyde_Detective_Crouch
   - /Game/ArtKit/Meshes/SM_AutumnTree
2. Replaces the hex-patterned SidewalkConcrete texture on M_Kit_Limestone and
   M_ArtKit_WetConcrete with smooth weathered architectural stone & poured wet
   sidewalk concrete (ZERO hexagons!), and makes M_Kit_AutumnFoliage two-sided!
3. Also inspects SKM_vehCar_vehicle06 material slot names so we can tint the
   4-door patrol sedans dark-navy (Target A) and police-white (Target B) cleanly!
"""
import os
import unreal

PROJECT_ROOT = "/Users/galahad/.invincible-app/projects/hyde"
CHAR_DIR = os.path.join(PROJECT_ROOT, "ArtSource/RedhookArtKit/Characters")
MESH_DIR = os.path.join(PROJECT_ROOT, "ArtSource/RedhookArtKit/Meshes")

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_POLISH] {msg}")


def reimport_static(src_fp, dest_folder, name):
    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_as_skeletal = False
    opts.import_materials = False
    opts.import_textures = False
    opts.import_animations = False
    opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    sd = opts.static_mesh_import_data
    sd.combine_meshes = True
    sd.auto_generate_collision = True
    sd.generate_lightmap_u_vs = True
    sd.convert_scene = True
    sd.convert_scene_unit = True

    t = unreal.AssetImportTask()
    t.filename = src_fp
    t.destination_path = dest_folder
    t.destination_name = name
    t.replace_existing = True
    t.automated = True
    t.save = True
    t.options = opts
    at.import_asset_tasks([t])
    sm = unreal.load_asset(f"{dest_folder}/{name}")
    # Rebind slots from /Game/ArtKit/Materials/
    if sm:
        slots = sm.get_editor_property("static_materials")
        for idx, sl in enumerate(slots):
            sname = str(sl.material_slot_name).split(".")[0]
            m = unreal.load_asset(f"/Game/ArtKit/Materials/{sname}")
            if m:
                sm.set_material(idx, m)
        eal.save_asset(f"{dest_folder}/{name}")
        b = sm.get_bounding_box()
        log(f"Reimported SM {name}: X=[{b.min.x:.1f},{b.max.x:.1f}] Y=[{b.min.y:.1f},{b.max.y:.1f}] Z=[{b.min.z:.1f},{b.max.z:.1f}]")


def reimport_killer_skm():
    # Delete old skeleton & mesh cleanly so new seamless MetaHuman-based coat imports fresh!
    for ap in (
        "/Game/ArtKit/Characters/Anim_Killer_Idle",
        "/Game/ArtKit/Characters/Anim_Killer_Walk",
        "/Game/ArtKit/Characters/SKM_Hyde_Killer_Coat",
        "/Game/ArtKit/Characters/SKM_Hyde_Killer_Coat_Skeleton",
        "/Game/ArtKit/Characters/SKM_Hyde_Killer_Coat_PhysicsAsset",
    ):
        if eal.does_asset_exist(ap):
            eal.delete_asset(ap)

    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_as_skeletal = True
    opts.import_materials = False
    opts.import_textures = False
    opts.import_animations = False
    opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
    for prop, val in [("update_skeleton_reference_pose", True), ("use_t0_as_ref_pose", True), ("convert_scene", True), ("convert_scene_unit", True)]:
        try:
            opts.skeletal_mesh_import_data.set_editor_property(prop, val)
        except Exception:
            pass

    t = unreal.AssetImportTask()
    t.filename = os.path.join(CHAR_DIR, "SKM_Hyde_Killer_Coat.fbx")
    t.destination_path = "/Game/ArtKit/Characters"
    t.destination_name = "SKM_Hyde_Killer_Coat"
    t.replace_existing = True
    t.automated = True
    t.save = True
    t.options = opts
    at.import_asset_tasks([t])

    skm = unreal.load_asset("/Game/ArtKit/Characters/SKM_Hyde_Killer_Coat")
    skel = skm.get_editor_property("skeleton") if skm else None
    if skm:
        sk_mats = skm.get_editor_property("materials")
        new_mats = []
        for entry in sk_mats:
            sname = str(entry.material_slot_name).split(".")[0]
            m = unreal.load_asset(f"/Game/ArtKit/Materials/{sname}")
            if m:
                entry.material_interface = m
            new_mats.append(entry)
        skm.set_editor_property("materials", new_mats)
        eal.save_asset("/Game/ArtKit/Characters/SKM_Hyde_Killer_Coat")
        log(f"Reimported seamless SKM_Hyde_Killer_Coat with {len(new_mats)} slots")

    if skel:
        for anim_name in ("Anim_Killer_Idle", "Anim_Killer_Walk"):
            ao = unreal.FbxImportUI()
            ao.import_mesh = False
            ao.import_as_skeletal = False
            ao.import_materials = False
            ao.import_textures = False
            ao.import_animations = True
            ao.skeleton = skel
            ao.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
            for prop, val in [("convert_scene", True), ("convert_scene_unit", True), ("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)]:
                try:
                    ao.anim_sequence_import_data.set_editor_property(prop, val)
                except Exception:
                    pass
            atask = unreal.AssetImportTask()
            atask.filename = os.path.join(CHAR_DIR, f"{anim_name}.fbx")
            atask.destination_path = "/Game/ArtKit/Characters"
            atask.destination_name = anim_name
            atask.replace_existing = True
            atask.automated = True
            atask.save = True
            atask.options = ao
            at.import_asset_tasks([atask])
            log(f"Reimported {anim_name}")


def build_smooth_stone_mat(mat_path, col_a, col_b, rough_a, rough_b, noise_scale=0.004):
    """Smooth weathered granite/limestone/wet sidewalk concrete (ZERO hexagonal tiles!)."""
    mat = unreal.load_asset(mat_path)
    if not mat:
        return
    mel.delete_all_material_expressions(mat)
    wp = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -900, 0)
    noise = mel.create_material_expression(mat, unreal.MaterialExpressionNoise, -660, 0)
    noise.set_editor_property("scale", float(noise_scale))
    for k, v in [("quality", 1), ("levels", 4), ("output_min", -0.2), ("output_max", 1.2)]:
        try:
            noise.set_editor_property(k, v)
        except Exception:
            pass
    mel.connect_material_expressions(wp, "", noise, "Position")
    cl = mel.create_material_expression(mat, unreal.MaterialExpressionClamp, -460, 0)
    mel.connect_material_expressions(noise, "", cl, "")

    ca = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -460, -240)
    ca.set_editor_property("constant", unreal.LinearColor(*col_a, 1.0))
    cb = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -460, -120)
    cb.set_editor_property("constant", unreal.LinearColor(*col_b, 1.0))
    bc = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -220, -160)
    mel.connect_material_expressions(ca, "", bc, "A")
    mel.connect_material_expressions(cb, "", bc, "B")
    mel.connect_material_expressions(cl, "", bc, "Alpha")
    mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)

    ra = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -460, 120)
    ra.set_editor_property("r", float(rough_a))
    rb = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -460, 200)
    rb.set_editor_property("r", float(rough_b))
    rl = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -220, 140)
    mel.connect_material_expressions(ra, "", rl, "A")
    mel.connect_material_expressions(rb, "", rl, "B")
    mel.connect_material_expressions(cl, "", rl, "Alpha")
    mel.connect_material_property(rl, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.recompile_material(mat)
    eal.save_asset(mat_path)
    log(f"Upgraded smooth weathered stone/concrete material {mat_path}")


def patch_materials():
    # 1. Weathered architectural limestone (Corliss columns, steps, brownstone plinths — ZERO hexagons!)
    build_smooth_stone_mat("/Game/ArtKit/Materials/M_Kit_Limestone", (0.28, 0.26, 0.23), (0.18, 0.17, 0.15), 0.56, 0.26, 0.0055)
    # 2. Wet poured NYC sidewalk concrete with smooth rain puddles (ZERO hexagons!)
    build_smooth_stone_mat("/Game/ArtKit/Materials/M_ArtKit_WetConcrete", (0.16, 0.17, 0.19), (0.08, 0.09, 0.11), 0.44, 0.06, 0.0028)
    # 3. Make Autumn Foliage two-sided so every russet leaf sprig renders crisply!
    fol = unreal.load_asset("/Game/ArtKit/Materials/M_Kit_AutumnFoliage")
    if fol:
        fol.set_editor_property("two_sided", True)
        mel.recompile_material(fol)
        eal.save_asset("/Game/ArtKit/Materials/M_Kit_AutumnFoliage")
        log("Updated M_Kit_AutumnFoliage -> two_sided=True")
    # 4. Make Sal's Diner ceiling glow slightly softer so booths & red vinyl stay vivid (NOT blown out!)
    dg = unreal.load_asset("/Game/ArtKit/Materials/M_Kit_DinerGlow")
    if dg:
        mel.delete_all_material_expressions(dg)
        bc = mel.create_material_expression(dg, unreal.MaterialExpressionConstant3Vector, -300, -100)
        bc.set_editor_property("constant", unreal.LinearColor(0.55, 0.64, 0.58, 1.0))
        mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)
        em = mel.create_material_expression(dg, unreal.MaterialExpressionConstant3Vector, -300, 60)
        em.set_editor_property("constant", unreal.LinearColor(0.95, 1.25, 1.05, 1.0))
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.recompile_material(dg)
        eal.save_asset("/Game/ArtKit/Materials/M_Kit_DinerGlow")
        log("Softened M_Kit_DinerGlow so Sal's Diner interior booths read crisply")
    # 5. Deepen WetCoat & WetTrench albedo so coats look rich midnight-navy & obsidian leather under streetlamps!
    for mpath, rgb, rmin, rmax in [
        ("/Game/ArtKit/Materials/M_ArtKit_WetCoat_Dark", (0.012, 0.020, 0.036), 0.12, 0.42),
        ("/Game/ArtKit/Materials/M_ArtKit_WetTrench",    (0.012, 0.014, 0.018), 0.10, 0.36),
    ]:
        m = unreal.load_asset(mpath)
        if not m:
            continue
        # Only update base color & roughness slightly — keep rain-droplet normal/roughness intact by tweaking constants or rebuilding cleanly
        m.set_editor_property("used_with_skeletal_mesh", True)
        mel.delete_all_material_expressions(m)
        uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -920, 0)
        uv.set_editor_property("u_tiling", 3.6)
        uv.set_editor_property("v_tiling", 3.6)
        bc = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, -220)
        bc.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
        mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)
        sp = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -300, -100)
        sp.set_editor_property("r", 0.55)
        mel.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)
        tr = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -680, 40)
        tr.texture = unreal.load_asset("/Game/ArtKit/Textures/T_WetCoat_Drops_R")
        tr.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        mel.connect_material_expressions(uv, "", tr, "UVs")
        ra = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -460, 120)
        ra.set_editor_property("r", rmin)
        rb = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -460, 200)
        rb.set_editor_property("r", rmax)
        rl = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -240, 80)
        mel.connect_material_expressions(ra, "", rl, "A")
        mel.connect_material_expressions(rb, "", rl, "B")
        mel.connect_material_expressions(tr, "R", rl, "Alpha")
        mel.connect_material_property(rl, "", unreal.MaterialProperty.MP_ROUGHNESS)
        tn = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -680, 320)
        tn.texture = unreal.load_asset("/Game/ArtKit/Textures/T_WetCoat_Drops_N")
        tn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_expressions(uv, "", tn, "UVs")
        mel.connect_material_property(tn, "", unreal.MaterialProperty.MP_NORMAL)
        mel.recompile_material(m)
        eal.save_asset(mpath)
        log(f"Deepened wet coat material {mpath}")


def inspect_sedan_slots():
    for vname in ("vehicle06_Car", "vehicle07_Car", "vehicle02_Car"):
        sk = unreal.load_asset(f"/Game/CitySampleVehicles/{vname}/Mesh/SKM_vehCar_{vname.split('_')[0]}")
        if sk:
            slots = [f"{i}:{str(e.material_slot_name)}" for i, e in enumerate(sk.get_editor_property("materials"))]
            b = sk.get_bounds().box_extent
            log(f"SEDAN {vname} extent=({b.x*2:.0f},{b.y*2:.0f},{b.z*2:.0f}) slots={slots}")


if __name__ == "__main__":
    reimport_static(os.path.join(CHAR_DIR, "SM_Hyde_Detective_Crouch.fbx"), "/Game/ArtKit/Characters", "SM_Hyde_Detective_Crouch")
    reimport_static(os.path.join(MESH_DIR, "SM_AutumnTree.fbx"), "/Game/ArtKit/Meshes", "SM_AutumnTree")
    reimport_killer_skm()
    patch_materials()
    inspect_sedan_slots()
    log("HERO POLISH REIMPORT COMPLETE!")
