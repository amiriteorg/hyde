"""
Imports all V6 AAA assets into UE 5.9:
  1. 7 Blender-sculpted Hero Architecture/Prop FBXs -> /Game/ArtKit/HeroArchV6/
  2. 6 Scanned PolyHaven 3D Prop FBXs -> /Game/ArtKit/PolyHavenProps/
  3. 5 PolyHaven 2K PBR Texture sets -> /Game/ArtKit/PolyHavenTex/<set>/
  4. Real UE 5.9 UBlendSpace1D -> /Game/ArtKit/AAA_Anims/BS_Hyde_Locomotion (on SK_Base)
  5. Logs exact bounds & material slots of high-poly CitySampleVehicles (No_Wheel + Wheels + lightBar_01_trans)
     and checks female MetaHuman groom/skeleton compatibility.
Run with -AllowCommandletRendering.
"""
import glob
import os
import unreal

ROOT = "/Users/galahad/.invincible-app/projects/hyde"
HERO_FBX_DIR = os.path.join(ROOT, "ArtSource/HeroArchV6")
PH_FBX_DIR   = os.path.join(ROOT, "ArtSource/PolyHavenV6/FBX")
PH_TEX_DIR   = os.path.join(ROOT, "ArtSource/PolyHavenV6/Textures")

eal = unreal.EditorAssetLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V6_IMPORT] {msg}")


def import_fbx_folder(src_dir, dest_path, import_mats=False, import_tex=False):
    files = sorted(glob.glob(os.path.join(src_dir, "*.fbx")))
    tasks = []
    for fpath in files:
        name = os.path.splitext(os.path.basename(fpath))[0]
        task = unreal.AssetImportTask()
        task.filename = fpath
        task.destination_path = dest_path
        task.destination_name = name
        task.replace_existing = True
        task.automated = True
        task.save = True
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_as_skeletal = False
        opts.import_materials = import_mats
        opts.import_textures = import_tex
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
            pkg = f"{dest_path}/{name}"
            obj = unreal.load_asset(pkg)
            if obj and isinstance(obj, unreal.StaticMesh):
                b = obj.get_bounding_box()
                sz = b.max - b.min
                slots = [str(s.material_slot_name) for s in obj.get_editor_property("static_materials")]
                eal.save_asset(pkg)
                log(f"Imported SM {pkg}: size=({sz.x:.1f},{sz.y:.1f},{sz.z:.1f}) min=({b.min.x:.1f},{b.min.y:.1f},{b.min.z:.1f}) slots={slots}")
            else:
                log(f"WARNING: Failed to load {pkg}")


def import_polyhaven_textures():
    if not os.path.isdir(PH_TEX_DIR):
        return
    for tex_set in sorted(os.listdir(PH_TEX_DIR)):
        set_dir = os.path.join(PH_TEX_DIR, tex_set)
        if not os.path.isdir(set_dir):
            continue
        dest = f"/Game/ArtKit/PolyHavenTex/{tex_set}"
        tasks = []
        pngs = sorted(glob.glob(os.path.join(set_dir, "*.png")))
        for p in pngs:
            name = os.path.splitext(os.path.basename(p))[0]
            task = unreal.AssetImportTask()
            task.filename = p
            task.destination_path = dest
            task.destination_name = name
            task.replace_existing = True
            task.automated = True
            task.save = True
            tasks.append(task)
        if tasks:
            at.import_asset_tasks(tasks)
            for p in pngs:
                name = os.path.splitext(os.path.basename(p))[0]
                pkg = f"{dest}/{name}"
                obj = unreal.load_asset(pkg)
                if obj and isinstance(obj, unreal.Texture2D):
                    low = name.lower()
                    if "_nor" in low:
                        obj.set_editor_property("srgb", False)
                        obj.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
                    elif "_rough" in low or "_ao" in low or "_metal" in low:
                        obj.set_editor_property("srgb", False)
                        obj.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
                    else:
                        obj.set_editor_property("srgb", True)
                    eal.save_asset(pkg)
                    log(f"Imported Tex {pkg} (srgb={obj.get_editor_property('srgb')})")


def build_locomotion_blendspace():
    dest_dir = "/Game/ArtKit/AAA_Anims"
    bs_name = "BS_Hyde_Locomotion"
    pkg = f"{dest_dir}/{bs_name}"
    skel = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Rig/SK_Base")
    if not skel:
        log("WARNING: Missing SK_Base skeleton!")
        return

    if eal.does_asset_exist(pkg):
        eal.delete_asset(pkg)

    fac = unreal.BlendSpaceFactory1D()
    fac.set_editor_property("target_skeleton", skel)
    bs = at.create_asset(bs_name, dest_dir, unreal.BlendSpace1D, fac)
    if not bs:
        log("WARNING: Failed to create BS_Hyde_Locomotion")
        return

    # Configure horizontal Speed axis 0..380 cm/s
    try:
        bp = bs.get_editor_property("blend_parameters")
        if bp and len(bp) > 0:
            p0 = bp[0]
            p0.set_editor_property("display_name", "Speed")
            p0.set_editor_property("min", 0.0)
            p0.set_editor_property("max", 380.0)
            p0.set_editor_property("grid_num", 4)
            bp[0] = p0
            bs.set_editor_property("blend_parameters", bp)
    except Exception as e:
        log(f"BlendParameter note: {e}")

    sample_specs = [
        (0.0,   "/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle_B"),
        (150.0, "/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Walk_F_VarB"),
        (250.0, "/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Walk_F_VarE"),
        (360.0, "/Game/CitySampleCrowd/Character/Anims/Loco/MTN_N_WalkQuickly_F"),
    ]
    samples = []
    for spd, apath in sample_specs:
        anim = unreal.load_asset(apath)
        if anim:
            s = unreal.BlendSample()
            s.set_editor_property("animation", anim)
            s.set_editor_property("sample_value", unreal.Vector(spd, 0.0, 0.0))
            s.set_editor_property("rate_scale", 1.0)
            samples.append(s)
            log(f"BlendSpace sample: Speed={spd} -> {apath}")
        else:
            log(f"WARNING: Missing sample anim {apath}")
    try:
        bs.set_editor_property("sample_data", samples)
        bs.set_editor_property("target_weight_interpolation_speed_per_sec", 6.5)
    except Exception as e:
        log(f"BlendSample set note: {e}")

    eal.save_asset(pkg)
    log(f"Saved BlendSpace1D: {pkg} ({len(samples)} samples)")


def inspect_vehicles_and_assets():
    veh_specs = [
        ("vehicle13_Car", "vehCar_vehicle13"),
        ("vehicle03_Car", "vehCar_vehicle03"),
        ("vehicle05_Car", "vehCar_vehicle05"),
        ("vehicle06_Car", "vehCar_vehicle06"),
        ("vehicle07_Car", "vehCar_vehicle07"),
        ("vehicle09_Van", "vehVan_vehicle09"),
    ]
    for folder, tag in veh_specs:
        base = f"/Game/CitySampleVehicles/{folder}/Mesh"
        for mname in [
            f"SM_{tag}_No_Wheel",
            f"SM_All_Trans_{tag}",
            f"SM_Wheel_Front_L_{tag}",
            f"SM_Wheel_Front_R_{tag}",
            f"SM_Wheel_Rear_L_{tag}",
            f"SM_Wheel_Rear_R_{tag}",
        ]:
            obj = unreal.load_asset(f"{base}/{mname}")
            if obj and isinstance(obj, unreal.StaticMesh):
                b = obj.get_bounding_box()
                c = (b.min + b.max) * 0.5
                sz = b.max - b.min
                slots = [str(s.material_slot_name) for s in obj.get_editor_property("static_materials")]
                log(f"VEH {folder}/{mname}: min=({b.min.x:.1f},{b.min.y:.1f},{b.min.z:.1f}) max=({b.max.x:.1f},{b.max.y:.1f},{b.max.z:.1f}) ctr=({c.x:.1f},{c.y:.1f},{c.z:.1f}) sz=({sz.x:.1f},{sz.y:.1f},{sz.z:.1f}) slots={slots[:8]}")

    lb = unreal.load_asset("/Game/CitySampleVehicles/vehicle13_Car/Mesh/Transparent/lightBar_01_trans")
    if lb and isinstance(lb, unreal.StaticMesh):
        b = lb.get_bounding_box()
        slots = [str(s.material_slot_name) for s in lb.get_editor_property("static_materials")]
        log(f"VEH vehicle13 lightBar_01_trans: min=({b.min.x:.1f},{b.min.y:.1f},{b.min.z:.1f}) max=({b.max.x:.1f},{b.max.y:.1f},{b.max.z:.1f}) slots={slots}")

    # Check Facial anim skeleton vs FaceMesh skeleton
    fanim = unreal.load_asset("/Game/CitySampleCrowd/Character/Anims/Facial/Crowd_Concerned")
    fmesh = unreal.load_asset("/Game/CitySampleCrowd/Character/Male/m_003/Face/m_003_nrw_FaceMesh")
    if fanim and fmesh:
        log(f"FACIAL anim skel={fanim.get_editor_property('skeleton')} vs m_003 FaceMesh skel={fmesh.get_editor_property('skeleton')}")

    # Check Female anim skeleton vs SK_Base
    f_anim = unreal.load_asset("/Game/CitySampleCrowd/Character/Anims/Loco/FTN_Set/FTN_N_Idle_Base")
    f_coat = unreal.load_asset("/Game/CitySampleCrowd/Character/Female/NormalWeight/Meshes/f_tal_nrw_turtleneck_blazer")
    if f_anim and f_coat:
        log(f"FEMALE anim skel={f_anim.get_editor_property('skeleton')} vs f_tal_nrw coat skel={f_coat.get_editor_property('skeleton')}")


if __name__ == "__main__":
    import_fbx_folder(HERO_FBX_DIR, "/Game/ArtKit/HeroArchV6", import_mats=False, import_tex=False)
    import_fbx_folder(PH_FBX_DIR,   "/Game/ArtKit/PolyHavenProps", import_mats=True, import_tex=True)
    import_polyhaven_textures()
    build_locomotion_blendspace()
    inspect_vehicles_and_assets()
    log("=== V6 IMPORT + BLENDSPACE + VEHICLE INSPECTION COMPLETE ===")
