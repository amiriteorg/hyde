"""
Blender 5.3 Sculptor — V8 Weapons, Detective Forensic Kit & Grabbable Physics Objects!
Exports 10 clean UV-unwrapped FBX meshes to ArtSource/HeroWeaponsV8/:
  1. SM_Weapon_ChefKnife_HQ  - Riveted oak handle + honed stainless arterial chef blade
  2. SM_Weapon_LeadPipe_HQ   - Threaded galvanized iron pipe w/ black tape grip
  3. SM_Weapon_Garrote_HQ    - Knurled steel garrote spools + taut wire
  4. SM_Weapon_PoisonVial_HQ - Corliss lab emerald/amber glass sedative vial
  5. SM_Tool_DNAKit_HQ       - Detective forensic aluminum DNA/fiber swab kit
  6. SM_Obj_Brick_HQ         - Grabbable chipped red-clay Brooklyn brick (throwable)
  7. SM_Obj_GlassBottle_HQ   - Grabbable dark amber glass bottle (throwable/distract)
  8. SM_Obj_TrafficCone_HQ   - Physics striped NYC reflective traffic cone
  9. SM_Obj_BurnerPhone_HQ   - Plantable / grabbable prepaid decoy burner phone
 10. SM_Obj_WoodenCrate_HQ   - Slatted physics alley delivery crate
"""
import os
import bpy
import bmesh
from mathutils import Matrix, Euler, Vector

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroWeaponsV8"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, rgba=(0.5, 0.5, 0.5), rough=0.4, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*rgba, 1.0)
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
    return m


def apply_box_uvs(bm, uv_scale=2.2):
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


def add_box(bm, center, size, mat_idx=0, rot_euler=(0, 0, 0)):
    ret = bmesh.ops.create_cube(bm, size=1.0)
    verts = ret["verts"]
    mat = Matrix.Translation(center) @ Euler(rot_euler, "XYZ").to_matrix().to_4x4() @ Matrix.Diagonal((*size, 1.0))
    bmesh.ops.transform(bm, matrix=mat, verts=verts)
    for f in set(f for v in verts for f in v.link_faces):
        f.material_index = mat_idx
        f.smooth = False
    return verts


def add_cyl_between(bm, p0, p1, r0, r1, segs=16, mat_idx=0, smooth=True):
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
        f.smooth = smooth


def export_bm(bm, name, mats, uv_scale=2.2):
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
    print(f"[WEAPON_V8] Exported {name}.fbx ({len(mesh.polygons)} polys)")


def build_chef_knife():
    clear_scene()
    m_steel = make_mat("M_Knife_Steel", (0.76, 0.79, 0.82), rough=0.14, metal=0.96)
    m_wood  = make_mat("M_Knife_Handle", (0.10, 0.055, 0.035), rough=0.45, metal=0.05)
    bm = bmesh.new()
    # Centered on grip (X=0) with blade extending +X (26cm blade!)
    add_box(bm, (-0.06, 0, 0), (0.13, 0.024, 0.032), mat_idx=1)
    add_box(bm, ( 0.01, 0, 0), (0.016, 0.028, 0.038), mat_idx=0)  # Bolster
    add_box(bm, ( 0.12, 0, 0.004), (0.21, 0.005, 0.048), mat_idx=0)  # Spine/Blade
    add_box(bm, ( 0.245, 0, 0.012), (0.065, 0.004, 0.026), mat_idx=0, rot_euler=(0, -0.25, 0))  # Tip
    for rx in (-0.09, -0.05, -0.015):
        add_cyl_between(bm, (rx, -0.014, 0), (rx, 0.014, 0), 0.004, 0.004, segs=8, mat_idx=0)
    export_bm(bm, "SM_Weapon_ChefKnife_HQ", [m_steel, m_wood])


def build_lead_pipe():
    clear_scene()
    m_iron = make_mat("M_Pipe_Iron", (0.22, 0.24, 0.26), rough=0.38, metal=0.88)
    m_tape = make_mat("M_Pipe_Tape", (0.04, 0.04, 0.045), rough=0.68, metal=0.02)
    bm = bmesh.new()
    add_cyl_between(bm, (-0.12, 0, 0), (0.46, 0, 0), 0.020, 0.020, segs=16, mat_idx=0)
    add_cyl_between(bm, (-0.10, 0, 0), (0.08, 0, 0), 0.023, 0.023, segs=16, mat_idx=1)  # Grip tape
    add_cyl_between(bm, (0.42, 0, 0), (0.48, 0, 0), 0.029, 0.029, segs=16, mat_idx=0)   # Elbow coupling nut
    export_bm(bm, "SM_Weapon_LeadPipe_HQ", [m_iron, m_tape])


def build_garrote():
    clear_scene()
    m_steel = make_mat("M_Garrote_Steel", (0.28, 0.30, 0.33), rough=0.30, metal=0.92)
    m_wire  = make_mat("M_Garrote_Wire",  (0.68, 0.72, 0.76), rough=0.16, metal=0.98)
    bm = bmesh.new()
    add_cyl_between(bm, (0, -0.14, -0.05), (0, -0.14, 0.05), 0.013, 0.013, segs=12, mat_idx=0)
    add_cyl_between(bm, (0,  0.14, -0.05), (0,  0.14, 0.05), 0.013, 0.013, segs=12, mat_idx=0)
    add_cyl_between(bm, (0, -0.14, 0.0), (0, 0.14, 0.0), 0.0025, 0.0025, segs=8, mat_idx=1)
    export_bm(bm, "SM_Weapon_Garrote_HQ", [m_steel, m_wire])


def build_poison_vial():
    clear_scene()
    m_glass = make_mat("M_Poison_EmeraldGlass", (0.04, 0.42, 0.18), rough=0.06, metal=0.08)
    m_cap   = make_mat("M_Poison_Cap",          (0.06, 0.06, 0.07), rough=0.52, metal=0.20)
    bm = bmesh.new()
    add_cyl_between(bm, (0, 0, -0.04), (0, 0, 0.045), 0.018, 0.018, segs=16, mat_idx=0)
    add_cyl_between(bm, (0, 0, 0.045), (0, 0, 0.065), 0.018, 0.010, segs=16, mat_idx=0)
    add_cyl_between(bm, (0, 0, 0.065), (0, 0, 0.082), 0.012, 0.012, segs=14, mat_idx=1)
    export_bm(bm, "SM_Weapon_PoisonVial_HQ", [m_glass, m_cap])


def build_dna_kit():
    clear_scene()
    m_case = make_mat("M_DNAKit_Alum",   (0.24, 0.28, 0.32), rough=0.32, metal=0.82)
    m_blue = make_mat("M_DNAKit_Accent", (0.08, 0.38, 0.78), rough=0.22, metal=0.15)
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.0), (0.28, 0.20, 0.08), mat_idx=0)
    add_box(bm, (0, 0.115, 0.0), (0.11, 0.025, 0.025), mat_idx=1)  # Handle
    add_box(bm, (0, 0, 0.043), (0.24, 0.04, 0.008), mat_idx=1)     # Forensic stripe
    export_bm(bm, "SM_Tool_DNAKit_HQ", [m_case, m_blue])


def build_brick():
    clear_scene()
    m_brk = make_mat("M_Obj_BrickRed", (0.32, 0.11, 0.07), rough=0.72, metal=0.0)
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.035), (0.21, 0.10, 0.068), mat_idx=0)
    export_bm(bm, "SM_Obj_Brick_HQ", [m_brk])


def build_bottle():
    clear_scene()
    m_bot = make_mat("M_Obj_AmberGlass", (0.18, 0.08, 0.02), rough=0.06, metal=0.08)
    m_lbl = make_mat("M_Obj_PaperLbl",   (0.76, 0.70, 0.56), rough=0.75, metal=0.0)
    bm = bmesh.new()
    add_cyl_between(bm, (0, 0, 0.0),   (0, 0, 0.16), 0.038, 0.038, segs=16, mat_idx=0)
    add_cyl_between(bm, (0, 0, 0.05),  (0, 0, 0.12), 0.039, 0.039, segs=16, mat_idx=1)
    add_cyl_between(bm, (0, 0, 0.16),  (0, 0, 0.21), 0.038, 0.015, segs=16, mat_idx=0)
    add_cyl_between(bm, (0, 0, 0.21),  (0, 0, 0.27), 0.015, 0.013, segs=14, mat_idx=0)
    export_bm(bm, "SM_Obj_GlassBottle_HQ", [m_bot, m_lbl])


def build_traffic_cone():
    clear_scene()
    m_org = make_mat("M_Cone_Orange", (0.86, 0.24, 0.03), rough=0.36, metal=0.05)
    m_wht = make_mat("M_Cone_Stripe", (0.92, 0.94, 0.96), rough=0.14, metal=0.25)
    m_blk = make_mat("M_Cone_Rubber", (0.04, 0.04, 0.045), rough=0.62, metal=0.05)
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.022), (0.36, 0.36, 0.044), mat_idx=2)
    add_cyl_between(bm, (0, 0, 0.044), (0, 0, 0.44), 0.14, 0.068, segs=18, mat_idx=0)
    add_cyl_between(bm, (0, 0, 0.44),  (0, 0, 0.56), 0.068, 0.046, segs=18, mat_idx=1)
    add_cyl_between(bm, (0, 0, 0.56),  (0, 0, 0.72), 0.046, 0.022, segs=18, mat_idx=0)
    export_bm(bm, "SM_Obj_TrafficCone_HQ", [m_org, m_wht, m_blk])


def build_burner_phone():
    clear_scene()
    m_blk = make_mat("M_Phone_Body",   (0.05, 0.055, 0.06), rough=0.35, metal=0.25)
    m_scr = make_mat("M_Phone_Screen", (0.14, 0.28, 0.42),  rough=0.08, metal=0.10)
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.01), (0.065, 0.125, 0.016), mat_idx=0)
    add_box(bm, (0, 0.018, 0.019), (0.054, 0.058, 0.002), mat_idx=1)
    export_bm(bm, "SM_Obj_BurnerPhone_HQ", [m_blk, m_scr])


def build_wooden_crate():
    clear_scene()
    m_wood = make_mat("M_Crate_Wood", (0.24, 0.16, 0.09), rough=0.72, metal=0.0)
    m_band = make_mat("M_Crate_Iron", (0.08, 0.085, 0.09), rough=0.45, metal=0.82)
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.30), (0.64, 0.48, 0.56), mat_idx=0)
    for sx in (-0.31, 0.31):
        add_box(bm, (sx, 0, 0.30), (0.04, 0.50, 0.60), mat_idx=0)
    for sz in (0.08, 0.52):
        add_box(bm, (0, 0, sz), (0.66, 0.50, 0.03), mat_idx=1)
    export_bm(bm, "SM_Obj_WoodenCrate_HQ", [m_wood, m_band], uv_scale=1.2)


if __name__ == "__main__":
    build_chef_knife()
    build_lead_pipe()
    build_garrote()
    build_poison_vial()
    build_dna_kit()
    build_brick()
    build_bottle()
    build_traffic_cone()
    build_burner_phone()
    build_wooden_crate()
    print("=== BLENDER V8 WEAPONS & PHYSICS OBJECTS COMPLETE ===")
