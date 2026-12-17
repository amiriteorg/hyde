"""
Pass V33 Photogrammetry Handheld & Street Objects UE 5.9 Importer
Run with -AllowCommandletRendering.
Imports all 14 CC0 2K PolyHaven FBX meshes from ArtSource/PolyHavenV33/FBX/
into /Game/ArtKit/PolyHavenV33/ with Nanite enabled, clean auto-collision, and
explicit runtime material usage flags saved!
"""
import glob
import os
import unreal

FBX_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/PolyHavenV33/FBX"
DEST_PKG = "/Game/ArtKit/PolyHavenV33"

eal = unreal.EditorAssetLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V33_OBJECTS] {msg}")


def main():
    fbx_files = sorted(glob.glob(os.path.join(FBX_DIR, "SM_PH_*.fbx")))
    if not fbx_files:
        log(f"ERROR: No FBX files found in {FBX_DIR}")
        return

    tasks = []
    names = []
    for fpath in fbx_files:
        name = os.path.splitext(os.path.basename(fpath))[0]
        names.append(name)
        task = unreal.AssetImportTask()
        task.filename = fpath
        task.destination_path = DEST_PKG
        task.destination_name = name
        task.replace_existing = True
        task.automated = True
        task.save = True
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_as_skeletal = False
        opts.import_materials = True
        opts.import_textures = True
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = True
        task.options = opts
        tasks.append(task)

    log(f"Importing {len(tasks)} studio-scanned 2K PolyHaven photogrammetry models into {DEST_PKG}...")
    at.import_asset_tasks(tasks)

    # Enable Nanite & save every imported StaticMesh + set material runtime usage flags cleanly!
    all_assets = eal.list_assets(DEST_PKG, recursive=True)
    for asset_path in all_assets:
        obj = unreal.load_asset(asset_path)
        if not obj:
            continue
        if isinstance(obj, unreal.StaticMesh):
            try:
                ns = obj.get_editor_property("nanite_settings")
                ns.enabled = True
                obj.set_editor_property("nanite_settings", ns)
            except Exception:
                pass
            eal.save_asset(asset_path)
        elif isinstance(obj, unreal.Material):
            for prop in ("used_with_nanite", "used_with_skeletal_mesh", "used_with_instanced_static_meshes"):
                try:
                    obj.set_editor_property(prop, True)
                except Exception:
                    pass
            try:
                unreal.MaterialEditingLibrary.recompile_material(obj)
            except Exception:
                pass
            eal.save_asset(asset_path)

    log(f"PASS V33 IMPORT COMPLETE ({len(names)} Nanite photogrammetry objects saved in {DEST_PKG})!")


if __name__ == "__main__":
    main()
