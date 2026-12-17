"""
Imports HeroPropsV5 + inspects exact bounding boxes, skeletons, bone names, material slots,
and ModularBuildingSet/Demo_Scene.umap modular assembly offsets -> Saved/aaa_inventory.json.
"""
import json
import os
import sys
import unreal

sys.path.insert(0, "/Users/galahad/.invincible-app/projects/hyde/Scripts")
import ue5_import_hero_props_v5

OUT_JSON = "/Users/galahad/.invincible-app/projects/hyde/Saved/aaa_inventory.json"
eal = unreal.EditorAssetLibrary
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
aes = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def bbox_info(obj):
    if isinstance(obj, unreal.StaticMesh):
        b = obj.get_bounding_box()
        slots = [str(s.material_slot_name) for s in obj.get_editor_property("static_materials")]
        return {
            "class": "StaticMesh",
            "min": [round(b.min.x, 1), round(b.min.y, 1), round(b.min.z, 1)],
            "max": [round(b.max.x, 1), round(b.max.y, 1), round(b.max.z, 1)],
            "size": [round(b.max.x - b.min.x, 1), round(b.max.y - b.min.y, 1), round(b.max.z - b.min.z, 1)],
            "slots": slots,
        }
    elif isinstance(obj, unreal.SkeletalMesh):
        bs = obj.get_imported_bounds()
        o, e = bs.origin, bs.box_extent
        slots = [str(s.material_slot_name) for s in obj.get_editor_property("materials")]
        skel = obj.get_editor_property("skeleton")
        return {
            "class": "SkeletalMesh",
            "skeleton": skel.get_path_name() if skel else None,
            "min": [round(o.x - e.x, 1), round(o.y - e.y, 1), round(o.z - e.z, 1)],
            "max": [round(o.x + e.x, 1), round(o.y + e.y, 1), round(o.z + e.z, 1)],
            "size": [round(e.x * 2, 1), round(e.y * 2, 1), round(e.z * 2, 1)],
            "slots": slots,
        }
    return {"class": type(obj).__name__ if obj else "None"}


def run():
    # 1. Import HeroPropsV5 if not yet present
    if not eal.does_asset_exist("/Game/ArtKit/HeroPropsV5/SM_Manhattan_SuspensionBridge"):
        ue5_import_hero_props_v5.import_all()

    inv = {"crowds": {}, "modular_meshes": {}, "citysample": {}, "trees": {}, "demo_scene_sample": [], "crowds_bones": [], "mat_params": {}}

    # 2. Inspect CitySampleCrowd male meshes, faces, hair cards, animations, and material parameters
    crowd_paths = [
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_base",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_body",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_turtleneck_blazer",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_buttonDown_blazer",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_buttonDown_tie_blazer",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_buttonDown_tie_vest_blazer",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_buttonDown_tie",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_slacks_belt",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_jeans_belt",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_oxfords",
        "/Game/CitySampleCrowd/Character/Male/m_001/Face/m_001_nrw_FaceMesh",
        "/Game/CitySampleCrowd/Character/Male/m_002/Face/m_002_nrw_FaceMesh",
        "/Game/CitySampleCrowd/Character/Male/m_003/Face/m_003_nrw_FaceMesh",
        "/Game/CitySampleCrowd/Character/Male/m_004/Face/m_004_nrw_FaceMesh",
        "/Game/CitySampleCrowd/Character/Male/m_005/Face/m_005_nrw_FaceMesh",
        "/Game/CitySampleCrowd/Character/Male/m_006/Face/m_006_nrw_FaceMesh",
        "/Game/CitySampleCrowd/Character/Male/m_003/Hair/Hair/Hair_M_SideSweptFringe_CardsMesh_Group0_LOD0",
        "/Game/CitySampleCrowd/Character/Male/m_003/Hair/Hair/Hair_M_SideSweptFringe",
        "/Game/CitySampleCrowd/Character/Male/m_004/Hair/Hair/Hair_S_PulledBack_CardsMesh_Group0_LOD0",
        "/Game/CitySampleCrowd/Character/Male/m_002/Hair/Hair/Beard_S_Full_CardsMesh_Group0_LOD0",
        "/Game/CitySampleCrowd/Character/Male/m_001/Hair/Hair/Beard_S_Stubble",
        "/Game/CitySampleCrowd/Character/Male/GroomBindings/GB_m_003_nrw_FaceMesh_Hair_M_SideSweptFringe",
        "/Game/CitySampleCrowd/Character/Male/GroomBindings/GB_m_003_nrw_FaceMesh_Beard_S_Stubble",
        "/Game/CitySampleCrowd/Character/Female/NormalWeight/Meshes/f_tal_nrw_body",
        "/Game/CitySampleCrowd/Character/Female/NormalWeight/Meshes/f_tal_nrw_scoopneck_croppedJacket",
        "/Game/CitySampleCrowd/Character/Female/f_001/Face/f_001_nrw_FaceMesh",
        "/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle",
        "/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle_B",
        "/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Walk_F_VarB",
        "/Game/CitySampleCrowd/Character/Anims/Loco/FTN_Set/FTN_N_Idle",
    ]
    for p in crowd_paths:
        if eal.does_asset_exist(p):
            obj = unreal.load_asset(p)
            inv["crowds"][p] = bbox_info(obj)
            if p.endswith("m_tal_nrw_base") and isinstance(obj, unreal.SkeletalMesh):
                sk = obj.get_editor_property("skeleton")
                if sk:
                    # Collect bone names from reference skeleton via AnimSequence or SkeletalMesh
                    try:
                        # UE5.9 skeletal mesh bone query
                        for bi in range(min(120, obj.get_num_bones())):
                            inv["crowds_bones"].append(str(obj.get_bone_name(bi)))
                    except Exception as e:
                        inv["crowds_bones"] = [f"err:{e}"]

    # Inspect Blazer & Slacks & Hair material instance parameters so we can tint them rain-wet dark navy / trench charcoal!
    for mp in [
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/MI_m_nrw_blazer",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/MI_m_nrw_slacks",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/MI_m_nrw_turtleneck",
        "/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/MI_m_nrw_buttonDown",
        "/Game/Megaplant_Library/Tree_Rowan/Materials/MI_Rowan_02_Foliage",
    ]:
        if eal.does_asset_exist(mp):
            mi = unreal.load_asset(mp)
            info = {"class": type(mi).__name__}
            if isinstance(mi, unreal.MaterialInstance):
                info["scalars"] = {str(p.parameter_info.name): p.parameter_value for p in mi.get_editor_property("scalar_parameter_values")}
                info["vectors"] = {str(p.parameter_info.name): [round(p.parameter_value.r, 3), round(p.parameter_value.g, 3), round(p.parameter_value.b, 3), round(p.parameter_value.a, 3)] for p in mi.get_editor_property("vector_parameter_values")}
                parent = mi.get_editor_property("parent")
                info["parent"] = parent.get_path_name() if parent else None
            inv["mat_params"][mp] = info

    # 3. Inspect key ModularBuildingSet meshes (exact cm dimensions & orientation!)
    mbs_paths = [
        "/Game/ModularBuildingSet/Meshes/Store_fronts/store_front_windows_intact_4x1_a",
        "/Game/ModularBuildingSet/Meshes/Store_fronts/store_front_windows_intact_4x1_b",
        "/Game/ModularBuildingSet/Meshes/Store_fronts/store_front_door_4x1_a",
        "/Game/ModularBuildingSet/Meshes/Store_fronts/store_front_door_5x1_a",
        "/Game/ModularBuildingSet/Meshes/Store_fronts_interiors/store_front_windows_intact_4x1_a",
        "/Game/ModularBuildingSet/Meshes/Store_fronts_doors/store_front_door_a_left",
        "/Game/ModularBuildingSet/Meshes/Store_fronts_doors/store_front_door_a_right",
        "/Game/ModularBuildingSet/Meshes/Store_Upper_Wndws/windows_building_upper_4x1_a",
        "/Game/ModularBuildingSet/Meshes/Store_Upper_Wndws/windows_building_upper_4x1_b",
        "/Game/ModularBuildingSet/Meshes/Upper_Brick_Wndws/upper_brick_wndw_a_l_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Brick_Wndws/upper_brick_wndw_a_r_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Brick_Wndws/upper_brick_wndw_b_l_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Brick_Wndws/upper_brick_wndw_b_r_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Brick_Wndws/upper_brick_wndw_c_l_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Brick_Wndws/upper_brick_wndw_d_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Brick_Wndws/upper_brick_wall_a_l_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Brick_Wndws/upper_brick_wall_a_r_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Brick_Wndws/upper_brick_clmn_1x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Mid_Wndws/mid_brick_wndw_l_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Mid_Wndws/mid_brick_wndw_r_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Mid_Wndws/mid_brick_wndw_cnr_l_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Mid_Wndws/mid_brick_wndw_cnr_r_2x2",
        "/Game/ModularBuildingSet/Meshes/Upper_Deco/deco_fire_escape_balcony",
        "/Game/ModularBuildingSet/Meshes/Upper_Deco/deco_fire_escape_ladder",
        "/Game/ModularBuildingSet/Meshes/Upper_Deco/deco_fire_escape_ladder_top",
        "/Game/ModularBuildingSet/Meshes/Building_Deco/deco_windows_airconditioning",
        "/Game/ModularBuildingSet/Meshes/Building_Deco/deco_store_awning_intact_4x1",
        "/Game/ModularBuildingSet/Meshes/Roof_Trims/beam_roof_trim_4x1_a",
        "/Game/ModularBuildingSet/Meshes/Roof_Trims/beam_roof_trim_corner_4x4_a",
        "/Game/ModularBuildingSet/Meshes/Upper_Roof_Trims/beam_upper_roof_trim_a_4x1",
        "/Game/ModularBuildingSet/Meshes/Upper_Roof_Trims/beam_upper_roof_trim_a_cnr_4x4",
        "/Game/ModularBuildingSet/Meshes/Beams_Pillars/beam_pillar_metal_1x4",
        "/Game/ModularBuildingSet/Meshes/Beams_Pillars/beam_metal_window_divider_4x1",
        "/Game/ModularBuildingSet/Meshes/Beams_Pillars/beam_metal_window_divider_corner",
        "/Game/ModularBuildingSet/Meshes/Walls_Grounds/plane_wall_3x3",
        "/Game/ModularBuildingSet/Meshes/Walls_Grounds/plane_wall_3x2",
        "/Game/ModularBuildingSet/Meshes/Decals_Stickers_Posters/decal_poster_lost_chicken",
        "/Game/ModularBuildingSet/Meshes/Decals_Stickers_Posters/decal_sign_store_hours",
        "/Game/ModularBuildingSet/Meshes/Decals_Stickers_Posters/decal_sign_store_sorry_open",
    ]
    for p in mbs_paths:
        if eal.does_asset_exist(p):
            inv["modular_meshes"][p] = bbox_info(unreal.load_asset(p))

    # 4. Inspect CitySampleBuildings key landmarks + Megaplant Rowan Trees + ProceduralNaturePack trees
    cs_paths = [
        "/Game/CitySampleBuildings/Building/Library/Kit_Hero_Bldg/LevelInstance/BPP_SFB_Entrance_A1_N1",
        "/Game/CitySampleBuildings/Building/Library/Kit_Hero_Bldg/LevelInstance/BPP_SFB_Dome_A1_N1",
        "/Game/CitySampleBuildings/Building/Library/Kit_Hero_Bldg/LevelInstance/BPP_Bldg_Hero_Mid_NYG_Modern_A01_N1",
        "/Game/CitySampleBuildings/Building/Library/Kit_Hero_Bldg/LevelInstance/BPP_Bldg_Hero_Tower_CHC_A01_N1",
        "/Game/CitySampleBuildings/Building/Library/Kit_Hero_Bldg/LevelInstance/BPP_Bldg_Hero_Tower_CHJ_A01_N1",
        "/Game/CitySampleBuildings/Environment/RoofTop/Kit_RoofTop/BPP_Rooftop_Tower_NYG_A",
        "/Game/CitySampleBuildings/Building/CH/C/Kit_Prop_CHC/Mesh/SM_BLDG_Prop_Clock_Walll_A03_N1",
        "/Game/CitySampleBuildings/Building/CH/A/Kit_Prop_CHA/Mesh/SM_BLDG_Prop_Lamp_CHA_A01_N1",
        "/Game/CitySampleBuildings/Building/NY/A/Kit_Bldg_NYA_L1_B/Mesh/SM_BLDG_NYA_L1_B_Wall_04_N1",
        "/Game/CitySampleBuildings/Building/NY/A/Kit_Bldg_NYA_L1_B/Mesh/SM_BLDG_NYA_L1_B_Entrance_01_N1",
        "/Game/CitySampleBuildings/Building/NY/G/Kit_Bldg_NYG_L1_A/Mesh/SM_BLDG_NYG_L01_A_Column_01_N1",
        "/Game/CitySampleBuildings/Building/NY/G/Kit_Bldg_NYG_L1_A/Mesh/SM_BLDG_NYG_L01_A_Entrance_01_N1",
    ]
    for p in cs_paths:
        if eal.does_asset_exist(p):
            inv["citysample"][p] = bbox_info(unreal.load_asset(p))

    for p in [
        "/Game/Megaplant_Library/Tree_Rowan/Tree_Rowan_01/Tree_Rowan_01_A",
        "/Game/Megaplant_Library/Tree_Rowan/Tree_Rowan_01/Tree_Rowan_01_C",
        "/Game/Megaplant_Library/Tree_Rowan/Tree_Rowan_01/Tree_Rowan_01_E",
        "/Game/Megaplant_Library/Tree_Rowan/Tree_Rowan_01/Tree_Rowan_01_G",
        "/Game/ProceduralNaturePack/Meshes/trees_w_roots/large_tree_w_roots_a",
        "/Game/ProceduralNaturePack/Meshes/leaves/leaves_tree_01",
        "/Game/ProceduralNaturePack/Meshes/leaves/leaves_tree_b_01",
    ]:
        if eal.does_asset_exist(p):
            inv["trees"][p] = bbox_info(unreal.load_asset(p))

    with open(OUT_JSON, "w") as f:
        json.dump(inv, f, indent=2)
    unreal.log(f"[HYDE_INSPECT] Wrote full AAA asset inventory to {OUT_JSON}!")


if __name__ == "__main__":
    run()
