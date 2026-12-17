"""
Pass V33 Ultra-High-Fidelity Photogrammetry Handheld & Street Objects Fetcher (CC0 PolyHaven)
Downloads 14 real 2K PBR studio-scanned handheld weapons, forensic kits, alchemy bottles,
and gritty urban props and exports UE-ready FBX with embedded PBR textures via Blender 5.3.1!
"""
import json
import os
import subprocess
import urllib.request

BASE_OUT = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/PolyHavenV33"
MOD_OUT = os.path.join(BASE_OUT, "Models")
FBX_OUT = os.path.join(BASE_OUT, "FBX")
os.makedirs(MOD_OUT, exist_ok=True)
os.makedirs(FBX_OUT, exist_ok=True)

HEADERS = {"User-Agent": "HydeUE5StudioBuilder/3.0"}

V33_MODELS = [
    "crowbar_01",
    "bolt_cutters_01",
    "cross_pein_hammer",
    "bleach_bottle",
    "drain_cleaner",
    "metal_toolbox",
    "Camera_01",
    "magnifying_glass_01",
    "metal_jerrycan",
    "propane_tank",
    "Barrel_01",
    "cigarette_case",
    "korean_fire_extinguisher_01",
    "vintage_radio_transceiver",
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
    catalog = fetch_json("https://api.polyhaven.com/assets?t=models")
    valid_ids = [m for m in V33_MODELS if m in catalog]
    print(f"=== Fetching {len(valid_ids)}/{len(V33_MODELS)} 2K CC0 PolyHaven Objects ===")

    downloaded = []
    for mid in valid_ids:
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
            print(f"  [OK] {mid}")

    if downloaded:
        blender_script = os.path.join(BASE_OUT, "_convert_v33_to_fbx.py")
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
    bpy.ops.object.select_all(action='SELECT')
    for obj in bpy.context.selected_objects:
        if obj.type == 'MESH':
            bpy.context.view_layer.objects.active = obj
            bpy.ops.object.transform_apply(location=False, rotation=True, scale=True)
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
        blender_bin = "/Applications/Blender.app/Contents/MacOS/Blender"
        if not os.path.exists(blender_bin):
            blender_bin = "/opt/homebrew/bin/blender"
        subprocess.run([blender_bin, "--background", "--python", blender_script], check=True)
    print(f"=== V33 PHOTOGRAMMETRY FETCH COMPLETE ({len(downloaded)} FBX ready in {FBX_OUT}) ===")


if __name__ == "__main__":
    main()
