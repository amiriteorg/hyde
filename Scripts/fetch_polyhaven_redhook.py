#!/usr/bin/env python3
"""
Downloads CC0 photogrammetry PBR textures (Diffuse + DX Normal + ARM packed AO/Rough/Metal),
rainy/overcast night HDRIs, and urban 3D models from Poly Haven into ArtSource/RedhookPBR/
for direct ingestion into Unreal Engine 5.9.
"""
import json
import os
import urllib.request
from pathlib import Path
from typing import List, Optional

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "ArtSource" / "RedhookPBR"
HEADERS = {"User-Agent": "HydeRedhookUE5Setup/1.0 (CC0 asset fetcher)"}


def fetch_json(url: str):
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=30) as resp:
        return json.loads(resp.read().decode("utf-8"))


def download_file(url: str, dest: Path):
    dest.parent.mkdir(parents=True, exist_ok=True)
    if dest.exists() and dest.stat().st_size > 1024:
        print(f"  [skip] {dest.relative_to(ROOT)}")
        return
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=60) as resp:
        dest.write_bytes(resp.read())
    print(f"  [ok]   {dest.relative_to(ROOT)} ({dest.stat().st_size // 1024} KB)")


def pick_best(catalog: dict, keywords: List[str], exclude: Optional[List[str]] = None) -> Optional[str]:
    exclude = exclude or []
    scored = []
    for aid, meta in catalog.items():
        hay = (aid + " " + " ".join(meta.get("tags", [])) + " " + " ".join(meta.get("categories", []))).lower()
        if any(ex in hay for ex in exclude):
            continue
        score = sum(1 for kw in keywords if kw in hay)
        if score > 0:
            scored.append((score, meta.get("download_count", 0), aid))
    if not scored:
        return None
    scored.sort(reverse=True)
    return scored[0][2]


def download_texture(asset_id: str, folder_name: str, res: str = "2k"):
    print(f"\nTexture: {asset_id} -> {folder_name} ({res})")
    files = fetch_json(f"https://api.polyhaven.com/files/{asset_id}")
    # Unreal uses DirectX normal (nor_dx), Diffuse, and packed ARM (Ambient Occlusion, Roughness, Metallic)
    for map_key in ["Diffuse", "nor_dx", "arm", "Rough", "ao"]:
        if map_key not in files:
            continue
        res_map = files[map_key].get(res) or files[map_key].get("1k")
        if not res_map:
            continue
        fmt = "png" if "png" in res_map else ("jpg" if "jpg" in res_map else next(iter(res_map)))
        url = res_map[fmt]["url"]
        ext = os.path.splitext(url)[1] or f".{fmt}"
        download_file(url, OUT / "Textures" / folder_name / f"{folder_name}_{map_key}{ext}")


def download_hdri(asset_id: str, out_name: str, res: str = "2k"):
    print(f"\nHDRI: {asset_id} -> {out_name} ({res})")
    files = fetch_json(f"https://api.polyhaven.com/files/{asset_id}")
    hdri_data = files.get("hdri", {}).get(res) or files.get("hdri", {}).get("1k")
    if not hdri_data:
        return
    fmt = "hdr" if "hdr" in hdri_data else next(iter(hdri_data))
    url = hdri_data[fmt]["url"]
    download_file(url, OUT / "HDRIs" / f"{out_name}.{fmt}")


def download_model(asset_id: str, folder_name: str, res: str = "2k"):
    print(f"\n3D Model: {asset_id} -> {folder_name} ({res})")
    files = fetch_json(f"https://api.polyhaven.com/files/{asset_id}")
    # Prefer FBX for Unreal Engine 5.9 (or gltf fallback)
    for fmt in ["fbx", "gltf"]:
        if fmt not in files:
            continue
        res_block = files[fmt].get(res) or files[fmt].get("1k")
        if not res_block:
            continue
        inner = res_block.get(fmt) or next(iter(res_block.values()))
        main_url = inner["url"]
        dest_dir = OUT / "Models" / folder_name
        download_file(main_url, dest_dir / os.path.basename(main_url))
        for rel_path, inc in inner.get("include", {}).items():
            download_file(inc["url"], dest_dir / rel_path)
        return


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    print("Querying Poly Haven CC0 catalogs...")
    tex_cat = fetch_json("https://api.polyhaven.com/assets?t=textures")
    hdri_cat = fetch_json("https://api.polyhaven.com/assets?t=hdris")
    mod_cat = fetch_json("https://api.polyhaven.com/assets?t=models")

    chosen_textures = {
        "WetAsphalt":   pick_best(tex_cat, ["asphalt", "wet", "road"]) or pick_best(tex_cat, ["asphalt", "road"]),
        "BrownstoneBrick": pick_best(tex_cat, ["brick", "brown", "old", "wall"], exclude=["floor", "pavement"]),
        "Cobblestone":  pick_best(tex_cat, ["cobblestone", "street", "wet"]) or pick_best(tex_cat, ["cobblestone"]),
        "SidewalkConcrete": pick_best(tex_cat, ["concrete", "pavement", "tiles"]) or pick_best(tex_cat, ["concrete", "floor"]),
        "HarbourTimber": pick_best(tex_cat, ["wood", "planks", "weathered"]) or pick_best(tex_cat, ["planks"]),
    }

    chosen_hdris = {
        "Redhook_Night_City": pick_best(hdri_cat, ["night", "urban", "street"]) or pick_best(hdri_cat, ["night", "city"]),
        "Redhook_Overcast_Harbour": pick_best(hdri_cat, ["overcast", "urban", "cloudy"]) or pick_best(hdri_cat, ["overcast", "clouds"]),
    }

    chosen_models = {
        "StreetLamp": pick_best(mod_cat, ["street", "lamp"]) or "street_lamp_01",
        "SecurityLight": pick_best(mod_cat, ["security", "light", "wall"]),
        "WoodenCrate": pick_best(mod_cat, ["wooden", "crate"]),
        "ParkBench": pick_best(mod_cat, ["bench", "park"]) or pick_best(mod_cat, ["bench"]),
        "TrashBin": pick_best(mod_cat, ["trash", "bin"]) or pick_best(mod_cat, ["barrel", "metal"]),
    }

    manifest = {"textures": chosen_textures, "hdris": chosen_hdris, "models": chosen_models}
    print("Selected CC0 Poly Haven assets:", json.dumps(manifest, indent=2))
    (OUT / "manifest.json").write_text(json.dumps(manifest, indent=2))

    for name, aid in chosen_textures.items():
        if aid:
            download_texture(aid, name, res="2k")
    for name, aid in chosen_hdris.items():
        if aid:
            download_hdri(aid, name, res="2k")
    for name, aid in chosen_models.items():
        if aid:
            download_model(aid, name, res="2k")

    print("\nAll CC0 Poly Haven assets fetched cleanly to:", OUT)


if __name__ == "__main__":
    main()
