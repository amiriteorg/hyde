"""
Blender 5.3.1 AAA Redhook Architectural & Prop Art Kit Generator
----------------------------------------------------------------
Generates UV-mapped FBX hero landmarks & crisp procedural PNG textures so
Unreal Engine 5.9's L_Redhook_Main matches the Hyde: Redhook concept art:
  1. SM_Corliss_PorticoHall.fbx     — Red-brick Neo-Georgian college hall w/ limestone columns, steps, fence & warm windows
  2. SM_Corliss_ClockTower.fbx      — Neo-Georgian brick clock tower w/ illuminated clock face & copper cupola
  3. SM_Brooklyn_Brownstone.fbx     — 4-story red-brick brownstone w/ granite stoop, wrought-iron fire escapes & AC units
  4. SM_Redhook_SuspensionBridge.fbx— Twin-tower steel truss Manhattan/Brooklyn suspension bridge w/ main & suspender cables
  5. SM_SalsDiner_Corner.fbx        — Iconic corner "SAL'S DINER" w/ green-patina fascia, glowing interior booths & counters
  6. SM_Alley_BrickFlank.fbx        — Weathered red-brick alley building flank w/ pipes, service doors & fire-escape stairs
  7. SM_Gooseneck_Streetlamp.fbx    — NYC curved cobra-head sodium streetlamp
  8. SM_AutumnTree.fbx              — Wet urban autumn tree w/ branching trunk & amber-russet foliage canopy
  9. SM_EvidenceTent_01.fbx / _02   — Crisp A-frame yellow forensic markers printed "01" and "02"
 10. SM_StormGrate.fbx, SM_RooftopWaterTower.fbx, SM_HarborCrane.fbx, SM_RecyclingBin.fbx, SM_AutumnLeaves_Cluster.fbx
 11. High-res 2D textures: T_CrimeTape_DNC.png, T_SalsDiner_Sign.png, T_Evidence_01.png, T_Evidence_02.png,
     T_Luminol_WipeArcs.png, T_ClockFace.png, T_SteamPuff.png, T_RainStreaks.png, T_AutumnLeaf.png
"""
import os
import math
import random
import bpy
import bmesh
from mathutils import Vector, Matrix
import numpy as np

OUT_ROOT = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/RedhookArtKit"
MESH_DIR = os.path.join(OUT_ROOT, "Meshes")
TEX_DIR  = os.path.join(OUT_ROOT, "Textures")
os.makedirs(MESH_DIR, exist_ok=True)
os.makedirs(TEX_DIR, exist_ok=True)

# ---------------------------------------------------------------------------
# 1. CRISP PROCEDURAL TEXTURES (NUMPY + BUILT-IN 5x7 PIXEL FONT -> SMOOTH UPSCALED PNG)
# ---------------------------------------------------------------------------
FONT_5X7 = {
    "A": ["01110","10001","10001","11111","10001","10001","10001"],
    "B": ["11110","10001","10001","11110","10001","10001","11110"],
    "C": ["01111","10000","10000","10000","10000","10000","01111"],
    "D": ["11110","10001","10001","10001","10001","10001","11110"],
    "E": ["11111","10000","10000","11110","10000","10000","11111"],
    "F": ["11111","10000","10000","11110","10000","10000","10000"],
    "G": ["01111","10000","10000","10111","10001","10001","01110"],
    "H": ["10001","10001","10001","11111","10001","10001","10001"],
    "I": ["11111","00100","00100","00100","00100","00100","11111"],
    "L": ["10000","10000","10000","10000","10000","10000","11111"],
    "M": ["10001","11011","10101","10001","10001","10001","10001"],
    "N": ["10001","11001","10101","10011","10001","10001","10001"],
    "O": ["01110","10001","10001","10001","10001","10001","01110"],
    "P": ["11110","10001","10001","11110","10000","10000","10000"],
    "R": ["11110","10001","10001","11110","10100","10010","10001"],
    "S": ["01111","10000","10000","01110","00001","00001","11110"],
    "T": ["11111","00100","00100","00100","00100","00100","00100"],
    "U": ["10001","10001","10001","10001","10001","10001","01110"],
    "V": ["10001","10001","10001","10001","10001","01010","00100"],
    "W": ["10001","10001","10001","10001","10101","11011","10001"],
    "Y": ["10001","10001","01010","00100","00100","00100","00100"],
    "0": ["01110","10011","10101","10101","11001","10001","01110"],
    "1": ["00100","01100","00100","00100","00100","00100","01110"],
    "2": ["01110","10001","00001","00110","01000","10000","11111"],
    "3": ["11110","00001","00001","01110","00001","00001","11110"],
    "9": ["01110","10001","10001","01111","00001","00001","01110"],
    "'": ["00100","00100","00000","00000","00000","00000","00000"],
    " ": ["00000","00000","00000","00000","00000","00000","00000"],
}

def draw_text(img, text, cx, cy, scale_x, scale_y, color):
    """Draws bold crisp block typography centered at (cx, cy) into float32 RGB/RGBA image (top-down row coords)."""
    h, w = img.shape[:2]
    char_w = 6 * scale_x
    total_w = len(text) * char_w - scale_x
    total_h = 7 * scale_y
    x0 = int(cx - total_w * 0.5)
    y0 = int(cy - total_h * 0.5)
    for ci, ch in enumerate(text.upper()):
        grid = FONT_5X7.get(ch, FONT_5X7[" "])
        for r, row in enumerate(grid):
            for c, bit in enumerate(row):
                if bit == "1":
                    px0 = max(0, x0 + ci * char_w + c * scale_x)
                    px1 = min(w, px0 + scale_x)
                    py0 = max(0, y0 + r * scale_y)
                    py1 = min(h, py0 + scale_y)
                    if px1 > px0 and py1 > py0:
                        img[py0:py1, px0:px1, :len(color)] = color

def save_rgba_png(arr_topdown, filename):
    h, w, c = arr_topdown.shape
    rgba = np.ones((h, w, 4), dtype=np.float32)
    rgba[:, :, :c] = np.clip(arr_topdown, 0.0, 1.0)
    # Flip vertically because Blender Image.pixels is bottom-up
    rgba = rgba[::-1, :, :].copy()
    img = bpy.data.images.new(name=filename, width=w, height=h, alpha=(c == 4))
    img.pixels.foreach_set(rgba.ravel())
    img.filepath_raw = os.path.join(TEX_DIR, filename)
    img.file_format = "PNG"
    img.save()
    bpy.data.images.remove(img)

def generate_all_textures():
    # A. Yellow "CRIME SCENE DO NOT CROSS" police barrier tape (1024x128)
    tape = np.zeros((128, 1024, 3), dtype=np.float32)
    tape[:, :, :] = (0.78, 0.58, 0.05)
    # Subtle rain grime & crinkled shading along tape edges
    yy, xx = np.mgrid[0:128, 0:1024].astype(np.float32)
    grime = 1.0 - 0.14 * np.sin(xx * 0.045) * np.cos(yy * 0.06) - 0.12 * (np.abs(yy - 64.0) / 64.0) ** 2
    tape *= grime[:, :, None]
    tape[:7, :] *= 0.65; tape[-7:, :] *= 0.65
    draw_text(tape, "CRIME SCENE DO NOT CROSS", 512, 64, 6, 11, (0.04, 0.04, 0.04))
    save_rgba_png(tape, "T_CrimeTape_DNC.png")

    # B. Weathered green-steel "SAL'S DINER" fascia sign (1024x256)
    sign = np.zeros((256, 1024, 3), dtype=np.float32)
    sign[:, :, :] = (0.14, 0.19, 0.17)
    yy, xx = np.mgrid[0:256, 0:1024].astype(np.float32)
    rust = np.clip(np.sin(xx * 0.03) * np.cos(yy * 0.05) * 0.5 + 0.5, 0, 1) * np.clip((48.0 - yy) / 48.0, 0, 1)
    sign[:, :, 0] += rust * 0.16; sign[:, :, 1] += rust * 0.06; sign[:, :, 2] -= rust * 0.04
    # Horizontal weathered steel panel seam & rain streaks
    streaks = 0.90 + 0.10 * np.sin(xx * 0.19) * np.sin(xx * 0.047)
    sign *= streaks[:, :, None]
    sign[:12, :] *= 0.55; sign[-14:, :] *= 0.55
    draw_text(sign, "SAL'S DINER", 512, 134, 13, 21, (0.68, 0.65, 0.57))
    save_rgba_png(sign, "T_SalsDiner_Sign.png")

    # C. Crisp yellow forensic evidence tents "01" and "02" (512x512)
    for num in ("01", "02"):
        tent = np.zeros((512, 512, 3), dtype=np.float32)
        tent[:, :, :] = (0.86, 0.68, 0.06)
        yy, xx = np.mgrid[0:512, 0:512].astype(np.float32)
        tent *= (0.92 + 0.08 * np.cos(yy * 0.015))[:, :, None]
        tent[:18, :] *= 0.72; tent[-18:, :] *= 0.72
        draw_text(tent, num, 256, 275, 28, 36, (0.04, 0.04, 0.04))
        save_rgba_png(tent, f"T_Evidence_{num}.png")

    # D. Authentic curved Luminol rag-wipe arcs (1024x1024 RGBA — matches Target Art B!)
    lum = np.zeros((1024, 1024, 4), dtype=np.float32)
    yy, xx = np.mgrid[0:1024, 0:1024].astype(np.float32)
    nx = (xx - 512.0) / 512.0
    ny = (yy - 512.0) / 512.0
    # Curved cloth-wipe spiral/arc strokes + pooled center!
    cx1, cy1 = nx + 0.05, ny + 0.08
    rad = np.sqrt(cx1 * cx1 + cy1 * cy1)
    ang = np.arctan2(cy1, cx1)
    # Concentric streaky wipe rings (rag swiped blood across cobbles!)
    ring_waves = (
        np.exp(-((rad - 0.54) / 0.14) ** 2) * (0.55 + 0.45 * np.sin(rad * 68.0 + np.sin(ang * 3.0) * 1.4))
        + np.exp(-((rad - 0.30) / 0.18) ** 2) * (0.45 + 0.55 * np.cos(rad * 52.0 - ang * 2.0))
    )
    arc_cut = np.clip((np.cos(ang - 0.4) + 0.55) * 1.15, 0.0, 1.0)
    center_pool = np.exp(-(rad / 0.36) ** 2) * (0.65 + 0.35 * np.sin(nx * 24.0) * np.cos(ny * 22.0))
    # Subtle micro-noise breakup so cobbles show crisply beneath
    micro = 0.72 + 0.28 * np.sin(nx * 47.0 + ny * 31.0) * np.cos(nx * 29.0 - ny * 53.0)
    alpha = np.clip((ring_waves * arc_cut * 0.95 + center_pool * 0.72) * micro, 0.0, 1.0)
    # Soft outer feather
    alpha *= np.clip((0.92 - rad) * 3.5, 0.0, 1.0)
    # White-cyan core fading to electric 395nm indigo-blue outer fringe!
    lum[:, :, 0] = np.clip(0.32 + alpha * 0.58, 0.0, 1.0)
    lum[:, :, 1] = np.clip(0.68 + alpha * 0.30, 0.0, 1.0)
    lum[:, :, 2] = 1.0
    lum[:, :, 3] = alpha
    save_rgba_png(lum, "T_Luminol_WipeArcs.png")

    # E. Corliss Clock Tower illuminated clock face (512x512 RGB)
    clk = np.zeros((512, 512, 3), dtype=np.float32)
    yy, xx = np.mgrid[0:512, 0:512].astype(np.float32)
    dx, dy = (xx - 256.0) / 256.0, (yy - 256.0) / 256.0
    r = np.sqrt(dx * dx + dy * dy)
    clk[:, :, :] = (0.14, 0.13, 0.12)
    face = r < 0.88
    clk[face] = (0.94, 0.86, 0.68)
    ring = (r > 0.84) & (r < 0.92)
    clk[ring] = (0.12, 0.10, 0.09)
    # 12 hour ticks
    for h_i in range(12):
        a = h_i * math.pi / 6.0
        for t in np.linspace(0.68, 0.82, 40):
            px, py = int(256 + math.cos(a) * t * 256), int(256 + math.sin(a) * t * 256)
            clk[max(0,py-4):min(512,py+5), max(0,px-4):min(512,px+5)] = (0.08, 0.07, 0.06)
    # Clock hands set to 21:40 (9:40 PM — matching DAY 1 · 21:40 · RAIN!)
    for ang_deg, length, thick in [(200.0, 0.46, 7), (150.0, 0.66, 5)]:
        a = math.radians(ang_deg)
        for t in np.linspace(0.0, length, 140):
            px, py = int(256 + math.cos(a) * t * 256), int(256 + math.sin(a) * t * 256)
            clk[max(0,py-thick):min(512,py+thick+1), max(0,px-thick):min(512,px+thick+1)] = (0.06, 0.05, 0.05)
    save_rgba_png(clk, "T_ClockFace.png")

    # F. Billowing translucent manhole steam plume (512x512 RGBA)
    st = np.zeros((512, 512, 4), dtype=np.float32)
    yy, xx = np.mgrid[0:512, 0:512].astype(np.float32)
    u = (xx - 256.0) / 256.0
    v = yy / 512.0  # 0=top, 1=bottom (manhole grate!)
    # Plume narrows at bottom grate, widens & wisps as it rises
    half_w = 0.22 + (1.0 - v) * 0.42
    radial = np.exp(-((u / half_w) ** 2) * 2.2)
    vert = np.clip(v * 3.8, 0.0, 1.0) * np.clip((1.0 - v) * 2.2, 0.0, 1.0)
    wisps = (
        0.55
        + 0.25 * np.sin(u * 12.0 + v * 9.0) * np.cos(u * 7.0 - v * 14.0)
        + 0.20 * np.sin(u * 23.0 - v * 19.0)
    )
    a = np.clip(radial * vert * wisps * 0.85, 0.0, 1.0)
    st[:, :, :3] = (0.76, 0.80, 0.84)
    st[:, :, 3] = a
    save_rgba_png(st, "T_SteamPuff.png")

    # G. Subtle diagonal falling rain streaks (512x512 RGBA)
    rain = np.zeros((512, 512, 4), dtype=np.float32)
    rng = random.Random(42)
    for _ in range(135):
        rx = rng.randint(10, 500)
        ry = rng.randint(10, 440)
        rlen = rng.randint(36, 86)
        inten = rng.uniform(0.18, 0.42)
        for s in range(rlen):
            py = ry + s
            px = int(rx - s * 0.14)
            if 0 <= py < 512 and 0 <= px < 512:
                fade = math.sin(math.pi * s / rlen)
                rain[py, px, :3] = (0.74, 0.80, 0.86)
                rain[py, px, 3] = max(rain[py, px, 3], inten * fade)
    save_rgba_png(rain, "T_RainStreaks.png")

    # H. Classic Police Cruiser "ASHGROVE PD" door/hood texture (512x512 RGB)
    pd = np.zeros((512, 512, 3), dtype=np.float32)
    pd[:, :, :] = (0.05, 0.075, 0.135)
    pd[210:290, :] = (0.82, 0.84, 0.86)
    draw_text(pd, "ASHGROVE PD", 256, 250, 5, 7, (0.06, 0.10, 0.18))
    save_rgba_png(pd, "T_PoliceLivery.png")

    print("[ArtKit] Generated all 9 crisp procedural textures!")

# ---------------------------------------------------------------------------
# 2. BLENDER CLEAN GEOMETRY HELPERS (METERS -> UE5 CENTIMETERS ON EXPORT)
# ---------------------------------------------------------------------------
def new_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)

def make_mat(name, col=(0.5, 0.5, 0.5, 1.0)):
    m = bpy.data.materials.get(name)
    if not m:
        m = bpy.data.materials.new(name)
        m.use_nodes = True
        bsdf = m.node_tree.nodes.get("Principled BSDF")
        if bsdf:
            bsdf.inputs["Base Color"].default_value = col
    return m

def add_box(bm, center, size, mat_idx=0, rot_z=0.0, rot_x=0.0, rot_y=0.0):
    """Adds a UV-box-projected cuboid in meters (1.0 m = 100 cm in UE5)."""
    sx, sy, sz = size
    m_scale = Matrix.Diagonal((sx, sy, sz, 1.0))
    m_rot = Matrix.Rotation(math.radians(rot_z), 4, 'Z') @ Matrix.Rotation(math.radians(rot_y), 4, 'Y') @ Matrix.Rotation(math.radians(rot_x), 4, 'X')
    m_trans = Matrix.Translation(center)
    res = bmesh.ops.create_cube(bm, size=1.0, matrix=m_trans @ m_rot @ m_scale)
    verts = set(res["verts"])
    for f in bm.faces:
        if all(v in verts for v in f.verts):
            f.material_index = mat_idx

def add_cyl(bm, center, radius, height, segs=16, mat_idx=0, rot_x=0.0, rot_y=0.0, rot_z=0.0):
    m_rot = Matrix.Rotation(math.radians(rot_z), 4, 'Z') @ Matrix.Rotation(math.radians(rot_y), 4, 'Y') @ Matrix.Rotation(math.radians(rot_x), 4, 'X')
    m_trans = Matrix.Translation(center)
    res = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=segs, radius1=radius, radius2=radius, depth=height, matrix=m_trans @ m_rot)
    verts = set(res["verts"])
    for f in bm.faces:
        if all(v in verts for v in f.verts):
            f.material_index = mat_idx

def box_uv_project(bm, uv_scale=0.35):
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

def export_bmesh(bm, name, mat_names, uv_scale=0.35, custom_uv_fn=None):
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    if custom_uv_fn:
        custom_uv_fn(bm)
    else:
        box_uv_project(bm, uv_scale=uv_scale)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    for mn in mat_names:
        mesh.materials.append(make_mat(mn))
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    out_path = os.path.join(MESH_DIR, f"{name}.fbx")
    bpy.ops.export_scene.fbx(filepath=out_path, use_selection=True, global_scale=1.0, mesh_smooth_type="FACE")
    bpy.data.objects.remove(obj, do_unlink=True)
    bpy.data.meshes.remove(mesh)
    print(f"[ArtKit] Exported {name}.fbx")

# ---------------------------------------------------------------------------
# 3. HERO LANDMARK MESH BUILDERS
# ---------------------------------------------------------------------------

def build_corliss_portico_hall():
    """Target Art A Left: Neo-Georgian Red-Brick Corliss College Hall w/ stone portico columns, steps, fence & warm windows!"""
    new_scene()
    bm = bmesh.new()
    # Mats: 0=Brick, 1=Limestone, 2=DarkIron, 3=WarmWindow, 4=DarkWood, 5=SlateRoof
    # Main brick facade (width X=22m, depth Y=14m, height Z=15m; front faces +Y at Y=+7.0)
    add_box(bm, (0, 0, 7.5), (22.0, 14.0, 15.0), 0)
    # Limestone foundation plinth, belt courses & heavy top dentil cornice
    add_box(bm, (0, 0.1, 1.1), (22.4, 14.3, 2.2), 1)
    add_box(bm, (0, 0.15, 6.2), (22.4, 14.4, 0.45), 1)
    add_box(bm, (0, 0.25, 14.8), (22.8, 14.8, 0.95), 1)
    add_box(bm, (0, 0.0, 15.8), (21.6, 13.6, 1.1), 5)  # pitched parapet/mansard cap

    # Classical Stone Portico Entrance projecting onto sidewalk (+Y = +7.0..+9.4)
    add_box(bm, (-3.0, 8.1, 0.8), (7.6, 2.8, 1.6), 1)     # portico landing platform
    for st in range(5):
        add_box(bm, (-3.0, 9.5 + st * 0.34, 0.16 * (5 - st) - 0.08), (5.8, 0.38, 0.18), 1)  # wide granite steps!
    # 4 Fluted classical limestone columns supporting stone entablature & balustrade!
    for cx in (-5.6, -4.1, -1.9, -0.4):
        add_cyl(bm, (cx, 8.85, 3.85), 0.30, 4.5, 16, 1)
        add_box(bm, (cx, 8.85, 1.75), (0.82, 0.82, 0.32), 1)
        add_box(bm, (cx, 8.85, 6.15), (0.86, 0.86, 0.32), 1)
    add_box(bm, (-3.0, 8.15, 6.55), (8.2, 3.0, 0.65), 1)  # portico pediment/entablature
    add_box(bm, (-3.0, 8.15, 7.25), (7.8, 2.6, 0.55), 1)  # rooftop stone balustrade
    # Warm-lit arched doorway & wooden double doors recessed under portico
    add_box(bm, (-3.0, 7.05, 3.3), (2.4, 0.22, 3.6), 4)
    add_box(bm, (-3.0, 7.10, 5.15), (2.3, 0.16, 0.85), 3)  # warm arched fanlight transom!

    # Warm-lit Georgian mullioned windows across 3 floors
    win_xs = [-8.6, 2.2, 5.2, 8.2]
    for floor_z in (3.7, 8.9, 12.4):
        for wx in (win_xs + ([-5.4, -3.0, -0.6] if floor_z > 6.0 else [])):
            # Recessed dark sash frame + limestone sill/lintel + glowing warm pane
            add_box(bm, (wx, 7.06, floor_z), (1.55, 0.18, 2.45), 2)
            add_box(bm, (wx, 7.12, floor_z), (1.28, 0.12, 2.15), 3)
            add_box(bm, (wx, 7.18, floor_z - 1.32), (1.78, 0.35, 0.22), 1)
            add_box(bm, (wx, 7.18, floor_z + 1.35), (1.78, 0.32, 0.28), 1)
            # Mullion crossbars
            add_box(bm, (wx, 7.20, floor_z), (1.30, 0.06, 0.08), 2)
            add_box(bm, (wx, 7.20, floor_z), (0.08, 0.06, 2.20), 2)

    # Wrought-iron courtyard fence flanking portico steps (Y = +10.2)
    for fx in (-10.8, -7.2, 1.2, 5.6, 10.6):
        add_box(bm, (fx, 10.1, 0.75), (0.28, 0.28, 1.5), 1)
    for x_start, x_end in [(-10.6, -7.3), (1.3, 10.5)]:
        add_box(bm, ((x_start + x_end) * 0.5, 10.1, 1.28), (x_end - x_start, 0.06, 0.06), 2)
        add_box(bm, ((x_start + x_end) * 0.5, 10.1, 0.25), (x_end - x_start, 0.06, 0.06), 2)
        n_bars = int((x_end - x_start) / 0.28)
        for bi in range(n_bars):
            bx = x_start + bi * 0.28
            add_box(bm, (bx, 10.1, 0.78), (0.035, 0.035, 1.25), 2)

    export_bmesh(bm, "SM_Corliss_PorticoHall",
                 ["M_Kit_Brick", "M_Kit_Limestone", "M_Kit_Iron", "M_Kit_WarmWindow", "M_Kit_DarkWood", "M_Kit_Slate"])


def build_corliss_clock_tower():
    """Target Art A Background Left: Neo-Georgian Brick Corliss Clock Tower w/ glowing clock face & cupola!"""
    new_scene()
    bm = bmesh.new()
    # Mats: 0=Brick, 1=Limestone, 2=ClockFace, 3=CopperSlate, 4=WarmWindow
    add_box(bm, (0, 0, 14.0), (8.2, 8.2, 28.0), 0)
    # Stone quoins / cornices
    for z in (10.0, 20.5, 27.6):
        add_box(bm, (0, 0, z), (8.8, 8.8, 0.65), 1)
    # Clock stage (Z = 21..27) with glowing round clock dials on all 4 sides!
    for yaw in (0, 90, 180, 270):
        rad = math.radians(yaw)
        cx, cy = math.sin(rad) * 4.18, math.cos(rad) * 4.18
        add_cyl(bm, (cx, cy, 24.0), 1.85, 0.22, 24, 1, rot_x=90.0, rot_z=-yaw)
        add_cyl(bm, (cx * 1.02, cy * 1.02, 24.0), 1.62, 0.14, 24, 2, rot_x=90.0, rot_z=-yaw)
    # Tall arched brick windows below clock
    for wx in (-1.6, 1.6):
        add_box(bm, (wx, 4.15, 15.0), (1.1, 0.18, 3.6), 4)
        add_box(bm, (4.15, wx, 15.0), (0.18, 1.1, 3.6), 4)
    # Octagonal Belfry & Domed Cupola (Z = 28..37)
    add_box(bm, (0, 0, 30.2), (6.0, 6.0, 4.4), 1)
    add_cyl(bm, (0, 0, 34.0), 2.8, 3.6, 12, 3)
    add_cyl(bm, (0, 0, 36.8), 0.85, 2.2, 12, 3)
    add_cyl(bm, (0, 0, 39.0), 0.12, 2.6, 8, 1)

    export_bmesh(bm, "SM_Corliss_ClockTower",
                 ["M_Kit_Brick", "M_Kit_Limestone", "M_Kit_ClockFace", "M_Kit_Slate", "M_Kit_WarmWindow"])


def build_brooklyn_brownstone():
    """Target Art A Right: Classic 4-story Red-Brick Brooklyn Brownstone w/ Stoop, Wrought-Iron Fire Escapes & AC units!"""
    new_scene()
    bm = bmesh.new()
    # Mats: 0=Brick, 1=Limestone, 2=DarkIron, 3=WarmWindow, 4=DarkWindow, 5=DarkWood
    # Building mass (width X=18m, depth Y=13m, height Z=15.5m; front faces -Y at Y=-6.5)
    add_box(bm, (0, 0, 7.75), (18.0, 13.0, 15.5), 0)
    add_box(bm, (0, -0.1, 1.3), (18.3, 13.3, 2.6), 1)      # rusticated brownstone basement base
    add_box(bm, (0, -0.25, 15.4), (18.6, 13.6, 0.85), 2)   # heavy dark bracketed roof cornice!

    # Brownstone Stoop & Front Entryway (right side X=+5.0, projecting to Y=-8.4)
    add_box(bm, (5.0, -7.2, 0.9), (3.0, 1.6, 1.8), 1)
    for st in range(6):
        add_box(bm, (5.0, -7.8 - st * 0.28, 0.15 * (6 - st) - 0.08), (2.4, 0.32, 0.18), 1)
    add_box(bm, (5.0, -6.54, 3.1), (1.7, 0.22, 2.9), 5)
    add_box(bm, (5.0, -6.60, 4.75), (1.6, 0.16, 0.55), 3)  # warm lobby glow above stoop door!
    # Stoop iron handrails
    add_box(bm, (3.7, -8.5, 1.35), (0.07, 2.4, 0.07), 2, rot_x=26.0)
    add_box(bm, (6.3, -8.5, 1.35), (0.07, 2.4, 0.07), 2, rot_x=26.0)

    # 4 Floors of classic NYC double-hung windows (alternating warm lit & dark unlit!)
    win_xs = [-6.8, -4.0, -1.2, 1.6, 5.0, 7.6]
    lit_pattern = {(0,1),(0,3),(1,0),(1,2),(1,4),(1,5),(2,1),(2,3),(2,4),(3,0),(3,2),(3,5)}
    for fi, fz in enumerate((3.8, 7.2, 10.6, 13.6)):
        for wi, wx in enumerate(win_xs):
            if fi == 0 and wx == 5.0:
                continue  # stoop door occupies this bay
            is_lit = (fi, wi) in lit_pattern
            add_box(bm, (wx, -6.55, fz), (1.42, 0.18, 2.25), 2)
            add_box(bm, (wx, -6.60, fz), (1.18, 0.12, 1.98), 3 if is_lit else 4)
            add_box(bm, (wx, -6.68, fz - 1.20), (1.62, 0.30, 0.18), 1)  # stone sill
            add_box(bm, (wx, -6.68, fz + 1.20), (1.62, 0.28, 0.24), 1)  # stone lintel
            add_box(bm, (wx, -6.66, fz), (1.20, 0.06, 0.07), 2)
            # Occasional window AC unit sitting on sill!
            if (fi, wi) in {(1, 3), (2, 0)}:
                add_box(bm, (wx + 0.15, -6.82, fz - 0.85), (0.62, 0.44, 0.42), 1)

    # ICONIC BLACK WROUGHT-IRON NYC FIRE ESCAPES across floors 2-4 (left & center bays X=-5.4..-0.6)!
    for fi, fz in enumerate((6.0, 9.4, 12.4)):
        bal_y = -7.35
        add_box(bm, (-2.6, bal_y, fz), (5.8, 1.45, 0.09), 2)          # grating platform
        add_box(bm, (-2.6, bal_y - 0.70, fz + 0.95), (5.8, 0.06, 0.06), 2)  # top rail
        add_box(bm, (-2.6, bal_y - 0.70, fz + 0.50), (5.8, 0.04, 0.04), 2)  # mid rail
        for rx in np.linspace(-5.45, 0.25, 16):
            add_box(bm, (rx, bal_y - 0.70, fz + 0.48), (0.04, 0.04, 0.96), 2)
        # Diagonal fire-escape iron staircase connecting floors!
        if fi < 2:
            add_box(bm, (-2.8, bal_y - 0.18, fz + 1.75), (3.8, 0.10, 0.16), 2, rot_y=42.0)
            add_box(bm, (-2.8, bal_y - 0.62, fz + 1.75), (3.8, 0.10, 0.16), 2, rot_y=42.0)
            for s in range(8):
                t = (s + 0.5) / 8.0
                sx = -4.1 + t * 2.6
                sz = fz + 0.25 + t * 3.1
                add_box(bm, (sx, bal_y - 0.40, sz), (0.28, 0.46, 0.05), 2)

    export_bmesh(bm, "SM_Brooklyn_Brownstone",
                 ["M_Kit_Brick", "M_Kit_Limestone", "M_Kit_Iron", "M_Kit_WarmWindow", "M_Kit_DarkWindow", "M_Kit_DarkWood"])


def build_suspension_bridge():
    """Target Art A Horizon Center: Iconic Manhattan / Brooklyn Steel Suspension Bridge spanning misty harbor!"""
    new_scene()
    bm = bmesh.new()
    # Mats: 0=BridgeSteel, 1=WarmLamp
    # Spans along Y (-85m..+85m) so when placed down-avenue at +X facing camera, twin towers frame the street canyon!
    span_y = 170.0
    deck_z = 22.0
    # Lower & upper double-deck steel truss
    add_box(bm, (0, 0, deck_z), (14.0, span_y, 2.2), 0)
    add_box(bm, (0, 0, deck_z + 3.6), (13.6, span_y, 0.8), 0)
    for dy in range(-80, 84, 6):
        add_box(bm, (-6.8, dy, deck_z + 1.8), (0.45, 0.45, 3.6), 0)
        add_box(bm, ( 6.8, dy, deck_z + 1.8), (0.45, 0.45, 3.6), 0)
        # Tiny warm bridge deck lamps glowing softly in the mist
        if dy % 12 == 0:
            add_box(bm, (-6.8, dy, deck_z + 5.2), (0.45, 0.45, 0.45), 1)
            add_box(bm, ( 6.8, dy, deck_z + 5.2), (0.45, 0.45, 0.45), 1)

    # Twin Iconic Manhattan-Bridge-Style Steel Towers at Y = -30m and Y = +30m (height 68m!)
    for ty in (-30.0, 30.0):
        # 4 heavy steel legs per tower
        for lx in (-6.5, -2.5, 2.5, 6.5):
            add_box(bm, (lx, ty, 33.0), (1.6, 2.2, 66.0), 0)
        # Cross-bracing portal arches & ornate crown finials
        for hz in (14.0, 36.0, 50.0, 62.0):
            add_box(bm, (0, ty, hz), (14.8, 2.4, 2.4), 0)
        # Diagonal X-bracing inside upper bays
        for hz in (43.0, 56.0):
            add_box(bm, (0, ty, hz), (12.5, 0.9, 0.9), 0, rot_y=36.0)
            add_box(bm, (0, ty, hz), (12.5, 0.9, 0.9), 0, rot_y=-36.0)
        # Ornate pinnacle caps atop each tower leg
        for lx in (-6.5, -2.5, 2.5, 6.5):
            add_cyl(bm, (lx, ty, 68.0), 0.9, 4.0, 8, 0)

    # Parabolic Main Suspension Cables + Vertical Suspender Ropes!
    for cx in (-6.4, 6.4):
        pts = []
        for yi in range(-84, 86, 3):
            y = float(yi)
            if abs(y) <= 30.0:
                t = y / 30.0
                z = deck_z + 6.5 + (64.5 - (deck_z + 6.5)) * (t * t)
            else:
                t = max(0.0, 1.0 - (abs(y) - 30.0) / 55.0)
                z = deck_z + 2.5 + (64.5 - (deck_z + 2.5)) * (t * t)
            pts.append((y, z))
            # Vertical suspender cable down to truss deck
            if yi % 6 == 0 and z > deck_z + 4.0:
                h = z - (deck_z + 3.6)
                add_box(bm, (cx, y, deck_z + 3.6 + h * 0.5), (0.18, 0.18, h), 0)
        for i in range(len(pts) - 1):
            y0, z0 = pts[i]; y1, z1 = pts[i + 1]
            my, mz = (y0 + y1) * 0.5, (z0 + z1) * 0.5
            seg_len = math.hypot(y1 - y0, z1 - z0)
            ang = math.degrees(math.atan2(z1 - z0, y1 - y0))
            add_box(bm, (cx, my, mz), (0.65, seg_len + 0.25, 0.65), 0, rot_x=ang)

    export_bmesh(bm, "SM_Redhook_SuspensionBridge", ["M_Kit_BridgeSteel", "M_Kit_WarmWindow"], uv_scale=0.1)


def build_sals_diner_corner():
    """Target Art B Center: Iconic Weathered Green-Steel & Brick 'SAL'S DINER' Corner Building w/ Furnished Glowing Interior!"""
    new_scene()
    bm = bmesh.new()
    # Mats: 0=Brick, 1=DinerPatinaSteel, 2=DinerSign, 3=DinerInteriorWall, 4=DinerBoothRed, 5=DinerGlowCeiling, 6=DarkIron, 7=WarmWindow, 8=Glass
    # Upper 3-story weathered red-brick tenement above diner (Z = 4.5 .. 16.5, X = -6..+6, Y = -6..+6)
    add_box(bm, (0, 0, 10.5), (12.0, 11.6, 12.0), 0)
    add_box(bm, (0, 0, 16.5), (12.6, 12.2, 0.75), 6)  # dark roof cornice
    # Upper apartment windows (front -Y AND side -X) + fire escape on right!
    for fz in (6.8, 10.2, 13.6):
        for wx in (-3.6, 0.0, 3.6):
            add_box(bm, (wx, -5.85, fz), (1.45, 0.18, 2.2), 6)
            add_box(bm, (wx, -5.90, fz), (1.18, 0.12, 1.92), 7 if (fz > 9.0 and wx == 0.0) else 6)
        for wy in (-3.2, 0.8, 4.2):
            add_box(bm, (-6.05, wy, fz), (0.18, 1.45, 2.2), 6)
            add_box(bm, (-6.10, wy, fz), (0.12, 1.18, 1.92), 7 if fz < 9.0 else 6)
    # Upper right fire-escape balcony
    add_box(bm, (4.0, -6.55, 6.2), (3.8, 1.25, 0.09), 6)
    add_box(bm, (4.0, -7.15, 7.1), (3.8, 0.06, 0.06), 6)
    for rx in np.linspace(2.2, 5.8, 10):
        add_box(bm, (rx, -7.15, 6.65), (0.04, 0.04, 0.9), 6)

    # GROUND FLOOR "SAL'S DINER" (Z = 0 .. 4.5): hollow glowing interior visible through big glass corner windows!
    # Interior back walls, tiled floor, glowing fluorescent ceiling & red vinyl booths!
    add_box(bm, (0, 0, 0.12), (11.8, 11.4, 0.24), 3)       # diner tile floor
    add_box(bm, (0, 4.2, 2.2), (11.6, 0.3, 4.2), 3)        # back kitchen wall
    add_box(bm, (4.6, 0.0, 2.2), (0.3, 10.8, 4.2), 3)      # right interior wall
    add_box(bm, (0.0, 0.0, 3.95), (10.6, 9.6, 0.2), 5)     # glowing warm-mint fluorescent diner ceiling!
    # Diner booths (red vinyl benches & wooden tables right beside the corner windows!)
    for bx in (-3.2, -0.4, 2.2):
        add_box(bm, (bx, -3.4, 0.55), (0.55, 1.35, 1.05), 4)
        add_box(bm, (bx + 1.1, -3.4, 0.72), (0.95, 1.25, 0.10), 3)
        add_box(bm, (bx + 1.1, -3.4, 0.35), (0.18, 0.18, 0.70), 6)
    # Back counter & stools
    add_box(bm, (-0.5, 2.2, 0.55), (8.2, 0.85, 1.05), 1)
    for sx in (-3.6, -2.0, -0.4, 1.2, 2.8):
        add_cyl(bm, (sx, 1.2, 0.35), 0.20, 0.65, 10, 4)

    # Exterior Green-Patina Weathered Steel Frame, Lower Wainscot & Corner Columns!
    add_box(bm, (-3.6, -5.85, 0.52), (4.8, 0.28, 1.04), 1)   # lower front bulkhead under glass
    add_box(bm, ( 1.4, -5.85, 0.52), (4.6, 0.28, 1.04), 1)
    add_box(bm, (-6.05, -2.2, 0.52), (0.28, 7.2, 1.04), 1)   # lower left side bulkhead
    # Corner & mullion vertical steel piers
    for px, py in [(-6.05, -5.85), (-1.2, -5.85), (3.8, -5.85), (5.95, -5.85), (-6.05, -1.6), (-6.05, 2.6)]:
        add_box(bm, (px, py, 2.25), (0.38, 0.38, 4.5), 1)
    # Rolled steel awning drum above windows
    add_cyl(bm, (-0.8, -6.12, 3.65), 0.22, 10.6, 12, 1, rot_y=90.0)
    add_cyl(bm, (-6.28, -1.6, 3.65), 0.22, 8.2, 12, 1, rot_x=90.0)

    # BIG WEATHERED "SAL'S DINER" FASCIA SIGN BOARD (Z = 3.85 .. 5.25) on front (-Y)!
    add_box(bm, (0.0, -6.05, 4.55), (12.4, 0.35, 1.45), 1)
    # Dedicated UV-mapped front sign quad (mat 2 = M_SalsDiner_Sign!)
    v0 = bm.verts.new((-5.8, -6.26, 3.92))
    v1 = bm.verts.new(( 5.8, -6.26, 3.92))
    v2 = bm.verts.new(( 5.8, -6.26, 5.18))
    v3 = bm.verts.new((-5.8, -6.26, 5.18))
    f_sign = bm.faces.new((v0, v1, v2, v3))
    f_sign.material_index = 2

    def uv_diner(b):
        box_uv_project(b, uv_scale=0.35)
        uv_layer = b.loops.layers.uv.verify()
        for f in b.faces:
            if f.material_index == 2:
                # Map exact 0..1 UVs onto the "SAL'S DINER" sign face!
                coords = [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
                for loop, uv in zip(f.loops, coords):
                    loop[uv_layer].uv = uv

    export_bmesh(bm, "SM_SalsDiner_Corner",
                 ["M_Kit_Brick", "M_Kit_DinerSteel", "M_Kit_SalsSign", "M_Kit_DinerWall",
                  "M_Kit_DinerBooth", "M_Kit_DinerGlow", "M_Kit_Iron", "M_Kit_WarmWindow"],
                 custom_uv_fn=uv_diner)


def build_alley_brick_flank():
    """Weathered Red-Brick Alley Wall w/ pipes, service door & coping for Target Art B left/right alley walls."""
    new_scene()
    bm = bmesh.new()
    # Mats: 0=Brick, 1=Limestone, 2=DarkIron, 3=DarkWood
    add_box(bm, (0, 0, 6.5), (16.0, 4.0, 13.0), 0)
    add_box(bm, (0, 0, 13.1), (16.4, 4.4, 0.45), 1)
    # Recessed wooden alley service door & stone lintel
    add_box(bm, (2.2, 2.02, 1.3), (1.35, 0.16, 2.55), 3)
    add_box(bm, (2.2, 2.08, 2.65), (1.65, 0.25, 0.22), 1)
    # Vertical iron drainage downspouts along brick alley wall
    for px in (-4.8, 5.6):
        add_cyl(bm, (px, 2.12, 6.0), 0.09, 12.0, 10, 2)
    export_bmesh(bm, "SM_Alley_BrickFlank", ["M_Kit_Brick", "M_Kit_Limestone", "M_Kit_Iron", "M_Kit_DarkWood"])


def build_gooseneck_streetlamp():
    """NYC Curved Goose-Neck Cobra-Head Sodium Streetlamp (exact silhouette in Target Art A & B!)."""
    new_scene()
    bm = bmesh.new()
    # Mats: 0=DarkIron, 1=LampBulb
    add_cyl(bm, (0, 0, 0.45), 0.18, 0.90, 12, 0)
    add_cyl(bm, (0, 0, 3.85), 0.10, 6.5, 12, 0)
    # Curved arm arching out +2.1m along +X!
    arm_pts = [(0.0, 6.9), (0.35, 7.55), (1.05, 7.92), (1.85, 8.05), (2.35, 8.02)]
    for i in range(len(arm_pts) - 1):
        x0, z0 = arm_pts[i]; x1, z1 = arm_pts[i + 1]
        seg = math.hypot(x1 - x0, z1 - z0)
        ang = math.degrees(math.atan2(x1 - x0, z1 - z0))
        add_cyl(bm, ((x0 + x1) * 0.5, 0.0, (z0 + z1) * 0.5), 0.055, seg + 0.06, 10, 0, rot_y=ang)
    # Cobra head fixture + glowing sodium lens underneath!
    add_box(bm, (2.55, 0.0, 8.00), (0.72, 0.34, 0.16), 0)
    add_box(bm, (2.58, 0.0, 7.90), (0.52, 0.26, 0.06), 1)
    export_bmesh(bm, "SM_Gooseneck_Streetlamp", ["M_Kit_Iron", "M_Kit_SodiumBulb"])


def build_autumn_tree():
    """Grounded rainy coastal autumn tree with dark wet bark branches & rich amber-russet foliage clusters."""
    new_scene()
    bm = bmesh.new()
    # Mats: 0=Bark, 1=AutumnFoliage
    add_cyl(bm, (0, 0, 1.8), 0.26, 3.6, 10, 0)
    rng = random.Random(101)
    # 5 spreading main boughs
    for bi in range(6):
        ang = math.radians(bi * 60.0 + rng.uniform(-12, 12))
        bx, by = math.cos(ang) * 1.15, math.sin(ang) * 1.15
        add_cyl(bm, (bx * 0.55, by * 0.55, 4.1), 0.11, 2.8, 8, 0,
                rot_x=-math.degrees(math.sin(ang) * 0.55), rot_y=math.degrees(math.cos(ang) * 0.55))
    # Organic overlapping autumn foliage clusters (ico spheres)
    canopy_pts = [
        (0.0, 0.0, 6.2, 2.0), (1.5, 0.6, 5.4, 1.5), (-1.4, 0.8, 5.5, 1.55),
        (0.4, -1.5, 5.2, 1.45), (-0.8, -1.2, 5.8, 1.4), (1.1, -0.8, 6.3, 1.3),
        (-1.2, 0.1, 6.5, 1.35), (0.3, 1.3, 5.9, 1.4),
    ]
    for cx, cy, cz, cr in canopy_pts:
        res = bmesh.ops.create_icosphere(bm, subdivisions=2, radius=cr, matrix=Matrix.Translation((cx, cy, cz)))
        verts = set(res["verts"])
        for v in verts:
            v.co.x += rng.uniform(-0.22, 0.22)
            v.co.y += rng.uniform(-0.22, 0.22)
            v.co.z += rng.uniform(-0.18, 0.18)
        for f in bm.faces:
            if all(v in verts for v in f.verts):
                f.material_index = 1
    export_bmesh(bm, "SM_AutumnTree", ["M_Kit_Bark", "M_Kit_AutumnFoliage"])


def build_evidence_tents():
    """Crisp folded yellow A-frame forensic markers '01' and '02' (matching Target Art B foreground!)."""
    for num in ("01", "02"):
        new_scene()
        bm = bmesh.new()
        w, h, d = 0.16, 0.19, 0.13
        # Front sloped panel (faces -Y) + back sloped panel (+Y)
        v_fl = bm.verts.new((-w * 0.5, -d * 0.5, 0.0))
        v_fr = bm.verts.new(( w * 0.5, -d * 0.5, 0.0))
        v_tr = bm.verts.new(( w * 0.5,  0.0,     h))
        v_tl = bm.verts.new((-w * 0.5,  0.0,     h))
        v_bl = bm.verts.new((-w * 0.5,  d * 0.5, 0.0))
        v_br = bm.verts.new(( w * 0.5,  d * 0.5, 0.0))
        f1 = bm.faces.new((v_fl, v_fr, v_tr, v_tl))
        f2 = bm.faces.new((v_br, v_bl, v_tl, v_tr))
        f1.material_index = 0; f2.material_index = 0

        def uv_tent(b):
            uv_layer = b.loops.layers.uv.verify()
            for f in b.faces:
                for loop, uv in zip(f.loops, [(0, 0), (1, 0), (1, 1), (0, 1)]):
                    loop[uv_layer].uv = uv

        export_bmesh(bm, f"SM_EvidenceTent_{num}", [f"M_Kit_Evidence_{num}"], custom_uv_fn=uv_tent)


def build_crime_tape_strip():
    """Double-sided crisp yellow 'CRIME SCENE DO NOT CROSS' ribbon with gentle realistic sag!"""
    new_scene()
    bm = bmesh.new()
    segs = 20
    length = 7.5
    h = 0.085
    top_v, bot_v = [], []
    for i in range(segs + 1):
        t = i / segs
        x = (t - 0.5) * length
        sag = -0.14 * math.sin(math.pi * t)
        top_v.append(bm.verts.new((x, 0.0, sag + h * 0.5)))
        bot_v.append(bm.verts.new((x, 0.0, sag - h * 0.5)))
    for i in range(segs):
        bm.faces.new((bot_v[i], bot_v[i + 1], top_v[i + 1], top_v[i]))

    def uv_tape(b):
        uv_layer = b.loops.layers.uv.verify()
        for f in b.faces:
            for loop in f.loops:
                u = (loop.vert.co.x / 2.2) + 0.5
                v = 1.0 if loop.vert.co.z > -0.14 * math.sin(math.pi * ((loop.vert.co.x / length) + 0.5)) else 0.0
                loop[uv_layer].uv = (u, v)

    export_bmesh(bm, "SM_CrimeTape_Strip", ["M_Kit_CrimeTape"], custom_uv_fn=uv_tape)


def build_urban_details():
    # 1. Storm Drain Grate (Target Art A left curb + Target Art B right steam grate!)
    new_scene()
    bm = bmesh.new()
    add_box(bm, (0, 0, 0.015), (1.10, 0.72, 0.03), 0)
    for gx in np.linspace(-0.46, 0.46, 11):
        add_box(bm, (gx, 0, 0.032), (0.035, 0.64, 0.018), 0)
    export_bmesh(bm, "SM_StormGrate", ["M_Kit_Iron"])

    # 2. Classic NYC Rooftop Wooden Water Tower (Target Art B skyline!)
    new_scene()
    bm = bmesh.new()
    for lx in (-1.3, 1.3):
        for ly in (-1.3, 1.3):
            add_box(bm, (lx, ly, 2.2), (0.24, 0.24, 4.4), 1)
    add_cyl(bm, (0, 0, 6.2), 1.95, 3.8, 16, 0)
    res = bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=16, radius1=2.15, radius2=0.05, depth=1.6, matrix=Matrix.Translation((0, 0, 8.9)))
    for f in bm.faces:
        if all(v in set(res["verts"]) for v in f.verts):
            f.material_index = 1
    export_bmesh(bm, "SM_RooftopWaterTower", ["M_Kit_DarkWood", "M_Kit_Iron"])

    # 3. Harbor Construction Crane Silhouette (Target Art B misty background!)
    new_scene()
    bm = bmesh.new()
    add_box(bm, (0, 0, 18.0), (2.2, 2.2, 36.0), 0)
    add_box(bm, (9.0, 0, 35.5), (28.0, 1.4, 1.6), 0, rot_y=-14.0)
    add_box(bm, (-7.0, 0, 34.5), (8.0, 1.6, 1.6), 0)
    export_bmesh(bm, "SM_HarborCrane", ["M_Kit_BridgeSteel"])

    # 4. Scattered Wet Autumn Maple Leaf Cluster (Target Art A curbs!)
    new_scene()
    bm = bmesh.new()
    rng = random.Random(77)
    for _ in range(42):
        lx = rng.uniform(-1.6, 1.6)
        ly = rng.uniform(-0.75, 0.75)
        sz = rng.uniform(0.07, 0.14)
        add_box(bm, (lx, ly, 0.008), (sz, sz * 0.8, 0.006), 0, rot_z=rng.uniform(0, 360))
    export_bmesh(bm, "SM_AutumnLeaves_Cluster", ["M_Kit_AutumnLeaves"])

    # 5. Classic Black Rain Umbrella (for Target Art A & B pedestrians!)
    new_scene()
    bm = bmesh.new()
    add_cyl(bm, (0, 0, 0.42), 0.014, 0.84, 8, 1)
    res = bmesh.ops.create_cone(bm, cap_ends=False, segments=10, radius1=0.58, radius2=0.04, depth=0.22, matrix=Matrix.Translation((0, 0, 0.74)))
    for f in bm.faces:
        if all(v in set(res["verts"]) for v in f.verts):
            f.material_index = 0
    export_bmesh(bm, "SM_BlackUmbrella", ["M_Kit_UmbrellaCloth", "M_Kit_Iron"])


if __name__ == "__main__":
    generate_all_textures()
    build_corliss_portico_hall()
    build_corliss_clock_tower()
    build_brooklyn_brownstone()
    build_suspension_bridge()
    build_sals_diner_corner()
    build_alley_brick_flank()
    build_gooseneck_streetlamp()
    build_autumn_tree()
    build_evidence_tents()
    build_crime_tape_strip()
    build_urban_details()
    print("[ArtKit] ALL Redhook art-match landmarks, props & textures generated!")
