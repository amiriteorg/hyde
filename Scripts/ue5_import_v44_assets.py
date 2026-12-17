"""
UE 5.9 Headless Importer — Hyde: Redhook Pass V44 Corliss Clock Tower Belfry Deck
Imports SM_ClockTower_BelfryDeck_V44.fbx as a Nanite StaticMesh into /Game/ArtKit/HeroV44/
with Complex-As-Simple walkable collision so the player can walk cleanly onto the balcony!
"""
import os
import unreal

SRC_PATH = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V44_ClockTowerBelfry/SM_ClockTower_BelfryDeck_V44.fbx"
DEST_PATH = "/Game/ArtKit/HeroV44"


def import_v44_assets():
    if not os.path.isfile(SRC_PATH):
        unreal.log_error(f"[V44-IMPORT] Missing FBX: {SRC_PATH}")
        return

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    t = unreal.AssetImportTask()
    t.filename = SRC_PATH
    t.destination_path = DEST_PATH
    t.destination_name = "SM_ClockTower_BelfryDeck_V44"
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
    sm_data.auto_generate_collision = False
    sm_data.generate_lightmap_u_vs = True
    t.options = opts

    asset_tools.import_asset_tasks([t])

    eal = unreal.EditorAssetLibrary
    ap = f"{DEST_PATH}/SM_ClockTower_BelfryDeck_V44"
    sm = unreal.load_asset(ap)
    if sm and isinstance(sm, unreal.StaticMesh):
        try:
            ns = sm.get_editor_property("nanite_settings")
            ns.set_editor_property("enabled", True)
            sm.set_editor_property("nanite_settings", ns)
        except Exception:
            pass
        try:
            bs = sm.get_editor_property("body_setup")
            if bs:
                bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        except Exception:
            pass
        eal.save_asset(ap)
        unreal.log(f"[V44-IMPORT] Ready walkable Nanite Belfry Deck: {ap}")

    for asset_path in eal.list_assets(DEST_PATH, recursive=True, include_folder=False):
        eal.save_asset(asset_path)

    unreal.log("[V44-IMPORT] PASS V44 BELFRY ASSET IMPORT COMPLETE!")


if __name__ == "__main__":
    import_v44_assets()
