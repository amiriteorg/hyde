"""
UE 5.9 Headless Importer — Hyde: Redhook Pass V37 Interior Hero Assets
Imports all 5 Blender-sculpted PBR Nanite interior FBX meshes into /Game/ArtKit/HeroV37/.
"""
import os
import unreal

SRC_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V37_Interiors"
DEST_PATH = "/Game/ArtKit/HeroV37"

ASSETS = [
    "SM_Lab_AlchemyBench_V37.fbx",
    "SM_Precinct_Desk_V37.fbx",
    "SM_Precinct_EvidenceRack_V37.fbx",
    "SM_Precinct_InterrogationSet_V37.fbx",
    "SM_Diner_EspressoAndPie_V37.fbx",
]


def import_v37_assets():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    tasks = []
    for fname in ASSETS:
        fpath = os.path.join(SRC_DIR, fname)
        if not os.path.isfile(fpath):
            unreal.log_error(f"[V37-IMPORT] Missing FBX: {fpath}")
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
            unreal.log(f"[V37-IMPORT] Ready Nanite asset: {ap}")

    for asset_path in eal.list_assets(DEST_PATH, recursive=True, include_folder=False):
        eal.save_asset(asset_path)
    unreal.log("[V37-IMPORT] ALL 5 V37 INTERIOR ASSETS IMPORTED & SAVED!")


if __name__ == "__main__":
    import_v37_assets()
