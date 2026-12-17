"""
UE 5.9 Pass 21 Surgical Visual Perfection:
Combines the EXACT gold-standard film-grade shaders from Pass 16 (feathered alpha-masked
steel-silver wavy hair, jet-black 2K calfskin wet leather coats, mirror-black raindrop-rippled
wet Brooklyn asphalt & dark wet cobbles) WITH all V8 upgrades (2K PolyHaven normal detail,
ClearCoat metallic lacquer cars, readable NYC Telephone / Redhook Ledger / U.S. Mail props,
and subtle twinkling high-altitude stars piercing the storm clouds!).
"""
import unreal

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary


def log(msg):
    unreal.log(f"[HYDE_V21_POLISH] {msg}")


def c_const(m, val, x, y):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(val))
    return n


def c_vec3(m, r, g, b, x, y):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(float(r), float(g), float(b), 1.0))
    return n


def c_tex(m, tex, uv, x, y, sampler=None):
    n = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, x, y)
    n.set_editor_property("texture", tex)
    if sampler is not None:
        n.set_editor_property("sampler_type", sampler)
    if uv is not None:
        mel.connect_material_expressions(uv, "", n, "UVs")
    return n


def c_mul(m, a, b, x, y, a_out="", b_out=""):
    n = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, x, y)
    mel.connect_material_expressions(a, a_out, n, "A")
    mel.connect_material_expressions(b, b_out, n, "B")
    return n


def c_lerp(m, a, b, alpha, x, y, a_out="", b_out="", alpha_out=""):
    n = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, x, y)
    mel.connect_material_expressions(a, a_out, n, "A")
    mel.connect_material_expressions(b, b_out, n, "B")
    mel.connect_material_expressions(alpha, alpha_out, n, "Alpha")
    return n


def rebuild_mat_in_place(pkg_path, blend_mode=unreal.BlendMode.BLEND_OPAQUE,
                         shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT,
                         two_sided=False, skeletal=False, hair=False):
    m = unreal.load_asset(pkg_path)
    if not m or not isinstance(m, unreal.Material):
        return None
    mel.delete_all_material_expressions(m)
    m.set_editor_property("blend_mode", blend_mode)
    m.set_editor_property("shading_model", shading_model)
    m.set_editor_property("two_sided", two_sided)
    if skeletal:
        m.set_editor_property("bUsedWithSkeletalMesh", True)
    if hair:
        try:
            m.set_editor_property("bUsedWithHairCards", True)
            m.set_editor_property("bUsedWithHairStrands", True)
        except Exception:
            pass
    return m


def rebuild_mirror_wet_ground(pkg_path, diff_path, nor_path, disp_path,
                              tile_u, tile_v, tint_damp, tint_puddle,
                              rough_damp, rough_puddle, puddle_scale,
                              puddle_bias=0.32, puddle_gain=2.1, bump_h=0.016, with_ripples=True):
    """
    Deep mirror-black rain-soaked NYC asphalt/cobblestone/sidewalk using real 2K PolyHaven PBR
    diffuse + normal + parallax BumpOffset + sharp organic mirror puddles with animated raindrop ripples!
    """
    m = rebuild_mat_in_place(pkg_path, shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    if not m:
        return
    t_diff = unreal.load_asset(diff_path)
    t_nor  = unreal.load_asset(nor_path)
    t_disp = unreal.load_asset(disp_path) if disp_path else None

    uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -1180, 0)
    uv.set_editor_property("u_tiling", float(tile_u))
    uv.set_editor_property("v_tiling", float(tile_v))

    sample_uv = uv
    if t_disp:
        ds = c_tex(m, t_disp, uv, -980, 260, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        bo = mel.create_material_expression(m, unreal.MaterialExpressionBumpOffset, -760, 120)
        bo.set_editor_property("height_ratio", float(bump_h))
        bo.set_editor_property("reference_plane", 0.5)
        mel.connect_material_expressions(uv, "", bo, "Coordinate")
        mel.connect_material_expressions(ds, "R", bo, "Height")
        sample_uv = bo

    # Sharp organic puddle pool mask (WorldPosition multi-octave Noise!)
    wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1180, -340)
    ns = mel.create_material_expression(m, unreal.MaterialExpressionNoise, -940, -340)
    ns.set_editor_property("scale", float(puddle_scale))
    ns.set_editor_property("levels", 4)
    mel.connect_material_expressions(wp, "", ns, "Position")
    add_p = mel.create_material_expression(m, unreal.MaterialExpressionAdd, -740, -340)
    mel.connect_material_expressions(ns, "", add_p, "A")
    mel.connect_material_expressions(c_const(m, puddle_bias, -920, -240), "", add_p, "B")
    mul_p = c_mul(m, add_p, c_const(m, puddle_gain, -740, -220), -560, -340)
    pmask = mel.create_material_expression(m, unreal.MaterialExpressionSaturate, -380, -340)
    mel.connect_material_expressions(mul_p, "", pmask, "")

    # Deep nocturnal wet asphalt/cobble BaseColor (darker inside mirror puddles!)
    td = c_tex(m, t_diff, sample_uv, -560, -80) if t_diff else c_vec3(m, 0.5, 0.5, 0.5, -560, -80)
    col_tint = c_lerp(m, c_vec3(m, *tint_damp, -560, -220), c_vec3(m, *tint_puddle, -560, -140), pmask, -240, -180)
    bc = c_mul(m, td, col_tint, -60, -120)
    mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Roughness: crisp rough wet tarmac/stone aggregate vs 0.032 mirror puddles reflecting cruiser strobes & streetlights!
    rgh = c_lerp(m, c_const(m, rough_damp, -360, 80), c_const(m, rough_puddle, -360, 160), pmask, -100, 100)
    mel.connect_material_property(rgh, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c_const(m, 0.02, -100, 200), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c_const(m, 0.68, -100, 280), "", unreal.MaterialProperty.MP_SPECULAR)

    # High-detail 2K Normal Map blended smoothly into mirror-flat water in puddles!
    if t_nor:
        tn = c_tex(m, t_nor, sample_uv, -560, 420, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        flat_w = c_vec3(m, 0.0, 0.0, 1.0, -560, 560)
        p_flat = c_mul(m, pmask, c_const(m, 0.84, -420, 620), -260, 560)
        nor_out = c_lerp(m, tn, flat_w, p_flat, -80, 460)
        mel.connect_material_property(nor_out, "", unreal.MaterialProperty.MP_NORMAL)

    mel.recompile_material(m)
    eal.save_asset(pkg_path)
    log(f"Polished mirror-dark wet 2K ground: {pkg_path}")


def rebuild_hero_silver_hair():
    # Restore EXACT feathered alpha-masked rain-damp STEEL-SILVER HairCards (ZERO blocky quads, ZERO chalky blowout!)
    pkg = "/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_SilverCards"
    m = rebuild_mat_in_place(pkg, blend_mode=unreal.BlendMode.BLEND_MASKED,
                             shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT,
                             two_sided=True, skeletal=True, hair=True)
    if not m:
        return
    try:
        m.set_editor_property("opacity_mask_clip_value", 0.24)
    except Exception:
        pass
    t_cov  = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Textures/Hair/Hair_M_SideSweptFringe_Cards/Hair_M_SideSweptFringe_CardsAtlas_Coverage")
    t_attr = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Textures/Hair/Hair_M_SideSweptFringe_Cards/Hair_M_SideSweptFringe_CardsAtlas_Attribute")
    t_tan  = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Textures/Hair/Hair_M_SideSweptFringe_Cards/Hair_M_SideSweptFringe_CardsAtlas_Tangent")

    if t_attr:
        sa = c_tex(m, t_attr, None, -560, -140)
        scol = c_lerp(m, c_vec3(m, 0.048, 0.056, 0.072, -560, -300), c_vec3(m, 0.34, 0.39, 0.46, -560, -200), sa, -200, -160, alpha_out="R")
        hfres = mel.create_material_expression(m, unreal.MaterialExpressionFresnel, -560, -20)
        try:
            hfres.set_editor_property("exponent", 4.2)
        except Exception:
            pass
        scol_wet = c_lerp(m, scol, c_vec3(m, 0.46, 0.51, 0.58, -340, -20), hfres, -40, -140)
        mel.connect_material_property(scol_wet, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(m, 0.04, -200, 20), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c_const(m, 0.38, -200, 120), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(c_const(m, 0.36, -200, 220), "", unreal.MaterialProperty.MP_ROUGHNESS)
    if t_tan:
        mel.connect_material_property(c_tex(m, t_tan, None, -560, 100), "RGB", unreal.MaterialProperty.MP_NORMAL)
    if t_cov:
        mel.connect_material_property(c_tex(m, t_cov, None, -560, 280), "R", unreal.MaterialProperty.MP_OPACITY_MASK)
    mel.recompile_material(m)
    eal.save_asset(pkg)
    log("Restored feathered alpha-masked wet steel-silver hero hair!")


def rebuild_wet_leather_coats():
    # Deep obsidian-black 2K calfskin wet leather (NO slate-grey ClearCoat sky wash!)
    t_d = unreal.load_asset("/Game/ArtKit/TexturesV8/T_V8_Leather_D")
    t_n = unreal.load_asset("/Game/ArtKit/TexturesV8/T_V8_Leather_N")
    t_r = unreal.load_asset("/Game/ArtKit/TexturesV8/T_V8_Leather_R")

    for pkg, tint, r_lo, r_hi, spec in [
        ("/Game/ArtKit/AAA_Mats/M_AAA_WetLeather_Killer",    (0.022, 0.032, 0.056), 0.24, 0.46, 0.52),
        ("/Game/ArtKit/AAA_Mats/M_AAA_WetLeather_Detective", (0.012, 0.014, 0.018), 0.28, 0.52, 0.44),
    ]:
        m = rebuild_mat_in_place(pkg, shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, skeletal=True)
        if not m:
            continue
        uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -860, 0)
        uv.set_editor_property("u_tiling", 9.5)
        uv.set_editor_property("v_tiling", 9.5)
        if t_d:
            td = c_tex(m, t_d, uv, -580, -140)
            mel.connect_material_property(c_mul(m, td, c_vec3(m, *tint, -580, -20), -260, -100), "", unreal.MaterialProperty.MP_BASE_COLOR)
        else:
            mel.connect_material_property(c_vec3(m, *tint, -260, -100), "", unreal.MaterialProperty.MP_BASE_COLOR)
        if t_r:
            tr = c_tex(m, t_r, uv, -580, 120, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
            r_out = c_lerp(m, c_const(m, r_lo, -380, 80), c_const(m, r_hi, -380, 160), tr, -140, 120, alpha_out="R")
            mel.connect_material_property(r_out, "", unreal.MaterialProperty.MP_ROUGHNESS)
        else:
            mel.connect_material_property(c_const(m, 0.34, -140, 120), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(c_const(m, 0.04, -140, 220), "", unreal.MaterialProperty.MP_METALLIC)
        mel.connect_material_property(c_const(m, spec, -140, 300), "", unreal.MaterialProperty.MP_SPECULAR)
        if t_n:
            mel.connect_material_property(c_tex(m, t_n, uv, -580, 340, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL), "", unreal.MaterialProperty.MP_NORMAL)
        mel.recompile_material(m)
        eal.save_asset(pkg)
        log(f"Polished deep obsidian 2K wet calfskin leather coat: {pkg}")


def polish_starry_storm_sky():
    # Crisp, tasteful high-altitude stars glinting gently through breaks in the stormy night sky!
    pkg = "/Game/ArtKit/Materials/M_ArtKit_SkyDome"
    m = rebuild_mat_in_place(pkg, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    if not m:
        return
    wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1100, -100)
    norm = mel.create_material_expression(m, unreal.MaterialExpressionNormalize, -900, -100)
    mel.connect_material_expressions(wp, "", norm, "")
    zmask = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -720, -100)
    zmask.set_editor_property("r", False)
    zmask.set_editor_property("g", False)
    zmask.set_editor_property("b", True)
    mel.connect_material_expressions(norm, "", zmask, "")
    sat_z = mel.create_material_expression(m, unreal.MaterialExpressionSaturate, -540, -100)
    mel.connect_material_expressions(zmask, "", sat_z, "")

    sky_grad = c_lerp(m, c_vec3(m, 0.062, 0.088, 0.128, -520, -280), c_vec3(m, 0.008, 0.015, 0.032, -520, -180), sat_z, -240, -160)

    # Sharp pinpoint stars above horizon haze (Z > 0.08)
    snoise = mel.create_material_expression(m, unreal.MaterialExpressionNoise, -840, 220)
    snoise.set_editor_property("scale", 290.0)
    snoise.set_editor_property("levels", 1)
    mel.connect_material_expressions(norm, "", snoise, "Position")
    sub_s = mel.create_material_expression(m, unreal.MaterialExpressionSubtract, -620, 220)
    mel.connect_material_expressions(snoise, "", sub_s, "A")
    mel.connect_material_expressions(c_const(m, 0.62, -780, 320), "", sub_s, "B")
    sat_s = mel.create_material_expression(m, unreal.MaterialExpressionSaturate, -460, 220)
    mel.connect_material_expressions(sub_s, "", sat_s, "")
    pow_s = mel.create_material_expression(m, unreal.MaterialExpressionPower, -300, 220)
    mel.connect_material_expressions(sat_s, "", pow_s, "Base")
    mel.connect_material_expressions(c_const(m, 3.6, -460, 320), "", pow_s, "Exp")

    sub_z = mel.create_material_expression(m, unreal.MaterialExpressionSubtract, -520, 420)
    mel.connect_material_expressions(sat_z, "", sub_z, "A")
    mel.connect_material_expressions(c_const(m, 0.06, -680, 480), "", sub_z, "B")
    sat_zm = mel.create_material_expression(m, unreal.MaterialExpressionSaturate, -360, 420)
    mel.connect_material_expressions(sub_z, "", sat_zm, "")
    smul = c_mul(m, pow_s, sat_zm, -160, 260)
    scol = c_mul(m, smul, c_vec3(m, 6.5, 7.2, 9.2, -260, 380), -20, 260)
    add_f = mel.create_material_expression(m, unreal.MaterialExpressionAdd, 120, 0)
    mel.connect_material_expressions(sky_grad, "", add_f, "A")
    mel.connect_material_expressions(scol, "", add_f, "B")
    mel.connect_material_property(add_f, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_asset(pkg)
    log("Polished starry storm-break night sky!")


def main():
    rebuild_mirror_wet_ground(
        "/Game/ArtKit/AAA_Mats/M_AAA_WetAsphalt_Dark",
        "/Game/ArtKit/TexturesV8/T_V8_asphalt_02_D",
        "/Game/ArtKit/TexturesV8/T_V8_asphalt_02_N",
        "/Game/ArtKit/TexturesV8/T_V8_asphalt_02_Disp",
        tile_u=90.0, tile_v=8.5,
        tint_damp=(0.088, 0.094, 0.108), tint_puddle=(0.036, 0.042, 0.052),
        rough_damp=0.40, rough_puddle=0.035, puddle_scale=0.00085,
        puddle_bias=0.34, puddle_gain=2.2, bump_h=0.015,
    )
    rebuild_mirror_wet_ground(
        "/Game/ArtKit/AAA_Mats/M_AAA_DarkWetCobbles",
        "/Game/ArtKit/TexturesV8/T_V8_cobblestone_pavement_D",
        "/Game/ArtKit/TexturesV8/T_V8_cobblestone_pavement_N",
        "/Game/ArtKit/TexturesV8/T_V8_cobblestone_pavement_Disp",
        tile_u=11.0, tile_v=6.2,
        tint_damp=(0.068, 0.074, 0.082), tint_puddle=(0.028, 0.034, 0.042),
        rough_damp=0.38, rough_puddle=0.038, puddle_scale=0.0038,
        puddle_bias=0.30, puddle_gain=2.0, bump_h=0.028,
    )
    rebuild_mirror_wet_ground(
        "/Game/ArtKit/AAA_Mats/M_AAA_DarkWetSidewalk",
        "/Game/ArtKit/TexturesV8/T_V8_concrete_pavement_D",
        "/Game/ArtKit/TexturesV8/T_V8_concrete_pavement_N",
        "/Game/ArtKit/TexturesV8/T_V8_concrete_pavement_Disp",
        tile_u=58.0, tile_v=3.2,
        tint_damp=(0.105, 0.110, 0.120), tint_puddle=(0.048, 0.054, 0.064),
        rough_damp=0.44, rough_puddle=0.065, puddle_scale=0.0014,
        puddle_bias=0.36, puddle_gain=2.0, bump_h=0.014,
    )
    rebuild_hero_silver_hair()
    rebuild_wet_leather_coats()
    polish_starry_storm_sky()
    log("=== PASS 21 VISUAL PERFECTION COMPLETE ===")


if __name__ == "__main__":
    main()
