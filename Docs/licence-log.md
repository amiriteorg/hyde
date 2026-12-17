# Hyde — Asset & AI Licence Log

Every downloaded, purchased, recorded, or AI-generated asset used in **Hyde** must be logged here **before** entering `Content/` or `ArtSource/`.

## Hard Compliance Rules (from GDD)

1. **No Hunyuan3D** — explicitly forbidden because its licence excludes the EU.
2. **Tripo plan tracking** — record the exact Tripo plan tier for every generation. Free-plan outputs are **public and non-commercial**; Pro plan provides **private models**. Do not mix free-plan outputs into assets intended to stay private or ship outside free-tier terms.
3. **Avoid NC / ShareAlike traps where possible** — on Freesound, avoid Non-Commercial (`CC-BY-NC`) licences; prefer `CC0` or `CC-BY` (log attribution verbatim).
4. **Source first, generate second** — check Megascans, free kits, Poly Haven, and ambientCG before generating bespoke meshes in Tripo.
5. **Unreal Engine 5** — free to use; Epic's royalty (5% above $1M lifetime gross, checked December 2026) never applies to a private non-commercial gift.
6. **Companion reference** — cross-check detailed pricing/terms against *"Hyde: assets, AI tools and production solutions"*.

---

## Approved Upstream Sources (Baseline Catalog)

| Source ID | Source / Pack | Category | Licence / Terms | Status | Notes & Link |
| --- | --- | --- | --- | --- | --- |
| `SRC-001` | **Megascans on Fab (Quixel)** | Surfaces, decals, vegetation | Fab Standard Licence (free tier) | `Approved` | Backbone of grounded look (use 1K base, 2K hero). [Fab listing](https://www.fab.com/sellers/Quixel) |
| `SRC-002` | **City Sample Buildings** | Modular city facades | Fab Standard Licence (free) | `Approved` | Needs manual LOD and atlas optimization for iOS. [Fab listing](https://www.fab.com/listings/008fe959-5511-428e-93bd-f99b1179f6d5) |
| `SRC-003` | **PurePolygons Modular Building Set** | Modular city kit | Fab Standard Licence (free) | `Approved` | Modular building kit for Redhook blocks. [Fab listing](https://www.fab.com/listings/474a0598-ed86-40b6-baa1-c801d96ef4ab) |
| `SRC-004` | **MetaHuman** | Named resident faces/rigs | Epic / Unreal Engine EULA (UE rendering only) | `Approved` | iOS spec: LOD 3, hair cards, ≤2048 textures. [unrealengine.com](https://www.unrealengine.com/en-US/metahuman) |
| `SRC-005` | **Game Animation Sample (Motion Matching)** | Locomotion library (500+ anims) | Epic UE Sample Licence | `Approved` | Verify Motion Matching CPU cost on M5 iPad in Week 1. [Epic docs](https://dev.epicgames.com/documentation/unreal-engine/game-animation-sample-project-in-unreal-engine) |
| `SRC-006` | **Mixamo** | Locomotion & reactions | Adobe Mixamo terms (royalty-free) | `Approved` | Secondary locomotion/reaction animations. [mixamo.com](https://www.mixamo.com/) |
| `SRC-007` | **Poly Haven** | Textures, HDRIs, models | CC0 1.0 Universal | `Approved` | No attribution required. [License](https://polyhaven.com/license) |
| `SRC-008` | **ambientCG** | Tileable PBR materials | CC0 1.0 Universal | `Approved` | No attribution required. [License](https://docs.ambientcg.com/license/) |
| `SRC-009` | **Sonniss GDC Audio** | Ambience, footsteps, impacts | Royalty-free GDC bundle licence | `Approved` | Check individual bundle README if redistributed. [sonniss.com](https://sonniss.com/gameaudiogdc/) |
| `SRC-010` | **Freesound** | One-off SFX | Per-clip (`CC0` or `CC-BY` only — **no NC**) | `Conditional` | Log each individual clip URL, author, and licence below. [FAQ](https://freesound.org/help/faq/) |
| `SRC-011` | **Fab Limited-Time Free: Modular Subway Tunnels** | Subway station/tunnel kit | Fab Standard Licence (free forever once claimed) | `Action Required` | **Claim before 15:59 CET on 15 Dec 2026.** [Fab Limited-Time Free](https://www.fab.com/limited-time-free) |
| `SRC-012` | **Fab Limited-Time Free: NPC Eyes Sight System PRO** | NPC vision/sight reference or plugin | Fab Standard Licence (free forever once claimed) | `Action Required` | **Claim before 15:59 CET on 15 Dec 2026.** [Fab Limited-Time Free](https://www.fab.com/limited-time-free) |
| `SRC-013` | **Tripo AI** | Bespoke 3D props / landmarks | Plan-dependent (`Free` = public/NC; `Pro` = private) | `Conditional` | Log plan tier, prompt/ref origin, and asset ID for every mesh below. [Pricing](https://www.tripo3d.ai/pricing) · [Terms](https://www.tripo3d.ai/terms) |

---

## Individual Asset Ledger

Add one row per imported pack, audio clip, or Tripo-generated mesh.

| Asset ID | Date | Asset Path (`Content/` or `ArtSource/`) | Source / Tool | Plan / Licence | Attribution / Proof | Verified By |
| --- | --- | --- | --- | --- | --- | --- |
| `AST-001` | 2026-12-15 | `ArtSource/RedhookPBR/Textures/` (`asphalt_02`, `red_brick_03`, `cobblestone_floor_04`, `hexagonal_concrete_paving`, `weathered_brown_planks`) | Poly Haven (`SRC-007`) | CC0 1.0 Universal | `https://polyhaven.com/license` | Automated fetcher (`Scripts/fetch_polyhaven_redhook.py`) |
| `AST-002` | 2026-12-15 | `ArtSource/RedhookPBR/HDRIs/` (`dikhololo_night`, `cloudy_cliffside_road`) | Poly Haven (`SRC-007`) | CC0 1.0 Universal | `https://polyhaven.com/license` | Automated fetcher (`Scripts/fetch_polyhaven_redhook.py`) |
| `AST-003` | 2026-12-15 | `ArtSource/RedhookPBR/Models/` (`street_lamp_01`, `metal_trash_can`, `modular_chainlink_fence`, `wooden_picnic_table`) | Poly Haven (`SRC-007`) | CC0 1.0 Universal | `https://polyhaven.com/license` | Automated fetcher (`Scripts/fetch_polyhaven_redhook.py`) |
| `AST-004` | 2026-12-15 | `Content/CitySampleBuildings/` | Fab / Epic Games (`SRC-002`) | Fab Standard Licence (free) | Epic Games Launcher / Fab Library | User import |
| `AST-005` | 2026-12-15 | `Content/CitySampleVehicles/` | Fab / Epic Games | Fab Standard Licence (free) | Epic Games Launcher / Fab Library | User import |
| `AST-006` | 2026-12-15 | `Content/ModularSubwayTunnels/` & `Content/NY_Subway/` | Fab (`SRC-011`) | Fab Standard Licence (free) | Epic Games Launcher / Fab Library | User import |
| `AST-007` | 2026-12-15 | `Content/Fab/Right_hook/`, `Content/Fab/hit_by_a_bullet/` | Fab | Fab Standard Licence | Epic Games Launcher / Fab Library | User import |
| `AST-008` | 2026-12-15 | `Content/CitySampleCrowd/` | Epic Games City Sample (`SRC-002` / `SRC-004`) | Fab Standard Licence (free) | Epic Games Launcher / Fab Library | User import |
| `AST-009` | 2026-12-15 | `Content/ModularBuildingSet/` | PurePolygons Modular Building Set (`SRC-003`) | Fab Standard Licence (free) | Epic Games Launcher / Fab Library | User import |
| `AST-010` | 2026-12-15 | `Content/Megaplant_Library/` | Quixel Megascans Vegetation (`SRC-001`) | Fab Standard Licence (free tier) | Quixel / Fab Library | User import |
| `AST-011` | 2026-12-15 | `Content/ProceduralNaturePack/` | PurePolygons Procedural Nature Pack | Fab Standard Licence (free) | Epic Games Launcher / Fab Library | User import |
| `AST-012` | 2026-12-15 | `Content/Characters/` | Procedural Blender Cast & MetaHuman Retargets (`SRC-004`) | Project Original + Epic EULA | Regenerated via `Scripts/ue5_import_noir_cast.py` | Automated CI Audit |
| `AST-013` | 2026-12-15 | `Content/Materials/` | Procedural Redhook PBR Material Instances (`SRC-007` CC0) | Project Original + CC0 1.0 | Regenerated via `Scripts/ue5_import_redhook.py` | Automated CI Audit |
| `AST-014` | 2026-12-17 | `Content/ArtKit/HeroV45..HeroV49/` & `HydeWorldDirector` Audio Cues | Original Blender 5.3 Procedural Meshes + Procedural/Synthesized Audio | Project Original (MIT/Internal) | Regenerated via `Scripts/blender_sculpt_v4*.py` & `Scripts/ue5_import_v4*.py`; zero unlicensed recordings | Automated CI Audit (`Scripts/ci_audit_assets.py`) |
