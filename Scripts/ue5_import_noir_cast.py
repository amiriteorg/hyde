"""
Imports ArtSource/Characters/SKM_Hyde_NoirOutfit.fbx directly onto UE 5.9's
MetaHuman metahuman_base_skel skeleton (/Game/Characters/Noir/SKM_Hyde_NoirOutfit)
and compiles grounded coastal-noir wool/trench/uniform PBR materials!
"""
import unreal

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary

SRC_FBX = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/Characters/SKM_Hyde_NoirOutfit.fbx"
DEST_DIR = "/Game/Characters/Noir"
DEST_SKM = f"{DEST_DIR}/SKM_Hyde_NoirOutfit"
MH_SKEL = "/MetaHumanCharacter/Female/Medium/NormalWeight/Body/metahuman_base_skel"


def build_fabric_material(name: str, base_color: unreal.LinearColor, roughness: float,
                          metallic: float = 0.0, weave_var: float = 0.08):
    pkg = f"{DEST_DIR}/Materials"
    full = f"{pkg}/{name}"
    if eal.does_asset_exist(full):
        return full
    mat = asset_tools.create_asset(name, pkg, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)

    col = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -460, -160)
    col.set_editor_property("constant", base_color)
    mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)

    met = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, -40)
    met.set_editor_property("r", float(metallic))
    mel.connect_material_property(met, "", unreal.MaterialProperty.MP_METALLIC)

    if weave_var > 0.0:
        wpos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -740, 140)
        noise = mel.create_material_expression(mat, unreal.MaterialExpressionNoise, -540, 140)
        noise.set_editor_property("scale", 0.9)
        noise.set_editor_property("levels", 2)
        noise.set_editor_property("output_min", max(0.05, roughness - weave_var))
        noise.set_editor_property("output_max", min(0.98, roughness + weave_var))
        mel.connect_material_expressions(wpos, "", noise, "Position")
        mel.connect_material_property(noise, "", unreal.MaterialProperty.MP_ROUGHNESS)
    else:
        r_node = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 100)
        r_node.set_editor_property("r", float(roughness))
        mel.connect_material_property(r_node, "", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.recompile_material(mat)
    eal.save_asset(full)
    return full


def import_outfit():
    skel = unreal.load_asset(MH_SKEL)
    assert skel, f"Missing MetaHuman skeleton: {MH_SKEL}"

    if eal.does_asset_exist(DEST_SKM):
        eal.delete_asset(DEST_SKM)

    task = unreal.AssetImportTask()
    task.filename = SRC_FBX
    task.destination_path = DEST_DIR
    task.destination_name = "SKM_Hyde_NoirOutfit"
    task.replace_existing = True
    task.automated = True
    task.save = True

    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_as_skeletal = True
    opts.import_animations = False
    opts.import_materials = False
    opts.import_textures = False
    opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
    opts.skeleton = skel
    for prop, val in [
        ("update_skeleton_reference_pose", False),
        ("use_t0_as_ref_pose", False),
        ("import_content_type", unreal.FBXImportContentType.FBXICT_GEOMETRY),
    ]:
        try:
            opts.skeletal_mesh_import_data.set_editor_property(prop, val)
        except Exception:
            pass
    task.options = opts

    asset_tools.import_asset_tasks([task])

    # Compile grounded coastal-noir wardrobe materials (ZERO neon!)
    m_coat_killer  = build_fabric_material("M_Hyde_Coat_Obsidian",        unreal.LinearColor(0.025, 0.027, 0.032, 1.0), 0.72)
    m_coat_det     = build_fabric_material("M_Hyde_Coat_DetectiveTrench", unreal.LinearColor(0.16,  0.145, 0.125, 1.0), 0.76)
    m_coat_pd      = build_fabric_material("M_Hyde_Coat_AshgrovePD",      unreal.LinearColor(0.028, 0.048, 0.095, 1.0), 0.64)
    m_coat_olive   = build_fabric_material("M_Hyde_Coat_OliveWool",       unreal.LinearColor(0.075, 0.085, 0.062, 1.0), 0.80)
    m_coat_slate   = build_fabric_material("M_Hyde_Coat_CoastalSlate",    unreal.LinearColor(0.068, 0.082, 0.105, 1.0), 0.76)
    m_coat_brown   = build_fabric_material("M_Hyde_Coat_ChestnutWool",    unreal.LinearColor(0.115, 0.072, 0.048, 1.0), 0.78)
    m_trousers     = build_fabric_material("M_Hyde_Trousers_Charcoal",    unreal.LinearColor(0.020, 0.022, 0.028, 1.0), 0.78)
    m_trousers_pd  = build_fabric_material("M_Hyde_Trousers_NavyPD",      unreal.LinearColor(0.022, 0.034, 0.068, 1.0), 0.74)
    m_shirt        = build_fabric_material("M_Hyde_Shirt_Bone",           unreal.LinearColor(0.72,  0.70,  0.66,  1.0), 0.82, weave_var=0.03)
    m_tie_killer   = build_fabric_material("M_Hyde_Tie_Arterial",         unreal.LinearColor(0.28,  0.022, 0.028, 1.0), 0.52, weave_var=0.04)
    m_tie_det      = build_fabric_material("M_Hyde_Tie_Slate",            unreal.LinearColor(0.045, 0.052, 0.065, 1.0), 0.56, weave_var=0.04)
    m_shoes        = build_fabric_material("M_Hyde_Shoes_Leather",        unreal.LinearColor(0.015, 0.014, 0.014, 1.0), 0.22, metallic=0.08, weave_var=0.02)
    m_hair_dark    = build_fabric_material("M_Hyde_Hair_DarkBrown",       unreal.LinearColor(0.038, 0.026, 0.018, 1.0), 0.52, weave_var=0.06)
    m_hair_grey    = build_fabric_material("M_Hyde_Hair_SaltPepper",      unreal.LinearColor(0.18,  0.175, 0.17,  1.0), 0.58, weave_var=0.06)

    skm = unreal.load_asset(DEST_SKM)
    if skm:
        mats = skm.get_editor_property("materials")
        slot_map = [m_coat_killer, m_trousers, m_shirt, m_tie_killer, m_shoes]
        for i, sm in enumerate(mats):
            if i < len(slot_map):
                sm.set_editor_property("material_interface", unreal.load_asset(slot_map[i]))
        skm.set_editor_property("materials", mats)
        eal.save_asset(DEST_SKM)
        b = skm.get_bounds()
        unreal.log(f"[HydeImport] SUCCESS: {DEST_SKM} skel={skm.get_editor_property('skeleton').get_name()} slots={len(mats)} origin=({b.origin.x:.1f},{b.origin.y:.1f},{b.origin.z:.1f}) ext=({b.box_extent.x:.1f},{b.box_extent.y:.1f},{b.box_extent.z:.1f})")
    else:
        unreal.log_error(f"[HydeImport] FAILED to load imported {DEST_SKM}")


if __name__ == "__main__":
    import_outfit()
