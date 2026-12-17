# Hyde — Art Bible

Visual standard and technical art guardrails for **Hyde** (*Hyde: Redhook* and the *Blackwater Cove* island chapter). Distilled from [Docs/GDD.md](GDD.md#art-direction) and kept in lockstep with it.

## 1. Visual Identity & Pillars

- **Target family:** Grounded, semi-realistic 3D in the visual family of **GTA V** (streets, wet urban grit, architecture) and **Hitman / Agent 47** (clean readable interiors, social stealth, believable human proportions and faces).
- **Atmosphere over spectacle:** Rain-slick asphalt, rising street-vent steam, brick and brownstone, sodium streetlamps, cold fluorescent subway/diner tubes, autumn park leaves, fog off the river/sea. Lighting and weather carry the dread.
- **Explicit non-goals (hard ban):**
  - **No neon** and **no cyberpunk** look.
  - No holograms, no glowing sci-fi signage, no chrome future aesthetics.
  - Light comes strictly from grounded diegetic sources: streetlamps, apartment/shop windows, vehicle headlights, station fluorescent tubes, park lamps, torches, and lanterns.
- **UI aesthetic:** Bold and minimal — strong typography, deep black/slate surfaces, bone-white paper/cards, arterial red threads and highlights, hard cuts. Evidence uses distinct **shapes and icons** in addition to colour.

---

## 2. Colour Palettes

### Redhook (Main Setting)

| Swatch | Hex | Role |
| --- | --- | --- |
| **Wet Asphalt** | `#1B2126` | Streets, night, shadow |
| **Brownstone** | `#5A3B2E` | Houses, stoops, old brick |
| **Sodium** | `#D98E2B` | Streetlights, warm night |
| **Station Tube** | `#C9D3CF` | Fluorescent light, subway/diner tiles |
| **River Grey** | `#5F6D73` | Water, fog, steel |
| **Park Rust** | `#9C4A1A` | Autumn leaves, Ravenhill Park |
| **Arterial** | `#9E1B1B` | Blood, red thread, danger |

### Blackwater Cove (Island Chapter)

| Swatch | Hex | Role |
| --- | --- | --- |
| **Deep Sound** | `#0E1A22` | Night water, shadow floor |
| **Wet Slate** | `#2B3640` | Roofs, cliffs, UI panels |
| **Sea Fog** | `#6E7F8A` | Fog, distance, daylight |
| **Uniform Navy** | `#1F2A4A` | Academy uniforms, the council |
| **Bone** | `#D9D2C3` | Paper, skin, foam |
| **Lantern** | `#E8A33D` | Warm light, Lantern Festival |
| **Arterial** | `#9E1B1B` | Blood, red thread, danger |

---

## 3. Achieving the Look on iPad Pro (M5)

Hyde reproduces GTA V / Hitman craft at mobile scale without console/PC hardware features:

| Pillar | Technical Rule |
| --- | --- |
| **No Lumen / No Nanite** | Neither is shipping on iOS/iPadOS (UE 5.9). All streets and interiors rely on **baked lightmaps** (CPU Lightmass on Mac), precomputed visibility, and reflection captures per street segment and per interior. |
| **Renderer** | Mobile Metal renderer (Forward vs. Deferred to be locked in [OPEN-001](decision-log.md#open-decisions-to-settle) during Week-1 iPad spike). Light scenarios per time/weather: `Day`, `Dusk`, `Night`, `Rain` (plus `Storm`, `Festival` for island). |
| **Dynamic Hero Lights** | Hard cap of **4 shadowed movable lights** on iPad Pro M5 (2 Android High, 1 Android Low): torches, lanterns, headlights, train interiors, lighthouse beam. |
| **Master Material Library** | **6 to 10 master materials** (`Brick`, `Concrete`, `Asphalt`, `Plaster`, `Metal`, `Glass`, `Wood`, `Fabric`, plus shared wetness parameter) fed by 1K Megascans / Poly Haven / ambientCG textures with tint and dirt masks. **2K textures reserved strictly for hero props and faces.** |
| **Decals (Lived-in + Forensics)** | Grime, cracks, puddles, reflections, and blood/spatter are decals. Blood decals are **simulated forensic data** (readable for drops, cast-off arcs, arterial spurts, smears, voids, and luminol arcs after bleach), capped at **2,000 persistent blood decals** on M5. |
| **Characters & LODs** | **MetaHuman** for named residents (~40) at Epic's iOS spec: **LOD 3, hair cards, textures ≤2048** (validated in Week-1 15-MetaHuman spike). Mass crowd uses lighter reskinned modular bodies + distant vertex-animated instances. Every realistic static mesh ships with **2–3 manual LODs**. |
| **Colour Grading & Post** | One custom **LUT per location** (street, apartment, precinct, subway, college), restrained bloom, subtle vignette, switchable film grain. **Skip heavy depth of field on iPad.** |
| **View Budgets (Epic Mobile Guideline)** | **≤700 draw calls** and **≤500,000 triangles** per view; **60 fps** gameplay (**120 Hz** ProMotion menus/corkboard); **<3 GB** memory on M5. Hero spaces get polish; distant blocks use HLOD proxies and fog. |

---

## 4. Violence & Gore Presentation Tiers

Violence is weighty, grounded, and readable as forensic evidence. Changing the **Gore** setting alters **rendering only** — underlying simulation evidence (spatter type, angle, luminol trace, clothing contamination) is strictly invariant:

- **`Full` (Default):** Realistic wounds by weapon type, readable blood spatter patterns, pooling blood, soaked clothing, shoe-tracked footprints.
- **`Stylised`:** Reduced anatomical gore while preserving clear, readable forensic blood/spatter shapes and colour cues.
- **`Off`:** Non-graphic visual markers / suppressed blood visuals while keeping all forensic clues, UV/luminol inspections, and icons fully playable.

---

## 5. Asset Quality Bar (Ship Gate)

Every asset (kit-bashed, downloaded, or Tripo-generated) passes all five checks before entering `Content/`:

1. **Silhouette:** Reads cleanly at third-person play distance against wet asphalt / fog.
2. **Budget & LODs:** Props a few thousand tris; hero props ≤10k tris; 2–3 manual LODs with tuned screen sizes.
3. **Clean Topology & Scale:** Real-world metres, transforms applied, no floating geometry, pivot placed at base, clean UVs + lightmap UVs.
4. **Texture Hygiene:** No baked-in directional shadows, watermarks, or real-world logos; 1K default (2K hero/face only).
5. **In-Engine Cohesiveness:** Sits convincingly next to a Megascans asset under iPad lighting with the location LUT enabled.

---

## 6. Reference Board Index *(To Populate by William)*

Collect curated reference stills in `ArtSource/References/` (outside Git) and index key mood/material takeaways here:

- [ ] **Redhook Streets (Day / Rain / Night):** GTA V urban street photography, wet asphalt reflections, brownstone stoops, sodium lamp falloff.
- [ ] **Interiors (Corliss College, Ashgrove Precinct, Sal's Diner, Walk-ups):** Hitman interior readability, fluorescent tile corridors, cluttered desks, sightlines.
- [ ] **Subway & Waterfront:** Concrete piers, fog over steel/water, tiled platforms, service tunnels.
- [ ] **UI & Corkboard:** Minimal typography, dark slate + bone + arterial red thread hierarchy.
