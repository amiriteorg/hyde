# Hyde — Technical Architecture & Research Spec

Research-backed technical specification unifying **Hyde's** deterministic C++20 simulation core (`Source/HydeSimCore/`), the **playable native iPadOS 3D vertical-slice app** (`App/HydeApp/`), and the **Unreal Engine 5.9** production target (`Source/HydeGame/`, `Plugins/HydeControllerExtras/`, `Config/`).

---

## 1. Key Technical Research Findings (December 2026)

### 1.1 Rendering on iPad Pro M5: Mobile Deferred vs. Mobile Forward (`OPEN-001`)
- **Finding:** Epic recommends **Mobile Forward** for purely baked-lighting mobile games because it avoids G-Buffer bandwidth and supports hardware MSAA. **However, UE5 Mobile Forward does NOT support DBuffer/Deferred Decal Actors on iOS/Metal** — forcing clunky mesh-sticker workarounds or unlit translucent decals.
- **Implication for Hyde:** Hyde's art direction and core forensic mechanics rely on **up to 2,000 persistent dynamic blood/spatter/luminol decals**, puddles, grime decals, and up to **4 shadowed movable hero lights** (torches, headlights, diner/station lights).
- **Recommended Decision:** Ship **Mobile Deferred on Metal** for **iPad Pro (M5)** (Apple Silicon's tile-memory architecture absorbs deferred G-Buffer cost well while unlocking native deferred decals + dynamic lights), with baked CPU Lightmass GI + reflection captures. Keep a lightweight translucent/mesh-decal fallback only for **Android Low** if needed. Validate empirically on M5 hardware in Week 1.

### 1.2 Map Architecture: Single Persistent Level vs. World Partition (`OPEN-002`)
- **Finding:** **World Partition** is designed for multi-kilometer open worlds via OFPA cell streaming and **conflicts with classic Precomputed Visibility Volumes**, which require a unified Lightmass build across the bounded level. On mobile hardware where dynamic HZB occlusion queries are costly, **Precomputed Visibility** gives major rendering-thread wins.
- **Recommended Decision:** For Redhook Phase 1 (2-block Vertical Slice and 6–10 block MVP), use **one Persistent Level + Precomputed Visibility Volumes + HLOD outer skyline proxies + Streamed Interior Sublevels**, with each Redhook block authored as a dedicated **Sublevel / Level Instance** (preserving per-block exclusive locks in Diversion/Perforce). Defer World Partition until post-MVP expansion (e.g., full Spire District) if memory requires it.

### 1.3 UE5 AI Stack Readiness (Mass Entity, StateTree, Smart Objects)
- **StateTree:** Production-ready for named residents, police investigation director, and adaptive killer orchestration.
- **Smart Objects:** Production-ready for named residents (desks, stools, beds, lockers, benches); throttle spatial queries for large crowds.
- **Mass Entity / Mass AI:** Core Entity simulation is solid, while `MassStateTree` + `MassSmartObjects` integrations still require custom C++ glue and strict LOD throttling. **Hyde's design mitigates this cleanly:** background pedestrians run lightweight waypoint/lane loops in `HydeSimCore` / Mass LOD and **promote to full named-grade agents only when they witness an event or interact with the player**.

### 1.4 Native DualSense Support on iPadOS (`GameController.framework`)
- Apple's `GameController.framework` (iPadOS 14.5+) exposes:
  - **`GCController.light`** (`GCDeviceLight` + `GCColor` normalized RGB 0..1) → directly drives Hyde's Heat lightbar (**Calm Blue** `#1A66CC`, **Watched Amber** `#E89B1E`, **Witness Report / Manhunt Red** `#CC1A1A`).
  - **`GCDualSenseGamepad`** + **`GCDualSenseAdaptiveTrigger`** (`setModeFeedbackWithStartPosition:resistForce:`, `setModeSlopeFeedback...`, `setModeVibration...`) → directly drives deliberate hold-to-strike trigger tension and lockpicking/tampering resistance.
  - **`CHHapticEngine`** (`CoreHaptics.framework`) → heartbeat pulse when watched, physical combat impact, subtle rain texture; gracefully degrades to standard rumble on Xbox/MFi pads.

---

## 2. Two-Shell, One-Brain Architecture

Because the GDD requires simulation logic to run cleanly outside the UE5 editor for fast iteration, determinism, and automated soak testing — and because Apple Silicon Macs ship full Xcode/iPadOS Metal SDKs out of the box — Hyde uses a **shared plain-C++20 simulation core** consumed by two presentation shells:

```text
                       ┌─────────────────────────────────────────────┐
                       │         Source/HydeSimCore (C++20)          │
                       │  • Fixed integer SimClock & seeded RNG      │
                       │  • 6-District Redhook Spatial & Interior Map│
                       │  • 18+ Named Residents + Crowd Promotion    │
                       │  • 19 Verbs × Object Tags Sandbox Engine    │
                       │  • Perception, Episodic Memory, Rumour Graph│
                       │  • Forensics Physics (Blood/Luminol/CCTV)   │
                       │  • 9-Stage Police Pipeline + Heat 0–5       │
                       │  • Adaptive Killer AI + Fairness Solver     │
                       │  • Versioned Snapshot + Action Log + Seeds  │
                       └──────────────────┬──────────────────────────┘
                                          │
              ┌───────────────────────────┴───────────────────────────┐
              ▼                                                       ▼
┌────────────────────────────────────┐      ┌────────────────────────────────────┐
│  Native iPadOS 3D App (App/HydeApp)│      │  Unreal Engine 5.9 Target          │
│  • Playable RIGHT NOW on M5 iPad   │      │  • Source/HydeSimCore.Build.cs     │
│  • SceneKit / Metal 3D Redhook     │      │  • Source/HydeGame (Subsystem/GAS) │
│  • Objective-C++ HydeEngineBridge  │      │  • Plugins/HydeControllerExtras    │
│  • GCController + DualSense + Touch│      │  • Config/Tags & DeviceProfiles    │
│  • SwiftUI Corkboard/Journal/Phone │      │  • Baked GI, MetaHuman, Niagara    │
└────────────────────────────────────┘      └────────────────────────────────────┘
```

### Hard Determinism Rules in `HydeSimCore`
1. **Integer time only:** `SimTick` = integer simulation seconds (1 in-game day = 86,400 sim seconds; default pacing ≈ 30 min real time per in-game day, configurable `1×` / `2×` / `0.5×` slower day).
2. **Seeded PRNG only:** SplitMix64 seeding an explicit `xoshiro256**` stream stored inside `WorldState`. Never call `rand()`, `std::random_device`, or wall-clock time during simulation.
3. **Zero physics-driven evidence:** Blood spatter angles, footprints, tool marks, and wound profiles are computed deterministically from action vectors and actor states inside `HydeSimCore`, then rendered as 3D decals by the presentation shell.
4. **Gore-mode rendering invariance:** `GoreMode` (`Full` / `Stylised` / `Off`) is a pure presentation flag; `HydeSimCore` never branches simulation or forensic logic on `GoreMode`.
5. **Fairness invariant:** Every AI killer murder runs through the exact same action/evidence pipeline as a player kill, and `VerifyCaseFairness()` asserts at least **3 independent discoverable evidence chains** covering **Means**, **Motive**, and **Opportunity** with zero single-point-of-failure missables.

---

## 3. Core Data Model (`HydeSimCore`)

### 3.1 Spatial Layout (Redhook — All 6 Playable Districts)
Coordinate system: right-handed metres `(x, y, z)` where `y` is vertical height (`0.0` = street grade, `4.5–12.0` = rooftops/upper floors, `-5.0` = subway tunnels).

| District / Block | Coordinates (m) | Key Interiors & Verticality | Sandbox & Disposal Hooks |
| --- | --- | --- | --- |
| **Corliss College** | `(-55..0, 0..10, -55..-5)` | Main Hall, Lecture Room, Library, Student Paper Office, Dorm Floor, Rooftop | Attendance tracking, lockers, gossip feed, tampered rooftop railing, fire escape to park |
| **Ashgrove Heights** | `(-55..0, 0..9, 5..55)` | Player Walk-Up Flat, Neighbour Flats, Basement Boiler, Corner Shop | Stoop witness (Elias Grant), bleach/rope receipts, fire escapes, roof hatches |
| **Ravenhill Park** | `(5..55, 0..4, -55..-5)` | Park Paths, Stone Arch Tunnel, Pond, Wooded Corner | Dark night paths, joggers/dog walkers, hidden drops |
| **Downtown Towers** | `(5..55, 0..14, 5..55)` | Ashcombe Lobby & Roof, Construction Tower + Concrete Pour, Ashgrove Precinct | Elevator/service stairs, concrete pour disposal, Precinct evidence room & interrogation |
| **Waterfront & Cutter's Row** | `(-55..55, 0..6, 62..100)` | Sal's All-Night Diner, Night Owl Bar, Cold Store, Piers 1 & 2, Ferry Slip | River disposal (tide returns on schedule), cold store lock-in, diner alibis, Blackwater ferry |
| **Subway Underground** | `(-50..50, -5, -40..75)` | Ravenhill Park Station, Closed Ghost Station, Cutter's Row Station, Service Tunnels | Transit escape (logged transit card vs. cash), Ghost Station hiding, third-rail hazard |

### 3.2 Evidence & Trace Engine
Every trace (`EvidenceRecord`) carries:
- `id`, `kind` (`BloodSpatter`, `BloodPool`, `Footprint`, `Fingerprint`, `Fibre`, `ToolMark`, `Wound`, `Residue`, `DroppedItem`, `CctvClip`, `PhoneVideo`, `Receipt`, `RoutineBreak`, `Body`, `Document`)
- `worldPos`, `normal`, `impactDir`, `locationId`, `isIndoor`
- `linkedActorId` (true source), `plantedOnActorId` (if framed), `weaponTag`, `spatterPattern`
- `createdTick`, `nakedEyeVisibility` (`0..1`), `luminolVisibility` (`0..1`), `uvVisible`, `cleanedWithBleach`, `collectedByPlayer`, `collectedByPolice`, `labSubmittedTick`, `labReadyTick`, `labAnalyzed`, `labContaminated`, `overwriteTick` (for CCTV)
- `chainRole` (`Means`, `Motive`, `Opportunity`, `Corroborating`)

### 3.3 Police Pipeline & Heat Ladder (Redhook)
- **Heat 0 · Background:** Normal patrols; city ignores minor quirks.
- **Heat 1 · Incident:** Body or missing student → patrol secures scene, ME Dr. Isaac Brandt rules, Detectives Lena Marsh & Frank Dolan open case.
- **Heat 2 · Investigation:** Ruled homicide or credible witness → CCTV canvass, college interviews, *Redhook Ledger* front page.
- **Heat 3 · Task Force:** Second killing or viral video → Precinct task force room, extra park/station patrols, lab priority, Frank Dolan personal hunch tracking intensifies.
- **Heat 4 · Lockdown:** Pattern or killing on camera → Description broadcast on screens, stations watched, bag checks, Corliss dorm lockdown at night.
- **Heat 5 · Manhunt:** Identified or officer killed → Tactical response, piers & ferry locked down, helicopter searchlight over Ravenhill Park.

### 3.4 Save Format & Migration (`kCurrentSaveFormatVersion = 2`)
- Self-describing deterministic text/JSON envelope (`HYDE_SAVE_V2`) with checksum, header (`version`, `seed`, `simTick`, `role`, `identity`, `codeMask`), full world snapshot, and deterministic action log.
- Includes explicit `MigrateV1ToV2` pipeline tested against golden `v1` fixtures so player lives survive builds safely.
- Exportable compact **"Solve My Murder" Seed Code** (`HYDE-<HEX_SEED>-<ROLE>-<SCENARIO>-<CHECKSUM>`) enabling two players to play/solve each other's seeded crime setups.
