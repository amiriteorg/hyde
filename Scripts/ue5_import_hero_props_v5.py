"""
UE 5.9 Importer for HeroPropsV5 FBX landmarks & iconic props -> /Game/ArtKit/HeroPropsV5/
Run via UnrealEditor-Cmd with -AllowCommandletRendering.
"""
import glob
import os
import unreal

SRC_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroPropsV5"
DEST_PATH = "/Game/ArtKit/HeroPropsV5"

asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
eal = unreal.EditorAssetLibrary


def import_all():
    fbxs = sorted(glob.glob(os.path.join(SRC_DIR, "*.fbx")))
    tasks = []
    for fbx in fbxs:
        name = os.path.splitext(os.path.basename(fbx))[0]
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_as_skeletal = False
        opts.import_materials = True
        opts.import_textures = False
        opts.automated_import_should_detect_type = False
        opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = True
        opts.static_mesh_import_data.build_nanite = False
        opts.static_mesh_import_data.generate_lightmap_u_vs = True

        task = unreal.AssetImportTask()
        task.filename = fbx
        task.destination_path = DEST_PATH
        task.destination_name = name
        task.replace_existing = True
        task.automated = True
        task.save = True
        task.options = opts
        tasks.append(task)

    asset_tools.import_asset_tasks(tasks)
    for fbx in fbxs:
        name = os.path.splitext(os.path.basename(fbx))[0]
        pkg = f"{DEST_PATH}/{name}"
        if eal.does_asset_exist(pkg):
            sm = unreal.load_asset(pkg)
            b = sm.get_bounding_box()
            unreal.log(f"[HYDE_PROPS_V5] Imported {name}: X=[{b.min.x:.0f},{b.max.x:.0f}] Y=[{b.min.y:.0f},{b.max.y:.0f}] Z=[{b.min.z:.0f},{b.max.z:.0f}]")
        else:
            unreal.log_warning(f"[HYDE_PROPS_V5] MISSING after import: {pkg}")

    eal.save_directory(DEST_PATH, only_if_is_dirty=False, recursive=True)
    unreal.log("[HYDE_PROPS_V5] DONE!")


if __name__ == "__main__":
    import_all()
