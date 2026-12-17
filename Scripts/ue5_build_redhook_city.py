"""
UE 5.9 Master Open-World Level Assembler — Hyde: Redhook (Art-Match Pass 3)
---------------------------------------------------------------------------
100% Solid StaticMesh 4-Door American Patrol Sedans (SM_vehCar_vehicle03_LOD /
vehicle06_LOD) tinted cleanly on `veh_carPaint` (dark navy Target A & white/blue
Target B), unified seamless Killer & loose draped belted Detective trenchcoat
with built-in sculpted heads & layered dark hair, dual-sign furnished Sal's Diner,
visible Corliss Clock Tower, horizon-framed Suspension Bridge, deep 395nm UV
Luminol wipe arcs (zero white cobble hotspot!), and seamless misty road horizon!
"""
import json
import math
import os
import unreal

MAP_PATH = "/Game/Maps/L_Redhook_Main"
SOCKETS_JSON = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/RedhookArtKit/Characters/hero_sockets.json"

eal = unreal.EditorAssetLibrary
aes = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def log(msg):
    unreal.log(f"[HYDE_CITY] {msg}")


def rot_ypr(yaw=0.0, pitch=0.0, roll=0.0):
    return unreal.Rotator(roll=float(roll), pitch=float(pitch), yaw=float(yaw))


def load_sm(path):
    obj = unreal.load_asset(path)
    if not obj:
        log(f"WARNING: Missing StaticMesh {path}")
    return obj


def load_mat(path):
    obj = unreal.load_asset(path)
    if not obj:
        log(f"WARNING: Missing Material {path}")
    return obj


def spawn_sm(mesh_path, loc, yaw=0.0, pitch=0.0, roll=0.0, scale=(1.0, 1.0, 1.0), label=None, mat_override=None, cast_shadow=True, no_collision=False):
    sm = load_sm(mesh_path)
    if not sm:
        return None
    a = aes.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), rot_ypr(yaw, pitch, roll))
    a.set_actor_scale3d(unreal.Vector(*scale))
    smc = a.static_mesh_component
    smc.set_static_mesh(sm)
    smc.set_mobility(unreal.ComponentMobility.STATIC)
    smc.set_cast_shadow(cast_shadow)
    if no_collision:
        smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    if mat_override is not None:
        m = load_mat(mat_override) if isinstance(mat_override, str) else mat_override
        if m:
            for i in range(max(1, smc.get_num_materials())):
                smc.set_material(i, m)
    if label:
        a.set_actor_label(label)
    return a


def spawn_point_light(loc, lumens, color, radius=1200.0, label="PointLight", source_radius=12.0, shadows=False, spec_scale=1.0):
    a = aes.spawn_actor_from_class(unreal.PointLight, unreal.Vector(*loc), rot_ypr())
    c = a.point_light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_intensity_units(unreal.LightUnits.LUMENS)
    c.set_intensity(float(lumens))
    c.set_light_color(unreal.LinearColor(*color, 1.0))
    c.set_attenuation_radius(float(radius))
    c.set_source_radius(float(source_radius))
    c.set_cast_shadows(shadows)
    try:
        c.set_editor_property("specular_scale", float(spec_scale))
    except Exception:
        pass
    a.set_actor_label(label)
    return a


def spawn_spot_light(loc, yaw, pitch, lumens, color, inner=20.0, outer=52.0, radius=2200.0, label="SpotLight", shadows=False, spec_scale=1.0):
    a = aes.spawn_actor_from_class(unreal.SpotLight, unreal.Vector(*loc), rot_ypr(yaw, pitch, 0.0))
    c = a.spot_light_component
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_intensity_units(unreal.LightUnits.LUMENS)
    c.set_intensity(float(lumens))
    c.set_light_color(unreal.LinearColor(*color, 1.0))
    c.set_inner_cone_angle(float(inner))
    c.set_outer_cone_angle(float(outer))
    c.set_attenuation_radius(float(radius))
    c.set_cast_shadows(shadows)
    try:
        c.set_editor_property("specular_scale", float(spec_scale))
    except Exception:
        pass
    a.set_actor_label(label)
    return a


def spawn_plane(loc, scale_xy, mat_path, yaw=0.0, pitch=0.0, roll=0.0, label="Plane", cast_shadow=False, no_collision=True):
    return spawn_sm(
        "/Engine/BasicShapes/Plane",
        loc,
        yaw=yaw,
        pitch=pitch,
        roll=roll,
        scale=(scale_xy[0], scale_xy[1], 1.0),
        label=label,
        mat_override=mat_path,
        cast_shadow=cast_shadow,
        no_collision=no_collision,
    )


def spawn_steam_plume(loc, height_scale=2.5, width_scale=1.8, label="Steam"):
    for idx, yw in enumerate((0.0, 45.0, 90.0, 135.0)):
        spawn_plane(
            (loc[0], loc[1], loc[2] + height_scale * 48.0),
            (height_scale, width_scale),
            "/Game/ArtKit/Materials/M_ArtKit_SteamPlume",
            yaw=yw,
            pitch=90.0,
            label=f"{label}_{idx}",
            cast_shadow=False,
            no_collision=True,
        )


def spawn_rain_sheet(loc, yaw, width_m=20.0, height_m=12.0, label="RainSheet"):
    spawn_plane(
        loc,
        (height_m, width_m),
        "/Game/ArtKit/Materials/M_ArtKit_RainStreaks",
        yaw=yaw,
        pitch=90.0,
        label=label,
        cast_shadow=False,
        no_collision=True,
    )


def detect_y_protrusion_sign(mesh_path):
    sm = load_sm(mesh_path)
    if not sm:
        return 1
    b = sm.get_bounding_box()
    sign = 1 if abs(b.max.y) >= abs(b.min.y) else -1
    log(f"Bounds {mesh_path.split('/')[-1]}: X=[{b.min.x:.0f},{b.max.x:.0f}] Y=[{b.min.y:.0f},{b.max.y:.0f}] Z=[{b.min.z:.0f},{b.max.z:.0f}] -> y_sign={sign:+d}")
    return sign


def spawn_sedan_sm(loc, yaw_deg, vehicle_id="vehicle03_Car", paint_mat_path=None, is_police=False, is_white_livery=False, headlights=True, scale_mul=1.0, label="Sedan"):
    """
    Spawns a 100% solid StaticMesh CitySample 4-Door American Sedan (`SM_vehCar_vehicle03_LOD` / `vehicle06_LOD`):
    - ZERO bone collapse! ZERO ChaosVehicle flying!
    - Exact `veh_carPaint` material override -> glossy Dark Navy (Target A) or Crisp Police White (Target B)!
    """
    short = vehicle_id.split("_")[0]
    sm_path = f"/Game/CitySampleVehicles/{vehicle_id}/Mesh/SM_vehCar_{short}_LOD"
    sm = load_sm(sm_path)
    if not sm:
        return None
    b = sm.get_bounding_box()
    # Ground bottom of tires cleanly onto loc[2]!
    z_ground = loc[2] - b.min.z * scale_mul
    a = aes.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(loc[0], loc[1], z_ground), rot_ypr(yaw_deg))
    a.set_actor_label(label)
    a.set_actor_scale3d(unreal.Vector(scale_mul, scale_mul, scale_mul))
    smc = a.static_mesh_component
    smc.set_static_mesh(sm)
    smc.set_mobility(unreal.ComponentMobility.STATIC)
    smc.set_cast_shadow(True)

    # Override exact `veh_carPaint` slot!
    paint_mat = load_mat(paint_mat_path) if paint_mat_path else None
    if paint_mat:
        for idx, slot in enumerate(sm.get_editor_property("static_materials")):
            sname = str(slot.material_slot_name).lower()
            if "carpaint" in sname or "paint" in sname:
                smc.set_material(idx, paint_mat)

    # Local forward is +X on CitySampleVehicles (`b.max.x` is front bumper, `b.max.z` is roof top!)
    rad = math.radians(yaw_deg)
    fx, fy = math.cos(rad), math.sin(rad)
    rx, ry = -fy, fx
    roof_z = b.max.z * scale_mul
    front_x = b.max.x * scale_mul - 6.0
    half_w = (b.max.y - b.min.y) * 0.5 * scale_mul

    def wpt(dx, dy, dz):
        return (loc[0] + fx * dx + rx * dy, loc[1] + fy * dx + ry * dy, loc[2] + dz)

    if is_police:
        # Low-profile 3D Police Roof Lightbar resting flush on roof_z!
        spawn_sm("/Engine/BasicShapes/Cube", wpt(-18, 0, roof_z + 2.0), yaw=yaw_deg, scale=(0.24, 1.18, 0.06), label=f"{label}_BarBase", mat_override="/Game/ArtKit/Materials/M_Kit_Iron", no_collision=True)
        spawn_sm("/Engine/BasicShapes/Cube", wpt(-18, -32, roof_z + 7.5), yaw=yaw_deg, scale=(0.22, 0.48, 0.09), label=f"{label}_BarRed", mat_override="/Game/ArtKit/Materials/M_ArtKit_BeaconRed", no_collision=True, cast_shadow=False)
        spawn_sm("/Engine/BasicShapes/Cube", wpt(-18,  32, roof_z + 7.5), yaw=yaw_deg, scale=(0.22, 0.48, 0.09), label=f"{label}_BarBlue", mat_override="/Game/ArtKit/Materials/M_ArtKit_BeaconBlue", no_collision=True, cast_shadow=False)

        if is_white_livery:
            for side_s, yw_off in ((-1, 90.0), (1, -90.0)):
                spawn_plane(
                    wpt(-10, side_s * (half_w + 1.5), roof_z * 0.44),
                    (0.36, 2.35),
                    "/Game/ArtKit/Materials/M_ArtKit_PoliceStripe",
                    yaw=yaw_deg + yw_off,
                    pitch=90.0,
                    label=f"{label}_Livery_{side_s}",
                )

        spawn_point_light(wpt(-18, -38, roof_z + 24), lumens=380.0, color=(1.0, 0.12, 0.10), radius=1050.0, label=f"{label}_RedBounce", shadows=False)
        spawn_point_light(wpt(-18,  38, roof_z + 24), lumens=420.0, color=(0.14, 0.42, 1.0), radius=1050.0, label=f"{label}_BlueBounce", shadows=False)

    if headlights:
        for side_s in (-1, 1):
            p = wpt(front_x, side_s * (half_w * 0.64), roof_z * 0.46)
            spawn_sm("/Engine/BasicShapes/Sphere", p, yaw=yaw_deg, scale=(0.10, 0.22, 0.11), label=f"{label}_HL_{side_s}", mat_override="/Game/ArtKit/Materials/M_ArtKit_Headlight", no_collision=True, cast_shadow=False)
            spawn_spot_light(wpt(front_x + 12, side_s * (half_w * 0.64), roof_z * 0.46), yaw=yaw_deg, pitch=-9.0, lumens=540.0, color=(1.0, 0.85, 0.60), inner=16.0, outer=44.0, radius=1850.0, label=f"{label}_Beam_{side_s}", shadows=False, spec_scale=0.45)

    log(f"Spawned SOLID 4-door {label} ({short}_LOD) at {loc} roof_z={roof_z:.0f}cm")
    return a


def spawn_gooseneck_lamp(loc, yaw_deg, lumens=1550.0, label="StreetLamp"):
    spawn_sm("/Game/ArtKit/Meshes/SM_Gooseneck_Streetlamp", loc, yaw=yaw_deg, label=label)
    rad = math.radians(yaw_deg)
    bx = loc[0] + math.cos(rad) * 255.0
    by = loc[1] + math.sin(rad) * 255.0
    bz = loc[2] + 775.0
    spawn_spot_light(
        (bx, by, bz),
        yaw=yaw_deg,
        pitch=-82.0,
        lumens=lumens,
        color=(1.0, 0.72, 0.36),
        inner=30.0,
        outer=66.0,
        radius=2400.0,
        label=f"{label}_Spot",
        shadows=False,
    )
    spawn_point_light((bx, by, bz - 16.0), lumens=240.0, color=(1.0, 0.72, 0.36), radius=750.0, label=f"{label}_Glow", source_radius=20.0, shadows=False)


# ---------------------------------------------------------------------------
# ATMOSPHERE & LIGHTING — CALIBRATED MOODY RAINY NIGHT (ZERO WARNINGS!)
# ---------------------------------------------------------------------------
def build_atmosphere():
    spawn_sm(
        "/Engine/BasicShapes/Sphere",
        (7000.0, -1500.0, -2000.0),
        scale=(1000.0, 1000.0, 1000.0),
        label="Redhook_RainySkyDome",
        mat_override="/Game/ArtKit/Materials/M_ArtKit_SkyDome",
        cast_shadow=False,
        no_collision=True,
    )

    dl = aes.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 4000), rot_ypr(-32.0, -48.0, 0.0))
    dc = dl.light_component
    dc.set_mobility(unreal.ComponentMobility.MOVABLE)
    dc.set_intensity(0.36)
    dc.set_light_color(unreal.LinearColor(0.52, 0.66, 0.84, 1.0))
    dc.set_cast_shadows(True)
    dl.set_actor_label("Redhook_TwilightMoon")

    sl = aes.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 3500), rot_ypr())
    sc = sl.light_component
    sc.set_mobility(unreal.ComponentMobility.MOVABLE)
    sc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    hdri = unreal.load_asset("/Game/HDRIs/Redhook/Redhook_Overcast_Harbour")
    if hdri:
        sc.set_editor_property("cubemap", hdri)
    sc.set_intensity(0.46)
    sc.set_light_color(unreal.LinearColor(0.54, 0.68, 0.86, 1.0))
    sc.set_editor_property("real_time_capture", False)
    sl.set_actor_label("Redhook_RainSkyLight")

    fog = aes.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 150), rot_ypr())
    fc = fog.component
    fc.set_fog_density(0.0145)
    fc.set_fog_height_falloff(0.15)
    fc.set_fog_inscattering_color(unreal.LinearColor(0.11, 0.16, 0.22, 1.0))
    fc.set_fog_max_opacity(0.94)
    fc.set_start_distance(160.0)
    try:
        fc.set_editor_property("enable_volumetric_fog", True)
        fc.set_editor_property("volumetric_fog_scattering_distribution", 0.40)
        fc.set_editor_property("volumetric_fog_albedo", unreal.Color(145, 168, 192, 255))
        fc.set_editor_property("volumetric_fog_extinction_scale", 0.85)
    except Exception:
        pass
    fog.set_actor_label("Redhook_RainMistFog")

    ppv = aes.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), rot_ypr())
    ppv.set_editor_property("unbound", True)
    st = ppv.get_editor_property("settings")
    st.set_editor_property("override_auto_exposure_method", True)
    st.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM)
    st.set_editor_property("override_auto_exposure_min_brightness", True)
    st.set_editor_property("auto_exposure_min_brightness", 0.65)
    st.set_editor_property("override_auto_exposure_max_brightness", True)
    st.set_editor_property("auto_exposure_max_brightness", 1.45)
    st.set_editor_property("override_auto_exposure_bias", True)
    st.set_editor_property("auto_exposure_bias", -0.68)
    st.set_editor_property("override_bloom_intensity", True)
    st.set_editor_property("bloom_intensity", 0.30)
    st.set_editor_property("override_bloom_threshold", True)
    st.set_editor_property("bloom_threshold", 1.25)
    st.set_editor_property("override_vignette_intensity", True)
    st.set_editor_property("vignette_intensity", 0.38)
    st.set_editor_property("override_color_saturation", True)
    st.set_editor_property("color_saturation", unreal.Vector4(0.92, 0.94, 0.97, 1.0))
    ppv.set_editor_property("settings", st)
    ppv.set_actor_label("Redhook_NoirPostProcess")


# ---------------------------------------------------------------------------
# ZONE 1 — CORLISS COLLEGE · REDHOOK AVENUE (TARGET ART A!)
# ---------------------------------------------------------------------------
def build_zone1_corliss_avenue():
    corliss_front_y = detect_y_protrusion_sign("/Game/ArtKit/Meshes/SM_Corliss_PorticoHall")
    brown_front_y = detect_y_protrusion_sign("/Game/ArtKit/Meshes/SM_Brooklyn_Brownstone")
    corliss_yaw = 0.0 if corliss_front_y > 0 else 180.0
    brown_yaw = 0.0 if brown_front_y < 0 else 180.0

    # 1. Extended Wet Glassy Asphalt Avenue (X = -3000 .. +25000 -> dissolves smoothly into coastal rain mist!)
    spawn_plane((11000.0, 0.0, 0.0), (280.0, 12.6), "/Game/ArtKit/Materials/M_ArtKit_WetAsphalt_Puddles", label="Corliss_WetAsphalt_Road", no_collision=False)

    for side_s, name_s in ((-1.0, "Left"), (1.0, "Right")):
        spawn_sm("/Engine/BasicShapes/Cube", (10500.0, side_s * 940.0, 8.0), scale=(270.0, 6.4, 0.16), label=f"Corliss_Sidewalk_{name_s}", mat_override="/Game/ArtKit/Materials/M_ArtKit_WetConcrete")
        spawn_sm("/Engine/BasicShapes/Cube", (10500.0, side_s * 622.0, 9.0), scale=(270.0, 0.24, 0.18), label=f"Corliss_Curb_{name_s}", mat_override="/Game/ArtKit/Materials/M_Kit_Limestone")

    # 2. LEFT SIDE — CORLISS COLLEGE PORTICO HALL + ORGANIC AUTUMN TREES + VISIBLE 40M CLOCK TOWER!
    spawn_sm("/Game/ArtKit/Meshes/SM_Corliss_PorticoHall", (720.0, -1720.0, 16.0), yaw=corliss_yaw, label="Corliss_PorticoHall_Hero")
    spawn_point_light((720.0, -860.0, 440.0), lumens=1450.0, color=(1.0, 0.72, 0.36), radius=1200.0, label="Corliss_PorticoLamp", source_radius=18.0)
    spawn_point_light((1050.0, -940.0, 310.0), lumens=520.0, color=(1.0, 0.68, 0.34), radius=900.0, label="Corliss_WindowSpill")

    # Recessed lower academic wing + ICONIC CORLISS CLOCK TOWER rising unmistakably in upper-left-center sky!
    spawn_sm("/Game/ArtKit/Meshes/SM_Corliss_PorticoHall", (3120.0, -2250.0, 16.0), yaw=corliss_yaw, scale=(0.95, 0.95, 0.72), label="Corliss_WestWing")
    spawn_sm("/Game/ArtKit/Meshes/SM_Corliss_ClockTower", (3050.0, -1040.0, 0.0), yaw=180.0, scale=(0.92, 0.92, 0.92), label="Corliss_ClockTower_Hero")
    spawn_point_light((2650.0, -1040.0, 2500.0), lumens=1200.0, color=(1.0, 0.84, 0.56), radius=1350.0, label="Corliss_ClockFaceGlow")

    for lx in (6200.0, 8200.0, 10200.0, 12200.0):
        spawn_sm("/Game/ArtKit/Meshes/SM_Brooklyn_Brownstone", (lx, -1840.0, 16.0), yaw=(brown_yaw + 180.0) % 360.0, label=f"Corliss_FarLeft_{int(lx)}")

    spawn_sm("/Game/ArtKit/Meshes/SM_AutumnTree", (1980.0, -1140.0, 16.0), yaw=25.0, scale=(1.10, 1.10, 1.12), label="Corliss_AutumnTree_Near")
    spawn_sm("/Game/ArtKit/Meshes/SM_AutumnTree", (4450.0, -1040.0, 16.0), yaw=115.0, scale=(1.00, 1.00, 1.00), label="Corliss_AutumnTree_Mid")
    spawn_sm("/Game/ArtKit/Meshes/SM_AutumnTree", (7200.0, -960.0, 16.0), yaw=200.0, scale=(0.95, 0.95, 0.95), label="Corliss_AutumnTree_Far")

    # 3. RIGHT SIDE — 4-STORY RED-BRICK BROOKLYN BROWNSTONES W/ GRANITE STOOPS & FIRE ESCAPES!
    for idx, bx in enumerate((620.0, 2480.0, 4340.0, 6200.0, 8060.0, 9920.0, 11780.0)):
        spawn_sm("/Game/ArtKit/Meshes/SM_Brooklyn_Brownstone", (bx, 1740.0, 16.0), yaw=brown_yaw, label=f"Brooklyn_Brownstone_{idx}")
        if idx < 3:
            spawn_point_light((bx, 980.0, 320.0), lumens=520.0, color=(1.0, 0.68, 0.34), radius=1000.0, label=f"Brownstone_WarmSpill_{idx}")

    spawn_sm("/Game/Models/Redhook/TrashBin/metal_trash_can1", (720.0, 880.0, 16.0), yaw=12.0, label="Corliss_RightTrashBin")

    # 4. HORIZON CENTER — TWIN-TOWER STEEL SUSPENSION BRIDGE FRAMED COMPLETELY IN MISTY SKY!
    spawn_sm("/Game/ArtKit/Meshes/SM_Redhook_SuspensionBridge", (17800.0, 80.0, -340.0), yaw=-12.0, scale=(0.64, 0.64, 0.64), label="Redhook_SuspensionBridge_Hero")
    spawn_point_light((16800.0, 80.0, 1800.0), lumens=5800.0, color=(0.52, 0.66, 0.84), radius=8500.0, label="Bridge_MistHighlight")

    for path, pos, yw, sc in [
        ("/Game/CitySampleBuildings/Building/NY/NY_Building_001/SM_NY_Building_001", (21500.0, -2800.0, 0.0), 0.0, 1.0),
        ("/Game/CitySampleBuildings/Building/NY/NY_Building_002/SM_NY_Building_002", (22800.0,  2600.0, 0.0), 90.0, 1.1),
    ]:
        if eal.does_asset_exist(path):
            spawn_sm(path, pos, yaw=yw, scale=(sc, sc, sc), label=f"Skyline_{path.split('/')[-1]}")

    # 5. CURVED NYC GOOSE-NECK SODIUM STREETLAMPS DOWN BOTH CURBS!
    for lx in (1900.0, 4250.0, 6750.0, 9350.0, 11900.0):
        spawn_gooseneck_lamp((lx, 645.0, 16.0), yaw_deg=-90.0, lumens=1600.0, label=f"Corliss_Lamp_R_{int(lx)}")
    for lx in (3000.0, 5550.0, 8100.0, 10700.0):
        spawn_gooseneck_lamp((lx, -645.0, 16.0), yaw_deg=90.0, lumens=1500.0, label=f"Corliss_Lamp_L_{int(lx)}")

    # 6. WET STREET FOREGROUND: STORM GRATES, AUTUMN CURB LEAVES, BILLOWING MANHOLE STEAM!
    spawn_sm("/Game/ArtKit/Meshes/SM_StormGrate", (420.0, -760.0, 16.8), yaw=0.0, scale=(1.15, 1.15, 1.0), label="Corliss_SidewalkGrate")
    spawn_sm("/Game/ArtKit/Meshes/SM_StormGrate", (480.0, -565.0, 0.8), yaw=0.0, scale=(1.0, 0.9, 1.0), label="Corliss_CurbDrain")
    spawn_sm("/Game/ArtKit/Meshes/SM_StormGrate", (1080.0, 105.0, 0.8), yaw=15.0, scale=(0.85, 1.0, 1.0), label="Corliss_CenterManhole")
    spawn_steam_plume((1080.0, 105.0, 2.0), height_scale=2.5, width_scale=1.7, label="Corliss_ManholeSteam")

    for lx, ly, yw in [
        (340.0, -605.0, 12.0), (680.0, -595.0, -8.0), (1040.0, -610.0, 22.0),
        (1420.0, -600.0, -14.0), (560.0, 595.0, 175.0), (960.0, 610.0, 160.0), (1520.0, 595.0, 190.0),
    ]:
        spawn_sm("/Game/ArtKit/Meshes/SM_AutumnLeaves_Cluster", (lx, ly, 1.2), yaw=yw, scale=(1.05, 1.05, 1.0), label=f"CurbLeaves_{int(lx)}_{int(ly)}", no_collision=True)

    # 7. SOLID 4-DOOR DARK-NAVY AMERICAN PATROL SEDAN ON RIGHT CURB + DISTANT ONCOMING SEDANS!
    spawn_sedan_sm(
        (1280.0, 455.0, 0.0),
        yaw_deg=176.0,
        vehicle_id="vehicle03_Car",
        paint_mat_path="/Game/ArtKit/Materials/M_ArtKit_PoliceDarkNavy",
        is_police=True,
        is_white_livery=False,
        headlights=True,
        scale_mul=0.92,
        label="Corliss_PatrolCruiser_Hero",
    )
    spawn_sedan_sm((4350.0, 155.0, 0.0), yaw_deg=180.0, vehicle_id="vehicle06_Car", paint_mat_path="/Game/ArtKit/Materials/M_ArtKit_HeroCoat_Killer", headlights=True, label="Corliss_Traffic_Car1")
    spawn_sedan_sm((5600.0, 310.0, 0.0), yaw_deg=178.0, vehicle_id="vehicle02_Car", headlights=True, label="Corliss_Traffic_Car2")

    # 8. TWO PEDESTRIANS WALKING AWAY UNDER BLACK UMBRELLAS!
    ped_front_y = detect_y_protrusion_sign("/Game/ArtKit/Characters/SM_Pedestrian_Umbrella_A")
    ped_away_yaw = -90.0 if ped_front_y > 0 else 90.0
    spawn_sm("/Game/ArtKit/Characters/SM_Pedestrian_Umbrella_A", (1880.0, -175.0, 2.0), yaw=ped_away_yaw, label="Corliss_UmbrellaPed_1")
    spawn_sm("/Game/ArtKit/Characters/SM_Pedestrian_Umbrella_B", (2280.0, -85.0, 2.0), yaw=ped_away_yaw + 6.0, label="Corliss_UmbrellaPed_2")

    # 9. FALLING DIAGONAL RAIN CURTAINS (including near-camera subtle rain streaks!)
    for rx, w_m in ((650.0, 14.0), (1450.0, 18.0), (2800.0, 24.0), (5400.0, 32.0)):
        spawn_rain_sheet((rx, 0.0, 460.0), yaw=90.0, width_m=w_m, height_m=12.0, label=f"Corliss_Rain_{int(rx)}")

    # 10. PLAYER START + SOFT COOL RAIN SKY RIM ON PROTAGONIST'S WET SHOULDERS!
    ps = aes.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(160.0, -245.0, 96.0), rot_ypr(yaw=2.5))
    ps.set_actor_label("Redhook_PlayerStart")
    spawn_point_light((120.0, -210.0, 240.0), lumens=145.0, color=(0.68, 0.80, 0.98), radius=380.0, label="Hero_WetShoulderRim", source_radius=35.0)

    cam1 = aes.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(-75.0, -195.0, 150.0), rot_ypr(yaw=2.5, pitch=-4.5))
    cam1.camera_component.set_editor_property("field_of_view", 54.0)
    cam1.set_actor_label("Cam_01_KillerArtMatch")


# ---------------------------------------------------------------------------
# ZONE 2 — ASHGROVE HEIGHTS · SAL'S DINER ALLEY (TARGET ART B!)
# ---------------------------------------------------------------------------
def build_zone2_sals_diner_alley():
    sockets = {"det_uv_lens_ue_local": [15.14, 61.41, 79.15]}
    if os.path.exists(SOCKETS_JSON):
        with open(SOCKETS_JSON) as f:
            sockets.update(json.load(f))

    diner_front_y = detect_y_protrusion_sign("/Game/ArtKit/Meshes/SM_SalsDiner_Corner")
    det_front_y = detect_y_protrusion_sign("/Game/ArtKit/Characters/SM_Hyde_Detective_Crouch")
    off_front_y = detect_y_protrusion_sign("/Game/ArtKit/Characters/SM_Officer_Uniform")
    ped_front_y = detect_y_protrusion_sign("/Game/ArtKit/Characters/SM_Pedestrian_Umbrella_A")

    # 1. Connecting Wet Glassy Asphalt Cross-Street + Mossy Cobblestone Alley!
    spawn_plane((5450.0, -3400.0, -0.5), (34.0, 74.0), "/Game/ArtKit/Materials/M_ArtKit_WetAsphalt_Puddles", label="Ashgrove_CrossStreet_Asphalt", no_collision=False)
    spawn_plane((3650.0, -4400.0, 0.2), (20.0, 6.8), "/Game/ArtKit/Materials/M_ArtKit_WetCobblestone", label="Ashgrove_Alley_Cobbles", no_collision=False)
    spawn_sm("/Engine/BasicShapes/Cube", (3650.0, -4125.0, 7.0), scale=(18.0, 0.85, 0.14), label="Alley_RightCurb", mat_override="/Game/ArtKit/Materials/M_ArtKit_WetConcrete")
    spawn_sm("/Engine/BasicShapes/Cube", (5450.0, -5140.0, 8.0), scale=(20.0, 15.0, 0.16), label="SalsDiner_Sidewalk", mat_override="/Game/ArtKit/Materials/M_ArtKit_WetConcrete")
    spawn_sm("/Engine/BasicShapes/Cube", (5450.0, -3900.0, 8.0), scale=(22.0, 4.2, 0.16), label="Alley_RightCornerSidewalk", mat_override="/Game/ArtKit/Materials/M_ArtKit_WetConcrete")

    # 2. LEFT & RIGHT WEATHERED RED-BRICK ALLEY FLANK WALLS + CRIME TAPE + CYAN UV BRICK SPLASH!
    spawn_sm("/Game/ArtKit/Meshes/SM_Alley_BrickFlank", (3420.0, -4860.0, 0.0), yaw=0.0, label="Alley_LeftBrickWall")
    spawn_sm("/Game/ArtKit/Meshes/SM_Alley_BrickFlank", (3420.0, -3760.0, 0.0), yaw=180.0, label="Alley_RightBrickWall")

    spawn_sm("/Game/ArtKit/Meshes/SM_CrimeTape_Strip", (3680.0, -4634.0, 114.0), yaw=0.0, scale=(0.68, 1.0, 1.0), label="CrimeTape_LeftWall", no_collision=True)
    spawn_sm("/Game/ArtKit/Meshes/SM_CrimeTape_Strip", (4420.0, -4380.0, 112.0), yaw=82.0, scale=(1.08, 1.0, 1.0), label="CrimeTape_AlleyMouth", no_collision=True)
    spawn_sm("/Game/ArtKit/Meshes/SM_CrimeTape_Strip", (5460.0, -4220.0, 110.0), yaw=90.0, scale=(1.45, 1.0, 1.0), label="CrimeTape_CrossStreet", no_collision=True)

    spawn_plane((3540.0, -4634.0, 52.0), (0.95, 1.15), "/Game/ArtKit/Materials/M_ArtKit_UVWallGlow", yaw=0.0, pitch=90.0, label="Alley_LeftWall_UVSplash")

    # 3. FOREGROUND LEFT HERO — UNIFIED CROUCHING DETECTIVE IN LOOSE BELTED TRENCHCOAT + BUILT-IN HEAD/HAIR + UV BEAM!
    facing_deg = 38.0
    det_yaw = (-90.0 if det_front_y > 0 else 90.0) + facing_deg
    det_loc = (3465.0, -4510.0, 0.0)
    spawn_sm("/Game/ArtKit/Characters/SM_Hyde_Detective_Crouch", det_loc, yaw=det_yaw, label="Detective_Hero_Crouch")

    rad = math.radians(det_yaw)
    c_y, s_y = math.cos(rad), math.sin(rad)
    lx, ly, lz = sockets["det_uv_lens_ue_local"]
    uv_lens = (det_loc[0] + lx * c_y - ly * s_y, det_loc[1] + lx * s_y + ly * c_y, det_loc[2] + lz)
    luminol_pt = (3755.0, -4355.0, 1.6)

    # Volumetric 395nm Purple-Blue UV Flashlight Cone + Deep-Violet UV SpotLight (specular_scale=0.08 -> ZERO white pinhole blob!)
    vdx, vdy, vdz = luminol_pt[0] - uv_lens[0], luminol_pt[1] - uv_lens[1], luminol_pt[2] - uv_lens[2]
    beam_yaw = math.degrees(math.atan2(vdy, vdx))
    beam_pitch = math.degrees(math.atan2(vdz, math.hypot(vdx, vdy)))
    beam_dist = math.sqrt(vdx * vdx + vdy * vdy + vdz * vdz)

    spawn_sm("/Game/ArtKit/Characters/SM_UV_LightBeamCone", uv_lens, yaw=beam_yaw, pitch=beam_pitch, scale=(beam_dist / 115.0, 1.18, 1.18), label="Detective_UV_BeamCone", cast_shadow=False, no_collision=True)
    spawn_spot_light(uv_lens, yaw=beam_yaw, pitch=beam_pitch, lumens=220.0, color=(0.28, 0.20, 1.0), inner=16.0, outer=42.0, radius=620.0, label="Detective_UV_SpotLight", shadows=False, spec_scale=0.08)
    spawn_point_light((3730.0, -4375.0, 26.0), lumens=85.0, color=(0.24, 0.50, 1.0), radius=340.0, label="Luminol_BlueBounce", spec_scale=0.10)
    # Subtle soft sky rim catching rain droplets across Detective's wet trenchcoat shoulders & belt
    spawn_point_light((3420.0, -4465.0, 185.0), lumens=145.0, color=(0.64, 0.78, 0.96), radius=360.0, label="Detective_WetCoatRim", source_radius=32.0, spec_scale=0.55)

    # 4. VIVID GLOWING CURVED LUMINOL RAG-WIPE ARCS + YELLOW EVIDENCE TENTS "01" & "02"!
    spawn_plane(luminol_pt, (1.22, 1.06), "/Game/ArtKit/Materials/M_ArtKit_LuminolWipe", yaw=22.0, label="Alley_Luminol_WipeArcs")
    spawn_sm("/Game/ArtKit/Meshes/SM_EvidenceTent_01", (3905.0, -4325.0, 0.4), yaw=-72.0, scale=(1.18, 1.18, 1.18), label="EvidenceTent_01")
    spawn_sm("/Game/ArtKit/Meshes/SM_EvidenceTent_02", (3865.0, -4270.0, 0.4), yaw=-84.0, scale=(1.18, 1.18, 1.18), label="EvidenceTent_02")

    # 5. MIDGROUND CENTER — ICONIC "SAL'S DINER" WITH CRISP LEGIBLE SIGN & COZY WARM-LIT RED VINYL BOOTHS!
    diner_yaw = 26.0 if diner_front_y > 0 else -64.0
    spawn_sm("/Game/ArtKit/Meshes/SM_SalsDiner_Corner", (5460.0, -5140.0, 16.0), yaw=diner_yaw, label="SalsDiner_Corner_Hero")
    spawn_point_light((5220.0, -4900.0, 265.0), lumens=580.0, color=(0.84, 0.96, 0.86), radius=1150.0, label="SalsDiner_InteriorGlow", source_radius=45.0, spec_scale=0.35)
    spawn_point_light((5080.0, -4780.0, 145.0), lumens=260.0, color=(1.0, 0.78, 0.46), radius=750.0, label="SalsDiner_BoothWarmth", source_radius=30.0, spec_scale=0.25)
    spawn_sm("/Game/Models/Redhook/TrashBin/metal_trash_can1", (4760.0, -4820.0, 16.0), yaw=35.0, label="SalsDiner_TrashCan")

    # 6. MIDGROUND RIGHT — FULL WHITE & BLUE 4-DOOR REDHOOK PD SEDAN + OFFICER + 2 UMBRELLA WITNESSES + STEAM!
    spawn_sedan_sm(
        (5900.0, -4020.0, 0.0),
        yaw_deg=-86.0,
        vehicle_id="vehicle03_Car",
        paint_mat_path="/Game/ArtKit/Materials/M_ArtKit_PoliceWhite",
        is_police=True,
        is_white_livery=True,
        headlights=True,
        scale_mul=0.92,
        label="Ashgrove_PatrolCruiser_Hero",
    )

    off_yaw = 0.0 if off_front_y > 0 else 180.0
    ped_to_off_yaw = 180.0 if ped_front_y > 0 else 0.0
    spawn_sm("/Game/ArtKit/Characters/SM_Officer_Uniform", (5340.0, -3810.0, 16.0), yaw=off_yaw + 12.0, label="Ashgrove_Officer_Hero")
    spawn_sm("/Game/ArtKit/Characters/SM_Pedestrian_Umbrella_A", (5390.0, -3680.0, 16.0), yaw=ped_to_off_yaw - 18.0, label="Ashgrove_Witness_1")
    spawn_sm("/Game/ArtKit/Characters/SM_Pedestrian_Umbrella_B", (5365.0, -3605.0, 16.0), yaw=ped_to_off_yaw + 10.0, label="Ashgrove_Witness_2")

    spawn_sm("/Game/ArtKit/Meshes/SM_StormGrate", (4820.0, -3960.0, 0.8), yaw=0.0, scale=(0.95, 0.95, 1.0), label="Ashgrove_AlleyGrate")
    spawn_steam_plume((4820.0, -3960.0, 2.0), height_scale=2.2, width_scale=1.6, label="Ashgrove_GrateSteam")

    # 7. OPEN RAINY SKYLINE BEHIND SAL'S DINER & CROSS-STREET: WATER TOWER, STREETLAMPS, CRANES, SKYLINE!
    brown_front_y = detect_y_protrusion_sign("/Game/ArtKit/Meshes/SM_Brooklyn_Brownstone")
    b_yaw = 0.0 if brown_front_y > 0 else 180.0
    spawn_sm("/Game/ArtKit/Meshes/SM_Brooklyn_Brownstone", (7650.0, -5620.0, 16.0), yaw=b_yaw, scale=(0.95, 0.95, 1.02), label="Ashgrove_BgTenement_1")
    spawn_sm("/Game/ArtKit/Meshes/SM_RooftopWaterTower", (7650.0, -4020.0, 1580.0), yaw=15.0, scale=(1.15, 1.15, 1.15), label="Ashgrove_RooftopWaterTower")
    spawn_sm("/Game/ArtKit/Meshes/SM_Brooklyn_Brownstone", (8900.0, -2600.0, 16.0), yaw=(b_yaw + 180.0) % 360.0, scale=(0.95, 0.95, 1.0), label="Ashgrove_BgTenement_2")

    spawn_gooseneck_lamp((6550.0, -4450.0, 16.0), yaw_deg=90.0, lumens=1550.0, label="Ashgrove_Lamp_Center")
    spawn_gooseneck_lamp((8400.0, -3920.0, 16.0), yaw_deg=-90.0, lumens=1400.0, label="Ashgrove_Lamp_Far")

    spawn_sm("/Game/ArtKit/Meshes/SM_HarborCrane", (10500.0, -3720.0, 0.0), yaw=128.0, scale=(0.94, 0.94, 0.98), label="Ashgrove_HarborCrane")
    for path, pos, yw, sc in [
        ("/Game/CitySampleBuildings/Building/NY/NY_Building_001/SM_NY_Building_001", (15200.0, -4250.0, 0.0), 0.0, 1.15),
        ("/Game/CitySampleBuildings/Building/NY/NY_Building_002/SM_NY_Building_002", (16600.0, -3350.0, 0.0), 90.0, 1.25),
    ]:
        if eal.does_asset_exist(path):
            spawn_sm(path, pos, yaw=yw, scale=(sc, sc, sc), label=f"Ashgrove_Skyline_{path.split('/')[-1]}")

    spawn_rain_sheet((3920.0, -4250.0, 380.0), yaw=90.0, width_m=14.0, height_m=10.0, label="Ashgrove_Rain_Close")
    spawn_rain_sheet((4950.0, -4200.0, 440.0), yaw=90.0, width_m=18.0, height_m=11.0, label="Ashgrove_Rain_Near")
    spawn_rain_sheet((6850.0, -4200.0, 560.0), yaw=90.0, width_m=24.0, height_m=13.0, label="Ashgrove_Rain_Mid")

    # 8. TARGET ART B DETECTIVE CAMERA (frames Detective + UV Cone + Luminol + 01/02 + FULL "SAL'S DINER" + FULL White/Blue Cruiser + Officer + Witnesses + Sky!)
    cam2 = aes.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(3105.0, -4410.0, 118.0), rot_ypr(yaw=6.8, pitch=-1.8))
    cam2.camera_component.set_editor_property("field_of_view", 58.0)
    cam2.set_actor_label("Cam_02_DetectiveArtMatch")


def build_level():
    if eal.does_asset_exist(MAP_PATH):
        eal.delete_asset(MAP_PATH)
    les.new_level(MAP_PATH)
    for a in list(aes.get_all_level_actors()):
        aes.destroy_actor(a)

    world = unreal.EditorLevelLibrary.get_editor_world()
    if world:
        ws = world.get_world_settings()
        gm_cls = unreal.load_class(None, "/Script/Hyde.HydeRedhookGameMode")
        if ws and gm_cls:
            ws.set_editor_property("default_game_mode", gm_cls)

    build_atmosphere()
    build_zone1_corliss_avenue()
    build_zone2_sals_diner_alley()

    les.save_current_level()
    eal.save_asset(MAP_PATH)
    log(f"SAVED {MAP_PATH} cleanly (Art-Match Pass 3)!")


if __name__ == "__main__":
    build_level()
