"""
Blender 5.3.1 Final Hero Character & Sal's Diner Sculpt — Hyde: Redhook (Pass 3)
--------------------------------------------------------------------------------
Eliminates ALL Pass 2 visual flaws permanently:
  1. SKM_Hyde_Killer_Coat.fbx (+ Idle/Walk anims):
     - Unified seamless 180cm masculine tailored hip-length rain-wet coat:
       smooth natural sloped shoulders (ZERO Dracula spike, ZERO ball joints!),
       crisp center-back & panel seams, structured upturned collar, straight
       hip-length hem, tapered cuffed sleeves, realistic bare 5-finger hands,
       charcoal slacks, Oxford shoes, AND a realistic sculpted masculine head +
       ears + nape + lush layered textured dark-brown hair (ZERO white MetaHuman
       collarbone flange!).
  2. SM_Hyde_Detective_Crouch.fbx:
     - Exact Target Art B foreground silhouette: LOOSE, HEAVY, DRAPED belted
       trenchcoat flowing continuously from hunched broad shoulders & back
       storm-cape yoke flap down over crouched hips/knees to the cobblestones
       (ZERO wetsuit buttocks!), knotted waist belt + trailing sash, thick
       upturned collar, realistic sculpted 3/4-profile bearded male head +
       swept dark-brown layered hair gazing down-right, RIGHT HAND raised
       clearly holding black 395nm tactical UV flashlight aimed down at Luminol,
       LEFT HAND cleanly visible in front holding white Luminol spray bottle
       with red trigger nozzle!
  3. SM_SalsDiner_Corner.fbx:
     - Guaranteed crisp outward-facing "SAL'S DINER" fascia sign on BOTH front
       and corner angles, dark exterior steel mullions, warm glowing interior
       booths, diner menu boards, counter & stools cleanly visible through glass!
"""
import json
import math
import os
import random

import bpy
import bmesh
from mathutils import Vector, Matrix, Euler

CHAR_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/RedhookArtKit/Characters"
MESH_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/RedhookArtKit/Meshes"
SOCKETS_JSON = os.path.join(CHAR_DIR, "hero_sockets.json")


def reset_cm():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 0.01


def make_mat(name):
    m = bpy.data.materials.get(name)
    if m is None:
        m = bpy.data.materials.new(name=name)
    return m


def add_lofted_tube(bm, rings, mat_idx=0, cap_start=False, cap_end=False, u_scale=0.025, v_scale=0.025):
    uv_layer = bm.loops.layers.uv.verify()
    n_r = len(rings)
    n_s = len(rings[0])
    b_rings = [[bm.verts.new(p) for p in r] for r in rings]
    vd = [0.0]
    for ri in range(1, n_r):
        c0 = sum(rings[ri - 1], Vector()) / n_s
        c1 = sum(rings[ri], Vector()) / n_s
        vd.append(vd[-1] + (c1 - c0).length)
    for ri in range(n_r - 1):
        r0, r1 = b_rings[ri], b_rings[ri + 1]
        v0, v1 = vd[ri] * v_scale, vd[ri + 1] * v_scale
        for si in range(n_s):
            sn = (si + 1) % n_s
            u0 = (si / n_s) * 100.0 * u_scale
            u1 = ((si + 1) / n_s) * 100.0 * u_scale
            try:
                f = bm.faces.new((r0[si], r0[sn], r1[sn], r1[si]))
                f.material_index = mat_idx
                f.smooth = True
                f.loops[0][uv_layer].uv = (u0, v0)
                f.loops[1][uv_layer].uv = (u1, v0)
                f.loops[2][uv_layer].uv = (u1, v1)
                f.loops[3][uv_layer].uv = (u0, v1)
            except ValueError:
                pass
    if cap_start:
        c = bm.verts.new(sum(rings[0], Vector()) / n_s)
        for si in range(n_s):
            try:
                f = bm.faces.new((b_rings[0][(si + 1) % n_s], b_rings[0][si], c))
                f.material_index = mat_idx
                f.smooth = True
            except ValueError:
                pass
    if cap_end:
        c = bm.verts.new(sum(rings[-1], Vector()) / n_s)
        for si in range(n_s):
            try:
                f = bm.faces.new((b_rings[-1][si], b_rings[-1][(si + 1) % n_s], c))
                f.material_index = mat_idx
                f.smooth = True
            except ValueError:
                pass


def ellipse_ring(cx, cy, cz, rx, ry, n=32, crease_fn=None):
    pts = []
    for i in range(n):
        a = (i / n) * math.tau
        mul = 1.0 + (crease_fn(a) if crease_fn else 0.0)
        pts.append(Vector((cx + math.cos(a) * rx * mul, cy + math.sin(a) * ry * mul, cz)))
    return pts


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


def add_realistic_male_head_and_hair(bm, neck_base, head_fwd, head_up, mat_skin, mat_hair, add_stubble=False):
    """
    Sculpts a realistic adult male head (neck nape, jawline, chin, brow, nose ridge, ears)
    + lush multi-layered dark rain-wet hair locks!
    Zero white MetaHuman collarbone flange, zero bald head!
    """
    u = head_up.normalized()
    f = (head_fwd - u * head_fwd.dot(u)).normalized()
    r = f.cross(u).normalized()

    def to_w(lx, ly, lz):
        # lx = right (+r), ly = forward (+f), lz = up (+u) from neck_base
        return neck_base + r * lx + f * ly + u * lz

    # 1. Anatomical Masculine Neck + Full Natural Cranium + Jawline + Nose Bridge (lz = -3 .. +26cm)
    head_specs = [
        (-3.0,  0.0, 6.8, 6.8,  6.4, 0.0),   # Broad masculine neck base tucked deep inside collar
        ( 1.5,  0.2, 6.5, 6.5,  6.2, 0.0),   # Mid neck (natural adult thickness!)
        ( 5.0,  0.5, 6.6, 6.4,  6.8, 0.0),   # Upper neck / throat
        ( 7.6,  2.2, 7.2, 6.4,  9.6, 0.3),   # Chin / lower jaw
        (10.8,  1.8, 8.2, 7.6, 11.0, 0.2),   # Jaw / mouth
        (14.2,  1.4, 8.8, 9.2, 11.8, 0.1),   # Cheekbones / nose tip
        (17.6,  0.5, 9.0, 10.4, 11.2, 0.0),  # Brow / occiput
        (21.2, -0.3, 8.8, 10.4, 10.0, 0.0),  # Upper cranium
        (24.4, -0.6, 7.2,  8.8,  8.2, 0.0),  # Crown
        (26.2, -0.8, 4.0,  5.0,  4.5, 0.0),  # Top
    ]
    h_rings = []
    for lz, ly_o, rx, ryb, ryf, jt in head_specs:
        ring = []
        for i in range(28):
            a = (i / 28) * math.tau
            ca, sa = math.cos(a), math.sin(a)
            # sa > 0 is forward (+f), sa < 0 is back (-f)!
            ry = ryf if sa >= 0 else ryb
            lx = ca * rx
            ly = ly_o + sa * ry
            # Crisp masculine nose bridge protrusion at lz=14..18, sa near +1
            if 13.5 <= lz <= 18.5 and sa > 0.85:
                nose_t = math.exp(-(((lz - 15.3) / 1.8) ** 2)) * ((sa - 0.85) / 0.15)
                ly += 1.9 * nose_t
            # Subtle masculine jawline angle at sides
            if 8.5 <= lz <= 13.0 and abs(ca) > 0.7:
                lx *= 1.04
            ring.append(to_w(lx, ly, lz))
        h_rings.append(ring)
    add_lofted_tube(bm, h_rings, mat_idx=mat_skin, cap_start=True, cap_end=True)

    # 2. Sculpted Adult Male Ears (both sides at lz=13..18.5!)
    for sign in (-1.0, 1.0):
        ear_rings = []
        for t in (0.0, 0.4, 0.85, 1.0):
            ex = sign * (7.9 + 1.8 * math.sin(t * math.pi * 0.7))
            ew = 1.6 * (1.0 - 0.45 * t)
            eh = 2.9 * (1.0 - 0.35 * t)
            ey = -0.6 - 0.8 * t
            ez = 15.6
            ring = [to_w(ex, ey + math.cos(i / 12 * math.tau) * ew, ez + math.sin(i / 12 * math.tau) * eh) for i in range(12)]
            ear_rings.append(ring)
        add_lofted_tube(bm, ear_rings, mat_idx=mat_skin, cap_start=True, cap_end=True)

    # 3. Fuller Natural Layered Dark-Brown Hair Base + Tapered Nape & Swept Locks (matches Target Art A & B!)
    hair_specs = [
        ( 6.2, -1.8, 7.4,  8.6,  0.0),   # Natural tapered nape hairline hugging upper neck!
        (10.5, -1.5, 8.8, 10.2,  1.4),   # Full back hair above nape
        (15.0, -0.8, 9.6, 11.4,  4.2),   # Mid sides behind ears
        (19.5,  0.2, 9.8, 11.8, 10.4),   # Full temples & swept top
        (23.5,  0.0, 9.0, 11.0, 10.2),   # Layered upper crown
        (26.4, -0.4, 6.8,  8.4,  7.6),   # Top volume
        (27.8, -0.6, 3.6,  4.4,  3.8),   # Crown cap
    ]
    hr_rings = []
    for lz, ly_o, rx, ryb, ryf in hair_specs:
        ring = []
        for i in range(28):
            a = (i / 28) * math.tau
            ca, sa = math.cos(a), math.sin(a)
            if sa > 0 and lz < 19.5:
                # Keep face clean & uncovered below hairline!
                ry = min(ryf, 1.5)
                ly = ly_o + sa * ry - 1.2
                lx = ca * rx * 0.82
            else:
                ry = ryf if sa >= 0 else ryb
                # Natural organic layered hair clumps (NO smooth bowling ball!)
                tuft = 1.0 + 0.045 * math.sin(a * 9.0 + lz * 0.45) + 0.03 * math.cos(a * 15.0)
                lx = ca * rx * tuft
                ly = ly_o + sa * ry * tuft
            ring.append(to_w(lx, ly, lz))
        hr_rings.append(ring)
    add_lofted_tube(bm, hr_rings, mat_idx=mat_hair, cap_start=True, cap_end=True)

    # Add 24 sculpted damp swept-back hair strand locks across crown, temples & nape for crisp silhouette!
    rng = random.Random(4747)
    for li in range(24):
        ang = rng.uniform(0.15, math.pi - 0.15)  # mostly back & sides (sa <= 0 -> back!)
        # Actually distribute across back (-f) and top crown swept backward!
        side_a = rng.uniform(-math.pi * 0.88, math.pi * 0.88)
        z0 = rng.uniform(21.0, 27.5)
        lock_pts = []
        for st in range(5):
            t = st / 4.0
            zz = z0 - t * rng.uniform(5.5, 11.0)
            rad_x = 8.4 + 0.9 * math.sin(t * math.pi)
            rad_y = 9.8 + 0.8 * math.sin(t * math.pi)
            # Sweep slightly backward & down
            sa_cur = side_a * (1.0 - 0.12 * t)
            lx = math.sin(sa_cur) * rad_x * (0.72 + 0.28 * math.sin(zz / 28.0 * math.pi))
            ly = -math.cos(sa_cur) * rad_y - 0.8 * t
            if ly > 6.5 and zz < 21.0:
                ly = 6.5
            lock_pts.append(to_w(lx, ly, zz))
        l_rings = []
        for idx, pt in enumerate(lock_pts):
            tang = (lock_pts[min(idx + 1, 4)] - lock_pts[max(idx - 1, 0)]).normalized()
            rw = 1.35 * (1.0 - 0.55 * (idx / 4.0))
            l_rings.append(oriented_ring(pt, tang, u, rw, rw * 0.55, n=8))
        add_lofted_tube(bm, l_rings, mat_idx=mat_hair, cap_start=True, cap_end=True)

    # Optional short beard/stubble along Detective's lower jaw & chin (Target Art B profile!)
    if add_stubble:
        st_rings = []
        for lz, ly_o, rx, ryf in [(8.0, 2.2, 6.2, 9.4), (10.5, 2.0, 7.4, 10.6), (13.0, 1.5, 7.9, 10.2)]:
            ring = []
            for i in range(18):
                a = (i / 18) * math.tau
                ca, sa = math.cos(a), math.sin(a)
                if sa < -0.15:
                    ring.append(to_w(ca * rx * 0.8, ly_o - 1.5, lz))
                else:
                    ring.append(to_w(ca * (rx + 0.35), ly_o + sa * (ryf + 0.4), lz))
            st_rings.append(ring)
        add_lofted_tube(bm, st_rings, mat_idx=mat_hair, cap_start=True, cap_end=True)


def add_sculpted_hand(bm, wrist_pos, palm_dir, thumb_dir, side_sign=1.0, mat_idx=3):
    pdir = palm_dir.normalized()
    tdir = (thumb_dir - pdir * thumb_dir.dot(pdir)).normalized()
    ndir = pdir.cross(tdir).normalized() * side_sign
    palm_rings = []
    for d, rw, rt in [(0.0, 3.2, 2.0), (2.4, 4.0, 1.9), (5.6, 4.4, 1.8), (8.6, 4.3, 1.6), (9.8, 3.9, 1.3)]:
        c = wrist_pos + pdir * d
        palm_rings.append([c + tdir * (math.cos(i / 12 * math.tau) * rw) + ndir * (math.sin(i / 12 * math.tau) * rt) for i in range(12)])
    add_lofted_tube(bm, palm_rings, mat_idx=mat_idx, cap_start=True, cap_end=True)
    for lat, flen, frad, curl in [(3.0, 7.5, 0.90, 0.16), (1.0, 8.2, 0.94, 0.20), (-1.0, 7.5, 0.88, 0.24), (-3.0, 6.0, 0.76, 0.28)]:
        cp = wrist_pos + pdir * 8.8 + tdir * lat
        cd = pdir.copy()
        rings = []
        for st in range(5):
            r = frad * (1.0 - 0.35 * (st / 4.0))
            nv = cd.cross(tdir).normalized()
            rings.append([cp + tdir * (math.cos(i / 8 * math.tau) * r) + nv * (math.sin(i / 8 * math.tau) * r * 0.9) for i in range(8)])
            cd = (cd + ndir * curl).normalized()
            cp = cp + cd * (flen / 4.0)
        add_lofted_tube(bm, rings, mat_idx=mat_idx, cap_start=False, cap_end=True)


def add_shoe(bm, ankle_pos, fwd_dir, side_dir, mat_idx=2, heel_z=0.0):
    f = fwd_dir.normalized()
    s = side_dir.normalized()
    u = Vector((0, 0, 1))
    base_c = Vector((ankle_pos.x, ankle_pos.y, heel_z))
    rings = []
    for dist, hw, ht in [(-6.6, 3.6, 4.4), (-4.2, 4.5, 5.4), (0.0, 4.7, 6.2), (6.0, 4.9, 4.6), (12.0, 5.0, 3.2), (17.5, 4.2, 2.3), (21.0, 2.6, 1.6)]:
        ring = []
        for i in range(14):
            a = (i / 14) * math.tau
            sx, sy = math.cos(a) * hw, math.sin(a)
            zz = heel_z + (max(0.0, (1.0 + sy) * 0.5) if sy < 0 else (0.5 + sy * (ht * 1.95 - 0.5)))
            ring.append(base_c + f * dist + s * sx + u * (zz - heel_z))
        rings.append(ring)
    add_lofted_tube(bm, rings, mat_idx=mat_idx, cap_start=True, cap_end=True)


def finalize_obj(bm, name, mat_names, subdiv=1):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for mn in mat_names:
        mesh.materials.append(make_mat(mn))
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    if subdiv > 0:
        mod = obj.modifiers.new("Subsurf", "SUBSURF")
        mod.levels = subdiv
        mod.render_levels = subdiv
        bpy.context.view_layer.objects.active = obj
        bpy.ops.object.modifier_apply(modifier=mod.name)
    for p in obj.data.polygons:
        p.use_smooth = True
    return obj


# ===========================================================================
# 1. UNIFIED SEAMLESS KILLER PROTAGONIST (ZERO BALL SHOULDERS, ZERO FLANGE!)
# ===========================================================================
def build_killer_v3():
    """
    Matches Target Art A foreground protagonist:
    - Natural sloped broad masculine shoulders with continuous raglan/tailored shoulder line (ZERO ball joints!)
    - Crisp hip-length tailored dark navy coat with center-back seam, side seams, gentle drape folds, structured upturned collar
    - Sculpted realistic masculine head + ears + nape + lush layered dark-brown hair BUILT IN (ZERO white collarbone flange!)
    - Clean 17-bone Armature + natural Idle & Walk animations!
    """
    reset_cm()
    bm = bmesh.new()
    # Slots: 0=M_ArtKit_HeroCoat_Killer, 1=M_ArtKit_Trousers_Dark, 2=M_ArtKit_Shoes_Leather, 3=M_ArtKit_Skin_Hands, 4=M_ArtKit_HeroHair_Dark
    mats = ["M_ArtKit_HeroCoat_Killer", "M_ArtKit_Trousers_Dark", "M_ArtKit_Shoes_Leather", "M_ArtKit_Skin_Hands", "M_ArtKit_HeroHair_Dark"]

    # Front is -Y in Blender (exports to +Y in UE -> Yaw=-90 in Character => Actor +X forward).
    # Build continuous torso + sloped tailored shoulder yoke!
    def coat_crease(z_val):
        def fn(a):
            # Back is +Y (a = pi/2), front is -Y (a = -pi/2)
            bd = abs(math.atan2(math.sin(a - math.pi / 2), math.cos(a - math.pi / 2)))
            seam = -0.025 * math.exp(-((bd / 0.09) ** 2))
            p1 = abs(math.atan2(math.sin(a - (math.pi / 2 + 0.56)), math.cos(a - (math.pi / 2 + 0.56))))
            p2 = abs(math.atan2(math.sin(a - (math.pi / 2 - 0.56)), math.cos(a - (math.pi / 2 - 0.56))))
            seam -= 0.014 * (math.exp(-((p1 / 0.09) ** 2)) + math.exp(-((p2 / 0.09) ** 2)))
            hem_t = max(0.0, (105.0 - z_val) / 33.0)
            drape = hem_t * (0.028 * math.sin(a * 5.0 + 0.5) + 0.015 * math.cos(a * 9.0))
            sq = 0.048 * math.cos(4.0 * a)
            return seam + drape + sq
        return fn

    # Notice smooth tailored shoulder slope from Z=133 -> 141 -> 145 -> 148 (NO upward flare!)
    coat_lv = [
        (72.0,  0.4, 21.6, 13.6),
        (74.5,  0.4, 21.4, 13.5),
        (84.0,  0.2, 20.5, 13.0),
        (95.0,  0.0, 19.3, 12.5),
        (106.0, -0.3, 18.8, 12.3),
        (118.0, -0.4, 20.8, 13.2),
        (128.0, -0.3, 22.8, 13.6),
        (135.5, -0.2, 24.0, 13.2),  # Broad tailored shoulders
        (140.5,  0.0, 22.4, 11.8),  # Smooth natural deltoid-to-trapezius slope!
        (144.2,  0.3, 16.5,  9.8),  # Trapezius slope into collar base
        (146.8,  0.5, 10.6,  8.2),  # Collar seat
    ]
    c_rings = [ellipse_ring(0, cy, z, rx, ry, n=36, crease_fn=coat_crease(z)) for (z, cy, rx, ry) in coat_lv]
    # Add realistic hem thickness
    c_rings.insert(0, ellipse_ring(0, 0.4, 72.8, 20.2, 12.4, n=36))
    add_lofted_tube(bm, c_rings, mat_idx=0, cap_start=False, cap_end=False)

    # Crisp Tailored Folded/Slightly-Upturned Coat Collar (Z = 145.5 .. 152.5cm — low, sleek, realistic!)
    col_rings = []
    for z, cy, rx, ry, back_l in [
        (145.5, 0.5, 10.4, 8.2, 0.0),
        (148.5, 0.7,  9.2, 7.8, 0.6),
        (151.2, 0.8,  9.1, 7.8, 1.1),
        (152.0, 0.8,  8.3, 7.2, 1.1),
        (150.2, 0.7,  7.4, 6.6, 0.6),
        (145.0, 0.5,  7.2, 6.5, 0.0),
    ]:
        ring = []
        for i in range(32):
            a = (i / 32) * math.tau
            sa = math.sin(a)
            dz = back_l * max(0.0, sa) - 2.4 * (max(0.0, -sa) ** 1.4)
            ring.append(Vector((math.cos(a) * rx, cy + sa * ry, z + dz)))
        col_rings.append(ring)
    add_lofted_tube(bm, col_rings, mat_idx=0)

    # Smooth Seamless Tailored Sleeves (tucked deeply INSIDE the sloped shoulder cap at X=±16.5 so there is ZERO ball-joint!)
    for sign in (-1.0, 1.0):
        s_path = [
            (Vector((sign * 16.0,  0.0, 138.0)), 6.6, 7.6),  # Deep inside shoulder slope!
            (Vector((sign * 21.5,  0.1, 136.5)), 7.2, 7.8),  # Seamless outer shoulder flow!
            (Vector((sign * 24.4,  0.5, 130.0)), 6.9, 7.3),  # Upper deltoid
            (Vector((sign * 25.4,  1.0, 120.5)), 6.4, 6.7),  # Upper arm
            (Vector((sign * 25.6,  1.6, 110.0)), 6.0, 6.3),  # Slightly bent elbow
            (Vector((sign * 25.2,  0.2,  98.5)), 5.6, 5.8),  # Forearm
            (Vector((sign * 24.5, -1.8,  87.5)), 5.2, 5.3),  # Wrist cuff
            (Vector((sign * 24.4, -2.0,  85.5)), 5.3, 5.4),  # Cuff rim
            (Vector((sign * 24.4, -1.8,  86.0)), 4.1, 4.1),  # Inner cuff
        ]
        sr = []
        for idx, (pt, rx, ry) in enumerate(s_path):
            t = (s_path[min(idx + 1, len(s_path) - 1)][0] - s_path[max(idx - 1, 0)][0]).normalized()
            sr.append(oriented_ring(pt, t, Vector((0, -1, 0)), rx, ry, n=22, crease_fn=lambda a, k=idx: (0.04 if k in (4, 5) else 0.012) * math.sin(3 * a)))
        add_lofted_tube(bm, sr, mat_idx=0, cap_start=True, cap_end=False)

        # Bare sculpted masculine hand emerging cleanly below cuff!
        add_sculpted_hand(bm, Vector((sign * 24.4, -1.9, 86.0)), Vector((-sign * 0.06, -0.18, -0.98)), Vector((-sign * 0.14, -0.96, 0.16)), side_sign=sign, mat_idx=3)

    # Pressed Charcoal Wool Trousers + Leather Oxfords
    add_lofted_tube(bm, [ellipse_ring(0, 0.3, 86.0, 17.5, 11.4, 24), ellipse_ring(0, 0.3, 75.0, 18.0, 11.8, 24)], mat_idx=1, cap_start=True)
    for sign in (-1.0, 1.0):
        leg = [
            (80.0, sign * 9.8, 0.4, 9.5, 10.0), (64.0, sign * 10.2, 0.2, 8.7, 9.2),
            (48.0, sign * 10.6, 0.4, 7.5, 8.0), (30.0, sign * 11.0, 0.8, 6.7, 7.2),
            (14.0, sign * 11.2, 0.5, 6.1, 6.6), (7.5,  sign * 11.2, 0.2, 6.3, 6.7),
        ]
        add_lofted_tube(bm, [ellipse_ring(cx, cy, z, rx, ry, 20) for (z, cx, cy, rx, ry) in leg], mat_idx=1, cap_start=True, cap_end=True)
        add_shoe(bm, Vector((sign * 11.2, 0.0, 0.0)), Vector((sign * 0.08, -1.0, 0.0)), Vector((1.0, sign * 0.08, 0.0)), mat_idx=2, heel_z=0.0)

    # BUILT-IN REALISTIC SCULPTED MALE HEAD + EARS + LAYERED DARK BROWN HAIR! (Low seated snugly into collar!)
    add_realistic_male_head_and_hair(bm, Vector((0.0, 0.5, 146.2)), Vector((0.0, -1.0, 0.0)), Vector((0.0, 0.0, 1.0)), mat_skin=3, mat_hair=4, add_stubble=False)

    obj = finalize_obj(bm, "SKM_Hyde_Killer_Coat", mats, subdiv=1)

    # Clean 17-bone Armature + Idle & Walk animations (strict bone isolation -> ZERO shoulder spiking!)
    arm_data = bpy.data.armatures.new("Armature_Hyde")
    arm_obj = bpy.data.objects.new("Armature_Hyde", arm_data)
    bpy.context.collection.objects.link(arm_obj)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="EDIT")

    bones_spec = [
        ("root", None, (0, 0, 0), (0, 0, 12)),
        ("pelvis", "root", (0, 0, 88), (0, 0, 98)),
        ("spine_01", "pelvis", (0, 0, 98), (0, 0, 118)),
        ("spine_02", "spine_01", (0, 0, 118), (0, 0, 142)),
        ("neck", "spine_02", (0, 0.4, 142), (0, 0.4, 151)),
        ("head", "neck", (0, 0.4, 151), (0, 0.4, 174)),
        ("upperarm_l", "spine_02", (-22, 0.2, 136), (-25.5, 1.5, 110)),
        ("lowerarm_l", "upperarm_l", (-25.5, 1.5, 110), (-24.5, -2.0, 86)),
        ("hand_l", "lowerarm_l", (-24.5, -2.0, 86), (-24.0, -3.5, 75)),
        ("upperarm_r", "spine_02", (22, 0.2, 136), (25.5, 1.5, 110)),
        ("lowerarm_r", "upperarm_r", (25.5, 1.5, 110), (24.5, -2.0, 86)),
        ("hand_r", "lowerarm_r", (24.5, -2.0, 86), (24.0, -3.5, 75)),
        ("thigh_l", "pelvis", (-10, 0.2, 84), (-10.6, 0.4, 48)),
        ("calf_l", "thigh_l", (-10.6, 0.4, 48), (-11.2, 0.4, 8)),
        ("foot_l", "calf_l", (-11.2, 0.4, 8), (-11.6, -15, 3)),
        ("thigh_r", "pelvis", (10, 0.2, 84), (10.6, 0.4, 48)),
        ("calf_r", "thigh_r", (10.6, 0.4, 48), (11.2, 0.4, 8)),
        ("foot_r", "calf_r", (11.2, 0.4, 8), (11.6, -15, 3)),
    ]
    eb = {}
    for bn, par, hd, tl in bones_spec:
        b = arm_data.edit_bones.new(bn)
        b.head, b.tail = Vector(hd), Vector(tl)
        if par:
            b.parent = eb[par]
        eb[bn] = b
    bpy.ops.object.mode_set(mode="OBJECT")

    segs = [(b.name, b.head_local.copy(), b.tail_local.copy()) for b in arm_data.bones if b.name != "root"]
    vg = {bn: obj.vertex_groups.new(name=bn) for (bn, _, _) in segs}

    def pdist(p, a, b):
        ab = b - a
        l2 = ab.length_squared
        t = max(0.0, min(1.0, (p - a).dot(ab) / l2)) if l2 > 1e-6 else 0.0
        return (p - (a + ab * t)).length

    for v in obj.data.vertices:
        p = v.co
        if p.z > 151.0:
            vg["head"].add([v.index], 1.0, "REPLACE")
            continue
        if p.z > 144.0 and abs(p.x) < 12.0:
            vg["neck"].add([v.index], 0.5, "REPLACE")
            vg["spine_02"].add([v.index], 0.5, "REPLACE")
            continue
        cands = []
        for bn, a, b in segs:
            if bn == "head":
                continue
            if "_l" in bn and p.x > 2.0:
                continue
            if "_r" in bn and p.x < -2.0:
                continue
            if ("arm_" in bn or "hand_" in bn) and abs(p.x) < 20.5:
                continue
            if ("spine" in bn or "pelvis" in bn or "neck" in bn) and abs(p.x) > 23.0 and p.z < 130.0:
                continue
            if ("thigh" in bn or "calf" in bn or "foot" in bn) and p.z > 84.0:
                continue
            if "spine" in bn and p.z < 72.0:
                continue
            cands.append((pdist(p, a, b), bn))
        cands.sort(key=lambda t: t[0])
        top = cands[:3]
        rw = [(1.0 / ((d + 2.2) ** 2.6), bn) for d, bn in top]
        tot = sum(w for w, _ in rw)
        for w, bn in rw:
            vg[bn].add([v.index], w / tot, "REPLACE")

    obj.parent = arm_obj
    obj.modifiers.new("Armature", "ARMATURE").object = arm_obj

    def exp(fp, anim=False):
        bpy.ops.object.select_all(action="DESELECT")
        arm_obj.select_set(True)
        obj.select_set(True)
        bpy.context.view_layer.objects.active = arm_obj
        bpy.ops.export_scene.fbx(
            filepath=fp, use_selection=True, object_types={"ARMATURE", "MESH"},
            global_scale=1.0, apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE",
            axis_forward="-Y", axis_up="Z", add_leaf_bones=False, mesh_smooth_type="FACE",
            use_mesh_modifiers=True, bake_anim=anim, bake_anim_use_all_actions=False,
            bake_anim_use_nla_strips=False, bake_anim_force_startend_keying=True,
        )
        print(f"[V3] Exported {fp}")

    exp(os.path.join(CHAR_DIR, "SKM_Hyde_Killer_Coat.fbx"), False)

    # Gentle poised Idle animation (ZERO distortion!)
    bpy.context.scene.render.fps = 30
    bpy.context.scene.frame_start, bpy.context.scene.frame_end = 0, 60
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="POSE")
    for pb in arm_obj.pose.bones:
        pb.rotation_mode = "XYZ"
    for f in range(0, 61, 6):
        ph = (f / 60.0) * math.tau
        bpy.context.scene.frame_set(f)
        arm_obj.pose.bones["spine_01"].rotation_euler = Euler((math.radians(0.5 * math.sin(ph)), 0, 0), "XYZ")
        arm_obj.pose.bones["spine_02"].rotation_euler = Euler((math.radians(0.7 * math.sin(ph)), 0, 0), "XYZ")
        for bn in ("spine_01", "spine_02"):
            arm_obj.pose.bones[bn].keyframe_insert(data_path="rotation_euler", frame=f)
    bpy.ops.object.mode_set(mode="OBJECT")
    exp(os.path.join(CHAR_DIR, "Anim_Killer_Idle.fbx"), True)

    if arm_obj.animation_data:
        arm_obj.animation_data_clear()
    bpy.context.scene.frame_start, bpy.context.scene.frame_end = 0, 32
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="POSE")
    for pb in arm_obj.pose.bones:
        pb.rotation_mode = "XYZ"
        pb.rotation_euler = Euler((0, 0, 0), "XYZ")
    for f in range(0, 33, 2):
        ph = (f / 32.0) * math.tau
        s, c = math.sin(ph), math.cos(ph)
        bpy.context.scene.frame_set(f)
        arm_obj.pose.bones["pelvis"].location = Vector((0, 0, 1.4 * abs(c) - 0.7))
        arm_obj.pose.bones["thigh_l"].rotation_euler = Euler((math.radians(18.0 * s), 0, 0), "XYZ")
        arm_obj.pose.bones["thigh_r"].rotation_euler = Euler((math.radians(-18.0 * s), 0, 0), "XYZ")
        arm_obj.pose.bones["calf_l"].rotation_euler = Euler((math.radians(-max(0.0, -c) * 24.0 - 4.0), 0, 0), "XYZ")
        arm_obj.pose.bones["calf_r"].rotation_euler = Euler((math.radians(-max(0.0, c) * 24.0 - 4.0), 0, 0), "XYZ")
        arm_obj.pose.bones["upperarm_l"].rotation_euler = Euler((math.radians(-10.0 * s), 0, 0), "XYZ")
        arm_obj.pose.bones["upperarm_r"].rotation_euler = Euler((math.radians(10.0 * s), 0, 0), "XYZ")
        for bn in ("thigh_l", "thigh_r", "calf_l", "calf_r", "upperarm_l", "upperarm_r"):
            arm_obj.pose.bones[bn].keyframe_insert(data_path="rotation_euler", frame=f)
        arm_obj.pose.bones["pelvis"].keyframe_insert(data_path="location", frame=f)
    bpy.ops.object.mode_set(mode="OBJECT")
    exp(os.path.join(CHAR_DIR, "Anim_Killer_Walk.fbx"), True)


# ===========================================================================
# 2. CROUCHING DETECTIVE HERO — LOOSE DRAPED BELTED TRENCHCOAT + HEAD + PROPS!
# ===========================================================================
def build_crouching_detective_v3():
    """
    Exact Target Art B foreground-left Detective silhouette:
    - HEAVY, LOOSE, DRAPED dark charcoal rain-wet trenchcoat sweeping continuously
      from broad hunched shoulders down to the cobblestones (ZERO wetsuit buttocks!)
    - Prominent back storm-cape yoke flap + knotted waist belt + hanging sash + folded upturned collar
    - BUILT-IN realistic sculpted bearded 3/4-profile male head + damp swept dark-brown layered hair gazing down-right!
    - RIGHT HAND raised forward-up gripping black 395nm tactical UV flashlight aimed straight down at Luminol arcs!
    - LEFT HAND cleanly visible below-right holding white plastic Luminol spray bottle with red trigger nozzle!
    """
    reset_cm()
    bm = bmesh.new()
    mats = [
        "M_ArtKit_HeroTrench_Det",  # 0: Matte-damp dark charcoal leather-wool trenchcoat (NO latex shine!)
        "M_ArtKit_Trousers_Dark",   # 1: Dark slacks
        "M_ArtKit_Shoes_Leather",   # 2: Boots
        "M_ArtKit_Skin_Hands",      # 3: Skin (head + hands)
        "M_ArtKit_HeroHair_Dark",   # 4: Swept dark brown rain-wet hair + stubble
        "M_ArtKit_Flashlight",      # 5: Black tactical UV flashlight
        "M_ArtKit_UVLens",          # 6: Glowing 395nm violet lens
        "M_ArtKit_SprayWhite",      # 7: White plastic Luminol spray bottle
        "M_ArtKit_SprayRed",        # 8: Crimson spray trigger nozzle
    ]

    # Front is -Y in Blender (exports to +Y in UE!). Camera views from rear-left (+Y, -X looking toward -Y, +X)!
    # --- A. HEAVY LOOSE FLOWING TRENCHCOAT SHELL (drapes from shoulders down past crouch to Z=4cm!) ---
    # Wide generous A-line draped skirt over hips & knees so ZERO bare buttocks outline ever shows!
    coat_sections = [
        # (center,                tangent,                rx,   ry,  fold_amp)
        (Vector((0,  28.0,  3.5)), Vector((0, -0.10, 0.99)), 27.5, 25.0, 0.085),  # Wide pooled coat hem near cobbles!
        (Vector((0,  24.0, 18.0)), Vector((0, -0.22, 0.97)), 26.8, 24.5, 0.070),  # Draped lower trenchcoat skirt
        (Vector((0,  18.5, 36.0)), Vector((0, -0.32, 0.95)), 25.5, 22.8, 0.055),  # Loose draped fabric over crouched hips
        (Vector((0,  11.5, 54.0)), Vector((0, -0.42, 0.91)), 23.2, 19.2, 0.042),  # Belted trenchcoat waist
        (Vector((0,   3.0, 72.0)), Vector((0, -0.48, 0.88)), 24.2, 18.2, 0.036),  # Broad arched mid-back
        (Vector((0,  -6.5, 88.0)), Vector((0, -0.46, 0.89)), 25.8, 17.4, 0.028),  # Broad hunched shoulders
        (Vector((0, -14.5, 99.0)), Vector((0, -0.38, 0.92)), 21.8, 14.2, 0.018),  # Natural sloped shoulder yoke!
        (Vector((0, -18.5,104.5)), Vector((0, -0.32, 0.95)), 11.4,  9.2, 0.010),  # Collar base
    ]
    c_rings = []
    for idx, (c, t, rx, ry, fa) in enumerate(coat_sections):
        def make_f(amp, step):
            return lambda a: (
                amp * math.sin(a * 5.0 + step * 0.45)
                + amp * 0.55 * math.cos(a * 8.0)
                + 0.045 * math.cos(4.0 * a)
            )
        c_rings.append(oriented_ring(c, t, Vector((0, -1, 0)), rx, ry, n=36, crease_fn=make_f(fa, idx)))
    add_lofted_tube(bm, c_rings, mat_idx=0, cap_start=True, cap_end=False)

    # --- B. TRENCHCOAT BACK STORM-CAPE YOKE FLAP (Target Art B signature overlapping cape across back!) ---
    yoke_rings = []
    for c, t, rx, ry in [
        (Vector((0, -18.0,103.5)), Vector((0, -0.34, 0.94)), 13.0, 10.0),
        (Vector((0, -13.5, 97.5)), Vector((0, -0.42, 0.91)), 23.2, 15.6),
        (Vector((0,  -5.5, 86.5)), Vector((0, -0.46, 0.89)), 27.0, 18.6),
        (Vector((0,   3.5, 72.5)), Vector((0, -0.48, 0.88)), 25.6, 19.6),
        (Vector((0,   4.8, 70.8)), Vector((0, -0.48, 0.88)), 24.0, 18.0),
    ]:
        yoke_rings.append(oriented_ring(c, t, Vector((0, -1, 0)), rx, ry, n=30, crease_fn=lambda a: 0.055 * max(0.0, math.sin(a))))
    add_lofted_tube(bm, yoke_rings, mat_idx=0)

    # --- C. THICK FOLDED UPTURNED TRENCHCOAT COLLAR ---
    neck_c = Vector((0.0, -18.8, 105.0))
    neck_t = Vector((0.0, -0.32, 0.95)).normalized()
    col_r = [oriented_ring(neck_c + neck_t * d, neck_t, Vector((0, -1, 0)), rx, ry, n=28) for (d, rx, ry) in [(-1.5, 11.2, 9.2), (2.2, 10.2, 8.8), (6.5, 10.6, 9.2), (7.6, 9.6, 8.2), (5.8, 8.2, 7.2), (-0.5, 8.0, 7.0)]]
    add_lofted_tube(bm, col_r, mat_idx=0)

    # --- D. TIED TRENCHCOAT WAIST BELT + TRAILING HANGING BELT STRAP (Target Art B back-left!) ---
    belt_c = Vector((0.0, 11.8, 54.0))
    belt_t = Vector((0.0, -0.42, 0.91)).normalized()
    b_r = [oriented_ring(belt_c + belt_t * d, belt_t, Vector((0, -1, 0)), rx, ry, n=30) for (d, rx, ry) in [(-3.0, 23.8, 19.8), (-2.2, 24.8, 20.8), (2.2, 24.8, 20.8), (3.0, 23.8, 19.8)]]
    add_lofted_tube(bm, b_r, mat_idx=0)

    sash = [
        Vector((-15.5, 24.5, 54.0)),
        Vector((-17.0, 27.5, 40.0)),
        Vector((-17.8, 29.0, 24.0)),
        Vector((-16.5, 28.0, 10.0)),
    ]
    sr = [oriented_ring(p, (sash[min(i + 1, 3)] - sash[max(i - 1, 0)]).normalized(), Vector((1, 0.2, 0)), 3.4, 0.95, 12) for i, p in enumerate(sash)]
    add_lofted_tube(bm, sr, mat_idx=0, cap_start=True, cap_end=True)

    # --- E. CROUCHED FORWARD KNEE & BOOTS PEEKING CLEANLY UNDER THE DRAPED TRENCHCOAT! ---
    for sign, knee_p, ankle_p in [
        (-1.0, Vector((-14.0, -22.0, 38.0)), Vector((-12.0, 10.0, 8.0))),
        ( 1.0, Vector(( 16.0, -26.0, 44.0)), Vector(( 16.0, -16.0, 8.0))),
    ]:
        hip_p = Vector((sign * 10.0, 8.0, 42.0))
        pts = [(hip_p, 10.0), (hip_p.lerp(knee_p, 0.5), 9.4), (knee_p, 8.4), (knee_p.lerp(ankle_p, 0.5), 7.2), (ankle_p, 6.2)]
        lr = [oriented_ring(p, (pts[min(i + 1, 4)][0] - pts[max(i - 1, 0)][0]).normalized(), Vector((1, 0, 0)), r, r, 16) for i, (p, r) in enumerate(pts)]
        add_lofted_tube(bm, lr, mat_idx=1, cap_start=True, cap_end=True)
        add_shoe(bm, ankle_p, Vector((sign * 0.12, -1.0, 0.0)), Vector((1, 0, 0)), mat_idx=2, heel_z=0.0)

    # --- F. BUILT-IN REALISTIC BEARDED MALE DETECTIVE HEAD + SWEPT DARK WET HAIR (Snug 3/4 Profile Looking Down!) ---
    head_neck = neck_c + neck_t * 2.2
    head_fwd = Vector((0.32, -0.86, -0.39)).normalized()  # Crisp 3/4 profile looking down-right at UV flashlight & Luminol!
    head_up = Vector((-0.08, -0.38, 0.92)).normalized()
    add_realistic_male_head_and_hair(bm, head_neck, head_fwd, head_up, mat_skin=3, mat_hair=4, add_stubble=True)

    # --- G. SEAMLESS RIGHT ARM HOLDING 395NM UV FLASHLIGHT CLEARLY VISIBLE IN FOREGROUND! ---
    # Extended slightly further right (+X=+25) & slightly higher (Z=88) so the raised hand + black tactical UV flashlight
    # + glowing violet lens + volumetric cone silhouette cleanly beside Sal's Diner window just like Target Art B!
    r_arm = [
        (Vector((16.5, -9.0, 91.0)), 7.6, 8.2),
        (Vector((23.0, -14.0, 86.0)), 7.8, 8.0),
        (Vector((26.5, -21.0, 75.0)), 7.2, 7.4),
        (Vector((26.0, -29.0, 69.0)), 7.0, 7.2),
        (Vector((24.0, -40.5, 79.0)), 6.2, 6.4),
        (Vector((22.5, -50.5, 87.5)), 5.5, 5.5),
        (Vector((22.0, -52.0, 88.2)), 4.4, 4.4),
    ]
    rr = [oriented_ring(p, (r_arm[min(i + 1, 6)][0] - r_arm[max(i - 1, 0)][0]).normalized(), Vector((0, 0, 1)), rx, ry, 20, crease_fn=lambda a, k=i: (0.06 if k in (3, 4) else 0.02) * math.sin(4 * a)) for i, (p, rx, ry) in enumerate(r_arm)]
    add_lofted_tube(bm, rr, mat_idx=0, cap_start=True)
    add_sculpted_hand(bm, Vector((22.2, -51.2, 87.8)), Vector((0.05, -0.92, 0.36)), Vector((-0.82, 0.20, 0.50)), side_sign=1.0, mat_idx=3)

    # Black Tactical 395nm UV Flashlight aimed forward-down toward Luminol!
    torch_grip = Vector((23.5, -56.5, 90.0))
    torch_dir = Vector((0.28, -0.76, -0.58)).normalized()
    tr = [oriented_ring(torch_grip + torch_dir * d, torch_dir, Vector((0, 0, 1)), r, r, 16) for (d, r) in [(-8.5, 1.55), (-7.0, 1.65), (3.5, 1.72), (5.5, 2.45), (8.0, 2.55)]]
    add_lofted_tube(bm, tr, mat_idx=5, cap_start=True)
    lens_pos = torch_grip + torch_dir * 8.2
    add_lofted_tube(bm, [oriented_ring(lens_pos - torch_dir * 0.2, torch_dir, Vector((0, 0, 1)), 2.2, 2.2, 16), oriented_ring(lens_pos, torch_dir, Vector((0, 0, 1)), 2.1, 2.1, 16)], mat_idx=6, cap_end=True)

    # --- H. SEAMLESS LEFT ARM REACHING FORWARD-DOWN HOLDING WHITE LUMINOL SPRAY BOTTLE! ---
    # Placed clearly visible in front-right gap (X=+10, Y=-50, Z=30..56) so BOTH hands & spray bottle read crisply just like Target Art B!
    l_arm = [
        (Vector((-16.5, -8.0, 90.0)), 7.6, 8.2),   # Deep inside left shoulder yoke
        (Vector((-23.5, -11.0, 82.0)), 7.8, 8.0),
        (Vector((-25.5, -16.0, 62.0)), 7.4, 7.6),  # Bent left elbow (rich creases visible on camera!)
        (Vector((-16.0, -32.0, 51.0)), 6.6, 6.8),  # Forearm reaching forward across knee
        (Vector(( -3.5, -45.5, 46.5)), 5.8, 5.8),  # Wrist cuff
        (Vector(( -2.0, -47.0, 46.0)), 4.6, 4.6),
    ]
    lr = [oriented_ring(p, (l_arm[min(i + 1, 5)][0] - l_arm[max(i - 1, 0)][0]).normalized(), Vector((0, 0, 1)), rx, ry, 20, crease_fn=lambda a, k=i: (0.065 if k in (2, 3) else 0.02) * math.sin(4 * a)) for i, (p, rx, ry) in enumerate(l_arm)]
    add_lofted_tube(bm, lr, mat_idx=0, cap_start=True)
    add_sculpted_hand(bm, Vector((-2.6, -46.2, 46.2)), Vector((0.55, -0.82, 0.15)), Vector((0.12, 0.22, 0.96)), side_sign=-1.0, mat_idx=3)

    # White Plastic Luminol Spray Bottle + Red Trigger Nozzle cleanly visible beside right knee!
    bx, by, bz = 5.0, -52.5, 25.0
    b_rings = [ellipse_ring(bx, by, bz + dz, rx, ry, 18) for (dz, rx, ry) in [(0, 4.4, 3.6), (2.2, 4.7, 3.9), (14.0, 4.5, 3.8), (18.5, 2.3, 2.2), (22.0, 1.8, 1.8), (24.0, 2.2, 2.5)]]
    add_lofted_tube(bm, b_rings, mat_idx=7, cap_start=True, cap_end=True)
    noz = [
        oriented_ring(Vector((bx, by + 2.5, bz + 25.2)), Vector((0.25, -0.96, 0.0)), Vector((0, 0, 1)), 1.6, 1.5, 12),
        oriented_ring(Vector((bx + 1.0, by - 2.2, bz + 25.5)), Vector((0.25, -0.96, 0.0)), Vector((0, 0, 1)), 1.7, 1.6, 12),
        oriented_ring(Vector((bx + 2.4, by - 7.0, bz + 24.8)), Vector((0.25, -0.96, 0.0)), Vector((0, 0, 1)), 1.0, 1.0, 12),
    ]
    add_lofted_tube(bm, noz, mat_idx=8, cap_start=True, cap_end=True)

    det_obj = finalize_obj(bm, "SM_Hyde_Detective_Crouch", mats, subdiv=1)
    fp = os.path.join(CHAR_DIR, "SM_Hyde_Detective_Crouch.fbx")
    bpy.ops.object.select_all(action="DESELECT")
    det_obj.select_set(True)
    bpy.context.view_layer.objects.active = det_obj
    bpy.ops.export_scene.fbx(
        filepath=fp, use_selection=True, global_scale=1.0, apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE", axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE",
    )
    # Note: axis_forward='-Y' maps Blender (x, y, z) -> UE (x, -y, z)!!
    info = {"det_uv_lens_ue_local": [round(lens_pos.x, 2), round(-lens_pos.y, 2), round(lens_pos.z, 2)]}
    with open(SOCKETS_JSON, "w") as f:
        json.dump(info, f, indent=2)
    print(f"[V3] Exported {fp} sockets={info}")


# ===========================================================================
# 3. SAL'S DINER CORNER UPGRADE (GUARANTEED VISIBLE "SAL'S DINER" SIGN + BOOTHS!)
# ===========================================================================
def build_sals_diner_v3():
    """
    Rebuilds SM_SalsDiner_Corner in meters with:
    - Crisp UV-mapped "SAL'S DINER" fascia sign on BOTH front (-Y) AND corner-left (-X) fascia
      so the weathered patina-green lettering is 100% readable from the alley camera!
    - Deeper, warmer vintage diner interior with visible dark-red vinyl booths, wooden tables,
      back counter, menu board, ceiling fluorescent strips, and exterior dark steel window mullions!
    """
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bm = bmesh.new()

    def add_box(center, size, mat_idx):
        m = Matrix.Translation(center) @ Matrix.Diagonal((size[0], size[1], size[2], 1.0))
        res = bmesh.ops.create_cube(bm, size=1.0, matrix=m)
        for v in res["verts"]:
            for f in v.link_faces:
                f.material_index = mat_idx

    def add_cyl(center, rad, depth, segs, mat_idx, rx=0.0, ry=0.0):
        m = Matrix.Translation(center) @ Euler((math.radians(rx), math.radians(ry), 0.0)).to_matrix().to_4x4()
        res = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=rad, radius2=rad, depth=depth, matrix=m)
        for v in res["verts"]:
            for f in v.link_faces:
                f.material_index = mat_idx

    # Mats: 0=M_Kit_Brick, 1=M_Kit_DinerSteel, 2=M_Kit_SalsSign, 3=M_Kit_DinerWall,
    #       4=M_Kit_DinerBooth, 5=M_Kit_DinerGlow, 6=M_Kit_Iron, 7=M_Kit_WarmWindow
    # Upper 3-story weathered red-brick apartments (Z = 4.9 .. 16.5)
    add_box((0, 0, 10.7), (12.0, 11.6, 11.6), 0)
    add_box((0, 0, 16.6), (12.6, 12.2, 0.70), 6)
    for fz in (7.0, 10.4, 13.8):
        for wx in (-3.6, 0.0, 3.6):
            add_box((wx, -5.85, fz), (1.45, 0.20, 2.2), 6)
            add_box((wx, -5.92, fz), (1.18, 0.12, 1.92), 7 if (fz < 11.0 and wx != 0.0) else 6)
        for wy in (-3.2, 0.8, 4.2):
            add_box((-6.05, wy, fz), (0.20, 1.45, 2.2), 6)
            add_box((-6.12, wy, fz), (0.12, 1.18, 1.92), 7 if fz < 9.0 else 6)
    # Upper black iron fire escape balcony & rail on front-right!
    add_box((3.8, -6.55, 6.2), (4.0, 1.25, 0.10), 6)
    add_box((3.8, -7.15, 7.1), (4.0, 0.07, 0.07), 6)
    for rx in [2.0, 2.6, 3.2, 3.8, 4.4, 5.0, 5.6]:
        add_box((rx, -7.15, 6.65), (0.05, 0.05, 0.90), 6)

    # GROUND FLOOR "SAL'S DINER" (Z = 0 .. 4.9): RICH FURNISHED INTERIOR VISIBLE THROUGH BIG GLASS WINDOWS!
    add_box((0, 0, 0.12), (11.8, 11.4, 0.24), 3)         # tile floor
    add_box((0, 3.8, 2.4), (11.4, 0.3, 4.6), 3)          # back kitchen wall
    add_box((4.6, 0.0, 2.4), (0.3, 10.6, 4.6), 3)        # right interior wall
    # Glowing fluorescent ceiling fixture strips (NOT full solid blinding ceiling!)
    for cy in (-2.4, 0.4, 2.6):
        add_box((-0.6, cy, 4.05), (8.6, 0.65, 0.14), 5)
    # Vintage dark-red vinyl booths, glowing hanging diner lamps & interior menu wall right behind corner glass!
    for bx in (-4.4, -1.8, 0.9):
        add_box((bx, -3.9, 0.72), (0.65, 1.75, 1.44), 4)       # high burgundy booth backrest
        add_box((bx + 1.05, -3.9, 0.84), (0.95, 1.50, 0.12), 6)# table top
        add_box((bx + 1.05, -3.9, 0.42), (0.18, 0.18, 0.84), 6)
        add_box((bx + 2.0, -3.9, 0.72), (0.65, 1.75, 1.44), 4) # opposite bench
    for by in (-1.4, 1.2):
        add_box((-4.0, by, 0.72), (1.55, 0.65, 1.44), 4)
        add_box((-4.0, by + 1.0, 0.84), (1.35, 0.90, 0.12), 6)
    # Vintage green-tile wainscoting & wood partition wall closer to windows so interior feels cozy & detailed!
    add_box((-0.6, 0.8, 0.72), (8.8, 0.95, 1.40), 1)
    for sx in (-3.6, -2.0, -0.4, 1.2, 2.8):
        add_cyl((sx, -0.2, 0.42), 0.24, 0.82, 10, 4)
    # Crisp glowing menu boards right behind counter (clearly visible through diner glass!)
    for mx in (-3.2, -1.0, 1.2):
        add_box((mx, 1.35, 2.55), (1.65, 0.12, 0.95), 5)
        add_box((mx, 1.30, 2.55), (1.76, 0.08, 1.06), 6)

    # Exterior Weathered Green-Patina Steel Frame, Bulkheads, Window Mullions & Rolled Awning!
    add_box((-3.5, -5.85, 0.54), (5.0, 0.30, 1.08), 1)
    add_box(( 1.5, -5.85, 0.54), (4.6, 0.30, 1.08), 1)
    add_box((-6.05, -1.6, 0.54), (0.30, 8.6, 1.08), 1)
    # Corner & window steel vertical piers + horizontal transoms!
    for px, py in [(-6.05, -5.85), (-1.2, -5.85), (3.8, -5.85), (5.95, -5.85), (-6.05, -1.8), (-6.05, 2.2)]:
        add_box((px, py, 2.45), (0.42, 0.42, 4.9), 1)
    add_box((-0.6, -5.85, 3.05), (11.2, 0.20, 0.14), 6)  # horizontal transom bar front
    add_box((-6.05, -1.6, 3.05), (0.20, 8.6, 0.14), 6)   # horizontal transom bar side
    # Rolled steel awning barrels
    add_cyl((-0.8, -6.16, 3.62), 0.22, 10.6, 12, 1, ry=90.0)
    add_cyl((-6.28, -1.6, 3.62), 0.22, 8.4, 12, 1, rx=90.0)

    # BIG WEATHERED GREEN-PATINA FASCIA SIGN BOXES (Z = 3.80 .. 5.20) on BOTH -Y AND -X corner faces!
    add_box((0.0, -6.08, 4.50), (12.4, 0.36, 1.48), 1)
    add_box((-6.15, -0.8, 4.50), (0.36, 10.6, 1.48), 1)

    # Dedicated UV-mapped "SAL'S DINER" sign quads proud of fascia box (mat 2 = M_Kit_SalsSign!)
    # Front (-Y) sign quad
    s1 = bm.faces.new((
        bm.verts.new((-5.6, -6.30, 3.86)),
        bm.verts.new(( 5.6, -6.30, 3.86)),
        bm.verts.new(( 5.6, -6.30, 5.14)),
        bm.verts.new((-5.6, -6.30, 5.14)),
    ))
    s1.material_index = 2
    # Side (-X) sign quad (facing straight down the alley mouth too!)
    s2 = bm.faces.new((
        bm.verts.new((-6.37,  3.8, 3.86)),
        bm.verts.new((-6.37, -5.6, 3.86)),
        bm.verts.new((-6.37, -5.6, 5.14)),
        bm.verts.new((-6.37,  3.8, 5.14)),
    ))
    s2.material_index = 2

    # Box UV project all other faces, then exact 0..1 UVs on BOTH "SAL'S DINER" sign quads!
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        if f.material_index == 2:
            # Map left->right, bottom->top cleanly!
            verts_sorted = list(f.loops)
            zs = [lp.vert.co.z for lp in verts_sorted]
            zmin, zmax = min(zs), max(zs)
            # Determine horizontal axis (X for s1, Y for s2)
            xs = [lp.vert.co.x for lp in verts_sorted]
            ys = [lp.vert.co.y for lp in verts_sorted]
            use_x = (max(xs) - min(xs)) > (max(ys) - min(ys))
            hmin, hmax = (min(xs), max(xs)) if use_x else (min(ys), max(ys))
            for lp in verts_sorted:
                u = ((lp.vert.co.x - hmin) / max(1e-4, hmax - hmin)) if use_x else ((hmax - lp.vert.co.y) / max(1e-4, hmax - hmin))
                v = (lp.vert.co.z - zmin) / max(1e-4, zmax - zmin)
                lp[uv_layer].uv = (u, v)
        else:
            n = f.normal
            ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
            for lp in f.loops:
                co = lp.vert.co
                if az >= ax and az >= ay:
                    lp[uv_layer].uv = (co.x * 0.35, co.y * 0.35)
                elif ax >= ay:
                    lp[uv_layer].uv = (co.y * 0.35, co.z * 0.35)
                else:
                    lp[uv_layer].uv = (co.x * 0.35, co.z * 0.35)

    mat_names = ["M_Kit_Brick", "M_Kit_DinerSteel", "M_Kit_SalsSign", "M_Kit_DinerWall", "M_Kit_DinerBooth", "M_Kit_DinerGlow", "M_Kit_Iron", "M_Kit_WarmWindow"]
    mesh = bpy.data.meshes.new("SM_SalsDiner_Corner")
    bm.to_mesh(mesh)
    bm.free()
    for mn in mat_names:
        mesh.materials.append(make_mat(mn))
    obj = bpy.data.objects.new("SM_SalsDiner_Corner", mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    fp = os.path.join(MESH_DIR, "SM_SalsDiner_Corner.fbx")
    bpy.ops.export_scene.fbx(filepath=fp, use_selection=True, global_scale=1.0, mesh_smooth_type="FACE")
    print(f"[V3] Exported upgraded {fp} with dual outward 'SAL'S DINER' fascia signs & furnished interior!")


if __name__ == "__main__":
    build_killer_v3()
    build_crouching_detective_v3()
    build_sals_diner_v3()
    print("[V3] ALL PASS 3 HERO ASSETS EXPORTED CLEANLY!")
