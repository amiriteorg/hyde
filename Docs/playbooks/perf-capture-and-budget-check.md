# Playbook: Perf Capture & Budget Check on iPad

- **Owner:** iPad Performance & Build Engineer + QA & Verification Agent
- **Trigger:** Nightly on active milestones, after any new Redhook block/asset/shader/crowd change, and before every weekly playable build.
- **References:** [Profiling iOS with Native Tools](https://dev.epicgames.com/documentation/unreal-engine/profiling-ios-projects-with-platformnative-tools) · [Mobile Performance Guidelines](https://dev.epicgames.com/documentation/unreal-engine/performance-guidelines-for-mobile-devices-in-unreal-engine) · [Gauntlet Automation](https://dev.epicgames.com/documentation/unreal-engine/gauntlet-automation-framework-overview-in-unreal-engine)

---

## Target Budgets (Hard Regression Thresholds)

| Metric | iPad Pro M5 (Lead) | Android High | Android Low |
| --- | --- | --- | --- |
| **Gameplay Frame Rate** | **60 fps** (≤16.6 ms; 120 Hz menus/corkboard) | 60 fps | 30 fps |
| **Draw Calls / View** | **≤700** | ≤600 | ≤400 |
| **Triangles / View** | **≤500,000** | ≤400,000 | ≤250,000 |
| **Render Resolution** | Native or 0.85× temporal upscaling | 0.75× | 0.60× |
| **Shadowed Movable Lights** | **≤4** | ≤2 | ≤1 |
| **Named Residents (Full Anim)** | **40** | 24 | 12 |
| **Crowd Agents Visible** | **150** (+ distant vertex-anim instances) | 80 | 40 |
| **Moving Vehicles On Screen** | **~25** | — | — |
| **Persistent Blood Decals** | **≤2,000** | ≤800 | ≤300 |
| **Peak Memory** | **<3 GB** | <2 GB | <1.5 GB |
| **Sim Core Tick Cost / Frame** | **<2.5 ms** | <3.0 ms | <3.5 ms |

> **Governance rule:** Any unwaived regression over M5 budget **blocks the milestone** until fixed.

---

## Step-by-Step Procedure

### 1. Build & Prepare Capture Target
1. Deploy a `Test` or `Development` build (never profile Editor PIE on Mac as a substitute for iPad Metal hardware) to the physical **iPad Pro (M5)** with the `iPadPro_M5` device profile active.
2. Disable background apps on the iPad, confirm stable thermal state (not hot from charging/prior runs), and connect via USB to William's Mac.

### 2. Run Scripted Flythrough & Gameplay Stress Pass
Execute the deterministic **Redhook Benchmark Flythrough** (via Gauntlet or console automation command) across three lighting/weather scenarios (`Day`, `Night + Rain`, `Peak Rush Hour`):
1. Street-level walk past Corliss College, Ashgrove Heights stoops, and Sal's Diner (peak pedestrians + vehicles + puddles).
2. Rooftop overlook across the full slice + HLOD skyline backdrop (worst-case draw calls & triangles).
3. Streamed interior transitions (college lobby → dorm floor → diner → subway station) to catch streaming/PSO shader hitches.
4. Active crime-scene stress room (decals at pool cap + luminol pass + dynamic torch + nearby witnesses).

### 3. Capture Metrics
Collect metrics using Unreal Insights / `stat unit`, `stat rhi`, `stat scenerendering`, `stat memory`, plus **Xcode Metal System Trace / Instruments**:
- Frame time (avg, p95, p99, worst hitch ms)
- Game thread, Render thread, RHI/GPU time
- `HydeSimCore` tick time (ms/frame)
- Peak & p95 Draw Calls and Primitives/Triangles per view
- Peak physical memory footprint (MB) and thermal state
- Shader/PSO compilation hitches (must be **0** during gameplay flythrough)

### 4. Produce Report & Flag Regressions
Save the summary report in the weekly build notes / CI artifact with:
- Git SHA, Content revision, iOS/iPadOS version, device model
- Pass/Fail table against every budget row above
- Delta vs. previous baseline build
- Top 3 hotspots (e.g., specific block sublevel, material shader, MetaHuman LOD, Mass processor, or Niagara emitter)

### 5. Triage Any Red Metric
- If **Draw Calls > 700:** Audit non-instanced kit pieces (convert to ISM/HISM/Packed Level Actors), check decal overlap, verify HLOD activation distances.
- If **Triangles > 500k:** Inspect missing manual LODs, MetaHuman LOD 3 enforcement, or un-culled interior sublevels (check Precomputed Visibility).
- If **GPU > 16.6 ms:** Check shadowed movable light count (≤4), rain/reflection overdraw, alpha-tested foliage/hair cards, and post-process (ensure heavy DoF is disabled).
- If **Sim > 2.5 ms:** Profile `HydeSimCore` tick frequency (verify 10 Hz nearby / 1-per-game-minute distant split and Mass LOD tiers).
- If **Hitches > 0:** Verify PSO pre-caching and async interior streaming triggers.

---

## Exit Gate

- [ ] Captured on physical **iPad Pro (M5)** (not Mac Editor).
- [ ] All budget metrics recorded and compared against baseline.
- [ ] Zero unresolved milestone-blocking regressions (or regression ticket filed with owner and milestone block label).

---

## Recorded Mac Apple Silicon (M5 Pro · Metal SM6 · 1600×900) Baseline Progression

| Pass | Benchmark Scene | Avg FPS | Min FPS | p95 Frame Time | Notes |
| --- | --- | --- | --- | --- | --- |
| **Pass V45** | `v42_coastal_fog_corliss` (Pre-HISM) | 20.6 | 9.2 | 86.5 ms | 3,073 individual actors before HISM batching |
| **Pass V46** | `v42_coastal_fog_corliss` (Post-HISM) | **33.3** (+61.7%) | **28.4** (3.1×) | **31.6 ms** (-63.5%) | 2,125 instances collapsed into 61 `AHydeISMBatchActor` batches |
| **Pass V47** | `v47_borough_pursuit_drift` | **35.8** | **32.7** | **29.9 ms** | Multi-block cruiser chase + dynamic brake/strobe lighting |
| **Pass V49** | `v49_rooftop_catwalk_parkour` (+14.3m) | **39.0** | **32.9** | **28.5 ms** | Full borough rooftop overlook + Manhattan Bridge + 25 skyscrapers |
| **Pass V52** | `v52_thermal_burnin_soak` (Storm + Pursuit + HISM PCG + Smart Jobs) | **35.3** | **32.5** | **29.5 ms** | Worst-case burn-in stress: Storm Rain, lightning, active PD strobes, 2,200+ HISM assets, 14 Smart-Object job slots (1.2 ms avg→p95 variance) |
