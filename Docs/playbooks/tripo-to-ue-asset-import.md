# Playbook: Tripo-to-UE Asset Import & Quality Checklist

- **Owner:** Asset Pipeline & Tech Artist
- **Trigger:** Any new 3D prop, landmark piece, or modular asset needed for Redhook or Blackwater Cove.
- **References:** [Docs/art-bible.md](../art-bible.md) · [Docs/licence-log.md](../licence-log.md) · [Tripo Pricing](https://www.tripo3d.ai/pricing) · [Tripo Terms](https://www.tripo3d.ai/terms) · [Blender](https://www.blender.org/) · [Instant Meshes](https://github.com/wjakob/instant-meshes)

---

## Hard Rules

- **Never use Hunyuan3D** (licence excludes the EU).
- **Never commit binary `.uasset`, `.fbx`, `.blend`, or textures to Git** — store raw files in `ArtSource/` and UE assets in `Content/` (Diversion/Perforce).
- **Never skip the licence log entry.**

---

## Step-by-Step Pipeline (~15–30 min per asset)

### Step 1: Source First (Before Generating Anything)
Check existing free/approved libraries first:
1. **Megascans on Fab** (surfaces, decals, clutter, vegetation)
2. **City Sample Buildings** & **PurePolygons Modular Building Set**
3. **Poly Haven** (CC0 models/textures) & **ambientCG** (CC0 PBR materials)

Only proceed to Step 2 if no approved source fits the silhouette or gameplay tag requirements.

### Step 2: Generate in Tripo (One-Off Props & Landmarks)
1. Start from a clean, grounded reference image matching [Docs/art-bible.md](../art-bible.md) (no neon, no stylised cartoons, no baked shadows/logos).
2. Generate in **Tripo** (enable Tripo's retopology option where helpful).
3. Record the **Tripo account plan** (`Free` = public/non-commercial; `Pro` = private) and generation ID immediately in [Docs/licence-log.md](../licence-log.md).
4. Save raw export into `ArtSource/Tripo/<asset_name>/`.

### Step 3: Blender Cleanup
Open the mesh in **Blender** and save the working file in `ArtSource/Blender/<asset_name>.blend`:
1. **Scale & transforms:** Set real-world dimensions in **metres**; run `Apply All Transforms` (Location/Rotation/Scale).
2. **Geometry hygiene:** Delete stray/floating geometry; run `Merge by Distance`; fix flipped normals (`Recalculate Outside`).
3. **Retopology & triangle budget:**
   - Standard props: **a few thousand triangles** (target ≤3k–5k).
   - Hero props / landmarks: **up to ~10k triangles**.
   - Use Blender `Decimate` (hard surface) or **Instant Meshes** (organic shapes).
4. **UVs & baking:** Unwrap clean non-overlapping UVs (channel 0 for textures, channel 1 clean for UE lightmap UVs). Bake Normal, Ambient Occlusion, and Base Colour maps — verify **zero baked directional shadows** and **zero unintended text/logos**.
5. **Texture sizing:** Export at **1K** by default; **2K strictly for hero props and faces**.
6. **Pivot & LODs:** Place object pivot at the **base centre** (or natural interaction hinge). Generate **2–3 manual LODs** (`LOD0`, `LOD1`, `LOD2`) — Nanite is NOT supported on iOS.
7. Export FBX (smoothing: Face or Edge, metres, Z-up) to `ArtSource/Exports/`.

### Step 4: Unreal Engine Import & Setup
1. Import FBX into the appropriate `Content/` folder (holding an exclusive lock if replacing an existing asset).
2. Configure **Collision** (simple box/capsule/convex hulls — never per-poly complex collision for gameplay props).
3. Configure **LOD screen sizes** (verify smooth pop-free transitions at play distances).
4. Verify **Lightmap UVs** (Channel 1, non-overlapping, reasonable lightmap resolution for baked CPU Lightmass).
5. Assign a **Material Instance** derived from one of Hyde's **6–10 Master Materials** (Brick, Concrete, Asphalt, Plaster, Metal, Glass, Wood, Fabric) with shared wetness support where outdoors.
6. Place in a lit test street/interior with a **Reflection Capture** and the **location colour-grading LUT** active.
7. Inspect on **iPad Pro (M5)** next to a reference **Megascans** asset.

### Step 5: Ship Quality Bar (All 5 Required)
- [ ] **Silhouette** reads clearly at third-person play distance (day, rain, and night).
- [ ] **Triangles & LODs** are within budget (≤~5k prop / ≤10k hero; 2–3 manual LODs).
- [ ] **Topology & pivot** are clean (metres, base pivot, valid collision, clean lightmap UVs).
- [ ] **Textures** have no baked shadows, artefacts, or logos, and respect 1K/2K caps.
- [ ] **Visual cohesion:** Sits seamlessly next to a Megascans asset in iPad lighting with location LUT enabled.
- [ ] **Licence log:** Entry added and verified in [Docs/licence-log.md](../licence-log.md).
