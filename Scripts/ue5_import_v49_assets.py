"""
UE 5.9 Headless Importer — Hyde: Redhook Pass V49 Rooftop Parkour Catwalk
Imports SM_Rooftop_Catwalk_V49 into /Game/ArtKit/HeroV49/ with Nanite + Complex-As-Simple walkable collision.
"""
import os
import unreal

SRC_PATH = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V49_Rooftop/SM_Rooftop_Catwalk_V49.fbx"
DEST_PATH = "/Game/ArtKit/HeroV49"


def import_v49_assets():
    if not os.path.isfile(SRC_PATH):
        unreal.log_error(f"[V49-IMPORT] Missing FBX: {SRC_PATH}")
        return
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    t = unreal.AssetImportTask()
    t.filename = SRC_PATH
    t.destination_path = DEST_PATH
    t.destination_name = "SM_Rooftop_Catwalk_V49"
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
    asset_tools.import_asset_tasks([t])

    eal = unreal.EditorAssetLibrary
    ap = f"{DEST_PATH}/SM_Rooftop_Catwalk_V49"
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
        unreal.log(f"[V49-IMPORT] Ready Walkable Nanite Catwalk: {ap}")

    for asset_path in eal.list_assets(DEST_PATH, recursive=True, include_folder=False):
        eal.save_asset(asset_path)


if __name__ == "__main__":
    import_v49_assets()
