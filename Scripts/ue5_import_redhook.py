"""
Unreal Engine 5.9 Editor Python Automation Script — Hyde: Redhook
-----------------------------------------------------------------
Imports CC0 2K Poly Haven PBR textures, HDRIs, and photogrammetry FBX props,
builds Master PBR Materials (Diffuse + DirectX Normal + ARM + RainRoughnessScale),
and constructs /Game/Maps/L_Redhook_Main with real lighting, streetlamps, wet asphalt,
sidewalks, PlayerStart, and AHydeWorldDirector ready for Fab City & MetaHuman packs.
"""
from pathlib import Path
import unreal

PROJECT_DIR = Path(unreal.Paths.project_dir()).resolve()
ART_ROOT = PROJECT_DIR / "ArtSource" / "RedhookPBR"


def import_assets_from_folder(src_dir: Path, dest_content_path: str, extensions: tuple):
    if not src_dir.exists():
        unreal.log_warning(f"[Hyde] Missing source folder: {src_dir}")
        return []
    tasks = []
    for file_path in sorted(src_dir.rglob("*")):
        if not file_path.is_file() or file_path.suffix.lower() not in extensions:
            continue
        # Skip nested model textures when importing FBX (Interchange/FBX handles them or we import cleanly)
        if file_path.suffix.lower() in (".png", ".jpg", ".jpeg", ".exr") and "Models" in file_path.parts:
            continue
        rel_parent = file_path.parent.relative_to(src_dir)
        target_pkg = f"{dest_content_path}/{rel_parent.as_posix()}".rstrip("/.")
        asset_stem = file_path.stem
        if unreal.EditorAssetLibrary.does_asset_exist(f"{target_pkg}/{asset_stem}"):
            continue
        task = unreal.AssetImportTask()
        task.filename = str(file_path)
        task.destination_path = target_pkg
        task.automated = True
        task.replace_existing = True
        task.save = True
        if file_path.suffix.lower() == ".fbx":
            opts = unreal.FbxImportUI()
            opts.import_mesh = True
            opts.import_textures = True
            opts.import_materials = True
            opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
            task.options = opts
        tasks.append(task)

    if tasks:
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
        unreal.log(f"[Hyde] Imported {len(tasks)} assets into {dest_content_path}")
    return tasks


def build_pbr_material(mat_name: str, tex_folder: str, uv_tile: float = 1.0, rain_rough_scale: float = 0.45):
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    mat_pkg = "/Game/Materials/Redhook"
    full_path = f"{mat_pkg}/{mat_name}"
    if unreal.EditorAssetLibrary.does_asset_exist(full_path):
        mat = unreal.EditorAssetLibrary.load_asset(full_path)
    else:
        mat = asset_tools.create_asset(mat_name, mat_pkg, unreal.Material, unreal.MaterialFactoryNew())

    mel = unreal.MaterialEditingLibrary
    mel.delete_all_material_expressions(mat)

    def load_tex(suffix: str):
        folder = f"/Game/Textures/Redhook/{tex_folder}"
        if not unreal.EditorAssetLibrary.does_directory_exist(folder):
            return None
        for candidate in unreal.EditorAssetLibrary.list_assets(folder, recursive=False):
            if suffix.lower() in candidate.lower():
                return unreal.EditorAssetLibrary.load_asset(candidate)
        return None

    diff_tex = load_tex("Diffuse")
    norm_tex = load_tex("nor_dx")
    arm_tex = load_tex("arm")
    rough_tex = load_tex("Rough")

    uv_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -900, 0)
    uv_node.set_editor_property("u_tiling", uv_tile)
    uv_node.set_editor_property("v_tiling", uv_tile)

    if diff_tex:
        node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, -240)
        node.texture = diff_tex
        mel.connect_material_expressions(uv_node, "", node, "UVs")
        mel.connect_material_property(node, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    if norm_tex:
        norm_tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        norm_tex.set_editor_property("srgb", False)
        unreal.EditorAssetLibrary.save_loaded_asset(norm_tex)
        node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, 260)
        node.texture = norm_tex
        node.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
        mel.connect_material_expressions(uv_node, "", node, "UVs")
        mel.connect_material_property(node, "RGB", unreal.MaterialProperty.MP_NORMAL)

    if arm_tex:
        arm_tex.set_editor_property("srgb", False)
        unreal.EditorAssetLibrary.save_loaded_asset(arm_tex)
        arm_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -620, 0)
        arm_node.texture = arm_tex
        arm_node.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
        mel.connect_material_expressions(uv_node, "", arm_node, "UVs")

        wet_param = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -620, 160)
        wet_param.set_editor_property("parameter_name", "RainRoughnessScale")
        wet_param.set_editor_property("default_value", rain_rough_scale)
        mul = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -320, 40)
        mel.connect_material_expressions(arm_node, "G", mul, "A")
        mel.connect_material_expressions(wet_param, "", mul, "B")
        mel.connect_material_property(arm_node, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
        mel.connect_material_property(mul, "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(arm_node, "B", unreal.MaterialProperty.MP_METALLIC)
    elif rough_tex:
        rough_tex.set_editor_property("srgb", False)
        unreal.EditorAssetLibrary.save_loaded_asset(rough_tex)
        r_node = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, -420, 0)
        r_node.texture = rough_tex
        r_node.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
        mel.connect_material_expressions(uv_node, "", r_node, "UVs")
        mel.connect_material_property(r_node, "R", unreal.MaterialProperty.MP_ROUGHNESS)

    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(full_path)
    unreal.log(f"[Hyde] Built PBR material: {full_path}")
    return mat


def find_first_static_mesh(folder: str):
    if not unreal.EditorAssetLibrary.does_directory_exist(folder):
        return None
    for asset_path in unreal.EditorAssetLibrary.list_assets(folder, recursive=True):
        obj = unreal.EditorAssetLibrary.load_asset(asset_path)
        if isinstance(obj, unreal.StaticMesh):
            return obj
    return None


def create_redhook_level():
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    map_path = "/Game/Maps/L_Redhook_Main"
    level_sub.new_level(map_path)

    # 1. Moonlit coastal-noir DirectionalLight
    sun = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1200), unreal.Rotator(-42, 38, 0))
    sun.set_actor_label("Redhook_MoonSunLight")
    sun.light_component.set_intensity(2.4)
    sun.light_component.set_light_color(unreal.LinearColor(0.58, 0.68, 0.80, 1.0))

    # 2. SkyLight with imported zero-neon Night HDRI
    sky = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 1400))
    sky.set_actor_label("Redhook_HarbourSkyLight")
    sky.light_component.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    sky.light_component.set_intensity(1.4)
    if unreal.EditorAssetLibrary.does_directory_exist("/Game/HDRIs/Redhook"):
        for asset in unreal.EditorAssetLibrary.list_assets("/Game/HDRIs/Redhook", recursive=True):
            if "night" in asset.lower():
                hdri = unreal.EditorAssetLibrary.load_asset(asset)
                if hdri:
                    sky.light_component.set_editor_property("cubemap", hdri)
                break

    # 3. Grounded coastal mist ExponentialHeightFog (deep harbour slate, zero neon)
    fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 200))
    fog.set_actor_label("Redhook_HarbourMist")
    fog.component.set_fog_density(0.015)
    fog.component.set_fog_inscattering_color(unreal.LinearColor(0.08, 0.12, 0.16, 1.0))

    # 4. Filmic PostProcessVolume (desaturated coastal noir + restrained sodium bloom)
    ppv = actor_sub.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
    ppv.set_actor_label("Redhook_NoirPostProcess")
    ppv.set_editor_property("unbound", True)
    ppv_settings = ppv.get_editor_property("settings")
    ppv_settings.set_editor_property("override_bloom_intensity", True)
    ppv_settings.set_editor_property("bloom_intensity", 0.40)
    ppv_settings.set_editor_property("override_vignette_intensity", True)
    ppv_settings.set_editor_property("vignette_intensity", 0.48)
    ppv_settings.set_editor_property("override_color_saturation", True)
    ppv_settings.set_editor_property("color_saturation", unreal.Vector4(0.88, 0.88, 0.88, 1.0))
    ppv.set_editor_property("settings", ppv_settings)

    # 5. Photogrammetry Wet-Asphalt Street Deck & Sidewalks (Hyde meters * 100 -> UE cm)
    cube_mesh = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube")
    asphalt_mat = unreal.EditorAssetLibrary.load_asset("/Game/Materials/Redhook/M_Redhook_WetAsphalt")
    sidewalk_mat = unreal.EditorAssetLibrary.load_asset("/Game/Materials/Redhook/M_Redhook_SidewalkConcrete")

    if cube_mesh:
        road = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(100, 0, -25))
        road.set_actor_label("Redhook_WetAsphalt_Deck")
        road.static_mesh_component.set_static_mesh(cube_mesh)
        road.set_actor_scale3d(unreal.Vector(146.0, 150.0, 0.5))
        if asphalt_mat:
            road.static_mesh_component.set_material(0, asphalt_mat)

        # Raised sidewalks flanking Redhook Central Avenue (UE X = Hyde Z, UE Y = Hyde X)
        for label, loc, scale in [
            ("Sidewalk_Corliss_NW",   unreal.Vector(-2800, -3000, 9), unreal.Vector(44.0, 46.0, 0.18)),
            ("Sidewalk_Ashgrove_SW",  unreal.Vector( 2800, -3000, 9), unreal.Vector(44.0, 46.0, 0.18)),
            ("Sidewalk_Downtown_SE",  unreal.Vector( 2800,  3000, 9), unreal.Vector(44.0, 46.0, 0.18)),
            ("Sidewalk_CuttersRow_S", unreal.Vector( 6500,     0, 9), unreal.Vector(18.0, 108.0, 0.18)),
        ]:
            sw = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, loc)
            sw.set_actor_label(label)
            sw.static_mesh_component.set_static_mesh(cube_mesh)
            sw.set_actor_scale3d(scale)
            if sidewalk_mat:
                sw.static_mesh_component.set_material(0, sidewalk_mat)

    # 6. Place real photogrammetry Cast-Iron Streetlamps + warm sodium PointLights along Redhook Avenue!
    lamp_mesh = find_first_static_mesh("/Game/Models/Redhook/StreetLamp")
    trash_mesh = find_first_static_mesh("/Game/Models/Redhook/TrashBin")
    fence_mesh = find_first_static_mesh("/Game/Models/Redhook/ChainlinkFence")

    for idx, (ue_x, ue_y) in enumerate([(-2200, -780), (-800, -780), (800, -780), (2400, -780), (4200, -780),
                                        (-1400,  780), (1400,  780), (3400,  780)]):
        if lamp_mesh:
            lamp = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(ue_x, ue_y, 18))
            lamp.set_actor_label(f"Redhook_StreetLamp_{idx+1:02d}")
            lamp.static_mesh_component.set_static_mesh(lamp_mesh)
        pt = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(ue_x, ue_y, 480))
        pt.set_actor_label(f"Redhook_SodiumLight_{idx+1:02d}")
        pt.light_component.set_intensity(6500.0)
        pt.light_component.set_light_color(unreal.LinearColor(0.92, 0.58, 0.20, 1.0))
        pt.light_component.set_attenuation_radius(1600.0)

    if trash_mesh:
        for idx, (ue_x, ue_y) in enumerate([(-1100, -820), (1800, -820), (5400, -1800)]):
            tb = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(ue_x, ue_y, 18))
            tb.set_actor_label(f"Redhook_TrashCan_{idx+1:02d}")
            tb.static_mesh_component.set_static_mesh(trash_mesh)

    if fence_mesh:
        for idx, ue_y in enumerate([-1600, -2200, -2800]):
            fn = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(-640, ue_y, 18))
            fn.set_actor_label(f"Redhook_Fence_{idx+1:02d}")
            fn.static_mesh_component.set_static_mesh(fence_mesh)

    # 7. PlayerStart on Redhook Avenue + AHydeWorldDirector bound to C++20 HydeSimCore!
    ps = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-1200, -300, 110), unreal.Rotator(0, 0, 0))
    ps.set_actor_label("Redhook_PlayerStart")

    director_cls = unreal.load_class(None, "/Script/Hyde.HydeWorldDirector")
    if director_cls:
        director = actor_sub.spawn_actor_from_class(director_cls, unreal.Vector(0, 0, 0))
        director.set_actor_label("HydeWorldDirector")

    level_sub.save_current_level()
    unreal.log(f"[Hyde] Created and saved UE 5.9 map: {map_path}")


def main():
    unreal.log("=== Hyde: Redhook UE 5.9 Asset & Level Bootstrap ===")
    import_assets_from_folder(ART_ROOT / "Textures", "/Game/Textures/Redhook", (".png", ".jpg", ".jpeg"))
    import_assets_from_folder(ART_ROOT / "HDRIs", "/Game/HDRIs/Redhook", (".hdr", ".exr"))
    import_assets_from_folder(ART_ROOT / "Models", "/Game/Models/Redhook", (".fbx", ".gltf", ".glb"))

    build_pbr_material("M_Redhook_WetAsphalt", "WetAsphalt", uv_tile=28.0, rain_rough_scale=0.28)
    build_pbr_material("M_Redhook_BrownstoneBrick", "BrownstoneBrick", uv_tile=4.0, rain_rough_scale=0.72)
    build_pbr_material("M_Redhook_Cobblestone", "Cobblestone", uv_tile=8.0, rain_rough_scale=0.30)
    build_pbr_material("M_Redhook_SidewalkConcrete", "SidewalkConcrete", uv_tile=10.0, rain_rough_scale=0.45)
    build_pbr_material("M_Redhook_HarbourTimber", "HarbourTimber", uv_tile=6.0, rain_rough_scale=0.52)

    create_redhook_level()
    unreal.log("=== Hyde: Redhook UE 5.9 Bootstrap Complete! ===")


if __name__ == "__main__":
    main()
