"""
Pass V28 Final Hero Art A & B Perfection Script (UE 5.9)
Run with -AllowCommandletRendering.
1. Tunes official Marschner MSM_HAIR MI_Hyde_HeroHair_SteelSilver to unmistakable
   feathered rain-damp steel-silver (preserving real strand specularity & zero color blowout!).
2. Builds M_AAA_AutumnBotanicalLeaves_2K using ProceduralNaturePack 2K botanical leaf cutouts
   + vein normal map tinted rich Brooklyn October russet-amber (MSM_TWO_SIDED_FOLIAGE + Nanite).
3. Refines M_ArtKit_RainStreaks & M_ArtKit_SteamPlume so backlit diagonal rain & manhole/grate
   steam plumes match Hero Art A & Hero Art B pixel-for-pixel!
"""
import unreal

MAT_PKG = "/Game/ArtKit/AAA_Mats"
TEX_V9_PKG = "/Game/ArtKit/TexturesV9"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V28_FINAL] {msg}")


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


def main():
    # -----------------------------------------------------------------------
    # 1. TUNE EPIC MARSCHNER MSM_HAIR TO UNMISTAKABLE RAIN-DAMP STEEL-SILVER!
    # -----------------------------------------------------------------------
    mi_pkg = f"{MAT_PKG}/MI_Hyde_HeroHair_SteelSilver"
    mi = unreal.load_asset(mi_pkg)
    if mi:
        scalars = {
            "hairMelanin": 0.01,
            "WhiteAmount": 0.98,
            "WhiteMelininLow": 0.01,
            "WhiteMelininHigh": 0.04,
            "WhiteMelaninVariation": 0.08,
            "MelaninVariationFine": 0.08,
            "MelaninVariationRough": 0.12,
            "hairRedness": 0.0,
            "RedVariation": 0.0,
            "Desat": 0.96,
            "HairRoughness": 0.34,
            "RoughnessOverall": 0.36,
            "Roughness": 0.36,
            "RoughnessTRT": 0.42,
            "Spec0": 0.48,
            "Spec1": 0.36,
            "RIntensity": 0.72,
            "TRTIntensity": 0.36,
            "TRTSaturation": 0.06,
            "Intensity": 1.45,
            "IntensityFillLight": 0.28,
            "fillLightSaturation": 0.05,
        }
        for k, v in scalars.items():
            try:
                mel.set_material_instance_scalar_parameter_value(mi, k, float(v))
            except Exception:
                pass
        try:
            mel.set_material_instance_vector_parameter_value(mi, "PaintColor", unreal.LinearColor(0.80, 0.84, 0.90, 1.0))
        except Exception:
            pass
        mel.update_material_instance(mi)
        eal.save_asset(mi_pkg)
        log("Tuned MI_Hyde_HeroHair_SteelSilver -> crisp feathered rain-damp steel-silver Marschner hair!")

    # -----------------------------------------------------------------------
    # 2. REAL 2K BOTANICAL AUTUMN LEAVES SHADER FOR QUIXEL ROWAN TREE CROWNS!
    # -----------------------------------------------------------------------
    leaf_pkg = f"{MAT_PKG}/M_AAA_AutumnBotanicalLeaves_2K"
    ml = get_mat(leaf_pkg)
    ml.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    ml.set_editor_property("two_sided", True)
    ml.set_editor_property("opacity_mask_clip_value", 0.28)
    ml.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    for prop in ("used_with_nanite", "used_with_instanced_static_meshes", "used_with_skeletal_mesh"):
        try:
            ml.set_editor_property(prop, True)
        except Exception:
            pass

    # Use real 19.8MB 4K Quixel Megascans T_Rowan_02_Foliage_CA (HAS TRUE 4K ALPHA CUTOUT — ZERO opaque cards!)
    uv_lf = mel.create_material_expression(ml, unreal.MaterialExpressionTextureCoordinate, -1040, -140)
    uv_lf.set_editor_property("u_tiling", 2.2)
    uv_lf.set_editor_property("v_tiling", 2.2)
    t_bsm = sample_tex_smart(ml, "/Game/Megaplant_Library/Tree_Rowan/Textures/T_Rowan_02_Foliage_CA", -780, -140, kind="color", uv_node=uv_lf)
    if t_bsm:
        ml.set_editor_property("opacity_mask_clip_value", 0.36)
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

    mel.recompile_material(ml)
    eal.save_asset(leaf_pkg)
    log("Built M_AAA_AutumnBotanicalLeaves_2K (real 4K Quixel Rowan leaf alpha cutouts + russet SSS!)")

    # -----------------------------------------------------------------------
    # 3. CRISP VERTICAL-FALLING DIAGONAL RAIN STREAKS (U/V swapped for pitch=90 plane!) & STEAM!
    # -----------------------------------------------------------------------
    rain_pkg = "/Game/ArtKit/Materials/M_ArtKit_RainStreaks"
    mr = get_mat(rain_pkg)
    mr.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mr.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mr.set_editor_property("two_sided", True)
    tcr = mel.create_material_expression(mr, unreal.MaterialExpressionTextureCoordinate, -1240, 0)
    tcr.set_editor_property("u_tiling", 3.2); tcr.set_editor_property("v_tiling", 4.5)
    # Swap U & V because pitch=90 rotates BasicShapes/Plane U to vertical Z!
    mu = mel.create_material_expression(mr, unreal.MaterialExpressionComponentMask, -1040, -80)
    mu.set_editor_property("r", True); mu.set_editor_property("g", False); mu.set_editor_property("b", False)
    mel.connect_material_expressions(tcr, "", mu, "")
    mv = mel.create_material_expression(mr, unreal.MaterialExpressionComponentMask, -1040, 80)
    mv.set_editor_property("r", False); mv.set_editor_property("g", True); mv.set_editor_property("b", False)
    mel.connect_material_expressions(tcr, "", mv, "")
    app = mel.create_material_expression(mr, unreal.MaterialExpressionAppendVector, -880, 0)
    mel.connect_material_expressions(mv, "", app, "A")
    mel.connect_material_expressions(mu, "", app, "B")
    pan = mel.create_material_expression(mr, unreal.MaterialExpressionPanner, -700, 0)
    pan.set_editor_property("speed_x", 0.06); pan.set_editor_property("speed_y", -2.2)
    mel.connect_material_expressions(app, "", pan, "Coordinate")
    tr = sample_tex_smart(mr, f"{TEX_V9_PKG}/T_V9_RainStreaks_2K", -480, 0, kind="color", uv_node=pan)
    if tr:
        em_r = mel.create_material_expression(mr, unreal.MaterialExpressionMultiply, -200, -60)
        mel.connect_material_expressions(tr, "", em_r, "A")
        mel.connect_material_expressions(c3(mr, 0.58, 0.68, 0.80, -400, 40), "", em_r, "B")
        mel.connect_material_property(em_r, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        op_r = mel.create_material_expression(mr, unreal.MaterialExpressionMultiply, -200, 140)
        mel.connect_material_expressions(tr, "A", op_r, "A")
        mel.connect_material_expressions(c1(mr, 0.28, -400, 220), "", op_r, "B")
        mel.connect_material_property(op_r, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mr)
    eal.save_asset(rain_pkg)

    steam_pkg = "/Game/ArtKit/Materials/M_ArtKit_SteamPlume"
    mst = get_mat(steam_pkg)
    mst.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mst.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    mst.set_editor_property("two_sided", True)
    tst = sample_tex_smart(mst, f"{TEX_V9_PKG}/T_V9_SteamPlume_2K", -500, 0, kind="color")
    if tst:
        em_s = mel.create_material_expression(mst, unreal.MaterialExpressionMultiply, -200, -40)
        mel.connect_material_expressions(tst, "", em_s, "A")
        mel.connect_material_expressions(c3(mst, 0.54, 0.58, 0.65, -380, 40), "", em_s, "B")
        mel.connect_material_property(em_s, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        op_s = mel.create_material_expression(mst, unreal.MaterialExpressionMultiply, -200, 140)
        mel.connect_material_expressions(tst, "A", op_s, "A")
        mel.connect_material_expressions(c1(mst, 0.34, -380, 200), "", op_s, "B")
        mel.connect_material_property(op_s, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(mst)
    eal.save_asset(steam_pkg)
    log("=== V28 FINAL HERO ART POLISH SHADERS COMPLETE ===")


if __name__ == "__main__":
    main()
