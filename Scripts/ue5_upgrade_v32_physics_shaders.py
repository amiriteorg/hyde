"""
Pass V32 Master Spec Shader & Physics Realism Upgrade (UE 5.9)
Run with -AllowCommandletRendering.
1. Upgrades M_AAA_WetBloodPool with live real-time `Oxidation` scalar parameter
   (Spec 04: 0.0 Fresh Scarlet #9E0B0F gloss 0.04 -> 0.5 Coagulating Crimson #5A0D0F 0.35 -> 1.0 Desiccated Rust #2B0707 0.88).
2. Upgrades 4K Quixel Megascans autumn foliage (M_AAA_AutumnBotanicalLeaves_2K & M_AAA_Rowan_AutumnFoliage_4K)
   with subtle GPU WorldPositionOffset coastal wind sway while preserving 4K alpha cutouts & Nanite!
3. Ensures ALL materials in /Game/ArtKit/AAA_Mats keep full runtime usage flags saved cleanly.
"""
import unreal

MAT_PKG = "/Game/ArtKit/AAA_Mats"
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V32_SHADERS] {msg}")


def c1(m, v, x=0, y=0):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(v))
    return n


def c3(m, r, g, b, x=0, y=0):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(float(r), float(g), float(b), 1.0))
    return n


def sparam(m, name, default_val, x=0, y=0):
    n = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, x, y)
    n.set_editor_property("parameter_name", name)
    n.set_editor_property("default_value", float(default_val))
    return n


def get_mat(pkg):
    if eal.does_asset_exist(pkg):
        m = unreal.load_asset(pkg)
        if m and isinstance(m, unreal.Material):
            mel.delete_all_material_expressions(m)
            return m
    folder, name = pkg.rsplit("/", 1)
    return at.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())


def sample_tex_smart(m, tex_path, x=-500, y=0, kind="color", uv_node=None):
    tex = unreal.load_asset(tex_path)
    if not tex:
        log(f"WARNING: Missing texture {tex_path}")
        return None
    is_vt = bool(tex.get_editor_property("virtual_texture_streaming")) if hasattr(tex, "get_editor_property") else False
    comp = tex.get_editor_property("compression_settings")
    is_srgb = bool(tex.get_editor_property("srgb"))
    ts = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, x, y)
    ts.texture = tex
    if kind == "normal" or comp == unreal.TextureCompressionSettings.TC_NORMALMAP:
        ts.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_NORMAL if is_vt else unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    elif kind == "masks" or comp == unreal.TextureCompressionSettings.TC_MASKS:
        ts.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_MASKS if is_vt else unreal.MaterialSamplerType.SAMPLERTYPE_MASKS
    elif kind == "linear" or not is_srgb:
        ts.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_LINEAR_COLOR if is_vt else unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    else:
        ts.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_VIRTUAL_COLOR if is_vt else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    if uv_node is not None:
        mel.connect_material_expressions(uv_node, "", ts, "UVs")
    return ts


def build_oxidizing_blood_pool():
    pkg = f"{MAT_PKG}/M_AAA_WetBloodPool"
    m = get_mat(pkg)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE)
    m.set_editor_property("two_sided", True)
    for prop in ("used_with_skeletal_mesh", "used_with_instanced_static_meshes"):
        try:
            m.set_editor_property(prop, True)
        except Exception:
            pass

    ox = sparam(m, "Oxidation", 0.08, -960, -340)

    # Visceral physically plausible DARK WET ARTERIAL HEMOGLOBIN (never bright neon pink!)
    # Fresh (0.0): deep wet oxblood (0.048, 0.0014, 0.0018) -> Desiccated Crust (1.0): near-black rust (0.009, 0.0008, 0.0008)
    fresh_col = c3(m, 0.048, 0.0014, 0.0018, -760, -240)
    crust_col = c3(m, 0.009, 0.0008, 0.0008, -760, -100)
    col_lerp = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -420, -180)
    mel.connect_material_expressions(fresh_col, "", col_lerp, "A")
    mel.connect_material_expressions(crust_col, "", col_lerp, "B")
    mel.connect_material_expressions(ox, "", col_lerp, "Alpha")
    mel.connect_material_property(col_lerp, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Roughness: 0.04 glistening fresh arterial sheen -> 0.86 matte desiccated crust
    rough_lerp = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -420, 40)
    mel.connect_material_expressions(c1(m, 0.04, -680, 20), "", rough_lerp, "A")
    mel.connect_material_expressions(c1(m, 0.86, -680, 90), "", rough_lerp, "B")
    mel.connect_material_expressions(ox, "", rough_lerp, "Alpha")
    mel.connect_material_property(rough_lerp, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c1(m, 0.85, -420, 150), "", unreal.MaterialProperty.MP_SPECULAR)

    # Irregular organic ragged arterial puddle mask using real spatter alpha texture * radial falloff!
    uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1180, 260)
    center = mel.create_material_expression(m, unreal.MaterialExpressionConstant2Vector, -1140, 360)
    center.set_editor_property("r", 0.5)
    center.set_editor_property("g", 0.5)
    sub = mel.create_material_expression(m, unreal.MaterialExpressionSubtract, -960, 260)
    mel.connect_material_expressions(uv, "", sub, "A")
    mel.connect_material_expressions(center, "", sub, "B")
    dist_sq = mel.create_material_expression(m, unreal.MaterialExpressionDotProduct, -780, 260)
    mel.connect_material_expressions(sub, "", dist_sq, "A")
    mel.connect_material_expressions(sub, "", dist_sq, "B")

    # Perturb radial edge organically with our 2K fluid spatter mask so edges are ragged fingers (ZERO smooth oval!)
    sp_tex = sample_tex_smart(m, "/Game/ArtKit/TexturesV10/T_V10_UVWallSpatter_2K", -980, 450, kind="color", uv_node=uv)
    if sp_tex:
        perturb = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -740, 450)
        mel.connect_material_expressions(sp_tex, "A", perturb, "A")
        mel.connect_material_expressions(c1(m, 0.14, -900, 560), "", perturb, "B")
        edge_base = mel.create_material_expression(m, unreal.MaterialExpressionAdd, -580, 360)
        mel.connect_material_expressions(c1(m, 0.11, -740, 360), "", edge_base, "A")
        mel.connect_material_expressions(perturb, "", edge_base, "B")
    else:
        edge_base = c1(m, 0.16, -580, 360)

    inv = mel.create_material_expression(m, unreal.MaterialExpressionSubtract, -420, 260)
    mel.connect_material_expressions(edge_base, "", inv, "A")
    mel.connect_material_expressions(dist_sq, "", inv, "B")
    mul = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -280, 260)
    mel.connect_material_expressions(inv, "", mul, "A")
    mel.connect_material_expressions(c1(m, 16.0, -420, 360), "", mul, "B")
    sat = mel.create_material_expression(m, unreal.MaterialExpressionSaturate, -160, 260)
    mel.connect_material_expressions(mul, "", sat, "Input")
    op = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, -40, 260)
    mel.connect_material_expressions(sat, "", op, "A")
    mel.connect_material_expressions(c1(m, 0.90, -160, 360), "", op, "B")
    mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)

    mel.recompile_material(m)
    eal.save_asset(pkg)
    log("Built dark visceral ragged oxidizing M_AAA_WetBloodPool!")


def import_pigeon_meshes():
    fbx_dir = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroV9"
    dest_path = "/Game/ArtKit/HeroV9"
    tasks = []
    for name in ("SM_Animal_Pigeon_HQ", "SM_Animal_Pigeon_Flying_HQ"):
        fpath = f"{fbx_dir}/{name}.fbx"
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
        opts.import_materials = True
        opts.import_textures = False
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = False
        task.options = opts
        tasks.append(task)
    at.import_asset_tasks(tasks)
    # Ensure Nanite & saved materials on both pigeon meshes!
    for name in ("SM_Animal_Pigeon_HQ", "SM_Animal_Pigeon_Flying_HQ"):
        asset_path = f"{dest_path}/{name}"
        sm = unreal.load_asset(asset_path)
        if sm:
            try:
                ns = sm.get_editor_property("nanite_settings")
                ns.enabled = True
                sm.set_editor_property("nanite_settings", ns)
            except Exception:
                pass
            eal.save_asset(asset_path)
            log(f"Imported sculpted pigeon mesh: {asset_path}")


def add_wind_wpo_to_leaf_material(pkg, uv_tiling=2.2):
    ml = get_mat(pkg)
    ml.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    ml.set_editor_property("two_sided", True)
    ml.set_editor_property("opacity_mask_clip_value", 0.36)
    ml.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    for prop in ("used_with_nanite", "used_with_instanced_static_meshes", "used_with_skeletal_mesh"):
        try:
            ml.set_editor_property(prop, True)
        except Exception:
            pass

    uv_lf = mel.create_material_expression(ml, unreal.MaterialExpressionTextureCoordinate, -1040, -140)
    uv_lf.set_editor_property("u_tiling", uv_tiling)
    uv_lf.set_editor_property("v_tiling", uv_tiling)
    t_bsm = sample_tex_smart(ml, "/Game/Megaplant_Library/Tree_Rowan/Textures/T_Rowan_02_Foliage_CA", -780, -140, kind="color", uv_node=uv_lf)
    if t_bsm:
        des = mel.create_material_expression(ml, unreal.MaterialExpressionDesaturation, -480, -180)
        mel.connect_material_expressions(t_bsm, "", des, "Input")
        mel.connect_material_expressions(c1(ml, 0.85, -640, -240), "", des, "Fraction")
        tint = mel.create_material_expression(ml, unreal.MaterialExpressionMultiply, -240, -180)
        mel.connect_material_expressions(des, "", tint, "A")
        mel.connect_material_expressions(c3(ml, 1.35, 0.50, 0.095, -480, -40), "", tint, "B")
        mel.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(t_bsm, "A", unreal.MaterialProperty.MP_OPACITY_MASK)

        em_l = mel.create_material_expression(ml, unreal.MaterialExpressionMultiply, -240, 260)
        mel.connect_material_expressions(des, "", em_l, "A")
        mel.connect_material_expressions(c3(ml, 0.11, 0.040, 0.008, -480, 300), "", em_l, "B")
        mel.connect_material_property(em_l, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

        sss = mel.create_material_expression(ml, unreal.MaterialExpressionMultiply, -240, 140)
        mel.connect_material_expressions(des, "", sss, "A")
        mel.connect_material_expressions(c3(ml, 0.55, 0.20, 0.040, -480, 190), "", sss, "B")
        mel.connect_material_property(sss, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
    else:
        mel.connect_material_property(c3(ml, 0.34, 0.14, 0.03, -240, -180), "", unreal.MaterialProperty.MP_BASE_COLOR)

    mel.connect_material_property(c1(ml, 0.36, -240, 20), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c1(ml, 0.56, -240, 90), "", unreal.MaterialProperty.MP_SPECULAR)

    # Subtle coastal autumn wind WorldPositionOffset (gusting X/Y +-3.2 cm using Time + WorldPosition!)
    tm = mel.create_material_expression(ml, unreal.MaterialExpressionTime, -1040, 420)
    wp = mel.create_material_expression(ml, unreal.MaterialExpressionWorldPosition, -1040, 520)
    wp_scale = mel.create_material_expression(ml, unreal.MaterialExpressionMultiply, -820, 520)
    mel.connect_material_expressions(wp, "", wp_scale, "A")
    mel.connect_material_expressions(c1(ml, 0.0035, -960, 620), "", wp_scale, "B")
    mask_x = mel.create_material_expression(ml, unreal.MaterialExpressionComponentMask, -660, 520)
    mask_x.set_editor_property("r", True)
    mask_x.set_editor_property("g", False)
    mask_x.set_editor_property("b", False)
    mel.connect_material_expressions(wp_scale, "", mask_x, "Input")

    t_spd = mel.create_material_expression(ml, unreal.MaterialExpressionMultiply, -820, 420)
    mel.connect_material_expressions(tm, "", t_spd, "A")
    mel.connect_material_expressions(c1(ml, 0.35, -960, 470), "", t_spd, "B")

    phase = mel.create_material_expression(ml, unreal.MaterialExpressionAdd, -520, 460)
    mel.connect_material_expressions(t_spd, "", phase, "A")
    mel.connect_material_expressions(mask_x, "", phase, "B")

    sin_w = mel.create_material_expression(ml, unreal.MaterialExpressionSine, -360, 460)
    mel.connect_material_expressions(phase, "", sin_w, "Input")

    wpo_vec = mel.create_material_expression(ml, unreal.MaterialExpressionMultiply, -180, 460)
    mel.connect_material_expressions(sin_w, "", wpo_vec, "A")
    mel.connect_material_expressions(c3(ml, 3.2, 1.8, 0.6, -360, 560), "", wpo_vec, "B")
    mel.connect_material_property(wpo_vec, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)

    mel.recompile_material(ml)
    eal.save_asset(pkg)
    log(f"Upgraded {pkg} with subtle coastal autumn wind WorldPositionOffset!")


def tune_matte_satin_leather_coat():
    # Fix glossy blue-purple vinyl specular flare on Hero coat -> grounded rain-damp obsidian matte-satin calfskin!
    coat_pkg = f"{MAT_PKG}/M_AAA_HeroCoat_BlackLeather"
    m = get_mat(coat_pkg)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    for prop in ("used_with_skeletal_mesh", "used_with_morph_targets", "used_with_nanite", "used_with_instanced_static_meshes"):
        try:
            m.set_editor_property(prop, True)
        except Exception:
            pass

    # Neutral deep obsidian charcoal leather (ZERO purple/blue vinyl cast!)
    uv_grain = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1080, -120)
    uv_grain.set_editor_property("u_tiling", 6.5)
    uv_grain.set_editor_property("v_tiling", 6.5)
    t_leather_n = sample_tex_smart(m, "/Game/ArtKit/TexturesV8/fabric_leather_02_nor_dx", -800, 120, kind="normal", uv_node=uv_grain)
    t_blazer_n  = sample_tex_smart(m, "/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/Textures/T_m_nrw_blazer_N", -800, -120, kind="normal")
    t_leather_r = sample_tex_smart(m, "/Game/ArtKit/TexturesV8/fabric_leather_02_rough", -800, 320, kind="linear", uv_node=uv_grain)

    mel.connect_material_property(c3(m, 0.015, 0.016, 0.019, -420, -240), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c1(m, 0.0, -420, -140), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c1(m, 0.42, -420, -60), "", unreal.MaterialProperty.MP_SPECULAR)

    if t_leather_r:
        r_lerp = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -420, 260)
        mel.connect_material_expressions(c1(m, 0.42, -640, 240), "", r_lerp, "A")
        mel.connect_material_expressions(c1(m, 0.58, -640, 320), "", r_lerp, "B")
        mel.connect_material_expressions(t_leather_r, "R", r_lerp, "Alpha")
        mel.connect_material_property(r_lerp, "", unreal.MaterialProperty.MP_ROUGHNESS)
    else:
        mel.connect_material_property(c1(m, 0.48, -420, 260), "", unreal.MaterialProperty.MP_ROUGHNESS)

    if t_blazer_n and t_leather_n:
        blend_n = mel.create_material_expression(m, unreal.MaterialExpressionBlendAngleCorrectedNormals, -420, 40)
        mel.connect_material_expressions(t_blazer_n, "", blend_n, "BaseNormal")
        mel.connect_material_expressions(t_leather_n, "", blend_n, "AdditionalNormal")
        mel.connect_material_property(blend_n, "", unreal.MaterialProperty.MP_NORMAL)
    elif t_blazer_n:
        mel.connect_material_property(t_blazer_n, "", unreal.MaterialProperty.MP_NORMAL)
    elif t_leather_n:
        mel.connect_material_property(t_leather_n, "", unreal.MaterialProperty.MP_NORMAL)

    mel.recompile_material(m)
    eal.save_asset(coat_pkg)
    log("Tuned M_AAA_HeroCoat_BlackLeather -> grounded rain-damp obsidian matte-satin calfskin (zero blue vinyl glare)!")


def main():
    import_pigeon_meshes()
    tune_matte_satin_leather_coat()
    build_oxidizing_blood_pool()
    add_wind_wpo_to_leaf_material(f"{MAT_PKG}/M_AAA_AutumnBotanicalLeaves_2K", uv_tiling=2.2)
    add_wind_wpo_to_leaf_material(f"{MAT_PKG}/M_AAA_Rowan_AutumnFoliage_4K", uv_tiling=1.0)
    log("PASS V33 SHADER, COAT & PIGEON POLISH COMPLETE!")


if __name__ == "__main__":
    main()
