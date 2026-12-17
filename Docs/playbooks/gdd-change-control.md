# Playbook: GDD Change Control

- **Owner:** Producer / Director (Approval authority: **William exclusively**)
- **Trigger:** Any proposed change to pillars, scope, setting, cast, verbs/tags, systemic rules, budgets, art/content policy, or tech architecture in [Docs/GDD.md](../GDD.md).
- **References:** [Docs/GDD.md](../GDD.md#workflow-and-governance) · [Docs/decision-log.md](../decision-log.md)

---

## Core Rule

> **[Docs/GDD.md](../GDD.md) is the single source of truth.**
> No agent or contributor may silently drift from the GDD in code, content, or task lists. Every design or technical change must be proposed, approved by William, logged in [Docs/decision-log.md](../decision-log.md), reflected in `Docs/GDD.md`, and propagated to affected tasks.

---

## Change Classes

| Class | Examples | Approval Needed |
| --- | --- | --- |
| **Typo / Clarification** | Fixing broken links, wording clarity, formatting without changing meaning or scope. | Standard PR review by William. |
| **Tuning / Minor Implementation** | Adjusting a witness decay constant, lightmap resolution, or LOD screen size within existing GDD budgets. | Log in PR + note in weekly review; update GDD only if a documented number changes. |
| **Design / Scope / Tech Change** | Adding/cutting a verb, method, resident, Redhook block, budget cap, renderer choice (`Forward` vs `Deferred`), or accepting/cutting a `Suggested` section. | **Explicit William approval required before implementation.** |

---

## Step-by-Step Procedure

### 1. Draft a Concise Change Proposal
Open a short proposal (in PR description, GitHub Issue, or weekly review) containing:
1. **What changes:** Exact GDD section(s) affected.
2. **Why:** Playtest finding, iPad perf bottleneck, scope trade-off, or Week-1 spike result.
3. **Impact check:**
   - Does it protect the 8 Design Pillars (systems over scripts, yes-and, one evidence engine)?
   - Does it stay within iPad Pro (M5) budgets (60 fps, ≤700 draw calls, ≤500k tris, <3 GB RAM, <2.5 ms sim)?
   - Does it respect hard content rules (adult-only cast, zero sexual content, no neon/cyberpunk, no Hunyuan3D)?
   - What is the schedule impact (and what gets cut if scope grows)?
4. **Alternatives considered** and recommended option.

### 2. Obtain William's Decision
- Present the proposal clearly to William (or wait for the Weekly Review unless blocking active work).
- Do **not** merge speculative GDD edits or start major implementation work until William approves.

### 3. Record the Decision & Update Docs Atomically
In a single pull request:
1. Add an `ADR-XXX` row (and rationale block if non-trivial) to [Docs/decision-log.md](../decision-log.md), marking any resolved `OPEN-XXX` item as `Accepted` / `Superseded`.
2. Update [Docs/GDD.md](../GDD.md) directly (removing `Suggested` tags when a proposal is accepted, or archiving cut items cleanly).
3. Update downstream docs if impacted: [Docs/art-bible.md](../art-bible.md), [Docs/licence-log.md](../licence-log.md), affected playbooks under `Docs/playbooks/`, or `Config/README.md`.

### 4. Propagate to Task Board & Agents
1. Update affected GitHub Projects tasks (add new tasks, adjust milestone labels, close or revise invalidated tasks), linking every task to its GDD section.
2. Highlight the accepted ADR in the next weekly Producer summary so every agent role operates off the updated spec.

---

## Exit Gate

- [ ] Explicit sign-off from William recorded.
- [ ] `Docs/decision-log.md` updated with new `ADR-XXX`.
- [ ] `Docs/GDD.md` (and any dependent art/playbook/config docs) updated in the same PR.
- [ ] Task board synced with zero stale contradictions.
