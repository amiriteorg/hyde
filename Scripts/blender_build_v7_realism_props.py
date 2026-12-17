"""
Blender 5.3 Sculptor — V7 Brooklyn Noir Street Realism & Interactive Objects Pack!
Exports 6 UV-unwrapped high-detail props to ArtSource/HeroPropsV7/:
  1. SM_NYC_Dumpster_HQ       - Heavy ribbed steel alley dumpster w/ hinged lids (body hide container!)
  2. SM_NYC_TrafficLight_HQ   - Iconic cantilevered NYC street traffic light w/ glowing Red/Amber/Green lenses
  3. SM_NYC_PayphoneBooth_HQ  - Weathered NYC aluminum/glass corner payphone kiosk w/ backlit canopy
  4. SM_NYC_NewspaperBox_HQ   - Iconic "THE REDHOOK LEDGER" street corner newspaper vending box
  5. SM_NYC_MailBox_HQ        - Classic curved-top USPS-style coastal blue street collection mailbox
  6. SM_Diner_CoffeeSet_HQ    - Diner ceramic coffee mug, bottle, chrome napkin holder & stainless chef knife
"""
import math
import os
import bpy
import bmesh
from mathutils import Matrix, Euler, Vector

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroPropsV7"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, rgba=(0.5, 0.5, 0.5), rough=0.5, metal=0.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*rgba, 1.0)
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
    return m


def apply_box_uvs(bm, uv_scale=0.55):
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


def export_bm(bm, name, mats, uv_scale=0.55):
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
    print(f"[HERO_V7] Exported {name}.fbx ({len(mesh.polygons)} polys)")


def build_dumpster():
    clear_scene()
    m_green = make_mat("M_Dumpster_GreenSteel", (0.08, 0.18, 0.11), rough=0.46, metal=0.62)
    m_lid   = make_mat("M_Dumpster_BlackLid",   (0.03, 0.035, 0.04), rough=0.38, metal=0.15)
    m_iron  = make_mat("M_Dumpster_RustIron",   (0.06, 0.06, 0.065), rough=0.42, metal=0.85)
    bm = bmesh.new()
    # Main steel bin (1.95m wide x 1.15m deep x 1.25m high)
    add_box(bm, (0, 0, 0.68), (1.95, 1.12, 1.16), mat_idx=0)
    # Top lip rim & vertical structural reinforcement ribs
    add_box(bm, (0, 0, 1.27), (2.04, 1.20, 0.08), mat_idx=0)
    for rx in (-0.80, -0.40, 0.0, 0.40, 0.80):
        add_box(bm, (rx, 0.58, 0.68), (0.07, 0.06, 1.10), mat_idx=0)
        add_box(bm, (rx, -0.58, 0.68), (0.07, 0.06, 1.10), mat_idx=0)
    # Forklift side pockets
    for sx in (-1.04, 1.04):
        add_box(bm, (sx, 0.0, 0.62), (0.14, 0.34, 0.22), mat_idx=2)
    # 4 heavy industrial caster wheels
    for cx in (-0.78, 0.78):
        for cy in (-0.42, 0.42):
            add_cyl_between(bm, (cx - 0.04, cy, 0.08), (cx + 0.04, cy, 0.08), 0.08, 0.08, segs=12, mat_idx=2)
    # Dual ribbed black hinged plastic lids (one slightly ajar for noir atmosphere!)
    add_box(bm, (-0.48, 0.0, 1.34), (0.94, 1.16, 0.07), mat_idx=1, rot_euler=(0.04, 0, 0))
    add_box(bm, ( 0.48, 0.0, 1.37), (0.94, 1.16, 0.07), mat_idx=1, rot_euler=(-0.10, 0, 0))
    export_bm(bm, "SM_NYC_Dumpster_HQ", [m_green, m_lid, m_iron])


def build_traffic_light():
    clear_scene()
    m_pole  = make_mat("M_Traffic_DarkIron", (0.05, 0.055, 0.06), rough=0.38, metal=0.84)
    m_yell  = make_mat("M_Traffic_NYCYellow",(0.62, 0.42, 0.03),  rough=0.35, metal=0.25)
    m_red   = make_mat("M_Traffic_RedLens",  (0.95, 0.06, 0.04),  rough=0.08)
    m_amb   = make_mat("M_Traffic_AmbLens",  (0.95, 0.48, 0.03),  rough=0.08)
    m_grn   = make_mat("M_Traffic_GrnLens",  (0.06, 0.85, 0.32),  rough=0.08)
    bm = bmesh.new()
    # Tapered NYC cast-iron post (Z=0..6.4m) + horizontal cantilever mast arm extending +3.4m along +X!
    add_cyl_between(bm, (0, 0, 0.0), (0, 0, 0.85), 0.22, 0.16, segs=16, mat_idx=0)
    add_cyl_between(bm, (0, 0, 0.85), (0, 0, 6.45), 0.14, 0.095, segs=16, mat_idx=0)
    add_cyl_between(bm, (0, 0, 5.75), (3.45, 0, 5.95), 0.09, 0.06, segs=12, mat_idx=0)
    add_cyl_between(bm, (0, 0, 6.32), (2.40, 0, 5.90), 0.04, 0.035, segs=8, mat_idx=0)
    # 2 Yellow NYC 3-aspect vertical signal heads + visors
    for sx in (1.75, 3.20):
        add_box(bm, (sx, 0.0, 5.38), (0.34, 0.34, 1.02), mat_idx=1)
        for li, (lz, midx) in enumerate([(5.68, 2), (5.38, 3), (5.08, 4)]):
            for side_y in (-0.175, 0.175):
                add_cyl_between(bm, (sx, side_y, lz), (sx, side_y + (0.04 if side_y > 0 else -0.04), lz), 0.11, 0.11, segs=14, mat_idx=midx)
                # Hood visor
                add_box(bm, (sx, side_y + (0.08 if side_y > 0 else -0.08), lz + 0.09), (0.24, 0.16, 0.03), mat_idx=1)
    # Pedestrian WALK / DON'T WALK signal box at Z=3.1m
    add_box(bm, (0.28, 0.0, 3.15), (0.36, 0.32, 0.42), mat_idx=0)
    add_box(bm, (0.47, 0.0, 3.15), (0.03, 0.24, 0.32), mat_idx=2)
    export_bm(bm, "SM_NYC_TrafficLight_HQ", [m_pole, m_yell, m_red, m_amb, m_grn])


def build_payphone():
    clear_scene()
    m_alum  = make_mat("M_Payphone_Steel",   (0.14, 0.16, 0.18), rough=0.34, metal=0.82)
    m_glass = make_mat("M_Payphone_Glass",   (0.06, 0.09, 0.11), rough=0.06, metal=0.15)
    m_glow  = make_mat("M_Payphone_Canopy",  (0.65, 0.82, 0.96), rough=0.18)
    bm = bmesh.new()
    # Base plinth + vertical brushed-steel kiosk frame (0.95m x 0.95m x 2.38m)
    add_box(bm, (0, 0, 0.06), (0.98, 0.98, 0.12), mat_idx=0)
    for sx in (-0.44, 0.44):
        for sy in (-0.44, 0.44):
            add_box(bm, (sx, sy, 1.18), (0.08, 0.08, 2.24), mat_idx=0)
    # Side & back dark glass panels
    add_box(bm, (0, -0.44, 1.18), (0.82, 0.03, 1.92), mat_idx=1)
    add_box(bm, (-0.44, 0, 1.18), (0.03, 0.82, 1.92), mat_idx=1)
    add_box(bm, ( 0.44, 0, 1.18), (0.03, 0.82, 1.92), mat_idx=1)
    # Illuminated top canopy + payphone unit & shelf inside
    add_box(bm, (0, 0, 2.26), (1.02, 1.02, 0.24), mat_idx=2)
    add_box(bm, (0, 0, 2.40), (1.06, 1.06, 0.06), mat_idx=0)
    add_box(bm, (0, -0.32, 1.44), (0.34, 0.20, 0.54), mat_idx=0)
    add_box(bm, (0, -0.26, 1.04), (0.68, 0.34, 0.05), mat_idx=0)
    export_bm(bm, "SM_NYC_PayphoneBooth_HQ", [m_alum, m_glass, m_glow])


def build_newspaper_box():
    clear_scene()
    m_red   = make_mat("M_NewsBox_Crimson", (0.38, 0.045, 0.04), rough=0.36, metal=0.45)
    m_paper = make_mat("M_NewsBox_Paper",   (0.76, 0.72, 0.64),  rough=0.82)
    m_iron  = make_mat("M_NewsBox_Iron",    (0.05, 0.055, 0.06), rough=0.38, metal=0.82)
    bm = bmesh.new()
    # Pedestal & coin-op newspaper box ("The Redhook Ledger")
    add_box(bm, (0, 0, 0.22), (0.48, 0.42, 0.44), mat_idx=2)
    add_box(bm, (0, 0, 0.74), (0.56, 0.48, 0.64), mat_idx=0)
    add_box(bm, (0, 0, 1.14), (0.56, 0.48, 0.20), mat_idx=2)  # Coin box top
    # Front display window showing stack of Redhook Ledger newspapers
    add_box(bm, (0, 0.245, 0.74), (0.42, 0.02, 0.46), mat_idx=1)
    add_box(bm, (0, 0.26,  0.98), (0.46, 0.04, 0.06), mat_idx=2)  # Pull handle
    export_bm(bm, "SM_NYC_NewspaperBox_HQ", [m_red, m_paper, m_iron])


def build_mailbox():
    clear_scene()
    m_blue = make_mat("M_Mailbox_NavyBlue", (0.04, 0.11, 0.26), rough=0.38, metal=0.55)
    m_iron = make_mat("M_Mailbox_Trim",     (0.05, 0.055, 0.06), rough=0.42, metal=0.80)
    bm = bmesh.new()
    # 4 legs + curved-arch NYC street mailbox
    for sx in (-0.22, 0.22):
        for sy in (-0.22, 0.22):
            add_box(bm, (sx, sy, 0.14), (0.06, 0.06, 0.28), mat_idx=1)
    add_box(bm, (0, 0, 0.68), (0.54, 0.54, 0.84), mat_idx=0)
    add_cyl_between(bm, (-0.27, 0, 1.10), (0.27, 0, 1.10), 0.27, 0.27, segs=18, mat_idx=0)
    add_box(bm, (0, 0.28, 1.02), (0.44, 0.12, 0.18), mat_idx=0, rot_euler=(0.25, 0, 0))  # Mail chute hood
    export_bm(bm, "SM_NYC_MailBox_HQ", [m_blue, m_iron])


def build_diner_coffee_set():
    clear_scene()
    m_mug   = make_mat("M_Diner_Ceramic",  (0.78, 0.76, 0.72), rough=0.18)
    m_ketch = make_mat("M_Diner_Ketchup",  (0.45, 0.03, 0.02), rough=0.12)
    m_steel = make_mat("M_Diner_Steel",    (0.65, 0.68, 0.72), rough=0.18, metal=0.92)
    bm = bmesh.new()
    # Ceramic coffee mug + red ketchup bottle + stainless steel napkin dispenser + chef knife on counter
    add_cyl_between(bm, (-0.12, 0.0, 0.0), (-0.12, 0.0, 0.10), 0.044, 0.042, segs=14, mat_idx=0)
    add_cyl_between(bm, (0.04, -0.06, 0.0), (0.04, -0.06, 0.18), 0.032, 0.026, segs=12, mat_idx=1)
    add_cyl_between(bm, (0.04, -0.06, 0.18), (0.04, -0.06, 0.23), 0.015, 0.012, segs=10, mat_idx=1)
    add_box(bm, (0.16, 0.04, 0.07), (0.11, 0.08, 0.14), mat_idx=2)
    # Chef knife lying beside counter
    add_box(bm, (-0.02, 0.14, 0.012), (0.12, 0.022, 0.016), mat_idx=1)  # Handle
    add_box(bm, ( 0.13, 0.14, 0.010), (0.20, 0.038, 0.005), mat_idx=2)  # Steel blade
    export_bm(bm, "SM_Diner_CoffeeSet_HQ", [m_mug, m_ketch, m_steel])


if __name__ == "__main__":
    build_dumpster()
    build_traffic_light()
    build_payphone()
    build_newspaper_box()
    build_mailbox()
    build_diner_coffee_set()
    print("=== BLENDER V7 REALISM PROPS COMPLETE ===")
