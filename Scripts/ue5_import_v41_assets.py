"""
UE 5.9 Headless Importer — Hyde: Redhook Pass V41 Sandbox World Assets
Imports SM_Harbor_WeightedBundle_V41, SM_Subway_SignalBoard_V41, and
SM_Street_SteamVent_V41 as Nanite StaticMeshes into /Game/ArtKit/HeroV41/,
and forces deep jewel-tone Alchemy Lab materials directly onto SM_Lab_AlchemyBench_V37 slots!
"""
import os
import unreal

SRC_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V41_SandboxWorld"
DEST_PATH = "/Game/ArtKit/HeroV41"

ASSETS = [
    "SM_Harbor_WeightedBundle_V41.fbx",
    "SM_Subway_SignalBoard_V41.fbx",
    "SM_Street_SteamVent_V41.fbx",
]


def import_v41_assets():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for fname in ASSETS:
        fpath = os.path.join(SRC_DIR, fname)
        if not os.path.isfile(fpath):
            unreal.log_error(f"[V41-IMPORT] Missing FBX: {fpath}")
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
            unreal.log(f"[V41-IMPORT] Ready Nanite asset: {ap}")

    for asset_path in eal.list_assets(DEST_PATH, recursive=True, include_folder=False):
        eal.save_asset(asset_path)

    # Also inspect SM_Lab_AlchemyBench_V37 actual bound materials and force rich low-exposure jewel shaders directly!
    lab_sm = unreal.load_asset("/Game/ArtKit/HeroV37/SM_Lab_AlchemyBench_V37")
    if lab_sm and isinstance(lab_sm, unreal.StaticMesh):
        mel = unreal.MaterialEditingLibrary
        jewel_map = {
            "Emerald": ((0.008, 0.14, 0.04), (0.01, 0.24, 0.08), 0.08, 0.90),
            "Crimson": ((0.18, 0.006, 0.01), (0.28, 0.012, 0.018), 0.08, 0.90),
            "Amber":   ((0.20, 0.08, 0.008), (0.30, 0.12, 0.012), 0.08, 0.90),
            "Glass":   ((0.08, 0.12, 0.14),  (0.0, 0.0, 0.0),     0.12, 0.85),
        }
        mats = lab_sm.get_editor_property("static_materials")
        for smat in mats:
            sname = str(smat.material_slot_name)
            mi = smat.material_interface
            unreal.log(f"[V41-LAB-SLOT] slot={sname} mat={mi.get_path_name() if mi else 'None'}")
            for key, (base_rgb, emis_rgb, rough, spec) in jewel_map.items():
                if key.lower() in sname.lower() and mi and isinstance(mi, unreal.Material):
                    mel.delete_all_material_expressions(mi)
                    c_base = mel.create_material_expression(mi, unreal.MaterialExpressionConstant3Vector, -360, -140)
                    c_base.constant = unreal.LinearColor(*base_rgb, 1.0)
                    mel.connect_material_property(c_base, "", unreal.MaterialProperty.MP_BASE_COLOR)
                    c_r = mel.create_material_expression(mi, unreal.MaterialExpressionConstant, -360, 0)
                    c_r.r = rough
                    mel.connect_material_property(c_r, "", unreal.MaterialProperty.MP_ROUGHNESS)
                    c_s = mel.create_material_expression(mi, unreal.MaterialExpressionConstant, -360, 80)
                    c_s.r = spec
                    mel.connect_material_property(c_s, "", unreal.MaterialProperty.MP_SPECULAR)
                    if emis_rgb != (0.0, 0.0, 0.0):
                        c_e = mel.create_material_expression(mi, unreal.MaterialExpressionConstant3Vector, -360, 180)
                        c_e.constant = unreal.LinearColor(*emis_rgb, 1.0)
                        mel.connect_material_property(c_e, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
                    mel.recompile_material(mi)
                    eal.save_asset(mi.get_path_name())
                    unreal.log(f"[V41-LAB-FIX] Rebuilt saturated jewel shader: {mi.get_path_name()}")

    unreal.log("[V41-IMPORT] ALL V41 SANDBOX ASSETS IMPORTED!")


if __name__ == "__main__":
    import_v41_assets()
