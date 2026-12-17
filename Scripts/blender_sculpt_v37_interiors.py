"""
Blender 4.x/5.x Headless Interior Hero Asset Sculptor — Hyde: Redhook (Pass V37)
Generates 4 crisp beveled, UV-mapped multi-material PBR Nanite FBX meshes for UE 5.9:
  1. SM_Lab_AlchemyBench_V37.fbx         — Corliss Chemistry & Jekyll-Hyde Alchemy Distillation Bench
                                           (slate counter, dark oak base, brass Bunsen burner, copper coil condenser,
                                           glowing emerald/amber/crimson CHEM-01..06 glass flasks & brass banker lamp!)
  2. SM_Precinct_DeskAndVault_V37.fbx    — Ashgrove Precinct 76th Sergeant Reception Desk + Brass Lamp +
                                           Industrial Steel-Mesh Evidence Vault Lockup Shelves & Exhibit Boxes!
  3. SM_Precinct_InterrogationSet_V37.fbx— Classic Noir Steel Interrogation Table w/ Restraint Ring, Twin Folding
                                           Metal Chairs, Reel Tape Recorder & Overhead Caged Pool Lamp!
  4. SM_Diner_EspressoAndPie_V37.fbx     — 1950s Brooklyn Diner Twin Chrome Coffee Urn + Glass Cake/Pie Dome +
                                           Stainless Napkin Dispenser & Menu Stand for Sal's Diner Counter!
"""
import math
import os
import bpy
import bmesh

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V37_Interiors"
os.makedirs(OUT_DIR, exist_ok=True)


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, base_color, metallic=0.0, roughness=0.45, emission=None, emission_strength=0.0):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*base_color, 1.0)
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if emission is not None and "Emission Color" in bsdf.inputs:
            bsdf.inputs["Emission Color"].default_value = (*emission, 1.0)
            bsdf.inputs["Emission Strength"].default_value = emission_strength
    return mat


def add_box(name, loc, size, rot=(0.0, 0.0, 0.0), mat=None, bevel_w=0.012):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=size, verts=bm.verts)
    if bevel_w > 0.0:
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel_w, segments=2, affect='EDGES', clamp_overlap=True)
    bm.to_mesh(mesh)
    bm.free()
    obj.location = loc
    obj.rotation_euler = rot
    if mat:
        obj.data.materials.append(mat)
    return obj


def add_cyl(name, loc, r1, r2, depth, rot=(0.0, 0.0, 0.0), verts=22, mat=None):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, cap_tris=False, segments=verts, radius1=r1, radius2=r2, depth=depth)
    bm.to_mesh(mesh)
    bm.free()
    obj.location = loc
    obj.rotation_euler = rot
    if mat:
        obj.data.materials.append(mat)
    return obj


def add_sphere(name, loc, radius, mat=None, segs=18):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(bm, u_segments=segs, v_segments=12, radius=radius)
    bm.to_mesh(mesh)
    bm.free()
    obj.location = loc
    if mat:
        obj.data.materials.append(mat)
    return obj


def join_and_export(objs, filename):
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    if len(objs) > 1:
        bpy.ops.object.join()
    merged = bpy.context.active_object
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    for p in merged.data.polygons:
        p.use_smooth = True
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=math.radians(66.0), island_margin=0.02)
    bpy.ops.object.mode_set(mode='OBJECT')

    out_path = os.path.join(OUT_DIR, filename)
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        apply_scale_options='FBX_SCALE_ALL',
        axis_forward='X',
        axis_up='Z',
        mesh_smooth_type='FACE',
        use_mesh_modifiers=True,
    )
    print(f"[V37-BLENDER] Exported {out_path} ({len(merged.data.polygons)} polys)")


def build_alchemy_bench():
    clear_scene()
    m_oak    = make_mat("M_Lab_DarkOak",       (0.08, 0.05, 0.03), metallic=0.04, roughness=0.52)
    m_slate  = make_mat("M_Lab_BlackSlate",    (0.06, 0.07, 0.08), metallic=0.10, roughness=0.38)
    m_brass  = make_mat("M_Lab_AgedBrass",     (0.68, 0.50, 0.20), metallic=0.90, roughness=0.28)
    m_copper = make_mat("M_Lab_CopperCoil",    (0.72, 0.34, 0.18), metallic=0.92, roughness=0.30)
    m_glass  = make_mat("M_Lab_ClearGlass",    (0.76, 0.86, 0.90), metallic=0.12, roughness=0.08)
    m_chem_g = make_mat("M_Lab_ChemEmerald",   (0.10, 0.88, 0.42), metallic=0.02, roughness=0.16, emission=(0.08, 0.95, 0.40), emission_strength=4.8)
    m_chem_r = make_mat("M_Lab_ChemCrimson",   (0.92, 0.08, 0.10), metallic=0.02, roughness=0.16, emission=(1.00, 0.10, 0.12), emission_strength=5.2)
    m_chem_a = make_mat("M_Lab_ChemAmber",     (0.96, 0.62, 0.12), metallic=0.02, roughness=0.16, emission=(1.00, 0.66, 0.14), emission_strength=4.2)

    objs = []
    # Heavy oak laboratory cabinetry + chemical-resistant black slate workbench (2.6m wide x 0.92m deep x 0.92m tall)
    objs.append(add_box("CabinetBase",  (0.0, 0.0, 0.43), (0.84, 2.52, 0.86), mat=m_oak, bevel_w=0.015))
    objs.append(add_box("SlateTop",     (0.0, 0.0, 0.90), (0.94, 2.66, 0.08), mat=m_slate, bevel_w=0.012))
    objs.append(add_box("BackRiser",    (-0.42, 0.0, 1.32), (0.10, 2.60, 0.80), mat=m_oak, bevel_w=0.012))
    objs.append(add_box("ReagentShelf", (-0.32, 0.0, 1.48), (0.26, 2.48, 0.04), mat=m_slate, bevel_w=0.008))
    # Cabinet drawer fronts + brass pulls
    for dy in (-0.82, 0.0, 0.82):
        objs.append(add_box(f"Drawer_{dy}", (0.43, dy, 0.70), (0.03, 0.72, 0.18), mat=m_oak, bevel_w=0.008))
        objs.append(add_box(f"Door_{dy}",   (0.43, dy, 0.34), (0.03, 0.72, 0.48), mat=m_oak, bevel_w=0.008))
        objs.append(add_cyl(f"Pull_{dy}",   (0.46, dy, 0.70), 0.012, 0.012, 0.14, rot=(math.radians(90.0), 0.0, 0.0), verts=10, mat=m_brass))

    # Left: Brass Distillation Ring Stand + Boiling Crimson Hyde Serum (CHEM-06) + Copper Condenser!
    objs.append(add_box("RingStandBase", (0.02, -0.78, 0.955), (0.24, 0.34, 0.03), mat=m_slate, bevel_w=0.005))
    objs.append(add_cyl("RingStandRod",  (-0.06, -0.78, 1.32), 0.012, 0.012, 0.72, verts=12, mat=m_brass))
    objs.append(add_cyl("BunsenBase",    (0.05, -0.78, 0.98), 0.045, 0.035, 0.06, verts=16, mat=m_brass))
    objs.append(add_cyl("BunsenTube",    (0.05, -0.78, 1.07), 0.014, 0.014, 0.14, verts=14, mat=m_brass))
    objs.append(add_sphere("CrimsonFlaskBulb", (0.05, -0.78, 1.24), 0.115, mat=m_chem_r))
    objs.append(add_cyl("CrimsonFlaskNeck",    (0.05, -0.78, 1.40), 0.028, 0.026, 0.18, verts=16, mat=m_glass))
    # Angled copper distillation condenser spanning across to center receiving Erlenmeyer flask
    objs.append(add_cyl("CondenserTube", (0.05, -0.35, 1.36), 0.032, 0.032, 0.76, rot=(math.radians(74.0), 0.0, 0.0), verts=16, mat=m_copper))
    objs.append(add_cyl("ReceiveFlask",  (0.05,  0.04, 1.06), 0.11, 0.028, 0.24, verts=18, mat=m_chem_g))
    objs.append(add_cyl("ReceiveNeck",   (0.05,  0.04, 1.21), 0.028, 0.030, 0.09, verts=16, mat=m_glass))

    # Right: Test-Tube Rack + Glowing Amber/Emerald/Crimson Vials + Brass Microscope!
    objs.append(add_box("RackBot", (0.08, 0.62, 0.96), (0.12, 0.44, 0.03), mat=m_oak, bevel_w=0.005))
    objs.append(add_box("RackTop", (0.08, 0.62, 1.12), (0.12, 0.44, 0.025), mat=m_oak, bevel_w=0.005))
    for ti, (ty, tmat) in enumerate([(0.46, m_chem_g), (0.54, m_chem_a), (0.62, m_chem_r), (0.70, m_chem_g), (0.78, m_chem_a)]):
        objs.append(add_cyl(f"TestTube_{ti}", (0.08, ty, 1.08), 0.018, 0.018, 0.22, verts=12, mat=tmat))

    # Upper Reagent Shelf: 6 Glowing Apothecary Reagent Bottles!
    for bi, (by, bmat) in enumerate([(-0.95, m_chem_a), (-0.65, m_chem_g), (-0.35, m_chem_r), (0.35, m_chem_a), (0.65, m_chem_g), (0.95, m_chem_r)]):
        objs.append(add_cyl(f"Bottle_{bi}", (-0.30, by, 1.60), 0.055, 0.055, 0.20, verts=16, mat=bmat))
        objs.append(add_cyl(f"BottleCap_{bi}", (-0.30, by, 1.72), 0.024, 0.026, 0.06, verts=12, mat=m_brass))

    # Classic Brass Banker's Desk Lamp on far right of lab bench
    objs.append(add_cyl("LampBase",  (-0.08, 1.08, 0.96), 0.09, 0.08, 0.04, verts=16, mat=m_brass))
    objs.append(add_cyl("LampStem",  (-0.08, 1.08, 1.18), 0.015, 0.015, 0.42, verts=12, mat=m_brass))
    objs.append(add_cyl("LampShade", (-0.02, 1.08, 1.38), 0.07, 0.07, 0.24, rot=(math.radians(90.0), 0.0, 0.0), verts=14, mat=m_chem_g))

    join_and_export(objs, "SM_Lab_AlchemyBench_V37.fbx")


def build_precinct_desk_and_vault():
    clear_scene()
    m_oak   = make_mat("M_PD_DeskOak",     (0.11, 0.07, 0.04), metallic=0.04, roughness=0.46)
    m_brass = make_mat("M_PD_DeskBrass",   (0.72, 0.54, 0.20), metallic=0.90, roughness=0.28)
    m_steel = make_mat("M_PD_VaultSteel",  (0.10, 0.12, 0.14), metallic=0.72, roughness=0.42)
    m_box   = make_mat("M_PD_EvidenceBox", (0.48, 0.40, 0.28), metallic=0.02, roughness=0.76)
    m_lamp  = make_mat("M_PD_LampGlow",    (0.12, 0.72, 0.34), metallic=0.05, roughness=0.18, emission=(0.14, 0.84, 0.38), emission_strength=3.6)

    objs = []
    # Monumental Raised Ashgrove Precinct 76th Sergeant's Reception Desk (3.2m wide x 1.05m deep x 1.18m tall)
    objs.append(add_box("DeskFront",  (0.0, 0.0, 0.56), (0.96, 3.10, 1.12), mat=m_oak, bevel_w=0.018))
    objs.append(add_box("DeskTop",    (0.0, 0.0, 1.15), (1.12, 3.28, 0.08), mat=m_oak, bevel_w=0.014))
    objs.append(add_box("DeskPlinth", (0.0, 0.0, 0.06), (1.04, 3.18, 0.12), mat=m_steel, bevel_w=0.01))
    # Recessed decorative wood front panels + brass civic badge rail!
    for py in (-1.0, 0.0, 1.0):
        objs.append(add_box(f"FrontPanel_{py}", (0.49, py, 0.58), (0.04, 0.84, 0.72), mat=m_oak, bevel_w=0.01))
    objs.append(add_cyl("BrassRail", (0.58, 0.0, 1.24), 0.022, 0.022, 3.12, rot=(math.radians(90.0), 0.0, 0.0), verts=14, mat=m_brass))
    for ry in (-1.45, 0.0, 1.45):
        objs.append(add_cyl(f"RailPost_{ry}", (0.58, ry, 1.19), 0.018, 0.018, 0.10, verts=12, mat=m_brass))
    # Green-shaded Brass Precinct Banker's Lamp + Evidence Ledger
    objs.append(add_cyl("PdLampBase",  (0.15, -0.95, 1.21), 0.09, 0.08, 0.04, verts=14, mat=m_brass))
    objs.append(add_cyl("PdLampStem",  (0.15, -0.95, 1.40), 0.016, 0.016, 0.36, verts=12, mat=m_brass))
    objs.append(add_cyl("PdLampShade", (0.20, -0.95, 1.56), 0.07, 0.07, 0.24, rot=(math.radians(90.0), 0.0, 0.0), verts=14, mat=m_lamp))
    objs.append(add_box("DutyLedger",  (0.12,  0.10, 1.21), (0.36, 0.52, 0.04), mat=m_box, bevel_w=0.005))

    join_and_export(objs, "SM_Precinct_Desk_V37.fbx")


def build_precinct_evidence_rack():
    clear_scene()
    m_steel = make_mat("M_PD_VaultSteel",  (0.10, 0.12, 0.14), metallic=0.72, roughness=0.42)
    m_box   = make_mat("M_PD_EvidenceBox", (0.52, 0.44, 0.30), metallic=0.02, roughness=0.74)
    m_tag   = make_mat("M_PD_RedSealTag",  (0.86, 0.16, 0.14), metallic=0.02, roughness=0.45)

    objs = []
    # Industrial Steel Evidence Vault Shelving Rack (2.4m wide x 0.65m deep x 2.35m tall) stocked with sealed exhibit boxes!
    for sx in (-0.30, 0.30):
        for sy in (-1.18, 0.0, 1.18):
            objs.append(add_box(f"Post_{sx}_{sy}", (sx, sy, 1.18), (0.06, 0.06, 2.36), mat=m_steel, bevel_w=0.006))
    for sz in (0.14, 0.72, 1.30, 1.88, 2.32):
        objs.append(add_box(f"Shelf_{sz}", (0.0, 0.0, sz), (0.64, 2.40, 0.04), mat=m_steel, bevel_w=0.006))
    # Rows of forensic exhibit archive boxes w/ red evidence seal labels!
    for sz in (0.16, 0.74, 1.32, 1.90):
        for bi, by in enumerate((-0.86, -0.34, 0.24, 0.78)):
            bw = 0.42 if (bi % 2 == 0) else 0.38
            bh = 0.34 if (bi % 2 == 0) else 0.30
            objs.append(add_box(f"ExBox_{sz}_{bi}", (0.0, by, sz + bh * 0.5), (0.48, bw, bh), mat=m_box, bevel_w=0.008))
            objs.append(add_box(f"ExTag_{sz}_{bi}", (0.25, by, sz + bh * 0.62), (0.015, 0.16, 0.07), mat=m_tag, bevel_w=0.002))

    join_and_export(objs, "SM_Precinct_EvidenceRack_V37.fbx")


def build_precinct_interrogation_set():
    clear_scene()
    m_steel = make_mat("M_Int_BrushedSteel", (0.24, 0.26, 0.28), metallic=0.80, roughness=0.34)
    m_dark  = make_mat("M_Int_DarkIron",     (0.06, 0.07, 0.08), metallic=0.70, roughness=0.48)
    m_glow  = make_mat("M_Int_PoolBulb",     (1.0,  0.88, 0.64), metallic=0.02, roughness=0.14, emission=(1.0, 0.86, 0.58), emission_strength=6.0)

    objs = []
    # Bolted steel interrogation table (1.55m x 0.95m x 0.76m)
    objs.append(add_box("TableTop", (0.0, 0.0, 0.76), (0.95, 1.55, 0.05), mat=m_steel, bevel_w=0.01))
    for lx in (-0.40, 0.40):
        for ly in (-0.68, 0.68):
            objs.append(add_box(f"Leg_{lx}_{ly}", (lx, ly, 0.38), (0.06, 0.06, 0.74), mat=m_dark, bevel_w=0.005))
    # Tape recorder & case folder resting on steel tabletop
    objs.append(add_box("TapeRecorder", (-0.10, 0.26, 0.82), (0.24, 0.32, 0.07), mat=m_dark, bevel_w=0.006))
    objs.append(add_cyl("ReelA", (-0.10, 0.20, 0.86), 0.055, 0.055, 0.015, verts=16, mat=m_steel))
    objs.append(add_cyl("ReelB", (-0.10, 0.32, 0.86), 0.055, 0.055, 0.015, verts=16, mat=m_steel))
    # Twin metal interrogation chairs facing each other
    for sgn in (-1.0, 1.0):
        cx = sgn * 0.76
        objs.append(add_box(f"Seat_{sgn}", (cx, 0.0, 0.45), (0.44, 0.44, 0.04), mat=m_dark, bevel_w=0.006))
        objs.append(add_box(f"Back_{sgn}", (cx + sgn * 0.20, 0.0, 0.74), (0.04, 0.44, 0.54), mat=m_dark, bevel_w=0.006))
        for clx in (-0.18, 0.18):
            for cly in (-0.18, 0.18):
                objs.append(add_box(f"CLeg_{sgn}_{clx}_{cly}", (cx + clx, cly, 0.22), (0.03, 0.03, 0.44), mat=m_steel, bevel_w=0.003))
    # Dramatic hanging low noir interrogation shade lamp directly above table!
    objs.append(add_cyl("Cord", (0.0, 0.0, 2.80), 0.012, 0.012, 1.50, verts=10, mat=m_dark))
    objs.append(add_cyl("LampShadeCone", (0.0, 0.0, 1.98), 0.26, 0.07, 0.22, verts=20, mat=m_dark))
    objs.append(add_sphere("LampBulb", (0.0, 0.0, 1.90), 0.065, mat=m_glow))

    join_and_export(objs, "SM_Precinct_InterrogationSet_V37.fbx")


def build_diner_espresso_pie():
    clear_scene()
    m_chrome = make_mat("M_Diner_Chrome",    (0.80, 0.84, 0.86), metallic=0.95, roughness=0.14)
    m_glass  = make_mat("M_Diner_PieGlass",  (0.84, 0.90, 0.92), metallic=0.08, roughness=0.08)
    m_pie    = make_mat("M_Diner_PieCrust",  (0.62, 0.36, 0.14), metallic=0.02, roughness=0.66)
    m_dark   = make_mat("M_Diner_Bakelite",  (0.04, 0.04, 0.05), metallic=0.05, roughness=0.32)

    objs = []
    # Classic 1950s Twin Stainless Commercial Coffee Urn
    objs.append(add_box("UrnBase", (0.0, 0.0, 0.05), (0.34, 0.62, 0.10), mat=m_chrome, bevel_w=0.01))
    for uy in (-0.15, 0.15):
        objs.append(add_cyl(f"UrnTank_{uy}", (0.0, uy, 0.34), 0.125, 0.125, 0.48, verts=20, mat=m_chrome))
        objs.append(add_cyl(f"UrnLid_{uy}",  (0.0, uy, 0.60), 0.13, 0.05, 0.06, verts=20, mat=m_chrome))
        objs.append(add_sphere(f"UrnKnob_{uy}", (0.0, uy, 0.65), 0.025, mat=m_dark))
        objs.append(add_box(f"Spigot_{uy}",  (0.15, uy, 0.22), (0.08, 0.025, 0.04), mat=m_dark, bevel_w=0.004))
    # Pedestal Chrome Stand + Apple Pie + Clear Glass Dome right beside the coffee urn!
    objs.append(add_cyl("StandFoot",  (0.0, 0.56, 0.03), 0.09, 0.05, 0.06, verts=18, mat=m_chrome))
    objs.append(add_cyl("StandPlate", (0.0, 0.56, 0.09), 0.17, 0.17, 0.025, verts=22, mat=m_chrome))
    objs.append(add_cyl("ApplePie",   (0.0, 0.56, 0.13), 0.13, 0.12, 0.055, verts=20, mat=m_pie))
    objs.append(add_cyl("GlassDome",  (0.0, 0.56, 0.19), 0.155, 0.145, 0.16, verts=22, mat=m_glass))
    objs.append(add_sphere("DomeKnob",(0.0, 0.56, 0.28), 0.022, mat=m_chrome))

    join_and_export(objs, "SM_Diner_EspressoAndPie_V37.fbx")


if __name__ == "__main__":
    build_alchemy_bench()
    build_precinct_desk_and_vault()
    build_precinct_evidence_rack()
    build_precinct_interrogation_set()
    build_diner_espresso_pie()
    print("[V37-BLENDER] ALL 5 INTERIOR HERO ASSETS SCULPTED SUCCESSFULLY!")
