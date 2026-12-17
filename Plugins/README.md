# Plugins/

In-house Unreal Engine 5 plugins tracked in Git (source & `.uplugin` descriptors only; plugin `Binaries/`, `Intermediate/`, and binary `Content/` are gitignored).

## Planned Plugins

- **`HydeControllerExtras/`** — Small Objective-C++ plugin wrapping Apple's `GCController` framework on iPadOS/iOS for DualSense light bar (heat state: calm blue / watched amber / reported red), adaptive trigger resistance (hold-to-strike), and fine haptics (heartbeat, impact, rain). Gracefully degrades to standard rumble on Xbox/MFi controllers and Android.
