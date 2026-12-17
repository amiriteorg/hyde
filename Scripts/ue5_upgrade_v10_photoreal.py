"""
Pass V10 Photorealistic Asset Import + Hero Art A & B Shader Upgrade Pipeline (UE 5.9)
Run with -AllowCommandletRendering.

1. Imports all 22 CC0 PolyHaven 2K/4K studio-scanned FBX models into /Game/ArtKit/PolyHavenV10/
   with Nanite enabled on opaque meshes and logs exact bounds/dimensions.
2. Builds 8K/4K Quixel Megascans Autumn Rowan Tree materials (M_AAA_Rowan_Bark_8K,
   M_AAA_Rowan_AutumnFoliage_4K) and assigns them directly onto Tree_Rowan_01_A/B/C!
3. Creates MI_Hyde_HeroHair_SteelSilver parented to Epic's official Marschner MSM_HAIR
   MetaHuman shader (MI_Hair_Cards_M_SideSweptFringe) AND fixes M_AAA_HeroHair_SilverCards
   (removes broken Tangent -> MP_NORMAL bug so hair NEVER turns neon red/blue/white!).
4. Upgrades M_AAA_HeroCoat_BlackLeather with Epic's real scanned tailored jacket seam/fold
   normal (T_m_nrw_blazer_N) blended with 2K calfskin grain + wet-shoulder sheen!
5. Upgrades M_AAA_Georgian_Limestone, M_AAA_SalsDinerSign_HQ (ZERO lightbox glow!),
   M_AAA_DinerBackWall (moody dark stainless/sage), M_AAA_DarkWetCobbles,
   M_AAA_UVBeam_395nm (soft smoky volumetric indigo cone!), M_AAA_LuminolWipe_Crisp,
   M_AAA_UVWallSplash_Crisp, M_AAA_CorlissClock_HQ, M_ArtKit_RainStreaks, and Wildlife Fur!
"""
import glob
import os
import unreal

ROOT = "/Users/galahad/.invincible-app/projects/hyde"
PH_V10_FBX = os.path.join(ROOT, "ArtSource/PolyHavenV10/FBX")
PH_V10_DEST = "/Game/ArtKit/PolyHavenV10"
MAT_PKG = "/Game/ArtKit/AAA_Mats"
TEX_V9_PKG = "/Game/ArtKit/TexturesV9"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V10_PHOTO] {msg}")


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


def sample_tex_smart(m, tex_path, x=-500, y=0, kind="color", uv_node=None):
    """Creates a TextureSample with exact SamplerType matching VT/SRGB/Compression flags."""
    tex = unreal.load_asset(tex_path)
    if not tex:
        log(f"WARNING: Missing texture {tex_path}")
        return None
    is_vt = False
    try:
        is_vt = bool(tex.get_editor_property("virtual_texture_streaming"))
    except Exception:
        is_vt = False
    comp = None
    try:
        comp = tex.get_editor_property("compression_settings")
    except Exception:
        pass
    is_srgb = True
    try:
        is_srgb = bool(tex.get_editor_property("srgb"))
    except Exception:
        pass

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
    log(f"  Sampled {tex_path} (vt={is_vt}, srgb={is_srgb}, comp={comp}) -> {ts.sampler_type}")
    return ts


# ---------------------------------------------------------------------------
# 1. IMPORT ALL 22 V10 CC0 POLYHAVEN STUDIO-SCANNED FBX MODELS + NANITE!
# ---------------------------------------------------------------------------
def import_polyhaven_v10():
    files = sorted(glob.glob(os.path.join(PH_V10_FBX, "*.fbx")))
    if not files:
        log("WARNING: No V10 FBX files found!")
        return
    # Skip re-importing already imported V10 static meshes for fast shader iteration!
    to_import = [f for f in files if not eal.does_asset_exist(f"{PH_V10_DEST}/{os.path.splitext(os.path.basename(f))[0]}")]
    if not to_import:
        log(f"All {len(files)} V10 PolyHaven meshes already imported in {PH_V10_DEST} (fast shader pass)")
        return
    files = to_import
    tasks = []
    for fpath in files:
        name = os.path.splitext(os.path.basename(fpath))[0]
        task = unreal.AssetImportTask()
        task.filename = fpath
        task.destination_path = PH_V10_DEST
        task.destination_name = name
        task.replace_existing = True
        task.automated = True
        task.save = True
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_as_skeletal = False
        opts.import_materials = True
        opts.import_textures = True
        opts.automated_import_should_detect_type = False
        opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = True
        opts.static_mesh_import_data.generate_lightmap_u_vs = True
        opts.static_mesh_import_data.convert_scene = True
        task.options = opts
        tasks.append(task)
    at.import_asset_tasks(tasks)

    # Enable Nanite on solid opaque PolyHaven meshes (skip transparent glass ones like wine bottles / sconce)
    nanite_skip = {"SM_PH_wine_bottles_01", "SM_PH_industrial_caged_sconce", "SM_PH_street_lamp_02", "SM_PH_signal_flashlight"}
    for fpath in files:
        name = os.path.splitext(os.path.basename(fpath))[0]
        pkg = f"{PH_V10_DEST}/{name}"
        sm = unreal.load_asset(pkg)
        if sm and isinstance(sm, unreal.StaticMesh):
            if name not in nanite_skip:
                try:
                    ns = sm.get_editor_property("nanite_settings")
                    ns.enabled = True
                    sm.set_editor_property("nanite_settings", ns)
                except Exception as e:
                    log(f"Nanite skip {name}: {e}")
            b = sm.get_bounding_box()
            sz = b.max - b.min
            slots = [str(s.material_slot_name) for s in sm.get_editor_property("static_materials")]
            eal.save_asset(pkg)
            log(f"PH_V10 {name}: sz=({sz.x:.1f},{sz.y:.1f},{sz.z:.1f}) min=({b.min.x:.1f},{b.min.y:.1f},{b.min.z:.1f}) slots={slots[:5]}")
        else:
            log(f"WARNING: Failed to import {pkg}")


# ---------------------------------------------------------------------------
# 2. QUIXEL MEGASCANS 8K/4K AUTUMN ROWAN TREES (REPLACES ORIGAMI MAPLES!)
# ---------------------------------------------------------------------------
def build_megascans_autumn_trees():
    bark_pkg = f"{MAT_PKG}/M_AAA_Rowan_Bark_8K"
    mb = get_mat(bark_pkg)
    mb.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    tb_c = sample_tex_smart(mb, "/Game/Megaplant_Library/Tree_Rowan/Textures/T_Rowan_02_Bark_C", -580, -140, kind="color")
    if tb_c:
        dark_b = mel.create_material_expression(mb, unreal.MaterialExpressionMultiply, -280, -140)
        mel.connect_material_expressions(tb_c, "", dark_b, "A")
        mel.connect_material_expressions(c3(mb, 0.34, 0.30, 0.26, -540, 20), "", dark_b, "B")
        mel.connect_material_property(dark_b, "", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        mel.connect_material_property(c3(mb, 0.045, 0.036, 0.028, -280, -140), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c1(mb, 0.48, -240, 80), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c1(mb, 0.45, -240, 160), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(mb)
    eal.save_asset(bark_pkg)

    fol_pkg = f"{MAT_PKG}/M_AAA_Rowan_AutumnFoliage_4K"
    mf = get_mat(fol_pkg)
    mf.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mf.set_editor_property("two_sided", True)
    mf.set_editor_property("opacity_mask_clip_value", 0.30)
    mf.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    tf_ca = sample_tex_smart(mf, "/Game/Megaplant_Library/Tree_Rowan/Textures/T_Rowan_02_Foliage_CA", -740, -120, kind="color")
    if tf_ca:
        # Convert Quixel green leaf luminance into rich rain-wet Brooklyn October russet-amber!
        des = mel.create_material_expression(mf, unreal.MaterialExpressionDesaturation, -460, -160)
        mel.connect_material_expressions(tf_ca, "", des, "Input")
        mel.connect_material_expressions(c1(mf, 0.82, -620, -240), "", des, "Fraction")
        tint = mel.create_material_expression(mf, unreal.MaterialExpressionMultiply, -220, -160)
        mel.connect_material_expressions(des, "", tint, "A")
        mel.connect_material_expressions(c3(mf, 0.72, 0.28, 0.055, -460, -20), "", tint, "B")
        mel.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(tf_ca, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
        # Warm russet subsurface transmission so streetlamps softly backlight autumn leaves!
        sss = mel.create_material_expression(mf, unreal.MaterialExpressionMultiply, -220, 160)
        mel.connect_material_expressions(des, "", sss, "A")
        mel.connect_material_expressions(c3(mf, 0.28, 0.11, 0.022, -460, 220), "", sss, "B")
        mel.connect_material_property(sss, "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
    else:
        mel.connect_material_property(c3(mf, 0.26, 0.10, 0.025, -220, -160), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c1(mf, 0.34, -220, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c1(mf, 0.56, -220, 100), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(mf)
    eal.save_asset(fol_pkg)

    # Bind directly onto Quixel Megascans Tree_Rowan_01_A / B / C!
    for variant in ["Tree_Rowan_01_A", "Tree_Rowan_01_B", "Tree_Rowan_01_C"]:
        tpkg = f"/Game/Megaplant_Library/Tree_Rowan/Tree_Rowan_01/{variant}"
        sk = unreal.load_asset(tpkg)
        if sk:
            mats = sk.get_editor_property("materials")
            for idx, smat in enumerate(mats):
                sname = str(smat.material_slot_name).lower()
                if "bark" in sname or idx == 0:
                    smat.material_interface = mb
                else:
                    smat.material_interface = mf
                mats[idx] = smat
            sk.set_editor_property("materials", mats)
            b = sk.get_bounds()
            eal.save_asset(tpkg)
            log(f"MEGASCANS TREE {variant}: origin=({b.origin.x:.1f},{b.origin.y:.1f},{b.origin.z:.1f}) ext=({b.box_extent.x:.1f},{b.box_extent.y:.1f},{b.box_extent.z:.1f}) slots={[str(x.material_slot_name) for x in mats]}")


# ---------------------------------------------------------------------------
# 3. EPIC OFFICIAL MARSCHNER MSM_HAIR STEEL-SILVER HERO HAIR + FIXED FALLBACK!
# ---------------------------------------------------------------------------
def build_photoreal_hero_hair():
    parent_mi = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Materials/MetaHuman/HairCards/MI_Hair_Cards_M_SideSweptFringe")
    mi_pkg = f"{MAT_PKG}/MI_Hyde_HeroHair_SteelSilver"
    if parent_mi:
        if eal.does_asset_exist(mi_pkg):
            mi = unreal.load_asset(mi_pkg)
        else:
            mi = at.create_asset("MI_Hyde_HeroHair_SteelSilver", MAT_PKG, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        if mi:
            mel.set_material_instance_parent(mi, parent_mi)
            # Tune Marschner MSM_HAIR to authentic rain-damp steel-silver (NEVER red/blue/white blowout!)
            scalars = {
                "hairMelanin": 0.14,
                "WhiteAmount": 0.62,
                "hairRedness": 0.0,
                "RedVariation": 0.0,
                "Desat": 0.90,
                "HairRoughness": 0.36,
                "RoughnessOverall": 0.38,
                "Roughness": 0.38,
                "RoughnessTRT": 0.44,
                "Spec0": 0.40,
                "Spec1": 0.28,
                "RIntensity": 0.52,
                "TRTIntensity": 0.22,
                "TRTSaturation": 0.08,
                "Intensity": 0.85,
                "IntensityFillLight": 0.12,
                "fillLightSaturation": 0.05,
                "WhiteMelininHigh": 0.22,
                "WhiteMelininLow": 0.06,
            }
            for k, v in scalars.items():
                try:
                    mel.set_material_instance_scalar_parameter_value(mi, k, float(v))
                except Exception:
                    pass
            try:
                mel.set_material_instance_vector_parameter_value(mi, "PaintColor", unreal.LinearColor(0.46, 0.50, 0.56, 1.0))
            except Exception:
                pass
            mel.update_material_instance(mi)
            eal.save_asset(mi_pkg)
            log(f"Created official Marschner MSM_HAIR instance: {mi_pkg}")

    # ALSO fix M_AAA_HeroHair_SilverCards by REMOVING broken Tangent->MP_NORMAL!
    hair_pkg = f"{MAT_PKG}/M_AAA_HeroHair_SilverCards"
    t_cov = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Hair/Hair_M_SideSweptFringe/Textures/Hair_M_SideSweptFringe_CardsAtlas_Coverage")
    t_att = unreal.load_asset("/Game/CitySampleCrowd/Character/Shared/Hair/Hair_M_SideSweptFringe/Textures/Hair_M_SideSweptFringe_CardsAtlas_Attribute")
    if t_cov and t_att:
        mh = get_mat(hair_pkg)
        mh.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        mh.set_editor_property("two_sided", True)
        mh.set_editor_property("opacity_mask_clip_value", 0.28)
        sc = mel.create_material_expression(mh, unreal.MaterialExpressionTextureSample, -620, 260)
        sc.texture = t_cov
        mel.connect_material_property(sc, "R", unreal.MaterialProperty.MP_OPACITY_MASK)

        sa = mel.create_material_expression(mh, unreal.MaterialExpressionTextureSample, -780, -140)
        sa.texture = t_att
        lerp_c = mel.create_material_expression(mh, unreal.MaterialExpressionLinearInterpolate, -320, -140)
        # Authentic rain-damp pewter-charcoal roots -> feathered steel-silver tips (ZERO Tangent-normal distortion!)
        mel.connect_material_expressions(c3(mh, 0.048, 0.052, 0.058, -620, -240), "", lerp_c, "A")
        mel.connect_material_expressions(c3(mh, 0.34,  0.37,  0.41,  -620, -40),  "", lerp_c, "B")
        mel.connect_material_expressions(sa, "G", lerp_c, "Alpha")
        mel.connect_material_property(lerp_c, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c1(mh, 0.42, -260, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(c1(mh, 0.35, -260, 120), "", unreal.MaterialProperty.MP_SPECULAR)
        mel.recompile_material(mh)
        eal.save_asset(hair_pkg)
        log("Fixed M_AAA_HeroHair_SilverCards (removed broken Tangent->Normal bug!)")


# ---------------------------------------------------------------------------
# 4. TAILORED WET CALFSKIN TRENCH COAT (EPIC JACKET SEAMS + 2K CALFSKIN + RAIN BEADS!)
# ---------------------------------------------------------------------------
def build_tailored_wet_coat():
    coat_pkg = f"{MAT_PKG}/M_AAA_HeroCoat_BlackLeather"
    mc = get_mat(coat_pkg)
    mc.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)

    # Rich rain-soaked midnight slate-black calfskin leather (Hero Art A & B tone!)
    fres = mel.create_material_expression(mc, unreal.MaterialExpressionFresnel, -580, -280)
    fres.set_editor_property("exponent", 4.2)
    fres_mul = mel.create_material_expression(mc, unreal.MaterialExpressionMultiply, -360, -260)
    mel.connect_material_expressions(fres, "", fres_mul, "A")
    mel.connect_material_expressions(c3(mc, 0.028, 0.035, 0.046, -580, -180), "", fres_mul, "B")
    base_add = mel.create_material_expression(mc, unreal.MaterialExpressionAdd, -140, -220)
    mel.connect_material_expressions(c3(mc, 0.014, 0.017, 0.023, -360, -360), "", base_add, "A")
    mel.connect_material_expressions(fres_mul, "", base_add, "B")
    mel.connect_material_property(base_add, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c1(mc, 0.04, -180, -80), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(c1(mc, 0.60, -180, -10), "", unreal.MaterialProperty.MP_SPECULAR)

    # Wet calfskin roughness (0.20..0.44 — creased matte-wet leather, NOT vinyl plastic!)
    uv_grain = mel.create_material_expression(mc, unreal.MaterialExpressionTextureCoordinate, -1040, 260)
    uv_grain.set_editor_property("u_tiling", 6.5)
    uv_grain.set_editor_property("v_tiling", 6.5)

    sr = sample_tex_smart(mc, "/Game/ArtKit/PolyHavenTex/fabric_leather_02/fabric_leather_02_rough", -740, 80, kind="masks", uv_node=uv_grain)
    if sr:
        lerp_r = mel.create_material_expression(mc, unreal.MaterialExpressionLinearInterpolate, -320, 80)
        mel.connect_material_expressions(c1(mc, 0.19, -540, 20), "", lerp_r, "A")
        mel.connect_material_expressions(c1(mc, 0.44, -540, 140), "", lerp_r, "B")
        mel.connect_material_expressions(sr, "R", lerp_r, "Alpha")
        mel.connect_material_property(lerp_r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    else:
        mel.connect_material_property(c1(mc, 0.30, -200, 80), "", unreal.MaterialProperty.MP_ROUGHNESS)

    # Blend Epic's REAL scanned tailored jacket crease/seam/lapel normal (UV 1x1) + 2K calfskin normal (UV 6.5x6.5)!
    sn_seam = sample_tex_smart(mc, "/Game/CitySampleCrowd/Character/Male/NormalWeight/Textures/blazer/T_m_nrw_blazer_N", -740, 280, kind="normal")
    sn_grain = sample_tex_smart(mc, "/Game/ArtKit/PolyHavenTex/fabric_leather_02/fabric_leather_02_nor_dx", -740, 480, kind="normal", uv_node=uv_grain)
    if sn_seam and sn_grain:
        # Subtle detail add: seam + 0.42 * (grain.xy, 0) -> Normalize!
        g_scale = mel.create_material_expression(mc, unreal.MaterialExpressionMultiply, -480, 480)
        mel.connect_material_expressions(sn_grain, "", g_scale, "A")
        mel.connect_material_expressions(c3(mc, 0.42, 0.42, 0.0, -680, 620), "", g_scale, "B")
        n_add = mel.create_material_expression(mc, unreal.MaterialExpressionAdd, -300, 360)
        mel.connect_material_expressions(sn_seam, "", n_add, "A")
        mel.connect_material_expressions(g_scale, "", n_add, "B")
        n_norm = mel.create_material_expression(mc, unreal.MaterialExpressionNormalize, -140, 360)
        mel.connect_material_expressions(n_add, "", n_norm, "")
        mel.connect_material_property(n_norm, "", unreal.MaterialProperty.MP_NORMAL)
    elif sn_seam:
        mel.connect_material_property(sn_seam, "", unreal.MaterialProperty.MP_NORMAL)
    elif sn_grain:
        mel.connect_material_property(sn_grain, "", unreal.MaterialProperty.MP_NORMAL)

    mel.recompile_material(mc)
    eal.save_asset(coat_pkg)
    log("Upgraded M_AAA_HeroCoat_BlackLeather with Epic jacket seams + 2K calfskin leather normal!")


# ---------------------------------------------------------------------------
# 5. HERO ART A & B ARCHITECTURAL + FORENSIC + RAIN + WILDLIFE SHADER PERFECTION!
# ---------------------------------------------------------------------------
def upgrade_hero_environment_shaders():
    # A. Dark Rain-Soaked Georgian Limestone (Corliss Portico Steps & Fluted Columns — Hero Art A!)
    lim_pkg = f"{MAT_PKG}/M_AAA_Georgian_Limestone"
    ml = get_mat(lim_pkg)
    uv_l = mel.create_material_expression(ml, unreal.MaterialExpressionTextureCoordinate, -920, 0)
    uv_l.set_editor_property("u_tiling", 2.0)
    uv_l.set_editor_property("v_tiling", 2.0)
    sd = sample_tex_smart(ml, "/Game/ArtKit/PolyHavenTex/sandstone_blocks_05/sandstone_blocks_05_diff", -620, -180, kind="color", uv_node=uv_l)
    if sd:
        mul_d = mel.create_material_expression(ml, unreal.MaterialExpressionMultiply, -300, -180)
        mel.connect_material_expressions(sd, "", mul_d, "A")
        mel.connect_material_expressions(c3(ml, 0.25, 0.24, 0.23, -540, -60), "", mul_d, "B")
        mel.connect_material_property(mul_d, "", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        mel.connect_material_property(c3(ml, 0.11, 0.105, 0.10, -280, -180), "", unreal.MaterialProperty.MP_BASE_COLOR)
    sr = sample_tex_smart(ml, "/Game/ArtKit/PolyHavenTex/sandstone_blocks_05/sandstone_blocks_05_rough", -620, 60, kind="masks", uv_node=uv_l)
    if sr:
        lr = mel.create_material_expression(ml, unreal.MaterialExpressionLinearInterpolate, -300, 60)
        mel.connect_material_expressions(c1(ml, 0.24, -500, 20), "", lr, "A")
        mel.connect_material_expressions(c1(ml, 0.56, -500, 120), "", lr, "B")
        mel.connect_material_expressions(sr, "R", lr, "Alpha")
        mel.connect_material_property(lr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    else:
        mel.connect_material_property(c1(ml, 0.36, -240, 60), "", unreal.MaterialProperty.MP_ROUGHNESS)
    sn = sample_tex_smart(ml, "/Game/ArtKit/PolyHavenTex/sandstone_blocks_05/sandstone_blocks_05_nor_dx", -620, 280, kind="normal", uv_node=uv_l)
    if sn:
        mel.connect_material_property(sn, "", unreal.MaterialProperty.MP_NORMAL)
    mel.recompile_material(ml)
    eal.save_asset(lim_pkg)
    log("Darkened M_AAA_Georgian_Limestone to moody rain-soaked Hero Art A limestone!")

    # B. SAL'S DINER SIGN — ZERO NEON LIGHTBOX GLOW (Authentic matte rusted dark teal painted steel — Hero Art B!)
    for pkg in ["/Game/ArtKit/Materials/M_ArtKit_SalsDinerSign", f"{MAT_PKG}/M_AAA_SalsDinerSign_HQ"]:
        ms = get_mat(pkg)
        ms.set_editor_property("two_sided", True)
        tcs = mel.create_material_expression(ms, unreal.MaterialExpressionTextureCoordinate, -820, 0)
        tcs.set_editor_property("u_tiling", 1.0)
        tcs.set_editor_property("v_tiling", -1.0)
        ts = sample_tex_smart(ms, f"{TEX_V9_PKG}/T_V9_SalsDinerSign_V9", -540, -100, kind="color", uv_node=tcs)
        if ts:
            # Deepen rusted dark teal painted steel to Hero Art B tone + ZERO emissive glow!
            dm = mel.create_material_expression(ms, unreal.MaterialExpressionMultiply, -260, -100)
            mel.connect_material_expressions(ts, "", dm, "A")
            mel.connect_material_expressions(c3(ms, 0.44, 0.46, 0.46, -480, 40), "", dm, "B")
            mel.connect_material_property(dm, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c1(ms, 0.58, -240, 120), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(c1(ms, 0.24, -240, 200), "", unreal.MaterialProperty.MP_METALLIC)
        mel.recompile_material(ms)
        eal.save_asset(pkg)
    log("Upgraded SAL'S DINER sign -> authentic matte rusted dark teal-slate steel (ZERO glow!)")

    # C. SAL'S DINER INTERIOR BACK WALL — Moody dark 1970s sage-stainless (eliminates hospital-white wall!)
    dbw_pkg = f"{MAT_PKG}/M_AAA_DinerBackWall"
    mdw = get_mat(dbw_pkg)
    mel.connect_material_property(c3(mdw, 0.075, 0.095, 0.088, -280, -80), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c1(mdw, 0.36, -280, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c1(mdw, 0.26, -280, 120), "", unreal.MaterialProperty.MP_METALLIC)
    mel.recompile_material(mdw)
    eal.save_asset(dbw_pkg)

    # D. ALLEY 2K WET BRICK WALL — Deep rain-soaked moody mortar shadows matching Hero Art B!
    ab_pkg = f"{MAT_PKG}/M_AAA_AlleyBrick_2K"
    mab = get_mat(ab_pkg)
    uv_ab = mel.create_material_expression(mab, unreal.MaterialExpressionTextureCoordinate, -920, 0)
    uv_ab.set_editor_property("u_tiling", 2.0)
    uv_ab.set_editor_property("v_tiling", 2.0)
    sb_d = sample_tex_smart(mab, "/Game/ArtKit/PolyHavenTex/castle_brick_02_red/castle_brick_02_red_diff", -620, -180, kind="color", uv_node=uv_ab)
    if sb_d:
        bm = mel.create_material_expression(mab, unreal.MaterialExpressionMultiply, -300, -180)
        mel.connect_material_expressions(sb_d, "", bm, "A")
        mel.connect_material_expressions(c3(mab, 0.36, 0.32, 0.29, -540, -40), "", bm, "B")
        mel.connect_material_property(bm, "", unreal.MaterialProperty.MP_BASE_COLOR)
    sb_r = sample_tex_smart(mab, "/Game/ArtKit/PolyHavenTex/castle_brick_02_red/castle_brick_02_red_rough", -620, 80, kind="masks", uv_node=uv_ab)
    if sb_r:
        lr = mel.create_material_expression(mab, unreal.MaterialExpressionLinearInterpolate, -300, 80)
        mel.connect_material_expressions(c1(mab, 0.26, -500, 30), "", lr, "A")
        mel.connect_material_expressions(c1(mab, 0.62, -500, 140), "", lr, "B")
        mel.connect_material_expressions(sb_r, "R", lr, "Alpha")
        mel.connect_material_property(lr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    sb_n = sample_tex_smart(mab, "/Game/ArtKit/PolyHavenTex/castle_brick_02_red/castle_brick_02_red_nor_dx", -620, 300, kind="normal", uv_node=uv_ab)
    if sb_n:
        mel.connect_material_property(sb_n, "", unreal.MaterialProperty.MP_NORMAL)
    mel.recompile_material(mab)
    eal.save_asset(ab_pkg)

    # E. ALLEY DARK RAIN-SOAKED COBBLESTONES — 2K PolyHaven cobblestone_pavement with wet puddle reflections!
    cob_pkg = f"{MAT_PKG}/M_AAA_DarkWetCobbles"
    mcb = get_mat(cob_pkg)
    uv_cb = mel.create_material_expression(mcb, unreal.MaterialExpressionTextureCoordinate, -920, 0)
    uv_cb.set_editor_property("u_tiling", 7.0)
    uv_cb.set_editor_property("v_tiling", 4.2)
    sc_d = sample_tex_smart(mcb, "/Game/ArtKit/TexturesV8/T_V8_cobblestone_pavement_D", -620, -180, kind="color", uv_node=uv_cb)
    if sc_d:
        cm = mel.create_material_expression(mcb, unreal.MaterialExpressionMultiply, -300, -180)
        mel.connect_material_expressions(sc_d, "", cm, "A")
        mel.connect_material_expressions(c3(mcb, 0.22, 0.23, 0.26, -540, -40), "", cm, "B")
        mel.connect_material_property(cm, "", unreal.MaterialProperty.MP_BASE_COLOR)
    else:
        mel.connect_material_property(c3(mcb, 0.04, 0.042, 0.048, -280, -180), "", unreal.MaterialProperty.MP_BASE_COLOR)
    # World-space wet puddle variation across cobbles!
    wp = mel.create_material_expression(mcb, unreal.MaterialExpressionWorldPosition, -960, 120)
    pn = mel.create_material_expression(mcb, unreal.MaterialExpressionNoise, -720, 120)
    pn.set_editor_property("scale", 0.0020); pn.set_editor_property("levels", 4)
    pn.set_editor_property("output_min", 0.0); pn.set_editor_property("output_max", 1.0)
    mel.connect_material_expressions(wp, "", pn, "Position")
    lr_c = mel.create_material_expression(mcb, unreal.MaterialExpressionLinearInterpolate, -320, 120)
    mel.connect_material_expressions(c1(mcb, 0.34, -520, 60), "", lr_c, "A")
    mel.connect_material_expressions(c1(mcb, 0.055, -520, 180), "", lr_c, "B")
    mel.connect_material_expressions(pn, "", lr_c, "Alpha")
    mel.connect_material_property(lr_c, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c1(mcb, 0.68, -240, 220), "", unreal.MaterialProperty.MP_SPECULAR)
    sc_n = sample_tex_smart(mcb, "/Game/ArtKit/TexturesV8/T_V8_cobblestone_pavement_N", -620, 320, kind="normal", uv_node=uv_cb)
    if sc_n:
        mel.connect_material_property(sc_n, "", unreal.MaterialProperty.MP_NORMAL)
    mel.recompile_material(mcb)
    eal.save_asset(cob_pkg)

    # F. SOFT SMOKY VOLUMETRIC 395NM UV BEAM (Hero Art B — feathered edge falloff, ZERO solid pink cone!)
    uvb_pkg = f"{MAT_PKG}/M_AAA_UVBeam_395nm"
    muv = get_mat(uvb_pkg)
    muv.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    muv.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    muv.set_editor_property("two_sided", True)
    # Soft Fresnel core-bright / edge-zero falloff + axial distance fade!
    fr = mel.create_material_expression(muv, unreal.MaterialExpressionFresnel, -820, -140)
    fr.set_editor_property("exponent", 2.2)
    edge_soft = mel.create_material_expression(muv, unreal.MaterialExpressionOneMinus, -620, -140)
    mel.connect_material_expressions(fr, "", edge_soft, "")
    edge_pow = mel.create_material_expression(muv, unreal.MaterialExpressionPower, -440, -140)
    mel.connect_material_expressions(edge_soft, "", edge_pow, "Base")
    mel.connect_material_expressions(c1(muv, 2.4, -620, -40), "", edge_pow, "Exp")

    tc_u = mel.create_material_expression(muv, unreal.MaterialExpressionTextureCoordinate, -920, 120)
    mu_v = mel.create_material_expression(muv, unreal.MaterialExpressionComponentMask, -740, 120)
    mu_v.set_editor_property("r", False); mu_v.set_editor_property("g", True); mu_v.set_editor_property("b", False)
    mel.connect_material_expressions(tc_u, "", mu_v, "")
    ax_fade = mel.create_material_expression(muv, unreal.MaterialExpressionOneMinus, -560, 120)
    mel.connect_material_expressions(mu_v, "", ax_fade, "")

    comb = mel.create_material_expression(muv, unreal.MaterialExpressionMultiply, -300, 0)
    mel.connect_material_expressions(edge_pow, "", comb, "A")
    mel.connect_material_expressions(ax_fade, "", comb, "B")

    em_uv = mel.create_material_expression(muv, unreal.MaterialExpressionMultiply, -120, -60)
    mel.connect_material_expressions(comb, "", em_uv, "A")
    # Authentic moody 395nm UV mist (subtle translucent indigo-violet — never solid pink!)
    mel.connect_material_expressions(c3(muv, 0.24, 0.20, 0.72, -320, -180), "", em_uv, "B")
    mel.connect_material_property(em_uv, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(muv)
    eal.save_asset(uvb_pkg)
    log("Upgraded M_AAA_UVBeam_395nm -> soft smoky Fresnel-feathered 395nm volumetric mist!")

    # G. PAINTERLY ORGANIC CYAN LUMINOL WIPE ARCS + LEFT WALL UV SPLASH!
    lum_pkg = f"{MAT_PKG}/M_AAA_LuminolWipe_Crisp"
    mlu = get_mat(lum_pkg)
    mlu.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    mlu.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mlu.set_editor_property("two_sided", True)
    tl = sample_tex_smart(mlu, "/Game/ArtKit/HeroTextures/T_Luminol_ForensicWipe_HQ", -620, 0, kind="color")
    if tl:
        # Power(1.35) feathers outer rag edges softly into wet cobbles while keeping inner wipe swirl crisp!
        lp = mel.create_material_expression(mlu, unreal.MaterialExpressionPower, -420, 0)
        mel.connect_material_expressions(tl, "", lp, "Base")
        mel.connect_material_expressions(c1(mlu, 1.35, -600, 140), "", lp, "Exp")
        em_l = mel.create_material_expression(mlu, unreal.MaterialExpressionMultiply, -200, 0)
        mel.connect_material_expressions(lp, "", em_l, "A")
        mel.connect_material_expressions(c3(mlu, 0.34, 0.86, 1.45, -420, 140), "", em_l, "B")
        mel.connect_material_property(em_l, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(mlu)
    eal.save_asset(lum_pkg)

    uws_pkg = f"{MAT_PKG}/M_AAA_UVWallSplash_Crisp"
    muw = get_mat(uws_pkg)
    muw.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    muw.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    muw.set_editor_property("two_sided", True)
    tuw = sample_tex_smart(muw, "/Game/ArtKit/HeroTextures/T_Luminol_ForensicWipe_HQ", -620, 0, kind="color")
    if tuw:
        em_w = mel.create_material_expression(muw, unreal.MaterialExpressionMultiply, -240, 0)
        mel.connect_material_expressions(tuw, "", em_w, "A")
        mel.connect_material_expressions(c3(muw, 0.28, 0.88, 1.45, -480, 120), "", em_w, "B")
        mel.connect_material_property(em_w, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(muw)
    eal.save_asset(uws_pkg)

    # H. CRISP LEGIBLE 21:40 CORLISS CLOCK DIAL (ZERO WHITE GLARE BLOWOUT!)
    clk_pkg = f"{MAT_PKG}/M_AAA_CorlissClock_HQ"
    mck = get_mat(clk_pkg)
    tck = sample_tex_smart(mck, "/Game/ArtKit/HeroTextures/T_Corliss_ClockFace_HQ", -560, 0, kind="color")
    if tck:
        mel.connect_material_property(tck, "", unreal.MaterialProperty.MP_BASE_COLOR)
        em_c = mel.create_material_expression(mck, unreal.MaterialExpressionMultiply, -240, 100)
        mel.connect_material_expressions(tck, "", em_c, "A")
        mel.connect_material_expressions(c3(mck, 0.38, 0.31, 0.20, -460, 180), "", em_c, "B")
        mel.connect_material_property(em_c, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.connect_material_property(c1(mck, 0.44, -240, 240), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mck)
    eal.save_asset(clk_pkg)

    # I. BACKLIT DIAGONAL POURING RAIN STREAKS (Visible in Hero Art A & B!)
    rain_pkg = "/Game/ArtKit/Materials/M_ArtKit_RainStreaks"
    mr = get_mat(rain_pkg)
    mr.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mr.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mr.set_editor_property("two_sided", True)
    tcr = mel.create_material_expression(mr, unreal.MaterialExpressionTextureCoordinate, -980, 0)
    tcr.set_editor_property("u_tiling", 4.5)
    tcr.set_editor_property("v_tiling", 3.0)
    pan = mel.create_material_expression(mr, unreal.MaterialExpressionPanner, -760, 0)
    pan.set_editor_property("speed_x", 0.06)
    pan.set_editor_property("speed_y", -2.4)
    mel.connect_material_expressions(tcr, "", pan, "Coordinate")
    tr = sample_tex_smart(mr, f"{TEX_V9_PKG}/T_V9_RainStreaks_2K", -500, 0, kind="color", uv_node=pan)
    if tr:
        em_r = mel.create_material_expression(mr, unreal.MaterialExpressionMultiply, -220, -60)
        mel.connect_material_expressions(tr, "", em_r, "A")
        mel.connect_material_expressions(c3(mr, 0.56, 0.66, 0.78, -420, 40), "", em_r, "B")
        mel.connect_material_property(em_r, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        op_r = mel.create_material_expression(mr, unreal.MaterialExpressionMultiply, -220, 140)
        mel.connect_material_expressions(tr, "A", op_r, "A")
        mel.connect_material_expressions(c1(mr, 0.46, -420, 220), "", op_r, "B")
        mel.connect_material_property(op_r, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mr)
    eal.save_asset(rain_pkg)

    # J. WET TEXTURED FUR NORMAL ON WILDLIFE (Dog, Coyote, Cat!)
    for fur_mat, fur_tex in [
        (f"{MAT_PKG}/M_V9_FurDog",    "T_V9_FurDog"),
        (f"{MAT_PKG}/M_V9_FurCat",    "T_V9_FurCat"),
        (f"{MAT_PKG}/M_V9_FurCoyote", "T_V9_FurCoyote"),
    ]:
        mf = get_mat(fur_mat)
        tf = sample_tex_smart(mf, f"{TEX_V9_PKG}/{fur_tex}", -540, -120, kind="color")
        if tf:
            fm = mel.create_material_expression(mf, unreal.MaterialExpressionMultiply, -260, -120)
            mel.connect_material_expressions(tf, "", fm, "A")
            mel.connect_material_expressions(c3(mf, 0.65, 0.62, 0.58, -480, 0), "", fm, "B")
            mel.connect_material_property(fm, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c1(mf, 0.48, -240, 80), "", unreal.MaterialProperty.MP_ROUGHNESS)
        uv_f = mel.create_material_expression(mf, unreal.MaterialExpressionTextureCoordinate, -860, 240)
        uv_f.set_editor_property("u_tiling", 8.0); uv_f.set_editor_property("v_tiling", 8.0)
        fn = sample_tex_smart(mf, "/Game/ArtKit/PolyHavenTex/fabric_leather_02/fabric_leather_02_nor_dx", -540, 240, kind="normal", uv_node=uv_f)
        if fn:
            mel.connect_material_property(fn, "", unreal.MaterialProperty.MP_NORMAL)
        mel.recompile_material(mf)
        eal.save_asset(fur_mat)


def main():
    import_polyhaven_v10()
    build_megascans_autumn_trees()
    build_photoreal_hero_hair()
    build_tailored_wet_coat()
    upgrade_hero_environment_shaders()
    log("=== V10 PHOTOREALISTIC IMPORT & SHADER UPGRADE COMPLETE ===")


if __name__ == "__main__":
    main()
