# Playbook: Playtest Bug Triage

- **Owner:** Producer / Director + QA & Verification Agent
- **Trigger:** After every playtest session by William or his sister (or automated Gauntlet soak failure).
- **References:** [Docs/GDD.md](../GDD.md#workflow-and-governance)

---

## Goal

Turn raw, natural playtest feedback (voice notes, chat messages, screenshots, or *"Wait, why did the cop arrest me when nobody saw me?"*) into crisp, reproducible, root-caused bug tickets with clear severity and a single owner.

---

## Severity Definitions

| Severity | Meaning | SLA / Gate |
| --- | --- | --- |
| **P0 · Blocker** | Crash, corrupted/lost save, unsolvable detective case (fairness guard breach), broken boot/controller on iPad, or milestone-blocking M5 perf regression. | Fix immediately; blocks next build/milestone. |
| **P1 · High** | Broken core loop (verb/tag failure, witness sees through walls, police pipeline stalls, evidence fails to persist, personal-content flag leak). | Fix before next weekly playable build. |
| **P2 · Medium** | Noticeable simulation quirk, awkward UI/corkboard controller focus, LOD pop, dialogue mismatch, minor balance spike. | Schedule in current or next sprint. |
| **P3 · Polish** | Typo, minor visual seam, audio mix tweak, nice-to-have UX improvement. | Backlog / polish pass. |

---

## Step-by-Step Triage Procedure

### 1. Capture Raw Notes & Save Artifact
Immediately record:
- **Who played:** William / Sister / Automated soak
- **Build number** (`CFBundleVersion`), **Git SHA**, **Device & OS**
- **Seed number** and **exported Save Snapshot + Action Log** (crucial — lets us replay systemic bugs deterministically!)
- **Verbatim quote** of what felt wrong or surprising (keep design-feel feedback separate from code bugs).

### 2. Classify the Report
Sort each note into exactly one bucket:
- **Bug:** Violates GDD rules, crashes, or breaks simulation/rendering invariants.
- **Systemic Emergence (Working as Intended, Needs Readability):** The sim did something valid (e.g., Arthur remembered the bleach purchase and told police), but the player couldn't understand *why* — file as a UI/feedback improvement, not a sim nerf.
- **Design Change / Feature Request:** Wants to change rules or add content → route to [gdd-change-control.md](gdd-change-control.md).

### 3. Reproduce Deterministically (Systematic Debugging)
1. Replay the captured **seed + action log** in `HydeSimCore` (for sim/AI/forensics bugs) or on iPad/Editor (for rendering/input bugs).
2. Reduce to minimal reproduction steps (3–6 steps) and inspect the root cause before assigning a fix.
3. If a detective case was unsolvable, treat it as a **P0 Fairness Guard bug** and add the seed as a permanent regression test in `Tests/SimCore/`.

### 4. File the Ticket (GitHub Projects)
Create one ticket per distinct root cause with:
- **Title:** `[P1][SimCore] Witness perceives through closed dorm door`
- **Milestone label** (`Vertical Slice` / `MVP` / `Full`) and **GDD section link**
- **Severity** (`P0`–`P3`) and **Single Owner** (mapped to the agent role table in `Docs/GDD.md`)
- **Repro steps**, **Seed / Action Log ref**, **Expected vs. Actual**, and **Verification test to add**

### 5. Verify Fix & Close
- [ ] Automated regression test added (where logic is involved) and passes.
- [ ] Fix verified on the original failing seed / iPad build.
- [ ] Summary included in the weekly Producer review with William.
