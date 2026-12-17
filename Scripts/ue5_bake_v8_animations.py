"""
UE 5.9 MetaHuman Skeletal Animation Baker (V8):
Clones real Epic CitySampleCrowd MetaHuman AnimSequences and edits skeletal bone tracks
via UE 5.9 IAnimationDataController to create true baked skeletal animations on metahuman_base_skel:
  1. /Game/ArtKit/AAA_Anims/AS_Hyde_CrouchIdle      - Deep Hitman stealth squat idle
  2. /Game/ArtKit/AAA_Anims/AS_Hyde_CrouchWalk      - Low creeping stealth crouch-walk cycle
  3. /Game/ArtKit/AAA_Anims/AS_Hyde_Sprint          - Athletic forward-leaning full sprint
  4. /Game/ArtKit/AAA_Anims/AS_Hyde_WeaponHold_Idle - Curled right-hand weapon/tool grip idle
  5. /Game/ArtKit/AAA_Anims/AS_Hyde_GrabReach       - Dynamic two-hand grab / hostage / pickup anim
Also updates /Game/ArtKit/AAA_Anims/BS_Hyde_Locomotion (Idle -> Walk -> Sprint)!
"""
import math
import unreal

eal = unreal.EditorAssetLibrary
OUT_DIR = "/Game/ArtKit/AAA_Anims"
SRC_IDLE = "/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle_B"
SRC_WALK = "/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Walk_F_VarB"


def log(msg):
    unreal.log(f"[HYDE_ANIM_V8] {msg}")


def quat_from_euler_deg(pitch, yaw, roll):
    return unreal.Rotator(pitch, yaw, roll).quaternion()


def apply_bone_edits(anim_path, src_path, pos_offsets, rot_offsets, rate_scale=1.0):
    """
    Clones src_path -> anim_path and applies per-bone additive local translation & quaternion rotation
    offsets cleanly across all frames using UE 5.9 AnimSequence.data_model & controller!
    """
    if eal.does_asset_exist(anim_path):
        eal.delete_asset(anim_path)
    if not eal.duplicate_asset(src_path, anim_path):
        log(f"ERROR: Failed to duplicate {src_path} -> {anim_path}")
        return None

    anim = unreal.load_asset(anim_path)
    if not anim:
        return None

    try:
        anim.set_editor_property("rate_scale", float(rate_scale))
    except Exception:
        pass

    dm = anim.data_model
    ctrl = anim.controller
    num_keys = dm.get_number_of_keys()
    bone_names = [str(n) for n in dm.get_bone_track_names()]

    ctrl.open_bracket(unreal.Text("Bake Hyde V8 Animation"))
    edited_bones = 0
    try:
        for bname in bone_names:
            has_pos = bname in pos_offsets
            has_rot = bname in rot_offsets
            if not has_pos and not has_rot:
                continue
            fname = unreal.Name(bname)
            # Read existing transform keys cleanly frame-by-frame via DataModel
            positions = []
            rotations = []
            scales = []
            dp = unreal.Vector(*pos_offsets[bname]) if has_pos else unreal.Vector(0, 0, 0)
            dq = quat_from_euler_deg(*rot_offsets[bname]) if has_rot else unreal.Quat(0, 0, 0, 1)

            for k in range(num_keys):
                tf = dm.get_bone_track_transform(fname, unreal.FrameNumber(k))
                p = tf.translation + dp
                q = (tf.rotation * dq) if has_rot else tf.rotation
                q.normalize()
                positions.append(p)
                rotations.append(q)
                scales.append(tf.scale3d)

            ctrl.set_bone_track_keys(fname, positions, rotations, scales, False)
            edited_bones += 1
    except Exception as e:
        log(f"WARNING editing {anim_path}: {e}")
    finally:
        ctrl.close_bracket(False)

    eal.save_asset(anim_path)
    log(f"Baked {anim_path} ({num_keys} keys, {edited_bones} bones edited, rate={rate_scale})")
    return anim


def main():
    if not eal.does_directory_exist(OUT_DIR):
        eal.make_directory(OUT_DIR)

    # Finger curl dictionary for right hand gripping Knife / Pipe / Garrote / Brick / Torch!
    right_grip_rots = {
        "index_01_r":  (0.0, 0.0, 56.0),
        "index_02_r":  (0.0, 0.0, 62.0),
        "index_03_r":  (0.0, 0.0, 44.0),
        "middle_01_r": (0.0, 0.0, 60.0),
        "middle_02_r": (0.0, 0.0, 66.0),
        "middle_03_r": (0.0, 0.0, 48.0),
        "ring_01_r":   (0.0, 0.0, 62.0),
        "ring_02_r":   (0.0, 0.0, 66.0),
        "ring_03_r":   (0.0, 0.0, 48.0),
        "pinky_01_r":  (0.0, 0.0, 60.0),
        "pinky_02_r":  (0.0, 0.0, 62.0),
        "pinky_03_r":  (0.0, 0.0, 45.0),
        "thumb_01_r":  (18.0, 22.0, 26.0),
        "thumb_02_r":  (0.0, 0.0, 34.0),
        "thumb_03_r":  (0.0, 0.0, 28.0),
    }
    left_grip_rots = {
        "index_01_l":  (0.0, 0.0, -56.0),
        "index_02_l":  (0.0, 0.0, -62.0),
        "middle_01_l": (0.0, 0.0, -60.0),
        "middle_02_l": (0.0, 0.0, -66.0),
        "ring_01_l":   (0.0, 0.0, -62.0),
        "pinky_01_l":  (0.0, 0.0, -60.0),
        "thumb_01_l":  (-18.0, -22.0, -26.0),
    }

    # 1. TRUE STEALTH SQUAT / CROUCH IDLE (pelvis lowered, deeply bent knees, alert forward torso, gripping right hand!)
    crouch_pos = {"pelvis": (0.0, 0.0, -34.0)}
    crouch_rots = {
        "thigh_l":    (0.0, 0.0, -54.0),
        "thigh_r":    (0.0, 0.0, -58.0),
        "calf_l":     (0.0, 0.0,  88.0),
        "calf_r":     (0.0, 0.0,  92.0),
        "foot_l":     (0.0, 0.0, -34.0),
        "foot_r":     (0.0, 0.0, -34.0),
        "spine_01":   (0.0, 0.0,  14.0),
        "spine_02":   (0.0, 0.0,  12.0),
        "spine_03":   (0.0, 0.0,   8.0),
        "neck_01":    (0.0, 0.0, -16.0),
        "head":       (0.0, 0.0, -14.0),
        "upperarm_r": (-12.0, 18.0, -14.0),
        "lowerarm_r": (0.0, 0.0, -48.0),
        "upperarm_l": (10.0, -16.0, 12.0),
        "lowerarm_l": (0.0, 0.0, 38.0),
    }
    crouch_rots.update(right_grip_rots)
    apply_bone_edits(f"{OUT_DIR}/AS_Hyde_CrouchIdle", SRC_IDLE, crouch_pos, crouch_rots, rate_scale=0.88)

    # 2. TRUE STEALTH CROUCH-WALK (creeping silently low to the wet pavement!)
    cwalk_pos = {"pelvis": (0.0, 0.0, -30.0)}
    cwalk_rots = {
        "thigh_l":    (0.0, 0.0, -42.0),
        "thigh_r":    (0.0, 0.0, -42.0),
        "calf_l":     (0.0, 0.0,  68.0),
        "calf_r":     (0.0, 0.0,  68.0),
        "foot_l":     (0.0, 0.0, -24.0),
        "foot_r":     (0.0, 0.0, -24.0),
        "spine_01":   (0.0, 0.0,  16.0),
        "spine_02":   (0.0, 0.0,  12.0),
        "neck_01":    (0.0, 0.0, -14.0),
        "head":       (0.0, 0.0, -12.0),
        "lowerarm_r": (0.0, 0.0, -42.0),
        "lowerarm_l": (0.0, 0.0,  36.0),
    }
    cwalk_rots.update(right_grip_rots)
    apply_bone_edits(f"{OUT_DIR}/AS_Hyde_CrouchWalk", SRC_WALK, cwalk_pos, cwalk_rots, rate_scale=0.82)

    # 3. ATHLETIC FULL SPRINT (forward drive lean + pumping bent elbows + fast stride!)
    sprint_pos = {"pelvis": (0.0, 0.0, -5.0)}
    sprint_rots = {
        "spine_01":   (0.0, 0.0,  10.0),
        "spine_02":   (0.0, 0.0,   8.0),
        "neck_01":    (0.0, 0.0,  -8.0),
        "head":       (0.0, 0.0,  -8.0),
        "lowerarm_r": (0.0, 0.0, -78.0),
        "lowerarm_l": (0.0, 0.0,  78.0),
    }
    sprint_rots.update(right_grip_rots)
    sprint_anim = apply_bone_edits(f"{OUT_DIR}/AS_Hyde_Sprint", SRC_WALK, sprint_pos, sprint_rots, rate_scale=1.68)

    # 4. WEAPON / TOOL HOLD IDLE (raised ready forearm + tightly curled fingers gripping blade/pipe/vial!)
    hold_rots = {
        "clavicle_r": (0.0, 8.0, 6.0),
        "upperarm_r": (-10.0, 26.0, -24.0),
        "lowerarm_r": (0.0, 0.0, -68.0),
        "hand_r":     (10.0, -12.0, 8.0),
    }
    hold_rots.update(right_grip_rots)
    apply_bone_edits(f"{OUT_DIR}/AS_Hyde_WeaponHold_Idle", SRC_IDLE, {}, hold_rots, rate_scale=1.0)

    # 5. DYNAMIC GRAB / HOSTAGE LOCK / OBJECT REACH (both arms raised & curled hands locking forward!)
    grab_rots = {
        "spine_02":   (0.0, 0.0,  10.0),
        "upperarm_r": (-18.0, 48.0, -34.0),
        "lowerarm_r": (0.0, 0.0, -76.0),
        "upperarm_l": (18.0, -54.0, 38.0),
        "lowerarm_l": (0.0, 0.0,  82.0),
    }
    grab_rots.update(right_grip_rots)
    grab_rots.update(left_grip_rots)
    apply_bone_edits(f"{OUT_DIR}/AS_Hyde_GrabReach", SRC_IDLE, {}, grab_rots, rate_scale=1.25)

    # 6. Upgrade BS_Hyde_Locomotion (0 -> Idle, 185 -> Walk, 390 -> Sprint!)
    bs = unreal.load_asset(f"{OUT_DIR}/BS_Hyde_Locomotion")
    if bs and sprint_anim:
        try:
            idle_a = unreal.load_asset(SRC_IDLE)
            walk_a = unreal.load_asset(SRC_WALK)
            # Expand blend axis to 420 cm/s so sprint blends seamlessly!
            params = bs.get_editor_property("blend_parameters")
            if params and len(params) > 0:
                params[0].min = 0.0
                params[0].max = 420.0
                bs.set_editor_property("blend_parameters", params)
            bs.set_editor_property("sample_data", [])
            s0 = unreal.BlendSample()
            s0.animation = idle_a
            s0.sample_value = unreal.Vector(0.0, 0.0, 0.0)
            s1 = unreal.BlendSample()
            s1.animation = walk_a
            s1.sample_value = unreal.Vector(185.0, 0.0, 0.0)
            s2 = unreal.BlendSample()
            s2.animation = sprint_anim
            s2.sample_value = unreal.Vector(385.0, 0.0, 0.0)
            bs.set_editor_property("sample_data", [s0, s1, s2])
            eal.save_asset(f"{OUT_DIR}/BS_Hyde_Locomotion")
            log("Upgraded BS_Hyde_Locomotion with 3-tier Idle -> Walk -> Sprint blend!")
        except Exception as e:
            log(f"BS_Hyde_Locomotion update note: {e}")

    log("=== V8 METAHUMAN SKELETAL ANIMATION BAKING COMPLETE ===")


if __name__ == "__main__":
    main()
