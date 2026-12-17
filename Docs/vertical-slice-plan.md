# Hyde — Vertical Slice & Execution Plan

Concrete engineering milestones turning the [GDD](GDD.md) and [Technical Spec](tech-spec.md) into a playable, verified build on **iPad Pro (M5)** while keeping the **Unreal Engine 5.9** transition seamless.

---

## Milestone 1: Deterministic Foundation (`HydeSimCore` + Tests) — *Current Sprint*
- [x] Repo scaffold, GDD conversion, decision/licence/art docs, 9 playbooks.
- [ ] Pure C++20 `HydeSimCore` library (`Source/HydeSimCore/`):
  - Deterministic clock + `xoshiro256**` RNG + event bus.
  - Full 6-district Redhook map (buildings, interiors, rooftops, subway, piers, CCTV cameras, power grid, weather/rain/fog, river tide).
  - 18 named adult residents (all 12 GDD Redhook faces + 6 college/precinct/city characters) with schedules, needs, traits, relationships, secrets, and voice anchors + dynamic pedestrian crowd promotion.
  - Sandbox verbs × object tags engine (direct kills, 8+ staged/direct methods, tampering, poisoning, disguises, lockpicking, power sabotage, cleanup/bleach, body carrying & 5 disposal routes, planting/framing, rumour spreading, open-question dialogue).
  - Unified Forensics & Evidence Physics engine (spatter, luminol wipe arcs, UV, prints, footprints, tool marks, CCTV overwrite, lab queue, receipts, routine breaks).
  - 9-stage Police Investigation AI + Heat 0–5 + Detective Frank Dolan obsessive tailing + *Redhook Ledger* press pressure.
  - Adaptive Killer AI (Detective Mode) + Fairness Guard solver (≥3 independent chains).
  - Detective Corkboard (pins, red contradictions, gold 3-link chains), Interrogation (Composure vs. Pressure), Killer's Code & Double Life, Multiple Endings, Save/Load v2 + v1 migration + "Solve My Murder" seed codes.
- [ ] Unit tests + **100-Life Soak & Fairness Verification** (`Tests/SimCore/`): 100% pass, <2.5 ms/tick, zero crashes/dead ends.
- [ ] Playable CLI harness (`hyde_cli`) for rapid headless simulation debugging.

## Milestone 2: UE5 Integration & iPad Hardware Layer — *Current Sprint*
- [ ] UE5 `Source/HydeSimCore/HydeSimCore.Build.cs` module definition.
- [ ] Objective-C++ `Plugins/HydeControllerExtras/` (`GCDeviceLight`, `GCDualSenseAdaptiveTrigger`, `CHHapticEngine`).
- [ ] `Config/DefaultGameplayTags.ini` (19 verbs + 40 object/state tags) & `Config/DefaultDeviceProfiles.ini` (`iPadPro_M5`, `Android_High`, `Android_Low`).

## Milestone 3: Playable 3D Open-World iPadOS App (`App/HydeApp/`) — *Current Sprint*
- [ ] XcodeGen project (`App/project.yml` → `App/Hyde.xcodeproj`) targeting **iPad Pro (M5)** (iPadOS 17+/27.2), directly linking `Source/HydeSimCore` via Objective-C++ `HydeEngineBridge`.
- [ ] **3D Rain-Slick Redhook Open World (SceneKit / Metal)**:
  - All 6 navigable districts, multi-storey brownstones & Corliss College, rooftop/fire-escape verticality, Ravenhill Park, Waterfront piers & Sal's Diner, Construction tower concrete pour, Ashgrove Precinct, Subway entrance & underground platform.
  - Grounded art direction: wet asphalt `#1B2126`, brownstone `#5A3B2E`, sodium lamps `#D98E2B`, fluorescent diner/station tubes `#C9D3CF`, fog, rain particles, steam vents — zero neon/cyberpunk.
  - Close third-person GTA/Hitman camera with shoulder swap, crouch/sneak, sprint, focus inspect (`LT/L2`), dynamic flashlight (`RB/R1`), CCTV view cones, 3D blood/spatter/luminol decals, and live animated 3D residents + pedestrians!
- [ ] **Controller-First (`GCController` + DualSense Lightbar/Triggers/Haptics) + Complete Touch Dual-Stick + Keyboard/Mouse Controls**.
- [ ] **Full Killer & Detective UI Suite** (Black / Wet Slate / Bone / Arterial Red):
  - Role / Identity / Code / Seed / Accessibility & Gore Settings launcher.
  - Minimal HUD + Tactical Minimap + Contextual Hitman Verb Prompts + Tool/Disguise Wheels.
  - Portrait Dialogue & Interrogation view (open-question topics + Press/Bluff/Present Evidence/Silence).
  - Interactive **Detective Corkboard** & **Killer Journal** (snap cards, red contradictions, gold chains, lab & warrant requests, arrest/accuse).
  - Phone overlay (*Redhook Ledger*, campus gossip feed, viral alerts, transit map).
  - Save / Load / Export "Solve My Murder" seed code + Post-mortem Endings screen.
- [ ] **Deploy, Test & Visually Verify on `iPad Pro 13-inch (M5)` Simulator**:
  - Clean `xcodebuild` for Simulator + `iphoneos` arm64 verification.
  - Automated XCTest + XCUITest passes.
  - Live Simulator screenshots visually inspected across Title, Open-World Killer Mode, Crime/Forensics/Luminol, Dialogue/Interrogation, Corkboard, Phone/Ledger, and Detective Mode; fix every defect found.

## Milestone 4: UE 5.9 Visual Production Upgrade — *Once UE 5.9 Is Installed*
- Install UE 5.9 on Mac, claim/import Fab kits (Megascans, City Sample Buildings, PurePolygons, Modular Subway Tunnels), mount `Source/HydeSimCore/` directly inside `Hyde.uproject`, run Week-1 M5 hardware spike for Mobile Deferred + 15 MetaHumans LOD 3 + Motion Matching, and follow the 9 playbooks in `Docs/playbooks/`.
