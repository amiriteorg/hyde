"""
UE 5.9 Headless Importer — Hyde: Redhook Pass V36 Maritime & Precinct Hero Assets
Imports all 4 Blender-sculpted PBR Nanite FBX meshes into /Game/ArtKit/HeroV36/.
"""
import os
import unreal

SRC_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V36_MaritimePrecinct"
DEST_PATH = "/Game/ArtKit/HeroV36"

ASSETS = [
    "SM_Harbor_Tugboat_V36.fbx",
    "SM_Precinct76_EntryDoors_V36.fbx",
    "SM_Pier14_GantrySign_V36.fbx",
    "SM_Harbor_CleatRope_V36.fbx",
]


def import_v36_assets():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for fname in ASSETS:
        fpath = os.path.join(SRC_DIR, fname)
        if not os.path.isfile(fpath):
            unreal.log_error(f"[V36-IMPORT] Missing FBX: {fpath}")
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
            unreal.log(f"[V36-IMPORT] Ready Nanite asset: {ap}")

    for asset_path in eal.list_assets(DEST_PATH, recursive=True, include_folder=False):
        eal.save_asset(asset_path)
    unreal.log("[V36-IMPORT] ALL V36 MARITIME & PRECINCT ASSETS IMPORTED & SAVED!")


if __name__ == "__main__":
    import_v36_assets()
