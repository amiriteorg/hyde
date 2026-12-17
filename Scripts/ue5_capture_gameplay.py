"""
Real Unreal Engine 5.9 Metal GPU Gameplay Screenshot Capturer (v3)
------------------------------------------------------------------
Run with REAL UnrealEditor GUI window (Metal GPU, NOT -NullRHI):
  UnrealEditor Hyde.uproject /Game/Maps/L_Redhook_Main -ExecCmds="py /abs/path/Scripts/ue5_capture_gameplay.py"

Captures 1600x900 real UE 5.9 Metal GPU renders of:
  1. Redhook Avenue Rainy Night (Killer Mode)
  2. Ashgrove Alley UV/Luminol Crime Scene (Detective Mode)
  3. Ashgrove PD Patrol Cruisers & Traffic on Wet Asphalt
  4. Elevated Redhook Downtown Skyline Vista
  5. NYC Subway Turnstiles & Vending Station (NY_Subway/Levels/Gates_Vending)
(05_ue5_subway_metro.png from ModularSubwayTunnels/Scenes/Metro is already captured and crisp!)
"""
import os
from pathlib import Path
import unreal

OUT_DIR = Path(os.environ.get(
    "HYDE_UE5_SHOT_DIR",
    "/Users/galahad/.invincible-app/userdata/providers/antigravity/ac0a3dfd6dddb20962cecff6ee5fe65e19d3923be20e52c5ab52ff877f7e4c32/antigravity-acp/brain/fc11496e-b423-49d1-8716-14a57682fcdb/scratch/ue5_real_gameplay"
))
OUT_DIR.mkdir(parents=True, exist_ok=True)

level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

SHOT_PLAN = [
    ("/Game/Maps/L_Redhook_Main", "Cam_01_KillerStreet",     "01_ue5_killer_redhook_ave.png"),
    ("/Game/Maps/L_Redhook_Main", "Cam_02_DetectiveLuminol", "02_ue5_detective_luminol.png"),
    ("/Game/Maps/L_Redhook_Main", "Cam_03_AvenueCruisers",   "03_ue5_cruisers_street.png"),
    ("/Game/Maps/L_Redhook_Main", "Cam_04_RedhookSkyline",   "04_ue5_redhook_skyline.png"),
    ("/Game/Maps/L_Redhook_Main", "Cam_05_MemorialSidewalk", "06_ue5_memorial_sidewalk.png"),
]

state = {
    "idx": 0,
    "loaded_map": None,
    "warmup": 0,
    "task": None,
    "handle": None,
}


def find_camera(label):
    if not label:
        return None
    for a in actor_sub.get_all_level_actors():
        if a.get_actor_label() == label:
            return a
    return None


def on_tick(delta_seconds):
    idx = state["idx"]
    if idx >= len(SHOT_PLAN):
        unreal.log("[HydeCapture] All UE 5.9 GPU shots finished! Quitting editor.")
        if state["handle"]:
            unreal.unregister_slate_post_tick_callback(state["handle"])
            state["handle"] = None
        unreal.SystemLibrary.quit_editor()
        return

    if state["task"] is not None:
        if state["task"].is_task_done():
            unreal.log(f"[HydeCapture] Saved shot #{idx+1}: {SHOT_PLAN[idx][2]}")
            state["task"] = None
            state["idx"] += 1
            state["warmup"] = 0
        return

    map_path, cam_label, filename = SHOT_PLAN[idx]
    if state["loaded_map"] != map_path:
        unreal.log(f"[HydeCapture] Loading map: {map_path}")
        level_sub.load_level(map_path)
        state["loaded_map"] = map_path
        state["warmup"] = 0
        return

    needed_warmup = 80 if idx in (0, 4) else 30
    state["warmup"] += 1
    if state["warmup"] == 5:
        cam = find_camera(cam_label)
        if cam:
            try:
                unreal.EditorLevelLibrary.set_level_viewport_camera_info(cam.get_actor_location(), cam.get_actor_rotation())
            except Exception:
                pass
    if state["warmup"] < needed_warmup:
        return

    cam = find_camera(cam_label)
    out_file = str(OUT_DIR / filename)
    unreal.log(f"[HydeCapture] Taking 1600x900 UE 5.9 GPU shot -> {out_file}")
    state["task"] = unreal.AutomationLibrary.take_high_res_screenshot(
        1600, 900, out_file, camera=cam, mask_enabled=False, capture_hdr=False
    )


state["handle"] = unreal.register_slate_post_tick_callback(on_tick)
unreal.log("[HydeCapture] Registered Slate tick callback for real UE 5.9 Metal GPU capture v3.")
