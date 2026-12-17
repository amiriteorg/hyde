"""
Imports V7 Realism Props (ArtSource/HeroPropsV7/*.fbx -> /Game/ArtKit/HeroPropsV7/),
8 Procedural 44.1kHz Noir Audio WAVs (ArtSource/Audio/*.wav -> /Game/ArtKit/Audio/),
and builds crisp V7 PBR/emissive street-object materials under /Game/ArtKit/AAA_Mats/:
  - M_AAA_TrafficRed / M_AAA_TrafficAmber / M_AAA_TrafficGreen (glowing rainy NYC signal lenses!)
  - M_AAA_PayphoneCanopy (soft cold backlit NYC payphone kiosk header)
  - M_AAA_NewsBoxRed (weathered crimson "The Redhook Ledger" steel)
  - M_AAA_MailBoxBlue (classic dark coastal blue USPS mailbox steel)
Run with -AllowCommandletRendering.
"""
import glob
import os
import unreal

ROOT = "/Users/galahad/.invincible-app/projects/hyde"
PROP_DIR = os.path.join(ROOT, "ArtSource/HeroPropsV7")
AUDIO_DIR = os.path.join(ROOT, "ArtSource/Audio")
DEST_MATS = "/Game/ArtKit/AAA_Mats"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V7_IMPORT] {msg}")


def import_v7_props():
    files = sorted(glob.glob(os.path.join(PROP_DIR, "*.fbx")))
    tasks = []
    for fpath in files:
        name = os.path.splitext(os.path.basename(fpath))[0]
        task = unreal.AssetImportTask()
        task.filename = fpath
        task.destination_path = "/Game/ArtKit/HeroPropsV7"
        task.destination_name = name
        task.replace_existing = True
        task.automated = True
        task.save = True
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_as_skeletal = False
        opts.import_materials = False
        opts.import_textures = False
        opts.automated_import_should_detect_type = False
        opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = True
        opts.static_mesh_import_data.generate_lightmap_u_vs = True
        task.options = opts
        tasks.append(task)
    if tasks:
        at.import_asset_tasks(tasks)
        for fpath in files:
            name = os.path.splitext(os.path.basename(fpath))[0]
            pkg = f"/Game/ArtKit/HeroPropsV7/{name}"
            obj = unreal.load_asset(pkg)
            if obj and isinstance(obj, unreal.StaticMesh):
                b = obj.get_bounding_box()
                sz = b.max - b.min
                slots = [str(s.material_slot_name) for s in obj.get_editor_property("static_materials")]
                eal.save_asset(pkg)
                log(f"Imported V7 SM {pkg}: sz=({sz.x:.1f},{sz.y:.1f},{sz.z:.1f}) slots={slots}")


def import_audio():
    wavs = sorted(glob.glob(os.path.join(AUDIO_DIR, "*.wav")))
    tasks = []
    for wpath in wavs:
        name = os.path.splitext(os.path.basename(wpath))[0]
        task = unreal.AssetImportTask()
        task.filename = wpath
        task.destination_path = "/Game/ArtKit/Audio"
        task.destination_name = name
        task.replace_existing = True
        task.automated = True
        task.save = True
        tasks.append(task)
    if tasks:
        at.import_asset_tasks(tasks)
        for wpath in wavs:
            name = os.path.splitext(os.path.basename(wpath))[0]
            pkg = f"/Game/ArtKit/Audio/{name}"
            obj = unreal.load_asset(pkg)
            if obj and isinstance(obj, unreal.SoundWave):
                is_loop = ("Loop" in name or "Idle" in name or "Siren" in name or "Amb" in name or "Heartbeat" in name)
                try:
                    obj.set_editor_property("looping", is_loop)
                except Exception:
                    pass
                eal.save_asset(pkg)
                log(f"Imported SoundWave {pkg} (looping={is_loop})")


def make_mat(name):
    pkg = f"{DEST_MATS}/{name}"
    m = unreal.load_asset(pkg) if eal.does_asset_exist(pkg) else None
    if m and isinstance(m, unreal.Material):
        mel.delete_all_material_expressions(m)
    else:
        fac = unreal.MaterialFactoryNew()
        m = at.create_asset(name, DEST_MATS, unreal.Material, fac)
    return m, pkg


def build_simple_mat(name, base_rgb, em_rgb=None, rough=0.35, metal=0.25, spec=0.58):
    m, pkg = make_mat(name)
    bc = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -240, -100)
    bc.set_editor_property("constant", unreal.LinearColor(*base_rgb, 1.0))
    mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if em_rgb is not None:
        em = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -240, 20)
        em.set_editor_property("constant", unreal.LinearColor(*em_rgb, 1.0))
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    r = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -240, 140)
    r.set_editor_property("r", float(rough))
    mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mt = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -240, 220)
    mt.set_editor_property("r", float(metal))
    mel.connect_material_property(mt, "", unreal.MaterialProperty.MP_METALLIC)
    sp = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -240, 300)
    sp.set_editor_property("r", float(spec))
    mel.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(m)
    eal.save_asset(pkg)
    log(f"Built {pkg}")


if __name__ == "__main__":
    import_v7_props()
    import_audio()
    build_simple_mat("M_AAA_TrafficRed",      (0.70, 0.02, 0.02), (14.0, 0.65, 0.35), rough=0.08, metal=0.0, spec=0.85)
    build_simple_mat("M_AAA_TrafficAmber",    (0.75, 0.32, 0.02), (11.0, 4.6,  0.30), rough=0.08, metal=0.0, spec=0.85)
    build_simple_mat("M_AAA_TrafficGreen",    (0.02, 0.65, 0.24), (0.45, 11.5, 4.2),  rough=0.08, metal=0.0, spec=0.85)
    build_simple_mat("M_AAA_PayphoneCanopy",  (0.68, 0.82, 0.94), (2.4,  3.2,  4.4),  rough=0.18, metal=0.0, spec=0.70)
    build_simple_mat("M_AAA_NewsBoxRed",      (0.28, 0.028, 0.024), None, rough=0.28, metal=0.52, spec=0.65)
    build_simple_mat("M_AAA_MailBoxBlue",     (0.022, 0.072, 0.19), None, rough=0.26, metal=0.58, spec=0.68)
    build_simple_mat("M_AAA_DinerCeramic",    (0.74, 0.72, 0.68), None, rough=0.14, metal=0.0, spec=0.72)
    log("=== V7 PROPS + AUDIO + MATERIALS IMPORT COMPLETE ===")
