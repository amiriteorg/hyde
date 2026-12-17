# Playbook: NPC Witness Behaviour Authoring

- **Owner:** AI & Simulation Engineer + Case & Narrative Generator Designer
- **Trigger:** Adding or updating any named resident (target ~15 in Vertical Slice, ~40 in Redhook MVP, ~37 in Blackwater Cove island chapter).
- **References:** [Docs/GDD.md](../GDD.md#living-town-systems) · [StateTree Docs](https://dev.epicgames.com/documentation/unreal-engine/overview-of-state-tree-in-unreal-engine) · [Smart Objects Docs](https://dev.epicgames.com/documentation/en-us/unreal-engine/smart-objects-in-unreal-engine---overview)

---

## Hard Rules

- **Every resident is an adult** (college students aged 18–21; no minors).
- **No scripted triggers for witnessing** — witnesses perceive events exclusively through the shared perception/memory pipeline.
- **Deterministic simulation:** Schedules, memory creation, decay, and rumour hops run on integer simulation time and seeded RNG inside `Source/HydeSimCore/`.

---

## Step-by-Step Procedure

### 1. Define the Resident Data Asset (`HydeSimCore` JSON / UE Data Asset)
Follow the GDD canonical schema (example `eliot_crane`):
```json
{
  "id": "marcus_reyes",
  "group": "corliss_college",
  "age": 20,
  "role": "student_rowing_captain",
  "schedule": [
    ["05:30", "waterfront.pier_1"],
    ["09:00", "college.lecture_hall_a"],
    ["16:00", "college.library"],
    ["22:30", "college.dorm_floor"]
  ],
  "traits": { "bravery": 0.7, "gossip": 0.4, "greed": 0.3, "duty": 0.4, "nervousness": 0.2 },
  "memory_profile": { "face_accuracy": 0.75, "time_accuracy": 0.60, "decay_rate": 0.15 },
  "secrets": [{ "id": "example_secret", "evidence": ["location.item_id"] }],
  "voice": { "register": "confident_casual", "tics": ["listen", "relax"] }
}
```
Verify:
- [ ] `age >= 18`, unique `id`, valid `group` (sets reputation bucket and uniform/disguise recognition).
- [ ] At least one meaningful **secret** or **sandbox edge** tied to physical/digital evidence items.
- [ ] Relationships (trust, affection, fear, rivalry, debt, known secrets) wired bidirectionally in the social graph.

### 2. Author Schedule & Smart Object Bindings
1. Map every schedule block (`HH:MM` → `location.tag`) to real **Smart Object** slots in the level (desks, beds, stools, benches, lockers, smoking spots).
2. Add at least two **deviation / fallback rules** when a need spikes (hunger, sleep, fear) or an object is tampered with (e.g., stolen cigarettes redirects a 22:00 rooftop routine to another spot).
3. Verify overnight / curfew / shift transitions create loggable **routine breaks** when missed.

### 3. Configure Perception & Witness Reaction Profile
1. Wire UE **AI Perception** (sight cone + hearing radius) to feed raw observations into `HydeSimCore`'s witness model.
2. Verify confidence calculation accounts for:
   - Light level (day / sodium lamp / dark alley)
   - Fog / rain visibility penalty
   - Distance and disguise recognition table (who this resident knows personally vs. strangers)
   - Resident attention state (distracted, sleeping, sedated, drunk, vigilant)
3. Map traits to the 8 canonical **Witness Reactions** (`Scream`, `Flee`, `Report`, `Confront`, `Gossip`, `Blackmail`, `Freeze and forget`, `Film it`) and verify the resident has valid StateTree transitions for each triggered reaction.

### 4. Configure Memory & Rumour Propagation
1. Verify witnessed events produce episodic memories containing `{who, where, when, attire, confidence}` — never omniscient ground truth.
2. Confirm memories:
   - Fade over integer sim hours according to `memory_profile`.
   - Merge or distort when exposed to rumour hops or leading interrogation questions.
   - Surface honest contradictions on the detective corkboard (pulsing red).
3. Verify rumour hops respect the resident's `gossip` trait and social graph edges.

### 5. Author Voice Anchors & Fact-Keyed Dialogue
1. Write handwritten **anchor lines** (greeting, suspicious, scared, accusing, interrogated, secret-confronted) matching the character's voice sample and tics.
2. Bind **fact-keyed response templates** (`"[who] was at [where] around [time]"`) driven strictly by what the resident currently knows, believes, or wants to lie about — never let dialogue invent facts not present in `HydeSimCore`.
3. Add **character rig**: MetaHuman at Epic iOS spec (**LOD 3, hair cards, ≤2048 textures**) on shared skeleton.

### 6. Write Automated Tests (TDD Exit Gate)
Add unit/automation tests in `Tests/SimCore/` and `Tests/Automation/` proving:
- [ ] 7-day deterministic schedule simulation completes with zero orphaned locations or stuck Smart Objects.
- [ ] Witnessing an event in fog/darkness produces lower confidence than in daylight, and disguise fools strangers while failing against close acquaintances at short range.
- [ ] Triggering the resident's top trait reaction (e.g., `Film it` / `Report` / `Blackmail`) executes cleanly and logs expected evidence/heat side effects.
- [ ] Re-running with the same seed produces byte-identical memory and rumour state.
