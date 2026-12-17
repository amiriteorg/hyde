"""
Blender 5.3 Headless Sculptor — Hyde: Redhook Pass V49 Rooftop Parkour Catwalk
Generates 1 crisp Nanite-ready walkable NYC rooftop catwalk bridge:
  1. SM_Rooftop_Catwalk_V49.fbx — 6.8m span weathered steel I-beam rooftop crossover bridge
     with wet timber planks, vertical stanchions, tubular safety handrails & subtle warm work-lanterns
"""
import os
import bpy
import bmesh

OUT_DIR = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/V49_Rooftop"
os.makedirs(OUT_DIR, exist_ok=True)


def reset_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def make_mat(name, color, metallic=0.0, roughness=0.5, emission=None, emission_strength=0.0):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf:
        bsdf.inputs["Base Color"].default_value = (*color, 1.0)
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if emission and emission_strength > 0.0:
            bsdf.inputs["Emission Color"].default_value = (*emission, 1.0)
            bsdf.inputs["Emission Strength"].default_value = emission_strength
    return mat


def add_box(name, loc, scale, rot=(0.0, 0.0, 0.0), mat=None, bevel=0.012):
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, vec=scale, verts=bm.verts)
    if bevel > 0.0:
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel, segments=2, affect='EDGES', clamp_overlap=True)
    bm.to_mesh(mesh)
    bm.free()
    obj.location = loc
    obj.rotation_euler = rot
    if mat:
        obj.data.materials.append(mat)
    return obj


def build_rooftop_catwalk():
    """6.8m long (local +X), 1.65m wide (local Y) walkable NYC steel I-beam & timber rooftop catwalk bridge."""
    reset_scene()
    m_steel  = make_mat("M_Cat_WeatheredSteel", (0.055, 0.062, 0.070), metallic=0.86, roughness=0.46)
    m_timber = make_mat("M_Cat_WetPlanks",      (0.11, 0.075, 0.048), metallic=0.02, roughness=0.72)
    m_amber  = make_mat("M_Cat_WorkLantern",    (0.60, 0.34, 0.10), metallic=0.0, roughness=0.22,
                        emission=(0.56, 0.32, 0.09), emission_strength=1.0)

    objs = []
    # Main steel side I-beams (6.8m span along X, Z=0 top walkable deck surface!)
    for sy in (-0.82, 0.82):
        objs.append(add_box(f"IBeamWeb_{sy}",    (0.0, sy, -0.18), (6.80, 0.06, 0.28), mat=m_steel, bevel=0.006))
        objs.append(add_box(f"IBeamTopFl_{sy}",  (0.0, sy, -0.03), (6.84, 0.16, 0.04), mat=m_steel, bevel=0.004))
        objs.append(add_box(f"IBeamBotFl_{sy}",  (0.0, sy, -0.32), (6.84, 0.16, 0.04), mat=m_steel, bevel=0.004))
        # Top & mid tubular safety handrails (Z=0.54m & Z=1.06m)
        objs.append(add_box(f"TopRail_{sy}",     (0.0, sy, 1.06),  (6.82, 0.05, 0.05), mat=m_steel, bevel=0.008))
        objs.append(add_box(f"MidRail_{sy}",     (0.0, sy, 0.56),  (6.82, 0.04, 0.04), mat=m_steel, bevel=0.006))
        objs.append(add_box(f"ToeKick_{sy}",     (0.0, sy, 0.08),  (6.80, 0.04, 0.12), mat=m_steel, bevel=0.004))
        # Vertical rail posts every 1.32m
        for px in (-3.30, -1.98, -0.66, 0.66, 1.98, 3.30):
            objs.append(add_box(f"Post_{sy}_{px}", (px, sy, 0.54), (0.06, 0.06, 1.08), mat=m_steel, bevel=0.006))

    # Solid walkable wet timber deck slab + plank ribs (Z=-0.04..+0.02m)
    objs.append(add_box("WalkableSubDeck", (0.0, 0.0, -0.05), (6.76, 1.56, 0.08), mat=m_steel, bevel=0.006))
    for idx in range(22):
        px = -3.15 + idx * 0.30
        objs.append(add_box(f"Plank_{idx}", (px, 0.0, 0.01), (0.26, 1.54, 0.045), mat=m_timber, bevel=0.006))

    # Twin end-post caged amber rooftop marker lanterns
    for lx in (-3.30, 3.30):
        objs.append(add_box(f"LanternCage_{lx}", (lx, -0.82, 1.18), (0.14, 0.14, 0.22), mat=m_amber, bevel=0.01))
        objs.append(add_box(f"LanternCap_{lx}",  (lx, -0.82, 1.31), (0.18, 0.18, 0.04), mat=m_steel, bevel=0.005))

    bpy.ops.object.select_all(action='DESELECT')
    for o in objs:
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    bpy.ops.object.join()
    joined = bpy.context.active_object
    bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    for p in joined.data.polygons:
        p.use_smooth = True
    out_path = os.path.join(OUT_DIR, "SM_Rooftop_Catwalk_V49.fbx")
    bpy.ops.export_scene.fbx(
        filepath=out_path,
        use_selection=True,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options='FBX_SCALE_ALL',
        axis_forward='Y',
        axis_up='Z',
        mesh_smooth_type='FACE',
        use_mesh_modifiers=True,
    )
    print(f"[V49-SCULPT] Exported {out_path} ({len(joined.data.polygons)} polys)")


if __name__ == "__main__":
    build_rooftop_catwalk()
