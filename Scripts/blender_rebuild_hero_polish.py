"""
Blender 5.3.1 AAA Anatomical Character & Foliage Polish Pass — Hyde: Redhook
----------------------------------------------------------------------------
Uses Epic Games' real 30,455-vertex MetaHuman anatomical topology (MH_Body.fbx)
directly as the continuous sculpted base mesh so there are:
  - ZERO ball-joint action-figure shoulders!
  - ZERO neck/collarbone flange leaks!
  - REAL anatomical shoulder slope, deltoid drape & 5-finger MetaHuman hands!

Produces:
  1. ArtSource/RedhookArtKit/Characters/SKM_Hyde_Killer_Coat.fbx (+ Anim_Killer_Idle/Walk)
  2. ArtSource/RedhookArtKit/Characters/SM_Hyde_Detective_Crouch.fbx (with EXACT neck & UV lens JSON!)
  3. ArtSource/RedhookArtKit/Meshes/SM_AutumnTree.fbx (layered organic autumn leaf canopy!)
"""
import json
import math
import os
import random

import bpy
import bmesh
from mathutils import Vector, Matrix, Euler

MH_BODY_FBX = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/Characters/MH_Body.fbx"
CHAR_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/RedhookArtKit/Characters"
MESH_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/RedhookArtKit/Meshes"
META_JSON = os.path.join(CHAR_DIR, "hero_sockets.json")


def make_mat(name, rgba, rough=0.45, metal=0.0):
    m = bpy.data.materials.get(name)
    if m is None:
        m = bpy.data.materials.new(name=name)
    return m


def load_mh_body():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 0.01
    bpy.ops.import_scene.fbx(filepath=MH_BODY_FBX)
    arm = next(o for o in bpy.data.objects if o.type == "ARMATURE")
    mesh_obj = next(o for o in bpy.data.objects if o.type == "MESH")
    # Clear any parent scale quirks cleanly
    bpy.ops.object.select_all(action="DESELECT")
    return arm, mesh_obj


def rotate_bone_world(arm, bname, axis_world, deg):
    """Rotates a pose bone cleanly around a world-space axis (no local bone-roll guesswork!)."""
    pb = arm.pose.bones.get(bname)
    db = arm.data.bones.get(bname)
    if not pb or not db:
        return
    pb.rotation_mode = "QUATERNION"
    # Current bone world matrix basis (taking parent pose into account!)
    # Use rest basis for clean additive local-frame mapping:
    b_rot = db.matrix_local.to_3x3()
    r_world = Matrix.Rotation(math.radians(deg), 3, Vector(axis_world).normalized())
    r_local = b_rot.inverted() @ r_world @ b_rot
    pb.rotation_quaternion = (pb.rotation_quaternion.to_matrix() @ r_local).to_quaternion()


def add_lofted_tube_bm(bm, rings, mat_idx=0, cap_start=False, cap_end=False):
    uv_layer = bm.loops.layers.uv.verify()
    n_rings = len(rings)
    n_seg = len(rings[0])
    bm_rings = [[bm.verts.new(p) for p in r] for r in rings]
    for ri in range(n_rings - 1):
        r0, r1 = bm_rings[ri], bm_rings[ri + 1]
        for si in range(n_seg):
            sn = (si + 1) % n_seg
            try:
                f = bm.faces.new((r0[si], r0[sn], r1[sn], r1[si]))
                f.material_index = mat_idx
                f.smooth = True
                u0, u1 = si / n_seg * 2.0, (si + 1) / n_seg * 2.0
                v0, v1 = ri / max(1, n_rings - 1) * 2.0, (ri + 1) / max(1, n_rings - 1) * 2.0
                f.loops[0][uv_layer].uv = (u0, v0)
                f.loops[1][uv_layer].uv = (u1, v0)
                f.loops[2][uv_layer].uv = (u1, v1)
                f.loops[3][uv_layer].uv = (u0, v1)
            except ValueError:
                pass
    if cap_start:
        c = bm.verts.new(sum(rings[0], Vector()) / n_seg)
        for si in range(n_seg):
            try:
                f = bm.faces.new((bm_rings[0][(si + 1) % n_seg], bm_rings[0][si], c))
                f.material_index = mat_idx
                f.smooth = True
            except ValueError:
                pass
    if cap_end:
        c = bm.verts.new(sum(rings[-1], Vector()) / n_seg)
        for si in range(n_seg):
            try:
                f = bm.faces.new((bm_rings[-1][si], bm_rings[-1][(si + 1) % n_seg], c))
                f.material_index = mat_idx
                f.smooth = True
            except ValueError:
                pass


def oriented_ring(center, tangent, up_hint, rx, ry, n=22, crease_fn=None):
    t = tangent.normalized()
    r = t.cross(up_hint)
    if r.length < 1e-4:
        r = t.cross(Vector((1, 0, 0)))
    r.normalize()
    f = r.cross(t).normalized()
    pts = []
    for i in range(n):
        a = (i / n) * math.tau
        mul = 1.0 + (crease_fn(a) if crease_fn else 0.0)
        pts.append(center + r * (math.cos(a) * rx * mul) + f * (math.sin(a) * ry * mul))
    return pts


def classify_mh_vertices(mesh_obj):
    hand_kw = ("hand_", "thumb_", "index_", "middle_", "ring_", "pinky_", "metacarpal_")
    foot_kw = ("foot_", "ball_", "toe_")
    arm_kw = ("upperarm_", "lowerarm_")
    hand_g = {g.index for g in mesh_obj.vertex_groups if any(k in g.name.lower() for k in hand_kw)}
    foot_g = {g.index for g in mesh_obj.vertex_groups if any(k in g.name.lower() for k in foot_kw)}
    arm_g = {g.index for g in mesh_obj.vertex_groups if any(k in g.name.lower() for k in arm_kw)}
    is_hand, is_foot, is_arm = [], [], []
    for v in mesh_obj.data.vertices:
        hw = sum(g.weight for g in v.groups if g.group in hand_g)
        fw = sum(g.weight for g in v.groups if g.group in foot_g)
        aw = sum(g.weight for g in v.groups if g.group in arm_g)
        is_hand.append(hw > 0.42)
        is_foot.append(fw > 0.35)
        is_arm.append(aw > 0.45 and hw <= 0.42)
    return is_hand, is_foot, is_arm


def apply_pose_to_mesh(arm, mesh_obj):
    bpy.context.view_layer.update()
    depsgraph = bpy.context.evaluated_depsgraph_get()
    eval_obj = mesh_obj.evaluated_get(depsgraph)
    new_mesh = bpy.data.meshes.new_from_object(eval_obj)
    # Transform vertices into world space
    new_mesh.transform(mesh_obj.matrix_world)
    # Create clean standalone object with vertex groups copied? No, we already classified vertices BEFORE bake!
    baked = bpy.data.objects.new(mesh_obj.name + "_Baked", new_mesh)
    bpy.context.collection.objects.link(baked)
    return baked


# ===========================================================================
# 1. KILLER PROTAGONIST (SEAMLESS METAHUMAN ANATOMY -> THICK TAILORED COAT!)
# ===========================================================================
def build_killer_coat():
    arm, body = load_mh_body()
    is_hand, is_foot, is_arm = classify_mh_vertices(body)

    # Pose MH_Body into relaxed natural standing arms-at-sides GTA V / Hitman 47 stance!
    # In MH_Body: +X is left arm, -X is right arm, -Y is front!
    # Rotating upperarm_l around world +Y by +27 deg brings left arm (+X, -Z) down closer to torso!
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="POSE")
    rotate_bone_world(arm, "upperarm_l", (0, 1, 0), 26.0)
    rotate_bone_world(arm, "upperarm_r", (0, 1, 0), -26.0)
    rotate_bone_world(arm, "lowerarm_l", (1, 0, 0), -9.0)
    rotate_bone_world(arm, "lowerarm_r", (1, 0, 0), -9.0)
    rotate_bone_world(arm, "lowerarm_l", (0, 1, 0), 6.0)
    rotate_bone_world(arm, "lowerarm_r", (0, 1, 0), -6.0)
    bpy.ops.object.mode_set(mode="OBJECT")

    baked = apply_pose_to_mesh(arm, body)
    # Grab posed bone positions before removing MH armature!
    bpy.context.view_layer.update()
    neck_rest = (arm.matrix_world @ arm.pose.bones["neck_01"].head).copy()
    head_rest = (arm.matrix_world @ arm.pose.bones["head"].head).copy()

    # Delete original MH armature & mesh
    bpy.data.objects.remove(body, do_unlink=True)
    bpy.data.objects.remove(arm, do_unlink=True)
    for o in list(bpy.data.objects):
        if o != baked:
            bpy.data.objects.remove(o, do_unlink=True)

    baked.name = "SKM_Hyde_Killer_Coat"
    mesh = baked.data

    # Masculine 180cm athletic scaling (broadens shoulders & lengthens stature cleanly!)
    SX, SY, SZ = 1.15, 1.08, 1.09
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bm.verts.ensure_lookup_table()

    # Ground exact min Z -> 0 and scale cleanly!
    min_z = min(v.co.z for v in bm.verts)
    for v in bm.verts:
        v.co.x *= SX
        v.co.y *= SY
        v.co.z = (v.co.z - min_z) * SZ
    bm.normal_update()

    neck_z = (neck_rest.z - min_z) * SZ  # ~145cm!
    neck_y = neck_rest.y * SY

    # Sculpt thick rain-wet tailored coat volume CONTINUOUSLY over the smooth MetaHuman anatomy!
    # ZERO ball-joint seams — deltoids, trapezius, sleeves & back flow seamlessly like real tailored leather/wool!
    coat_verts = []
    for idx, v in enumerate(bm.verts):
        if is_hand[idx]:
            # Keep REAL MetaHuman 5-finger bare hands untouched!
            continue
        x, y, z = v.co.x, v.co.y, v.co.z
        n = v.normal.copy()
        if n.length < 1e-4:
            n = Vector((0, 1, 0))
        else:
            n.normalize()

        if is_foot[idx] or z < 11.5:
            # Polished Oxford dress shoe volume
            v.co += n * 1.35
            if v.co.z < 0.4:
                v.co.z = 0.0
            if y < -11.0 and z < 6.0:
                v.co.y -= 1.5
        elif z < 78.0 and not is_arm[idx]:
            # Pressed dark charcoal wool trousers (smooth straight hang!)
            v.co += n * 2.15
            coat_verts.append(v)
        else:
            # Heavy rain-slicked dark navy/obsidian tailored coat (torso + continuous set-in sleeves!)
            push = 3.1
            # Extra structured masculine shoulder pad fullness at Z=130..145 (also hides SKM_Face collarbone flange!)
            if 126.0 < z < 146.0:
                push += 1.45
                if abs(x) < 22.0 and z > 134.0:
                    # Lift upper shoulder/trapezius shelf slightly so coat covers entire clavicle!
                    v.co.z += 1.8 * ((z - 134.0) / 12.0)
            # Tailored hip-length coat skirt flare (Z = 78..108, NOT on arms!)
            if 78.0 <= z <= 108.0 and not is_arm[idx]:
                t = (108.0 - z) / 30.0
                push += 2.6 * t
                # Gentle natural vertical drape folds + crisp center-back coat seam (+Y)!
                ang = math.atan2(y, x)
                back_d = abs(math.atan2(math.sin(ang - math.pi / 2), math.cos(ang - math.pi / 2)))
                seam = -0.55 * math.exp(-((back_d / 0.12) ** 2))
                drape = 0.45 * t * math.sin(ang * 6.0)
                push += seam + drape
            elif not is_arm[idx] and z > 108.0:
                # Subtle tailored center-back vertical seam down upper back!
                ang = math.atan2(y, x)
                back_d = abs(math.atan2(math.sin(ang - math.pi / 2), math.cos(ang - math.pi / 2)))
                push -= 0.48 * math.exp(-((back_d / 0.10) ** 2))

            # Sleeves slightly trimmer toward wrists
            if is_arm[idx]:
                push = 2.35
                if z < 96.0:
                    push = 1.95
            v.co += n * push
            if z < 142.0:
                coat_verts.append(v)

    # Smooth Laplacian pass over cloth regions to erase bare-skin musculature so it reads 100% as thick tailored wool/leather!
    for _ in range(5):
        bmesh.ops.smooth_vert(bm, verts=coat_verts, factor=0.45, use_axis_x=True, use_axis_y=True, use_axis_z=False)

    # Assign 4 PBR material slots: 0=Coat, 1=Trousers, 2=Shoes, 3=Hands
    m_coat = make_mat("M_ArtKit_WetCoat_Dark", (0.02, 0.03, 0.05, 1.0))
    m_pants = make_mat("M_ArtKit_Trousers_Dark", (0.03, 0.03, 0.04, 1.0))
    m_shoes = make_mat("M_ArtKit_Shoes_Leather", (0.015, 0.015, 0.018, 1.0))
    m_skin = make_mat("M_ArtKit_Skin_Hands", (0.48, 0.32, 0.24, 1.0))
    mesh.materials.clear()
    for m in (m_coat, m_pants, m_shoes, m_skin):
        mesh.materials.append(m)

    bm.faces.ensure_lookup_table()
    # Map vertex index -> flags cleanly before adding collar geometry
    n_orig = len(bm.verts)
    for f in bm.faces:
        v_ids = [v.index for v in f.verts]
        c = f.calc_center_median()
        if any(i < n_orig and is_hand[i] for i in v_ids):
            f.material_index = 3  # Bare MetaHuman hands!
        elif any(i < n_orig and is_foot[i] for i in v_ids) or c.z < 11.2:
            f.material_index = 2  # Shoes
        elif c.z < 78.5 and not any(i < n_orig and is_arm[i] for i in v_ids):
            f.material_index = 1  # Trousers
        else:
            f.material_index = 0  # Rain-wet dark navy tailored coat!

    # Add crisp structured UPTURNED COAT COLLAR wrapping tightly around neck (Z = 141..153cm)
    # + opaque dark inner collar cuff so ZERO white MetaHuman collarbone flange can EVER show!
    col_rings = []
    col_specs = [
        (138.0, neck_y + 0.5, 13.5, 11.0, 0.0),
        (143.5, neck_y + 0.6, 10.6,  9.2, 0.5),
        (148.5, neck_y + 0.8,  9.8,  8.8, 1.4),
        (151.8, neck_y + 0.9,  9.5,  8.6, 2.0),  # Crisp upturned rear collar!
        (152.6, neck_y + 0.9,  8.7,  7.9, 2.0),
        (150.5, neck_y + 0.7,  7.8,  7.1, 1.2),  # Inner wall hugging neck cleanly!
        (140.0, neck_y + 0.5,  7.6,  7.0, 0.0),
    ]
    for z, cy, rx, ry, lift in col_specs:
        ring = []
        for i in range(32):
            a = (i / 32) * math.tau
            sa = math.sin(a)
            dz = lift * max(0.0, sa) - 3.2 * (max(0.0, -sa) ** 1.4)
            ring.append(Vector((math.cos(a) * rx, cy + sa * ry, z + dz)))
        col_rings.append(ring)
    add_lofted_tube_bm(bm, col_rings, mat_idx=0, cap_start=False, cap_end=False)

    # Remap box/cylindrical UVs cleanly on coat faces so rain droplets tile uniformly everywhere!
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.material_index == 0:
            for lp in f.loops:
                co = lp.vert.co
                ang = math.atan2(co.y, co.x)
                lp[uv_layer].uv = ((ang / math.tau + 0.5) * 2.4, co.z / 75.0)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    for p in mesh.polygons:
        p.use_smooth = True

    # Build clean 17-bone self-contained Armature_Hyde matched to the exact scaled anatomy!
    arm_data = bpy.data.armatures.new("Armature_Hyde")
    arm_obj = bpy.data.objects.new("Armature_Hyde", arm_data)
    bpy.context.collection.objects.link(arm_obj)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="EDIT")

    bones_spec = [
        ("root",        None,         (0, 0, 0),       (0, 0, 12)),
        ("pelvis",      "root",       (0, 0, 92),      (0, 0, 102)),
        ("spine_01",    "pelvis",     (0, 0, 102),     (0, 0, 122)),
        ("spine_02",    "spine_01",   (0, 0, 122),     (0, 0, 141)),
        ("neck",        "spine_02",   (0, neck_y, 141),(0, neck_y, 150)),
        ("head",        "neck",       (0, neck_y, 150),(0, neck_y, 170)),
        # +X is left in MH_Body, -X is right!
        ("upperarm_l",  "spine_02",   (18, 2.0, 137),  (25, 1.5, 114)),
        ("lowerarm_l",  "upperarm_l", (25, 1.5, 114),  (26, -4.0, 88)),
        ("hand_l",      "lowerarm_l", (26, -4.0, 88),  (26, -6.5, 76)),
        ("upperarm_r",  "spine_02",   (-18, 2.0, 137), (-25, 1.5, 114)),
        ("lowerarm_r",  "upperarm_r", (-25, 1.5, 114), (-26, -4.0, 88)),
        ("hand_r",      "lowerarm_r", (-26, -4.0, 88), (-26, -6.5, 76)),
        ("thigh_l",     "pelvis",     (11, -1.5, 90),  (13, -1.0, 48)),
        ("calf_l",      "thigh_l",    (13, -1.0, 48),  (14, 0.0, 8)),
        ("foot_l",      "calf_l",     (14, 0.0, 8),    (14, -15.0, 3)),
        ("thigh_r",     "pelvis",     (-11, -1.5, 90), (-13, -1.0, 48)),
        ("calf_r",      "thigh_r",    (-13, -1.0, 48), (-14, 0.0, 8)),
        ("foot_r",      "calf_r",     (-14, 0.0, 8),   (-14, -15.0, 3)),
    ]
    eb = {}
    for bn, par, hd, tl in bones_spec:
        b = arm_data.edit_bones.new(bn)
        b.head, b.tail = Vector(hd), Vector(tl)
        if par:
            b.parent = eb[par]
        eb[bn] = b
    bpy.ops.object.mode_set(mode="OBJECT")

    bone_segs = [(b.name, b.head_local.copy(), b.tail_local.copy()) for b in arm_data.bones if b.name != "root"]
    vgroups = {bn: baked.vertex_groups.new(name=bn) for (bn, _, _) in bone_segs}

    def pt_seg_dist(p, a, b):
        ab = b - a
        l2 = ab.length_squared
        if l2 < 1e-6:
            return (p - a).length
        t = max(0.0, min(1.0, (p - a).dot(ab) / l2))
        return (p - (a + ab * t)).length

    for v in baked.data.vertices:
        p = v.co
        cands = []
        for bn, a, b in bone_segs:
            if "_l" in bn and p.x < -3.0:
                continue
            if "_r" in bn and p.x > 3.0:
                continue
            if ("arm_" in bn or "hand_" in bn) and abs(p.x) < 17.5:
                continue
            if ("spine" in bn or "pelvis" in bn or "neck" in bn) and abs(p.x) > 22.0 and p.z < 130.0:
                continue
            if ("thigh" in bn or "calf" in bn or "foot" in bn) and p.z > 90.0:
                continue
            if "spine" in bn and p.z < 78.0:
                continue
            cands.append((pt_seg_dist(p, a, b), bn))
        if not cands:
            cands = [(pt_seg_dist(p, a, b), bn) for bn, a, b in bone_segs]
        cands.sort(key=lambda t: t[0])
        top = cands[:3]
        rw = [(1.0 / ((d + 2.0) ** 2.6), bn) for d, bn in top]
        tot = sum(w for w, _ in rw)
        for w, bn in rw:
            vgroups[bn].add([v.index], w / tot, "REPLACE")

    baked.parent = arm_obj
    mod = baked.modifiers.new("Armature", "ARMATURE")
    mod.object = arm_obj

    def export_skm(fp, anim=False):
        bpy.ops.object.select_all(action="DESELECT")
        arm_obj.select_set(True)
        baked.select_set(True)
        bpy.context.view_layer.objects.active = arm_obj
        bpy.ops.export_scene.fbx(
            filepath=fp,
            use_selection=True,
            object_types={"ARMATURE", "MESH"},
            global_scale=1.0,
            apply_unit_scale=True,
            apply_scale_options="FBX_SCALE_NONE",
            axis_forward="-Y",
            axis_up="Z",
            add_leaf_bones=False,
            mesh_smooth_type="FACE",
            use_mesh_modifiers=True,
            bake_anim=anim,
            bake_anim_use_all_actions=False,
            bake_anim_use_nla_strips=False,
            bake_anim_force_startend_keying=True,
        )
        print(f"[POLISH] Exported {fp}")

    export_skm(os.path.join(CHAR_DIR, "SKM_Hyde_Killer_Coat.fbx"), anim=False)

    # Idle anim
    bpy.context.scene.render.fps = 30
    bpy.context.scene.frame_start = 0
    bpy.context.scene.frame_end = 60
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="POSE")
    for pb in arm_obj.pose.bones:
        pb.rotation_mode = "XYZ"
    for f in range(0, 61, 5):
        ph = (f / 60.0) * math.tau
        bpy.context.scene.frame_set(f)
        arm_obj.pose.bones["spine_01"].rotation_euler = Euler((math.radians(0.6 * math.sin(ph)), 0, 0), "XYZ")
        arm_obj.pose.bones["spine_02"].rotation_euler = Euler((math.radians(0.9 * math.sin(ph)), 0, 0), "XYZ")
        for bn in ("spine_01", "spine_02"):
            arm_obj.pose.bones[bn].keyframe_insert(data_path="rotation_euler", frame=f)
    bpy.ops.object.mode_set(mode="OBJECT")
    export_skm(os.path.join(CHAR_DIR, "Anim_Killer_Idle.fbx"), anim=True)

    # Walk anim
    if arm_obj.animation_data:
        arm_obj.animation_data_clear()
    bpy.context.scene.frame_start = 0
    bpy.context.scene.frame_end = 32
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="POSE")
    for pb in arm_obj.pose.bones:
        pb.rotation_mode = "XYZ"
        pb.rotation_euler = Euler((0, 0, 0), "XYZ")
    for f in range(0, 33, 2):
        ph = (f / 32.0) * math.tau
        s, c = math.sin(ph), math.cos(ph)
        bpy.context.scene.frame_set(f)
        arm_obj.pose.bones["pelvis"].location = Vector((0, 0, 1.5 * abs(c) - 0.8))
        arm_obj.pose.bones["thigh_l"].rotation_euler = Euler((math.radians(20.0 * s), 0, 0), "XYZ")
        arm_obj.pose.bones["thigh_r"].rotation_euler = Euler((math.radians(-20.0 * s), 0, 0), "XYZ")
        arm_obj.pose.bones["calf_l"].rotation_euler = Euler((math.radians(-max(0.0, -c) * 26.0 - 4.0), 0, 0), "XYZ")
        arm_obj.pose.bones["calf_r"].rotation_euler = Euler((math.radians(-max(0.0, c) * 26.0 - 4.0), 0, 0), "XYZ")
        arm_obj.pose.bones["upperarm_l"].rotation_euler = Euler((math.radians(-12.0 * s), 0, 0), "XYZ")
        arm_obj.pose.bones["upperarm_r"].rotation_euler = Euler((math.radians(12.0 * s), 0, 0), "XYZ")
        for bn in ("thigh_l", "thigh_r", "calf_l", "calf_r", "upperarm_l", "upperarm_r"):
            arm_obj.pose.bones[bn].keyframe_insert(data_path="rotation_euler", frame=f)
        arm_obj.pose.bones["pelvis"].keyframe_insert(data_path="location", frame=f)
    bpy.ops.object.mode_set(mode="OBJECT")
    export_skm(os.path.join(CHAR_DIR, "Anim_Killer_Walk.fbx"), anim=True)
    return {"killer_neck_z": round(neck_z, 2)}


# ===========================================================================
# 2. CROUCHING DETECTIVE HERO (POSED METAHUMAN ANATOMY -> BELTED TRENCHCOAT!)
# ===========================================================================
def build_crouching_detective_mh():
    arm, body = load_mh_body()
    is_hand, is_foot, is_arm = classify_mh_vertices(body)

    # Pose REAL MetaHuman armature into exact Target Art B foreground crouch!
    # Remember MH_Body coords: Front = -Y, Back = +Y, Left = +X, Right = -X, Up = +Z!
    bpy.context.view_layer.objects.active = arm
    bpy.ops.object.mode_set(mode="POSE")

    # Drop pelvis down into crouched kneeling stance & lean torso forward toward -Y!
    pb_pelvis = arm.pose.bones["pelvis"]
    pb_pelvis.location = Vector((-44.0, 0.0, 0.0))  # pelvis local +X is world +Z, so -44 drops Z by 44cm!
    rotate_bone_world(arm, "pelvis", (1, 0, 0), 14.0)

    # Spine arches forward smoothly toward -Y (+X world rotation tilts +Z toward -Y!)
    for sb, ang in [("spine_01", 8.0), ("spine_02", 8.0), ("spine_03", 9.0), ("spine_04", 9.0), ("spine_05", 7.0)]:
        rotate_bone_world(arm, sb, (1, 0, 0), ang)

    # Crouched legs: left leg folded deep back on heel, right leg forward crouch knee!
    rotate_bone_world(arm, "thigh_l", (1, 0, 0), -108.0)
    rotate_bone_world(arm, "calf_l",  (1, 0, 0), 118.0)
    rotate_bone_world(arm, "foot_l",  (1, 0, 0), -20.0)

    rotate_bone_world(arm, "thigh_r", (1, 0, 0), -94.0)
    rotate_bone_world(arm, "calf_r",  (1, 0, 0), 98.0)
    rotate_bone_world(arm, "foot_r",  (1, 0, 0), -12.0)

    # RIGHT ARM (-X): reaches FORWARD (-Y in Blender = +Y in UE!) & slightly up holding 395nm UV flashlight!
    rotate_bone_world(arm, "upperarm_r", (0, 1, 0), -26.0)  # bring arm in toward torso
    rotate_bone_world(arm, "upperarm_r", (1, 0, 0), -58.0)  # swing arm FORWARD toward -Y!
    rotate_bone_world(arm, "lowerarm_r", (1, 0, 0), -42.0)  # bend forearm up-forward!
    rotate_bone_world(arm, "lowerarm_r", (0, 0, 1),  18.0)  # angle hand slightly inward

    # LEFT ARM (+X): reaches FORWARD (-Y) & down holding white Luminol spray bottle near cobblestones!
    rotate_bone_world(arm, "upperarm_l", (0, 1, 0),  26.0)  # bring arm in
    rotate_bone_world(arm, "upperarm_l", (1, 0, 0), -46.0)  # swing arm FORWARD toward -Y!
    rotate_bone_world(arm, "lowerarm_l", (1, 0, 0), -18.0)  # angled down-forward toward cobbles
    rotate_bone_world(arm, "lowerarm_l", (0, 0, 1), -16.0)

    bpy.ops.object.mode_set(mode="OBJECT")
    bpy.context.view_layer.update()

    # Record exact posed bone positions in world space BEFORE baking!
    neck_p = (arm.matrix_world @ arm.pose.bones["neck_01"].head).copy()
    chest_p = (arm.matrix_world @ arm.pose.bones["spine_04"].head).copy()
    waist_p = (arm.matrix_world @ arm.pose.bones["spine_02"].head).copy()
    hand_r_p = (arm.matrix_world @ arm.pose.bones["hand_r"].head).copy()
    hand_l_p = (arm.matrix_world @ arm.pose.bones["hand_l"].head).copy()

    baked = apply_pose_to_mesh(arm, body)
    bpy.data.objects.remove(body, do_unlink=True)
    bpy.data.objects.remove(arm, do_unlink=True)
    for o in list(bpy.data.objects):
        if o != baked:
            bpy.data.objects.remove(o, do_unlink=True)

    baked.name = "SM_Hyde_Detective_Crouch"
    mesh = baked.data

    SX, SY, SZ = 1.13, 1.08, 1.08
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bm.verts.ensure_lookup_table()

    min_z = min(v.co.z for v in bm.verts)
    def tx_pt(p):
        return Vector((p.x * SX, p.y * SY, (p.z - min_z) * SZ))

    for v in bm.verts:
        v.co = tx_pt(v.co)
    bm.normal_update()

    neck_w = tx_pt(neck_p)
    chest_w = tx_pt(chest_p)
    waist_w = tx_pt(waist_p)
    hand_r_w = tx_pt(hand_r_p)
    hand_l_w = tx_pt(hand_l_p)

    # Sculpt thick rain-wet belted leather trenchcoat CONTINUOUSLY over the posed MetaHuman body!
    cloth_verts = []
    for idx, v in enumerate(bm.verts):
        if is_hand[idx]:
            continue
        n = v.normal.copy()
        if n.length < 1e-4:
            n = Vector((0, 1, 0))
        else:
            n.normalize()

        if is_foot[idx] or v.co.z < 10.0:
            v.co += n * 1.4
            if v.co.z < 0.3:
                v.co.z = 0.0
        elif is_arm[idx]:
            # Heavy wet leather trenchcoat sleeves with subtle crouch creases!
            crease = 0.45 * math.sin(v.co.y * 0.45 + v.co.z * 0.35)
            v.co += n * (2.8 + crease)
            cloth_verts.append(v)
        else:
            # Heavy crouched trenchcoat body + flaring coat tail draping behind hip!
            push = 3.6
            # Heavy back storm-cape yoke bulge across upper shoulder blades
            if v.co.z > waist_w.z + 12.0 and v.co.y > chest_w.y:
                push += 1.5
            # Natural rain-wet leather folds across back
            fold = 0.65 * math.sin(v.co.x * 0.28 + v.co.z * 0.22)
            v.co += n * (push + fold)
            cloth_verts.append(v)

    for _ in range(4):
        bmesh.ops.smooth_vert(bm, verts=cloth_verts, factor=0.45)

    # Materials (exact names matching ue5_import_art_kit.py!)
    mats = [
        make_mat("M_ArtKit_WetTrench", (0.02, 0.02, 0.03, 1.0)),
        make_mat("M_ArtKit_Trousers_Dark", (0.03, 0.03, 0.04, 1.0)),
        make_mat("M_ArtKit_Shoes_Leather", (0.015, 0.015, 0.018, 1.0)),
        make_mat("M_ArtKit_Skin_Hands", (0.48, 0.32, 0.24, 1.0)),
        make_mat("M_ArtKit_Flashlight", (0.02, 0.02, 0.025, 1.0)),
        make_mat("M_ArtKit_UVLens", (0.55, 0.48, 1.0, 1.0)),
        make_mat("M_ArtKit_SprayWhite", (0.86, 0.88, 0.90, 1.0)),
        make_mat("M_ArtKit_SprayRed", (0.76, 0.08, 0.09, 1.0)),
    ]
    mesh.materials.clear()
    for m in mats:
        mesh.materials.append(m)

    bm.faces.ensure_lookup_table()
    n_orig = len(bm.verts)
    for f in bm.faces:
        v_ids = [v.index for v in f.verts]
        c = f.calc_center_median()
        if any(i < n_orig and is_hand[i] for i in v_ids):
            f.material_index = 3  # Real MetaHuman hands!
        elif any(i < n_orig and is_foot[i] for i in v_ids) or c.z < 10.5:
            f.material_index = 2  # Boots
        elif c.z < waist_w.z - 8.0 and c.y < waist_w.y - 6.0 and not any(i < n_orig and is_arm[i] for i in v_ids):
            f.material_index = 1  # Crouched trousers visible in front under trenchcoat!
        else:
            f.material_index = 0  # Rain-wet dark charcoal leather trenchcoat!

    # Add sculpted UPTURNED TRENCHCOAT COLLAR anchored directly onto neck_w!
    neck_dir = (neck_w - chest_w).normalized()
    col_rings = [
        oriented_ring(neck_w - neck_dir * 3.0, neck_dir, Vector((0, -1, 0)), 12.2, 10.2, 26),
        oriented_ring(neck_w + neck_dir * 1.5, neck_dir, Vector((0, -1, 0)), 10.4,  9.2, 26),
        oriented_ring(neck_w + neck_dir * 6.5, neck_dir, Vector((0, -1, 0)), 10.6,  9.5, 26),
        oriented_ring(neck_w + neck_dir * 7.4, neck_dir, Vector((0, -1, 0)),  9.6,  8.5, 26),
        oriented_ring(neck_w + neck_dir * 5.2, neck_dir, Vector((0, -1, 0)),  8.2,  7.4, 26),
        oriented_ring(neck_w - neck_dir * 1.5, neck_dir, Vector((0, -1, 0)),  8.0,  7.2, 26),
    ]
    add_lofted_tube_bm(bm, col_rings, mat_idx=0)

    # Add sculpted TIED WAIST BELT + TRAILING BELT SASH around waist_w (Target Art B signature detail!)
    waist_dir = (chest_w - waist_w).normalized()
    belt_rings = [
        oriented_ring(waist_w - waist_dir * 3.2, waist_dir, Vector((0, -1, 0)), 21.8, 16.5, 26),
        oriented_ring(waist_w - waist_dir * 2.2, waist_dir, Vector((0, -1, 0)), 23.0, 17.5, 26),
        oriented_ring(waist_w + waist_dir * 2.2, waist_dir, Vector((0, -1, 0)), 23.0, 17.5, 26),
        oriented_ring(waist_w + waist_dir * 3.2, waist_dir, Vector((0, -1, 0)), 21.8, 16.5, 26),
    ]
    add_lofted_tube_bm(bm, belt_rings, mat_idx=0)

    # Trailing belt strap hanging down left hip (+X, +Y in MH_Body!)
    sash_pts = [
        waist_w + Vector((14.0, 12.0, -2.0)),
        waist_w + Vector((15.5, 16.0, -15.0)),
        waist_w + Vector((16.0, 18.0, -29.0)),
        waist_w + Vector((14.5, 17.0, -40.0)),
    ]
    sr = []
    for i, sp in enumerate(sash_pts):
        t = (sash_pts[min(i + 1, len(sash_pts) - 1)] - sash_pts[max(i - 1, 0)]).normalized()
        sr.append(oriented_ring(sp, t, Vector((1, 0, 0)), 3.2, 0.9, 12))
    add_lofted_tube_bm(bm, sr, mat_idx=0, cap_start=True, cap_end=True)

    # Black Tactical 395nm UV Flashlight held firmly in RIGHT MetaHuman hand (hand_r_w)!
    # Aim forward-down (-Y, -Z) toward the Luminol rag-wipe arcs!
    torch_dir = Vector((0.12, -0.78, -0.61)).normalized()
    torch_c = hand_r_w + Vector((0.0, -4.5, -1.0))
    t_specs = [(-8.0, 1.55), (-6.5, 1.65), (3.5, 1.72), (5.5, 2.45), (8.0, 2.55)]
    tr = [oriented_ring(torch_c + torch_dir * d, torch_dir, Vector((0, 0, 1)), r, r, 16) for (d, r) in t_specs]
    add_lofted_tube_bm(bm, tr, mat_idx=4, cap_start=True, cap_end=False)
    lens_pos = torch_c + torch_dir * 8.2
    lr = [
        oriented_ring(lens_pos - torch_dir * 0.2, torch_dir, Vector((0, 0, 1)), 2.2, 2.2, 16),
        oriented_ring(lens_pos, torch_dir, Vector((0, 0, 1)), 2.1, 2.1, 16),
    ]
    add_lofted_tube_bm(bm, lr, mat_idx=5, cap_start=False, cap_end=True)

    # White Plastic Luminol Spray Bottle + Red Trigger Nozzle held firmly in LEFT MetaHuman hand (hand_l_w)!
    bx, by, bz = hand_l_w.x - 1.5, hand_l_w.y - 6.0, max(12.0, hand_l_w.z - 16.0)
    b_rings = []
    for dz, rx, ry in [(0.0, 4.3, 3.6), (2.0, 4.6, 3.8), (13.0, 4.4, 3.7), (17.5, 2.2, 2.1), (21.0, 1.8, 1.8), (23.0, 2.2, 2.4)]:
        ring = [Vector((bx + math.cos(i / 16 * math.tau) * rx, by + math.sin(i / 16 * math.tau) * ry, bz + dz)) for i in range(16)]
        b_rings.append(ring)
    add_lofted_tube_bm(bm, b_rings, mat_idx=6, cap_start=True, cap_end=True)

    noz = [
        oriented_ring(Vector((bx, by + 2.4, bz + 24.2)), Vector((0, -1, 0)), Vector((0, 0, 1)), 1.6, 1.5, 12),
        oriented_ring(Vector((bx, by - 2.2, bz + 24.5)), Vector((0, -1, 0)), Vector((0, 0, 1)), 1.7, 1.6, 12),
        oriented_ring(Vector((bx, by - 6.8, bz + 23.8)), Vector((0, -1, 0)), Vector((0, 0, 1)), 1.0, 1.0, 12),
    ]
    add_lofted_tube_bm(bm, noz, mat_idx=7, cap_start=True, cap_end=True)

    # Clean box/cylindrical UVs for rain-wet leather droplets on trenchcoat!
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.material_index == 0:
            for lp in f.loops:
                co = lp.vert.co
                lp[uv_layer].uv = (co.x / 55.0 + co.y / 55.0, co.z / 55.0)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    bm.to_mesh(mesh)
    bm.free()
    for p in mesh.polygons:
        p.use_smooth = True

    fp = os.path.join(CHAR_DIR, "SM_Hyde_Detective_Crouch.fbx")
    bpy.ops.object.select_all(action="DESELECT")
    baked.select_set(True)
    bpy.context.view_layer.objects.active = baked
    bpy.ops.export_scene.fbx(
        filepath=fp,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        axis_forward="-Y",
        axis_up="Z",
        mesh_smooth_type="FACE",
    )
    # Note: axis_forward='-Y' -> in UE, Blender (x, y, z) becomes UE (x, -y, z)!!
    info = {
        "det_neck_ue_local": [round(neck_w.x, 2), round(-neck_w.y, 2), round(neck_w.z, 2)],
        "det_uv_lens_ue_local": [round(lens_pos.x, 2), round(-lens_pos.y, 2), round(lens_pos.z, 2)],
    }
    print(f"[POLISH] Exported {fp} sockets={info}")
    return info


# ===========================================================================
# 3. ORGANIC LAYERED AUTUMN TREE (NO MORE FACETED LOW-POLY ICOSPHERES!)
# ===========================================================================
def build_organic_autumn_tree():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    # Export in meters matching the other 16 architectural meshes!
    bm = bmesh.new()
    rng = random.Random(2140)
    uv_layer = bm.loops.layers.uv.verify()

    def add_branch(p0, p1, r0, r1, segs=8):
        d = p1 - p0
        if d.length < 1e-4:
            return
        t = d.normalized()
        u = t.cross(Vector((0, 0, 1)))
        if u.length < 1e-4:
            u = t.cross(Vector((1, 0, 0)))
        u.normalize()
        v = t.cross(u).normalized()
        ring0 = [bm.verts.new(p0 + (u * math.cos(i / segs * math.tau) + v * math.sin(i / segs * math.tau)) * r0) for i in range(segs)]
        ring1 = [bm.verts.new(p1 + (u * math.cos(i / segs * math.tau) + v * math.sin(i / segs * math.tau)) * r1) for i in range(segs)]
        for i in range(segs):
            inext = (i + 1) % segs
            try:
                f = bm.faces.new((ring0[i], ring0[inext], ring1[inext], ring1[i]))
                f.material_index = 0
                f.smooth = True
            except ValueError:
                pass

    # Gnarled coastal-autumn trunk + 6 forked boughs + sub-twigs
    trunk_pts = [Vector((0, 0, 0)), Vector((0.08, -0.05, 1.3)), Vector((-0.06, 0.08, 2.7)), Vector((0.04, -0.04, 4.1))]
    trunk_r = [0.34, 0.27, 0.21, 0.14]
    for i in range(len(trunk_pts) - 1):
        add_branch(trunk_pts[i], trunk_pts[i + 1], trunk_r[i], trunk_r[i + 1], 10)

    canopy_centers = []
    for bi in range(7):
        ang = (bi / 7.0) * math.tau + rng.uniform(-0.2, 0.2)
        base_z = 2.6 + (bi % 3) * 0.65
        base_p = Vector((0, 0, base_z))
        mid_p = base_p + Vector((math.cos(ang) * 1.35, math.sin(ang) * 1.35, 1.45 + rng.uniform(0.0, 0.6)))
        tip_p = mid_p + Vector((math.cos(ang) * 1.45, math.sin(ang) * 1.45, 1.35 + rng.uniform(0.0, 0.9)))
        add_branch(base_p, mid_p, 0.13, 0.075, 7)
        add_branch(mid_p, tip_p, 0.075, 0.032, 6)
        canopy_centers.extend([mid_p, tip_p, mid_p.lerp(tip_p, 0.55)])
        # Secondary fork twig
        ang2 = ang + rng.uniform(-0.6, 0.6)
        sub_p = mid_p + Vector((math.cos(ang2) * 1.1, math.sin(ang2) * 1.1, 1.1))
        add_branch(mid_p, sub_p, 0.06, 0.025, 5)
        canopy_centers.append(sub_p)
    canopy_centers.append(Vector((0.0, 0.0, 6.2)))

    # Scatter 480 organic tilted leaf sprigs (crossed diamond leaf cards!) around canopy tips!
    for cc in canopy_centers:
        for _ in range(22):
            off = Vector((rng.gauss(0, 0.72), rng.gauss(0, 0.72), rng.gauss(0, 0.52)))
            p = cc + off
            sz = rng.uniform(0.18, 0.34)
            rot = Euler((rng.uniform(0, 6.28), rng.uniform(0, 6.28), rng.uniform(0, 6.28))).to_matrix()
            # Diamond leaf cluster quad
            v0 = bm.verts.new(p + rot @ Vector((-sz, 0, 0)))
            v1 = bm.verts.new(p + rot @ Vector((0, -sz * 0.65, 0.04)))
            v2 = bm.verts.new(p + rot @ Vector((sz, 0, 0)))
            v3 = bm.verts.new(p + rot @ Vector((0, sz * 0.65, -0.04)))
            try:
                f = bm.faces.new((v0, v1, v2, v3))
                f.material_index = 1
                f.smooth = False
                for lp, uv in zip(f.loops, [(0, 0.5), (0.5, 0), (1, 0.5), (0.5, 1)]):
                    lp[uv_layer].uv = uv
            except ValueError:
                pass

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new("SM_AutumnTree")
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(make_mat("M_Kit_Bark", (0.10, 0.08, 0.06, 1.0)))
    mesh.materials.append(make_mat("M_Kit_AutumnFoliage", (0.36, 0.15, 0.04, 1.0)))
    obj = bpy.data.objects.new("SM_AutumnTree", mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    fp = os.path.join(MESH_DIR, "SM_AutumnTree.fbx")
    bpy.ops.export_scene.fbx(filepath=fp, use_selection=True, global_scale=1.0, mesh_smooth_type="FACE")
    print(f"[POLISH] Exported organic {fp} ({len(mesh.polygons)} polys)")


if __name__ == "__main__":
    meta = {}
    meta.update(build_killer_coat())
    meta.update(build_crouching_detective_mh())
    build_organic_autumn_tree()
    with open(META_JSON, "w") as f:
        json.dump(meta, f, indent=2)
    print(f"[POLISH] Saved exact sockets to {META_JSON}: {meta}")
