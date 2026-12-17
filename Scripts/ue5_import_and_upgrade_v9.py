"""
Pass V9 Master Import + Hero Artwork Fidelity Shader Pipeline for UE 5.9
Imports all 14 2K V9 PBR textures (/Game/ArtKit/TexturesV9/) and all 11 Blender 5.3.1
Hero FBX meshes (/Game/ArtKit/HeroV9/), enables Nanite on opaque hero meshes,
compiles all photorealistic Hero Art A & B materials, and binds default slot materials
directly onto every V9 StaticMesh!
"""
import os
import unreal

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()

TEX_SRC = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroV9Tex"
MESH_SRC = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroV9Meshes"
TEX_PKG = "/Game/ArtKit/TexturesV9"
MESH_PKG = "/Game/ArtKit/HeroV9"
MAT_PKG = "/Game/ArtKit/AAA_Mats"


def log(msg):
    unreal.log(f"[HYDE_V9_IMPORT] {msg}")


def c1(m, v, x=0, y=0):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(v))
    return n


def c3(m, r, g, b, x=0, y=0):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(float(r), float(g), float(b), 1.0))
    return n


def get_mat(pkg):
    if eal.does_asset_exist(pkg):
        m = unreal.load_asset(pkg)
        if m and isinstance(m, unreal.Material):
            mel.delete_all_material_expressions(m)
            return m
    folder, name = pkg.rsplit("/", 1)
    return at.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())


def import_all_textures():
    linear_names = {"T_V9_PuddleMask_2K"}
    tasks = []
    for fname in sorted(os.listdir(TEX_SRC)):
        if not fname.endswith(".png"):
            continue
        name = fname[:-4]
        t = unreal.AssetImportTask()
        t.filename = os.path.join(TEX_SRC, fname)
        t.destination_path = TEX_PKG
        t.destination_name = name
        t.replace_existing = True
        t.automated = True
        t.save = True
        tasks.append(t)
    at.import_asset_tasks(tasks)

    for fname in sorted(os.listdir(TEX_SRC)):
        if not fname.endswith(".png"):
            continue
        name = fname[:-4]
        pkg = f"{TEX_PKG}/{name}"
        tex = unreal.load_asset(pkg)
        if tex:
            is_lin = name in linear_names
            tex.set_editor_property("srgb", not is_lin)
            tex.set_editor_property("never_stream", True)
            eal.save_asset(pkg)
    log(f"Imported {len(tasks)} V9 2K textures to {TEX_PKG}")


def import_all_meshes():
    tasks = []
    for fname in sorted(os.listdir(MESH_SRC)):
        if not fname.endswith(".fbx"):
            continue
        name = fname[:-4]
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_textures = False
        opts.import_materials = False
        opts.import_as_skeletal = False
        opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = False
        opts.static_mesh_import_data.convert_scene = True
        opts.static_mesh_import_data.force_front_x_axis = False
        t = unreal.AssetImportTask()
        t.filename = os.path.join(MESH_SRC, fname)
        t.destination_path = MESH_PKG
        t.destination_name = name
        t.replace_existing = True
        t.automated = True
        t.save = True
        t.options = opts
        tasks.append(t)
    at.import_asset_tasks(tasks)
    log(f"Imported {len(tasks)} V9 Blender Hero meshes to {MESH_PKG}")


def tex_sample(m, pkg, x=-500, y=0, linear=False, uv_node=None):
    tex = unreal.load_asset(pkg)
    if not tex:
        log(f"WARNING: Missing texture {pkg}")
        return None
    ts = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, x, y)
    ts.texture = tex
    if linear:
        ts.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    if uv_node is not None:
        mel.connect_material_expressions(uv_node, "", ts, "UVs")
    return ts


def build_hero_materials():
    # -----------------------------------------------------------------------
    # 1. PURE WET STEEL-SILVER FEATHERED HERO HAIR (ZERO PURPLE TINT!)
    # -----------------------------------------------------------------------
    hair_pkg = f"{MAT_PKG}/M_AAA_HeroHair_SilverCards"
    t_cov = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Hair/Hair_M_SideSweptFringe/Textures/Hair_M_SideSweptFringe_CardsAtlas_Coverage")
    t_att = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Hair/Hair_M_SideSweptFringe/Textures/Hair_M_SideSweptFringe_CardsAtlas_Attribute")
    t_tan = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Hair/Hair_M_SideSweptFringe/Textures/Hair_M_SideSweptFringe_CardsAtlas_Tangent")
    if t_cov and t_att:
        mh = get_mat(hair_pkg)
        mh.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        mh.set_editor_property("two_sided", True)
        mh.set_editor_property("opacity_mask_clip_value", 0.30)
        sc = mel.create_material_expression(mh, unreal.MaterialExpressionTextureSample, -620, 260)
        sc.texture = t_cov
        mel.connect_material_property(sc, "R", unreal.MaterialProperty.MP_OPACITY_MASK)

        sa = mel.create_material_expression(mh, unreal.MaterialExpressionTextureSample, -780, -140)
        sa.texture = t_att
        lerp_c = mel.create_material_expression(mh, unreal.MaterialExpressionLinearInterpolate, -320, -140)
        # Rich wet charcoal-pewter roots -> damp steel-silver tips (ZERO icy-blue or white glow blowout!)
        mel.connect_material_expressions(c3(mh, 0.042, 0.044, 0.046, -620, -240), "", lerp_c, "A")
        mel.connect_material_expressions(c3(mh, 0.34,  0.35,  0.37,  -620, -40),  "", lerp_c, "B")
        mel.connect_material_expressions(sa, "G", lerp_c, "Alpha")
        mel.connect_material_property(lerp_c, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c1(mh, 0.28, -260, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(c1(mh, 0.55, -260, 120), "", unreal.MaterialProperty.MP_SPECULAR)
        if t_tan:
            st = mel.create_material_expression(mh, unreal.MaterialExpressionTextureSample, -520, 420)
            st.texture = t_tan
            mel.connect_material_property(st, "", unreal.MaterialProperty.MP_NORMAL)
        mel.recompile_material(mh)
        eal.save_asset(hair_pkg)
        log("Upgraded M_AAA_HeroHair_SilverCards (pure rain-damp steel-silver, zero purple cast!)")

    # -----------------------------------------------------------------------
    # 2. WET CALFSKIN LEATHER TRENCH COAT (2K Grain + Subtle Coastal Rim Sheen!)
    # -----------------------------------------------------------------------
    coat_pkg = f"{MAT_PKG}/M_AAA_HeroCoat_BlackLeather"
    mc = get_mat(coat_pkg)
    mc.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    tc_c = mel.create_material_expression(mc, unreal.MaterialExpressionTextureCoordinate, -920, 0)
    tc_c.set_editor_property("u_tiling", 4.5)
    tc_c.set_editor_property("v_tiling", 4.5)
    # Use EXACT 2K PolyHaven calfskin leather textures!
    t_lc_n = unreal.load_asset("/Game/ArtKit/PolyHavenTex/fabric_leather_02/fabric_leather_02_nor_dx")
    t_lc_r = unreal.load_asset("/Game/ArtKit/PolyHavenTex/fabric_leather_02/fabric_leather_02_rough")
    # Rich rain-soaked midnight black leather base + subtle Fresnel shoulder rim catch
    fres = mel.create_material_expression(mc, unreal.MaterialExpressionFresnel, -560, -240)
    fres.set_editor_property("exponent", 3.6)
    fres_mul = mel.create_material_expression(mc, unreal.MaterialExpressionMultiply, -340, -220)
    mel.connect_material_expressions(fres, "", fres_mul, "A")
    mel.connect_material_expressions(c3(mc, 0.032, 0.038, 0.048, -560, -140), "", fres_mul, "B")
    base_add = mel.create_material_expression(mc, unreal.MaterialExpressionAdd, -140, -180)
    mel.connect_material_expressions(c3(mc, 0.011, 0.012, 0.015, -360, -340), "", base_add, "A")
    mel.connect_material_expressions(fres_mul, "", base_add, "B")
    mel.connect_material_property(base_add, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c1(mc, 0.06, -200, -40), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c1(mc, 0.82, -200, 30), "", unreal.MaterialProperty.MP_SPECULAR)
    if t_lc_r:
        sr = mel.create_material_expression(mc, unreal.MaterialExpressionTextureSample, -660, 120)
        sr.texture = t_lc_r
        lerp_r = mel.create_material_expression(mc, unreal.MaterialExpressionLinearInterpolate, -320, 120)
        mel.connect_material_expressions(c1(mc, 0.14, -520, 80), "", lerp_r, "A")
        mel.connect_material_expressions(c1(mc, 0.34, -520, 180), "", lerp_r, "B")
        mel.connect_material_expressions(sr, "R", lerp_r, "Alpha")
        mel.connect_material_property(lerp_r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    else:
        mel.connect_material_property(c1(mc, 0.22, -200, 120), "", unreal.MaterialProperty.MP_ROUGHNESS)
    if t_lc_n:
        sn = mel.create_material_expression(mc, unreal.MaterialExpressionTextureSample, -640, 320)
        sn.texture = t_lc_n
        sn.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
        mel.connect_material_expressions(tc_c, "", sn, "UVs")
        mel.connect_material_property(sn, "", unreal.MaterialProperty.MP_NORMAL)
    mel.recompile_material(mc)
    eal.save_asset(coat_pkg)

    # -----------------------------------------------------------------------
    # 3. MIRROR-BLACK RAIN-SOAKED BROOKLYN WET ASPHALT WITH 5-OCTAVE PUDDLES & RIPPLES!
    # Uses proven WetAsphalt_Diffuse + WetAsphalt_nor_dx + TextureCoordinate(16,16) + 5-octave Noise puddles!
    # -----------------------------------------------------------------------
    asp_pkg = f"{MAT_PKG}/M_AAA_WetAsphalt_Dark"
    ma = get_mat(asp_pkg)
    wp = mel.create_material_expression(ma, unreal.MaterialExpressionWorldPosition, -1260, 120)
    uv_detail = mel.create_material_expression(ma, unreal.MaterialExpressionTextureCoordinate, -980, -240)
    uv_detail.set_editor_property("u_tiling", 16.0)
    uv_detail.set_editor_property("v_tiling", 16.0)

    # 5-octave world-space organic puddle sheets (ZERO repeating bands!)
    p_noise = mel.create_material_expression(ma, unreal.MaterialExpressionNoise, -920, 120)
    p_noise.set_editor_property("scale", 0.00095)
    p_noise.set_editor_property("levels", 5)
    p_noise.set_editor_property("output_min", 0.0)
    p_noise.set_editor_property("output_max", 1.0)
    mel.connect_material_expressions(wp, "", p_noise, "Position")
    p_sub = mel.create_material_expression(ma, unreal.MaterialExpressionSubtract, -720, 120)
    mel.connect_material_expressions(p_noise, "", p_sub, "A")
    mel.connect_material_expressions(c1(ma, 0.40, -900, 220), "", p_sub, "B")
    p_mul = mel.create_material_expression(ma, unreal.MaterialExpressionMultiply, -560, 120)
    mel.connect_material_expressions(p_sub, "", p_mul, "A")
    mel.connect_material_expressions(c1(ma, 2.2, -720, 220), "", p_mul, "B")
    puddle_mask = mel.create_material_expression(ma, unreal.MaterialExpressionClamp, -400, 120)
    mel.connect_material_expressions(p_mul, "", puddle_mask, "")

    t_asp_d = unreal.load_asset("/Game/Textures/Redhook/WetAsphalt/WetAsphalt_Diffuse")
    t_asp_n = unreal.load_asset("/Game/Textures/Redhook/WetAsphalt/WetAsphalt_nor_dx")
    if t_asp_d:
        sd = mel.create_material_expression(ma, unreal.MaterialExpressionTextureSample, -660, -280)
        sd.texture = t_asp_d
        mel.connect_material_expressions(uv_detail, "", sd, "UVs")
        damp_col = mel.create_material_expression(ma, unreal.MaterialExpressionMultiply, -400, -300)
        mel.connect_material_expressions(sd, "", damp_col, "A")
        mel.connect_material_expressions(c3(ma, 0.075, 0.082, 0.095, -620, -140), "", damp_col, "B")
        pud_col = mel.create_material_expression(ma, unreal.MaterialExpressionMultiply, -400, -160)
        mel.connect_material_expressions(sd, "", pud_col, "A")
        mel.connect_material_expressions(c3(ma, 0.025, 0.030, 0.038, -620, -40), "", pud_col, "B")
        col_lerp = mel.create_material_expression(ma, unreal.MaterialExpressionLinearInterpolate, -140, -220)
        mel.connect_material_expressions(damp_col, "", col_lerp, "A")
        mel.connect_material_expressions(pud_col, "", col_lerp, "B")
        mel.connect_material_expressions(puddle_mask, "", col_lerp, "Alpha")
        mel.connect_material_property(col_lerp, "", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        mel.connect_material_property(c3(ma, 0.025, 0.028, 0.034, -220, -220), "", unreal.MaterialProperty.MP_BASE_COLOR)

    rgh_lerp = mel.create_material_expression(ma, unreal.MaterialExpressionLinearInterpolate, -140, 20)
    mel.connect_material_expressions(c1(ma, 0.34, -360, -20), "", rgh_lerp, "A")
    mel.connect_material_expressions(c1(ma, 0.042, -360, 60), "", rgh_lerp, "B")
    mel.connect_material_expressions(puddle_mask, "", rgh_lerp, "Alpha")
    mel.connect_material_property(rgh_lerp, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c1(ma, 0.68, -140, 120), "", unreal.MaterialProperty.MP_SPECULAR)

    if t_asp_n:
        sn = mel.create_material_expression(ma, unreal.MaterialExpressionTextureSample, -660, 340)
        sn.texture = t_asp_n
        sn.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
        mel.connect_material_expressions(uv_detail, "", sn, "UVs")
        # Time-animated micro raindrop ripples inside puddles!
        t_node = mel.create_material_expression(ma, unreal.MaterialExpressionTime, -980, 560)
        t_spd = mel.create_material_expression(ma, unreal.MaterialExpressionMultiply, -800, 560)
        mel.connect_material_expressions(t_node, "", t_spd, "A")
        mel.connect_material_expressions(c1(ma, 1.9, -960, 640), "", t_spd, "B")
        r_noise = mel.create_material_expression(ma, unreal.MaterialExpressionNoise, -800, 440)
        r_noise.set_editor_property("scale", 0.055); r_noise.set_editor_property("levels", 2)
        r_noise.set_editor_property("output_min", 0.0); r_noise.set_editor_property("output_max", 6.28)
        mel.connect_material_expressions(wp, "", r_noise, "Position")
        r_ph = mel.create_material_expression(ma, unreal.MaterialExpressionAdd, -620, 500)
        mel.connect_material_expressions(r_noise, "", r_ph, "A"); mel.connect_material_expressions(t_spd, "", r_ph, "B")
        r_sin = mel.create_material_expression(ma, unreal.MaterialExpressionSine, -480, 500)
        mel.connect_material_expressions(r_ph, "", r_sin, "")
        r_amp = mel.create_material_expression(ma, unreal.MaterialExpressionMultiply, -340, 500)
        mel.connect_material_expressions(r_sin, "", r_amp, "A"); mel.connect_material_expressions(c3(ma, 0.032, 0.024, 0.0, -480, 600), "", r_amp, "B")
        flat_n = mel.create_material_expression(ma, unreal.MaterialExpressionAdd, -200, 500)
        mel.connect_material_expressions(c3(ma, 0.0, 0.0, 1.0, -340, 620), "", flat_n, "A"); mel.connect_material_expressions(r_amp, "", flat_n, "B")
        p_flat = mel.create_material_expression(ma, unreal.MaterialExpressionMultiply, -280, 320)
        mel.connect_material_expressions(puddle_mask, "", p_flat, "A"); mel.connect_material_expressions(c1(ma, 0.86, -440, 340), "", p_flat, "B")
        nrm_lerp = mel.create_material_expression(ma, unreal.MaterialExpressionLinearInterpolate, -40, 360)
        mel.connect_material_expressions(sn, "", nrm_lerp, "A")
        mel.connect_material_expressions(flat_n, "", nrm_lerp, "B")
        mel.connect_material_expressions(p_flat, "", nrm_lerp, "Alpha")
        mel.connect_material_property(nrm_lerp, "", unreal.MaterialProperty.MP_NORMAL)
    mel.recompile_material(ma)
    eal.save_asset(asp_pkg)
    log("Upgraded M_AAA_WetAsphalt_Dark with mirror-black 5-octave puddles & raindrop ripples!")

    # -----------------------------------------------------------------------
    # 4. WEATHERED FADED BROOKLYN ROAD PAINT (NON-NEON!)
    # -----------------------------------------------------------------------
    for pkg, rgb in [
        (f"{MAT_PKG}/M_AAA_YellowLanePaint", (0.28, 0.21, 0.04)),
        (f"{MAT_PKG}/M_AAA_CrosswalkPaint",  (0.32, 0.33, 0.34)),
    ]:
        mp = get_mat(pkg)
        mel.connect_material_property(c3(mp, *rgb, -240, -60), "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c1(mp, 0.38, -240, 60), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.recompile_material(mp)
        eal.save_asset(pkg)

    # -----------------------------------------------------------------------
    # 5. PHOTOGRAPHIC BROOKLYN MULLIONED INTERIOR ROOM WINDOWS (HERO ART A!)
    # -----------------------------------------------------------------------
    win_pkg = f"{MAT_PKG}/M_AAA_WarmWindowGlow"
    mw = get_mat(win_pkg)
    sw = tex_sample(mw, f"{TEX_PKG}/T_V9_WindowInteriors_2K", -520, 0)
    if sw:
        mel.connect_material_property(sw, "", unreal.MaterialProperty.MP_BASE_COLOR)
        em = mel.create_material_expression(mw, unreal.MaterialExpressionMultiply, -220, 120)
        mel.connect_material_expressions(sw, "", em, "A")
        mel.connect_material_expressions(c1(mw, 1.75, -420, 180), "", em, "B")
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.connect_material_property(c1(mw, 0.08, -220, 260), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(c1(mw, 0.85, -220, 340), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(mw)
    eal.save_asset(win_pkg)
    log("Upgraded M_AAA_WarmWindowGlow -> Photographic 6-over-6 Mullioned Brooklyn Room Atlas!")

    # -----------------------------------------------------------------------
    # 6. SAL'S DINER WEATHERED TEAL SIGN + CRIME SCENE TAPE + TORN WALL POSTERS!
    # -----------------------------------------------------------------------
    for pkg, tname, rgh, em_mul in [
        ("/Game/ArtKit/Materials/M_ArtKit_SalsDinerSign", "T_V9_SalsDinerSign_V9", 0.42, 0.14),
        (f"{MAT_PKG}/M_AAA_SalsDinerSign_HQ",             "T_V9_SalsDinerSign_V9", 0.42, 0.14),
    ]:
        ms = get_mat(pkg)
        ms.set_editor_property("two_sided", True)
        # Flip V (-1.0) so SAL'S DINER reads 100% upright & left-to-right on BasicShapes/Plane!
        tcs = mel.create_material_expression(ms, unreal.MaterialExpressionTextureCoordinate, -740, 0)
        tcs.set_editor_property("u_tiling", 1.0)
        tcs.set_editor_property("v_tiling", -1.0)
        ts = tex_sample(ms, f"{TEX_PKG}/{tname}", -480, 0, uv_node=tcs)
        if ts:
            mel.connect_material_property(ts, "", unreal.MaterialProperty.MP_BASE_COLOR)
            mel.connect_material_property(c1(ms, rgh, -220, 80), "", unreal.MaterialProperty.MP_ROUGHNESS)
            mel.connect_material_property(c1(ms, 0.25, -220, 160), "", unreal.MaterialProperty.MP_METALLIC)
            em = mel.create_material_expression(ms, unreal.MaterialExpressionMultiply, -220, 240)
            mel.connect_material_expressions(ts, "", em, "A")
            mel.connect_material_expressions(c1(ms, em_mul, -420, 280), "", em, "B")
            mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.recompile_material(ms)
        eal.save_asset(pkg)

    # Crisp Weathered Yellow "CRIME SCENE DO NOT CROSS" Tape (both ArtKit & AAA_Mats aliases!)
    for tape_pkg in ["/Game/ArtKit/Materials/M_ArtKit_CrimeTape", f"{MAT_PKG}/M_V9_CrimeSceneTape"]:
        mt = get_mat(tape_pkg)
        mt.set_editor_property("two_sided", True)
        tct = mel.create_material_expression(mt, unreal.MaterialExpressionTextureCoordinate, -740, 0)
        tct.set_editor_property("u_tiling", 2.0)
        tct.set_editor_property("v_tiling", 1.0)
        ts = tex_sample(mt, f"{TEX_PKG}/T_V9_CrimeSceneTape_2K", -480, 0, uv_node=tct)
        if ts:
            mel.connect_material_property(ts, "", unreal.MaterialProperty.MP_BASE_COLOR)
            mel.connect_material_property(c1(mt, 0.28, -220, 90), "", unreal.MaterialProperty.MP_ROUGHNESS)
            em = mel.create_material_expression(mt, unreal.MaterialExpressionMultiply, -220, 180)
            mel.connect_material_expressions(ts, "", em, "A")
            mel.connect_material_expressions(c1(mt, 0.08, -420, 220), "", em, "B")
            mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.recompile_material(mt)
        eal.save_asset(tape_pkg)

    # Peeling Torn Brick-Wall Posters (Masked!)
    post_pkg = f"{MAT_PKG}/M_V9_TornPosters"
    mpo = get_mat(post_pkg)
    mpo.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mpo.set_editor_property("two_sided", True)
    tpo = tex_sample(mpo, f"{TEX_PKG}/T_V9_TornPosters_2K", -480, 0)
    if tpo:
        mel.connect_material_property(tpo, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(tpo, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
        mel.connect_material_property(c1(mpo, 0.78, -220, 120), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mpo)
    eal.save_asset(post_pkg)

    # -----------------------------------------------------------------------
    # 7. NANITE 3D AUTUMN MAPLE FOLIAGE MATERIALS (Rich Rain-Wet Brooklyn Russet, Umber Amber & Deep Crimson!)
    # -----------------------------------------------------------------------
    for pkg, rgb, em_rgb in [
        (f"{MAT_PKG}/M_V9_LeafRusset",  (0.24, 0.092, 0.024), (0.022, 0.008, 0.002)),
        (f"{MAT_PKG}/M_V9_LeafAmber",   (0.36, 0.165, 0.032), (0.034, 0.015, 0.003)),
        (f"{MAT_PKG}/M_V9_LeafCrimson", (0.18, 0.042, 0.018), (0.016, 0.004, 0.002)),
    ]:
        ml = get_mat(pkg)
        ml.set_editor_property("two_sided", True)
        mel.connect_material_property(c3(ml, *rgb, -240, -60), "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c1(ml, 0.36, -240, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(c3(ml, *em_rgb, -240, 140), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.recompile_material(ml)
        eal.save_asset(pkg)

    bark_pkg = f"{MAT_PKG}/M_V9_MapleWetBark"
    mbk = get_mat(bark_pkg)
    mel.connect_material_property(c3(mbk, 0.055, 0.042, 0.032, -240, -60), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c1(mbk, 0.56, -240, 60), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mbk)
    eal.save_asset(bark_pkg)

    # -----------------------------------------------------------------------
    # 8. CINEMATIC FALLING RAIN STREAKS & VOLUMETRIC STREET STEAM!
    # -----------------------------------------------------------------------
    rain_pkg = "/Game/ArtKit/Materials/M_ArtKit_RainStreaks"
    mr = get_mat(rain_pkg)
    mr.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mr.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mr.set_editor_property("two_sided", True)
    pan_r = mel.create_material_expression(mr, unreal.MaterialExpressionPanner, -760, 0)
    pan_r.set_editor_property("speed_x", 0.08)
    pan_r.set_editor_property("speed_y", -2.2)
    tcr = mel.create_material_expression(mr, unreal.MaterialExpressionTextureCoordinate, -980, 0)
    tcr.set_editor_property("u_tiling", 3.5)
    tcr.set_editor_property("v_tiling", 2.5)
    mel.connect_material_expressions(tcr, "", pan_r, "Coordinate")
    tr = tex_sample(mr, f"{TEX_PKG}/T_V9_RainStreaks_2K", -480, 0, uv_node=pan_r)
    if tr:
        em = mel.create_material_expression(mr, unreal.MaterialExpressionMultiply, -200, -40)
        mel.connect_material_expressions(tr, "", em, "A")
        mel.connect_material_expressions(c1(mr, 0.85, -380, 40), "", em, "B")
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        op = mel.create_material_expression(mr, unreal.MaterialExpressionMultiply, -200, 140)
        mel.connect_material_expressions(tr, "A", op, "A")
        mel.connect_material_expressions(c1(mr, 0.52, -380, 200), "", op, "B")
        mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mr)
    eal.save_asset(rain_pkg)

    steam_pkg = "/Game/ArtKit/Materials/M_ArtKit_SteamPlume"
    mst = get_mat(steam_pkg)
    mst.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mst.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mst.set_editor_property("two_sided", True)
    tst = tex_sample(mst, f"{TEX_PKG}/T_V9_SteamPlume_2K", -480, 0)
    if tst:
        em = mel.create_material_expression(mst, unreal.MaterialExpressionMultiply, -200, -40)
        mel.connect_material_expressions(tst, "", em, "A")
        mel.connect_material_expressions(c3(mst, 0.44, 0.48, 0.54, -380, 40), "", em, "B")
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        op = mel.create_material_expression(mst, unreal.MaterialExpressionMultiply, -200, 140)
        mel.connect_material_expressions(tst, "A", op, "A")
        mel.connect_material_expressions(c1(mst, 0.22, -380, 200), "", op, "B")
        mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mst)
    eal.save_asset(steam_pkg)

    # -----------------------------------------------------------------------
    # 9. FORGED STEEL WEAPONS, FUR WILDLIFE & ASHGROVE PD DOOR LIVERY!
    # -----------------------------------------------------------------------
    fs_pkg = f"{MAT_PKG}/M_V9_ForgedSteel"
    mfs = get_mat(fs_pkg)
    tfs = tex_sample(mfs, f"{TEX_PKG}/T_V9_ForgedSteel", -480, 0)
    if tfs:
        mel.connect_material_property(tfs, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c1(mfs, 0.90, -220, 60), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c1(mfs, 0.24, -220, 140), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mfs)
    eal.save_asset(fs_pkg)

    for pkg, rgb, met, rgh in [
        (f"{MAT_PKG}/M_V9_WalnutHandle", (0.08, 0.04, 0.02), 0.02, 0.42),
        (f"{MAT_PKG}/M_V9_BrassRivet",   (0.68, 0.52, 0.18), 0.92, 0.25),
        (f"{MAT_PKG}/M_V9_AnimalDark",   (0.02, 0.02, 0.025), 0.05, 0.18),
        (f"{MAT_PKG}/M_V9_GratePit",     (0.005, 0.006, 0.008), 0.0, 0.95),
    ]:
        mm = get_mat(pkg)
        mel.connect_material_property(c3(mm, *rgb, -240, -60), "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c1(mm, met, -240, 20), "", unreal.MaterialProperty.MP_METALLIC)
        mel.connect_material_property(c1(mm, rgh, -240, 100), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.recompile_material(mm)
        eal.save_asset(pkg)

    for fur_mat, fur_tex in [
        (f"{MAT_PKG}/M_V9_FurDog",    "T_V9_FurDog"),
        (f"{MAT_PKG}/M_V9_FurCat",    "T_V9_FurCat"),
        (f"{MAT_PKG}/M_V9_FurRat",    "T_V9_FurRat"),
        (f"{MAT_PKG}/M_V9_FurCoyote", "T_V9_FurCoyote"),
    ]:
        mf = get_mat(fur_mat)
        tf = tex_sample(mf, f"{TEX_PKG}/{fur_tex}", -480, 0)
        if tf:
            mel.connect_material_property(tf, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c1(mf, 0.62, -220, 80), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(c1(mf, 0.35, -220, 160), "", unreal.MaterialProperty.MP_SPECULAR)
        mel.recompile_material(mf)
        eal.save_asset(fur_mat)

    # Police Door Livery Stripe (Standard ComponentMask U/V swap + OneMinus so ASHGROVE PD is horizontal & RIGHT-SIDE-UP!)
    liv_pkg = "/Game/ArtKit/Materials/M_ArtKit_PoliceStripe"
    mlv = get_mat(liv_pkg)
    mlv.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mlv.set_editor_property("two_sided", True)
    tc_lv = mel.create_material_expression(mlv, unreal.MaterialExpressionTextureCoordinate, -1080, 0)
    mu = mel.create_material_expression(mlv, unreal.MaterialExpressionComponentMask, -880, -80)
    mu.set_editor_property("r", True); mu.set_editor_property("g", False); mu.set_editor_property("b", False)
    mel.connect_material_expressions(tc_lv, "", mu, "")
    mu_flip = mel.create_material_expression(mlv, unreal.MaterialExpressionOneMinus, -720, -80)
    mel.connect_material_expressions(mu, "", mu_flip, "")
    mv = mel.create_material_expression(mlv, unreal.MaterialExpressionComponentMask, -880, 80)
    mv.set_editor_property("r", False); mv.set_editor_property("g", True); mv.set_editor_property("b", False)
    mel.connect_material_expressions(tc_lv, "", mv, "")
    app_lv = mel.create_material_expression(mlv, unreal.MaterialExpressionAppendVector, -560, 0)
    mel.connect_material_expressions(mv, "", app_lv, "A")
    mel.connect_material_expressions(mu_flip, "", app_lv, "B")
    tlv = tex_sample(mlv, f"{TEX_PKG}/T_V9_PoliceLivery_APD", -360, 0, uv_node=app_lv)
    if tlv:
        mel.connect_material_property(tlv, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(tlv, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
        mel.connect_material_property(c1(mlv, 0.18, -180, 100), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mlv)
    eal.save_asset(liv_pkg)

    # -----------------------------------------------------------------------
    # 10. BIND DEFAULT MATERIALS ONTO ALL 11 V9 STATIC MESHES + ENABLE NANITE!
    # -----------------------------------------------------------------------
    mesh_mat_maps = {
        "SM_ManhattanBridge_HeroV9": {
            "M_Bridge_SteelBlueGrey": "/Game/ArtKit/HeroPropsV5/M_Bridge_SteelBlueGrey",
            "M_Bridge_CableDark":     "/Game/ArtKit/HeroPropsV5/M_Bridge_CableDark",
            "M_Bridge_GranitePier":   "/Game/ArtKit/HeroPropsV5/M_Bridge_GranitePier",
            "M_Bridge_DeckLamp":      "/Game/ArtKit/HeroPropsV5/M_Bridge_DeckLamp",
        },
        "SM_Corliss_ClockTower_V9": {
            "M_Tower_RedBrick":   "/Game/ModularBuildingSet/materials/Bricks_Tiles/brick_wall_red",
            "M_Tower_Limestone":  f"{MAT_PKG}/M_AAA_Georgian_Limestone",
            "M_Tower_ClockFace":  f"{MAT_PKG}/M_AAA_CorlissClock_HQ",
            "M_Tower_Verdigris":  f"{MAT_PKG}/M_AAA_Verdigris_Steel",
            "M_Tower_WarmWindow": f"{MAT_PKG}/M_AAA_WarmWindowGlow",
        },
        "SM_Autumn_Maple_HeroV9": {
            "M_Maple_WetBark":     f"{MAT_PKG}/M_V9_MapleWetBark",
            "M_Maple_LeafRusset":  f"{MAT_PKG}/M_V9_LeafRusset",
            "M_Maple_LeafAmber":   f"{MAT_PKG}/M_V9_LeafAmber",
            "M_Maple_LeafCrimson": f"{MAT_PKG}/M_V9_LeafCrimson",
        },
        "SM_StormGrate_HeroV9": {
            "M_CastIron_Wet":  f"{MAT_PKG}/M_AAA_WroughtIron_Wet",
            "M_Grate_DarkPit": f"{MAT_PKG}/M_V9_GratePit",
        },
        "SM_ManholeCover_HeroV9": {
            "M_CastIron_Wet": f"{MAT_PKG}/M_AAA_WroughtIron_Wet",
        },
        "SM_Weapon_ChefKnife_V9": {
            "M_Knife_ForgedSteel": f"{MAT_PKG}/M_V9_ForgedSteel",
            "M_Knife_Walnut":      f"{MAT_PKG}/M_V9_WalnutHandle",
            "M_Knife_BrassRivet":  f"{MAT_PKG}/M_V9_BrassRivet",
        },
        "SM_Weapon_LeadPipe_V9": {
            "M_Knife_ForgedSteel": f"{MAT_PKG}/M_V9_ForgedSteel",
            "M_Knife_Walnut":      f"{MAT_PKG}/M_V9_WalnutHandle",
        },
        "SM_Animal_Dog_V9": {
            "M_Animal_DogFur":     f"{MAT_PKG}/M_V9_FurDog",
            "M_Animal_DarkAccent": f"{MAT_PKG}/M_V9_AnimalDark",
        },
        "SM_Animal_Coyote_V9": {
            "M_Animal_CoyoteFur":  f"{MAT_PKG}/M_V9_FurCoyote",
            "M_Animal_DarkAccent": f"{MAT_PKG}/M_V9_AnimalDark",
        },
        "SM_Animal_Cat_V9": {
            "M_Animal_CatFur":     f"{MAT_PKG}/M_V9_FurCat",
            "M_Animal_DarkAccent": f"{MAT_PKG}/M_V9_AnimalDark",
        },
        "SM_Animal_Rat_V9": {
            "M_Animal_RatFur":     f"{MAT_PKG}/M_V9_FurRat",
            "M_Animal_DarkAccent": f"{MAT_PKG}/M_V9_AnimalDark",
        },
    }

    nanite_skip = {"SM_Autumn_Maple_HeroV9"}  # Keep fine 3D maple foliage at full non-decimated detail!
    for mname, slot_map in mesh_mat_maps.items():
        mpkg = f"{MESH_PKG}/{mname}"
        sm = unreal.load_asset(mpkg)
        if not sm:
            log(f"WARNING: Missing mesh {mpkg}")
            continue
        slots = sm.get_editor_property("static_materials")
        for idx, slot in enumerate(slots):
            sname = str(slot.material_slot_name)
            for k, target_mat in slot_map.items():
                if k in sname:
                    m_obj = unreal.load_asset(target_mat)
                    if m_obj:
                        sm.set_material(idx, m_obj)
                    break
        if mname not in nanite_skip:
            try:
                ns = sm.get_editor_property("nanite_settings")
                ns.enabled = True
                sm.set_editor_property("nanite_settings", ns)
            except Exception as e:
                log(f"Nanite skip on {mname}: {e}")
        eal.save_asset(mpkg)
        log(f"Bound materials & saved {mpkg}")


def main():
    import_all_textures()
    import_all_meshes()
    build_hero_materials()
    log("=== V9 HERO ARTWORK ASSETS & SHADERS COMPLETE ===")


if __name__ == "__main__":
    main()
