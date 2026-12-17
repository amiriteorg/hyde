"""
Downloads verified CC0 2K PBR textures & real scanned 3D props from PolyHaven public API
into ArtSource/PolyHavenV6/ (zero credentials, zero login, strictly CC0).
"""
import json
import os
import urllib.request

BASE_OUT = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/PolyHavenV6"
TEX_OUT = os.path.join(BASE_OUT, "Textures")
MOD_OUT = os.path.join(BASE_OUT, "Models")
os.makedirs(TEX_OUT, exist_ok=True)
os.makedirs(MOD_OUT, exist_ok=True)

HEADERS = {"User-Agent": "HydeUE5StudioBuilder/1.0"}

TEXTURES = [
    "fabric_leather_02",
    "green_metal_rust",
    "sandstone_blocks_05",
    "rusty_metal_04",
    "castle_brick_02_red",
]

MODELS = [
    "fire_hydrant",
    "trashbag",
    "metal_trash_can",
    "industrial_wall_lamp",
    "street_lamp_01",
    "all_purpose_cleaner",
]


def fetch_json(url):
    req = urllib.request.Request(url, headers=HEADERS)
    return json.loads(urllib.request.urlopen(req, timeout=30).read().decode())


def download(url, dest):
    if os.path.exists(dest) and os.path.getsize(dest) > 1024:
        print(f"  [CACHED] {os.path.basename(dest)}")
        return dest
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=60) as r, open(dest, "wb") as f:
        f.write(r.read())
    kb = os.path.getsize(dest) // 1024
    print(f"  [OK] {os.path.basename(dest)} ({kb} KB)")
    return dest


def fetch_textures():
    for tid in TEXTURES:
        print(f"=== Texture: {tid} ===")
        files = fetch_json(f"https://api.polyhaven.com/files/{tid}")
        tdir = os.path.join(TEX_OUT, tid)
        os.makedirs(tdir, exist_ok=True)
        for map_key, out_suffix in [
            ("Diffuse", "diff"),
            ("nor_dx", "nor_dx"),
            ("Rough", "rough"),
            ("AO", "ao"),
            ("Metal", "metal"),
        ]:
            node = files.get(map_key)
            if not isinstance(node, dict):
                continue
            res_node = node.get("2k") or node.get("1k")
            if not isinstance(res_node, dict):
                continue
            fmt = res_node.get("png") or res_node.get("jpg")
            if not isinstance(fmt, dict) or "url" not in fmt:
                continue
            ext = "png" if "png" in res_node else "jpg"
            download(fmt["url"], os.path.join(tdir, f"{tid}_{out_suffix}.{ext}"))


def fetch_models():
    for mid in MODELS:
        print(f"=== Model: {mid} ===")
        files = fetch_json(f"https://api.polyhaven.com/files/{mid}")
        mdir = os.path.join(MOD_OUT, mid)
        os.makedirs(mdir, exist_ok=True)
        # Prefer gltf (2k -> 1k) with included textures, or fbx!
        gltf = files.get("gltf", {})
        res = gltf.get("2k") or gltf.get("1k")
        if res and "gltf" in res:
            entry = res["gltf"]
            download(entry["url"], os.path.join(mdir, f"{mid}.gltf"))
            for rel_path, inc in entry.get("include", {}).items():
                if "url" in inc:
                    download(inc["url"], os.path.join(mdir, rel_path))
        else:
            fbx = files.get("fbx", {})
            fres = fbx.get("2k") or fbx.get("1k")
            if fres and "fbx" in fres:
                entry = fres["fbx"]
                download(entry["url"], os.path.join(mdir, f"{mid}.fbx"))
                for rel_path, inc in entry.get("include", {}).items():
                    if "url" in inc:
                        download(inc["url"], os.path.join(mdir, rel_path))


if __name__ == "__main__":
    fetch_textures()
    fetch_models()
    print("=== POLYHAVEN V6 FETCH COMPLETE ===")
