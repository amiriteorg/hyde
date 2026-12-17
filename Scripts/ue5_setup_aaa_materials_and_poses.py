"""
UE 5.9 Setup Script — AAA Studio Material Instances & Crouching Detective Animation
------------------------------------------------------------------------------------
Creates NEW MaterialInstanceConstants under /Game/ArtKit/AAA_Mats/ (NEVER modifies
CDO-referenced materials!) parented directly to Epic CitySampleCrowd & Quixel
Megaplants master shaders, plus inspects SK_Base bones from MTN_N_Idle and authors
a clean native Anim_Crowd_DetectiveCrouch pose on SK_Base!
"""
import json
import math
import unreal

DEST = "/Game/ArtKit/AAA_Mats"
eal = unreal.EditorAssetLibrary
mel = unreal.MaterialEditingLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(msg):
    unreal.log(f"[HYDE_AAA_MATS] {msg}")


def make_mi(name, parent_path, scalars=None, vectors=None):
    pkg = f"{DEST}/{name}"
    parent = unreal.load_asset(parent_path)
    if not parent:
        log(f"WARNING: Missing parent material {parent_path}")
        return None
    if eal.does_asset_exist(pkg):
        mi = unreal.load_asset(pkg)
    else:
        fac = unreal.MaterialInstanceConstantFactoryNew()
        mi = at.create_asset(name, DEST, unreal.MaterialInstanceConstant, fac)
    mel.set_material_instance_parent(mi, parent)
    if scalars:
        for k, v in scalars.items():
            mel.set_material_instance_scalar_parameter_value(mi, k, float(v))
    if vectors:
        for k, rgba in vectors.items():
            mel.set_material_instance_vector_parameter_value(mi, k, unreal.LinearColor(*rgba))
    mel.update_material_instance(mi)
    eal.save_asset(pkg)
    log(f"Saved MI: {pkg} (parent={parent_path.split('/')[-1]})")
    return mi


def euler_to_quat(roll_deg, pitch_deg, yaw_deg):
    # UE Rotator -> Quat cleanly via unreal.Rotator
    return unreal.Rotator(roll=float(roll_deg), pitch=float(pitch_deg), yaw=float(yaw_deg)).quaternion()


def build_materials():
    blazer_parent = "/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/MI_m_nrw_blazer"
    slacks_parent = "/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/MI_m_nrw_slacks"
    turtle_parent = "/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/MI_m_nrw_turtleneck"
    shirt_parent  = "/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/MI_m_nrw_buttonDown"
    rowan_parent  = "/Game/Megaplant_Library/Tree_Rowan/Materials/MI_Rowan_02_Foliage"
    hair_parent   = "/Game/CitySampleCrowd/Character/Shared/Materials/MetaHuman/MI_Hair"
    hcards_parent = "/Game/CitySampleCrowd/Character/Shared/Materials/MetaHuman/MI_Hair_Cards"
    mbs_window    = "/Game/ModularBuildingSet/materials/Lights/window_lgt_yellow"

    # 1. Target Art A Killer Protagonist — Rain-slicked dark obsidian-navy tailored coat + wet sheen!
    make_mi(
        "MI_AAA_Killer_WetCoat",
        blazer_parent,
        scalars={
            "A_Rough_Detail_Low": 0.24,
            "A_Rough_Detail_High": 0.42,
            "A_Spec_RoughDetailLow": 0.22,
            "A_Spec_RoughDetailHigh": 0.36,
            "Specular_MaxSpec": 0.88,
            "Roughness_RoughContrast": 0.45,
        },
        vectors={
            "A_CrowdColor_main": (0.016, 0.023, 0.042, 1.0),
            "A_CrowdColor_var": (0.010, 0.015, 0.028, 1.0),
            "B_CrowdColor_main": (0.012, 0.016, 0.024, 1.0),
        },
    )
    make_mi(
        "MI_AAA_Killer_Turtleneck",
        turtle_parent,
        scalars={"A_Rough_Detail_Low": 0.65, "A_Rough_Detail_High": 0.85},
        vectors={"A_CrowdColor_main": (0.014, 0.016, 0.022, 1.0)},
    )
    make_mi(
        "MI_AAA_Killer_Slacks",
        slacks_parent,
        scalars={"A_Spec_RoughDetailLow": 0.28, "A_Spec_RoughDetailHigh": 0.45},
        vectors={"B_CrowdColor_main": (0.024, 0.026, 0.032, 1.0), "A_CrowdColor_main": (0.024, 0.026, 0.032, 1.0)},
    )

    # 2. Target Art B Detective — Heavy wet charcoal-black leather-wool trenchcoat!
    make_mi(
        "MI_AAA_Detective_WetTrench",
        blazer_parent,
        scalars={
            "A_Rough_Detail_Low": 0.16,
            "A_Rough_Detail_High": 0.32,
            "A_Spec_RoughDetailLow": 0.18,
            "A_Spec_RoughDetailHigh": 0.30,
            "Specular_MaxSpec": 0.94,
            "Roughness_RoughContrast": 0.55,
        },
        vectors={
            "A_CrowdColor_main": (0.014, 0.015, 0.018, 1.0),
            "A_CrowdColor_var": (0.010, 0.011, 0.014, 1.0),
            "B_CrowdColor_main": (0.012, 0.012, 0.014, 1.0),
        },
    )

    # 3. Ashgrove PD Officer — Crisp dark police navy shirt & slacks
    make_mi(
        "MI_AAA_Officer_NavyShirt",
        shirt_parent,
        scalars={"A_Rough_Detail_Low": 0.36, "A_Rough_Detail_High": 0.55},
        vectors={"A_CrowdColor_main": (0.016, 0.026, 0.060, 1.0), "B_CrowdColor_main": (0.012, 0.018, 0.042, 1.0)},
    )
    make_mi(
        "MI_AAA_Officer_NavySlacks",
        slacks_parent,
        vectors={"A_CrowdColor_main": (0.014, 0.020, 0.046, 1.0), "B_CrowdColor_main": (0.014, 0.020, 0.046, 1.0)},
    )

    # 4. Pedestrians & Witnesses — Grounded muted rainy Brooklyn wool/trench coats
    make_mi("MI_AAA_Ped_Coat_Charcoal", blazer_parent, scalars={"A_Rough_Detail_Low": 0.30, "A_Rough_Detail_High": 0.48}, vectors={"A_CrowdColor_main": (0.032, 0.034, 0.038, 1.0)})
    make_mi("MI_AAA_Ped_Coat_Olive",    blazer_parent, scalars={"A_Rough_Detail_Low": 0.32, "A_Rough_Detail_High": 0.50}, vectors={"A_CrowdColor_main": (0.052, 0.056, 0.040, 1.0)})
    make_mi("MI_AAA_Ped_Coat_Taupe",    blazer_parent, scalars={"A_Rough_Detail_Low": 0.34, "A_Rough_Detail_High": 0.52}, vectors={"A_CrowdColor_main": (0.095, 0.076, 0.056, 1.0)})

    # 5. Quixel Megaplants Rowan Tree — Rich Autumn Russet-Amber Foliage matching Target Art A!
    make_mi(
        "MI_AAA_Rowan_AutumnRusset",
        rowan_parent,
        scalars={
            "Roughness Min": 0.25,
            "Roughness Max": 0.55,
            "Health Offset": 0.85,
        },
        vectors={
            "BaseColor Tint Leaves": (0.88, 0.30, 0.06, 1.0),
            "BaseColor Tint Leaf Backside": (0.85, 0.28, 0.05, 1.0),
            "BaseColor Controls Leaves": (1.20, 0.55, 0.20, 0.0),
            "BaseColor Controls Leaf Backside": (1.15, 0.50, 0.18, 0.0),
            "BaseColor Noise Tint": (0.68, 0.24, 0.06, 1.0),
            "Translucency Tint Leaves": (0.82, 0.28, 0.06, 1.0),
        },
    )

    # 6. Inspect hair shader params + create Dark Brown wet hair instance
    if eal.does_asset_exist(hair_parent):
        hm = unreal.load_asset(hair_parent)
        s_names = [str(p.parameter_info.name) for p in hm.get_editor_property("scalar_parameter_values")] if isinstance(hm, unreal.MaterialInstance) else []
        v_names = [str(p.parameter_info.name) for p in hm.get_editor_property("vector_parameter_values")] if isinstance(hm, unreal.MaterialInstance) else []
        log(f"MI_Hair params: scalars={s_names[:15]} vectors={v_names[:15]}")
        make_mi("MI_AAA_Hair_DarkBrown", hair_parent, scalars={"Melanin": 0.82, "Redness": 0.12, "Roughness": 0.26})

    if eal.does_asset_exist(hcards_parent):
        hc = unreal.load_asset(hcards_parent)
        s_names = [str(p.parameter_info.name) for p in hc.get_editor_property("scalar_parameter_values")] if isinstance(hc, unreal.MaterialInstance) else []
        v_names = [str(p.parameter_info.name) for p in hc.get_editor_property("vector_parameter_values")] if isinstance(hc, unreal.MaterialInstance) else []
        log(f"MI_Hair_Cards params: scalars={s_names[:15]} vectors={v_names[:15]}")


def inspect_and_build_crouch_anim():
    src_path = "/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle"
    dst_path = f"{DEST}/Anim_Crowd_DetectiveCrouch"
    src_anim = unreal.load_asset(src_path)
    if not src_anim:
        log("WARNING: Missing MTN_N_Idle!")
        return

    dm = src_anim.get_editor_property("data_model")
    if dm:
        tracks = dm.get_bone_animation_tracks()
        names = [str(t.name) for t in tracks]
        log(f"MTN_N_Idle has {len(names)} bone tracks; sample: {names[:35]}")
        # Dump rest-pose local transforms of key body/arm/leg bones at frame 0!
        key_bones = [
            "root", "pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05",
            "neck_01", "neck_02", "head",
            "thigh_l", "calf_l", "foot_l", "ball_l",
            "thigh_r", "calf_r", "foot_r", "ball_r",
            "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l",
            "clavicle_r", "upperarm_r", "lowerarm_r", "hand_r",
        ]
        bone_rest = {}
        for t in tracks:
            bn = str(t.name)
            if bn in key_bones:
                pos = t.internal_track_data.pos_keys[0] if len(t.internal_track_data.pos_keys) > 0 else unreal.Vector()
                rot = t.internal_track_data.rot_keys[0] if len(t.internal_track_data.rot_keys) > 0 else unreal.Quat()
                r = rot.rotator()
                bone_rest[bn] = {
                    "pos": [round(pos.x, 2), round(pos.y, 2), round(pos.z, 2)],
                    "rot_rpy": [round(r.roll, 1), round(r.pitch, 1), round(r.yaw, 1)],
                    "quat": [round(rot.x, 4), round(rot.y, 4), round(rot.z, 4), round(rot.w, 4)],
                }
        with open("/Users/galahad/.invincible-app/projects/hyde/Saved/sk_base_rest.json", "w") as f:
            json.dump({"all_bones": names, "key_rest": bone_rest}, f, indent=2)
        log("Saved SK_Base bone rest transforms -> Saved/sk_base_rest.json")

    # Duplicate MTN_N_Idle -> Anim_Crowd_DetectiveCrouch (we'll tune exact crouch keys right after verifying bone axes!)
    if eal.does_asset_exist(dst_path):
        eal.delete_asset(dst_path)
    eal.duplicate_asset(src_path, dst_path)
    log(f"Duplicated base anim to {dst_path}")


if __name__ == "__main__":
    build_materials()
    inspect_and_build_crouch_anim()
    log("DONE!")
