<img src="assets/icon.svg" width="64" height="64" alt="Hyde: Redhook">

# Hyde: Redhook

**Hyde: Redhook** is an open-world noir **Killer (Jekyll/Hyde) vs. Detective** sandbox built in **Unreal Engine 5.9** (Metal SM6 on Apple Silicon macOS & controller-first **iPad Pro M5**), backed by a bit-exact deterministic **C++20 simulation core (`HydeSimCore`)**.

Every action — cutting a 480V substation breaker, wiping a corner bodega's 21:44 VHS reel, staging a forged custody drop, disposing of a body off Pier 14 into East River tidal currents, or running a 395nm UV & ballistic reconstruction — feeds one shared forensic causality engine and permanently reshapes Redhook.

---

## Key Features

### Open-World Redhook Borough (UE 5.9 · Metal SM6)
- **6 Drivable Avenues & Living Traffic:** Corliss Avenue, Ashgrove Boulevard, Waterfront Drive, Vanguard Street, Mercer Street, and Hicks Street with multi-block cruising cabs, noir sedans, and Ashgrove PD pursuit cruisers with handbrake drifting & pursuit sirens.
- **5 Enterable Interiors:** Ashgrove Precinct 76th HQ (Lobby, Evidence Vault, Interrogation Suite), Corliss College Alchemy Lab, Sal's Diner, Redhook Underground Subway Station (with animated express trains), and South Redhook 24HR Bodega (with CRT surveillance monitor & VHS deck).
- **Vertical Rooftop Parkour & Recon:** Walkable `+14.2m` rooftop sky-bridges spanning Ashgrove Boulevard and Precinct Row, fire-escape ascent/descent portals, Belfry & Rooftop `3.5×` stealth recon tagging, and NYC water-tower skylines overlooking Pier 14 and Lower Manhattan.
- **GPU HISM Instancing & Dynamic Weather:** Over 2,100 modular brownstone/skyline/urban instances collapsed into 61 GPU-instanced `UHierarchicalInstancedStaticMeshComponent` batches (`AHydeISMBatchActor`), paired with live Storm Rain, Coastal Fog, and Pre-Dawn Mist weather cycling.

### Asymmetric Kira-vs-L Gameplay Sandbox
- **Killer (Jekyll / Hyde Triad):** Switch dynamically between **Intelligence** (stealth, eavesdropping, sabotage, evidence forgery), **Power** (body carry, hostage shield, forced entry), and **Rage** (arterial takedowns). Six elimination methods (Subdue, Garrote Wire, Heavy Blunt, Combat Blade, Poison Vial, Suppressed `.380`), alchemy serums (`CHEM-01..06`), trunk stashing, dumpster concealment, and Pier 14 harbor disposal.
- **Detective L Forensics & Deduction:** 395nm UV footprint & luminol scanner, 35mm forensic SLR camera, ballistic trajectory laser & autopsy telemetry card, 3D Mind's Eye causality DAG replay, tidal harbor sonar sweep, dual-axis **Compliance vs. Panic** interrogation with false-confession detection, **4-Field Graded Arrest Warrant Form (`S/A/B/C/F`)** + live **Strike-Again Clock**, Forensic Evidence Wall (`[B]`), **Cross-Case Persistent Redhook Ledger** (`[N]`, carrying unresolved evidence from Case `N` into `N+1..N+3`), and **Jekyll Double-Life Facade** pressure (`Alibi Quality`, `Faculty Standing`, `Sleep Debt`, `Welfare Checks`).
- **Wall-Occluded Witness Memory & Adaptive Noir Audio:** Building-collider line-of-sight prevents through-wall visual IDs while recording fallible coat-only vs. clear-face beliefs, paired with a 4-state adaptive noir audio & 3-surface rain director (`Calm / Stalk / Pursuit / Dread` · `OpenStreet / AwningMetal / InteriorMuffled`).
- **Interactive Live Borough Map (`[G]` / Controller `View`):** Full-borough tactical map tracking live PD cruisers, cabs, player location, active districts, enterable interiors, rooftop vantage bridges, and 8-zone instant fast-travel.
- **Controller-First Parity:** Native DualSense / Xbox / iPadOS `GCController` support via `Plugins/HydeControllerExtras/` (adaptive triggers, lightbar state feedback, CoreHaptics).

---

## Repository Layout

Git tracks **source code, UE5/Blender procedural build scripts, configs, tests, plugins, and documentation only**. Heavy binary UE5 `.uasset`/`.umap` files and raw 3D art sources stay excluded via `.gitignore` and can be regenerated cleanly from `Scripts/`.

```text
hyde/
├── Source/
│   ├── HydeSimCore/     # Engine-agnostic deterministic C++20 simulation core (RNG, forensics, AI, SaveV2)
│   └── Hyde/            # UE 5.9 runtime C++ module (Character, Vehicles, MetaHuman NPCs, Wildlife, HUD, HISM)
├── Plugins/
│   └── HydeControllerExtras/  # Objective-C++ DualSense / GCController haptics, lightbar & triggers
├── Scripts/             # Blender procedural hero sculpting + UE 5.9 Python map builder & asset pipeline
├── Config/              # UE 5.9 Metal SM6, Input, Gameplay Tags & Mac/iPadPro_M5 device profiles
├── Tests/               # Standalone C++20 unit, determinism, migration & soak test suite + CLI
├── App/                 # Native 3D iPadOS companion app (SceneKit/Metal, SwiftUI, Obj-C++ bridge)
├── Docs/                # Master GDD, Art Bible, Tech Spec, Vertical Slice Plan, Decision/Licence Logs & Playbooks
├── Hyde.uproject        # Unreal Engine 5.9 project descriptor
└── CMakeLists.txt       # Standalone CMake build for HydeSimCore + CTest suite
```

---

## Quick Start

### 1. Build & Test Deterministic C++20 `HydeSimCore`
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/Tests/SimCore/hyde_cli --detective
```

### 2. Build Unreal Engine 5.9 Editor & Runtime (macOS Apple Silicon)
Requires **Unreal Engine 5.9** installed at `/Users/Shared/Epic Games/UE_5.9` and Xcode Command Line Tools.
```bash
"/Users/Shared/Epic Games/UE_5.9/Engine/Build/BatchFiles/Mac/Build.sh" \
  HydeEditor Mac Development "$PWD/Hyde.uproject" -waitmutex
```
Procedural world geometry and hero assets can be rebuilt headlessly via Blender + UE5 Python commandlets in `Scripts/` (master level builder: [`Scripts/ue5_build_redhook_aaa.py`](Scripts/ue5_build_redhook_aaa.py)).

### 3. Native iPadOS Companion App (`App/HydeApp/`)
```bash
cd App
xcodegen generate
open Hyde.xcodeproj
```

---

## Core Controls (Keyboard & Controller)

| Action | Keyboard | Controller |
| --- | --- | --- |
| Move / Sprint / Crouch | `W A S D` / `Shift` / `C` | Left Stick / `L3` / `B` |
| Interact / Enter Building / Vehicle / Climb | `E` | `X` / `Square` |
| Takedown / Tool Scan / Fire | `F` / `LMB` | `RT` / `R2` |
| Switch Role (Killer ↔ Detective) | `Tab` | `D-Pad Left` |
| Cycle Triad Persona / Forensic Tool | `Q` / `1–4` | `LB` / `D-Pad` |
| Active Listening / Mind's Eye | `X` / `V` | `L1` / `R3` |
| Interactive Borough Map & Fast-Travel | `G` (`R` Cycle, `Enter` Travel) | `View` / `Share` (`LB` Cycle, `A` Travel) |
| Graded Warrant Exam & Witness Belief Inspector | `P` (`1–4` Cycle Fields, `Enter` File) | `D-Pad` Cycle Fields, `A` File |
| Forensic Evidence Wall / Redhook Ledger / Case Console | `B` / `N` / `M` | `Y` / `Menu` |
| Cycle Dynamic Weather | `F8` | — |

---

## Documentation

- **Master Game Design Document:** [Docs/GDD.md](Docs/GDD.md)
- **Technical Specification:** [Docs/tech-spec.md](Docs/tech-spec.md)
- **Art Bible:** [Docs/art-bible.md](Docs/art-bible.md)
- **Vertical Slice Plan:** [Docs/vertical-slice-plan.md](Docs/vertical-slice-plan.md)
- **Decision Log:** [Docs/decision-log.md](Docs/decision-log.md)
- **Asset & AI Licence Log:** [Docs/licence-log.md](Docs/licence-log.md)
- **Playbooks & Workflows:** [Docs/playbooks/README.md](Docs/playbooks/README.md)
