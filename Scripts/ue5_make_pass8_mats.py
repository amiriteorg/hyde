"""
Imports 3 weathered 2K hero textures into /Game/ArtKit/HeroTextures/ and builds ALL
Lumen-calibrated AAA PBR materials under /Game/ArtKit/AAA_Mats/ (Pass 15 — V6 AAA Pack):
  1. M_AAA_SalsSign_Crisp         - Weathered rust-streaked dark green painted steel "SAL'S DINER" fascia
  2. M_AAA_CorlissClock_HQ        - Aged Georgian backlit Roman-numeral clock dial at 21:40
  3. M_AAA_WarmWindowGlow         - Real PurePolygons interior-mapped mullioned warm tungsten window shader
  4. M_AAA_DarkWetCobbles         - Dark rain-soaked charcoal-basalt wet alley cobblestones + raindrop puddle ripples
  5. M_AAA_WetAsphalt_Dark        - Dark grainy Brooklyn wet asphalt with sweeping puddles + raindrop ripples
  6. M_AAA_DarkWetSidewalk        - Dark rain-soaked Brooklyn stone concrete sidewalks & curbs
  7. M_AAA_UVBeam_395nm           - FIXED V-direction volumetric 395nm violet UV beam pouring from flashlight lens
  8. M_AAA_LuminolWipe_Crisp      - Crisp organic rag-wipe electric cyan-blue forensic Luminol streaks
  9. M_AAA_UVWallSplash_Crisp     - Soft cyan Luminol residue splash on lower-left wet alley brick wall
 10. M_AAA_DinerBackWall          - Moody vintage sage-cream diner interior wall
 11. M_AAA_DinerMenuCrisp         - Backlit vintage hanging diner menu panels
 12. M_AAA_CruiserDarkInterior    - Matte dark charcoal interior leather for patrol cruisers
 13. M_AAA_HeroHair_Strands       - Pure MSM_DEFAULT_LIT dark espresso PBR hair for background NPCs
 14. M_AAA_HeroHair_Cards         - Pure MSM_DEFAULT_LIT dark espresso masked HairCards for background NPCs
 15. M_AAA_HeroHair_SilverCards   - Art-directed rain-damp SILVER/PLATINUM wavy Hero HairCards (charcoal roots -> silver tips!)
 16. M_AAA_HeroBeard_SilverStubble- Harmonized dark charcoal-silver stubble for Detective Hero
 17. M_AAA_WetLeather_Killer      - 2K PolyHaven fabric_leather_02 obsidian-navy wet hero coat (SkeletalMesh)
 18. M_AAA_WetLeather_Detective   - 2K PolyHaven fabric_leather_02 charcoal-black wet detective trench (SkeletalMesh)
 19. M_AAA_Georgian_Limestone     - 2K PolyHaven sandstone_blocks_05 wet Neo-Georgian limestone (Portico + Belfry)
 20. M_AAA_DarkBrownstone_Wet     - 2K PolyHaven sandstone_blocks_05 dark wet carved Brooklyn brownstone stoops
 21. M_AAA_Verdigris_Steel        - 2K PolyHaven green_metal_rust weathered patina copper/steel (Diner shutter + Dome)
 22. M_AAA_WroughtIron_Wet        - 2K PolyHaven rusty_metal_04 dark wet wrought iron railings & trim
 23. M_AAA_AlleyBrick_2K          - 2K PolyHaven castle_brick_02_red rain-wet red brick for Sal's Diner alley
 24. M_AAA_AutumnMaple_Foliage    - Two-sided masked ProceduralNaturePack alpha russet/amber autumn maple leaves
 25. M_AAA_WetBark_2K             - Rain-soaked dark maple bark
 26. M_AAA_VehiclePaint_*         - Glossy wet metallic clearcoat car paints (PoliceNavy, PoliceWhite, TaxiYellow, NoirCharcoal, MidnightGreen)
 27. M_AAA_VehicleTailRed / AmberGlow / HeadLED / PendantOpal - Emissive vehicle & diner lamp glass
Run with -AllowCommandletRendering.
"""
import os
import unreal

DEST_MATS = "/Game/ArtKit/AAA_Mats"
DEST_TEX = "/Game/ArtKit/HeroTextures"
SRC_TEX_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroTextures"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def import_tex(filename, asset_name, srgb=True):
    src = os.path.join(SRC_TEX_DIR, filename)
    if not os.path.exists(src):
        unreal.log_warning(f"[HYDE_V6_MATS] Missing source PNG: {src}")
        return None
    task = unreal.AssetImportTask()
    task.filename = src
    task.destination_path = DEST_TEX
    task.destination_name = asset_name
    task.replace_existing = True
    task.automated = True
    task.save = True
    at.import_asset_tasks([task])
    obj = unreal.load_asset(f"{DEST_TEX}/{asset_name}")
    if obj and isinstance(obj, unreal.Texture2D):
        obj.set_editor_property("srgb", srgb)
        eal.save_asset(f"{DEST_TEX}/{asset_name}")
        unreal.log(f"[HYDE_V6_MATS] Imported {DEST_TEX}/{asset_name}")
    return obj


def ensure_tex_settings(path, srgb, comp):
    obj = unreal.load_asset(path)
    if obj and isinstance(obj, unreal.Texture2D):
        changed = False
        if obj.get_editor_property("srgb") != srgb:
            obj.set_editor_property("srgb", srgb)
            changed = True
        if obj.get_editor_property("compression_settings") != comp:
            obj.set_editor_property("compression_settings", comp)
            changed = True
        if changed:
            eal.save_asset(path)
            unreal.log(f"[HYDE_V6_MATS] Fixed texture settings on {path} (srgb={srgb})")
    return obj


def make_mat(name, blend_mode=None, shading_model=None, two_sided=False, skeletal=False, hair=False):
    pkg = f"{DEST_MATS}/{name}"
    m = unreal.load_asset(pkg) if eal.does_asset_exist(pkg) else None
    if m and isinstance(m, unreal.Material):
        mel.delete_all_material_expressions(m)
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
        m.set_editor_property("two_sided", False)
    else:
        fac = unreal.MaterialFactoryNew()
        m = at.create_asset(name, DEST_MATS, unreal.Material, fac)
    if blend_mode is not None:
        m.set_editor_property("blend_mode", blend_mode)
    if shading_model is not None:
        m.set_editor_property("shading_model", shading_model)
    if two_sided:
        m.set_editor_property("two_sided", True)
    if skeletal:
        try:
            m.set_editor_property("used_with_skeletal_mesh", True)
        except Exception:
            pass
    if hair:
        try:
            m.set_editor_property("used_with_hair_strands", True)
        except Exception:
            pass
    return m, pkg


def c_const(m, val, x, y):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(val))
    return n


def c_vec3(m, r, g, b, x, y):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(float(r), float(g), float(b), 1.0))
    return n


def c_mul(m, a, b, x, y, a_out="", b_out=""):
    n = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, x, y)
    mel.connect_material_expressions(a, a_out, n, "A")
    mel.connect_material_expressions(b, b_out, n, "B")
    return n


def c_add(m, a, b, x, y, a_out="", b_out=""):
    n = mel.create_material_expression(m, unreal.MaterialExpressionAdd, x, y)
    mel.connect_material_expressions(a, a_out, n, "A")
    mel.connect_material_expressions(b, b_out, n, "B")
    return n


def c_lerp(m, a, b, alpha, x, y, a_out="", b_out="", alpha_out=""):
    n = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, x, y)
    mel.connect_material_expressions(a, a_out, n, "A")
    mel.connect_material_expressions(b, b_out, n, "B")
    mel.connect_material_expressions(alpha, alpha_out, n, "Alpha")
    return n


def c_tex(m, tex_obj, uv_node, x, y, sampler_type=None):
    s = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, x, y)
    s.set_editor_property("texture", tex_obj)
    if sampler_type is not None:
        s.set_editor_property("sampler_type", sampler_type)
    if uv_node is not None:
        mel.connect_material_expressions(uv_node, "", s, "UVs")
    return s


def finish(m, pkg):
    mel.recompile_material(m)
    eal.save_asset(pkg)
    unreal.log(f"[HYDE_V6_MATS] Built {pkg}")


def build_puddle_ground(name, diff_path, norm_path, tile_u, tile_v, tint_damp, tint_puddle,
                        rough_damp, rough_puddle, puddle_scale=0.0009, norm_flat_puddle=0.84,
                        puddle_levels=5, puddle_bias=0.40, puddle_gain=2.1, with_ripples=True):
    m, pkg = make_mat(name)
    uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -980, -160)
    uv.set_editor_property("u_tiling", float(tile_u))
    uv.set_editor_property("v_tiling", float(tile_v))

    # Broad multi-octave organic rain puddle sheets (ZERO round polka-dot blobs!)
    wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -980, 260)
    noise = mel.create_material_expression(m, unreal.MaterialExpressionNoise, -740, 260)
    noise.set_editor_property("scale", float(puddle_scale))
    noise.set_editor_property("levels", int(puddle_levels))
    noise.set_editor_property("output_min", 0.0)
    noise.set_editor_property("output_max", 1.0)
    mel.connect_material_expressions(wp, "", noise, "Position")
    sub = mel.create_material_expression(m, unreal.MaterialExpressionSubtract, -540, 260)
    mel.connect_material_expressions(noise, "", sub, "A")
    mel.connect_material_expressions(c_const(m, puddle_bias, -740, 380), "", sub, "B")
    mul_p = c_mul(m, sub, c_const(m, puddle_gain, -540, 380), -380, 260)
    puddle_mask = mel.create_material_expression(m, unreal.MaterialExpressionClamp, -220, 260)
    mel.connect_material_expressions(mul_p, "", puddle_mask, "")

    tdiff = unreal.load_asset(diff_path)
    if tdiff:
        sdiff = c_tex(m, tdiff, uv, -680, -240)
        c_damp = c_mul(m, sdiff, c_vec3(m, *tint_damp, -680, -40), -380, -240, a_out="RGB")
        c_pud  = c_mul(m, sdiff, c_vec3(m, *tint_puddle, -680, 80), -380, -100, a_out="RGB")
        base = c_lerp(m, c_damp, c_pud, puddle_mask, -100, -160)
        mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        mel.connect_material_property(c_vec3(m, *tint_damp, -200, -160), "", unreal.MaterialProperty.MP_BASE_COLOR)

    rgh = c_lerp(m, c_const(m, rough_damp, -380, 60), c_const(m, rough_puddle, -380, 140), puddle_mask, -100, 60)
    mel.connect_material_property(rgh, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c_const(m, 0.64, -100, 160), "", unreal.MaterialProperty.MP_SPECULAR)

    tnorm = unreal.load_asset(norm_path)
    if tnorm:
        snorm = c_tex(m, tnorm, uv, -680, 500, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        if with_ripples:
            # Subtle Time-animated raindrop micro-ripples strictly inside puddle sheets!
            t_node = mel.create_material_expression(m, unreal.MaterialExpressionTime, -980, 760)
            t_spd  = c_mul(m, t_node, c_const(m, 1.85, -840, 820), -700, 760)
            r_noise = mel.create_material_expression(m, unreal.MaterialExpressionNoise, -700, 640)
            r_noise.set_editor_property("scale", 0.055)
            r_noise.set_editor_property("levels", 2)
            r_noise.set_editor_property("output_min", 0.0)
            r_noise.set_editor_property("output_max", 6.28)
            mel.connect_material_expressions(wp, "", r_noise, "Position")
            r_phase = c_add(m, r_noise, t_spd, -520, 700)
            r_sin = mel.create_material_expression(m, unreal.MaterialExpressionSine, -380, 700)
            mel.connect_material_expressions(r_phase, "", r_sin, "")
            r_amp = c_mul(m, r_sin, c_const(m, 0.032, -380, 800), -260, 700)
            r_vec = c_mul(m, r_amp, c_vec3(m, 1.0, 0.75, 0.0, -260, 820), -140, 700)
            flat_n = c_add(m, c_vec3(m, 0.0, 0.0, 1.0, -140, 600), r_vec, -20, 660)
        else:
            flat_n = c_vec3(m, 0.0, 0.0, 1.0, -440, 620)
        p_flat = c_mul(m, puddle_mask, c_const(m, norm_flat_puddle, -440, 720), -260, 580)
        blended_n = c_lerp(m, snorm, flat_n, p_flat, 80, 500)
        mel.connect_material_property(blended_n, "", unreal.MaterialProperty.MP_NORMAL)

    finish(m, pkg)


def build_pbr_2k(name, folder, prefix, tile_u=1.0, tile_v=1.0, tint=(1.0, 1.0, 1.0),
                 rough_mul=1.0, rough_min=0.08, rough_max=0.95, metallic_const=None,
                 specular=0.55, skeletal=False, two_sided=False):
    m, pkg = make_mat(name, two_sided=two_sided, skeletal=skeletal)
    uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -860, 0)
    uv.set_editor_property("u_tiling", float(tile_u))
    uv.set_editor_property("v_tiling", float(tile_v))

    td = ensure_tex_settings(f"/Game/ArtKit/PolyHavenTex/{folder}/{prefix}_diff", True, unreal.TextureCompressionSettings.TC_DEFAULT)
    tn = ensure_tex_settings(f"/Game/ArtKit/PolyHavenTex/{folder}/{prefix}_nor_dx", False, unreal.TextureCompressionSettings.TC_NORMALMAP)
    tr = ensure_tex_settings(f"/Game/ArtKit/PolyHavenTex/{folder}/{prefix}_rough", False, unreal.TextureCompressionSettings.TC_MASKS)
    ta = ensure_tex_settings(f"/Game/ArtKit/PolyHavenTex/{folder}/{prefix}_ao", False, unreal.TextureCompressionSettings.TC_MASKS)
    tm = ensure_tex_settings(f"/Game/ArtKit/PolyHavenTex/{folder}/{prefix}_metal", False, unreal.TextureCompressionSettings.TC_MASKS)

    if td:
        sd = c_tex(m, td, uv, -580, -220)
        col = c_mul(m, sd, c_vec3(m, *tint, -580, -40), -280, -180, a_out="RGB")
        if ta:
            sa = c_tex(m, ta, uv, -580, 120, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
            col = c_mul(m, col, sa, -100, -140, b_out="R")
        mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        mel.connect_material_property(c_vec3(m, *tint, -220, -180), "", unreal.MaterialProperty.MP_BASE_COLOR)

    if tr:
        sr = c_tex(m, tr, uv, -580, 280, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        rm = c_mul(m, sr, c_const(m, rough_mul, -360, 340), -240, 280, a_out="R")
        rc = mel.create_material_expression(m, unreal.MaterialExpressionClamp, -100, 280)
        rc.set_editor_property("min_default", float(rough_min))
        rc.set_editor_property("max_default", float(rough_max))
        mel.connect_material_expressions(rm, "", rc, "")
        mel.connect_material_property(rc, "", unreal.MaterialProperty.MP_ROUGHNESS)
    else:
        mel.connect_material_property(c_const(m, rough_min, -100, 280), "", unreal.MaterialProperty.MP_ROUGHNESS)

    if metallic_const is not None:
        mel.connect_material_property(c_const(m, metallic_const, -100, 120), "", unreal.MaterialProperty.MP_METALLIC)
    elif tm:
        sm = c_tex(m, tm, uv, -420, 120, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
        mel.connect_material_property(sm, "R", unreal.MaterialProperty.MP_METALLIC)

    mel.connect_material_property(c_const(m, specular, -100, 200), "", unreal.MaterialProperty.MP_SPECULAR)

    if tn:
        sn = c_tex(m, tn, uv, -580, 480, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_property(sn, "", unreal.MaterialProperty.MP_NORMAL)

    finish(m, pkg)


def build_vehicle_paint(name, rgb, metallic=0.62, roughness=0.09, specular=0.86):
    m, pkg = make_mat(name)
    # Subtle metallic flake + wet rain clearcoat Fresnel shine!
    fres = mel.create_material_expression(m, unreal.MaterialExpressionFresnel, -560, 80)
    try:
        fres.set_editor_property("exponent", 3.2)
    except Exception:
        pass
    base = c_lerp(m, c_vec3(m, *rgb, -560, -180),
                  c_vec3(m, min(1.0, rgb[0] * 1.35 + 0.03), min(1.0, rgb[1] * 1.35 + 0.04), min(1.0, rgb[2] * 1.40 + 0.05), -560, -60),
                  fres, -220, -100)
    mel.connect_material_property(base, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(m, metallic, -220, 40), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c_const(m, specular, -220, 140), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(c_const(m, roughness, -220, 240), "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(m, pkg)


def build():
    t_sals  = import_tex("T_SalsDiner_Sign_Weathered.png", "T_SalsDiner_Sign_Weathered", srgb=True)
    t_clock = import_tex("T_Corliss_ClockFace_HQ.png",     "T_Corliss_ClockFace_HQ",     srgb=True)
    t_lum   = import_tex("T_Luminol_ForensicWipe_HQ.png",  "T_Luminol_ForensicWipe_HQ",  srgb=True)

    # 1. M_AAA_SalsSign_Crisp
    m, pkg = make_mat("M_AAA_SalsSign_Crisp", two_sided=True)
    uv = mel.create_material_expression(m, unreal.MaterialExpressionTextureCoordinate, -520, 0)
    uv.set_editor_property("u_tiling", 1.0)
    uv.set_editor_property("v_tiling", -1.0)
    ts = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -280, 0)
    if t_sals:
        ts.set_editor_property("texture", t_sals)
    mel.connect_material_expressions(uv, "", ts, "UVs")
    mel.connect_material_property(ts, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_mul(m, ts, c_const(m, 0.06, -280, 220), -60, 140, a_out="RGB"), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(c_const(m, 0.42, -60, 280), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c_const(m, 0.35, -60, 380), "", unreal.MaterialProperty.MP_METALLIC)
    finish(m, pkg)

    # 2. M_AAA_CorlissClock_HQ
    mc, cpkg = make_mat("M_AAA_CorlissClock_HQ", two_sided=True)
    cuv = mel.create_material_expression(mc, unreal.MaterialExpressionTextureCoordinate, -520, 0)
    cuv.set_editor_property("u_tiling", 1.0)
    cuv.set_editor_property("v_tiling", -1.0)
    cts = mel.create_material_expression(mc, unreal.MaterialExpressionTextureSample, -280, 0)
    if t_clock:
        cts.set_editor_property("texture", t_clock)
    mel.connect_material_expressions(cuv, "", cts, "UVs")
    mel.connect_material_property(cts, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    cem = c_mul(mc, cts, c_vec3(mc, 0.85, 0.72, 0.48, -280, 200), -60, 120, a_out="RGB")
    mel.connect_material_property(cem, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(c_const(mc, 0.32, -60, 280), "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(mc, cpkg)

    # 3. M_AAA_WarmWindowGlow
    mw, wpkg = make_mat("M_AAA_WarmWindowGlow")
    t_win_depth = unreal.load_asset("/Game/ModularBuildingSet/Textures/window_depth_a")
    t_win_norm  = unreal.load_asset("/Game/ModularBuildingSet/Textures/window_bump_detal_n")
    wuv = mel.create_material_expression(mw, unreal.MaterialExpressionTextureCoordinate, -740, 0)
    if t_win_depth:
        wtd = c_tex(mw, t_win_depth, wuv, -480, -80)
        w_tint = c_vec3(mw, 1.0, 0.56, 0.20, -480, 140)
        w_base = c_mul(mw, wtd, w_tint, -240, -60, a_out="RGB")
        w_add = c_add(mw, w_base, c_vec3(mw, 0.28, 0.14, 0.04, -480, 260), -240, 100)
        w_em = c_mul(mw, w_add, c_const(mw, 1.38, -240, 240), -60, 80)
        mel.connect_material_property(w_base, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(w_em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        wcol = c_vec3(mw, 0.95, 0.55, 0.20, -240, 0)
        mel.connect_material_property(wcol, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c_mul(mw, wcol, c_const(mw, 1.25, -240, 140), -60, 80), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    if t_win_norm:
        wtn = c_tex(mw, t_win_norm, wuv, -480, 420, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_property(wtn, "", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(c_const(mw, 0.08, -60, 280), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c_const(mw, 0.85, -60, 380), "", unreal.MaterialProperty.MP_SPECULAR)
    finish(mw, wpkg)

    # 4-6. Wet Ground Materials WITH Animated Raindrop Puddle Ripples!
    build_puddle_ground(
        "M_AAA_DarkWetCobbles",
        "/Game/Textures/Redhook/Cobblestone/Cobblestone_Diffuse",
        "/Game/Textures/Redhook/Cobblestone/Cobblestone_nor_dx",
        tile_u=5.5, tile_v=12.0,
        tint_damp=(0.064, 0.070, 0.074),
        tint_puddle=(0.030, 0.036, 0.042),
        rough_damp=0.35, rough_puddle=0.042,
        puddle_scale=0.0040, norm_flat_puddle=0.80, with_ripples=True,
    )
    build_puddle_ground(
        "M_AAA_WetAsphalt_Dark",
        "/Game/Textures/Redhook/WetAsphalt/WetAsphalt_Diffuse",
        "/Game/Textures/Redhook/WetAsphalt/WetAsphalt_nor_dx",
        tile_u=16.0, tile_v=16.0,
        tint_damp=(0.090, 0.096, 0.108),
        tint_puddle=(0.042, 0.048, 0.058),
        rough_damp=0.38, rough_puddle=0.045,
        puddle_scale=0.00075, norm_flat_puddle=0.82, puddle_levels=5, puddle_bias=0.38, puddle_gain=1.9, with_ripples=True,
    )
    build_puddle_ground(
        "M_AAA_DarkWetSidewalk",
        "/Game/Textures/Redhook/SidewalkConcrete/SidewalkConcrete_Diffuse",
        "/Game/Textures/Redhook/SidewalkConcrete/SidewalkConcrete_nor_dx",
        tile_u=18.0, tile_v=4.0,
        tint_damp=(0.095, 0.100, 0.108),
        tint_puddle=(0.050, 0.055, 0.064),
        rough_damp=0.42, rough_puddle=0.075,
        puddle_scale=0.0014, norm_flat_puddle=0.78, puddle_levels=4, puddle_bias=0.40, puddle_gain=1.9, with_ripples=False,
    )

    # 7. M_AAA_UVBeam_395nm — FIXED V DIRECTION! (SM_UV_LightBeamCone has V=1.0 at lens, V=0.0 at far open end!)
    mb, bpkg = make_mat("M_AAA_UVBeam_395nm", blend_mode=unreal.BlendMode.BLEND_ADDITIVE,
                        shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    buv = mel.create_material_expression(mb, unreal.MaterialExpressionTextureCoordinate, -920, 0)
    bmask = mel.create_material_expression(mb, unreal.MaterialExpressionComponentMask, -740, 0)
    bmask.set_editor_property("r", False)
    bmask.set_editor_property("g", True)
    bmask.set_editor_property("b", False)
    mel.connect_material_expressions(buv, "", bmask, "")
    # Direct V (1.0 at flashlight lens -> 0.0 at far tip) so beam pours cleanly OUT OF THE TORCH LENS!
    bpow = mel.create_material_expression(mb, unreal.MaterialExpressionPower, -480, 0)
    mel.connect_material_expressions(bmask, "", bpow, "Base")
    mel.connect_material_expressions(c_const(mb, 2.35, -660, 120), "", bpow, "Exp")
    bfres = mel.create_material_expression(mb, unreal.MaterialExpressionFresnel, -620, 260)
    try:
        bfres.set_editor_property("exponent", 1.55)
    except Exception:
        pass
    bedge = mel.create_material_expression(mb, unreal.MaterialExpressionOneMinus, -460, 260)
    mel.connect_material_expressions(bfres, "", bedge, "")
    bepow = mel.create_material_expression(mb, unreal.MaterialExpressionPower, -320, 260)
    mel.connect_material_expressions(bedge, "", bepow, "Base")
    mel.connect_material_expressions(c_const(mb, 1.85, -460, 380), "", bepow, "Exp")
    bfade = c_mul(mb, bpow, bepow, -180, 100)
    bcol = c_vec3(mb, 5.4, 3.2, 24.0, -180, -120)
    mel.connect_material_property(c_mul(mb, bcol, bfade, -20, -20), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(c_mul(mb, bfade, c_const(mb, 0.68, -180, 240), -20, 180), "", unreal.MaterialProperty.MP_OPACITY)
    finish(mb, bpkg)

    # 8. M_AAA_LuminolWipe_Crisp
    ml, lpkg = make_mat("M_AAA_LuminolWipe_Crisp", blend_mode=unreal.BlendMode.BLEND_ADDITIVE,
                        shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    lts = mel.create_material_expression(ml, unreal.MaterialExpressionTextureSample, -560, 0)
    if t_lum:
        lts.set_editor_property("texture", t_lum)
    lcol = c_vec3(ml, 0.42, 2.4, 7.8, -340, -160)
    lem = c_mul(ml, lts, lcol, -100, -40, a_out="RGB")
    mel.connect_material_property(lem, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(c_mul(ml, lts, c_const(ml, 0.92, -340, 220), -100, 160, a_out="A"), "", unreal.MaterialProperty.MP_OPACITY)
    finish(ml, lpkg)

    # 9. M_AAA_UVWallSplash_Crisp
    mu, upkg = make_mat("M_AAA_UVWallSplash_Crisp", blend_mode=unreal.BlendMode.BLEND_ADDITIVE,
                        shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    stex = unreal.load_asset("/Game/ArtKit/Textures/T_SteamPuff")
    uts = mel.create_material_expression(mu, unreal.MaterialExpressionTextureSample, -540, 0)
    if stex:
        uts.set_editor_property("texture", stex)
    uem = c_mul(mu, uts, c_vec3(mu, 0.25, 1.85, 5.4, -540, 180), -180, -20, a_out="A")
    mel.connect_material_property(uem, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(c_mul(mu, uts, c_const(mu, 0.55, -340, 220), -140, 160, a_out="A"), "", unreal.MaterialProperty.MP_OPACITY)
    finish(mu, upkg)

    # 10-12. Diner & Cruiser Interior
    md, dpkg = make_mat("M_AAA_DinerBackWall")
    mel.connect_material_property(c_vec3(md, 0.22, 0.26, 0.23, -220, -40), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_vec3(md, 0.025, 0.036, 0.030, -220, 120), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(c_const(md, 0.45, -220, 260), "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(md, dpkg)

    mm, mpkg = make_mat("M_AAA_DinerMenuCrisp")
    muv = mel.create_material_expression(mm, unreal.MaterialExpressionTextureCoordinate, -740, 0)
    mmask = mel.create_material_expression(mm, unreal.MaterialExpressionComponentMask, -560, 0)
    mmask.set_editor_property("r", False)
    mmask.set_editor_property("g", True)
    mmask.set_editor_property("b", False)
    mel.connect_material_expressions(muv, "", mmask, "")
    mfreq = c_mul(mm, mmask, c_const(mm, 14.0, -560, 140), -400, 20)
    msin = mel.create_material_expression(mm, unreal.MaterialExpressionSine, -260, 20)
    mel.connect_material_expressions(mfreq, "", msin, "")
    mabs = mel.create_material_expression(mm, unreal.MaterialExpressionAbs, -140, 20)
    mel.connect_material_expressions(msin, "", mabs, "")
    mcol = c_lerp(mm, c_vec3(mm, 0.14, 0.18, 0.16, -320, -200), c_vec3(mm, 0.56, 0.60, 0.50, -320, -80), mabs, -20, -80)
    mel.connect_material_property(mcol, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_mul(mm, mcol, c_const(mm, 0.72, -140, 180), 80, 60), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(c_const(mm, 0.35, 80, 220), "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(mm, mpkg)

    mci, cipkg = make_mat("M_AAA_CruiserDarkInterior")
    mel.connect_material_property(c_vec3(mci, 0.018, 0.020, 0.024, -220, -40), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(mci, 0.78, -220, 140), "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(mci, cipkg)

    # 13-16. HAIR SHADERS:
    #   - NPCs/Witnesses/Officer: Deep dark espresso brown (M_AAA_HeroHair_Strands & M_AAA_HeroHair_Cards)
    #   - Protagonist (Killer & Detective): USER-REQUESTED ART-DIRECTED RAIN-DAMP SILVER/PLATINUM HAIR!
    t_cov  = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Textures/Hair/Hair_M_SideSweptFringe_Cards/Hair_M_SideSweptFringe_CardsAtlas_Coverage")
    t_attr = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Textures/Hair/Hair_M_SideSweptFringe_Cards/Hair_M_SideSweptFringe_CardsAtlas_Attribute")
    t_tan  = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Textures/Hair/Hair_M_SideSweptFringe_Cards/Hair_M_SideSweptFringe_CardsAtlas_Tangent")

    mhs, hspkg = make_mat("M_AAA_HeroHair_Strands", shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, skeletal=True, hair=True)
    mel.connect_material_property(c_vec3(mhs, 0.018, 0.011, 0.008, -220, -80), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(mhs, 0.0, -220, 40), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c_const(mhs, 0.24, -220, 140), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(c_const(mhs, 0.44, -220, 240), "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(mhs, hspkg)

    mhc, hcpkg = make_mat("M_AAA_HeroHair_Cards", blend_mode=unreal.BlendMode.BLEND_MASKED,
                          shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, skeletal=True, hair=True)
    try:
        mhc.set_editor_property("opacity_mask_clip_value", 0.25)
    except Exception:
        pass
    if t_attr:
        sa = c_tex(mhc, t_attr, None, -520, -120)
        hcol = c_lerp(mhc, c_vec3(mhc, 0.010, 0.006, 0.004, -520, -280), c_vec3(mhc, 0.036, 0.022, 0.014, -520, -180), sa, -180, -140, alpha_out="R")
        mel.connect_material_property(hcol, "", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        mel.connect_material_property(c_vec3(mhc, 0.018, 0.011, 0.008, -220, -120), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(mhc, 0.0, -220, 20), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c_const(mhc, 0.28, -220, 120), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(c_const(mhc, 0.40, -220, 220), "", unreal.MaterialProperty.MP_ROUGHNESS)
    if t_tan:
        stan = c_tex(mhc, t_tan, None, -520, 40)
        mel.connect_material_property(stan, "RGB", unreal.MaterialProperty.MP_NORMAL)
    if t_cov:
        scov = c_tex(mhc, t_cov, None, -520, 260)
        mel.connect_material_property(scov, "R", unreal.MaterialProperty.MP_OPACITY_MASK)
    finish(mhc, hcpkg)

    # 15. M_AAA_HeroHair_SilverCards — Calibrated rain-damp STEEL-SILVER wavy hair (rich strand contrast, ZERO white blowout!)
    msil, spkg = make_mat("M_AAA_HeroHair_SilverCards", blend_mode=unreal.BlendMode.BLEND_MASKED,
                          shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, skeletal=True, hair=True)
    try:
        msil.set_editor_property("opacity_mask_clip_value", 0.24)
    except Exception:
        pass
    if t_attr:
        sa = c_tex(msil, t_attr, None, -560, -140)
        scol = c_lerp(msil, c_vec3(msil, 0.055, 0.062, 0.078, -560, -300), c_vec3(msil, 0.36, 0.40, 0.46, -560, -200), sa, -200, -160, alpha_out="R")
        hfres = mel.create_material_expression(msil, unreal.MaterialExpressionFresnel, -560, -20)
        try:
            hfres.set_editor_property("exponent", 4.0)
        except Exception:
            pass
        scol_wet = c_lerp(msil, scol, c_vec3(msil, 0.48, 0.52, 0.58, -340, -20), hfres, -40, -140)
        mel.connect_material_property(scol_wet, "", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        mel.connect_material_property(c_vec3(msil, 0.28, 0.32, 0.38, -220, -120), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(msil, 0.04, -200, 20), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c_const(msil, 0.36, -200, 120), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(c_const(msil, 0.38, -200, 220), "", unreal.MaterialProperty.MP_ROUGHNESS)
    if t_tan:
        stan = c_tex(msil, t_tan, None, -560, 100)
        mel.connect_material_property(stan, "RGB", unreal.MaterialProperty.MP_NORMAL)
    if t_cov:
        scov = c_tex(msil, t_cov, None, -560, 280)
        mel.connect_material_property(scov, "R", unreal.MaterialProperty.MP_OPACITY_MASK)
    finish(msil, spkg)

    # 16. M_AAA_HeroBeard_SilverStubble — Salt-and-pepper dark ash stubble harmonizing with silver hair
    msb, sbpkg = make_mat("M_AAA_HeroBeard_SilverStubble", shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, skeletal=True, hair=True)
    mel.connect_material_property(c_vec3(msb, 0.075, 0.080, 0.095, -220, -80), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(msb, 0.0, -220, 40), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c_const(msb, 0.26, -220, 140), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(c_const(msb, 0.48, -220, 240), "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(msb, sbpkg)

    # 17-23. 2K POLYHAVEN PBR HERO MATERIALS (High-grain Wet Leather Coats, Limestone, Brownstone, Verdigris, Iron, 2K Brick!)
    build_pbr_2k("M_AAA_WetLeather_Killer", "fabric_leather_02", "fabric_leather_02",
                 tile_u=9.5, tile_v=9.5, tint=(0.032, 0.048, 0.085),
                 rough_mul=0.66, rough_min=0.26, rough_max=0.48, metallic_const=0.05, specular=0.52, skeletal=True)
    build_pbr_2k("M_AAA_WetLeather_Detective", "fabric_leather_02", "fabric_leather_02",
                 tile_u=9.5, tile_v=9.5, tint=(0.016, 0.018, 0.022),
                 rough_mul=0.72, rough_min=0.30, rough_max=0.56, metallic_const=0.04, specular=0.44, skeletal=True)
    build_pbr_2k("M_AAA_Georgian_Limestone", "sandstone_blocks_05", "sandstone_blocks_05",
                 tile_u=2.2, tile_v=2.2, tint=(0.44, 0.41, 0.38),
                 rough_mul=0.82, rough_min=0.35, rough_max=0.82, metallic_const=0.0, specular=0.46)
    build_pbr_2k("M_AAA_DarkBrownstone_Wet", "sandstone_blocks_05", "sandstone_blocks_05",
                 tile_u=2.0, tile_v=2.0, tint=(0.14, 0.105, 0.088),
                 rough_mul=0.68, rough_min=0.24, rough_max=0.68, metallic_const=0.0, specular=0.52)
    build_pbr_2k("M_AAA_Verdigris_Steel", "green_metal_rust", "green_metal_rust",
                 tile_u=2.5, tile_v=2.5, tint=(0.55, 0.62, 0.56),
                 rough_mul=0.78, rough_min=0.28, rough_max=0.78, metallic_const=0.58, specular=0.58)
    build_pbr_2k("M_AAA_WroughtIron_Wet", "rusty_metal_04", "rusty_metal_04",
                 tile_u=2.0, tile_v=2.0, tint=(0.055, 0.060, 0.068),
                 rough_mul=0.55, rough_min=0.22, rough_max=0.48, metallic_const=0.82, specular=0.65)
    build_pbr_2k("M_AAA_AlleyBrick_2K", "castle_brick_02_red", "castle_brick_02_red",
                 tile_u=2.2, tile_v=2.2, tint=(0.44, 0.36, 0.32),
                 rough_mul=0.68, rough_min=0.22, rough_max=0.72, metallic_const=0.0, specular=0.54)

    # 24. M_AAA_AutumnMaple_Foliage — Crisp alpha-cutout russet/amber autumn maple leaves (ZERO boxy blobs!)
    mf, fpkg = make_mat("M_AAA_AutumnMaple_Foliage", blend_mode=unreal.BlendMode.BLEND_MASKED,
                        shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True)
    try:
        mf.set_editor_property("opacity_mask_clip_value", 0.36)
    except Exception:
        pass
    t_leaf_bsm = unreal.load_asset("/Game/ProceduralNaturePack/Textures/leaves_tree_bsm")
    t_leaf_nrm = unreal.load_asset("/Game/ProceduralNaturePack/Textures/leaves_tree_nrm")
    fwp = mel.create_material_expression(mf, unreal.MaterialExpressionWorldPosition, -860, -240)
    fnoise = mel.create_material_expression(mf, unreal.MaterialExpressionNoise, -640, -240)
    fnoise.set_editor_property("scale", 0.008)
    fnoise.set_editor_property("levels", 3)
    fnoise.set_editor_property("output_min", 0.0)
    fnoise.set_editor_property("output_max", 1.0)
    mel.connect_material_expressions(fwp, "", fnoise, "Position")
    autumn_col = c_lerp(mf, c_vec3(mf, 0.24, 0.055, 0.012, -560, -400), c_vec3(mf, 0.62, 0.23, 0.032, -560, -320), fnoise, -280, -240)
    if t_leaf_bsm:
        sl = c_tex(mf, t_leaf_bsm, None, -560, 0)
        # Tint real textured leaf venation with rich autumn russet-amber palette!
        l_base = c_mul(mf, sl, autumn_col, -80, -140, a_out="RGB")
        mel.connect_material_property(l_base, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c_mul(mf, l_base, c_const(mf, 0.075, -200, 120), 60, 20), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.connect_material_property(sl, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    else:
        mel.connect_material_property(autumn_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if t_leaf_nrm:
        sln = c_tex(mf, t_leaf_nrm, None, -560, 220, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_property(sln, "", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(c_const(mf, 0.34, -80, 180), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c_const(mf, 0.42, -80, 260), "", unreal.MaterialProperty.MP_SPECULAR)
    finish(mf, fpkg)

    # 25. M_AAA_WetBark_2K
    mbk, bkpkg = make_mat("M_AAA_WetBark_2K")
    t_bk_d = unreal.load_asset("/Game/ProceduralNaturePack/Textures/tree_bark_01_bsm-1")
    t_bk_n = unreal.load_asset("/Game/ProceduralNaturePack/Textures/tree_bark_01_nrm")
    if t_bk_d:
        sbk = c_tex(mbk, t_bk_d, None, -460, -60)
        mel.connect_material_property(c_mul(mbk, sbk, c_vec3(mbk, 0.24, 0.22, 0.20, -460, 120), -180, -40, a_out="RGB"), "", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        mel.connect_material_property(c_vec3(mbk, 0.05, 0.045, 0.04, -180, -40), "", unreal.MaterialProperty.MP_BASE_COLOR)
    if t_bk_n:
        sbkn = c_tex(mbk, t_bk_n, None, -460, 260, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_property(sbkn, "", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(c_const(mbk, 0.44, -180, 180), "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(mbk, bkpkg)

    # 26. GLOSSY WET METALLIC VEHICLE PAINTS + EMISSIVE TAILLIGHTS / HEADLIGHTS / DINER PENDANT OPAL
    build_vehicle_paint("M_AAA_VehiclePaint_PoliceNavy",    (0.010, 0.020, 0.045), metallic=0.64, roughness=0.085, specular=0.88)
    build_vehicle_paint("M_AAA_VehiclePaint_PoliceWhite",   (0.58,  0.61,  0.66),  metallic=0.16, roughness=0.095, specular=0.86)
    build_vehicle_paint("M_AAA_VehiclePaint_TaxiYellow",    (0.64,  0.38,  0.022), metallic=0.28, roughness=0.12,  specular=0.82)
    build_vehicle_paint("M_AAA_VehiclePaint_NoirCharcoal",  (0.028, 0.032, 0.040), metallic=0.68, roughness=0.08,  specular=0.88)
    build_vehicle_paint("M_AAA_VehiclePaint_MidnightGreen", (0.015, 0.036, 0.028), metallic=0.65, roughness=0.088, specular=0.86)

    for em_name, base_rgb, em_rgb, rgh in [
        ("M_AAA_VehicleTailRed",    (0.55, 0.01, 0.01), (14.5, 0.42, 0.22), 0.08),
        ("M_AAA_VehicleAmberGlow",  (0.60, 0.22, 0.01), (8.2,  3.1,  0.18), 0.10),
        ("M_AAA_VehicleHeadLED",    (0.95, 0.92, 0.85), (26.0, 22.0, 16.0), 0.05),
        ("M_AAA_PendantOpalGlow",   (0.95, 0.82, 0.56), (4.6,  3.2,  1.65), 0.18),
    ]:
        me, epkg = make_mat(em_name)
        mel.connect_material_property(c_vec3(me, *base_rgb, -240, -80), "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c_vec3(me, *em_rgb,   -240,  60), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.connect_material_property(c_const(me, rgh,      -240, 200), "", unreal.MaterialProperty.MP_ROUGHNESS)
        finish(me, epkg)

    # 27. M_AAA_VehicleGlass_DarkTint — Smoked rain-gloss automotive privacy glass (ZERO peach/orange window glow!)
    mvg, vgpkg = make_mat("M_AAA_VehicleGlass_DarkTint")
    mel.connect_material_property(c_vec3(mvg, 0.008, 0.011, 0.016, -240, -80), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(mvg, 0.24, -240, 40), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c_const(mvg, 0.92, -240, 140), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(c_const(mvg, 0.045, -240, 240), "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(mvg, vgpkg)

    # 28. M_AAA_WetFallenLeaves — Deep rich wet russet-chestnut fallen autumn leaves along wet Brooklyn curbs
    mwl, wlpkg = make_mat("M_AAA_WetFallenLeaves", two_sided=True)
    lwp = mel.create_material_expression(mwl, unreal.MaterialExpressionWorldPosition, -740, -120)
    lnoise = mel.create_material_expression(mwl, unreal.MaterialExpressionNoise, -520, -120)
    lnoise.set_editor_property("scale", 0.045)
    lnoise.set_editor_property("levels", 3)
    lnoise.set_editor_property("output_min", 0.0)
    lnoise.set_editor_property("output_max", 1.0)
    mel.connect_material_expressions(lwp, "", lnoise, "Position")
    lcol = c_lerp(mwl, c_vec3(mwl, 0.075, 0.024, 0.008, -460, -280), c_vec3(mwl, 0.22, 0.072, 0.015, -460, -180), lnoise, -180, -120)
    mel.connect_material_property(lcol, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(mwl, 0.30, -180, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c_const(mwl, 0.30, -180, 140), "", unreal.MaterialProperty.MP_SPECULAR)
    finish(mwl, wlpkg)

    # 29. M_AAA_WetBloodPool — Realistic organic dark wet crimson forensic blood pool (ZERO square/emissive tile!)
    mbp, bppkg = make_mat("M_AAA_WetBloodPool", blend_mode=unreal.BlendMode.BLEND_TRANSLUCENT,
                          shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True)
    bp_tex = unreal.load_asset("/Game/ArtKit/Textures/T_SteamPuff")
    if bp_tex:
        sbp = c_tex(mbp, bp_tex, None, -540, 120)
        # Sharpen soft radial cloud into organic irregular wet pool silhouette!
        bp_pow = mel.create_material_expression(mbp, unreal.MaterialExpressionPower, -320, 160)
        mel.connect_material_expressions(sbp, "A", bp_pow, "Base")
        mel.connect_material_expressions(c_const(mbp, 0.75, -500, 260), "", bp_pow, "Exp")
        bp_mul = c_mul(mbp, bp_pow, c_const(mbp, 1.85, -320, 280), -160, 160)
        bp_clmp = mel.create_material_expression(mbp, unreal.MaterialExpressionClamp, -20, 160)
        bp_clmp.set_editor_property("min_default", 0.0)
        bp_clmp.set_editor_property("max_default", 0.92)
        mel.connect_material_expressions(bp_mul, "", bp_clmp, "")
        mel.connect_material_property(bp_clmp, "", unreal.MaterialProperty.MP_OPACITY)
    else:
        mel.connect_material_property(c_const(mbp, 0.85, -160, 160), "", unreal.MaterialProperty.MP_OPACITY)
    mel.connect_material_property(c_vec3(mbp, 0.048, 0.0025, 0.0035, -240, -140), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(mbp, 0.05, -240, -20), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c_const(mbp, 0.88, -240, 60), "", unreal.MaterialProperty.MP_SPECULAR)
    finish(mbp, bppkg)

    # Lock CitySampleCrowd MPC_HairColor so background crowd pedestrians stay natural dark brown
    mpc = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Materials/MetaHuman/MPC_HairColor")
    if mpc:
        try:
            params = list(mpc.get_editor_property("scalar_parameters"))
            for sp in params:
                pname = str(sp.get_editor_property("parameter_name"))
                if pname in ("MelaninMin", "MelaninMax", "MelaninValue"):
                    sp.set_editor_property("default_value", 0.94)
                elif pname in ("RednessMin", "RednessMax", "RednessValue"):
                    sp.set_editor_property("default_value", 0.08)
            mpc.set_editor_property("scalar_parameters", params)
            eal.save_asset("/Game/CitySampleCrowd/Character/Shared/Materials/MetaHuman/MPC_HairColor")
            unreal.log("[HYDE_V6_MATS] Locked MPC_HairColor Melanin=0.94")
        except Exception as e:
            unreal.log_warning(f"[HYDE_V6_MATS] MPC_HairColor edit note: {e}")


if __name__ == "__main__":
    build()
