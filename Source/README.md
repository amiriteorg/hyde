# Source/

C++ source code tracked in Git.

## Planned Module Split

Per [Docs/GDD.md](../Docs/GDD.md#engine-and-tech-architecture-unreal-engine-5), simulation logic is isolated from the Unreal Editor so unit, soak, and determinism tests run fast on Mac without rebuilding the editor:

- **`HydeSimCore/`** — Plain C++ simulation core (no heavy UE actor coupling): integer sim clock, seeded RNG, resident needs & schedules, perception/memory/rumour graph, forensics/evidence state, police investigation pipeline, adaptive killer planner, fairness solver, and versioned snapshot + action-log serialization.
- **`HydeGame/`** — Unreal Engine 5 runtime module: `UWorldSubsystem` bridge to `HydeSimCore`, GAS base classes & Gameplay Tags (19 verbs × ~40 object tags), StateTree tasks/evaluators, Mass Entity traits/processors, Smart Object hooks, gore/evidence decal bridge, CommonUI base widgets, and Enhanced Input bindings.

## Engineering Rules

- C++ owns: sim core, evidence engine, police & killer AI, save/replay, GAS base classes, and the iOS controller plugin.
- Blueprints (in `Content/`, managed outside Git) own: interactions, ability tuning, UI layouts, and level scripting.
- Write tests alongside sim/gameplay logic (TDD) and keep simulation state strictly deterministic (integer timestamps, seeded RNG, zero physics-driven evidence state).
