"""Fast Mesh-Only Pass 4 Reimporter (ZERO material edits, runs in ~15s under -NullRHI!)."""
import os
import unreal

PROJECT_ROOT = "/Users/galahad/.invincible-app/projects/hyde"
CHAR_DIR = os.path.join(PROJECT_ROOT, "ArtSource/RedhookArtKit/Characters")
MESH_DIR = os.path.join(PROJECT_ROOT, "ArtSource/RedhookArtKit/Meshes")
MAT_DIR = "/Game/ArtKit/Materials"

eal = unreal.EditorAssetLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V4] {msg}")


def reimport_static(src_fp, dest_folder, name):
    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_as_skeletal = False
    opts.import_materials = False
    opts.import_textures = False
    opts.import_animations = False
    opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    sd = opts.static_mesh_import_data
    sd.combine_meshes = True
    sd.auto_generate_collision = True
    sd.generate_lightmap_u_vs = True
    sd.convert_scene = True
    sd.convert_scene_unit = True
    t = unreal.AssetImportTask()
    t.filename, t.destination_path, t.destination_name = src_fp, dest_folder, name
    t.replace_existing = t.automated = t.save = True
    t.options = opts
    at.import_asset_tasks([t])
    sm = unreal.load_asset(f"{dest_folder}/{name}")
    if sm:
        for idx, sl in enumerate(sm.get_editor_property("static_materials")):
            sname = str(sl.material_slot_name).split(".")[0]
            m = unreal.load_asset(f"{MAT_DIR}/{sname}")
            if m:
                sm.set_material(idx, m)
        eal.save_asset(f"{dest_folder}/{name}")
        log(f"Reimported SM {name}")


def reimport_killer():
    # In-place replace keeps CDO reference 100% happy (no delete_asset on CDO-referenced mesh!)
    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_as_skeletal = True
    opts.import_materials = False
    opts.import_textures = False
    opts.import_animations = False
    opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
    skel = unreal.load_asset("/Game/ArtKit/Characters/SKM_Hyde_Killer_Coat_Skeleton")
    if skel:
        opts.skeleton = skel
    for k, v in [("update_skeleton_reference_pose", True), ("use_t0_as_ref_pose", True), ("convert_scene", True), ("convert_scene_unit", True)]:
        try:
            opts.skeletal_mesh_import_data.set_editor_property(k, v)
        except Exception:
            pass
    t = unreal.AssetImportTask()
    t.filename = os.path.join(CHAR_DIR, "SKM_Hyde_Killer_Coat.fbx")
    t.destination_path = "/Game/ArtKit/Characters"
    t.destination_name = "SKM_Hyde_Killer_Coat"
    t.replace_existing = t.automated = t.save = True
    t.options = opts
    at.import_asset_tasks([t])
    skm = unreal.load_asset("/Game/ArtKit/Characters/SKM_Hyde_Killer_Coat")
    if skm:
        new_mats = []
        for entry in skm.get_editor_property("materials"):
            sname = str(entry.material_slot_name).split(".")[0]
            m = unreal.load_asset(f"{MAT_DIR}/{sname}")
            if m:
                entry.material_interface = m
            new_mats.append(entry)
        skm.set_editor_property("materials", new_mats)
        eal.save_asset("/Game/ArtKit/Characters/SKM_Hyde_Killer_Coat")
        log("Reimported SKM_Hyde_Killer_Coat in-place cleanly!")


if __name__ == "__main__":
    reimport_static(os.path.join(CHAR_DIR, "SM_Hyde_Detective_Crouch.fbx"), "/Game/ArtKit/Characters", "SM_Hyde_Detective_Crouch")
    reimport_static(os.path.join(MESH_DIR, "SM_SalsDiner_Corner.fbx"), "/Game/ArtKit/Meshes", "SM_SalsDiner_Corner")
    reimport_killer()
    log("PASS 4 FAST MESH REIMPORT DONE!")
