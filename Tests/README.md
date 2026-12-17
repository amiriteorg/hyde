# Tests/

Automated tests tracked in Git covering three layers:

1. **Sim Core Unit & Determinism Tests** (`Tests/SimCore/`) — Fast native C++ tests runnable outside the UE5 editor:
   - Deterministic replay checks (same seed + action log → byte-identical snapshot).
   - Fairness guard checks (every AI murder leaves ≥3 independent discoverable chains: means, motive, opportunity).
   - Save/load round-trip and schema migration checks (see [save-system-migration.md](../Docs/playbooks/save-system-migration.md)).
   - Witness memory decay, rumour distortion, police pipeline progression, and evidence decay rules.
2. **Unreal Automation Tests** (`Tests/Automation/`) — In-editor functional tests for GAS verbs/tags, StateTree transitions, gore-setting rendering invariance (evidence data unchanged when Gore is Off / Stylised / Full), and CommonUI controller focus.
3. **Gauntlet Soak & Performance Runs** (`Tests/Gauntlet/`) — Headless 100-life soak tests (MVP exit gate: 100 generated lives with zero dead ends) and scripted iPad Pro M5 flythrough performance captures (see [perf-capture-and-budget-check.md](../Docs/playbooks/perf-capture-and-budget-check.md)).
