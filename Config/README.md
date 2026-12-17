# Config/

Unreal Engine 5 configuration files (`DefaultEngine.ini`, `DefaultGame.ini`, `DefaultInput.ini`, `DefaultGameplayTags.ini`, and `DefaultDeviceProfiles.ini`) tracked in Git.

## Target Device Profiles

Budgets to configure and validate on device during the Week-1 iPad spike and Vertical Slice (see [Docs/GDD.md](../Docs/GDD.md#engine-and-tech-architecture-unreal-engine-5)):

| Profile | Frame Rate | Resolution | Shadowed Movable Lights | Named Residents | Visible Crowd | Blood Decals | Memory | Sim / Frame |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `iPadPro_M5` (lead) | 60 fps (120 Hz menus/corkboard) | Native or 0.85× temporal | 4 | 40 | 150 | 2,000 | < 3 GB | < 2.5 ms |
| `Android_High` | 60 fps | 0.75× | 2 | 24 | 80 | 800 | < 2 GB | < 3.0 ms |
| `Android_Low` | 30 fps | 0.60× | 1 | 12 | 40 | 300 | < 1.5 GB | < 3.5 ms |

## Local Overrides

Keep personal-build toggle overrides (such as the `[SISTER]` personal-content flag) out of public defaults or gated behind a data-asset flag per `Docs/GDD.md` (*Personal touches*). Local machine overrides may use `Config/LocalPersonalOverrides.ini` (gitignored).
