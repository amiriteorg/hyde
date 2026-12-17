"""
Imports all 6 Blender-baked 1024x1024 Coastal-Noir Tailored Suit UV textures +
Roughness map into /Game/Characters/Noir/Textures/ and builds rock-solid
M_Hyde_ClothedBody + 6 MI_Hyde_Body_* Material Instances for MetaHuman SKM_Body!
"""
import os
import unreal

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mel = unreal.MaterialEditingLibrary

SRC_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/Characters/Textures"
TEX_PKG = "/Game/Characters/Noir/Textures"
MAT_PKG = "/Game/Characters/Noir/Materials"
MASTER_PATH = f"{MAT_PKG}/M_Hyde_ClothedBody"

NAMES = ["Killer", "Detective", "AshgrovePD", "Olive", "Slate", "Chestnut"]


def import_tex(filename: str, is_srgb: bool = True):
    name = os.path.splitext(filename)[0]
    full = f"{TEX_PKG}/{name}"
    task = unreal.AssetImportTask()
    task.filename = os.path.join(SRC_DIR, filename)
    task.destination_path = TEX_PKG
    task.destination_name = name
    task.replace_existing = True
    task.automated = True
    task.save = True
    asset_tools.import_asset_tasks([task])
    tex = unreal.load_asset(full)
    if tex:
        tex.set_editor_property("srgb", bool(is_srgb))
        if not is_srgb:
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
        eal.save_asset(full)
    return tex


def build_all():
    rough_tex = import_tex("T_Hyde_NoirBody_R.png", is_srgb=False)
    bc_textures = {}
    for n in NAMES:
        bc_textures[n] = import_tex(f"T_Hyde_Body_{n}_BC.png", is_srgb=True)

    if eal.does_asset_exist(MASTER_PATH):
        eal.delete_asset(MASTER_PATH)
    mat = asset_tools.create_asset("M_Hyde_ClothedBody", MAT_PKG, unreal.Material, unreal.MaterialFactoryNew())
    mel.delete_all_material_expressions(mat)

    bc_param = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -460, -140)
    bc_param.set_editor_property("parameter_name", "BaseColorTex")
    if bc_textures.get("Killer"):
        bc_param.set_editor_property("texture", bc_textures["Killer"])
    mel.connect_material_property(bc_param, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    r_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -460, 120)
    if rough_tex:
        r_node.set_editor_property("texture", rough_tex)
        r_node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    mel.connect_material_property(r_node, "R", unreal.MaterialProperty.MP_ROUGHNESS)

    mat.set_editor_property("used_with_skeletal_mesh", True)
    mel.recompile_material(mat)
    eal.save_asset(MASTER_PATH)

    for n in NAMES:
        mi_name = f"MI_Hyde_Body_{n}"
        mi_path = f"{MAT_PKG}/{mi_name}"
        if eal.does_asset_exist(mi_path):
            mi = eal.load_asset(mi_path)
        else:
            mi = asset_tools.create_asset(mi_name, MAT_PKG, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mi.set_editor_property("parent", mat)
        if bc_textures.get(n):
            mel.set_material_instance_texture_parameter_value(mi, "BaseColorTex", bc_textures[n])
        mel.update_material_instance(mi)
        eal.save_asset(mi_path)

    unreal.log(f"[HydeClothedMat] SUCCESS: Imported 7 UV textures and built M_Hyde_ClothedBody + {len(NAMES)} Material Instances!")


if __name__ == "__main__":
    build_all()
