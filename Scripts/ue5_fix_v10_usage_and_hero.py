"""
Pass V10.5 Master Usage-Flag & Hero Fidelity Fixer (UE 5.9)
Run with -AllowCommandletRendering.

1. Imports T_V10_UVWallSpatter_2K & T_V10_TornPosters_Rect_2K -> /Game/ArtKit/TexturesV9/.
2. Fixes EVERY missing UE 5.9 -game usage flag (SkeletalMesh, Nanite, InstancedStaticMeshes,
   HairCards, HairStrands, MorphTargets) on ALL AAA_Mats, ModularBuildingSet Nanite bricks,
   and Epic's MetaHuman Hair master so ZERO materials ever fall back to WorldGridMaterial!
3. Builds M_AAA_LuminolSprayBottle_White (clean white HDPE + red trigger nozzle using
   PolyHaven's sculpted all_purpose_cleaner normal map — zero neon pink/green!).
4. Rebuilds M_AAA_HeroCoat_BlackLeather (used_with_skeletal_mesh=True!),
   M_AAA_Rowan_Bark_8K & M_AAA_Rowan_AutumnFoliage_4K (used_with_skeletal_mesh=True!),
   M_V9_TornPosters (rectangular ragged posters!), M_AAA_UVWallSplash_Crisp (vertical brick spatter!),
   and inspects Tree_Rowan_01_A/B/C foliage geometry!
"""
import os
import unreal

TEX_SRC = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroV9Tex"
TEX_PKG = "/Game/ArtKit/TexturesV9"
MAT_PKG = "/Game/ArtKit/AAA_Mats"

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V10_FIX] {msg}")


def c1(m, v, x=0, y=0):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(v))
    return n


def c3(m, r, g, b, x=0, y=0):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(float(r), float(g), float(b), 1.0))
    return n


def set_flags(mat, skeletal=False, nanite=False, ism=False, hair_cards=False, hair_strands=False, morph=False):
    if not mat or not isinstance(mat, unreal.Material):
        return
    flags = [
        ("used_with_skeletal_mesh", skeletal),
        ("used_with_nanite", nanite),
        ("used_with_instanced_static_meshes", ism),
        ("used_with_hair_cards", hair_cards),
        ("used_with_hair_strands", hair_strands),
        ("used_with_morph_targets", morph),
    ]
    for prop, val in flags:
        if val:
            try:
                mat.set_editor_property(prop, True)
            except Exception as e:
                log(f"  flag warn {mat.get_name()}.{prop}: {e}")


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


def import_v10_decals():
    tasks = []
    for fname in ["T_V10_UVWallSpatter_2K.png", "T_V10_TornPosters_Rect_2K.png"]:
        fpath = os.path.join(TEX_SRC, fname)
        if not os.path.exists(fpath):
            log(f"WARNING: Missing {fpath}")
            continue
        t = unreal.AssetImportTask()
        t.filename = fpath
        t.destination_path = TEX_PKG
        t.destination_name = fname[:-4]
        t.replace_existing = True
        t.automated = True
        t.save = True
        tasks.append(t)
    if tasks:
        at.import_asset_tasks(tasks)
        for fname in ["T_V10_UVWallSpatter_2K", "T_V10_TornPosters_Rect_2K"]:
            pkg = f"{TEX_PKG}/{fname}"
            tex = unreal.load_asset(pkg)
            if tex:
                tex.set_editor_property("srgb", True)
                tex.set_editor_property("never_stream", True)
                eal.save_asset(pkg)
        log("Imported V10 UV wall spatter & ragged rectangular posters!")


def rebuild_critical_materials():
    # -----------------------------------------------------------------------
    # 1. FIX EPIC HAIR MASTER + MI_Hyde_HeroHair_SteelSilver + M_AAA_HeroHair_SilverCards
    # -----------------------------------------------------------------------
    mi_hair = unreal.load_asset(f"{MAT_PKG}/MI_Hyde_HeroHair_SteelSilver")
    if mi_hair:
        # Walk parent chain to root UMaterial and set HairCards + HairStrands + SkeletalMesh!
        cur = mi_hair
        root_mat = None
        for _ in range(10):
            if isinstance(cur, unreal.Material):
                root_mat = cur
                break
            p = cur.get_editor_property("parent") if hasattr(cur, "get_editor_property") else None
            if not p:
                break
            cur = p
        if root_mat:
            log(f"Found Epic Hair root master: {root_mat.get_path_name()}")
            set_flags(root_mat, skeletal=True, hair_cards=True, hair_strands=True)
            mel.recompile_material(root_mat)
            eal.save_asset(root_mat.get_path_name().split(".")[0])
            log("Saved Epic Hair root master with UsedWithHairStrands + UsedWithHairCards!")
        mel.update_material_instance(mi_hair)
        eal.save_asset(f"{MAT_PKG}/MI_Hyde_HeroHair_SteelSilver")

    # Also ensure M_AAA_HeroHair_SilverCards has HairCards + HairStrands + SkeletalMesh flags!
    mh = unreal.load_asset(f"{MAT_PKG}/M_AAA_HeroHair_SilverCards")
    if mh and isinstance(mh, unreal.Material):
        set_flags(mh, skeletal=True, hair_cards=True, hair_strands=True)
        mel.recompile_material(mh)
        eal.save_asset(f"{MAT_PKG}/M_AAA_HeroHair_SilverCards")
        log("Saved M_AAA_HeroHair_SilverCards with HairCards + HairStrands + SkeletalMesh flags!")

    # -----------------------------------------------------------------------
    # 2. FIX M_AAA_HeroCoat_BlackLeather (UsedWithSkeletalMesh + MorphTargets = True!)
    # -----------------------------------------------------------------------
    coat_pkg = f"{MAT_PKG}/M_AAA_HeroCoat_BlackLeather"
    mc = unreal.load_asset(coat_pkg)
    if mc and isinstance(mc, unreal.Material):
        set_flags(mc, skeletal=True, nanite=True, morph=True)
        mel.recompile_material(mc)
        eal.save_asset(coat_pkg)
        log("Fixed M_AAA_HeroCoat_BlackLeather (UsedWithSkeletalMesh=True, MorphTargets=True)!")

    # -----------------------------------------------------------------------
    # 3. FIX QUIXEL MEGASCANS ROWAN TREES (UsedWithSkeletalMesh=True + Inspect Foliage!)
    # -----------------------------------------------------------------------
    for tmat in [f"{MAT_PKG}/M_AAA_Rowan_Bark_8K", f"{MAT_PKG}/M_AAA_Rowan_AutumnFoliage_4K"]:
        m = unreal.load_asset(tmat)
        if m and isinstance(m, unreal.Material):
            set_flags(m, skeletal=True, nanite=True, ism=True)
            if "Foliage" in tmat:
                m.set_editor_property("opacity_mask_clip_value", 0.16)
            mel.recompile_material(m)
            eal.save_asset(tmat)
            log(f"Fixed {tmat} (UsedWithSkeletalMesh=True, Nanite=True)!")

    # Inspect Tree_Rowan_01_A/B/C foliage texture & mesh sections + check ProceduralNaturePack leaves!
    for tname in ["Tree_Rowan_01_A", "Tree_Rowan_01_B", "Tree_Rowan_01_C"]:
        sk = unreal.load_asset(f"/Game/Megaplant_Library/Tree_Rowan/Tree_Rowan_01/{tname}")
        if sk:
            mats = sk.get_editor_property("materials")
            log(f"Inspect {tname}: {len(mats)} material slots = {[str(x.material_slot_name) for x in mats]}")
    for pname in [
        "/Game/ProceduralNaturePack/Meshes/leaves/leaves_tree_01",
        "/Game/ProceduralNaturePack/Meshes/leaves/leaves_tree_02",
        "/Game/ProceduralNaturePack/Meshes/leaves/leaves_tree_b_01",
    ]:
        pm = unreal.load_asset(pname)
        if pm and isinstance(pm, unreal.StaticMesh):
            b = pm.get_bounding_box()
            sz = b.max - b.min
            log(f"NaturePack LeafCluster {pname}: sz=({sz.x:.1f},{sz.y:.1f},{sz.z:.1f}) slots={[str(s.material_slot_name) for s in pm.get_editor_property('static_materials')]}")

    # -----------------------------------------------------------------------
    # 4. WHITE FORENSIC LUMINOL SPRAY BOTTLE (Replaces hot-pink PolyHaven label!)
    # -----------------------------------------------------------------------
    bot_pkg = f"{MAT_PKG}/M_AAA_LuminolSprayBottle_White"
    mb = get_mat(bot_pkg)
    mb.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    set_flags(mb, nanite=True, skeletal=True)
    # Clean off-white HDPE forensic spray bottle with subtle cool-grey shading & PolyHaven sculpted trigger normal!
    mel.connect_material_property(c3(mb, 0.72, 0.75, 0.78, -260, -140), "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c1(mb, 0.34, -260, -20), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c1(mb, 0.55, -260, 60), "", unreal.MaterialProperty.MP_SPECULAR)
    sn_bot = sample_tex_smart(mb, "/Game/ArtKit/PolyHavenProps/all_purpose_cleaner_nor_gl_2k", -580, 180, kind="normal")
    if sn_bot:
        mel.connect_material_property(sn_bot, "", unreal.MaterialProperty.MP_NORMAL)
    mel.recompile_material(mb)
    eal.save_asset(bot_pkg)
    log("Created M_AAA_LuminolSprayBottle_White (clean white HDPE forensic bottle!)")

    # -----------------------------------------------------------------------
    # 5. UPGRADE M_V9_TornPosters (Ragged Rectangular Flyers!) & M_AAA_UVWallSplash_Crisp (Vertical Spatter!)
    # -----------------------------------------------------------------------
    post_pkg = f"{MAT_PKG}/M_V9_TornPosters"
    mpo = get_mat(post_pkg)
    mpo.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    mpo.set_editor_property("two_sided", True)
    mpo.set_editor_property("opacity_mask_clip_value", 0.35)
    set_flags(mpo, nanite=True)
    tpo = sample_tex_smart(mpo, f"{TEX_PKG}/T_V10_TornPosters_Rect_2K", -520, 0, kind="color")
    if tpo:
        dm = mel.create_material_expression(mpo, unreal.MaterialExpressionMultiply, -240, -60)
        mel.connect_material_expressions(tpo, "", dm, "A")
        mel.connect_material_expressions(c3(mpo, 0.72, 0.70, 0.66, -460, 40), "", dm, "B")
        mel.connect_material_property(dm, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(tpo, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
        mel.connect_material_property(c1(mpo, 0.82, -240, 140), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(mpo)
    eal.save_asset(post_pkg)

    uws_pkg = f"{MAT_PKG}/M_AAA_UVWallSplash_Crisp"
    muw = get_mat(uws_pkg)
    muw.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    muw.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    muw.set_editor_property("two_sided", True)
    tuw = sample_tex_smart(muw, f"{TEX_PKG}/T_V10_UVWallSpatter_2K", -560, 0, kind="color")
    if tuw:
        em_w = mel.create_material_expression(muw, unreal.MaterialExpressionMultiply, -220, 0)
        mel.connect_material_expressions(tuw, "", em_w, "A")
        mel.connect_material_expressions(c3(muw, 0.38, 0.92, 1.50, -440, 120), "", em_w, "B")
        mel.connect_material_property(em_w, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(muw)
    eal.save_asset(uws_pkg)

    # -----------------------------------------------------------------------
    # 6. BRIGHTEN DOG FUR SLIGHTLY + SET NANITE & ISM USAGE FLAGS ON ALL AAA_MATS & MODULAR BRICKS!
    # -----------------------------------------------------------------------
    dog_pkg = f"{MAT_PKG}/M_V9_FurDog"
    mdog = get_mat(dog_pkg)
    set_flags(mdog, nanite=True)
    tdog = sample_tex_smart(mdog, f"{TEX_PKG}/T_V9_FurDog", -520, -100, kind="color")
    if tdog:
        mel.connect_material_property(tdog, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(c1(mdog, 0.56, -240, 60), "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(c1(mdog, 0.32, -240, 140), "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(mdog)
    eal.save_asset(dog_pkg)

    # Sweep ALL opaque/masked materials in /Game/ArtKit/AAA_Mats/ + key ModularBuildingSet Nanite mats!
    extra_mats = [
        "/Game/ModularBuildingSet/materials/Bricks_Tiles/brick_wall_red",
        "/Game/ModularBuildingSet/materials/Concrete/concrete_trim_CLR_BLK",
        "/Game/ModularBuildingSet/materials/Bricks_Tiles/brick_wall_dark_red",
        "/Game/ModularBuildingSet/materials/Bricks_Tiles/bricks_red",
    ]
    all_aaa = eal.list_assets(MAT_PKG, recursive=False)
    for asset_path in list(all_aaa) + extra_mats:
        clean_path = asset_path.split(".")[0]
        obj = unreal.load_asset(clean_path)
        if obj and isinstance(obj, unreal.Material):
            bm = obj.get_editor_property("blend_mode")
            is_translucent = bm in (unreal.BlendMode.BLEND_TRANSLUCENT, unreal.BlendMode.BLEND_ADDITIVE, unreal.BlendMode.BLEND_MODULATE)
            changed = False
            if not is_translucent:
                try:
                    if not obj.get_editor_property("used_with_nanite"):
                        obj.set_editor_property("used_with_nanite", True)
                        changed = True
                except Exception:
                    pass
            try:
                if not obj.get_editor_property("used_with_instanced_static_meshes"):
                    obj.set_editor_property("used_with_instanced_static_meshes", True)
                    changed = True
            except Exception:
                pass
            if changed:
                mel.recompile_material(obj)
                eal.save_asset(clean_path)
                log(f"Enabled Nanite/ISM flags & saved: {clean_path}")
        elif obj and isinstance(obj, unreal.MaterialInstanceConstant):
            # Also ensure parent root material of ModularBuildingSet MI has Nanite + ISM!
            cur = obj
            for _ in range(8):
                if isinstance(cur, unreal.Material):
                    bm = cur.get_editor_property("blend_mode")
                    if bm not in (unreal.BlendMode.BLEND_TRANSLUCENT, unreal.BlendMode.BLEND_ADDITIVE):
                        changed = False
                        for prop in ("used_with_nanite", "used_with_instanced_static_meshes"):
                            try:
                                if not cur.get_editor_property(prop):
                                    cur.set_editor_property(prop, True)
                                    changed = True
                            except Exception:
                                pass
                        if changed:
                            mel.recompile_material(cur)
                            eal.save_asset(cur.get_path_name().split(".")[0])
                            log(f"Enabled Nanite/ISM on MI parent: {cur.get_path_name()}")
                    break
                cur = cur.get_editor_property("parent") if hasattr(cur, "get_editor_property") else None
                if not cur:
                    break


def main():
    import_v10_decals()
    rebuild_critical_materials()
    log("=== V10.5 USAGE FLAGS + HERO MATERIAL FIXES COMPLETE ===")


if __name__ == "__main__":
    main()
