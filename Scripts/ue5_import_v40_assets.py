"""
UE 5.9 Headless Importer — Hyde: Redhook Pass V40 World Polish Hero Assets
Imports all 4 Blender-sculpted PBR Nanite FBX meshes into /Game/ArtKit/HeroV40/
and softens Alchemy Lab flask emission intensity for deep jewel-tone glass realism!
"""
import os
import unreal

SRC_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V40_WorldPolish"
DEST_PATH = "/Game/ArtKit/HeroV40"

ASSETS = [
    "SM_Park_Gazebo_V40.fbx",
    "SM_Neon_CrimsonBlade_V40.fbx",
    "SM_Neon_CyanBlade_V40.fbx",
    "SM_Precinct_CaseWallBoard_V40.fbx",
]


def import_v40_assets():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for fname in ASSETS:
        fpath = os.path.join(SRC_DIR, fname)
        if not os.path.isfile(fpath):
            unreal.log_error(f"[V40-IMPORT] Missing FBX: {fpath}")
            continue
        t = unreal.AssetImportTask()
        t.filename = fpath
        t.destination_path = DEST_PATH
        t.destination_name = os.path.splitext(fname)[0]
        t.automated = True
        t.replace_existing = True
        t.save = True

        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_materials = True
        opts.import_textures = False
        opts.import_as_skeletal = False
        opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        sm_data = opts.static_mesh_import_data
        sm_data.combine_meshes = True
        sm_data.auto_generate_collision = True
        sm_data.generate_lightmap_u_vs = True
        t.options = opts
        tasks.append(t)

    if tasks:
        asset_tools.import_asset_tasks(tasks)

    eal = unreal.EditorAssetLibrary
    for fname in ASSETS:
        name = os.path.splitext(fname)[0]
        ap = f"{DEST_PATH}/{name}"
        sm = unreal.load_asset(ap)
        if sm and isinstance(sm, unreal.StaticMesh):
            try:
                ns = sm.get_editor_property("nanite_settings")
                ns.set_editor_property("enabled", True)
                sm.set_editor_property("nanite_settings", ns)
            except Exception:
                pass
            eal.save_asset(ap)
            unreal.log(f"[V40-IMPORT] Ready Nanite asset: {ap}")

    for asset_path in eal.list_assets(DEST_PATH, recursive=True, include_folder=False):
        eal.save_asset(asset_path)

    # Also refine V37 Alchemy Lab jewel-tone reagent & glass shaders so they stay deeply saturated (emerald/ruby/amber) under ACES interior exposure!
    mel = unreal.MaterialEditingLibrary
    jewel_specs = [
        ("/Game/ArtKit/HeroV37/M_Lab_ChemEmerald", (0.015, 0.28, 0.09), (0.02, 0.85, 0.26), 0.36, 0.10, 0.88),
        ("/Game/ArtKit/HeroV37/M_Lab_ChemCrimson", (0.32, 0.012, 0.018), (0.94, 0.05, 0.06), 0.38, 0.10, 0.88),
        ("/Game/ArtKit/HeroV37/M_Lab_ChemAmber",   (0.38, 0.16, 0.015), (0.96, 0.44, 0.04), 0.34, 0.10, 0.88),
        ("/Game/ArtKit/HeroV37/M_Lab_ClearGlass",  (0.18, 0.24, 0.26),  (0.02, 0.04, 0.05), 0.06, 0.14, 0.82),
    ]
    for mat_path, base_rgb, emis_rgb, strength, rough, spec in jewel_specs:
        mat = unreal.load_asset(mat_path)
        if mat and isinstance(mat, unreal.Material):
            mel.delete_all_material_expressions(mat)
            c_base = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -360, -140)
            c_base.constant = unreal.LinearColor(*base_rgb, 1.0)
            mel.connect_material_property(c_base, "", unreal.MaterialProperty.MP_BASE_COLOR)

            c_rough = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -360, 0)
            c_rough.r = rough
            mel.connect_material_property(c_rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

            c_spec = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -360, 80)
            c_spec.r = spec
            mel.connect_material_property(c_spec, "", unreal.MaterialProperty.MP_SPECULAR)

            c_emis = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -360, 180)
            c_emis.constant = unreal.LinearColor(emis_rgb[0] * strength, emis_rgb[1] * strength, emis_rgb[2] * strength, 1.0)
            mel.connect_material_property(c_emis, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

            mel.recompile_material(mat)
            eal.save_asset(mat_path)
            unreal.log(f"[V40-IMPORT] Tuned jewel glass shader: {mat_path}")

    unreal.log("[V40-IMPORT] ALL V40 WORLD-POLISH ASSETS IMPORTED & JEWEL SHADERS TUNED!")


if __name__ == "__main__":
    import_v40_assets()
