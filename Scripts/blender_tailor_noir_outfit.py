"""
Blender 5.3.1 Headless MetaHuman Noir Tailor — Hyde: Redhook
------------------------------------------------------------
Imports UE 5.9 MetaHuman SKM_Body.fbx (metahuman_base_skel, 30,455 verts, 285 bone groups),
tailors it into a realistic GTA V / Hitman 47 coastal-noir Overcoat + Upturned Collar + Shirt/Tie +
Pressed Wool Trousers + Leather Shoes preserving ALL 285 MetaHuman bone weights, and exports
ArtSource/Characters/SKM_Hyde_NoirOutfit.fbx ready for UE 5.9 metahuman_base_skel LeaderPose!
"""
import math
import bpy
import bmesh
from mathutils import Vector

SRC_FBX = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/Characters/MH_Body.fbx"
DST_FBX = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/Characters/SKM_Hyde_NoirOutfit.fbx"

bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=SRC_FBX)

armature = next((o for o in bpy.data.objects if o.type == "ARMATURE"), None)
body_obj = next((o for o in bpy.data.objects if o.type == "MESH"), None)
assert armature and body_obj, "Missing armature or mesh in MH_Body.fbx"

# Keep original body reference temporarily for clean weight transfer onto collar/skirt accents
ref_obj = body_obj.copy()
ref_obj.data = body_obj.data.copy()
ref_obj.name = "RefBody_Temp"
bpy.context.collection.objects.link(ref_obj)

outfit = body_obj
outfit.name = "SKM_Hyde_NoirOutfit"
mesh = outfit.data

# Create 5 named PBR material slots
mat_names = ["M_Outfit_Coat", "M_Outfit_Trousers", "M_Outfit_Shirt", "M_Outfit_Tie", "M_Outfit_Shoes"]
mat_colors = [
    (0.035, 0.038, 0.045, 1.0),  # Coat: Obsidian charcoal wool
    (0.025, 0.028, 0.034, 1.0),  # Trousers: Dark charcoal slacks
    (0.76,  0.74,  0.70,  1.0),  # Shirt: Crisp muted bone-white collar
    (0.32,  0.03,  0.035, 1.0),  # Tie: Deep arterial burgundy
    (0.02,  0.018, 0.018, 1.0),  # Shoes: Dark polished leather
]
mesh.materials.clear()
for name, col in zip(mat_names, mat_colors):
    m = bpy.data.materials.new(name=name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = col
        bsdf.inputs["Roughness"].default_value = 0.25 if "Shoes" in name else 0.78
    mesh.materials.append(m)

# Identify hand/finger/head vertex group indices so bare MetaHuman hands & neck stay cleanly exposed!
hand_kw = ("hand_", "thumb_", "index_", "middle_", "ring_", "pinky_", "metacarpal_")
hand_gids = {g.index for g in outfit.vertex_groups if any(k in g.name.lower() for k in hand_kw)}
foot_gids = {g.index for g in outfit.vertex_groups if any(k in g.name.lower() for k in ("foot_", "ball_", "toe_"))}
leg_gids  = {g.index for g in outfit.vertex_groups if any(k in g.name.lower() for k in ("thigh_", "calf_"))}

# Collect per-vertex group dominance BEFORE bmesh edits
v_is_hand = []
v_is_foot = []
v_is_leg  = []
for v in mesh.vertices:
    hw = sum(g.weight for g in v.groups if g.group in hand_gids)
    fw = sum(g.weight for g in v.groups if g.group in foot_gids)
    lw = sum(g.weight for g in v.groups if g.group in leg_gids)
    v_is_hand.append(hw > 0.35)
    v_is_foot.append(fw > 0.30)
    v_is_leg.append(lw > 0.40)

bm = bmesh.new()
bm.from_mesh(mesh)
bm.verts.ensure_lookup_table()
bm.normal_update()

# 1. Remove hand/finger vertices + upper neck above collar line (Z > 128.5 near centerline)
to_delete = []
for v in bm.verts:
    idx = v.index
    if v_is_hand[idx]:
        to_delete.append(v)
    elif v.co.z > 128.2 and abs(v.co.x) < 8.8:
        to_delete.append(v)

bmesh.ops.delete(bm, geom=to_delete, context="VERTS")
bm.verts.ensure_lookup_table()
bm.normal_update()

# 2. Sculpt tailored overcoat volume, trousers drape, and leather dress shoes!
for v in bm.verts:
    x, y, z = v.co.x, v.co.y, v.co.z
    n = v.normal.copy()
    if n.length < 1e-4:
        n = Vector((0, -1, 0))
    else:
        n.normalize()

    if z < 9.5:
        # Leather dress shoes: smooth rounded Oxford silhouette, flat sole on Z=0
        v.co += n * 1.15
        if v.co.z < 0.35:
            v.co.z = 0.0
        # Slight dress-shoe toe elongation toward -Y front
        if y < -12.0 and z < 5.5:
            v.co.y -= 1.2
    elif z < 76.0:
        # Pressed suit trousers: fill anatomical calf/knee hollows & broaden pant legs smoothly
        v.co += n * 1.85
        # Softly straighten outer leg profile like tailored slacks
        if 12.0 < z < 46.0:
            v.co += n * 0.65
    else:
        # Tailored Overcoat / Trenchcoat torso, shoulders, and sleeves!
        coat_push = 2.35
        # Extra crisp shoulder-pad structure at Z=118..128
        if 116.0 < z < 128.0 and 10.0 < abs(x) < 24.0:
            coat_push += 0.95
        # Subtle overcoat flare from waist (Z=95) down to hip hem (Z=76) so it hangs like real wool!
        if 76.0 <= z <= 98.0 and abs(x) < 22.0:
            t = (98.0 - z) / 22.0
            coat_push += 1.85 * t
            # Pull inner-chest crease out so coat bridges smoothly across torso
            if y < -4.0 and abs(x) < 11.0:
                v.co.y -= 0.7 * t
        v.co += n * coat_push

# Soft Laplacian smooth on trousers & coat waist to erase skin anatomy / abs / muscles so it reads 100% as heavy wool cloth!
cloth_verts = [v for v in bm.verts if 10.0 < v.co.z < 125.0 and abs(v.co.x) < 26.0]
for _ in range(4):
    bmesh.ops.smooth_vert(bm, verts=cloth_verts, factor=0.45, use_axis_x=True, use_axis_y=True, use_axis_z=False)

# 3. Assign crisp PBR material slots per polygon face!
bm.faces.ensure_lookup_table()
for f in bm.faces:
    c = f.calc_center_median()
    x, y, z = c.x, c.y, c.z
    if z < 9.6:
        f.material_index = 4  # M_Outfit_Shoes
    elif z < 75.5:
        f.material_index = 1  # M_Outfit_Trousers
    else:
        # Crisp V-opening on upper front chest (-Y) showing Dress Shirt + Arterial Tie!
        if y < -7.5 and 108.0 < z < 128.5:
            v_half_width = 1.6 + max(0.0, (z - 108.0) / 20.5) * 4.4
            if abs(x) < 1.35 and z < 125.5:
                f.material_index = 3  # M_Outfit_Tie
            elif abs(x) < v_half_width:
                f.material_index = 2  # M_Outfit_Shirt
            else:
                f.material_index = 0  # M_Outfit_Coat
        else:
            f.material_index = 0      # M_Outfit_Coat

bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
bm.to_mesh(mesh)
bm.free()

# 4. Build a sculpted Upturned Noir Coat Collar + Overcoat Mid-Thigh Tail Skirt as separate clean geometry,
#    transfer exact MetaHuman bone weights from RefBody_Temp, and join into SKM_Hyde_NoirOutfit!
def make_tailored_accent(name, build_fn, mat_idx):
    acc_mesh = bpy.data.meshes.new(name)
    acc_obj = bpy.data.objects.new(name, acc_mesh)
    bpy.context.collection.objects.link(acc_obj)
    acc_obj.parent = armature
    acc_obj.matrix_world = outfit.matrix_world.copy()
    for m in mesh.materials:
        acc_mesh.materials.append(m)

    bm2 = bmesh.new()
    build_fn(bm2)
    bmesh.ops.recalc_face_normals(bm2, faces=bm2.faces)
    for f in bm2.faces:
        f.material_index = mat_idx
    bm2.to_mesh(acc_mesh)
    bm2.free()

    # Transfer bone weights smoothly from real MetaHuman body!
    bpy.context.view_layer.objects.active = acc_obj
    mod = acc_obj.modifiers.new(name="WeightTransfer", type="DATA_TRANSFER")
    mod.object = ref_obj
    mod.use_vert_data = True
    mod.data_types_verts = {"VGROUP_WEIGHTS"}
    mod.vert_mapping = "POLYINTERP_NEAREST"
    bpy.ops.object.datalayout_transfer(modifier=mod.name)
    bpy.ops.object.modifier_apply(modifier=mod.name)
    return acc_obj

def build_upturned_collar(bm2):
    # High structured trenchcoat collar wrapping neck from Z=125.5 to Z=134.0 (open at front throat!)
    segs = 28
    rings = [
        (125.0, 9.8, 8.8),
        (129.0, 9.6, 9.2),
        (133.5, 10.6, 10.2),
        (133.2, 9.5, 9.1),
        (126.0, 8.6, 7.8),
    ]
    verts_grid = []
    for rz, rx, ry in rings:
        row = []
        for s in range(segs + 1):
            # Wrap from front-right (-65°) around back (+90°) to front-left (+245°)
            ang = math.radians(-62.0 + (304.0 * s / segs))
            px = math.cos(ang) * rx
            py = math.sin(ang) * ry - 2.2
            # Drop front collar points slightly into crisp V lapels
            drop = 2.8 if (s == 0 or s == segs) else (1.2 if (s == 1 or s == segs - 1) else 0.0)
            row.append(bm2.verts.new((px, py, rz - drop)))
        verts_grid.append(row)
    for r in range(len(rings) - 1):
        for s in range(segs):
            v00 = verts_grid[r][s]
            v01 = verts_grid[r][s + 1]
            v11 = verts_grid[r + 1][s + 1]
            v10 = verts_grid[r + 1][s]
            bm2.faces.new((v00, v01, v11, v10))

def build_trench_coat_skirt(bm2):
    # Structured wool trenchcoat hem hanging from hips (Z=86) down to mid-thigh/knee (Z=56), parted slightly at front!
    segs = 32
    rings = [
        (86.0, 19.6, 13.8),
        (74.0, 21.6, 15.2),
        (58.0, 23.8, 16.8),
        (58.2, 22.6, 15.6),
        (74.0, 20.4, 14.0),
        (86.0, 18.4, 12.6),
    ]
    verts_grid = []
    for rz, rx, ry in rings:
        row = []
        for s in range(segs + 1):
            # Small front walking vent opening around -90° (-Y front!)
            ang = math.radians(-78.0 + (336.0 * s / segs))
            px = math.cos(ang) * rx
            py = math.sin(ang) * ry - 1.5
            row.append(bm2.verts.new((px, py, rz)))
        verts_grid.append(row)
    for r in range(len(rings) - 1):
        for s in range(segs):
            bm2.faces.new((verts_grid[r][s], verts_grid[r][s + 1], verts_grid[r + 1][s + 1], verts_grid[r + 1][s]))

collar_obj = make_tailored_accent("Hyde_Collar", build_upturned_collar, 0)
skirt_obj  = make_tailored_accent("Hyde_CoatSkirt", build_trench_coat_skirt, 0)

# Join collar + trenchcoat skirt cleanly into SKM_Hyde_NoirOutfit!
bpy.ops.object.select_all(action="DESELECT")
outfit.select_set(True)
collar_obj.select_set(True)
skirt_obj.select_set(True)
bpy.context.view_layer.objects.active = outfit
bpy.ops.object.join()

# Smooth shading across all polygons
for p in outfit.data.polygons:
    p.use_smooth = True

# Remove temporary reference body & empties
bpy.data.objects.remove(ref_obj, do_unlink=True)
for o in list(bpy.data.objects):
    if o.type == "EMPTY":
        bpy.data.objects.remove(o, do_unlink=True)

# Match outfit vertex units (meters) 1:1 with the MetaHuman armature (1.45m) so FBX export at global_scale=1.0
# converts BOTH armature bones AND mesh vertices identically to UE 5.9 centimeters (145cm / 131cm)!
outfit.parent = armature
outfit.matrix_parent_inverse.identity()
outfit.location = (0.0, 0.0, 0.0)
outfit.rotation_euler = (0.0, 0.0, 0.0)
outfit.scale = (1.0, 1.0, 1.0)
for v in outfit.data.vertices:
    v.co *= 0.01
outfit.data.update()

# Ensure clean Armature modifier bound directly to MetaHuman root armature!
for mod in list(outfit.modifiers):
    if mod.type == "ARMATURE":
        outfit.modifiers.remove(mod)
arm_mod = outfit.modifiers.new(name="Armature", type="ARMATURE")
arm_mod.object = armature

# Select ONLY armature + tailored outfit mesh and export clean FBX for UE 5.9 metahuman_base_skel!
bpy.ops.object.select_all(action="DESELECT")
armature.select_set(True)
outfit.select_set(True)
bpy.context.view_layer.objects.active = armature

bpy.ops.export_scene.fbx(
    filepath=DST_FBX,
    use_selection=True,
    global_scale=1.0,
    object_types={"ARMATURE", "MESH"},
    use_mesh_modifiers=True,
    add_leaf_bones=False,
    bake_anim=False,
    mesh_smooth_type="FACE",
    primary_bone_axis="Y",
    secondary_bone_axis="X",
)
print(f"[HydeTailor] SUCCESS: Exported {DST_FBX} ({len(outfit.data.vertices)} verts, {len(outfit.data.polygons)} polys, {len(outfit.vertex_groups)} bones)")
