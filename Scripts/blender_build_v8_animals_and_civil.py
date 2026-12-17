"""
Blender 5.3 Sculptor — V8 Urban Wildlife (Rat, Cat, Dog, Coyote) + NYC Civil Engineering Props!
Exports clean UV-unwrapped FBX assets to ArtSource/HeroAnimalsV8/:
  - SM_Animal_Rat_HQ         (Brooklyn alley rat scurrying near grates & dumpsters)
  - SM_Animal_Cat_HQ         (Stray alley cat prowling brownstone stoops & Sal's Diner)
  - SM_Animal_Dog_HQ         (Brooklyn stray/guard dog - barks at bloody coat or threats!)
  - SM_Animal_Coyote_HQ      (Coastal harbor coyote near Corliss campus fence)
  - SM_NYC_RoadBarrier_HQ    (Striped NYC DOT utility work barricade w/ amber flasher!)
"""
import os
import bpy
import bmesh
from mathutils import Matrix, Euler, Vector

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroAnimalsV8"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, rgba=(0.3, 0.3, 0.3), rough=0.65, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*rgba, 1.0)
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
    return m


def apply_box_uvs(bm, uv_scale=2.0):
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        n = f.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for loop in f.loops:
            co = loop.vert.co
            if az >= ax and az >= ay:
                u, v = co.x * uv_scale, co.y * uv_scale
            elif ax >= ay:
                u, v = co.y * uv_scale, co.z * uv_scale
            else:
                u, v = co.x * uv_scale, co.z * uv_scale
            loop[uv_layer].uv = (u, v)


def add_ellipsoid(bm, center, radii, segs=12, rings=8, mat_idx=0, rot_euler=(0, 0, 0)):
    ret = bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=rings, radius=1.0)
    verts = ret["verts"]
    mat = Matrix.Translation(center) @ Euler(rot_euler, "XYZ").to_matrix().to_4x4() @ Matrix.Diagonal((*radii, 1.0))
    bmesh.ops.transform(bm, matrix=mat, verts=verts)
    for f in set(f for v in verts for f in v.link_faces):
        f.material_index = mat_idx
        f.smooth = True


def add_cyl(bm, p0, p1, r0, r1, segs=10, mat_idx=0):
    v0, v1 = Vector(p0), Vector(p1)
    d = v1 - v0
    length = d.length
    if length < 1e-5:
        return
    z_axis = d.normalized()
    up = Vector((0, 0, 1)) if abs(z_axis.z) < 0.95 else Vector((1, 0, 0))
    x_axis = up.cross(z_axis).normalized()
    y_axis = z_axis.cross(x_axis).normalized()
    rot_m = Matrix((x_axis, y_axis, z_axis)).transposed().to_4x4()
    ret = bmesh.ops.create_cone(
        bm, cap_ends=True, cap_tris=False, segments=segs,
        radius1=r0, radius2=r1, depth=length,
        matrix=Matrix.Translation((v0 + v1) * 0.5) @ rot_m,
    )
    for f in set(f for v in ret["verts"] for f in v.link_faces):
        f.material_index = mat_idx
        f.smooth = True


def add_box(bm, center, size, mat_idx=0, rot_euler=(0, 0, 0)):
    ret = bmesh.ops.create_cube(bm, size=1.0)
    verts = ret["verts"]
    mat = Matrix.Translation(center) @ Euler(rot_euler, "XYZ").to_matrix().to_4x4() @ Matrix.Diagonal((*size, 1.0))
    bmesh.ops.transform(bm, matrix=mat, verts=verts)
    for f in set(f for v in verts for f in v.link_faces):
        f.material_index = mat_idx
        f.smooth = False


def export_bm(bm, name, mats, uv_scale=2.0):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    apply_box_uvs(bm, uv_scale=uv_scale)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for m in mats:
        mesh.materials.append(m)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    fbx_path = os.path.join(OUT_DIR, f"{name}.fbx")
    bpy.ops.export_scene.fbx(
        filepath=fbx_path, use_selection=True, global_scale=1.0,
        apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE",
        axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE",
    )
    print(f"[ANIMAL_V8] Exported {name}.fbx ({len(mesh.polygons)} polys)")


def build_rat():
    clear_scene()
    m_fur  = make_mat("M_Rat_Fur",  (0.11, 0.095, 0.085), rough=0.78)
    m_tail = make_mat("M_Rat_Tail", (0.28, 0.19, 0.18),   rough=0.65)
    bm = bmesh.new()
    # Facing +X, realistic 26cm Brooklyn street rat
    add_ellipsoid(bm, (0.0, 0.0, 0.055), (0.11, 0.052, 0.048), mat_idx=0)
    add_ellipsoid(bm, (0.11, 0.0, 0.060), (0.052, 0.032, 0.028), mat_idx=0, rot_euler=(0, 0.18, 0))
    for sy in (-0.024, 0.024):
        add_ellipsoid(bm, (0.088, sy, 0.088), (0.012, 0.014, 0.016), mat_idx=1)  # Ears
    for lx in (-0.06, 0.06):
        for ly in (-0.038, 0.038):
            add_cyl(bm, (lx, ly, 0.038), (lx + 0.01, ly, 0.0), 0.012, 0.008, segs=8, mat_idx=1)
    add_cyl(bm, (-0.10, 0.0, 0.042), (-0.28, 0.02, 0.018), 0.011, 0.003, segs=8, mat_idx=1)  # Long tail
    export_bm(bm, "SM_Animal_Rat_HQ", [m_fur, m_tail])


def build_quadruped(name, fur_col, acc_col, body_len, body_h, leg_h, tail_up=True):
    clear_scene()
    m_fur = make_mat(f"M_{name}_Fur", fur_col, rough=0.76)
    m_acc = make_mat(f"M_{name}_Acc", acc_col, rough=0.58)
    bm = bmesh.new()
    # Torso, chest, neck, head, snout, pointed ears, 4 articulated legs, expressive tail
    add_ellipsoid(bm, (0.0, 0.0, leg_h + body_h * 0.45), (body_len * 0.52, body_h * 0.42, body_h * 0.44), mat_idx=0)
    add_ellipsoid(bm, (body_len * 0.36, 0.0, leg_h + body_h * 0.52), (body_len * 0.24, body_h * 0.40, body_h * 0.42), mat_idx=0)
    add_cyl(bm, (body_len * 0.45, 0.0, leg_h + body_h * 0.56), (body_len * 0.62, 0.0, leg_h + body_h * 0.96), body_h * 0.28, body_h * 0.22, mat_idx=0)
    head_z = leg_h + body_h * 1.04
    add_ellipsoid(bm, (body_len * 0.68, 0.0, head_z), (body_h * 0.44, body_h * 0.32, body_h * 0.32), mat_idx=0)
    add_ellipsoid(bm, (body_len * 0.84, 0.0, head_z - body_h * 0.07), (body_h * 0.30, body_h * 0.18, body_h * 0.16), mat_idx=1)  # Snout
    for sy in (-body_h * 0.20, body_h * 0.20):
        add_cyl(bm, (body_len * 0.64, sy, head_z + body_h * 0.20), (body_len * 0.66, sy * 1.15, head_z + body_h * 0.54), body_h * 0.11, 0.008, segs=8, mat_idx=1)
    # 4 legs (front stride slightly forward, rear braced)
    for lx, dx in [(-body_len * 0.36, -0.04), (body_len * 0.36, 0.04)]:
        for ly in (-body_h * 0.28, body_h * 0.28):
            add_cyl(bm, (lx, ly, leg_h + body_h * 0.24), (lx + dx, ly, leg_h * 0.48), body_h * 0.14, body_h * 0.10, mat_idx=0)
            add_cyl(bm, (lx + dx, ly, leg_h * 0.48), (lx + dx * 0.5, ly, 0.0), body_h * 0.10, body_h * 0.08, mat_idx=1)
    # Tail
    t_end_z = (leg_h + body_h * 1.25) if tail_up else (leg_h * 0.42)
    add_cyl(bm, (-body_len * 0.48, 0.0, leg_h + body_h * 0.52), (-body_len * 0.86, 0.0, t_end_z), body_h * 0.12, body_h * 0.05, mat_idx=1)
    export_bm(bm, name, [m_fur, m_acc])


def build_road_barrier():
    clear_scene()
    m_org = make_mat("M_Barrier_Stripe", (0.86, 0.32, 0.04), rough=0.38, metal=0.10)
    m_gal = make_mat("M_Barrier_Steel",  (0.24, 0.26, 0.28), rough=0.36, metal=0.85)
    m_amb = make_mat("M_Barrier_Beacon", (0.98, 0.58, 0.06), rough=0.12, metal=0.05)
    bm = bmesh.new()
    # Classic NYC DOT A-Frame steel-legged street work barricade (1.8m wide x 1.05m tall)
    for sx in (-0.82, 0.82):
        add_box(bm, (sx, -0.22, 0.52), (0.05, 0.05, 1.08), mat_idx=1, rot_euler=(0.24, 0, 0))
        add_box(bm, (sx,  0.22, 0.52), (0.05, 0.05, 1.08), mat_idx=1, rot_euler=(-0.24, 0, 0))
        add_box(bm, (sx,  0.0,  0.04), (0.06, 0.62, 0.06), mat_idx=1)
    add_box(bm, (0.0, 0.0, 0.86), (1.82, 0.06, 0.24), mat_idx=0)
    add_box(bm, (0.0, 0.0, 0.48), (1.82, 0.06, 0.16), mat_idx=0)
    # Flashing amber DOT barricade lantern on top right
    add_box(bm, (0.64, 0.0, 1.05), (0.14, 0.10, 0.14), mat_idx=1)
    add_cyl(bm, (0.64, -0.05, 1.18), (0.64, 0.05, 1.18), 0.085, 0.085, segs=14, mat_idx=2)
    export_bm(bm, "SM_NYC_RoadBarrier_HQ", [m_org, m_gal, m_amb], uv_scale=1.0)


if __name__ == "__main__":
    build_rat()
    build_quadruped("SM_Animal_Cat_HQ",    (0.10, 0.10, 0.11), (0.28, 0.25, 0.22), 0.46, 0.16, 0.22, tail_up=True)
    build_quadruped("SM_Animal_Dog_HQ",    (0.18, 0.13, 0.09), (0.08, 0.06, 0.05), 0.86, 0.30, 0.42, tail_up=True)
    build_quadruped("SM_Animal_Coyote_HQ", (0.28, 0.24, 0.19), (0.14, 0.12, 0.10), 0.92, 0.28, 0.48, tail_up=False)
    build_road_barrier()
    print("=== BLENDER V8 URBAN ANIMALS & CIVIL ENGINEERING COMPLETE ===")
