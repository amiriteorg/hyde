# Hyde — Production Playbooks

Short, repeatable operational recipes followed by William and AI agents on every recurring task. Each playbook is updated whenever a step breaks, changes, or reveals a sharper check.

## Playbook Index

| Playbook | Covers | Primary Agent Role(s) |
| --- | --- | --- |
| [UE5 iOS Build & TestFlight Deploy](ue5-ios-build-and-testflight-deploy.md) | Package Shipping build, sign, archive in Xcode, install ad hoc or internal TestFlight, log build number | iPad Performance & Build Engineer |
| [Tripo-to-UE Asset Import & Quality Checklist](tripo-to-ue-asset-import.md) | Source-first check, Tripo generation, Blender cleanup, UE import, quality bar, licence log | Asset Pipeline & Tech Artist |
| [Redhook Block-Building Recipe](redhook-block-building-recipe.md) | Blockout, modular kits, PCG clutter, master materials, HLOD, precomputed visibility, interior sublevels, perf check | Environment & Level Builder |
| [NPC Witness Behaviour Authoring](npc-witness-behaviour-authoring.md) | Resident data asset, schedule, Smart Objects, perception, memory/rumour traits, voice anchors, tests | AI & Simulation Engineer, Case & Narrative Designer |
| [Gore Decal & Evidence Authoring](gore-decal-and-evidence-authoring.md) | Forensic blood/wound decals, decay, luminol traces, rendering-only Gore setting invariance | Gameplay Engineer, Asset Pipeline & Tech Artist |
| [Perf Capture & Budget Check on iPad](perf-capture-and-budget-check.md) | Scripted flythrough on M5 iPad, frame time, draw calls, triangles, memory, regression gate | iPad Performance & Build Engineer, QA & Verification |
| [Save-System Migration](save-system-migration.md) | Versioned snapshot + action-log schema, migration step, round-trip & determinism tests | Systems Architect, QA & Verification |
| [Playtest Bug Triage](playtest-bug-triage.md) | Convert William's and his sister's playtest notes into reproducible tickets with severity and owner | Producer / Director, QA & Verification |
| [GDD Change Control](gdd-change-control.md) | Propose, get William's approval, log in `decision-log.md`, update `GDD.md`, sync tasks | Producer / Director, All Roles |

---

## Adopted Engineering Practices

All agents and contributors follow these six baselines from [Docs/GDD.md](../GDD.md#existing-practices-to-adopt):

1. **Test-driven development (TDD)** for simulation core and gameplay code.
2. **Systematic debugging** — isolate and verify the root cause before applying a fix.
3. **Plan before code** for every non-trivial task.
4. **Verification before claiming done** — run it, test it, show output/evidence.
5. **Decision log discipline** — record every design and technical choice in [Docs/decision-log.md](../decision-log.md).
6. **Clean ownership for parallel work** — one owner per file, asset, or Redhook block sublevel; exclusive locks on binary assets in Diversion/Perforce.

## Definition of Done

A task is **Done** only when all apply:

- [ ] Matches [Docs/GDD.md](../GDD.md) (or an approved ADR in [Docs/decision-log.md](../decision-log.md)).
- [ ] Has automated tests wherever there is logic, and the test suite passes.
- [ ] Stays within iPad Pro (M5) budgets verified on device (when rendering, world, or sim cost is affected).
- [ ] Reviewed in editor (for any Unreal MCP edits) and merged via PR reviewed by William.
- [ ] `decision-log.md`, `licence-log.md`, and `GDD.md` updated where applicable.
