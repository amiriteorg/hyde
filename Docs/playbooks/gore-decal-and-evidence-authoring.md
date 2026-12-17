# Playbook: Gore Decal & Evidence Authoring

- **Owner:** Gameplay Engineer + Asset Pipeline & Tech Artist
- **Trigger:** Adding a new weapon type, wound pattern, blood/spatter decal, cleanup interaction, or forensic trace type.
- **References:** [Docs/GDD.md](../GDD.md#forensics-and-evidence-physics) · [Docs/art-bible.md](../art-bible.md#4-violence--gore-presentation-tiers)

---

## Core Design Invariant

> **Spatter is both horror and forensic data — it is simulated, never purely decorative.**
> Changing the **Gore** setting (`Off` / `Stylised` / `Full`) MUST change **rendering only**. The underlying forensic record, luminol reveal, UV/swab analysis, corkboard links, and police AI scoring MUST remain 100% identical across all gore settings.

---

## Step-by-Step Procedure

### 1. Define the Forensic Data Record (`HydeSimCore`)
Every blood/wound/residue event registers an immutable-origin evidence record in `HydeSimCore` (deterministically, never derived from non-deterministic Chaos physics):
- `evidence_id`, `source_actor_id` (DNA/blood type), `weapon_tag` (`Sharp`, `Blunt`, `Ligature`, `Poison`, `Electrical`, `Fall`)
- `pattern_type` (`drop`, `cast_off_arc`, `arterial_spurt`, `transfer_smear`, `pool`, `void_shadow`, `footprint_blood`)
- `world_pos`, `surface_normal`, `impact_vector` (encodes attacker height, handedness, angle, and blow count for string reconstruction)
- `created_tick` (integer sim time), `exposure` (`indoor` / `outdoor`)
- `visibility_state`:
  - `naked_eye_opacity` (drops to `0` when mopped/bleached or washed by rain)
  - `luminol_opacity` (persists for weeks indoors even after bleach, recording **wipe arcs**!)
  - `uv_visible` (bool)

### 2. Author Decay & Cleanup Rules
Verify every trace obeys the GDD physics table:
- **Outdoor rain:** Washes visible blood stains within hours; washes footprints in **1–3 in-game hours**; tidal areas clear on **1 tide cycle**.
- **Indoor surfaces:** Visible blood and footprints persist indefinitely until cleaned.
- **Bleach / mop cleanup:** Clears `naked_eye_opacity`, switches decal metadata to `cleaned_with_bleach`, preserves `luminol_opacity` with wipe-arc pattern, and leaves bleach residue + purchase/receipt trail if bought locally.
- **Clothing & shoes:** Stepping in pooling blood applies a timed shoe-track counter that stamps decaying blood footprints; struggling applies clothing contamination readable by witnesses and lab swabs.

### 3. Author the Decal Material & Niagara Spatter
1. Build decal materials off a shared **Forensic Decal Master Material** supporting three render modes driven by a single material parameter collection (`GorePresentationMode`):
   - `Full`: Realistic arterial `#9E1B1B` pooling, wet specular roughness, directional spatter alpha, realistic wound detail.
   - `Stylised`: Simplified high-contrast stain shapes with reduced anatomical detail.
   - `Off`: Suppressed blood gore visuals; clean subtle forensic marker/highlight when inspected or viewed under UV/luminol/focus mode.
2. Add a **Luminol / UV Reveal Pass** driven by `luminol_opacity` so cleaned bleach wipe arcs glow cleanly when sprayed in Detective Mode.
3. Keep Niagara blood bursts lightweight on Metal (GPU/CPU particle budget verified on M5) and spawn persistent decals from the `HydeSimCore` evidence record so saved games restore scenes identically.

### 4. Enforce the Persistent Decal Budget
- Hard pool caps per device profile (`Config/DefaultDeviceProfiles.ini`):
  - **iPad Pro M5:** `2,000` persistent blood decals
  - **Android High:** `800`
  - **Android Low:** `300`
- Eviction policy when cap is exceeded:
  1. Evict oldest visually-cleaned (`naked_eye_opacity == 0`) decals far from the player first — **keep their `HydeSimCore` forensic records intact** and re-spawn decals lazily if the player enters the room with luminol/UV.
  2. Never discard evidence records needed by an active case or the fairness guard.

### 5. Verification & Tests (Exit Gate)
- [ ] **Gore-mode invariance test:** Run an automated kill → cleanup → detective inspection → police AI pipeline test under `Gore = Full`, `Stylised`, and `Off`; assert identical forensic findings, lab matches, and suspect scores.
- [ ] **Luminol test:** Bleach a blood pool → assert naked-eye detection returns false, luminol reveals wipe arcs, and swabs still produce a lab sample.
- [ ] **Save/load round-trip:** Save crime scene → reload → assert every decal transform, `pattern_type`, and `luminol_opacity` restores identically.
- [ ] **iPad stress test:** Spawn budget cap (2,000 decals across active block) and confirm M5 stays at **60 fps** within draw-call budget.
