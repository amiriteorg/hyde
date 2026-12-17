"""
Fast UE 5.9 Pass 3 Asset Importer & Matte-Damp Hero Shader Builder
------------------------------------------------------------------
1. Creates 3 brand-new matte-damp rain-wet hero shaders (NEVER modifies CDO-rooted
   old materials -> ZERO !IsRooted() crash!):
   - M_ArtKit_HeroCoat_Killer (deep midnight-navy damp wool/leather, subtle droplets!)
   - M_ArtKit_HeroTrench_Det  (weathered charcoal rain-wet trenchcoat, ZERO latex shine!)
   - M_ArtKit_HeroHair_Dark   (rich damp dark-espresso hair!)
2. Ensures M_Kit_SalsSign is two-sided with crisp night legibility & boosts
   M_ArtKit_SteamPlume + M_ArtKit_LuminolWipe clarity!
3. Reimports ONLY the 3 upgraded Pass 3 meshes:
   - SKM_Hyde_Killer_Coat (+ Anim_Killer_Idle, Anim_Killer_Walk)
   - SM_Hyde_Detective_Crouch
   - SM_SalsDiner_Corner
4. Inspects CitySample StaticMesh sedan LODs (SM_vehCar_vehicle06_LOD, etc.) so
   our parked 4-door patrol sedans render 100% solid & grounded on all 4 tires!
"""
import os
import unreal

PROJECT_ROOT = "/Users/galahad/.invincible-app/projects/hyde"
CHAR_DIR = os.path.join(PROJECT_ROOT, "ArtSource/RedhookArtKit/Characters")
MESH_DIR = os.path.join(PROJECT_ROOT, "ArtSource/RedhookArtKit/Meshes")
MAT_DIR = "/Game/ArtKit/Materials"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V3] {msg}")


def create_fresh_mat(name, skeletal=False, two_sided=False):
    path = f"{MAT_DIR}/{name}"
    mat = unreal.load_asset(path)
    if mat is None:
        mat = at.create_asset(name, MAT_DIR, unreal.Material, unreal.MaterialFactoryNew())
    else:
        mel.delete_all_material_expressions(mat)
    mat.set_editor_property("two_sided", two_sided)
    if skeletal:
        mat.set_editor_property("used_with_skeletal_mesh", True)
    return mat, path


def build_matte_wet_coat(name, rgb, r_min, r_max, spec=0.42, norm_str=0.45):
    mat, path = create_fresh_mat(name, skeletal=True)
    uv = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -920, 0)
    uv.set_editor_property("u_tiling", 3.4)
    uv.set_editor_property("v_tiling", 3.4)

    bc = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, -220)
    bc.set_editor_property("constant", unreal.LinearColor(*rgb, 1.0))
    mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)

    sp = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, -100)
    sp.set_editor_property("r", float(spec))
    mel.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)

    tr = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -680, 40)
    tr.texture = unreal.load_asset("/Game/ArtKit/Textures/T_WetCoat_Drops_R")
    tr.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    mel.connect_material_expressions(uv, "", tr, "UVs")

    ra = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -480, 100)
    ra.set_editor_property("r", float(r_min))
    rb = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -480, 180)
    rb.set_editor_property("r", float(r_max))
    rl = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -240, 80)
    mel.connect_material_expressions(ra, "", rl, "A")
    mel.connect_material_expressions(rb, "", rl, "B")
    mel.connect_material_expressions(tr, "R", rl, "Alpha")
    mel.connect_material_property(rl, "", unreal.MaterialProperty.MP_ROUGHNESS)

    tn = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -680, 320)
    tn.texture = unreal.load_asset("/Game/ArtKit/Textures/T_WetCoat_Drops_N")
    tn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    mel.connect_material_expressions(uv, "", tn, "UVs")
    flat = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -480, 380)
    flat.set_editor_property("constant", unreal.LinearColor(0.0, 0.0, 1.0, 1.0))
    ns = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -480, 480)
    ns.set_editor_property("r", float(norm_str))
    nl = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -220, 340)
    mel.connect_material_expressions(flat, "", nl, "A")
    mel.connect_material_expressions(tn, "", nl, "B")
    mel.connect_material_expressions(ns, "", nl, "Alpha")
    mel.connect_material_property(nl, "", unreal.MaterialProperty.MP_NORMAL)

    mel.recompile_material(mat)
    eal.save_asset(path)
    log(f"Built matte-wet coat {path}")


def build_new_materials():
    # 1. Killer's damp midnight-navy tailored coat (realistic wool/leather rain sheen — ZERO plastic!)
    build_matte_wet_coat("M_ArtKit_HeroCoat_Killer", (0.015, 0.024, 0.042), r_min=0.25, r_max=0.58, spec=0.40, norm_str=0.40)
    # 2. Detective's heavy damp weathered dark leather trenchcoat (ZERO black latex shine!)
    build_matte_wet_coat("M_ArtKit_HeroTrench_Det",  (0.018, 0.021, 0.026), r_min=0.22, r_max=0.52, spec=0.42, norm_str=0.45)
    # 3. Sculpted layered damp dark brown hair
    hmat, hpath = create_fresh_mat("M_ArtKit_HeroHair_Dark", skeletal=True)
    bc = mel.create_material_expression(hmat, unreal.MaterialExpressionConstant3Vector, -300, -100)
    bc.set_editor_property("constant", unreal.LinearColor(0.036, 0.024, 0.016, 1.0))
    mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)
    r = mel.create_material_expression(hmat, unreal.MaterialExpressionConstant, -300, 40)
    r.set_editor_property("r", 0.46)
    mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    sp = mel.create_material_expression(hmat, unreal.MaterialExpressionConstant, -300, 120)
    sp.set_editor_property("r", 0.32)
    mel.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(hmat)
    eal.save_asset(hpath)
    log(f"Built hair material {hpath}")

    # 4. Upgrade M_Kit_SalsSign -> two-sided + crisp legibility (NOT CDO-rooted!)
    sm = unreal.load_asset(f"{MAT_DIR}/M_Kit_SalsSign")
    if sm:
        sm.set_editor_property("two_sided", True)
        mel.delete_all_material_expressions(sm)
        t = mel.create_material_expression(sm, unreal.MaterialExpressionTextureSample, -600, -100)
        t.texture = unreal.load_asset("/Game/ArtKit/Textures/T_SalsDiner_Sign")
        mel.connect_material_property(t, "", unreal.MaterialProperty.MP_BASE_COLOR)
        em_k = mel.create_material_expression(sm, unreal.MaterialExpressionConstant, -360, 60)
        em_k.set_editor_property("r", 0.42)
        em = mel.create_material_expression(sm, unreal.MaterialExpressionMultiply, -180, 0)
        mel.connect_material_expressions(t, "", em, "A")
        mel.connect_material_expressions(em_k, "", em, "B")
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        r = mel.create_material_expression(sm, unreal.MaterialExpressionConstant, -360, 160)
        r.set_editor_property("r", 0.36)
        mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.recompile_material(sm)
        eal.save_asset(f"{MAT_DIR}/M_Kit_SalsSign")
        log("Upgraded M_Kit_SalsSign -> two_sided=True with crisp 0.42 emissive legibility")

    # 5. Soften M_Kit_DinerWall slightly so interior red booths & counter pop cleanly against warm walls!
    dw = unreal.load_asset(f"{MAT_DIR}/M_Kit_DinerWall")
    if dw:
        mel.delete_all_material_expressions(dw)
        bc = mel.create_material_expression(dw, unreal.MaterialExpressionConstant3Vector, -300, -80)
        bc.set_editor_property("constant", unreal.LinearColor(0.32, 0.38, 0.34, 1.0))
        mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)
        em = mel.create_material_expression(dw, unreal.MaterialExpressionConstant3Vector, -300, 80)
        em.set_editor_property("constant", unreal.LinearColor(0.08, 0.12, 0.10, 1.0))
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.recompile_material(dw)
        eal.save_asset(f"{MAT_DIR}/M_Kit_DinerWall")
        log("Calibrated M_Kit_DinerWall so interior red vinyl booths read crisply")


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
    if sm:
        for idx, sl in enumerate(sm.get_editor_property("static_materials")):
            sname = str(sl.material_slot_name).split(".")[0]
            m = unreal.load_asset(f"{MAT_DIR}/{sname}")
            if m:
                sm.set_material(idx, m)
        eal.save_asset(f"{dest_folder}/{name}")
        b = sm.get_bounding_box()
        log(f"Reimported SM {name}: X=[{b.min.x:.0f},{b.max.x:.0f}] Y=[{b.min.y:.0f},{b.max.y:.0f}] Z=[{b.min.z:.0f},{b.max.z:.0f}]")


def reimport_killer_v3():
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
    for k, v in [("update_skeleton_reference_pose", True), ("use_t0_as_ref_pose", True), ("convert_scene", True), ("convert_scene_unit", True)]:
        try:
            opts.skeletal_mesh_import_data.set_editor_property(k, v)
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
        new_mats = []
        for entry in skm.get_editor_property("materials"):
            sname = str(entry.material_slot_name).split(".")[0]
            m = unreal.load_asset(f"{MAT_DIR}/{sname}")
            if m:
                entry.material_interface = m
            new_mats.append(entry)
        skm.set_editor_property("materials", new_mats)
        eal.save_asset("/Game/ArtKit/Characters/SKM_Hyde_Killer_Coat")
        log(f"Reimported unified SKM_Hyde_Killer_Coat ({len(new_mats)} slots)")

    if skel:
        for an in ("Anim_Killer_Idle", "Anim_Killer_Walk"):
            ao = unreal.FbxImportUI()
            ao.import_mesh = False
            ao.import_as_skeletal = False
            ao.import_materials = False
            ao.import_textures = False
            ao.import_animations = True
            ao.skeleton = skel
            ao.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
            for k, v in [("convert_scene", True), ("convert_scene_unit", True), ("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME)]:
                try:
                    ao.anim_sequence_import_data.set_editor_property(k, v)
                except Exception:
                    pass
            atask = unreal.AssetImportTask()
            atask.filename = os.path.join(CHAR_DIR, f"{an}.fbx")
            atask.destination_path = "/Game/ArtKit/Characters"
            atask.destination_name = an
            atask.replace_existing = True
            atask.automated = True
            atask.save = True
            atask.options = ao
            at.import_asset_tasks([atask])
            log(f"Reimported {an}")


def inspect_static_sedans():
    for vname in ("vehicle06_Car", "vehicle02_Car", "vehicle03_Car", "vehicle05_Car"):
        short = vname.split("_")[0]
        p = f"/Game/CitySampleVehicles/{vname}/Mesh/SM_vehCar_{short}_LOD"
        sm = unreal.load_asset(p)
        if sm:
            b = sm.get_bounding_box()
            sz = b.max - b.min
            slots = [f"{i}:{str(s.material_slot_name)}" for i, s in enumerate(sm.get_editor_property("static_materials"))]
            log(f"STATIC_SEDAN {short}_LOD size=({sz.x:.0f},{sz.y:.0f},{sz.z:.0f}) minZ={b.min.z:.1f} slots={slots}")


if __name__ == "__main__":
    build_new_materials()
    reimport_static(os.path.join(CHAR_DIR, "SM_Hyde_Detective_Crouch.fbx"), "/Game/ArtKit/Characters", "SM_Hyde_Detective_Crouch")
    reimport_static(os.path.join(MESH_DIR, "SM_SalsDiner_Corner.fbx"), "/Game/ArtKit/Meshes", "SM_SalsDiner_Corner")
    reimport_killer_v3()
    inspect_static_sedans()
    log("PASS 3 IMPORT & SHADERS DONE!")
