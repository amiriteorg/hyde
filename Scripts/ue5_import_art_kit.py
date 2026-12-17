"""
UE 5.9 Headless Importer & Shader Builder — Redhook Art-Match Kit
-----------------------------------------------------------------
Imports:
  - 16 Redhook Architectural Landmark & Prop StaticMeshes -> /Game/ArtKit/Meshes/
  - 11 Crisp Textures (Signs, Crime Tape, Evidence Tents, Luminol, Rain, Steam, WetCoat N/R) -> /Game/ArtKit/Textures/
  - 6 Sculpted Rain-Wet Character Meshes + Self-Contained Rigged Killer + Idle/Walk Anims -> /Game/ArtKit/Characters/

Builds & wires AAA coastal-noir rainy PBR Materials under /Game/ArtKit/Materials/:
  - M_ArtKit_WetAsphalt_Puddles (flattened normal + world-space puddle mask -> ZERO pixel fireflies!)
  - M_ArtKit_WetCobblestone & M_ArtKit_WetConcrete
  - M_Kit_* architectural & diner materials
  - M_ArtKit_WetCoat_Dark & M_ArtKit_WetTrench (rain-droplet micro-normal + wet specular, SkeletalMesh enabled!)
  - M_ArtKit_SkyDome, M_ArtKit_RainStreaks, M_ArtKit_SteamPlume, M_ArtKit_LuminolWipe, M_ArtKit_UVBeam, M_ArtKit_UVWallGlow
  - Police cruiser dark-navy & white/blue livery + red/blue lightbar emissives

Assigns all material slots cleanly onto every imported StaticMesh & SkeletalMesh!
"""
import os
import unreal

PROJECT_ROOT = "/Users/galahad/.invincible-app/projects/hyde"
ART_MESHES = os.path.join(PROJECT_ROOT, "ArtSource/RedhookArtKit/Meshes")
ART_TEXTURES = os.path.join(PROJECT_ROOT, "ArtSource/RedhookArtKit/Textures")
ART_CHARS = os.path.join(PROJECT_ROOT, "ArtSource/RedhookArtKit/Characters")

DEST_MESHES = "/Game/ArtKit/Meshes"
DEST_TEXTURES = "/Game/ArtKit/Textures"
DEST_CHARS = "/Game/ArtKit/Characters"
DEST_MATS = "/Game/ArtKit/Materials"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_ARTKIT] {msg}")


# ---------------------------------------------------------------------------
# 1. IMPORT TEXTURES
# ---------------------------------------------------------------------------
def import_textures():
    tasks = []
    for fn in sorted(os.listdir(ART_TEXTURES)):
        if not fn.lower().endswith(".png"):
            continue
        src = os.path.join(ART_TEXTURES, fn)
        name = os.path.splitext(fn)[0]
        if eal.does_asset_exist(f"{DEST_TEXTURES}/{name}"):
            continue
        t = unreal.AssetImportTask()
        t.filename = src
        t.destination_path = DEST_TEXTURES
        t.destination_name = name
        t.replace_existing = True
        t.automated = True
        t.save = True
        tasks.append(t)
    if tasks:
        at.import_asset_tasks(tasks)
    # Configure Normal & Roughness compression cleanly
    for fn in sorted(os.listdir(ART_TEXTURES)):
        if not fn.lower().endswith(".png"):
            continue
        name = os.path.splitext(fn)[0]
        asset_path = f"{DEST_TEXTURES}/{name}"
        tex = unreal.load_asset(asset_path)
        if not tex:
            continue
        if name.endswith("_N"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("srgb", False)
            eal.save_asset(asset_path)
        elif name.endswith("_R"):
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
            tex.set_editor_property("srgb", False)
            eal.save_asset(asset_path)
    log(f"Imported {len(tasks)} ArtKit textures into {DEST_TEXTURES}")


# ---------------------------------------------------------------------------
# 2. IMPORT STATIC MESHES (16 LANDMARKS + CROUCHING DETECTIVE + UMBRELLA PEDS + OFFICER)
# ---------------------------------------------------------------------------
def import_static_fbx(src_path, dest_folder, asset_name):
    if eal.does_asset_exist(f"{dest_folder}/{asset_name}"):
        return unreal.load_asset(f"{dest_folder}/{asset_name}")
    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_as_skeletal = False
    opts.import_materials = False
    opts.import_textures = False
    opts.import_animations = False
    opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_STATIC_MESH
    sm_data = opts.static_mesh_import_data
    sm_data.combine_meshes = True
    sm_data.auto_generate_collision = True
    sm_data.generate_lightmap_u_vs = True
    sm_data.convert_scene = True
    sm_data.convert_scene_unit = True  # Respects FBX UnitScaleFactor (100 for meters, 1 for cm)!

    task = unreal.AssetImportTask()
    task.filename = src_path
    task.destination_path = dest_folder
    task.destination_name = asset_name
    task.replace_existing = True
    task.automated = True
    task.save = True
    task.options = opts
    at.import_asset_tasks([task])
    return unreal.load_asset(f"{dest_folder}/{asset_name}")


def import_skeletal_and_anims():
    if eal.does_asset_exist(f"{DEST_CHARS}/SKM_Hyde_Killer_Coat") and eal.does_asset_exist(f"{DEST_CHARS}/Anim_Killer_Idle"):
        log("SkeletalMesh & Idle/Walk animations already imported, skipping re-import.")
        return
    # Base Rigged Killer Protagonist (self-contained Skeleton!)
    skm_src = os.path.join(ART_CHARS, "SKM_Hyde_Killer_Coat.fbx")
    opts = unreal.FbxImportUI()
    opts.import_mesh = True
    opts.import_as_skeletal = True
    opts.import_materials = False
    opts.import_textures = False
    opts.import_animations = False
    opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_SKELETAL_MESH
    sk_data = opts.skeletal_mesh_import_data
    for prop, val in [
        ("update_skeleton_reference_pose", True),
        ("use_t0_as_ref_pose", True),
        ("convert_scene", True),
        ("convert_scene_unit", True),
    ]:
        try:
            sk_data.set_editor_property(prop, val)
        except Exception:
            pass

    task = unreal.AssetImportTask()
    task.filename = skm_src
    task.destination_path = DEST_CHARS
    task.destination_name = "SKM_Hyde_Killer_Coat"
    task.replace_existing = True
    task.automated = True
    task.save = True
    task.options = opts
    at.import_asset_tasks([task])

    skm = unreal.load_asset(f"{DEST_CHARS}/SKM_Hyde_Killer_Coat")
    skel = skm.get_editor_property("skeleton") if skm else None
    log(f"Imported SKM_Hyde_Killer_Coat -> {skm}, skeleton -> {skel}")

    # Import matching Idle & Walk animations onto the EXACT same clean skeleton!
    if skel:
        for anim_name in ("Anim_Killer_Idle", "Anim_Killer_Walk"):
            a_src = os.path.join(ART_CHARS, f"{anim_name}.fbx")
            if not os.path.exists(a_src):
                continue
            a_opts = unreal.FbxImportUI()
            a_opts.import_mesh = False
            a_opts.import_as_skeletal = False
            a_opts.import_materials = False
            a_opts.import_textures = False
            a_opts.import_animations = True
            a_opts.skeleton = skel
            a_opts.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
            ad = a_opts.anim_sequence_import_data
            for prop, val in [
                ("convert_scene", True),
                ("convert_scene_unit", True),
                ("animation_length", unreal.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME),
            ]:
                try:
                    ad.set_editor_property(prop, val)
                except Exception:
                    pass

            atask = unreal.AssetImportTask()
            atask.filename = a_src
            atask.destination_path = DEST_CHARS
            atask.destination_name = anim_name
            atask.replace_existing = True
            atask.automated = True
            atask.save = True
            atask.options = a_opts
            at.import_asset_tasks([atask])
            log(f"Imported animation {anim_name}")


def import_all_meshes():
    # 16 Architectural Landmarks & Props
    count = 0
    for fn in sorted(os.listdir(ART_MESHES)):
        if not fn.lower().endswith(".fbx"):
            continue
        name = os.path.splitext(fn)[0]
        import_static_fbx(os.path.join(ART_MESHES, fn), DEST_MESHES, name)
        count += 1
    log(f"Imported {count} architectural landmark/prop StaticMeshes into {DEST_MESHES}")

    # Static character heroes & props (Detective Crouch, UV Cone, Umbrella Peds, Officer)
    for fn in sorted(os.listdir(ART_CHARS)):
        if not fn.lower().endswith(".fbx"):
            continue
        name = os.path.splitext(fn)[0]
        if name.startswith("SM_"):
            import_static_fbx(os.path.join(ART_CHARS, fn), DEST_CHARS, name)
            log(f"Imported static character/prop {name}")

    import_skeletal_and_anims()


# ---------------------------------------------------------------------------
# 3. MATERIAL GRAPH BUILDER HELPERS
# ---------------------------------------------------------------------------
def create_or_reset_mat(name, blend_mode=unreal.BlendMode.BLEND_OPAQUE, shading_model=unreal.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=False, skeletal=False):
    path = f"{DEST_MATS}/{name}"
    mat = unreal.load_asset(path)
    if mat is None:
        factory = unreal.MaterialFactoryNew()
        mat = at.create_asset(name, DEST_MATS, unreal.Material, factory)
    else:
        mel.delete_all_material_expressions(mat)
    mat.set_editor_property("blend_mode", blend_mode)
    mat.set_editor_property("shading_model", shading_model)
    mat.set_editor_property("two_sided", two_sided)
    if skeletal:
        mat.set_editor_property("used_with_skeletal_mesh", True)
    return mat, path


def c_const(mat, val, x=-400, y=0):
    n = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(val))
    return n


def c_vec3(mat, r, g, b, x=-400, y=0):
    n = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
    return n


def c_tex(mat, tex_path, x=-600, y=0, sampler_type=None):
    tex = unreal.load_asset(tex_path)
    if not tex:
        log(f"WARNING: Missing texture {tex_path}")
        return None
    n = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSample, x, y)
    n.texture = tex
    if sampler_type is not None:
        n.set_editor_property("sampler_type", sampler_type)
    return n


def c_uv(mat, tile_u=1.0, tile_v=1.0, x=-900, y=0):
    tc = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, x, y)
    tc.set_editor_property("u_tiling", float(tile_u))
    tc.set_editor_property("v_tiling", float(tile_v))
    return tc


def c_mul(mat, a, b, x=-200, y=0, a_out="", b_out=""):
    n = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, x, y)
    mel.connect_material_expressions(a, a_out, n, "A")
    mel.connect_material_expressions(b, b_out, n, "B")
    return n


def c_lerp(mat, a, b, alpha, x=-200, y=0, a_out="", b_out="", alpha_out=""):
    n = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, x, y)
    mel.connect_material_expressions(a, a_out, n, "A")
    mel.connect_material_expressions(b, b_out, n, "B")
    mel.connect_material_expressions(alpha, alpha_out, n, "Alpha")
    return n


def finalize_mat(mat, path):
    mel.recompile_material(mat)
    eal.save_asset(path)


def build_simple_pbr(name, rgb, rough=0.45, metal=0.0, emissive=None, two_sided=False, skeletal=False, specular=None):
    mat, path = create_or_reset_mat(name, two_sided=two_sided, skeletal=skeletal)
    bc = c_vec3(mat, *rgb, -320, -140)
    mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)
    r = c_const(mat, rough, -320, 40)
    mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if metal > 0.0:
        m = c_const(mat, metal, -320, 140)
        mel.connect_material_property(m, "", unreal.MaterialProperty.MP_METALLIC)
    if specular is not None:
        sp = c_const(mat, specular, -320, 220)
        mel.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)
    if emissive is not None:
        em = c_vec3(mat, *emissive, -320, -260)
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finalize_mat(mat, path)
    return mat


def build_textured_pbr(name, tex_path, tint=(1.0, 1.0, 1.0), rough=0.35, metal=0.0, emissive_mul=0.0, tile=1.0, two_sided=False, skeletal=False):
    mat, path = create_or_reset_mat(name, two_sided=two_sided, skeletal=skeletal)
    t = c_tex(mat, tex_path, -620, -140)
    if t:
        if tile != 1.0:
            uv = c_uv(mat, tile, tile, -860, -140)
            mel.connect_material_expressions(uv, "", t, "UVs")
        bc = c_mul(mat, t, c_vec3(mat, *tint, -620, 40), -340, -120)
        mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)
        if emissive_mul > 0.0:
            em = c_mul(mat, bc, c_const(mat, emissive_mul, -340, -280), -160, -260)
            mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(c_const(mat, rough, -320, 120), "", unreal.MaterialProperty.MP_ROUGHNESS)
    if metal > 0.0:
        mel.connect_material_property(c_const(mat, metal, -320, 200), "", unreal.MaterialProperty.MP_METALLIC)
    finalize_mat(mat, path)
    return mat


def build_wet_puddle_ground(name, diff_path, norm_path, tile_u, tile_v, tint_damp, tint_puddle, rough_damp, rough_puddle, norm_flat_damp, norm_flat_puddle, puddle_scale=0.0018):
    """
    AAA Rainy Street & Alley Wet-Puddle Shader:
    - Smooth world-space low-frequency puddle mask (NO noisy high-freq pixel sparkles!)
    - Flattened normal map (especially 95%+ flat mirror inside puddles -> glassy reflections of sky, streetlamps & cruisers!)
    - Darkened wet albedo & glossy low roughness in puddles, velvety damp surface on dry/damp crowns.
    """
    mat, path = create_or_reset_mat(name)
    uv = c_uv(mat, tile_u, tile_v, -1100, -100)

    # Smooth world-space puddle mask: Noise(WorldPos * scale) -> remapped & clamped cleanly!
    wp = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1150, 320)
    noise = mel.create_material_expression(mat, unreal.MaterialExpressionNoise, -860, 320)
    noise.set_editor_property("scale", float(puddle_scale))
    for k, v in [("quality", 1), ("turbulence", False), ("levels", 3), ("output_min", -0.55), ("output_max", 1.35)]:
        try:
            noise.set_editor_property(k, v)
        except Exception:
            pass
    mel.connect_material_expressions(wp, "", noise, "Position")

    # Smoothstep-like contrast via Clamp(0..1)
    puddle_mask = mel.create_material_expression(mat, unreal.MaterialExpressionClamp, -580, 320)
    for k, v in [("min_default", 0.0), ("max_default", 1.0)]:
        try:
            puddle_mask.set_editor_property(k, v)
        except Exception:
            pass
    mel.connect_material_expressions(noise, "", puddle_mask, "")

    # Albedo
    t_diff = c_tex(mat, diff_path, -740, -240)
    if t_diff:
        mel.connect_material_expressions(uv, "", t_diff, "UVs")
        tint_l = c_lerp(mat, c_vec3(mat, *tint_damp, -740, -20), c_vec3(mat, *tint_puddle, -740, 120), puddle_mask, -460, -40)
        bc = c_mul(mat, t_diff, tint_l, -240, -180)
        mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Roughness: smooth mirror puddles (0.035..0.07) + damp velvety asphalt/cobble (0.30..0.38)
    rough_l = c_lerp(mat, c_const(mat, rough_damp, -460, 180), c_const(mat, rough_puddle, -460, 260), puddle_mask, -240, 180)
    mel.connect_material_property(rough_l, "", unreal.MaterialProperty.MP_ROUGHNESS)

    # Specular boost slightly in wet puddles for crisp streetlamp & sky reflections
    spec_l = c_lerp(mat, c_const(mat, 0.52, -460, 360), c_const(mat, 0.72, -460, 430), puddle_mask, -240, 360)
    mel.connect_material_property(spec_l, "", unreal.MaterialProperty.MP_SPECULAR)

    # Flattened Normal -> ZERO gravel pixel fireflies!!
    t_norm = c_tex(mat, norm_path, -740, 520, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    if t_norm:
        mel.connect_material_expressions(uv, "", t_norm, "UVs")
        flat_amt = c_lerp(mat, c_const(mat, norm_flat_damp, -540, 620), c_const(mat, norm_flat_puddle, -540, 700), puddle_mask, -360, 640)
        flat_n = c_lerp(mat, t_norm, c_vec3(mat, 0.0, 0.0, 1.0, -540, 480), flat_amt, -160, 540)
        mel.connect_material_property(flat_n, "", unreal.MaterialProperty.MP_NORMAL)

    finalize_mat(mat, path)
    return mat


def build_wet_coat_mat(name, base_rgb, rough_min=0.09, rough_max=0.40, uv_tile=3.8, norm_strength=0.65):
    """Rain-wet leather/wool coat PBR shader with glistening rain droplets & SkeletalMesh support!"""
    mat, path = create_or_reset_mat(name, skeletal=True)
    uv = c_uv(mat, uv_tile, uv_tile, -920, 0)

    mel.connect_material_property(c_vec3(mat, *base_rgb, -300, -220), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(mat, 0.62, -300, -100), "", unreal.MaterialProperty.MP_SPECULAR)

    t_r = c_tex(mat, f"{DEST_TEXTURES}/T_WetCoat_Drops_R", -680, 40, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    if t_r:
        mel.connect_material_expressions(uv, "", t_r, "UVs")
        r_out = c_lerp(mat, c_const(mat, rough_min, -460, 120), c_const(mat, rough_max, -460, 200), t_r, -240, 80, alpha_out="R")
        mel.connect_material_property(r_out, "", unreal.MaterialProperty.MP_ROUGHNESS)
    else:
        mel.connect_material_property(c_const(mat, 0.28, -300, 80), "", unreal.MaterialProperty.MP_ROUGHNESS)

    t_n = c_tex(mat, f"{DEST_TEXTURES}/T_WetCoat_Drops_N", -680, 320, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    if t_n:
        mel.connect_material_expressions(uv, "", t_n, "UVs")
        n_blend = c_lerp(mat, c_vec3(mat, 0.0, 0.0, 1.0, -460, 420), t_n, c_const(mat, norm_strength, -460, 500), -220, 360)
        mel.connect_material_property(n_blend, "", unreal.MaterialProperty.MP_NORMAL)

    finalize_mat(mat, path)
    return mat


def build_wet_brick_mat(name, tint=(0.56, 0.44, 0.39), rough=0.42, tile=0.75):
    mat, path = create_or_reset_mat(name)
    uv = c_uv(mat, tile, tile, -900, 0)
    t_d = c_tex(mat, "/Game/Textures/Redhook/BrownstoneBrick/BrownstoneBrick_Diffuse", -640, -180)
    if t_d:
        mel.connect_material_expressions(uv, "", t_d, "UVs")
        bc = c_mul(mat, t_d, c_vec3(mat, *tint, -640, 0), -340, -140)
        mel.connect_material_property(bc, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c_const(mat, rough, -340, 80), "", unreal.MaterialProperty.MP_ROUGHNESS)
    t_n = c_tex(mat, "/Game/Textures/Redhook/BrownstoneBrick/BrownstoneBrick_nor_dx", -640, 240, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    if t_n:
        mel.connect_material_expressions(uv, "", t_n, "UVs")
        # Soften slightly to avoid moire in mid-distance
        n_soft = c_lerp(mat, t_n, c_vec3(mat, 0.0, 0.0, 1.0, -440, 340), c_const(mat, 0.25, -440, 420), -220, 280)
        mel.connect_material_property(n_soft, "", unreal.MaterialProperty.MP_NORMAL)
    finalize_mat(mat, path)
    return mat


def build_translucent_fx(name, tex_path, tint=(1.0, 1.0, 1.0), opacity_mul=0.5, additive=False, tile_u=1.0, tile_v=1.0):
    bm = unreal.BlendMode.BLEND_ADDITIVE if additive else unreal.BlendMode.BLEND_TRANSLUCENT
    mat, path = create_or_reset_mat(name, blend_mode=bm, shading_model=unreal.MaterialShadingModel.MSM_UNLIT, two_sided=True)
    t = c_tex(mat, tex_path, -640, -80)
    if t:
        if tile_u != 1.0 or tile_v != 1.0:
            uv = c_uv(mat, tile_u, tile_v, -880, -80)
            mel.connect_material_expressions(uv, "", t, "UVs")
        col = c_mul(mat, t, c_vec3(mat, *tint, -640, 120), -320, -100)
        if additive:
            # Premultiply by alpha for crisp additive glow!
            col_a = c_mul(mat, col, t, -140, -60, b_out="A")
            mel.connect_material_property(col_a, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
            op = c_mul(mat, t, c_const(mat, opacity_mul, -320, 180), -140, 160, a_out="A")
            mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
        else:
            mel.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
            op = c_mul(mat, t, c_const(mat, opacity_mul, -320, 180), -140, 160, a_out="A")
            mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    finalize_mat(mat, path)
    return mat


def build_skydome_mat():
    """Moody rainy slate-blue dusk/night overcast gradient sky matching Target Art A & B!"""
    mat, path = create_or_reset_mat(
        "M_ArtKit_SkyDome",
        blend_mode=unreal.BlendMode.BLEND_OPAQUE,
        shading_model=unreal.MaterialShadingModel.MSM_UNLIT,
        two_sided=True,
    )
    # Use WorldPosition.Z normalized cleanly to blend horizon mist -> stormy slate zenith
    wp = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -920, 0)
    mask_z = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -720, 0)
    mask_z.set_editor_property("r", False)
    mask_z.set_editor_property("g", False)
    mask_z.set_editor_property("b", True)
    mel.connect_material_expressions(wp, "", mask_z, "")

    norm_z = c_mul(mat, mask_z, c_const(mat, 0.000042, -720, 140), -540, 40)
    cl_z = mel.create_material_expression(mat, unreal.MaterialExpressionClamp, -380, 40)
    for k, v in [("min_default", 0.0), ("max_default", 1.0)]:
        try:
            cl_z.set_editor_property(k, v)
        except Exception:
            pass
    mel.connect_material_expressions(norm_z, "", cl_z, "")

    # Horizon misty steel-blue (0.20, 0.25, 0.31) -> Zenith rainy storm slate (0.065, 0.095, 0.135)
    horizon_c = c_vec3(mat, 0.21, 0.26, 0.32, -460, -180)
    zenith_c = c_vec3(mat, 0.065, 0.095, 0.135, -460, -40)
    sky_grad = c_lerp(mat, horizon_c, zenith_c, cl_z, -180, -80)
    mel.connect_material_property(sky_grad, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finalize_mat(mat, path)
    return mat


def build_uv_beam_mat():
    """Smooth volumetric 395nm violet-blue flashlight cone with soft axial & edge falloff!"""
    mat, path = create_or_reset_mat(
        "M_ArtKit_UVBeam",
        blend_mode=unreal.BlendMode.BLEND_ADDITIVE,
        shading_model=unreal.MaterialShadingModel.MSM_UNLIT,
        two_sided=True,
    )
    # V runs 0 at lens -> 1 at far end of cone (115cm)
    uv = c_uv(mat, 1.0, 1.0, -960, 0)
    mask_v = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -760, 0)
    mask_v.set_editor_property("r", False)
    mask_v.set_editor_property("g", True)
    mask_v.set_editor_property("b", False)
    mel.connect_material_expressions(uv, "", mask_v, "")

    one_minus_v = mel.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -580, 0)
    mel.connect_material_expressions(mask_v, "", one_minus_v, "")

    pow_v = mel.create_material_expression(mat, unreal.MaterialExpressionPower, -420, 0)
    mel.connect_material_expressions(one_minus_v, "", pow_v, "Base")
    mel.connect_material_expressions(c_const(mat, 1.85, -580, 120), "", pow_v, "Exp")

    # Soft Fresnel edge fade so cone edge is silky mist, NEVER a hard geometric silhouette!
    fresnel = mel.create_material_expression(mat, unreal.MaterialExpressionFresnel, -600, 260)
    try:
        fresnel.set_editor_property("exponent", 1.8)
    except Exception:
        pass
    edge_soft = mel.create_material_expression(mat, unreal.MaterialExpressionOneMinus, -420, 260)
    mel.connect_material_expressions(fresnel, "", edge_soft, "")

    fade = c_mul(mat, pow_v, edge_soft, -260, 100)
    uv_col = c_vec3(mat, 0.55, 0.48, 1.65, -260, -120)
    em = c_mul(mat, uv_col, fade, -100, -40)
    mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(c_mul(mat, fade, c_const(mat, 0.55, -260, 240), -100, 180), "", unreal.MaterialProperty.MP_OPACITY)
    finalize_mat(mat, path)
    return mat


def build_uv_wall_splash_mat():
    """Soft radial cyan-blue UV Luminol residue splash for the lower left wet alley brick wall!"""
    mat, path = create_or_reset_mat(
        "M_ArtKit_UVWallGlow",
        blend_mode=unreal.BlendMode.BLEND_ADDITIVE,
        shading_model=unreal.MaterialShadingModel.MSM_UNLIT,
        two_sided=True,
    )
    # Use T_SteamPuff alpha tinted ice-cyan/395nm blue for organic irregular chemical glow!
    t = c_tex(mat, f"{DEST_TEXTURES}/T_SteamPuff", -620, -60)
    if t:
        col = c_mul(mat, t, c_vec3(mat, 0.22, 0.62, 1.15, -620, 120), -340, -60, a_out="A")
        mel.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.connect_material_property(c_mul(mat, t, c_const(mat, 0.45, -340, 160), -140, 140, a_out="A"), "", unreal.MaterialProperty.MP_OPACITY)
    finalize_mat(mat, path)
    return mat


def build_all_materials():
    mats = {}

    # 1. Ground wet-puddle shaders (ZERO fireflies!)
    mats["M_ArtKit_WetAsphalt_Puddles"] = build_wet_puddle_ground(
        "M_ArtKit_WetAsphalt_Puddles",
        "/Game/Textures/Redhook/WetAsphalt/WetAsphalt_Diffuse",
        "/Game/Textures/Redhook/WetAsphalt/WetAsphalt_nor_dx",
        tile_u=16.0, tile_v=16.0,
        tint_damp=(0.36, 0.38, 0.42),
        tint_puddle=(0.20, 0.23, 0.27),
        rough_damp=0.32,
        rough_puddle=0.032,
        norm_flat_damp=0.72,
        norm_flat_puddle=0.97,
        puddle_scale=0.0020,
    )
    mats["M_ArtKit_WetCobblestone"] = build_wet_puddle_ground(
        "M_ArtKit_WetCobblestone",
        "/Game/Textures/Redhook/Cobblestone/Cobblestone_Diffuse",
        "/Game/Textures/Redhook/Cobblestone/Cobblestone_nor_dx",
        tile_u=5.5, tile_v=14.0,
        tint_damp=(0.34, 0.37, 0.35),
        tint_puddle=(0.22, 0.25, 0.26),
        rough_damp=0.34,
        rough_puddle=0.055,
        norm_flat_damp=0.52,
        norm_flat_puddle=0.88,
        puddle_scale=0.0042,
    )
    mats["M_ArtKit_WetConcrete"] = build_wet_puddle_ground(
        "M_ArtKit_WetConcrete",
        "/Game/Textures/Redhook/SidewalkConcrete/SidewalkConcrete_Diffuse",
        "/Game/Textures/Redhook/SidewalkConcrete/SidewalkConcrete_nor_dx",
        tile_u=18.0, tile_v=4.0,
        tint_damp=(0.44, 0.45, 0.47),
        tint_puddle=(0.28, 0.30, 0.33),
        rough_damp=0.38,
        rough_puddle=0.075,
        norm_flat_damp=0.65,
        norm_flat_puddle=0.92,
        puddle_scale=0.0025,
    )

    # 2. Architectural landmark & prop materials (M_Kit_*)
    mats["M_Kit_Brick"] = build_wet_brick_mat("M_Kit_Brick", tint=(0.56, 0.43, 0.38), rough=0.42, tile=0.65)
    mats["M_Kit_Limestone"] = build_textured_pbr(
        "M_Kit_Limestone",
        "/Game/Textures/Redhook/SidewalkConcrete/SidewalkConcrete_Diffuse",
        tint=(0.66, 0.63, 0.56), rough=0.52, tile=0.5,
    )
    mats["M_Kit_Iron"] = build_simple_pbr("M_Kit_Iron", (0.028, 0.032, 0.038), rough=0.28, metal=0.82)
    mats["M_Kit_BridgeSteel"] = build_simple_pbr("M_Kit_BridgeSteel", (0.14, 0.17, 0.21), rough=0.46, metal=0.65)
    mats["M_Kit_DinerSteel"] = build_simple_pbr("M_Kit_DinerSteel", (0.075, 0.135, 0.125), rough=0.34, metal=0.42)
    mats["M_Kit_SalsSign"] = build_textured_pbr(
        "M_Kit_SalsSign", f"{DEST_TEXTURES}/T_SalsDiner_Sign", tint=(1.0, 1.0, 1.0), rough=0.34, emissive_mul=0.24
    )
    mats["M_Kit_DinerWall"] = build_simple_pbr("M_Kit_DinerWall", (0.58, 0.64, 0.58), rough=0.32, emissive=(0.18, 0.24, 0.19))
    mats["M_Kit_DinerBooth"] = build_simple_pbr("M_Kit_DinerBooth", (0.26, 0.06, 0.06), rough=0.28, emissive=(0.06, 0.015, 0.015))
    mats["M_Kit_DinerGlow"] = build_simple_pbr(
        "M_Kit_DinerGlow", (0.76, 0.84, 0.78), rough=0.14, emissive=(1.85, 2.25, 1.95)
    )
    mats["M_Kit_WarmWindow"] = build_simple_pbr(
        "M_Kit_WarmWindow", (0.45, 0.30, 0.14), rough=0.12, emissive=(2.8, 1.75, 0.72)
    )
    mats["M_Kit_DarkWindow"] = build_simple_pbr("M_Kit_DarkWindow", (0.025, 0.038, 0.052), rough=0.06, specular=0.92)
    mats["M_Kit_SodiumBulb"] = build_simple_pbr(
        "M_Kit_SodiumBulb", (1.0, 0.82, 0.48), rough=0.10, emissive=(16.0, 9.8, 3.8)
    )
    mats["M_Kit_ClockFace"] = build_textured_pbr(
        "M_Kit_ClockFace", f"{DEST_TEXTURES}/T_ClockFace", tint=(1.0, 0.96, 0.88), rough=0.25, emissive_mul=1.15
    )
    mats["M_Kit_DarkWood"] = build_textured_pbr(
        "M_Kit_DarkWood", "/Game/Textures/Redhook/HarbourTimber/HarbourTimber_Diffuse", tint=(0.24, 0.18, 0.14), rough=0.48, tile=0.8
    )
    mats["M_Kit_Slate"] = build_simple_pbr("M_Kit_Slate", (0.085, 0.105, 0.125), rough=0.32, metal=0.12)
    mats["M_Kit_Bark"] = build_simple_pbr("M_Kit_Bark", (0.095, 0.075, 0.060), rough=0.76)
    mats["M_Kit_AutumnFoliage"] = build_simple_pbr("M_Kit_AutumnFoliage", (0.36, 0.15, 0.042), rough=0.46)
    mats["M_Kit_AutumnLeaves"] = build_simple_pbr("M_Kit_AutumnLeaves", (0.48, 0.18, 0.038), rough=0.18, two_sided=True)
    mats["M_Kit_Evidence_01"] = build_textured_pbr(
        "M_Kit_Evidence_01", f"{DEST_TEXTURES}/T_Evidence_01", tint=(1.0, 1.0, 1.0), rough=0.28, emissive_mul=0.22, two_sided=True
    )
    mats["M_Kit_Evidence_02"] = build_textured_pbr(
        "M_Kit_Evidence_02", f"{DEST_TEXTURES}/T_Evidence_02", tint=(1.0, 1.0, 1.0), rough=0.28, emissive_mul=0.22, two_sided=True
    )
    mats["M_Kit_CrimeTape"] = build_textured_pbr(
        "M_Kit_CrimeTape", f"{DEST_TEXTURES}/T_CrimeTape_DNC", tint=(1.0, 1.0, 1.0), rough=0.24, emissive_mul=0.16, two_sided=True
    )
    mats["M_Kit_UmbrellaCloth"] = build_simple_pbr("M_Kit_UmbrellaCloth", (0.016, 0.018, 0.022), rough=0.18, two_sided=True)

    # 3. Sculpted Rain-Wet Character Materials (SkeletalMesh enabled!)
    mats["M_ArtKit_WetCoat_Dark"] = build_wet_coat_mat("M_ArtKit_WetCoat_Dark", (0.018, 0.028, 0.046), 0.09, 0.36, uv_tile=3.6, norm_strength=0.72)
    mats["M_ArtKit_WetTrench"] = build_wet_coat_mat("M_ArtKit_WetTrench", (0.018, 0.021, 0.026), 0.07, 0.30, uv_tile=3.8, norm_strength=0.80)
    mats["M_ArtKit_Trousers_Dark"] = build_simple_pbr("M_ArtKit_Trousers_Dark", (0.026, 0.028, 0.034), rough=0.66, skeletal=True)
    mats["M_ArtKit_Shoes_Leather"] = build_simple_pbr("M_ArtKit_Shoes_Leather", (0.014, 0.014, 0.016), rough=0.18, skeletal=True)
    mats["M_ArtKit_Skin_Hands"] = build_simple_pbr("M_ArtKit_Skin_Hands", (0.48, 0.32, 0.24), rough=0.46, skeletal=True)
    mats["M_ArtKit_Flashlight"] = build_simple_pbr("M_ArtKit_Flashlight", (0.020, 0.022, 0.026), rough=0.25, metal=0.78)
    mats["M_ArtKit_UVLens"] = build_simple_pbr("M_ArtKit_UVLens", (0.6, 0.55, 1.0), rough=0.05, emissive=(7.5, 6.2, 22.0))
    mats["M_ArtKit_SprayWhite"] = build_simple_pbr("M_ArtKit_SprayWhite", (0.86, 0.88, 0.90), rough=0.22)
    mats["M_ArtKit_SprayRed"] = build_simple_pbr("M_ArtKit_SprayRed", (0.76, 0.08, 0.09), rough=0.28)
    mats["M_PD_Uniform"] = build_wet_coat_mat("M_PD_Uniform", (0.018, 0.032, 0.064), 0.18, 0.50, uv_tile=3.0, norm_strength=0.45)
    mats["M_PD_Leather"] = build_simple_pbr("M_PD_Leather", (0.012, 0.012, 0.015), rough=0.16)
    mats["M_PD_Badge"] = build_simple_pbr("M_PD_Badge", (0.82, 0.74, 0.40), rough=0.20, metal=0.92)
    mats["M_PD_Skin"] = build_simple_pbr("M_PD_Skin", (0.48, 0.32, 0.24), rough=0.48)
    mats["M_PD_Hair"] = build_simple_pbr("M_PD_Hair", (0.045, 0.032, 0.022), rough=0.44)
    mats["M_PedCoat_A"] = build_wet_coat_mat("M_PedCoat_A", (0.028, 0.032, 0.038), 0.14, 0.44, uv_tile=3.0, norm_strength=0.45)
    mats["M_PedCoat_B"] = build_wet_coat_mat("M_PedCoat_B", (0.11, 0.095, 0.075), 0.18, 0.50, uv_tile=3.0, norm_strength=0.45)
    mats["M_PedPants"] = build_simple_pbr("M_PedPants", (0.024, 0.026, 0.032), rough=0.68)
    mats["M_PedShoes"] = build_simple_pbr("M_PedShoes", (0.014, 0.014, 0.016), rough=0.22)
    mats["M_PedUmbrella"] = build_simple_pbr("M_PedUmbrella", (0.014, 0.016, 0.020), rough=0.16, two_sided=True)
    mats["M_PedSkin"] = build_simple_pbr("M_PedSkin", (0.48, 0.32, 0.24), rough=0.48)
    mats["M_PedHair"] = build_simple_pbr("M_PedHair", (0.042, 0.030, 0.022), rough=0.44)

    # 4. Atmospheric FX & Sky Shaders
    mats["M_ArtKit_SkyDome"] = build_skydome_mat()
    mats["M_ArtKit_RainStreaks"] = build_translucent_fx(
        "M_ArtKit_RainStreaks", f"{DEST_TEXTURES}/T_RainStreaks", tint=(0.60, 0.68, 0.78), opacity_mul=0.34, additive=False, tile_u=2.5, tile_v=2.0
    )
    mats["M_ArtKit_SteamPlume"] = build_translucent_fx(
        "M_ArtKit_SteamPlume", f"{DEST_TEXTURES}/T_SteamPuff", tint=(0.56, 0.60, 0.66), opacity_mul=0.46, additive=False
    )
    mats["M_ArtKit_LuminolWipe"] = build_translucent_fx(
        "M_ArtKit_LuminolWipe", f"{DEST_TEXTURES}/T_Luminol_WipeArcs", tint=(1.6, 2.3, 4.0), opacity_mul=0.95, additive=True
    )
    mats["M_ArtKit_UVBeam"] = build_uv_beam_mat()
    mats["M_ArtKit_UVWallGlow"] = build_uv_wall_splash_mat()

    # 5. Police Cruiser Custom Materials (Dark Navy Target A + White/Blue Target B + Lightbars!)
    mats["M_ArtKit_PoliceDarkNavy"] = build_simple_pbr("M_ArtKit_PoliceDarkNavy", (0.016, 0.026, 0.056), rough=0.14, metal=0.65, specular=0.85)
    mats["M_ArtKit_PoliceWhite"] = build_simple_pbr("M_ArtKit_PoliceWhite", (0.78, 0.80, 0.82), rough=0.14, metal=0.25, specular=0.85)
    mats["M_ArtKit_PoliceStripe"] = build_textured_pbr(
        "M_ArtKit_PoliceStripe", f"{DEST_TEXTURES}/T_PoliceLivery", tint=(1.0, 1.0, 1.0), rough=0.18, emissive_mul=0.06
    )
    mats["M_ArtKit_BeaconRed"] = build_simple_pbr("M_ArtKit_BeaconRed", (1.0, 0.08, 0.08), rough=0.08, emissive=(22.0, 1.4, 1.2))
    mats["M_ArtKit_BeaconBlue"] = build_simple_pbr("M_ArtKit_BeaconBlue", (0.10, 0.35, 1.0), rough=0.08, emissive=(1.6, 5.5, 26.0))
    mats["M_ArtKit_Headlight"] = build_simple_pbr("M_ArtKit_Headlight", (1.0, 0.94, 0.78), rough=0.08, emissive=(20.0, 16.5, 10.5))

    log(f"Built {len(mats)} AAA coastal-noir ArtKit materials in {DEST_MATS}")
    return mats


# ---------------------------------------------------------------------------
# 4. ASSIGN MATERIALS CLEANLY TO ALL IMPORTED STATIC & SKELETAL MESHES
# ---------------------------------------------------------------------------
def bind_materials(mats):
    def assign_sm(asset_path):
        sm = unreal.load_asset(asset_path)
        if not sm:
            return
        slots = sm.get_editor_property("static_materials")
        changed = False
        for idx, slot in enumerate(slots):
            sname = str(slot.material_slot_name)
            # Match exact name or stripped suffix (.001)
            base_name = sname.split(".")[0]
            target = mats.get(sname) or mats.get(base_name)
            if target:
                sm.set_material(idx, target)
                changed = True
            else:
                log(f"  NOTE: Unmapped StaticMesh slot {asset_path}[{idx}] = '{sname}'")
        if changed:
            eal.save_asset(asset_path)
        b = sm.get_bounding_box()
        sz = b.max - b.min
        log(f"  SM {asset_path.split('/')[-1]:30s} size=({sz.x:6.1f}, {sz.y:6.1f}, {sz.z:6.1f}) cm")

    for folder in (DEST_MESHES, DEST_CHARS):
        assets = eal.list_assets(folder, recursive=False)
        for ap in assets:
            clean = ap.split(".")[0]
            obj = unreal.load_asset(clean)
            if isinstance(obj, unreal.StaticMesh):
                assign_sm(clean)
            elif isinstance(obj, unreal.SkeletalMesh):
                sk_mats = obj.get_editor_property("materials")
                new_mats = []
                for idx, skm_entry in enumerate(sk_mats):
                    sname = str(skm_entry.material_slot_name).split(".")[0]
                    target = mats.get(sname)
                    if target:
                        skm_entry.material_interface = target
                    else:
                        log(f"  NOTE: Unmapped SkeletalMesh slot {clean}[{idx}] = '{sname}'")
                    new_mats.append(skm_entry)
                obj.set_editor_property("materials", new_mats)
                eal.save_asset(clean)
                b = obj.get_bounds().box_extent
                log(f"Bound {len(new_mats)} SkeletalMesh materials on {clean} extent=({b.x*2:.1f},{b.y*2:.1f},{b.z*2:.1f}) cm")


if __name__ == "__main__":
    import_textures()
    import_all_meshes()
    mats = build_all_materials()
    bind_materials(mats)
    log("ALL ARTKIT ASSETS & MATERIALS IMPORTED AND SAVED CLEANLY!")
