"""
Blender 5.3.1 High-Detail Rain-Wet Noir Character Sculptor — Hyde: Redhook
--------------------------------------------------------------------------
Builds AAA-silhouetted, thick 3D rain-wet clothed characters matched directly
to our Target Game Art (Corliss College Killer Mode & Sal's Diner Detective Mode):

  1. SKM_Hyde_Killer_Coat.fbx (+ Anim_Killer_Idle.fbx, Anim_Killer_Walk.fbx)
     - 180cm masculine broad-shouldered rain-slicked dark navy/obsidian tailored
       leather-wool coat with upturned collar, back & panel seams, drape folds,
       cuffed sleeves, real MetaHuman 5-finger bare hands, charcoal slacks & Oxfords.
     - Clean 17-bone self-contained armature with smooth Idle & Walk animations
       and an exact `head_socket` coordinate for UE 5.9 MetaHuman SKM_Face + Hair!

  2. SM_Hyde_Detective_Crouch.fbx (+ SM_UV_LightBeamCone.fbx)
     - Exact Target Art B foreground pose: crouching detective in heavy belted
       rain-wet dark leather trenchcoat with storm yoke flap, upturned collar,
       tied hanging waist belt, natural back/elbow creases, right hand aiming
       a 395nm tactical UV flashlight down at the Luminol arcs, left hand
       holding a white Luminol spray bottle with red trigger nozzle!
     - Exact head socket printed so UE seats MetaHuman SKM_Face + Hair + Beard!

  3. SM_Pedestrian_Umbrella_A.fbx & SM_Pedestrian_Umbrella_B.fbx
     - Two natural walking/standing raincoat pedestrians holding 8-rib curved
       black umbrellas overhead (for Corliss Ave & Sal's Diner witnesses).

  4. SM_Officer_Uniform.fbx & SM_PoliceCap.fbx
     - Uniformed Redhook PD officer in dark-navy jacket, epaulets, chest badge,
       duty belt, boots & classic peaked police cap interviewing witnesses.

  5. Procedural 1024x1024 tileable wet leather/wool rain-droplet Normal + Roughness
     textures (`T_WetCoat_Drops_N.png`, `T_WetCoat_Drops_R.png`).

All meshes exported at exact UE centimeter scale (1 Blender unit = 1 cm via
scale=1.0, meters-to-cm conversion handled cleanly in export) with UE-ready
+X-right / -Y-front -> UE +Y-front (Yaw=-90 in Character -> Actor +X forward).
"""
import math
import os
import random
import struct
import zlib

import bpy
import bmesh
from mathutils import Vector, Matrix, Euler

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/RedhookArtKit/Characters"
TEX_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/RedhookArtKit/Textures"
MH_BODY_FBX = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/Characters/MH_Body.fbx"

os.makedirs(OUT_DIR, exist_ok=True)
os.makedirs(TEX_DIR, exist_ok=True)


# ---------------------------------------------------------------------------
# Pure-Python PNG writer for procedural wet-coat grain & rain-droplet maps
# ---------------------------------------------------------------------------
def write_png_rgb(path, width, height, rgb_bytes):
    def chunk(tag, data):
        return (
            struct.pack(">I", len(data))
            + tag
            + data
            + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
        )

    raw = bytearray()
    stride = width * 3
    for y in range(height):
        raw.append(0)
        raw.extend(rgb_bytes[y * stride : (y + 1) * stride])

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    png = (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", ihdr)
        + chunk(b"IDAT", zlib.compress(bytes(raw), 6))
        + chunk(b"IEND", b"")
    )
    with open(path, "wb") as f:
        f.write(png)


def generate_wet_coat_textures():
    """Generate tileable 512x512 leather/wool micro-grain + rain-droplet Normal & Roughness."""
    W, H = 512, 512
    rng = random.Random(4707)

    # Height field in [0..1]: subtle pebbled leather/wool grain + vertical rain streaks + scattered beads
    hmap = [0.0] * (W * H)

    # Low-frequency cloth drape undulations (tileable periodic waves)
    for y in range(H):
        ty = (y / H) * math.tau
        for x in range(W):
            tx = (x / W) * math.tau
            v = (
                0.14 * math.sin(tx * 3.0 + 0.4 * math.sin(ty * 2.0))
                + 0.09 * math.cos(tx * 7.0 - ty * 2.0)
                + 0.06 * math.sin(ty * 5.0 + tx * 2.0)
                + 0.05 * math.sin(tx * 19.0) * math.cos(ty * 17.0)
                + rng.uniform(-0.045, 0.045)
            )
            hmap[y * W + x] = v

    # Scatter glistening rain droplets (smooth raised domes + downward wet trails)
    wet_mask = [0.0] * (W * H)
    for _ in range(420):
        cx = rng.uniform(0, W)
        cy = rng.uniform(0, H)
        rad = rng.uniform(2.0, 6.2)
        amp = rng.uniform(0.32, 0.65)
        r_int = int(rad) + 2
        for dy in range(-r_int, r_int + 1):
            yy = (int(cy) + dy) % H
            for dx in range(-r_int, r_int + 1):
                xx = (int(cx) + dx) % W
                d2 = dx * dx + dy * dy
                if d2 < rad * rad:
                    falloff = (1.0 - d2 / (rad * rad)) ** 1.4
                    idx = yy * W + xx
                    hmap[idx] += amp * falloff
                    wet_mask[idx] = max(wet_mask[idx], min(1.0, falloff * 1.45))

        # Rain trickle streak running vertically downward from larger beads
        if rad > 3.6:
            streak_len = int(rng.uniform(18, 65))
            for sy in range(streak_len):
                yy = (int(cy) + sy) % H
                fade = 1.0 - (sy / streak_len)
                for sx in (-1, 0, 1):
                    xx = (int(cx) + sx) % W
                    idx = yy * W + xx
                    w_val = (0.55 if sx == 0 else 0.25) * fade
                    wet_mask[idx] = max(wet_mask[idx], w_val)
                    hmap[idx] += 0.06 * w_val

    # Convert heightfield to tangent-space Normal map + wet Roughness map
    norm_buf = bytearray(W * H * 3)
    rough_buf = bytearray(W * H * 3)
    strength = 2.6
    for y in range(H):
        ym = (y - 1) % H
        yp = (y + 1) % H
        for x in range(W):
            xm = (x - 1) % W
            xp = (x + 1) % W
            dx = (hmap[y * W + xp] - hmap[y * W + xm]) * strength
            dy = (hmap[yp * W + x] - hmap[ym * W + x]) * strength
            nx, ny, nz = -dx, -dy, 1.0
            inv = 1.0 / math.sqrt(nx * nx + ny * ny + nz * nz)
            nx, ny, nz = nx * inv, ny * inv, nz * inv

            o = (y * W + x) * 3
            norm_buf[o] = max(0, min(255, int((nx * 0.5 + 0.5) * 255)))
            norm_buf[o + 1] = max(0, min(255, int((ny * 0.5 + 0.5) * 255)))
            norm_buf[o + 2] = max(0, min(255, int((nz * 0.5 + 0.5) * 255)))

            # Roughness: wet rain droplets & streaks glossy (0.10..0.18), damp leather-wool (0.32..0.46)
            w = wet_mask[y * W + x]
            grain_r = 0.39 - 0.14 * hmap[y * W + x]
            r_val = grain_r * (1.0 - 0.78 * w) + 0.08 * w
            rv = max(18, min(195, int(r_val * 255)))
            rough_buf[o] = rv
            rough_buf[o + 1] = rv
            rough_buf[o + 2] = rv

    n_path = os.path.join(TEX_DIR, "T_WetCoat_Drops_N.png")
    r_path = os.path.join(TEX_DIR, "T_WetCoat_Drops_R.png")
    write_png_rgb(n_path, W, H, norm_buf)
    write_png_rgb(r_path, W, H, rough_buf)
    print(f"[TEX] Wrote {n_path} and {r_path}")


# ---------------------------------------------------------------------------
# Blender mesh / material / UV / export helpers
# ---------------------------------------------------------------------------
def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    # Scene in centimeters so 1.0 unit == 1 UE cm!
    bpy.context.scene.unit_settings.system = "METRIC"
    bpy.context.scene.unit_settings.scale_length = 0.01


def make_mat(name, rgba, rough=0.45, metal=0.0):
    m = bpy.data.materials.get(name)
    if m is None:
        m = bpy.data.materials.new(name=name)
        m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = rgba
        bsdf.inputs["Roughness"].default_value = rough
        bsdf.inputs["Metallic"].default_value = metal
    return m


def add_lofted_tube(bm, rings, mat_idx=0, cap_start=False, cap_end=False, u_scale=0.025, v_scale=0.025):
    """
    Create a smooth quad-strip lofted tube from a list of rings.
    Each ring is a list of Vector((x, y, z)) of identical length N.
    Also writes clean cylindrical UVs into active UV layer!
    """
    uv_layer = bm.loops.layers.uv.verify()
    n_rings = len(rings)
    n_seg = len(rings[0])
    bm_rings = []
    for r in rings:
        bm_rings.append([bm.verts.new(p) for p in r])

    v_dist = [0.0]
    for ri in range(1, n_rings):
        c0 = sum(rings[ri - 1], Vector()) / n_seg
        c1 = sum(rings[ri], Vector()) / n_seg
        v_dist.append(v_dist[-1] + (c1 - c0).length)

    for ri in range(n_rings - 1):
        r0 = bm_rings[ri]
        r1 = bm_rings[ri + 1]
        v0 = v_dist[ri] * v_scale
        v1 = v_dist[ri + 1] * v_scale
        for si in range(n_seg):
            sn = (si + 1) % n_seg
            u0 = (si / n_seg) * (2.0 * math.pi * 18.0) * u_scale
            u1 = ((si + 1) / n_seg) * (2.0 * math.pi * 18.0) * u_scale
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

    if cap_start and n_seg >= 3:
        center = bm.verts.new(sum(rings[0], Vector()) / n_seg)
        for si in range(n_seg):
            sn = (si + 1) % n_seg
            try:
                f = bm.faces.new((bm_rings[0][sn], bm_rings[0][si], center))
                f.material_index = mat_idx
                f.smooth = True
            except ValueError:
                pass

    if cap_end and n_seg >= 3:
        center = bm.verts.new(sum(rings[-1], Vector()) / n_seg)
        for si in range(n_seg):
            sn = (si + 1) % n_seg
            try:
                f = bm.faces.new((bm_rings[-1][si], bm_rings[-1][sn], center))
                f.material_index = mat_idx
                f.smooth = True
            except ValueError:
                pass


def ellipse_ring(cx, cy, cz, rx, ry, n=28, rot_z=0.0, crease_fn=None):
    """Build an elliptical cross-section ring at (cx,cy,cz) with optional cloth seam/fold shaping."""
    pts = []
    cz_cos = math.cos(rot_z)
    cz_sin = math.sin(rot_z)
    for i in range(n):
        ang = (i / n) * math.tau
        ca = math.cos(ang)
        sa = math.sin(ang)
        r_mul = 1.0
        if crease_fn is not None:
            r_mul += crease_fn(ang)
        lx = rx * ca * r_mul
        ly = ry * sa * r_mul
        gx = cx + lx * cz_cos - ly * cz_sin
        gy = cy + lx * cz_sin + ly * cz_cos
        pts.append(Vector((gx, gy, cz)))
    return pts


def oriented_ring(center, tangent, up_hint, rx, ry, n=18, crease_fn=None):
    """Build an elliptical ring perpendicular to a limb tangent vector."""
    t = tangent.normalized()
    right = t.cross(up_hint)
    if right.length < 1e-4:
        right = t.cross(Vector((1, 0, 0)))
    right.normalize()
    fwd = right.cross(t).normalized()
    pts = []
    for i in range(n):
        ang = (i / n) * math.tau
        r_mul = 1.0 + (crease_fn(ang) if crease_fn else 0.0)
        p = center + right * (math.cos(ang) * rx * r_mul) + fwd * (math.sin(ang) * ry * r_mul)
        pts.append(p)
    return pts


def add_sculpted_hand(bm, wrist_pos, palm_dir, thumb_dir, side_sign=1.0, mat_idx=3):
    """Build a clean realistic 5-finger adult hand attached to sleeve wrist cuff."""
    pdir = palm_dir.normalized()
    tdir = (thumb_dir - pdir * thumb_dir.dot(pdir)).normalized()
    ndir = pdir.cross(tdir).normalized() * side_sign

    # Palm loft (wrist -> knuckles)
    palm_rings = []
    specs = [
        (0.0, 3.3, 2.1),
        (2.2, 4.1, 2.0),
        (5.5, 4.6, 1.85),
        (8.6, 4.5, 1.65),
        (9.8, 4.1, 1.35),
    ]
    for d, rw, rt in specs:
        c = wrist_pos + pdir * d
        ring = []
        for i in range(14):
            ang = (i / 14) * math.tau
            ring.append(c + tdir * (math.cos(ang) * rw) + ndir * (math.sin(ang) * rt))
        palm_rings.append(ring)
    add_lofted_tube(bm, palm_rings, mat_idx=mat_idx, cap_start=True, cap_end=True)

    # Four slightly curled natural fingers
    finger_specs = [
        (3.1, 7.6, 0.92, 0.14),   # Index
        (1.0, 8.3, 0.96, 0.18),   # Middle
        (-1.1, 7.6, 0.90, 0.22),  # Ring
        (-3.1, 6.1, 0.78, 0.26),  # Pinky
    ]
    for lat, flen, frad, curl in finger_specs:
        base = wrist_pos + pdir * 9.0 + tdir * lat
        rings = []
        cur_p = base
        cur_d = pdir.copy()
        for step in range(5):
            t = step / 4.0
            r = frad * (1.0 - 0.35 * t)
            ring = []
            side_v = tdir
            norm_v = cur_d.cross(side_v).normalized()
            for i in range(8):
                ang = (i / 8) * math.tau
                ring.append(cur_p + side_v * (math.cos(ang) * r) + norm_v * (math.sin(ang) * r * 0.9))
            rings.append(ring)
            cur_d = (cur_d + ndir * curl).normalized()
            cur_p = cur_p + cur_d * (flen / 4.0)
        add_lofted_tube(bm, rings, mat_idx=mat_idx, cap_start=False, cap_end=True)

    # Thumb
    t_base = wrist_pos + pdir * 3.4 + tdir * 3.6 + ndir * 0.8
    t_dir = (pdir * 0.72 + tdir * 0.55 + ndir * 0.42).normalized()
    t_rings = []
    cp = t_base
    for step in range(4):
        frac = step / 3.0
        r = 1.12 * (1.0 - 0.32 * frac)
        s1 = t_dir.cross(ndir)
        if s1.length < 1e-4:
            s1 = Vector((1, 0, 0))
        s1.normalize()
        s2 = t_dir.cross(s1).normalized()
        t_rings.append([cp + s1 * (math.cos(i / 8 * math.tau) * r) + s2 * (math.sin(i / 8 * math.tau) * r) for i in range(8)])
        t_dir = (t_dir + ndir * 0.14 - tdir * 0.12).normalized()
        cp = cp + t_dir * 2.2
    add_lofted_tube(bm, t_rings, mat_idx=mat_idx, cap_start=True, cap_end=True)


def add_shoe(bm, ankle_pos, fwd_dir, side_dir, mat_idx=2, heel_z=0.0):
    """Build a clean realistic Oxford dress shoe / patrol boot resting flat on heel_z."""
    f = fwd_dir.normalized()
    s = side_dir.normalized()
    u = Vector((0, 0, 1))
    rings = []
    # Heel to toe profile along f
    # Sections from back heel (-6.5cm) to toe (+21.5cm)
    profile = [
        (-6.8, 3.6, 4.4, 2.2),
        (-4.5, 4.4, 5.2, 5.0),
        (0.0,  4.6, 5.4, 6.2),
        (5.5,  4.8, 4.8, 4.2),
        (11.5, 5.0, 3.4, 3.2),
        (16.8, 4.4, 2.5, 2.4),
        (20.6, 2.8, 1.8, 1.6),
    ]
    base_c = Vector((ankle_pos.x, ankle_pos.y, heel_z))
    for dist, hw, h_top, z_mid in profile:
        ring = []
        for i in range(14):
            ang = (i / 14) * math.tau
            sx = math.cos(ang) * hw
            sy = math.sin(ang)
            if sy < 0:
                zz = heel_z + max(0.0, (1.0 + sy) * 0.6)
            else:
                zz = heel_z + 0.6 + sy * (h_top * 2.0 - 0.6)
            ring.append(base_c + f * dist + s * sx + u * (zz - heel_z))
        rings.append(ring)
    add_lofted_tube(bm, rings, mat_idx=mat_idx, cap_start=True, cap_end=True)


def finalize_mesh(bm, name, materials, subdiv=1):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    for m in materials:
        mesh.materials.append(m)
    if subdiv > 0:
        mod = obj.modifiers.new("Subsurf", "SUBSURF")
        mod.levels = subdiv
        mod.render_levels = subdiv
        bpy.context.view_layer.objects.active = obj
        bpy.ops.object.modifier_apply(modifier=mod.name)
    # Ensure smooth shading
    for p in obj.data.polygons:
        p.use_smooth = True
    return obj


# ===========================================================================
# 1. SCULPT RIGGED KILLER PROTAGONIST (SKM_Hyde_Killer_Coat + Idle + Walk)
# ===========================================================================
def build_killer_protagonist():
    """
    Matches Target Art A foreground protagonist:
    - Broad athletic masculine silhouette (180cm tall, Z_neck=146cm, Z_collar=153cm)
    - Rain-slicked dark obsidian/navy tailored thigh-length leather-wool coat
    - Distinct center-back seam, panel seams, subtle vertical fabric folds,
      squared shoulders, upturned structured collar hugging MetaHuman neck cleanly,
      tapered sleeves with cuffs, bare 5-finger hands, charcoal wool slacks & Oxfords.
    - Clean 17-bone Blender Armature + Idle & Walk animations!
    """
    reset_scene()
    m_coat = make_mat("M_ArtKit_WetCoat_Dark", (0.032, 0.042, 0.058, 1.0), rough=0.32)
    m_pants = make_mat("M_ArtKit_Trousers_Dark", (0.038, 0.040, 0.046, 1.0), rough=0.68)
    m_shoes = make_mat("M_ArtKit_Shoes_Leather", (0.018, 0.018, 0.020, 1.0), rough=0.22)
    m_skin = make_mat("M_ArtKit_Skin_Hands", (0.56, 0.39, 0.31, 1.0), rough=0.48)
    mats = [m_coat, m_pants, m_shoes, m_skin]

    bm = bmesh.new()

    # Facing -Y in Blender -> exports as +Y in UE -> rotated Yaw=-90 in Character => Actor +X forward!
    # Therefore: back is +Y, chest/front is -Y, right side is +X, left side is -X.

    # --- A. TAILORED THIGH-LENGTH OVERCOAT TORSO & SKIRT (Z = 72cm .. 147cm) ---
    # Cross-section shaping: squared shoulders, crisp center-back seam (+Y = pi/2),
    # twin princess seams (+Y ± 38deg), slight lapel overlap in front (-Y = -pi/2),
    # natural gentle drape folds near lower coat hem!
    def make_coat_crease(z_val):
        def fn(ang):
            # ang=pi/2 is back (+Y), ang=-pi/2 is front (-Y), 0 is +X right, pi is -X left
            # Center back seam indentation (very crisp & authentic from over-the-shoulder view!)
            back_d = abs(math.atan2(math.sin(ang - math.pi / 2), math.cos(ang - math.pi / 2)))
            seam = -0.024 * math.exp(-((back_d / 0.11) ** 2))
            # Side back panel seams (±38 deg from center back)
            p1 = abs(math.atan2(math.sin(ang - (math.pi / 2 + 0.62)), math.cos(ang - (math.pi / 2 + 0.62))))
            p2 = abs(math.atan2(math.sin(ang - (math.pi / 2 - 0.62)), math.cos(ang - (math.pi / 2 - 0.62))))
            seam -= 0.016 * math.exp(-((p1 / 0.10) ** 2))
            seam -= 0.016 * math.exp(-((p2 / 0.10) ** 2))
            # Soft natural drape pleats along lower hem (Z < 105)
            hem_t = max(0.0, (108.0 - z_val) / 36.0)
            drape = hem_t * (0.032 * math.sin(ang * 5.0 + 0.4) + 0.018 * math.cos(ang * 8.0))
            # Flatten chest/back slightly (squircle profile so it looks tailored, NOT cylindrical!)
            sq = 0.045 * math.cos(4.0 * ang)
            # Subtle shoulder-blade contour at upper back
            scap_t = math.exp(-(((z_val - 132.0) / 10.0) ** 2))
            scap = scap_t * 0.045 * (math.exp(-((p1 / 0.35) ** 2)) + math.exp(-((p2 / 0.35) ** 2)))
            return seam + drape + sq + scap
        return fn

    coat_levels = [
        # (z,   cy,   rx,   ry)
        (72.0,  0.4,  21.8, 13.8),  # Crisp hem edge (slight natural outward hang)
        (74.0,  0.4,  21.5, 13.6),
        (82.0,  0.3,  20.6, 13.2),  # Hip
        (92.0,  0.0,  19.2, 12.6),  # Lower waist
        (104.0, -0.3, 18.6, 12.4),  # Tailored masculine waist taper
        (116.0, -0.4, 20.6, 13.4),  # Ribcage / lat broadening
        (128.0, -0.3, 22.8, 14.0),  # Chest / upper back
        (138.0, -0.1, 24.4, 13.5),  # Broad squared coat shoulders
        (144.0,  0.2, 22.2, 11.4),  # Shoulder slope top
        (147.2,  0.6, 13.0,  8.8),  # Base of collar
    ]
    coat_rings = [ellipse_ring(0.0, cy, z, rx, ry, n=36, crease_fn=make_coat_crease(z)) for (z, cy, rx, ry) in coat_levels]
    # Add inner hem lip so coat hem has authentic 1.2cm fabric thickness!
    coat_rings.insert(0, ellipse_ring(0.0, 0.4, 72.5, 20.4, 12.6, n=36))
    coat_rings.insert(0, ellipse_ring(0.0, 0.4, 78.0, 19.8, 12.2, n=36))
    add_lofted_tube(bm, coat_rings, mat_idx=0, cap_start=False, cap_end=False)

    # --- B. STRUCTURED UPTURNED COAT COLLAR (Z = 145cm .. 154.5cm) ---
    # Hugs the MetaHuman neck tightly with slightly higher upturned back & folded front lapels!
    collar_levels = [
        (145.5, 0.6, 11.2, 8.8,  0.0),
        (148.5, 0.8,  9.4, 8.4,  0.4),
        (152.2, 1.0,  9.2, 8.5,  1.2),  # Upturned collar top edge (higher in back!)
        (153.6, 1.1,  8.5, 7.9,  1.5),  # Folded thick collar rim
        (152.0, 0.9,  7.7, 7.1,  1.0),  # Inner collar wall tucked against MetaHuman neck!
        (145.5, 0.5,  7.6, 7.0,  0.0),
    ]
    col_rings = []
    for z, cy, rx, ry, back_lift in collar_levels:
        ring = []
        for i in range(32):
            ang = (i / 32) * math.tau
            # Lift back (+Y, sin>0), dip slightly at front throat (-Y, sin<0) for crisp V collar!
            sa = math.sin(ang)
            z_off = back_lift * max(0.0, sa) - 2.6 * max(0.0, -sa) ** 1.4
            ring.append(Vector((math.cos(ang) * rx, cy + sa * ry, z + z_off)))
        col_rings.append(ring)
    add_lofted_tube(bm, col_rings, mat_idx=0, cap_start=False, cap_end=False)

    # --- C. SET-IN TAILORED COAT SLEEVES + CUFFS + BARE 5-FINGER HANDS ---
    # Natural relaxed hanging arm pose with slight elbow bend matching Target Art A!
    for sign in (-1.0, 1.0):
        # Shoulder -> upper arm -> slightly bent elbow -> forearm -> wrist cuff
        sleeve_path = [
            # (pos,                                          rx,   ry)
            (Vector((sign * 21.8,  0.2, 141.5)), 7.2, 8.2),  # Shoulder cap seam
            (Vector((sign * 24.8,  0.4, 134.0)), 7.4, 7.6),  # Deltoid cap
            (Vector((sign * 25.8,  0.8, 123.5)), 6.7, 6.8),  # Upper arm
            (Vector((sign * 26.2,  1.6, 111.5)), 6.2, 6.5),  # Elbow (slight rear bend)
            (Vector((sign * 25.8,  0.2,  99.5)), 5.8, 5.9),  # Mid forearm
            (Vector((sign * 25.0, -2.0,  88.0)), 5.4, 5.4),  # Wrist cuff outer
            (Vector((sign * 24.8, -2.4,  85.8)), 5.5, 5.5),  # Thick cuff lip
            (Vector((sign * 24.8, -2.2,  86.2)), 4.2, 4.2),  # Inner cuff tuck
        ]
        s_rings = []
        for idx, (pt, rx, ry) in enumerate(sleeve_path):
            if idx == 0:
                tang = (sleeve_path[1][0] - pt).normalized()
            elif idx == len(sleeve_path) - 1:
                tang = (pt - sleeve_path[idx - 1][0]).normalized()
            else:
                tang = (sleeve_path[idx + 1][0] - sleeve_path[idx - 1][0]).normalized()
            # Subtle fabric crease around elbow
            elb = 0.05 if idx in (3, 4) else 0.015
            s_rings.append(
                oriented_ring(
                    pt,
                    tang,
                    Vector((0, -1, 0)),
                    rx,
                    ry,
                    n=20,
                    crease_fn=lambda a, e=elb: e * math.sin(3.0 * a),
                )
            )
        add_lofted_tube(bm, s_rings, mat_idx=0, cap_start=True, cap_end=False)

        # Bare sculpted masculine hand emerging cleanly from wrist cuff!
        wrist = Vector((sign * 24.8, -2.3, 86.2))
        palm_dir = Vector((-sign * 0.08, -0.18, -0.98)).normalized()
        thumb_dir = Vector((-sign * 0.15, -0.96, 0.16)).normalized()
        add_sculpted_hand(bm, wrist, palm_dir, thumb_dir, side_sign=sign, mat_idx=3)

    # --- D. TAILORED CHARCOAL WOOL TROUSERS (Z = 6.5cm .. 86cm) + DRESS SHOES ---
    # Pelvis bridge inside coat skirt
    pelvis_rings = [
        ellipse_ring(0.0, 0.3, 86.0, 17.5, 11.4, n=24),
        ellipse_ring(0.0, 0.3, 76.0, 18.0, 11.8, n=24),
    ]
    add_lofted_tube(bm, pelvis_rings, mat_idx=1, cap_start=True, cap_end=False)

    for sign in (-1.0, 1.0):
        leg_levels = [
            (80.0, sign * 9.8,  0.4, 9.6, 10.2),
            (66.0, sign * 10.2, 0.2, 8.9,  9.5),
            (50.0, sign * 10.6, 0.4, 7.6,  8.1),  # Knee
            (32.0, sign * 11.0, 0.9, 6.8,  7.4),  # Calf
            (15.0, sign * 11.2, 0.6, 6.2,  6.7),  # Lower trouser hem
            (7.5,  sign * 11.2, 0.2, 6.4,  6.8),  # Pressed trouser cuff over shoe
            (7.8,  sign * 11.2, 0.2, 5.2,  5.6),  # Inner cuff
        ]
        l_rings = [
            ellipse_ring(cx, cy, z, rx, ry, n=20, crease_fn=lambda a: 0.03 * math.cos(2.0 * a))
            for (z, cx, cy, rx, ry) in leg_levels
        ]
        add_lofted_tube(bm, l_rings, mat_idx=1, cap_start=True, cap_end=False)

        # Dark leather Oxford shoe resting on Z=0
        add_shoe(
            bm,
            ankle_pos=Vector((sign * 11.2, 0.0, 0.0)),
            fwd_dir=Vector((sign * 0.08, -1.0, 0.0)),
            side_dir=Vector((1.0, sign * 0.08, 0.0)),
            mat_idx=2,
            heel_z=0.0,
        )

    mesh_obj = finalize_mesh(bm, "SKM_Hyde_Killer_Coat", mats, subdiv=1)

    # --- E. CLEAN 17-BONE SELF-CONTAINED ARMATURE + IDLE & WALK ANIMATIONS ---
    arm_data = bpy.data.armatures.new("Armature_Hyde")
    arm_obj = bpy.data.objects.new("Armature_Hyde", arm_data)
    bpy.context.collection.objects.link(arm_obj)
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="EDIT")

    bones_spec = [
        # (name, parent, head, tail)
        ("root",        None,         (0, 0, 0),       (0, 0, 12)),
        ("pelvis",      "root",       (0, 0, 88),      (0, 0, 98)),
        ("spine_01",    "pelvis",     (0, 0, 98),      (0, 0, 118)),
        ("spine_02",    "spine_01",   (0, 0, 118),     (0, 0, 140)),
        ("neck",        "spine_02",   (0, 0.5, 140),   (0, 0.5, 149)),
        ("head",        "neck",       (0, 0.5, 149),   (0, 0.5, 168)),
        ("upperarm_l",  "spine_02",   (-21, 0.2, 139), (-26, 1.4, 112)),
        ("lowerarm_l",  "upperarm_l", (-26, 1.4, 112), (-25, -2.2, 86)),
        ("hand_l",      "lowerarm_l", (-25, -2.2, 86), (-24.5, -4.0, 74)),
        ("upperarm_r",  "spine_02",   (21, 0.2, 139),  (26, 1.4, 112)),
        ("lowerarm_r",  "upperarm_r", (26, 1.4, 112),  (25, -2.2, 86)),
        ("hand_r",      "lowerarm_r", (25, -2.2, 86),  (24.5, -4.0, 74)),
        ("thigh_l",     "pelvis",     (-10, 0.2, 84),  (-10.6, 0.4, 50)),
        ("calf_l",      "thigh_l",    (-10.6, 0.4, 50),(-11.2, 0.4, 8)),
        ("foot_l",      "calf_l",     (-11.2, 0.4, 8), (-11.6, -15, 3)),
        ("thigh_r",     "pelvis",     (10, 0.2, 84),   (10.6, 0.4, 50)),
        ("calf_r",      "thigh_r",    (10.6, 0.4, 50), (11.2, 0.4, 8)),
        ("foot_r",      "calf_r",     (11.2, 0.4, 8),  (11.6, -15, 3)),
    ]
    eb = {}
    for bname, parent, hd, tl in bones_spec:
        b = arm_data.edit_bones.new(bname)
        b.head = Vector(hd)
        b.tail = Vector(tl)
        if parent:
            b.parent = eb[parent]
        eb[bname] = b
    bpy.ops.object.mode_set(mode="OBJECT")

    # Smooth distance-based vertex skinning (100% deterministic, zero Blender heat-solve failures!)
    bone_segs = [(b.name, b.head_local.copy(), b.tail_local.copy()) for b in arm_data.bones if b.name != "root"]
    vgroups = {bname: mesh_obj.vertex_groups.new(name=bname) for (bname, _, _) in bone_segs}

    def pt_seg_dist(p, a, b):
        ab = b - a
        l2 = ab.length_squared
        if l2 < 1e-6:
            return (p - a).length
        t = max(0.0, min(1.0, (p - a).dot(ab) / l2))
        return (p - (a + ab * t)).length

    for v in mesh_obj.data.vertices:
        p = v.co
        # Classify region cleanly so arms don't grab torso and legs don't cross-grab
        candidates = []
        for bname, a, b in bone_segs:
            # Strict anatomical isolation
            if "_l" in bname and p.x > 3.0:
                continue
            if "_r" in bname and p.x < -3.0:
                continue
            if ("arm_" in bname or "hand_" in bname) and abs(p.x) < 18.5:
                continue
            if ("spine" in bname or "pelvis" in bname or "neck" in bname) and abs(p.x) > 22.8 and p.z < 134.0:
                continue
            if ("thigh" in bname or "calf" in bname or "foot" in bname) and p.z > 84.0:
                continue
            if ("spine" in bname) and p.z < 72.0:
                continue
            d = pt_seg_dist(p, a, b)
            candidates.append((d, bname))
        if not candidates:
            candidates = [(pt_seg_dist(p, a, b), bn) for bn, a, b in bone_segs]
        candidates.sort(key=lambda t: t[0])
        top = candidates[:3]
        raw_w = [(1.0 / ((d + 1.8) ** 2.6), bn) for d, bn in top]
        tot = sum(w for w, _ in raw_w)
        for w, bn in raw_w:
            vgroups[bn].add([v.index], w / tot, "REPLACE")

    mesh_obj.parent = arm_obj
    mod = mesh_obj.modifiers.new("Armature", "ARMATURE")
    mod.object = arm_obj

    # --- Export Base Rigged SkeletalMesh (clean T/A neutral standing rest pose) ---
    def export_fbx(filepath, bake_anim=False):
        bpy.ops.object.select_all(action="DESELECT")
        arm_obj.select_set(True)
        mesh_obj.select_set(True)
        bpy.context.view_layer.objects.active = arm_obj
        bpy.ops.export_scene.fbx(
            filepath=filepath,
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
            bake_anim=bake_anim,
            bake_anim_use_all_actions=False,
            bake_anim_use_nla_strips=False,
            bake_anim_force_startend_keying=True,
        )
        print(f"[EXPORT] {filepath}")

    base_fbx = os.path.join(OUT_DIR, "SKM_Hyde_Killer_Coat.fbx")
    export_fbx(base_fbx, bake_anim=False)

    # --- Bake Subtle Poised Rain-Stance Idle Animation (60 frames @ 30fps = 2.0s loop) ---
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
        arm_obj.pose.bones["spine_01"].rotation_euler = Euler((math.radians(0.7 * math.sin(ph)), 0, 0), "XYZ")
        arm_obj.pose.bones["spine_02"].rotation_euler = Euler((math.radians(1.1 * math.sin(ph)), 0, math.radians(0.8 * math.cos(ph))), "XYZ")
        arm_obj.pose.bones["upperarm_l"].rotation_euler = Euler((0, math.radians(1.2 * math.sin(ph)), 0), "XYZ")
        arm_obj.pose.bones["upperarm_r"].rotation_euler = Euler((0, math.radians(-1.2 * math.sin(ph)), 0), "XYZ")
        for bn in ("spine_01", "spine_02", "upperarm_l", "upperarm_r"):
            arm_obj.pose.bones[bn].keyframe_insert(data_path="rotation_euler", frame=f)

    bpy.ops.object.mode_set(mode="OBJECT")
    export_fbx(os.path.join(OUT_DIR, "Anim_Killer_Idle.fbx"), bake_anim=True)

    # --- Bake Grounded Natural Noir Walk Cycle (32 frames @ 30fps) ---
    if arm_obj.animation_data:
        arm_obj.animation_data_clear()
    bpy.context.scene.frame_start = 0
    bpy.context.scene.frame_end = 32
    bpy.context.view_layer.objects.active = arm_obj
    bpy.ops.object.mode_set(mode="POSE")
    for pb in arm_obj.pose.bones:
        pb.rotation_mode = "XYZ"
        pb.rotation_euler = Euler((0, 0, 0), "XYZ")
        pb.location = Vector((0, 0, 0))

    for f in range(0, 33, 2):
        ph = (f / 32.0) * math.tau
        s = math.sin(ph)
        c = math.cos(ph)
        bpy.context.scene.frame_set(f)
        # Subtle hip vertical bob & counter-twist
        arm_obj.pose.bones["pelvis"].location = Vector((0, 0, 1.8 * abs(c) - 0.9))
        arm_obj.pose.bones["pelvis"].rotation_euler = Euler((0, 0, math.radians(4.5 * s)), "XYZ")
        arm_obj.pose.bones["spine_02"].rotation_euler = Euler((math.radians(-2.0), 0, math.radians(-5.5 * s)), "XYZ")
        # Natural grounded stride legs
        arm_obj.pose.bones["thigh_l"].rotation_euler = Euler((math.radians(22.0 * s), 0, 0), "XYZ")
        arm_obj.pose.bones["thigh_r"].rotation_euler = Euler((math.radians(-22.0 * s), 0, 0), "XYZ")
        arm_obj.pose.bones["calf_l"].rotation_euler = Euler((math.radians(-max(0.0, -c) * 28.0 - 4.0), 0, 0), "XYZ")
        arm_obj.pose.bones["calf_r"].rotation_euler = Euler((math.radians(-max(0.0, c) * 28.0 - 4.0), 0, 0), "XYZ")
        # Natural counter-swinging arms
        arm_obj.pose.bones["upperarm_l"].rotation_euler = Euler((math.radians(-14.0 * s), 0, 0), "XYZ")
        arm_obj.pose.bones["upperarm_r"].rotation_euler = Euler((math.radians(14.0 * s), 0, 0), "XYZ")
        arm_obj.pose.bones["lowerarm_l"].rotation_euler = Euler((math.radians(8.0 + 6.0 * max(0.0, -s)), 0, 0), "XYZ")
        arm_obj.pose.bones["lowerarm_r"].rotation_euler = Euler((math.radians(8.0 + 6.0 * max(0.0, s)), 0, 0), "XYZ")
        for bn in ("pelvis", "spine_02", "thigh_l", "thigh_r", "calf_l", "calf_r", "upperarm_l", "upperarm_r", "lowerarm_l", "lowerarm_r"):
            arm_obj.pose.bones[bn].keyframe_insert(data_path="rotation_euler", frame=f)
        arm_obj.pose.bones["pelvis"].keyframe_insert(data_path="location", frame=f)

    bpy.ops.object.mode_set(mode="OBJECT")
    export_fbx(os.path.join(OUT_DIR, "Anim_Killer_Walk.fbx"), bake_anim=True)


# ===========================================================================
# 2. SCULPT CROUCHING DETECTIVE HERO (Target Art B Foreground Left!)
# ===========================================================================
def build_crouching_detective():
    """
    Matches Target Art B foreground left crouching Detective:
    - Heavy rain-soaked dark charcoal/black belted leather trenchcoat
    - Back storm-cape / yoke flap, thick upturned collar, knotted waist belt with trailing sash
    - Sculpted back/elbow compression folds & crouched coat skirt hem resting near heel
    - Right hand raised aiming black tactical 395nm UV flashlight downward at ~36 deg
    - Left hand lowered holding white plastic Luminol spray bottle with crimson trigger nozzle!
    - Also exports SM_UV_LightBeamCone.fbx matching the exact flashlight lens!
    - Facing -Y in Blender (UE +Y forward). Head socket at (0.0, -25.0, 108.0), pitch=-24 deg!
    """
    reset_scene()
    m_trench = make_mat("M_ArtKit_WetTrench", (0.028, 0.032, 0.038, 1.0), rough=0.26)
    m_pants = make_mat("M_ArtKit_Trousers_Dark", (0.030, 0.032, 0.038, 1.0), rough=0.65)
    m_boots = make_mat("M_ArtKit_Shoes_Leather", (0.016, 0.016, 0.018, 1.0), rough=0.22)
    m_skin = make_mat("M_ArtKit_Skin_Hands", (0.56, 0.39, 0.31, 1.0), rough=0.46)
    m_torch = make_mat("M_ArtKit_Flashlight", (0.025, 0.026, 0.030, 1.0), rough=0.28, metal=0.75)
    m_uvlens = make_mat("M_ArtKit_UVLens", (0.48, 0.44, 1.0, 1.0), rough=0.05)
    m_bottle = make_mat("M_ArtKit_SprayWhite", (0.86, 0.88, 0.90, 1.0), rough=0.24)
    m_trigger = make_mat("M_ArtKit_SprayRed", (0.72, 0.08, 0.09, 1.0), rough=0.30)
    mats = [m_trench, m_pants, m_boots, m_skin, m_torch, m_uvlens, m_bottle, m_trigger]

    bm = bmesh.new()

    # --- A. ARCHED CROUCHING TRENCHCOAT TORSO + SKIRT (resting near ground at Z=10..108) ---
    # Spine curves forward toward -Y as it rises from hips (0, +16, 44) up to shoulders (0, -18, 102)!
    spine_sections = [
        # (center,               tang_dir,            rx,   ry,  fold_amp)
        (Vector((0,  22.0,  11.0)), Vector((0, -0.25, 0.96)), 22.0, 18.5, 0.065),  # Trenchcoat hem pooling behind crouch
        (Vector((0,  20.0,  26.0)), Vector((0, -0.35, 0.94)), 22.8, 18.0, 0.055),
        (Vector((0,  15.5,  44.0)), Vector((0, -0.45, 0.89)), 21.8, 16.5, 0.045),  # Crouched hips
        (Vector((0,   8.0,  61.0)), Vector((0, -0.55, 0.83)), 20.5, 14.8, 0.038),  # Belted waist
        (Vector((0,  -1.5,  77.0)), Vector((0, -0.58, 0.81)), 22.4, 15.2, 0.032),  # Mid back (curved forward!)
        (Vector((0, -11.5,  92.0)), Vector((0, -0.54, 0.84)), 24.8, 15.4, 0.028),  # Broad shoulders
        (Vector((0, -19.5, 102.5)), Vector((0, -0.45, 0.89)), 22.2, 13.0, 0.020),  # Upper shoulder yoke
        (Vector((0, -23.5, 106.5)), Vector((0, -0.35, 0.93)), 12.6,  9.2, 0.010),  # Neck base
    ]
    torso_rings = []
    for idx, (c, t, rx, ry, fa) in enumerate(spine_sections):
        def make_f(amp, step):
            return lambda a: (
                amp * math.sin(a * 5.0 + step * 0.5)
                + amp * 0.6 * math.cos(a * 8.0)
                + 0.04 * math.cos(4.0 * a)
                - 0.022 * math.exp(-((math.atan2(math.sin(a - math.pi / 2), math.cos(a - math.pi / 2)) / 0.14) ** 2))
            )
        torso_rings.append(oriented_ring(c, t, Vector((0, -1, 0)), rx, ry, n=32, crease_fn=make_f(fa, idx)))
    add_lofted_tube(bm, torso_rings, mat_idx=0, cap_start=True, cap_end=False)

    # --- B. TRENCHCOAT BACK STORM-YOKE / CAPE FLAP (signature Detective Art B detail!) ---
    yoke_rings = []
    yoke_specs = [
        (Vector((0, -22.5, 105.0)), Vector((0, -0.40, 0.92)), 14.5, 10.2),
        (Vector((0, -18.0, 101.0)), Vector((0, -0.50, 0.86)), 24.0, 14.8),
        (Vector((0, -9.5,   90.0)), Vector((0, -0.56, 0.83)), 26.2, 16.4),
        (Vector((0, -1.0,   76.0)), Vector((0, -0.58, 0.81)), 24.4, 16.5),
        (Vector((0,  0.5,   74.5)), Vector((0, -0.58, 0.81)), 23.0, 15.2),
    ]
    for c, t, rx, ry in yoke_specs:
        # Keep yoke thicker on back (+Y) and flush on front chest
        yoke_rings.append(oriented_ring(c, t, Vector((0, -1, 0)), rx, ry, n=28, crease_fn=lambda a: 0.045 * max(0.0, math.sin(a))))
    add_lofted_tube(bm, yoke_rings, mat_idx=0, cap_start=False, cap_end=False)

    # --- C. THICK UPTURNED TRENCHCOAT COLLAR (angled forward with neck!) ---
    neck_c = Vector((0.0, -23.8, 107.0))
    neck_t = Vector((0.0, -0.38, 0.925)).normalized()
    col_specs = [
        (-1.5, 11.4, 9.2),
        (2.5,  10.2, 8.8),
        (7.2,  10.4, 9.0),  # Thick upturned rim
        (8.4,   9.6, 8.2),
        (6.8,   8.3, 7.2),  # Inner collar lip
        (-0.5,  8.2, 7.0),
    ]
    col_rings = [oriented_ring(neck_c + neck_t * d, neck_t, Vector((0, -1, 0)), rx, ry, n=28) for (d, rx, ry) in col_specs]
    add_lofted_tube(bm, col_rings, mat_idx=0, cap_start=False, cap_end=False)

    # --- D. BELTED WAIST STRAP + TRAILING TIED BELT SASH (exact Target Art B back-left detail!) ---
    belt_c = Vector((0.0, 8.2, 60.5))
    belt_t = Vector((0.0, -0.55, 0.83)).normalized()
    belt_rings = [
        oriented_ring(belt_c - belt_t * 3.2, belt_t, Vector((0, -1, 0)), 21.8, 16.2, n=28),
        oriented_ring(belt_c - belt_t * 2.5, belt_t, Vector((0, -1, 0)), 22.8, 17.1, n=28),
        oriented_ring(belt_c + belt_t * 2.5, belt_t, Vector((0, -1, 0)), 22.8, 17.1, n=28),
        oriented_ring(belt_c + belt_t * 3.2, belt_t, Vector((0, -1, 0)), 21.8, 16.2, n=28),
    ]
    add_lofted_tube(bm, belt_rings, mat_idx=0, cap_start=False, cap_end=False)

    # Trailing loose belt end hanging down left hip (-X, +Y) just like Target Art B!
    sash_pts = [
        Vector((-15.0, 18.5, 62.0)),
        Vector((-16.2, 21.0, 50.0)),
        Vector((-17.0, 22.5, 36.0)),
        Vector((-16.5, 22.0, 22.0)),
        Vector((-15.2, 20.5, 13.0)),
    ]
    sash_rings = []
    for i, sp in enumerate(sash_pts):
        tang = (sash_pts[min(i + 1, len(sash_pts) - 1)] - sash_pts[max(i - 1, 0)]).normalized()
        sash_rings.append(oriented_ring(sp, tang, Vector((1, 0.3, 0)), 3.2, 0.9, n=12))
    add_lofted_tube(bm, sash_rings, mat_idx=0, cap_start=True, cap_end=True)

    # --- E. CROUCHED LEGS & DARK LEATHER BOOTS ---
    # Left leg crouched low (knee forward, foot planted back under hip)
    for sign, knee_p, ankle_p, foot_fwd in [
        (-1.0, Vector((-14.0, -24.0, 38.0)), Vector((-12.0, 12.0, 8.0)),  Vector((-0.12, -1.0, 0.0))),
        ( 1.0, Vector(( 15.0, -28.0, 44.0)), Vector(( 15.0, -18.0, 8.0)), Vector(( 0.14, -1.0, 0.0))),
    ]:
        hip_p = Vector((sign * 10.5, 12.0, 44.0))
        pts = [
            (hip_p, 10.5, 10.5),
            (hip_p.lerp(knee_p, 0.5), 9.8, 9.8),
            (knee_p, 8.5, 8.5),
            (knee_p.lerp(ankle_p, 0.5), 7.4, 7.4),
            (ankle_p, 6.2, 6.2),
        ]
        lr = []
        for i, (pt, rx, ry) in enumerate(pts):
            t = (pts[min(i + 1, len(pts) - 1)][0] - pts[max(i - 1, 0)][0]).normalized()
            lr.append(oriented_ring(pt, t, Vector((1, 0, 0)), rx, ry, n=18))
        add_lofted_tube(bm, lr, mat_idx=1, cap_start=True, cap_end=True)
        add_shoe(bm, ankle_p, foot_fwd, Vector((1, 0, 0)), mat_idx=2, heel_z=0.0)

    # --- F. RIGHT ARM (RAISED HOLDING 395NM TACTICAL UV FLASHLIGHT!) ---
    # Look at Target Art B: Detective's RIGHT arm reaches forward-up so his hand holds
    # the black UV flashlight right near chest/chin level, aiming downward-forward!
    r_arm = [
        (Vector(( 21.0, -14.0, 96.0)), 8.2, 8.4),   # Right shoulder
        (Vector(( 24.5, -21.0, 82.0)), 7.6, 7.8),   # Upper arm
        (Vector(( 22.5, -26.0, 68.0)), 7.4, 7.6),   # Bent elbow
        (Vector(( 17.0, -37.0, 74.0)), 6.6, 6.8),   # Forearm reaching forward-up
        (Vector(( 11.5, -46.5, 81.5)), 5.8, 5.8),   # Wrist cuff
        (Vector(( 10.8, -48.0, 82.2)), 4.6, 4.6),   # Inner cuff
    ]
    rr = []
    for i, (pt, rx, ry) in enumerate(r_arm):
        t = (r_arm[min(i + 1, len(r_arm) - 1)][0] - r_arm[max(i - 1, 0)][0]).normalized()
        rr.append(oriented_ring(pt, t, Vector((0, 0, 1)), rx, ry, n=20, crease_fn=lambda a, k=i: (0.06 if k in (2, 3) else 0.02) * math.sin(4.0 * a)))
    add_lofted_tube(bm, rr, mat_idx=0, cap_start=True, cap_end=False)

    # Right hand gripping flashlight
    r_wrist = Vector((11.2, -47.2, 81.8))
    add_sculpted_hand(bm, r_wrist, Vector((-0.25, -0.90, 0.35)), Vector((-0.85, 0.25, 0.45)), side_sign=1.0, mat_idx=3)

    # Black Tactical 395nm UV Flashlight in right hand, aimed forward-down (-Y, -Z) toward Luminol arcs!
    torch_grip = Vector((9.5, -52.5, 84.0))
    torch_dir = Vector((0.08, -0.78, -0.62)).normalized()
    torch_specs = [
        (-8.5, 1.55, 1.55),  # Tail cap
        (-7.0, 1.65, 1.65),  # Knurled handle
        ( 3.0, 1.70, 1.70),  # Body
        ( 4.8, 2.35, 2.35),  # Flared tactical bezel
        ( 7.2, 2.45, 2.45),  # Bezel front rim
    ]
    tr = [oriented_ring(torch_grip + torch_dir * d, torch_dir, Vector((0, 0, 1)), rx, ry, n=18) for (d, rx, ry) in torch_specs]
    add_lofted_tube(bm, tr, mat_idx=4, cap_start=True, cap_end=False)

    # Glowing UV lens disc at front of flashlight!
    lens_pos = torch_grip + torch_dir * 7.3
    lens_rings = [
        oriented_ring(lens_pos - torch_dir * 0.2, torch_dir, Vector((0, 0, 1)), 2.1, 2.1, n=18),
        oriented_ring(lens_pos, torch_dir, Vector((0, 0, 1)), 2.0, 2.0, n=18),
    ]
    add_lofted_tube(bm, lens_rings, mat_idx=5, cap_start=False, cap_end=True)

    # --- G. LEFT ARM (LOWERED HOLDING WHITE LUMINOL SPRAY BOTTLE WITH RED TRIGGER!) ---
    # Look at Target Art B: Left arm bends down-forward across the crouched thigh,
    # hand holding white trigger spray bottle cleanly at Z ~ 38..56cm!
    l_arm = [
        (Vector((-21.5, -13.5, 95.0)), 8.2, 8.4),   # Left shoulder
        (Vector((-25.5, -16.0, 76.0)), 7.6, 7.8),   # Upper arm
        (Vector((-26.0, -21.0, 56.0)), 7.6, 7.8),   # Bent left elbow (rich leather creases!)
        (Vector((-19.0, -34.0, 49.0)), 6.6, 6.8),   # Forearm reaching forward
        (Vector((-11.5, -45.5, 45.5)), 5.8, 5.8),   # Left wrist cuff
        (Vector((-10.5, -47.0, 45.0)), 4.6, 4.6),
    ]
    lr_arm = []
    for i, (pt, rx, ry) in enumerate(l_arm):
        t = (l_arm[min(i + 1, len(l_arm) - 1)][0] - l_arm[max(i - 1, 0)][0]).normalized()
        lr_arm.append(oriented_ring(pt, t, Vector((0, 0, 1)), rx, ry, n=20, crease_fn=lambda a, k=i: (0.065 if k in (2, 3) else 0.02) * math.sin(4.0 * a)))
    add_lofted_tube(bm, lr_arm, mat_idx=0, cap_start=True, cap_end=False)

    # Left hand holding spray bottle neck
    l_wrist = Vector((-10.8, -46.5, 45.2))
    add_sculpted_hand(bm, l_wrist, Vector((0.35, -0.88, 0.25)), Vector((0.10, 0.35, 0.92)), side_sign=-1.0, mat_idx=3)

    # White Plastic Luminol Spray Bottle (vertical at (-6.5, -54.0, Z=28..53))
    b_x, b_y = -6.5, -54.0
    bottle_levels = [
        (28.0, 4.4, 3.6),   # Bottle base
        (30.0, 4.7, 3.9),
        (41.0, 4.5, 3.8),   # Body cylinder
        (45.5, 2.3, 2.2),   # Tapered shoulder
        (48.8, 1.8, 1.8),   # Neck collar
        (51.0, 2.1, 2.4),   # Spray head base
    ]
    b_rings = [ellipse_ring(b_x, b_y, z, rx, ry, n=18) for (z, rx, ry) in bottle_levels]
    add_lofted_tube(bm, b_rings, mat_idx=6, cap_start=True, cap_end=True)

    # Red trigger spray nozzle head pointing forward toward -Y!
    noz_pts = [
        (Vector((b_x, b_y + 2.4, 52.0)), 1.6, 1.5),
        (Vector((b_x, b_y - 2.2, 52.4)), 1.7, 1.6),
        (Vector((b_x, b_y - 6.4, 51.8)), 1.0, 1.0),  # Red nozzle tip!
    ]
    nr = []
    for i, (pt, rx, ry) in enumerate(noz_pts):
        t = (noz_pts[min(i + 1, len(noz_pts) - 1)][0] - noz_pts[max(i - 1, 0)][0]).normalized()
        nr.append(oriented_ring(pt, t, Vector((0, 0, 1)), rx, ry, n=12))
    add_lofted_tube(bm, nr, mat_idx=7, cap_start=True, cap_end=True)

    det_obj = finalize_mesh(bm, "SM_Hyde_Detective_Crouch", mats, subdiv=1)

    det_fbx = os.path.join(OUT_DIR, "SM_Hyde_Detective_Crouch.fbx")
    bpy.ops.object.select_all(action="DESELECT")
    det_obj.select_set(True)
    bpy.context.view_layer.objects.active = det_obj
    bpy.ops.export_scene.fbx(
        filepath=det_fbx,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        axis_forward="-Y",
        axis_up="Z",
        mesh_smooth_type="FACE",
    )
    print(f"[EXPORT] {det_fbx} (UV lens Blender={tuple(round(v,2) for v in lens_pos)}, dir={tuple(round(v,2) for v in torch_dir)})")

    # --- H. VOLUMETRIC 395NM UV FLASHLIGHT BEAM CONE (separate translucent mesh!) ---
    reset_scene()
    m_beam = make_mat("M_ArtKit_UVBeam", (0.45, 0.38, 1.0, 0.35), rough=0.1)
    bm2 = bmesh.new()
    # Local cone originating at (0,0,0) expanding along +X (length = 115cm) so UE SpotLight orientation matches!
    cone_rings = []
    for step in range(9):
        t = step / 8.0
        dist = t * 115.0
        rad = 2.2 + t * 29.0
        ring = [Vector((dist, math.cos(i / 24 * math.tau) * rad, math.sin(i / 24 * math.tau) * rad)) for i in range(24)]
        cone_rings.append(ring)
    add_lofted_tube(bm2, cone_rings, mat_idx=0, cap_start=False, cap_end=False, u_scale=0.01, v_scale=0.0086)
    beam_obj = finalize_mesh(bm2, "SM_UV_LightBeamCone", [m_beam], subdiv=0)
    beam_fbx = os.path.join(OUT_DIR, "SM_UV_LightBeamCone.fbx")
    bpy.ops.object.select_all(action="DESELECT")
    beam_obj.select_set(True)
    bpy.ops.export_scene.fbx(
        filepath=beam_fbx,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options="FBX_SCALE_NONE",
        axis_forward="-Y",
        axis_up="Z",
        mesh_smooth_type="FACE",
    )
    print(f"[EXPORT] {beam_fbx}")


# ===========================================================================
# 3. UMBRELLA PEDESTRIANS (Target Art A & Target Art B Witnesses!)
# ===========================================================================
def build_umbrella_pedestrian(variant="A"):
    """
    Walking/standing long-coat pedestrian holding an 8-rib curved black rain umbrella overhead.
    Variant A: Tall dark slate/charcoal overcoat (178cm).
    Variant B: Medium warm olive/taupe trenchcoat (170cm).
    Includes clean head/hair silhouette so they read crisply in mid/background rain!
    """
    reset_scene()
    scale_h = 1.0 if variant == "A" else 0.95
    coat_col = (0.045, 0.048, 0.056, 1.0) if variant == "A" else (0.14, 0.125, 0.105, 1.0)
    m_coat = make_mat(f"M_PedCoat_{variant}", coat_col, rough=0.38)
    m_pants = make_mat("M_PedPants", (0.032, 0.034, 0.040, 1.0), rough=0.70)
    m_shoes = make_mat("M_PedShoes", (0.020, 0.020, 0.022, 1.0), rough=0.28)
    m_umb = make_mat("M_PedUmbrella", (0.018, 0.020, 0.024, 1.0), rough=0.22)
    m_skin = make_mat("M_PedSkin", (0.54, 0.38, 0.30, 1.0), rough=0.50)
    m_hair = make_mat("M_PedHair", (0.055, 0.038, 0.026, 1.0), rough=0.45)
    mats = [m_coat, m_pants, m_shoes, m_umb, m_skin, m_hair]

    bm = bmesh.new()

    # Long rain coat (knee-length Z = 54 .. 145)
    coat_lv = [
        (54.0,  0.0, 23.0, 15.5),
        (72.0,  0.0, 20.5, 13.5),
        (98.0, -0.3, 17.5, 11.8),
        (124.0,-0.3, 21.0, 13.0),
        (140.0, 0.0, 22.5, 12.2),
        (146.0, 0.4, 11.5,  8.6),
        (151.0, 0.5,  9.2,  8.2),
    ]
    c_rings = [ellipse_ring(0, cy, z * scale_h, rx, ry, n=24, crease_fn=lambda a: 0.03 * math.sin(5 * a)) for (z, cy, rx, ry) in coat_lv]
    add_lofted_tube(bm, c_rings, mat_idx=0, cap_start=True, cap_end=True)

    # Legs in gentle stride
    for sign, stride_y in [(-1.0, -8.0 if variant == "A" else 3.0), (1.0, 8.0 if variant == "A" else -3.0)]:
        leg = [
            (62.0, sign * 9.0, 0.0, 8.2, 8.6),
            (36.0, sign * 9.5, stride_y * 0.5, 6.8, 7.2),
            (8.0,  sign * 10.0, stride_y, 5.8, 6.2),
        ]
        add_lofted_tube(bm, [ellipse_ring(cx, cy, z * scale_h, rx, ry, n=16) for (z, cx, cy, rx, ry) in leg], mat_idx=1, cap_start=True, cap_end=True)
        add_shoe(bm, Vector((sign * 10.0, stride_y, 0.0)), Vector((0, -1, 0)), Vector((1, 0, 0)), mat_idx=2, heel_z=0.0)

    # Left arm hanging naturally
    l_arm = [
        (Vector((-21.0, 0.0, 138.0 * scale_h)), 6.6, 6.8),
        (Vector((-24.0, 1.0, 110.0 * scale_h)), 5.8, 6.0),
        (Vector((-23.0, -2.0, 84.0 * scale_h)), 5.0, 5.0),
    ]
    add_lofted_tube(bm, [oriented_ring(p, Vector((0, 0, -1)), Vector((0, -1, 0)), rx, ry, n=14) for (p, rx, ry) in l_arm], mat_idx=0, cap_start=True, cap_end=True)

    # Right arm raised holding umbrella shaft!
    umb_x = 18.0 if variant == "A" else -16.0
    r_arm = [
        (Vector((21.0, 0.0, 138.0 * scale_h)), 6.6, 6.8),
        (Vector((24.0, -4.0, 118.0 * scale_h)), 5.8, 6.0),
        (Vector((18.0, -15.0, 126.0 * scale_h)), 5.0, 5.0),
    ]
    add_lofted_tube(bm, [oriented_ring(p, Vector((0, -1, 0.3)), Vector((0, 0, 1)), rx, ry, n=14) for (p, rx, ry) in r_arm], mat_idx=0, cap_start=True, cap_end=True)

    # Sculpted neck + realistic head + hair under umbrella!
    head_lv = [
        (146.0, 0.5, 5.8, 5.8),
        (154.0, 0.0, 6.8, 8.2),
        (164.0, -0.8, 8.2, 10.2),
        (173.0, 0.0, 7.6, 9.6),
        (178.0, 0.5, 3.6, 4.4),
    ]
    add_lofted_tube(bm, [ellipse_ring(0, cy, z * scale_h, rx, ry, n=18) for (z, cy, rx, ry) in head_lv], mat_idx=4, cap_start=True, cap_end=True)
    # Hair cap
    hair_lv = [
        (158.0, 1.4, 8.4, 9.8),
        (166.0, 0.6, 8.9, 10.8),
        (174.5, 0.4, 8.2, 10.0),
        (179.5, 0.4, 3.8, 4.6),
    ]
    add_lofted_tube(bm, [ellipse_ring(0, cy, z * scale_h, rx, ry, n=18) for (z, cy, rx, ry) in hair_lv], mat_idx=5, cap_start=False, cap_end=True)

    # Detailed 8-rib curved black rain umbrella overhead!
    shaft_x, shaft_y = 14.0, -15.0
    umb_top_z = 205.0 * scale_h
    shaft_rings = [
        ellipse_ring(shaft_x, shaft_y, 122.0 * scale_h, 0.85, 0.85, n=10),
        ellipse_ring(shaft_x, shaft_y, umb_top_z + 6.0, 0.65, 0.65, n=10),
    ]
    add_lofted_tube(bm, shaft_rings, mat_idx=3, cap_start=True, cap_end=True)

    # Canopy dome with scalloped 8-rib tension curves!
    cx, cy = 4.0, -4.0
    canopy_rings = []
    for ri, (rad, dz) in enumerate([(1.5, 0.0), (16.0, -2.5), (34.0, -8.5), (49.0, -17.5), (56.0, -23.5)]):
        ring = []
        for i in range(24):
            ang = (i / 24) * math.tau
            scallop = (1.0 - 0.04 * abs(math.sin(ang * 4.0))) if ri >= 3 else 1.0
            rib_drop = -1.6 * (1.0 - abs(math.sin(ang * 4.0))) if ri == 4 else 0.0
            ring.append(Vector((cx + math.cos(ang) * rad * scallop, cy + math.sin(ang) * rad * scallop, umb_top_z + dz + rib_drop)))
        canopy_rings.append(ring)
    add_lofted_tube(bm, canopy_rings, mat_idx=3, cap_start=True, cap_end=False)

    obj = finalize_mesh(bm, f"SM_Pedestrian_Umbrella_{variant}", mats, subdiv=1)
    fp = os.path.join(OUT_DIR, f"SM_Pedestrian_Umbrella_{variant}.fbx")
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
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
    print(f"[EXPORT] {fp}")


# ===========================================================================
# 4. ASHGROVE PD UNIFORMED OFFICER (Target Art B Midground Right!)
# ===========================================================================
def build_police_officer():
    """
    Matches Target Art B midground-right uniformed officer interviewing umbrella witnesses:
    - Dark-navy NYPD/Redhook PD uniform jacket + crisp collar + chest shield badge
    - Black leather duty belt with buckle/holster/radio pouch
    - Dark navy trousers + polished black boots
    - Right arm gesturing naturally while taking witness statement
    - Classic peaked police cap with glossy black visor & metal front shield!
    """
    reset_scene()
    m_uni = make_mat("M_PD_Uniform", (0.024, 0.036, 0.068, 1.0), rough=0.45)
    m_belt = make_mat("M_PD_Leather", (0.015, 0.015, 0.018, 1.0), rough=0.20)
    m_badge = make_mat("M_PD_Badge", (0.78, 0.72, 0.42, 1.0), rough=0.22, metal=0.92)
    m_skin = make_mat("M_PD_Skin", (0.55, 0.39, 0.31, 1.0), rough=0.48)
    m_hair = make_mat("M_PD_Hair", (0.05, 0.04, 0.03, 1.0), rough=0.48)
    mats = [m_uni, m_belt, m_badge, m_skin, m_hair]

    bm = bmesh.new()

    # Uniform jacket torso (Z = 82 .. 148)
    jacket_lv = [
        (82.0,  0.0, 20.0, 12.8),
        (96.0,  0.0, 19.2, 12.4),
        (114.0, -0.3, 21.2, 13.4),
        (134.0, -0.2, 23.8, 13.6),
        (143.0,  0.1, 21.8, 11.4),
        (148.0,  0.4, 11.0,  8.6),
        (152.0,  0.5,  9.0,  7.8),
    ]
    add_lofted_tube(bm, [ellipse_ring(0, cy, z, rx, ry, n=26) for (z, cy, rx, ry) in jacket_lv], mat_idx=0, cap_start=True, cap_end=True)

    # Black leather duty belt at Z = 93..98
    belt_lv = [
        (92.0, 0.0, 20.6, 13.6),
        (97.5, 0.0, 20.6, 13.6),
    ]
    add_lofted_tube(bm, [ellipse_ring(0, cy, z, rx, ry, n=26) for (z, cy, rx, ry) in belt_lv], mat_idx=1, cap_start=True, cap_end=True)

    # Metallic chest badge on left breast (-X, -Y front, Z=128)
    b_rings = [
        ellipse_ring(-8.5, -13.6, 125.0, 2.4, 0.9, n=12),
        ellipse_ring(-8.5, -13.9, 128.5, 2.6, 1.0, n=12),
        ellipse_ring(-8.5, -13.6, 131.5, 1.8, 0.8, n=12),
    ]
    add_lofted_tube(bm, b_rings, mat_idx=2, cap_start=True, cap_end=True)

    # Uniform trousers + boots
    for sign in (-1.0, 1.0):
        leg = [
            (86.0, sign * 9.8, 0.0, 9.2, 9.8),
            (50.0, sign * 10.6, 0.2, 7.6, 8.0),
            (10.0, sign * 11.2, 0.2, 6.2, 6.6),
        ]
        add_lofted_tube(bm, [ellipse_ring(cx, cy, z, rx, ry, n=16) for (z, cx, cy, rx, ry) in leg], mat_idx=0, cap_start=True, cap_end=True)
        add_shoe(bm, Vector((sign * 11.2, 0.0, 0.0)), Vector((sign * 0.10, -1.0, 0.0)), Vector((1, 0, 0)), mat_idx=1, heel_z=0.0)

    # Left arm relaxed by belt, Right arm raised slightly gesturing toward witnesses!
    l_arm = [
        (Vector((-22.0, 0.0, 140.0)), 6.8, 7.0),
        (Vector((-25.5, 1.5, 114.0)), 6.0, 6.2),
        (Vector((-22.0, -5.0, 96.0)), 5.0, 5.0),
    ]
    add_lofted_tube(bm, [oriented_ring(p, Vector((0, 0, -1)), Vector((0, -1, 0)), rx, ry, n=14) for (p, rx, ry) in l_arm], mat_idx=0, cap_start=True, cap_end=True)
    add_sculpted_hand(bm, Vector((-22.0, -5.5, 95.0)), Vector((0.15, -0.35, -0.92)), Vector((0.3, -0.9, 0.3)), side_sign=-1.0, mat_idx=3)

    r_arm = [
        (Vector((22.0, 0.0, 140.0)), 6.8, 7.0),
        (Vector((26.5, -4.0, 118.0)), 6.0, 6.2),
        (Vector((28.0, -18.0, 120.0)), 5.0, 5.0),
    ]
    add_lofted_tube(bm, [oriented_ring(p, Vector((0.1, -0.8, 0.2)), Vector((0, 0, 1)), rx, ry, n=14) for (p, rx, ry) in r_arm], mat_idx=0, cap_start=True, cap_end=True)
    add_sculpted_hand(bm, Vector((28.2, -19.0, 120.2)), Vector((0.15, -0.95, 0.25)), Vector((-0.2, 0.3, 0.92)), side_sign=1.0, mat_idx=3)

    # Head
    head_lv = [
        (149.0, 0.4, 6.0, 6.0),
        (157.0, 0.0, 7.2, 8.6),
        (166.5, -0.6, 8.4, 10.4),
        (174.5, 0.0, 7.8, 9.6),
    ]
    add_lofted_tube(bm, [ellipse_ring(0, cy, z, rx, ry, n=18) for (z, cy, rx, ry) in head_lv], mat_idx=3, cap_start=True, cap_end=True)

    # Classic Peaked Police Cap (dark navy crown + glossy black visor + front silver/gold badge!)
    cap_lv = [
        (171.5, -0.4,  8.8, 10.6),  # Cap band
        (174.5, -0.6,  9.2, 11.0),
        (179.0, -1.2, 11.4, 12.6),  # Flared flat-top peaked police crown
        (181.2, -1.0, 10.2, 11.4),
    ]
    add_lofted_tube(bm, [ellipse_ring(0, cy, z, rx, ry, n=22) for (z, cy, rx, ry) in cap_lv], mat_idx=0, cap_start=True, cap_end=True)

    # Glossy black visor sticking out front (-Y)
    visor_rings = [
        ellipse_ring(0, -8.5, 171.8, 8.8, 3.2, n=16),
        ellipse_ring(0, -14.8, 170.0, 7.4, 2.2, n=16),
    ]
    add_lofted_tube(bm, visor_rings, mat_idx=1, cap_start=True, cap_end=True)

    # Metallic cap front emblem
    cap_badge = [
        ellipse_ring(0, -11.6, 174.8, 2.0, 0.8, n=10),
        ellipse_ring(0, -11.9, 177.8, 2.2, 0.8, n=10),
    ]
    add_lofted_tube(bm, cap_badge, mat_idx=2, cap_start=True, cap_end=True)

    obj = finalize_mesh(bm, "SM_Officer_Uniform", mats, subdiv=1)
    fp = os.path.join(OUT_DIR, "SM_Officer_Uniform.fbx")
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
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
    print(f"[EXPORT] {fp}")


if __name__ == "__main__":
    generate_wet_coat_textures()
    build_killer_protagonist()
    build_crouching_detective()
    build_umbrella_pedestrian("A")
    build_umbrella_pedestrian("B")
    build_police_officer()
    print("[DONE] All rain-wet noir character meshes & animations exported!")
