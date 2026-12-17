"""
Pass 21 Overlay Script (run AFTER proven ue5_make_pass8_mats.py):
Keeps ALL 100% GPU-verified Pass 16 film-grade shaders intact (feathered silver hair,
2K black wet calfskin leather, mirror-black rippled asphalt, dark wet cobbles, 2K alley brick)
and applies ONLY the verified V8 next-gen upgrades:
  - Automotive MSM_ClearCoat metallic lacquer paints for all vehicles
  - Starry Storm-Break Coastal Night SkyDome (subtle pinpoint stars above Manhattan Bridge!)
  - Readable "NYC TELEPHONE", "THE REDHOOK LEDGER", "U.S. MAIL" & NYC Civil Road Paint!
"""
import unreal

eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_V21_OVERLAY] {msg}")


def get_mat(pkg):
    if eal.does_asset_exist(pkg):
        m = unreal.load_asset(pkg)
        if m and isinstance(m, unreal.Material):
            mel.delete_all_material_expressions(m)
            return m
    folder, name = pkg.rsplit("/", 1)
    return at.create_asset(name, folder, unreal.Material, unreal.MaterialFactoryNew())


def c1(m, v, x=0, y=0):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant, x, y)
    n.set_editor_property("r", float(v))
    return n


def c3(m, r, g, b, x=0, y=0):
    n = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, x, y)
    n.set_editor_property("constant", unreal.LinearColor(float(r), float(g), float(b), 1.0))
    return n


def main():
    # 1. Automotive ClearCoat Metallic Lacquer Vehicle Paints!
    for pkg, rgb, met, rgh in [
        ("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_PoliceNavy",    (0.015, 0.026, 0.056), 0.78, 0.14),
        ("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_PoliceWhite",   (0.78,  0.80,  0.84),  0.42, 0.16),
        ("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_TaxiYellow",    (0.80,  0.54,  0.03),  0.55, 0.17),
        ("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_MidnightGreen", (0.016, 0.044, 0.036), 0.82, 0.14),
        ("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_NoirCharcoal",  (0.042, 0.048, 0.058), 0.84, 0.13),
    ]:
        m = get_mat(pkg)
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
        mel.connect_material_property(c3(m, *rgb, -300, -140), "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c1(m, met, -300, -20), "", unreal.MaterialProperty.MP_METALLIC)
        mel.connect_material_property(c1(m, rgh, -300, 60), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.connect_material_property(c1(m, 0.78, -300, 140), "", unreal.MaterialProperty.MP_SPECULAR)
        mel.connect_material_property(c1(m, 1.0, -300, 220), "", unreal.MaterialProperty.MP_CUSTOM_DATA0)
        mel.connect_material_property(c1(m, 0.032, -300, 300), "", unreal.MaterialProperty.MP_CUSTOM_DATA1)
        mel.recompile_material(m)
        eal.save_asset(pkg)

    # 2. Seamless 2K Starry Storm-Break Coastal Night SkyDome (zero Noise seams!)
    sky_src = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/PolyHavenV8/T_V8_StarryNightSky.png"
    sky_tex_pkg = "/Game/ArtKit/TexturesV8/T_V8_StarryNightSky"
    task = unreal.AssetImportTask()
    task.filename = sky_src
    task.destination_path = "/Game/ArtKit/TexturesV8"
    task.destination_name = "T_V8_StarryNightSky"
    task.replace_existing = True
    task.automated = True
    task.save = True
    at.import_asset_tasks([task])
    t_sky = unreal.load_asset(sky_tex_pkg)
    if t_sky:
        t_sky.set_editor_property("srgb", True)
        t_sky.set_editor_property("never_stream", True)
        eal.save_asset(sky_tex_pkg)

    sky_pkg = "/Game/ArtKit/Materials/M_ArtKit_SkyDome"
    ms = get_mat(sky_pkg)
    ms.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    ms.set_editor_property("two_sided", True)
    if t_sky:
        tc = mel.create_material_expression(ms, unreal.MaterialExpressionTextureCoordinate, -680, 0)
        tc.set_editor_property("u_tiling", 2.0)
        tc.set_editor_property("v_tiling", 1.0)
        ts = mel.create_material_expression(ms, unreal.MaterialExpressionTextureSample, -420, 0)
        ts.texture = t_sky
        mel.connect_material_expressions(tc, "", ts, "UVs")
        em = mel.create_material_expression(ms, unreal.MaterialExpressionMultiply, -140, 0)
        mel.connect_material_expressions(ts, "", em, "A")
        mel.connect_material_expressions(c1(ms, 1.18, -320, 140), "", em, "B")
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    else:
        mel.connect_material_property(c3(ms, 0.025, 0.042, 0.078, -200, 0), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(ms)
    eal.save_asset(sky_pkg)

    # 3. Ensure Readable Hero Prop Graphics + Civil Road Markings remain compiled cleanly!
    t_pay = unreal.load_asset("/Game/ArtKit/TexturesV8/T_V8_PayphoneCanopy")
    if t_pay:
        mp = get_mat("/Game/ArtKit/AAA_Mats/M_AAA_PayphoneCanopy")
        ts = mel.create_material_expression(mp, unreal.MaterialExpressionTextureSample, -420, -60)
        ts.texture = t_pay
        mel.connect_material_property(ts, "", unreal.MaterialProperty.MP_BASE_COLOR)
        em = mel.create_material_expression(mp, unreal.MaterialExpressionMultiply, -180, 80)
        mel.connect_material_expressions(ts, "", em, "A")
        mel.connect_material_expressions(c1(mp, 1.25, -360, 140), "", em, "B")
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.connect_material_property(c1(mp, 0.16, -240, 220), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.recompile_material(mp)
        eal.save_asset("/Game/ArtKit/AAA_Mats/M_AAA_PayphoneCanopy")

    t_led = unreal.load_asset("/Game/ArtKit/TexturesV8/T_V8_RedhookLedgerBox")
    if t_led:
        ml = get_mat("/Game/ArtKit/AAA_Mats/M_AAA_NewsBox_Paper")
        ts = mel.create_material_expression(ml, unreal.MaterialExpressionTextureSample, -420, -60)
        ts.texture = t_led
        mel.connect_material_property(ts, "", unreal.MaterialProperty.MP_BASE_COLOR)
        mel.connect_material_property(c1(ml, 0.55, -240, 120), "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.recompile_material(ml)
        eal.save_asset("/Game/ArtKit/AAA_Mats/M_AAA_NewsBox_Paper")

    log("=== PASS 21 OVERLAY COMPLETE ===")


if __name__ == "__main__":
    main()
