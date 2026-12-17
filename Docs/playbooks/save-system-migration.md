# Playbook: Save-System Migration

- **Owner:** Systems Architect + QA & Verification Agent
- **Trigger:** Any change to serialized structs in `HydeSimCore` or UE world state (resident schedules, memories, rumours, relationships, evidence/decals, bodies, police pipeline, killer AI state, corkboard pins, or action-log events).
- **References:** [Docs/GDD.md](../GDD.md#engine-and-tech-architecture-unreal-engine-5) · [Docs/GDD.md](../GDD.md#progression-saves-and-seeds)

---

## Save Architecture Recap

A Hyde life save consists of:
1. **Header:** `format_version` (monotonically increasing integer), `seed` (uint64), `sim_tick` (integer), `setting_id`, `role`, `identity`, `code_rules`, `checksum`.
2. **Hourly Snapshot:** Complete deterministic state of residents, needs, memories, rumours, relationships, crime scenes, persistent blood/evidence decals, bodies, doors/locks, CCTV overwrite timers, heat, police pipeline, adaptive killer state, and corkboard links.
3. **Action Log:** Ordered deterministic stream of player and major world inputs since the snapshot (also powers replays and "solve my murder" QR seed verification).

---

## Step-by-Step Procedure

### 1. Plan & Version Bump (Before Code)
1. Never mutate an existing `format_version` layout in place once a build has shipped or test fixtures exist.
2. Increment `kCurrentSaveFormatVersion` by `+1` (e.g., `v3 → v4`).
3. Document the schema diff (added/removed/renamed fields and safe default values for old saves) in a short ADR or PR description.

### 2. Implement Forward Migration Step
1. Write a pure, deterministic migration function `MigrateSave_vN_to_vNPlus1(SaveBlob&)` inside `Source/HydeSimCore/Save/Migrations/`.
2. Migrations must chain cleanly (`v1 → v2 → v3 → ... → kCurrentSaveFormatVersion`) so William's sister never loses an active life between TestFlight / ad hoc builds.
3. Enforce strict invariants during migration:
   - Never drop active crime-scene evidence, bodies, or unresolved case chains.
   - Recompute derived caches cleanly rather than trusting stale cached values.
   - Reject corrupted or future-version saves gracefully with a clear error (never silent UB or crash).

### 3. Capture & Maintain Golden Fixtures
1. Keep small, real serialized save fixtures for each prior version under `Tests/SimCore/Fixtures/Saves/vN/` (JSON or compact binary, tracked in Git).
2. Before modifying the schema, ensure a representative golden fixture of `vN` exists covering:
   - Active killer life (with blood decals, hidden body, witness memories, active Heat, and corkboard/journal notes).
   - Active detective life (with adaptive killer state, lab queue, and linked corkboard threads).
   - Town-memory carry-over metadata (graves, closed shops, fired staff).

### 4. Run Round-Trip & Determinism Tests (TDD Exit Gate)
Add/update tests in `Tests/SimCore/`:
- [ ] **Migration test:** Load every golden `v1..v(N-1)` fixture → migrate to `vN` → validate all invariants and zero data loss.
- [ ] **Round-trip test:** Serialize fresh `vN` state → deserialize → re-serialize → assert **byte-for-byte equality** (`memcmp == 0`).
- [ ] **Replay determinism test:** Load snapshot + replay action log → assert resulting state hash matches an uninterrupted continuous run from the same seed.
- [ ] **Fuzz / corrupt-header test:** Truncated or wrong-magic save file fails cleanly without crashing.
- [ ] Update [Docs/decision-log.md](../decision-log.md) if the migration impacts QR seed compatibility.
