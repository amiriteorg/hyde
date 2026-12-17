# Playbook: Redhook Block-Building Recipe

- **Owner:** Environment & Level Builder
- **Trigger:** Building or revising any of the 6–10 playable blocks or interiors of Redhook (Vertical Slice starts with 2 blocks: Corliss College building, brownstone row, and Sal's Diner on Cutter's Row).
- **References:** [Docs/GDD.md](../GDD.md#main-setting-redhook) · [Docs/art-bible.md](../art-bible.md) · [PCG Docs](https://dev.epicgames.com/documentation/unreal-engine/using-pcg-generation-modes-in-unreal-engine) · [HLOD Docs](https://dev.epicgames.com/documentation/unreal-engine/hierarchical-level-of-detail-overview-in-unreal-engine) · [Visibility & Occlusion](https://dev.epicgames.com/documentation/unreal-engine/visibility-and-occlusion-culling-in-unreal-engine)

---

## Ownership & Locking Rule

- **Each Redhook block is its own sublevel** so agents and builders never collide on a `.umap`.
- Acquire an **exclusive file lock** in Diversion/Perforce before opening the block sublevel.
- If authoring via **Unreal MCP**, review every spawned actor, material, and transform in Unreal Editor before saving/checking in.

---

## Step-by-Step Recipe

### 1. Greybox Blockout & Sandbox Sightlines
1. Block out street widths, stoops, alleys, vertical routes (rooftops, fire escapes, service stairs, elevator shafts), and interior entry points.
2. Validate core sandbox metrics in third-person with controller movement:
   - Line-of-sight corridors for CCTV cones and street witnesses (learnt blind spots must exist).
   - At least two ways into/out of key interiors (e.g., front lobby + fire escape / back stair / basement / service tunnel).
   - Clear NavMesh paths for named residents and Mass Entity pedestrian lanes + traffic splines.
   - Smart Object sockets placed for block activities (benches, stoops, diner stools, lockers, dumpsters, hiding spots).

### 2. Modular Kit Placement
1. Dress the greybox using modular facade kits (City Sample Buildings / PurePolygons adapted with manual LODs).
2. Convert repeated kit pieces into **Instanced Static Meshes (ISM / HISM)** and **Packed Level Actors** to protect the **700 draw-call** mobile budget.
3. Non-enterable storefronts use cheap shop-front interior cards (no full modeled interiors).

### 3. Shared Master Materials & Wetness
1. Assign only instances of the **6–10 master materials** (1K base textures, tint/dirt masks, shared **wetness parameter** for rain scenarios).
2. Layer lived-in character via **decals** (grime, brick cracks, puddles, street vents) — keep decal bounds tight so they don't bloat overdraw or compete with the 2,000 persistent blood-decal budget.
3. Verify zero neon / zero cyberpunk signage per [Docs/art-bible.md](../art-bible.md).

### 4. PCG Clutter Pass
1. Use **PCG** (production-ready in UE 5.7+) to scatter street clutter, window rows, bins, autumn leaves, bollards, and rooftop vents along splines/bounds.
2. Bake or lock deterministic PCG seeds so runtime streaming stays cheap and reproducible.
3. Verify PCG scatter never blocks NavMesh, fire escapes, Smart Objects, or crime-scene disposal routes.

### 5. Lighting, Reflection Captures & Weather Layers
1. Set up static/stationary lights for **CPU Lightmass** baking across required light scenarios (`Day`, `Dusk`, `Night`, `Rain`).
2. Place **Box/Sphere Reflection Captures** per street segment and per interior.
3. Enforce the movable shadowed light cap (**≤4 shadowed movable lights** visible at once on M5 iPad).
4. Add Niagara rain/steam vents and local height-fog tuning; confirm location **LUT** post-process volume covers the block cleanly.

### 6. HLOD, Precomputed Visibility & Interior Sublevels
1. Build **HLOD** merged/approximated proxies for the block's towers and outer skyline backdrop (readable from every rooftop without being walkable).
2. Place **Precomputed Visibility Volumes** across walkable streets, rooftops, and alleyways (verify level architecture choice against [OPEN-002](../decision-log.md#open-decisions-to-settle): single persistent level vs. World Partition).
3. Split enterable interiors into **streamed interior sublevels** triggered at doors, lobbies, elevators, and service stairs so transitions hide streaming seamlessly.

### 7. Block Perf & Playability Check
Run [perf-capture-and-budget-check.md](perf-capture-and-budget-check.md) along the block's street + rooftop + interior flythrough:
- [ ] Draw calls **≤700** per view on M5 iPad.
- [ ] Triangles **≤500,000** per view on M5 iPad.
- [ ] Frame rate holds **60 fps** under Day, Night, and Rain scenarios.
- [ ] Zero NavMesh breaks, un-climbed ledges, or stuck Smart Objects.
- [ ] Block sublevel unlocked and submitted cleanly in Diversion/Perforce.
