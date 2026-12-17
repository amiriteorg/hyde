# Hyde — Decision Log

Every significant design, scope, architecture, or tooling decision for **Hyde** is recorded here before or alongside changes to [Docs/GDD.md](GDD.md). See [playbooks/gdd-change-control.md](playbooks/gdd-change-control.md) for the change workflow.

**Statuses:** `Accepted` · `Open` · `Proposed` · `Superseded`

---

## Accepted Decisions (Baseline from GDD)

| ID | Date | Decision | Status | Summary & Rationale | GDD Reference |
| --- | --- | --- | --- | --- | --- |
| **ADR-001** | 2026-12-15 | **Game title: *Hyde*** | `Accepted` | Chosen over runner-up *Stiletto* and working title *Kill Your Darlings*. Full setting titles: *Hyde: Redhook* and *Hyde: Blackwater Cove*. Dual meaning (Jekyll/Hyde split self + "hide"). | [Game name: Hyde](GDD.md#game-name-hyde) |
| **ADR-002** | 2026-12-15 | **Redhook as main setting (Option B); Blackwater Cove as island chapter** | `Accepted` | Redhook (6–10 dense vertical city blocks + Corliss College) is the Vertical Slice and MVP setting. Blackwater Cove moves to the Full Game as a ferry-trip island chapter with its cast, history, and scenarios intact. | [Main setting: Redhook](GDD.md#main-setting-redhook) |
| **ADR-003** | 2026-12-15 | **Unreal Engine 5 (5.9), Real-Time 3D, Baked Lighting on Mobile** | `Accepted` | UE5 chosen over Unity 6 and Godot 4 for Niagara, MetaSounds, GAS, StateTree, Smart Objects, and Mass Entity. Real-time 3D chosen over top-down 2D for fog immersion and 3D blood-spatter forensics. No Lumen or Nanite on iOS/iPadOS; ship on Mobile Metal with CPU Lightmass baked GI (Mac) and ≤4 shadowed movable hero lights. Desktop renderer on iOS remains experimental only. | [Engine and tech architecture](GDD.md#engine-and-tech-architecture-unreal-engine-5) |
| **ADR-004** | 2026-12-15 | **Lead platform: iPad Pro (M5), controller-first** | `Accepted` | Apple `GCController` framework (Xbox, PlayStation, MFi) plus a small Objective-C++ plugin for DualSense light bar, adaptive triggers, and haptics (degrading to standard rumble). Touch + Apple Pencil fallback; scaled-down Android high/low tiers in Full Game. | [Controls and UI](GDD.md#controls-and-ui) |
| **ADR-005** | 2026-12-15 | **Content policy: M / 18 unflinching gore, zero sexual content, adult-only cast** | `Accepted` | Graphic violence/gore by default (`Off` / `Stylised` / `Full` — rendering only, never alters forensic data). Zero sexual content anywhere. Every named resident and generated student is an adult (college students aged 18–21). | [Content, gore and settings](GDD.md#content-gore-and-settings) |
| **ADR-006** | 2026-12-15 | **VCS split: Git for code/config/docs/tests; binary assets outside Git** | `Accepted` | `Source/`, `Config/`, `Plugins/`, `Tests/`, and `Docs/` live in Git. `Content/` (`.uasset`, `.umap`) and `ArtSource/` are excluded from Git (no Git LFS) and managed via Diversion or Perforce with exclusive file locks and per-block sublevels. | [Workflow and governance](GDD.md#workflow-and-governance) |
| **ADR-007** | 2026-12-15 | **Plain C++ deterministic simulation core** | `Accepted` | Needs, schedules, memory, perception, rumour, heat, evidence, police AI, adaptive killer AI, and fairness checks live in a plain C++ module using integer simulation time, seeded RNG, and zero physics-driven evidence logic. Enables fast non-editor unit/soak tests, deterministic replays, and "solve my murder" QR seeds. | [Engine and tech architecture](GDD.md#engine-and-tech-architecture-unreal-engine-5) · [Risks](GDD.md#risks) |
| **ADR-008** | 2026-12-15 | **Grounded semi-realistic look — explicitly no neon / no cyberpunk** | `Accepted` | GTA V / Hitman visual family: wet asphalt, brick/brownstone, sodium lamps, fluorescent station tubes, fog, height fog, and location LUTs. Zero holograms, glowing cyberpunk signage, or chrome sci-fi motifs. | [Art direction](GDD.md#art-direction) |
| **ADR-009** | 2026-12-15 | **No Hunyuan3D; mandatory asset & AI licence tracking** | `Accepted` | Every downloaded, purchased, or AI-generated asset (including Tripo tier/plan) is logged in [licence-log.md](licence-log.md). Hunyuan3D is explicitly disallowed due to EU licence exclusions; avoid Freesound NC licences. | [Risk controls](GDD.md#risk-controls) |
| **ADR-010** | 2026-12-15 | **Two-shell, one-brain vertical slice (shared C++20 `HydeSimCore` + Native iPadOS Metal/SceneKit App + UE5 Bridge)** | `Accepted` | Since UE 5.9 is not installed locally yet, build the complete deterministic C++20 `HydeSimCore` immediately with CMake/Clang tests and a real playable 3D iPadOS app (`App/HydeApp/`, SceneKit/Metal + SwiftUI + `GCController`) directly powered by `HydeSimCore`, while keeping `Source/HydeSimCore/HydeSimCore.Build.cs`, `Plugins/HydeControllerExtras/`, and `Config/` UE5-ready with zero rewrite. | [Technical Spec](tech-spec.md#2-two-shell-one-brain-architecture) |
| **ADR-011** | 2026-12-17 | **Graded 4-Field Arrest Warrant Form & Strike-Again Clock (Shadows of Doubt adoption)** | `Accepted` | Arrest warrants are evaluated as a structured 100-point forensic exam (`Suspect / Weapon / Scene Zone / Real Collected Exhibit` -> Grade `S/A/B/C/F`) with strict exhibit-traceability rejection and Precinct Morale penalties on wrongful arrests. Stalling past `SecondsUntilNextStrike()` causes the adaptive killer to strike again, printing a breaking Ledger edition and generating new clues. | [GDD](GDD.md) |
| **ADR-012** | 2026-12-17 | **Cross-Case Evidence Persistence via Redhook Ledger (`Case N -> N+3`, Hitman: Blood Money adoption)** | `Accepted` | Uncleaned blood, dropped weapons, un-wiped CCTV/Bodega VHS clips, and viral videos carry over up to 3 cases via `ExtractCarryOverTraces()` / `ImportPriorCaseTraces()` and `SaveV2` (`CASEHIST`), publishing cold-case Ledger stories and raising baseline Dolan suspicion. | [GDD](GDD.md) |
| **ADR-013** | 2026-12-17 | **Jekyll Double-Life Facade Pressure Loop (`FacadeState`, Dexter / Papers, Please pillar)** | `Accepted` | Late-night Hyde surges, sleep debt, and missed Corliss College daily obligations erode `alibiQuality` and `facultyStanding` and escalate `welfareCheckRisk` until Ashgrove Precinct / Corliss Dean open a welfare check unless Jekyll repairs cover via sleep and attendance. | [GDD](GDD.md) |
| **ADR-014** | 2026-12-17 | **Wall-Occluded Fallible Witness Memory + Golden-Input Replay & Asset Provenance CI** | `Accepted` | `HasLineOfSight2D()` gates visual witness IDs against solid building colliders (preventing through-wall sightings while permitting muffled audio-only memories), records fallible `sawFace` vs `sawCoatOnly` beliefs, and enforces bit-exact golden replay + licence-log provenance in `.github/workflows/ci.yml`. | [Licence Log](licence-log.md) |
| **ADR-015** | 2026-12-17 | **Adaptive 4-State Noir Audio & Surface-Layered Rain Director (`Calm/Stalk/Pursuit/Dread`)** | `Accepted` | `AHydeWorldDirector` drives a 4-state adaptive noir mood and 3-surface rain acoustic state (`OpenStreet / AwningMetal / InteriorMuffled`) plus priority foley hooks (`TakedownImpact`, `GarrotePull`, `UVScannerHum`, `VHSDeckClunk`, `RainThunder`) with zero unlicensed music. | [Licence Log](licence-log.md) |

---

## Open Decisions to Settle

Items explicitly flagged in [Docs/GDD.md](GDD.md) as Week-1 spikes, `Suggested` proposals, or unresolved trade-offs awaiting William's sign-off.

| ID | Target Milestone | Topic | Options / Tension | Owner | Status |
| --- | --- | --- | --- | --- | --- |
| **OPEN-001** | **Week-1 Spike** | **Mobile Forward vs. Mobile Deferred renderer on M5 iPad** | **Research updated (2026-12-15):** Mobile Forward does *not* support UE5 DBuffer/Deferred Decal Actors on iOS/Metal, while Hyde relies on up to 2,000 dynamic blood/spatter/luminol decals and 4 shadowed movable hero lights. **Working recommendation:** **Mobile Deferred on Metal** for iPad Pro M5 (tile-memory GPU handles G-Buffer well), validated empirically on M5 hardware in Week 1. See [tech-spec.md](tech-spec.md#11-rendering-on-ipad-pro-m5-mobile-deferred-vs-mobile-forward-open-001). | iPad Perf / Systems Architect | `Proposed` |
| **OPEN-002** | **Week-1 Spike** | **World Partition vs. Single Persistent Level + Streamed Sublevels** | **Research updated (2026-12-15):** World Partition conflicts with Precomputed Visibility Volumes (which require a unified Lightmass build) and adds OFPA overhead with zero benefit for a 6–10 block slice. **Working recommendation:** **Single Persistent Level + Precomputed Visibility + HLOD skyline + Streamed Interior Sublevels**, using per-block Level Instances/Sublevels for file locking; defer World Partition to post-MVP expansion. See [tech-spec.md](tech-spec.md#12-map-architecture-single-persistent-level-vs-world-partition-open-002). | Environment / iPad Perf | `Proposed` |
| **OPEN-003** | **Week-1 Spike** | **MetaHuman LOD 3 & Motion Matching on M5 iPad** | Validate 15 MetaHumans at Epic's iOS spec (LOD 3, hair cards, ≤2048 textures) and Game Animation Sample Motion Matching CPU cost on M5 hardware before locking character pipeline. | Asset Pipeline / iPad Perf | `Open` |
| **OPEN-004** | **Pre-content** | **Binary VCS choice: Diversion vs. Perforce P4** | Diversion (cloud, free for 5 users / 100 GB, zero server maintenance, Fab plugin) vs. self-hosted Perforce P4 (free up to 5 users / 20 workspaces, native UE locking). Choose before authoring UE5 `Content/`. | William | `Open` |
| **OPEN-005** | **Pre-Vertical Slice** | **iPad install method: Ad hoc UDID vs. Internal TestFlight** | Ad hoc (register sister's iPad UDID once; no 90-day expiry — research first choice) vs. Internal TestFlight (App Store Connect user, no Beta App Review, 90-day expiry). Can use Ad hoc for persistent install and TestFlight for easy remote updates. | William | `Open` |
| **OPEN-006** | **Pre-Vertical Slice** | **Vertical Slice schedule reconciliation (12–14 weeks vs. ~22 weeks)** | Scope plan estimates 12–14 weeks for Vertical Slice; Workflow cadence sums research sub-phases to ~22 weeks (1+3+4+4+4+3+3). Decide whether to adopt a cut list or adjust the Vertical Slice horizon. | William / Producer | `Open` |
| **OPEN-007** | **Pre-Vertical Slice** | **Approve or revise `Suggested` Redhook layout, cast, and budgets** | Confirm the proposed 6 areas (towers, Ashgrove Heights, Ravenhill Park, Corliss College, waterfront/Cutter's Row, 1 subway line), 12 starter faces / 40 named residents, and M5 crowd/vehicle targets. | William | `Open` |
| **OPEN-008** | **Pre-Production** | **Approve or trim `Suggested` 10-agent team & 6 extra environments** | Decide which agent roles to activate now and whether any of the 6 extra settings (*St Wenna's Sanatorium*, *Hollin Water*, *Marlowe Winter Quarters*, *Lachance Parish*, *Cinder Flats*, *RMS Corvina*) stay parked as post-Full ideas. | William | `Open` |
| **OPEN-009** | **MVP** | **Replace `[SISTER]` placeholder & gate personal build flag** | Confirm sister's name (noted in original `.docx` review comment) and personal easter eggs; store behind a data-asset flag shipped only in her build. | William | `Open` |

---

## Decision Record Template

When logging a new decision, append a row to the table above and add an entry below for non-trivial rationale:

```markdown
### ADR-XXX — <Short Title>
- **Date:** YYYY-MM-DD
- **Status:** Proposed | Accepted | Superseded by ADR-YYY
- **Decided by:** William
- **Context:** What problem, trade-off, or GDD tension prompted this decision?
- **Decision:** What was chosen?
- **Consequences:** Impact on GDD, code, content, budgets, or schedule.
- **GDD updated:** Yes (link to section) / Not required
```
