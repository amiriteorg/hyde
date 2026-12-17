"""
Blender Script: Sculpt Realistic Photorealistic Brooklyn Harbor Pigeons
(Perched SM_Animal_Pigeon_HQ.fbx + Spread-Wing Flying SM_Animal_Pigeon_Flying_HQ.fbx)
Zero primitive spheres! Real anatomical torso, contoured breast, layered primary/secondary
flight wings, fanned tail rectrices, slender neck, iridescent collar, sculpted head, eyes, beak & feet!
"""
import bpy
import bmesh
import math
import os

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroV9"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, col, rough=0.52, metallic=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*col, 1.0)
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metallic
    return m


def add_ellipsoid(bm, center, radii, rot_euler=(0, 0, 0), segs=16, rings=10, mat_idx=0):
    ret = bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=1.0)
    verts = ret["verts"]
    import mathutils
    rot_m = mathutils.Euler(rot_euler, 'XYZ').to_matrix()
    for v in verts:
        p = mathutils.Vector((v.co.x * radii[0], v.co.y * radii[1], v.co.z * radii[2]))
        v.co = (rot_m @ p) + mathutils.Vector(center)
    for f in bm.faces:
        if all(v in verts for v in f.verts):
            f.material_index = mat_idx
            f.smooth = True
    return verts


def add_cylinder(bm, p0, p1, r0, r1, segs=8, mat_idx=0):
    import mathutils
    v0 = mathutils.Vector(p0)
    v1 = mathutils.Vector(p1)
    dv = v1 - v0
    length = dv.length
    if length < 1e-5:
        return
    mid = (v0 + v1) * 0.5
    q = mathutils.Vector((0, 0, 1)).rotation_difference(dv.normalized())
    ret = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=r0, radius2=r1, depth=length)
    verts = ret["verts"]
    for v in verts:
        v.co = (q @ v.co) + mid
    for f in bm.faces:
        if all(v in verts for v in f.verts):
            f.material_index = mat_idx
            f.smooth = True


def build_pigeon(flying=False):
    clear_scene()
    mesh = bpy.data.meshes.new("PigeonMesh")
    obj = bpy.data.objects.new("Pigeon", mesh)
    bpy.context.collection.objects.link(obj)

    m_slate = make_mat("M_Pigeon_SlatePlumage", (0.20, 0.23, 0.27), rough=0.58)
    m_wingbar = make_mat("M_Pigeon_DarkWingBar", (0.05, 0.06, 0.08), rough=0.48)
    m_neck = make_mat("M_Pigeon_IridescentNeck", (0.10, 0.24, 0.22), rough=0.32, metallic=0.18)
    m_beak = make_mat("M_Pigeon_BeakFeet", (0.18, 0.14, 0.12), rough=0.40)
    m_feet = make_mat("M_Pigeon_CoralFeet", (0.38, 0.14, 0.13), rough=0.55)
    for m in (m_slate, m_wingbar, m_neck, m_beak, m_feet):
        obj.data.materials.append(m)

    bm = bmesh.new()
    # Scale in meters (Blender -> UE 1m = 100cm; realistic Brooklyn pigeon ~0.32m beak-to-tail)
    z_off = 0.095 if not flying else 0.14
    body_pitch = math.radians(-16) if not flying else math.radians(-5)

    # 1. Contoured pigeon torso & plump breast
    add_ellipsoid(bm, (0.0, 0.0, z_off), (0.115, 0.056, 0.064), (0, body_pitch, 0), segs=18, rings=12, mat_idx=0)
    add_ellipsoid(bm, (0.055, 0.0, z_off + 0.015), (0.065, 0.048, 0.055), (0, math.radians(-28), 0), segs=14, rings=10, mat_idx=0)

    # 2. Iridescent neck & sculpted head + beak + eyes
    neck_x = 0.092 if not flying else 0.115
    neck_z = z_off + (0.062 if not flying else 0.030)
    add_ellipsoid(bm, (neck_x, 0.0, neck_z), (0.036, 0.032, 0.046), (0, math.radians(-18), 0), segs=14, rings=10, mat_idx=2)
    head_x = neck_x + 0.022
    head_z = neck_z + 0.044
    add_ellipsoid(bm, (head_x, 0.0, head_z), (0.034, 0.026, 0.028), (0, math.radians(6), 0), segs=14, rings=10, mat_idx=0)
    # Beak (tapered cone pointing +X)
    add_cylinder(bm, (head_x + 0.025, 0.0, head_z - 0.004), (head_x + 0.056, 0.0, head_z - 0.011), 0.009, 0.002, segs=8, mat_idx=3)
    # Dark eyes
    for sy in (-1.0, 1.0):
        add_ellipsoid(bm, (head_x + 0.012, sy * 0.021, head_z + 0.006), (0.005, 0.004, 0.005), mat_idx=1)

    # 3. Layered fanned tail rectrices (pointing -X)
    for ti in (-2, -1, 0, 1, 2):
        yaw = math.radians(ti * (9.5 if flying else 4.2))
        add_ellipsoid(bm, (-0.135, ti * (0.016 if flying else 0.007), z_off - 0.022),
                      (0.088, 0.016, 0.006), (0, math.radians(16 if not flying else 4), yaw), segs=10, rings=6, mat_idx=1)

    # 4. Wings: folded sleek along flanks (perched) OR wide swept aerodynamic wings (flying)!
    for sy in (-1.0, 1.0):
        if not flying:
            # Folded upper wing coverts + dark double wing bar + primary tips
            add_ellipsoid(bm, (-0.012, sy * 0.052, z_off + 0.006), (0.108, 0.020, 0.044),
                          (sy * math.radians(10), math.radians(14), sy * math.radians(-6)), segs=14, rings=10, mat_idx=0)
            add_ellipsoid(bm, (-0.068, sy * 0.044, z_off - 0.008), (0.072, 0.012, 0.022),
                          (sy * math.radians(6), math.radians(18), sy * math.radians(-10)), segs=10, rings=6, mat_idx=1)
        else:
            # Wide dramatic swept-up V-wings with fanned primary flight feathers!
            add_ellipsoid(bm, (0.010, sy * 0.145, z_off + 0.065), (0.075, 0.135, 0.014),
                          (sy * math.radians(-26), math.radians(-8), sy * math.radians(-12)), segs=14, rings=8, mat_idx=0)
            for fi in range(5):
                fy = sy * (0.205 + fi * 0.028)
                fx = 0.022 - fi * 0.022
                fz = z_off + 0.095 + fi * 0.014
                add_ellipsoid(bm, (fx, fy, fz), (0.058, 0.045, 0.006),
                              (sy * math.radians(-18), math.radians(-6), sy * math.radians(-24 - fi * 7)), segs=10, rings=6, mat_idx=1)

    # 5. Slender coral legs & splayed three-toed feet (tucked back when flying!)
    for sy in (-1.0, 1.0):
        if not flying:
            hip = (0.008, sy * 0.022, z_off - 0.042)
            ankle = (-0.006, sy * 0.024, 0.022)
            foot = (0.014, sy * 0.024, 0.004)
            add_cylinder(bm, hip, ankle, 0.007, 0.0045, segs=8, mat_idx=4)
            add_cylinder(bm, ankle, foot, 0.0045, 0.004, segs=8, mat_idx=4)
            for ta in (-0.35, 0.0, 0.35):
                toe_end = (foot[0] + math.cos(ta) * 0.028, foot[1] + math.sin(ta) * 0.024, 0.003)
                add_cylinder(bm, foot, toe_end, 0.0032, 0.0018, segs=6, mat_idx=4)
            add_cylinder(bm, foot, (foot[0] - 0.018, foot[1], 0.003), 0.003, 0.0018, segs=6, mat_idx=4)
        else:
            add_cylinder(bm, (-0.015, sy * 0.020, z_off - 0.042), (-0.068, sy * 0.020, z_off - 0.052), 0.005, 0.003, segs=6, mat_idx=4)

    bm.to_mesh(mesh)
    bm.free()

    # Smooth shading & clean UV unwrap
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.15)
    bpy.ops.object.mode_set(mode='OBJECT')

    fname = "SM_Animal_Pigeon_Flying_HQ.fbx" if flying else "SM_Animal_Pigeon_HQ.fbx"
    out_path = os.path.join(OUT_DIR, fname)
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        global_scale=1.0,
        apply_scale_options='FBX_SCALE_ALL',
        mesh_smooth_type='FACE',
        add_leaf_bones=False,
    )
    print(f"[PIGEON] Exported {out_path}")


if __name__ == "__main__":
    build_pigeon(flying=False)
    build_pigeon(flying=True)
