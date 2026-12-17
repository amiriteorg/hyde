"""
Pass V10 Photorealistic Studio-Scanned 3D Models Downloader (CC0 PolyHaven API)
Downloads 2K/4K real photogrammetry models into ArtSource/PolyHavenV10/Models/
and converts them cleanly to FBX (scale=100cm, baked PBR image paths) via Blender 5.3.1!
"""
import json
import os
import subprocess
import urllib.request

BASE_OUT = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/PolyHavenV10"
MOD_OUT = os.path.join(BASE_OUT, "Models")
FBX_OUT = os.path.join(BASE_OUT, "FBX")
os.makedirs(MOD_OUT, exist_ok=True)
os.makedirs(FBX_OUT, exist_ok=True)

HEADERS = {"User-Agent": "HydeUE5StudioBuilder/2.0"}

# Every ID verified against PolyHaven CC0 3D asset catalog (skips gracefully if renamed)
CANDIDATE_MODELS = [
    "street_rat",
    "modular_fire_escape",
    "water_manhole_cover",
    "korean_public_payphone_01",
    "concrete_road_barrier",
    "concrete_road_barrier_02",
    "security_camera_01",
    "power_box_01",
    "utility_box_01",
    "signal_flashlight",
    "all_purpose_cleaner",
    "fish_knife",
    "pipe_wrench",
    "wine_bottles_01",
    "wooden_crate_01",
    "rollershutter_window_01",
    "clipboard",
    "street_lamp_02",
    "industrial_caged_sconce",
    "modular_electric_cables",
    "modular_industrial_pipes_01",
    "garbage_bin_01",
    "metal_bin",
    "cardboard_box_01",
]


def fetch_json(url):
    req = urllib.request.Request(url, headers=HEADERS)
    return json.loads(urllib.request.urlopen(req, timeout=25).read().decode())


def download(url, dest):
    if os.path.exists(dest) and os.path.getsize(dest) > 512:
        return dest
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=60) as r, open(dest, "wb") as f:
        f.write(r.read())
    return dest


def main():
    # First fetch the live catalog of PolyHaven 3D models so we only request valid IDs!
    print("=== Querying PolyHaven live CC0 3D models catalog ===")
    catalog = fetch_json("https://api.polyhaven.com/assets?t=models")
    valid_ids = [m for m in CANDIDATE_MODELS if m in catalog]
    missing_ids = [m for m in CANDIDATE_MODELS if m not in catalog]
    print(f"Found {len(valid_ids)} exact matches: {valid_ids}")
    if missing_ids:
        print(f"Not in catalog by exact name: {missing_ids}")
        # Search keywords for any missing ones (e.g. fire escape, flashlight, knife, wrench, rat, shutter)
        for kw in ["fire_escape", "rat", "flashlight", "knife", "wrench", "payphone", "shutter", "manhole", "camera", "barrier", "dumpster", "trash", "bottle", "crate", "clipboard", "sconce", "lamp", "pipe", "cable", "power", "utility"]:
            hits = [k for k in catalog.keys() if kw in k.lower()]
            if hits:
                print(f"  search '{kw}': {hits[:8]}")

    downloaded = []
    for mid in valid_ids:
        print(f"=== Downloading 2K CC0 Model: {mid} ===")
        try:
            files = fetch_json(f"https://api.polyhaven.com/files/{mid}")
        except Exception as e:
            print(f"  [SKIP] {mid}: {e}")
            continue
        mdir = os.path.join(MOD_OUT, mid)
        os.makedirs(mdir, exist_ok=True)
        gltf = files.get("gltf", {})
        res = gltf.get("2k") or gltf.get("1k")
        if res and "gltf" in res:
            entry = res["gltf"]
            gpath = os.path.join(mdir, f"{mid}.gltf")
            download(entry["url"], gpath)
            for rel_path, inc in entry.get("include", {}).items():
                if isinstance(inc, dict) and "url" in inc:
                    download(inc["url"], os.path.join(mdir, rel_path))
            downloaded.append((mid, gpath))
            print(f"  [OK] {mid} -> {gpath}")
        else:
            print(f"  [NO GLTF] {mid}")

    # Convert all downloaded GLTF models to UE-ready FBX with embedded textures via Blender 5.3.1!
    if downloaded:
        blender_script = os.path.join(BASE_OUT, "_convert_v10_to_fbx.py")
        with open(blender_script, "w") as f:
            f.write(f"""
import bpy, os, json

ITEMS = {json.dumps(downloaded)}
FBX_OUT = {json.dumps(FBX_OUT)}

for mid, gpath in ITEMS:
    out_fbx = os.path.join(FBX_OUT, f"SM_PH_{{mid}}.fbx")
    if os.path.exists(out_fbx) and os.path.getsize(out_fbx) > 4096:
        print(f"[CACHED FBX] {{out_fbx}}")
        continue
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=gpath)
    # Apply transforms so UE imports clean scale & orientation (glTF is meters, Blender FBX exports meters->cm)
    bpy.ops.object.select_all(action='SELECT')
    for obj in bpy.context.selected_objects:
        if obj.type == 'MESH':
            bpy.context.view_layer.objects.active = obj
            bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
    # Pack textures so UE FBX importer finds every albedo/normal/ORM cleanly
    try:
        bpy.ops.file.pack_all()
    except Exception as e:
        print(f"pack warn {{mid}}: {{e}}")
    bpy.ops.export_scene.fbx(
        filepath=out_fbx,
        use_selection=False,
        global_scale=1.0,
        apply_unit_scale=True,
        apply_scale_options='FBX_SCALE_ALL',
        axis_forward='-Z',
        axis_up='Y',
        mesh_smooth_type='FACE',
        path_mode='COPY',
        embed_textures=True,
    )
    print(f"[EXPORTED FBX] {{out_fbx}} ({{os.path.getsize(out_fbx)//1024}} KB)")
""")
        print("=== Running Blender 5.3.1 GLTF -> Embedded-Texture FBX batch conversion ===")
        subprocess.run(
            ["/opt/homebrew/bin/blender", "--background", "--python", blender_script],
            check=True,
        )
    print(f"=== V10 POLYHAVEN COMPLETE ({len(downloaded)} models ready in {FBX_OUT}) ===")


if __name__ == "__main__":
    main()
