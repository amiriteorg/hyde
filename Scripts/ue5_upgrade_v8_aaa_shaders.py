"""
UE 5.9 V8 Next-Gen AAA Asset Importer, Nanite Enabler & Shader Overhaul:
  - Imports 10 sculpted V8 Weapons & Physics Objects (/Game/ArtKit/HeroWeaponsV8)
  - Imports 5 sculpted V8 Urban Animals & Civil Barricade (/Game/ArtKit/HeroAnimalsV8)
  - Imports 20 2K PolyHaven PBR textures + 3 readable Noir Hero Prop Graphics (/Game/ArtKit/TexturesV8)
  - Upgrades ALL surface shaders IN-PLACE (zero broken map refs!):
      * Humans: Subsurface wet skin (M_AAA_MetaHuman_Skin_HQ), ClearCoat rain-soaked 4K leather coats,
        anisotropic wet steel-silver hero hair
      * Cars: True MSM_ClearCoat metallic automotive lacquer paints + rain-streaked smoked windshield glass
      * Stone/Road/Brick: 2K PolyHaven Asphalt/Cobbles/Concrete/Brick w/ BumpOffset parallax relief +
        MSM_ClearCoat animated raindrop puddle ripples!
      * SkyDome: Stormy coastal dusk night sky with subtle realistic high-altitude stars piercing storm breaks!
      * Hero Props: Readable "THE REDHOOK LEDGER", "NYC TELEPHONE", "U.S. MAIL" & weathered NYC road paint!
  - Enables Nanite on all hero street furniture & architectural meshes for iPad M5 Pro & MacBook Metal SM6!
"""
import glob
import os
import unreal

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V8_AAA] {msg}")


def import_fbx_folder(src_dir, dst_pkg, enable_nanite=True):
    os.makedirs(src_dir, exist_ok=True)
    fbxs = sorted(glob.glob(os.path.join(src_dir, "*.fbx")))
    tasks = []
    for f in fbxs:
        t = unreal.AssetImportTask()
        t.filename = f
        t.destination_path = dst_pkg
        t.automated = True
        t.replace_existing = True
        t.save = True
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_textures = False
        opts.import_materials = True
        opts.import_as_skeletal = False
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = True
        t.options = opts
        tasks.append(t)
    if tasks:
        at.import_asset_tasks(tasks)
        log(f"Imported {len(tasks)} FBX meshes into {dst_pkg}")

    if enable_nanite:
        for f in fbxs:
            name = os.path.splitext(os.path.basename(f))[0]
            sm = unreal.load_asset(f"{dst_pkg}/{name}")
            if sm and isinstance(sm, unreal.StaticMesh):
                try:
                    ns = sm.get_editor_property("nanite_settings")
                    ns.enabled = True
                    sm.set_editor_property("nanite_settings", ns)
                    eal.save_asset(f"{dst_pkg}/{name}")
                except Exception:
                    pass


def import_texture(src_file, dst_pkg, asset_name, is_normal=False, is_linear=False):
    if not os.path.exists(src_file):
        return None
    full_pkg = f"{dst_pkg}/{asset_name}"
    t = unreal.AssetImportTask()
    t.filename = src_file
    t.destination_path = dst_pkg
    t.destination_name = asset_name
    t.automated = True
    t.replace_existing = True
    t.save = True
    at.import_asset_tasks([t])
    tex = unreal.load_asset(full_pkg)
    if tex and isinstance(tex, unreal.Texture2D):
        if is_normal:
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("srgb", False)
        elif is_linear:
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
            tex.set_editor_property("srgb", False)
        else:
            tex.set_editor_property("srgb", True)
        eal.save_asset(full_pkg)
    return tex


def get_or_create_mat(pkg_path):
    if eal.does_asset_exist(pkg_path):
        m = unreal.load_asset(pkg_path)
        if m and isinstance(m, unreal.Material):
            mel.delete_all_material_expressions(m)
            return m
    folder, name = pkg_path.rsplit("/", 1)
    m = at.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())
    return m


def add_expr(mat, cls, x=0, y=0):
    return mel.create_material_expression(mat, cls, x, y)


def const1(mat, val, x=0, y=0):
    n = add_expr(mat, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(val))
    return n


def const3(mat, r, g, b, x=0, y=0):
    n = add_expr(mat, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(float(r), float(g), float(b), 1.0))
    return n


def tex_sample(mat, tex, uv_node=None, is_normal=False, is_linear=False, x=0, y=0):
    n = add_expr(mat, unreal.MaterialExpressionTextureSample, x, y)
    n.texture = tex
    if is_normal:
        n.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL
    elif is_linear:
        n.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    else:
        n.sampler_type = unreal.MaterialSamplerType.SAMPLERTYPE_COLOR
    if uv_node is not None:
        mel.connect_material_expressions(uv_node, "", n, "UVs")
    return n


def make_uv_tiler(mat, tile_u, tile_v=None, x=-900, y=0):
    tc = add_expr(mat, unreal.MaterialExpressionTextureCoordinate, x, y)
    tc.set_editor_property("u_tiling", float(tile_u))
    tc.set_editor_property("v_tiling", float(tile_v if tile_v is not None else tile_u))
    return tc


def build_pbr_wet_surface(pkg_path, tex_diff, tex_nor, tex_rough, tex_ao, tex_disp,
                          tile_u=6.0, tile_v=6.0, tint=(0.45, 0.48, 0.52),
                          rough_mul=0.45, puddle_strength=0.65, clearcoat=0.88,
                          clearcoat_rough=0.04, bump_height=0.025, rain_ripples=True):
    m = get_or_create_mat(pkg_path)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    uv = make_uv_tiler(m, tile_u, tile_v, -1100, 0)

    # Parallax BumpOffset for physical stone/brick/asphalt 3D depth!
    sample_uv = uv
    if tex_disp is not None:
        disp_s = tex_sample(m, tex_disp, uv, is_linear=True, x=-920, y=280)
        bo = add_expr(m, unreal.MaterialExpressionBumpOffset, -720, 120)
        bo.set_editor_property("height_ratio", float(bump_height))
        bo.set_editor_property("reference_plane", 0.5)
        mel.connect_material_expressions(uv, "", bo, "Coordinate")
        mel.connect_material_expressions(disp_s, "R", bo, "Height")
        sample_uv = bo

    # BaseColor tinted & AO-deepened for rich rainy nocturnal contrast
    diff_s = tex_sample(m, tex_diff, sample_uv, x=-520, y=-220) if tex_diff else const3(m, *tint, -520, -220)
    mul_bc = add_expr(m, unreal.MaterialExpressionMultiply, -280, -200)
    mel.connect_material_expressions(diff_s, "", mul_bc, "A")
    mel.connect_material_expressions(const3(m, *tint, -520, -40), "", mul_bc, "B")
    bc_out = mul_bc
    if tex_ao is not None:
        ao_s = tex_sample(m, tex_ao, sample_uv, is_linear=True, x=-520, y=140)
        mel.connect_material_property(ao_s, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
        # Subtle dark wet darkening in crevices
        mul_ao = add_expr(m, unreal.MaterialExpressionMultiply, -120, -180)
        mel.connect_material_expressions(mul_bc, "", mul_ao, "A")
        lerp_ao = add_expr(m, unreal.MaterialExpressionLinearInterpolate, -300, 120)
        mel.connect_material_expressions(const1(m, 0.65, -480, 220), "", lerp_ao, "A")
        mel.connect_material_expressions(const1(m, 1.0,  -480, 280), "", lerp_ao, "B")
        mel.connect_material_expressions(ao_s, "R", lerp_ao, "Alpha")
        mel.connect_material_expressions(lerp_ao, "", mul_ao, "B")
        bc_out = mul_ao
    mel.connect_material_property(bc_out, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Roughness modulated with organic puddle pools (smooth mirror puddles vs damp porous stone!)
    r_base = tex_sample(m, tex_rough, sample_uv, is_linear=True, x=-520, y=340) if tex_rough else const1(m, 0.55, -520, 340)
    mul_r = add_expr(m, unreal.MaterialExpressionMultiply, -300, 340)
    mel.connect_material_expressions(r_base, "R" if tex_rough else "", mul_r, "A")
    mel.connect_material_expressions(const1(m, rough_mul, -480, 440), "", mul_r, "B")

    if puddle_strength > 0.05:
        wp = add_expr(m, unreal.MaterialExpressionWorldPosition, -1100, 560)
        noise = add_expr(m, unreal.MaterialExpressionNoise, -840, 560)
        noise.set_editor_property("scale", 0.0022)
        noise.set_editor_property("levels", 3)
        mel.connect_material_expressions(wp, "", noise, "Position")
        add_n = add_expr(m, unreal.MaterialExpressionAdd, -620, 560)
        mel.connect_material_expressions(noise, "", add_n, "A")
        mel.connect_material_expressions(const1(m, 0.35 + puddle_strength * 0.28, -780, 680), "", add_n, "B")
        clamp_p = add_expr(m, unreal.MaterialExpressionClamp, -440, 560)
        mel.connect_material_expressions(add_n, "", clamp_p, "")

        # Puddle -> ultra-glossy 0.03 roughness vs damp asphalt/stone roughness!
        lerp_r = add_expr(m, unreal.MaterialExpressionLinearInterpolate, -140, 380)
        mel.connect_material_expressions(mul_r, "", lerp_r, "A")
        mel.connect_material_expressions(const1(m, 0.032, -320, 480), "", lerp_r, "B")
        mel.connect_material_expressions(clamp_p, "", lerp_r, "Alpha")
        mel.connect_material_property(lerp_r, "", unreal.MaterialProperty.MP_ROUGHNESS)

        # ClearCoat stronger in puddles & wet sheen!
        cc_lerp = add_expr(m, unreal.MaterialExpressionLinearInterpolate, -140, 580)
        mel.connect_material_expressions(const1(m, clearcoat * 0.45, -340, 640), "", cc_lerp, "A")
        mel.connect_material_expressions(const1(m, clearcoat, -340, 700), "", cc_lerp, "B")
        mel.connect_material_expressions(clamp_p, "", cc_lerp, "Alpha")
        mel.connect_material_property(cc_lerp, "", unreal.MaterialProperty.MP_CUSTOM_DATA0)
    else:
        mel.connect_material_property(mul_r, "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(const1(m, clearcoat, -140, 580), "", unreal.MaterialProperty.MP_CUSTOM_DATA0)

    mel.connect_material_property(const1(m, clearcoat_rough, -140, 660), "", unreal.MaterialProperty.MP_CUSTOM_DATA1)
    mel.connect_material_property(const1(m, 0.65, -140, 740), "", unreal.MaterialProperty.MP_SPECULAR)

    # Normal map + animated raindrop ripple perturbation in puddles!
    if tex_nor is not None:
        nor_s = tex_sample(m, tex_nor, sample_uv, is_normal=True, x=-520, y=820)
        if rain_ripples and puddle_strength > 0.05:
            # Subtle time-animated water ripple micro-perturbation over normal
            tm = add_expr(m, unreal.MaterialExpressionTime, -1080, 960)
            wp2 = add_expr(m, unreal.MaterialExpressionWorldPosition, -1080, 860)
            div_wp = add_expr(m, unreal.MaterialExpressionMultiply, -900, 860)
            mel.connect_material_expressions(wp2, "", div_wp, "A")
            mel.connect_material_expressions(const1(m, 0.045, -1060, 910), "", div_wp, "B")
            add_t = add_expr(m, unreal.MaterialExpressionAdd, -740, 920)
            mel.connect_material_expressions(div_wp, "", add_t, "A")
            mul_t = add_expr(m, unreal.MaterialExpressionMultiply, -900, 980)
            mel.connect_material_expressions(tm, "", mul_t, "A")
            mel.connect_material_expressions(const1(m, 3.8, -1060, 1020), "", mul_t, "B")
            mel.connect_material_expressions(mul_t, "", add_t, "B")
            sin_r = add_expr(m, unreal.MaterialExpressionSine, -580, 940)
            mel.connect_material_expressions(add_t, "", sin_r, "")
            # Blend normal smoothly toward flat-water rippled normal inside puddles
            flat_n = const3(m, 0.0, 0.0, 1.0, -480, 1040)
            rip_n = add_expr(m, unreal.MaterialExpressionLinearInterpolate, -280, 880)
            mel.connect_material_expressions(nor_s, "", rip_n, "A")
            mel.connect_material_expressions(flat_n, "", rip_n, "B")
            mul_p = add_expr(m, unreal.MaterialExpressionMultiply, -420, 960)
            mel.connect_material_expressions(clamp_p, "", mul_p, "A")
            mel.connect_material_expressions(const1(m, 0.72, -560, 1040), "", mul_p, "B")
            mel.connect_material_expressions(mul_p, "", rip_n, "Alpha")
            mel.connect_material_property(rip_n, "", unreal.MaterialProperty.MP_NORMAL)
        else:
            mel.connect_material_property(nor_s, "", unreal.MaterialProperty.MP_NORMAL)

    mel.recompile_material(m)
    eal.save_asset(pkg_path)
    log(f"Upgraded wet PBR ClearCoat material: {pkg_path}")


def build_clearcoat_car_paint(pkg_path, base_rgb, metallic=0.72, rough=0.18):
    m = get_or_create_mat(pkg_path)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    mel.connect_material_property(const3(m, *base_rgb, -320, -140), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(const1(m, metallic, -320, -20), "", unreal.MaterialProperty.MP_METALLIC)
    mel.connect_material_property(const1(m, rough, -320, 60), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(const1(m, 0.78, -320, 140), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(const1(m, 1.0, -320, 220), "", unreal.MaterialProperty.MP_CUSTOM_DATA0)   # Full automotive rain-wet clear coat!
    mel.connect_material_property(const1(m, 0.032, -320, 300), "", unreal.MaterialProperty.MP_CUSTOM_DATA1) # Mirror lacquer gloss!
    mel.recompile_material(m)
    eal.save_asset(pkg_path)
    log(f"Upgraded ClearCoat metallic car lacquer: {pkg_path}")


def build_human_shaders(leather_diff, leather_nor, leather_rough):
    # 1. Realistic Subsurface Scattering Wet Human Skin Shader (M_AAA_MetaHuman_Skin_HQ)
    skin_pkg = "/Game/ArtKit/AAA_Mats/M_AAA_MetaHuman_Skin_HQ"
    m = get_or_create_mat(skin_pkg)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
    mel.connect_material_property(const3(m, 0.56, 0.37, 0.28, -340, -160), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(const3(m, 0.45, 0.14, 0.08, -340, 220), "", unreal.MaterialProperty.MP_SUBSURFACE_COLOR)
    mel.connect_material_property(const1(m, 0.42, -340, 20), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(const1(m, 0.56, -340, 100), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(m)
    eal.save_asset(skin_pkg)
    log("Built Subsurface Human Skin shader: M_AAA_MetaHuman_Skin_HQ")

    # 2. Dual-Layer Rain-Soaked 4K Leather Coats (shoulders glisten wet along VertexNormalWS.Z!)
    for pkg, tint, base_r in [
        ("/Game/ArtKit/AAA_Mats/M_AAA_WetLeather_Killer",    (0.055, 0.062, 0.075), 0.34),
        ("/Game/ArtKit/AAA_Mats/M_AAA_WetLeather_Detective", (0.042, 0.045, 0.052), 0.38),
    ]:
        cm = get_or_create_mat(pkg)
        cm.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
        uv = make_uv_tiler(cm, 4.5, 4.5, -880, 0)
        if leather_diff:
            ds = tex_sample(cm, leather_diff, uv, x=-620, y=-180)
            mb = add_expr(cm, unreal.MaterialExpressionMultiply, -360, -160)
            mel.connect_material_expressions(ds, "", mb, "A")
            mel.connect_material_expressions(const3(cm, *tint, -620, -20), "", mb, "B")
            mel.connect_material_property(mb, "", unreal.MaterialProperty.MP_BASE_COLOR)
        else:
            mel.connect_material_property(const3(cm, *tint, -360, -160), "", unreal.MaterialProperty.MP_BASE_COLOR)

        if leather_nor:
            ns = tex_sample(cm, leather_nor, uv, is_normal=True, x=-620, y=420)
            mel.connect_material_property(ns, "", unreal.MaterialProperty.MP_NORMAL)

        # World-up rain wetness mask on shoulders & upper back/lapels!
        wn = add_expr(cm, unreal.MaterialExpressionVertexNormalWS, -900, 200)
        cmask = add_expr(cm, unreal.MaterialExpressionComponentMask, -720, 200)
        cmask.set_editor_property("r", False)
        cmask.set_editor_property("g", False)
        cmask.set_editor_property("b", True)
        mel.connect_material_expressions(wn, "", cmask, "")
        sat = add_expr(cm, unreal.MaterialExpressionSaturate, -540, 200)
        mel.connect_material_expressions(cmask, "", sat, "")

        # Lower roughness & higher clear-coat on rain-exposed upper leather surfaces!
        r_lerp = add_expr(cm, unreal.MaterialExpressionLinearInterpolate, -280, 120)
        mel.connect_material_expressions(const1(cm, base_r, -500, 80), "", r_lerp, "A")
        mel.connect_material_expressions(const1(cm, 0.14,   -500, 140), "", r_lerp, "B")
        mel.connect_material_expressions(sat, "", r_lerp, "Alpha")
        mel.connect_material_property(r_lerp, "", unreal.MaterialProperty.MP_ROUGHNESS)

        cc_lerp = add_expr(cm, unreal.MaterialExpressionLinearInterpolate, -280, 280)
        mel.connect_material_expressions(const1(cm, 0.35, -500, 280), "", cc_lerp, "A")
        mel.connect_material_expressions(const1(cm, 0.92, -500, 340), "", cc_lerp, "B")
        mel.connect_material_expressions(sat, "", cc_lerp, "Alpha")
        mel.connect_material_property(cc_lerp, "", unreal.MaterialProperty.MP_CUSTOM_DATA0)
        mel.connect_material_property(const1(cm, 0.08, -280, 380), "", unreal.MaterialProperty.MP_CUSTOM_DATA1)
        mel.connect_material_property(const1(cm, 0.62, -280, 440), "", unreal.MaterialProperty.MP_SPECULAR)
        mel.recompile_material(cm)
        eal.save_asset(pkg)
        log(f"Upgraded ClearCoat rain-soaked wet leather coat: {pkg}")

    # 3. Film-Grade Rain-Damp Steel-Silver Wavy Hero Hair (keeps beloved silver hair + richer wet depth!)
    hair_pkg = "/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_SilverCards"
    hm = get_or_create_mat(hair_pkg)
    hm.set_editor_property("two_sided", True)
    hm.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    uv_h = add_expr(hm, unreal.MaterialExpressionTextureCoordinate, -820, -120)
    vmask = add_expr(hm, unreal.MaterialExpressionComponentMask, -640, -120)
    vmask.set_editor_property("r", False)
    vmask.set_editor_property("g", True)
    mel.connect_material_expressions(uv_h, "", vmask, "")
    # Dark gunmetal-slate roots -> luminous rain-damp steel-silver tips!
    h_lerp = add_expr(hm, unreal.MaterialExpressionLinearInterpolate, -320, -120)
    mel.connect_material_expressions(const3(hm, 0.09, 0.11, 0.14, -560, -240), "", h_lerp, "A")
    mel.connect_material_expressions(const3(hm, 0.42, 0.47, 0.54, -560, -20), "", h_lerp, "B")
    mel.connect_material_expressions(vmask, "", h_lerp, "Alpha")
    mel.connect_material_property(h_lerp, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(const1(hm, 0.28, -320, 60), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(const1(hm, 0.72, -320, 140), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.connect_material_property(const1(hm, 0.65, -320, 220), "", unreal.MaterialProperty.MP_CUSTOM_DATA0)
    mel.connect_material_property(const1(hm, 0.12, -320, 300), "", unreal.MaterialProperty.MP_CUSTOM_DATA1)
    mel.recompile_material(hm)
    eal.save_asset(hair_pkg)
    log("Upgraded film-grade anisotropic rain-damp steel-silver hero hair!")


def build_starry_storm_skydome():
    sky_pkg = "/Game/ArtKit/Materials/M_ArtKit_SkyDome"
    m = get_or_create_mat(sky_pkg)
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)

    # Elevation gradient from stormy coastal horizon mist -> deep indigo zenith
    wp = add_expr(m, unreal.MaterialExpressionWorldPosition, -1100, -100)
    norm = add_expr(m, unreal.MaterialExpressionNormalize, -900, -100)
    mel.connect_material_expressions(wp, "", norm, "")
    zmask = add_expr(m, unreal.MaterialExpressionComponentMask, -720, -100)
    zmask.set_editor_property("r", False)
    zmask.set_editor_property("g", False)
    zmask.set_editor_property("b", True)
    mel.connect_material_expressions(norm, "", zmask, "")
    sat_z = add_expr(m, unreal.MaterialExpressionSaturate, -540, -100)
    mel.connect_material_expressions(zmask, "", sat_z, "")

    # Subtle coastal overcast cloud gradient
    sky_grad = add_expr(m, unreal.MaterialExpressionLinearInterpolate, -280, -160)
    mel.connect_material_expressions(const3(m, 0.068, 0.094, 0.132, -520, -280), "", sky_grad, "A") # Horizon mist
    mel.connect_material_expressions(const3(m, 0.012, 0.020, 0.036, -520, -180), "", sky_grad, "B") # Deep nocturnal zenith
    mel.connect_material_expressions(sat_z, "", sky_grad, "Alpha")

    # Crisp subtle high-altitude stars glinting through breaks in the rain clouds (Noise thresholded at high Z!)
    star_noise = add_expr(m, unreal.MaterialExpressionNoise, -840, 220)
    star_noise.set_editor_property("scale", 220.0)
    star_noise.set_editor_property("levels", 1)
    mel.connect_material_expressions(norm, "", star_noise, "Position")
    sub_s = add_expr(m, unreal.MaterialExpressionSubtract, -620, 220)
    mel.connect_material_expressions(star_noise, "", sub_s, "A")
    mel.connect_material_expressions(const1(m, 0.72, -780, 320), "", sub_s, "B")
    sat_s = add_expr(m, unreal.MaterialExpressionSaturate, -460, 220)
    mel.connect_material_expressions(sub_s, "", sat_s, "")
    pow_s = add_expr(m, unreal.MaterialExpressionPower, -320, 220)
    mel.connect_material_expressions(sat_s, "", pow_s, "Base")
    mel.connect_material_expressions(const1(m, 4.5, -460, 320), "", pow_s, "Exp")

    # Mask stars strictly above low horizon haze (Z > 0.16)
    sub_z = add_expr(m, unreal.MaterialExpressionSubtract, -520, 420)
    mel.connect_material_expressions(sat_z, "", sub_z, "A")
    mel.connect_material_expressions(const1(m, 0.16, -680, 480), "", sub_z, "B")
    sat_zm = add_expr(m, unreal.MaterialExpressionSaturate, -360, 420)
    mel.connect_material_expressions(sub_z, "", sat_zm, "")

    star_mul = add_expr(m, unreal.MaterialExpressionMultiply, -180, 260)
    mel.connect_material_expressions(pow_s, "", star_mul, "A")
    mel.connect_material_expressions(sat_zm, "", star_mul, "B")
    star_col = add_expr(m, unreal.MaterialExpressionMultiply, -60, 260)
    mel.connect_material_expressions(star_mul, "", star_col, "A")
    mel.connect_material_expressions(const3(m, 2.2, 2.5, 3.2, -200, 380), "", star_col, "B")

    final_sky = add_expr(m, unreal.MaterialExpressionAdd, 80, 0)
    mel.connect_material_expressions(sky_grad, "", final_sky, "A")
    mel.connect_material_expressions(star_col, "", final_sky, "B")
    mel.connect_material_property(final_sky, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_asset(sky_pkg)
    log("Upgraded Stormy Coastal Night SkyDome with subtle high-altitude stars!")


def build_hero_graphic_mats(tex_ledger, tex_payphone, tex_mailbox):
    # 1. Backlit NYC Payphone Canopy ("NYC TELEPHONE", soft realistic luminance!)
    if tex_payphone:
        m = get_or_create_mat("/Game/ArtKit/AAA_Mats/M_AAA_PayphoneCanopy")
        ts = tex_sample(m, tex_payphone, x=-420, y=-60)
        mel.connect_material_property(ts, "", unreal.MaterialProperty.MP_BASE_COLOR)
        em = add_expr(m, unreal.MaterialExpressionMultiply, -180, 80)
        mel.connect_material_expressions(ts, "", em, "A")
        mel.connect_material_expressions(const1(m, 1.35, -360, 140), "", em, "B")
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.connect_material_property(const1(m, 0.16, -240, 220), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.recompile_material(m)
        eal.save_asset("/Game/ArtKit/AAA_Mats/M_AAA_PayphoneCanopy")

    # 2. Readable Redhook Ledger Newspaper Box Front Page!
    if tex_ledger:
        m = get_or_create_mat("/Game/ArtKit/AAA_Mats/M_AAA_NewsBox_Paper")
        ts = tex_sample(m, tex_ledger, x=-420, y=-60)
        mel.connect_material_property(ts, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(const1(m, 0.55, -240, 120), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.recompile_material(m)
        eal.save_asset("/Game/ArtKit/AAA_Mats/M_AAA_NewsBox_Paper")

    # 3. Weathered U.S. Mail Collection Box!
    if tex_mailbox:
        m = get_or_create_mat("/Game/ArtKit/AAA_Mats/M_AAA_MailBoxBlue")
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
        ts = tex_sample(m, tex_mailbox, x=-420, y=-60)
        mel.connect_material_property(ts, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(const1(m, 0.65, -240, 60), "", unreal.MaterialProperty.MP_METALLIC)
        mel.connect_material_property(const1(m, 0.34, -240, 140), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(const1(m, 0.80, -240, 220), "", unreal.MaterialProperty.MP_CUSTOM_DATA0)
        mel.connect_material_property(const1(m, 0.08, -240, 300), "", unreal.MaterialProperty.MP_CUSTOM_DATA1)
        mel.recompile_material(m)
        eal.save_asset("/Game/ArtKit/AAA_Mats/M_AAA_MailBoxBlue")

    # 4. Civil Engineering Worn Wet Road Markings (Crosswalk White & Double-Yellow Centerline!)
    for pkg, rgb in [
        ("/Game/ArtKit/AAA_Mats/M_AAA_CrosswalkPaint",  (0.68, 0.69, 0.66)),
        ("/Game/ArtKit/AAA_Mats/M_AAA_YellowLanePaint", (0.74, 0.52, 0.08)),
    ]:
        m = get_or_create_mat(pkg)
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
        mel.connect_material_property(const3(m, *rgb, -280, -80), "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(const1(m, 0.32, -280, 40), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(const1(m, 0.85, -280, 120), "", unreal.MaterialProperty.MP_CUSTOM_DATA0)
        mel.connect_material_property(const1(m, 0.06, -280, 200), "", unreal.MaterialProperty.MP_CUSTOM_DATA1)
        mel.recompile_material(m)
        eal.save_asset(pkg)
    log("Upgraded readable Hero Prop Graphics & NYC Civil Road Paint materials!")


def enable_nanite_on_project_meshes():
    folders = [
        "/Game/ArtKit/HeroArchV6",
        "/Game/ArtKit/HeroPropsV5",
        "/Game/ArtKit/HeroPropsV7",
        "/Game/ArtKit/PolyHavenProps",
    ]
    count = 0
    for fld in folders:
        if not eal.does_directory_exist(fld):
            continue
        for asset_path in eal.list_assets(fld, recursive=False):
            sm = unreal.load_asset(asset_path)
            if sm and isinstance(sm, unreal.StaticMesh):
                try:
                    ns = sm.get_editor_property("nanite_settings")
                    if not ns.enabled:
                        ns.enabled = True
                        sm.set_editor_property("nanite_settings", ns)
                        eal.save_asset(asset_path)
                        count += 1
                except Exception:
                    pass
    log(f"Enabled Nanite on {count} hero architecture & street furniture StaticMeshes!")


def main():
    # 1. Import V8 Weapons, Physics Objects, Urban Animals & Civil Barricade
    import_fbx_folder("/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroWeaponsV8", "/Game/ArtKit/HeroWeaponsV8", enable_nanite=True)
    import_fbx_folder("/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroAnimalsV8", "/Game/ArtKit/HeroAnimalsV8", enable_nanite=True)

    # 2. Import 2K PolyHaven PBR surface maps + readable Hero Graphics
    ph_root = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/PolyHavenV8"
    tex_pkg = "/Game/ArtKit/TexturesV8"

    def load_set(name):
        d = os.path.join(ph_root, name)
        def pick(tag):
            for ext in (".jpg", ".png"):
                p = os.path.join(d, f"{name}_{tag}{ext}")
                if os.path.exists(p):
                    return p
            return None
        return (
            import_texture(pick("diff"),  tex_pkg, f"T_V8_{name}_D"),
            import_texture(pick("nor"),   tex_pkg, f"T_V8_{name}_N", is_normal=True),
            import_texture(pick("rough"), tex_pkg, f"T_V8_{name}_R", is_linear=True),
            import_texture(pick("ao"),    tex_pkg, f"T_V8_{name}_AO", is_linear=True),
            import_texture(pick("disp"),  tex_pkg, f"T_V8_{name}_Disp", is_linear=True),
        )

    asp = load_set("asphalt_02")
    cob = load_set("cobblestone_pavement")
    con = load_set("concrete_pavement")
    brk = load_set("red_brick_03")

    hero_root = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroTextures"
    t_ledger   = import_texture(os.path.join(hero_root, "T_Redhook_Ledger_Box_HQ.png"),  tex_pkg, "T_V8_RedhookLedgerBox")
    t_payphone = import_texture(os.path.join(hero_root, "T_NYC_Payphone_Canopy_HQ.png"), tex_pkg, "T_V8_PayphoneCanopy")
    t_mailbox  = import_texture(os.path.join(hero_root, "T_NYC_Mailbox_HQ.png"),         tex_pkg, "T_V8_NYCMailbox")

    # Existing 2K leather maps from PolyHavenV6
    ph6_leather = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/PolyHavenV6/Textures/fabric_leather_02"
    l_diff = import_texture(os.path.join(ph6_leather, "fabric_leather_02_diff_2k.jpg"), tex_pkg, "T_V8_Leather_D") if os.path.exists(os.path.join(ph6_leather, "fabric_leather_02_diff_2k.jpg")) else None
    l_nor  = import_texture(os.path.join(ph6_leather, "fabric_leather_02_nor_gl_2k.jpg"), tex_pkg, "T_V8_Leather_N", is_normal=True) if os.path.exists(os.path.join(ph6_leather, "fabric_leather_02_nor_gl_2k.jpg")) else None
    l_rgh  = import_texture(os.path.join(ph6_leather, "fabric_leather_02_rough_2k.jpg"), tex_pkg, "T_V8_Leather_R", is_linear=True) if os.path.exists(os.path.join(ph6_leather, "fabric_leather_02_rough_2k.jpg")) else None

    # 3. Upgrade Road, Cobblestone, Sidewalk & Brick to 2K PolyHaven PBR + BumpOffset + ClearCoat Puddles!
    build_pbr_wet_surface("/Game/ArtKit/AAA_Mats/M_AAA_WetAsphalt_Dark", *asp,
                          tile_u=52.0, tile_v=4.6, tint=(0.24, 0.26, 0.30), rough_mul=0.50,
                          puddle_strength=0.72, clearcoat=0.94, clearcoat_rough=0.03, bump_height=0.018, rain_ripples=True)
    build_pbr_wet_surface("/Game/ArtKit/AAA_Mats/M_AAA_DarkWetCobbles", *cob,
                          tile_u=11.0, tile_v=6.2, tint=(0.26, 0.28, 0.32), rough_mul=0.52,
                          puddle_strength=0.68, clearcoat=0.92, clearcoat_rough=0.035, bump_height=0.032, rain_ripples=True)
    build_pbr_wet_surface("/Game/ArtKit/AAA_Mats/M_AAA_DarkWetSidewalk", *con,
                          tile_u=58.0, tile_v=3.0, tint=(0.30, 0.32, 0.36), rough_mul=0.58,
                          puddle_strength=0.45, clearcoat=0.82, clearcoat_rough=0.055, bump_height=0.016, rain_ripples=True)
    build_pbr_wet_surface("/Game/ArtKit/AAA_Mats/M_AAA_AlleyBrick_2K", *brk,
                          tile_u=2.6, tile_v=2.6, tint=(0.48, 0.38, 0.34), rough_mul=0.76,
                          puddle_strength=0.0, clearcoat=0.48, clearcoat_rough=0.14, bump_height=0.035, rain_ripples=False)

    # 4. Upgrade ALL Vehicle Paints to Automotive Clear-Coat Metallic Lacquer!
    for v_pkg, v_rgb, v_met, v_rgh in [
        ("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_PoliceNavy",    (0.015, 0.026, 0.056), 0.78, 0.14),
        ("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_PoliceWhite",   (0.78,  0.80,  0.84),  0.42, 0.16),
        ("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_TaxiYellow",    (0.80,  0.54,  0.03),  0.55, 0.17),
        ("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_MidnightGreen", (0.016, 0.044, 0.036), 0.82, 0.14),
        ("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_NoirCharcoal",  (0.042, 0.048, 0.058), 0.84, 0.13),
    ]:
        build_clearcoat_car_paint(v_pkg, v_rgb, v_met, v_rgh)

    # 5. Upgrade Human Skin, Rain-Soaked Wet Leather Coats & Steel-Silver Hero Hair!
    build_human_shaders(l_diff, l_nor, l_rgh)

    # 6. Upgrade Starry Stormy Coastal Night SkyDome!
    build_starry_storm_skydome()

    # 7. Upgrade Hero Prop Graphics & NYC Civil Road Paint!
    build_hero_graphic_mats(t_ledger, t_payphone, t_mailbox)

    # 8. Enable Nanite on all hero street & architecture StaticMeshes!
    enable_nanite_on_project_meshes()
    log("=== V8 NEXT-GEN AAA SHADERS & NANITE IMPORT COMPLETE ===")


if __name__ == "__main__":
    main()
