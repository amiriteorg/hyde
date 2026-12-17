"""
UE 5.9 Batch Importer — Pass V35 Sculpted Weapons & Forensic Props -> /Game/ArtKit/HeroV35/
Imports SM_Weapon_SuppressedPistol_V35, SM_Weapon_GarroteWire_V35, SM_Forensic_ShellCasing_V35,
and SM_Forensic_EvidenceTent_V35 with Nanite enabled and clean PBR materials!
"""
import os
import unreal

SRC_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V35_WeaponsForensics"
DEST_PATH = "/Game/ArtKit/HeroV35"

eal = unreal.EditorAssetLibrary
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def import_v35():
    fbx_files = [
        "SM_Weapon_SuppressedPistol_V35.fbx",
        "SM_Weapon_GarroteWire_V35.fbx",
        "SM_Forensic_ShellCasing_V35.fbx",
        "SM_Forensic_EvidenceTent_V35.fbx",
    ]
    tasks = []
    for fname in fbx_files:
        fpath = os.path.join(SRC_DIR, fname)
        if not os.path.exists(fpath):
            unreal.log_warning(f"[V35_IMPORT] Missing {fpath}")
            continue
        task = unreal.AssetImportTask()
        task.filename = fpath
        task.destination_path = DEST_PATH
        task.destination_name = os.path.splitext(fname)[0]
        task.replace_existing = True
        task.automated = True
        task.save = True

        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_textures = False
        opts.import_materials = True
        opts.import_as_skeletal = False
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = True
        opts.static_mesh_import_data.generate_lightmap_u_vs = True
        task.options = opts
        tasks.append(task)

    if tasks:
        asset_tools.import_asset_tasks(tasks)

    # Enable Nanite & save cleanly
    for fname in fbx_files:
        asset_name = os.path.splitext(fname)[0]
        upath = f"{DEST_PATH}/{asset_name}"
        sm = unreal.load_asset(upath)
        if sm and isinstance(sm, unreal.StaticMesh):
            try:
                ns = sm.get_editor_property("nanite_settings")
                ns.enabled = True
                sm.set_editor_property("nanite_settings", ns)
            except Exception:
                pass
            eal.save_asset(upath)
            unreal.log(f"[V35_IMPORT] Imported & saved {upath}")

    eal.save_directory(DEST_PATH, only_if_is_dirty=False, recursive=True)
    unreal.log("[V35_IMPORT] Complete!")


if __name__ == "__main__":
    import_v35()
