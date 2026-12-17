"""
Fetch CC0 2K PBR road/stone/cobble/brick textures from PolyHaven API (pure stdlib!)
+ render crisp readable Noir hero textures via macOS CoreGraphics/Swift:
  - T_Redhook_Ledger_Box_HQ.png
  - T_NYC_Payphone_Canopy_HQ.png
  - T_NYC_Mailbox_HQ.png
"""
import json
import os
import subprocess
import urllib.request

PH_ROOT = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/PolyHavenV8"
HERO_TEX = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroTextures"
os.makedirs(PH_ROOT, exist_ok=True)
os.makedirs(HERO_TEX, exist_ok=True)

HEADERS = {"User-Agent": "HydeRedhookUE5/1.0 (CC0 asset builder)"}


def fetch_json(url):
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=25) as r:
        return json.loads(r.read().decode("utf-8"))


def download_file(url, dst):
    if os.path.exists(dst) and os.path.getsize(dst) > 20000:
        print(f"[SKIP] {dst}")
        return True
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req, timeout=45) as r:
        data = r.read()
    with open(dst, "wb") as f:
        f.write(data)
    print(f"[OK] {dst} ({len(data)//1024} KB)")
    return True


def fetch_polyhaven_textures():
    targets = [
        ("asphalt_02",           ["asphalt_02", "asphalt_04", "asphalt_pit_lane"]),
        ("cobblestone_pavement", ["cobblestone_pavement", "cobblestone_floor_08", "cobblestone_05"]),
        ("concrete_pavement",    ["concrete_pavement", "concrete_floor_worn_001", "concrete_tiles"]),
        ("red_brick_03",         ["red_brick_03", "brick_wall_001", "red_brick"]),
    ]
    for folder_name, candidates in targets:
        out_dir = os.path.join(PH_ROOT, folder_name)
        os.makedirs(out_dir, exist_ok=True)
        for asset_id in candidates:
            try:
                files = fetch_json(f"https://api.polyhaven.com/files/{asset_id}")
                got_any = False
                for ch_key, out_tag in [
                    ("Diffuse", "diff"),
                    ("nor_dx",  "nor"),
                    ("nor_gl",  "nor"),
                    ("Rough",   "rough"),
                    ("AO",      "ao"),
                    ("Displacement", "disp"),
                ]:
                    existing = [os.path.join(out_dir, f"{folder_name}_{out_tag}{ext}") for ext in (".jpg", ".png")]
                    if any(os.path.exists(p) and os.path.getsize(p) > 20000 for p in existing):
                        got_any = True
                        continue
                    node = files.get(ch_key)
                    if not isinstance(node, dict):
                        continue
                    res = node.get("2k") or node.get("1k")
                    if not isinstance(res, dict):
                        continue
                    fmt = res.get("jpg") or res.get("png")
                    if isinstance(fmt, dict) and fmt.get("url"):
                        ext = ".png" if fmt["url"].lower().endswith(".png") else ".jpg"
                        download_file(fmt["url"], os.path.join(out_dir, f"{folder_name}_{out_tag}{ext}"))
                        got_any = True
                if got_any:
                    print(f"[PH_V8] Ready {folder_name} from PolyHaven '{asset_id}'")
                    break
            except Exception as e:
                print(f"[PH_V8] Candidate {asset_id} skipped: {e}")


SWIFT_RENDER = r'''
import AppKit
import Foundation

let outDir = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroTextures"

func savePNG(_ img: NSImage, _ name: String) {
    guard let tiff = img.tiffRepresentation,
          let rep = NSBitmapImageRep(data: tiff),
          let png = rep.representation(using: .png, properties: [:]) else { return }
    let url = URL(fileURLWithPath: outDir + "/" + name)
    try? png.write(to: url)
    print("[HERO_TEX] Saved " + url.path)
}

func drawText(_ str: String, x: CGFloat, y: CGFloat, size: CGFloat, color: NSColor, bold: Bool = true) {
    let font = bold ? (NSFont(name: "Georgia-Bold", size: size) ?? NSFont.boldSystemFont(ofSize: size))
                    : (NSFont(name: "Georgia", size: size) ?? NSFont.systemFont(ofSize: size))
    let attrs: [NSAttributedString.Key: Any] = [.font: font, .foregroundColor: color]
    NSAttributedString(string: str, attributes: attrs).draw(at: NSPoint(x: x, y: y))
}

// 1. THE REDHOOK LEDGER Newspaper Box Front Page (1024x1024)
do {
    let img = NSImage(size: NSSize(width: 1024, height: 1024))
    img.lockFocus()
    NSColor(calibratedRed: 0.84, green: 0.80, blue: 0.72, alpha: 1).setFill()
    NSBezierPath.fill(NSRect(x: 0, y: 0, width: 1024, height: 1024))
    NSColor(calibratedRed: 0.09, green: 0.09, blue: 0.10, alpha: 1).setFill()
    NSBezierPath.fill(NSRect(x: 40, y: 820, width: 944, height: 156))
    drawText("THE REDHOOK LEDGER", x: 64, y: 874, size: 70, color: NSColor(calibratedRed: 0.94, green: 0.91, blue: 0.85, alpha: 1))
    drawText("NIGHT EDITION  ·  CORLISS COLLEGE & ASHGROVE HEIGHTS  ·  50¢", x: 74, y: 834, size: 22, color: NSColor(calibratedRed: 0.78, green: 0.74, blue: 0.66, alpha: 1), bold: false)
    drawText("BLACKOUT STALKS", x: 54, y: 700, size: 84, color: NSColor(calibratedRed: 0.56, green: 0.07, blue: 0.07, alpha: 1))
    drawText("CORLISS AVENUE", x: 54, y: 602, size: 82, color: NSColor(calibratedRed: 0.08, green: 0.08, blue: 0.09, alpha: 1))
    NSColor(calibratedRed: 0.13, green: 0.16, blue: 0.21, alpha: 1).setFill()
    NSBezierPath.fill(NSRect(x: 54, y: 210, width: 520, height: 355))
    NSColor(calibratedRed: 0.56, green: 0.07, blue: 0.07, alpha: 1).setFill()
    NSBezierPath.fill(NSRect(x: 54, y: 110, width: 916, height: 74))
    drawText("ASHGROVE PD SEEK SILVER-HAIRED SUSPECT IN RAINSTORM", x: 86, y: 132, size: 28, color: .white)
    for row in 0..<10 {
        NSColor(calibratedRed: 0.22, green: 0.20, blue: 0.18, alpha: 1).setFill()
        NSBezierPath.fill(NSRect(x: 604, y: 225 + CGFloat(row) * 34, width: 364, height: 14))
    }
    img.unlockFocus()
    savePNG(img, "T_Redhook_Ledger_Box_HQ.png")
}

// 2. NYC PAYPHONE BACKLIT CANOPY (1024x256)
do {
    let img = NSImage(size: NSSize(width: 1024, height: 256))
    img.lockFocus()
    NSColor(calibratedRed: 0.08, green: 0.18, blue: 0.34, alpha: 1).setFill()
    NSBezierPath.fill(NSRect(x: 0, y: 0, width: 1024, height: 256))
    NSColor(calibratedRed: 0.88, green: 0.92, blue: 0.96, alpha: 1).setFill()
    NSBezierPath.fill(NSRect(x: 20, y: 20, width: 984, height: 216))
    NSColor(calibratedRed: 0.08, green: 0.22, blue: 0.44, alpha: 1).setFill()
    NSBezierPath.fill(NSRect(x: 38, y: 38, width: 200, height: 180))
    drawText("NYC", x: 64, y: 92, size: 62, color: .white)
    drawText("TELEPHONE", x: 274, y: 74, size: 106, color: NSColor(calibratedRed: 0.07, green: 0.17, blue: 0.34, alpha: 1))
    img.unlockFocus()
    savePNG(img, "T_NYC_Payphone_Canopy_HQ.png")
}

// 3. WEATHERED U.S. MAIL COLLECTION BOX (1024x1024)
do {
    let img = NSImage(size: NSSize(width: 1024, height: 1024))
    img.lockFocus()
    NSColor(calibratedRed: 0.08, green: 0.17, blue: 0.34, alpha: 1).setFill()
    NSBezierPath.fill(NSRect(x: 0, y: 0, width: 1024, height: 1024))
    NSColor(calibratedRed: 0.88, green: 0.90, blue: 0.92, alpha: 1).setFill()
    NSBezierPath.fill(NSRect(x: 74, y: 600, width: 876, height: 210))
    drawText("U.S. MAIL", x: 162, y: 642, size: 132, color: NSColor(calibratedRed: 0.08, green: 0.18, blue: 0.36, alpha: 1))
    NSColor(calibratedRed: 0.68, green: 0.10, blue: 0.10, alpha: 1).setFill()
    NSBezierPath.fill(NSRect(x: 74, y: 545, width: 876, height: 34))
    drawText("REDHOOK COLLECTION · 21:00", x: 158, y: 458, size: 46, color: NSColor(calibratedRed: 0.84, green: 0.87, blue: 0.91, alpha: 1))
    img.unlockFocus()
    savePNG(img, "T_NYC_Mailbox_HQ.png")
}
'''


def build_hero_prop_graphics():
    subprocess.run(["swift", "-"], input=SWIFT_RENDER.encode("utf-8"), check=True)


if __name__ == "__main__":
    fetch_polyhaven_textures()
    build_hero_prop_graphics()
    print("=== V8 TEXTURE FETCH & HERO GRAPHICS COMPLETE ===")
