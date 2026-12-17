# Playbook: UE5 iOS Build & TestFlight Deploy

- **Owner:** iPad Performance & Build Engineer (approved by William)
- **Trigger:** Weekly playable milestone build, perf-capture build, or personal release for William's sister.
- **References:** [UE 5.9 Release Notes](https://dev.epicgames.com/documentation/unreal-engine/unreal-engine-5-9-release-notes) · [iOS Quick Start](https://dev.epicgames.com/documentation/unreal-engine/ios-ipados-tvos-quick-start-guide-for-unreal-engine) · [Packaging iOS Projects](https://dev.epicgames.com/documentation/unreal-engine/packaging-ios-projects-in-unreal-engine) · [Apple Devices](https://developer.apple.com/help/account/devices/devices-overview/) · [TestFlight](https://developer.apple.com/help/app-store-connect/test-a-beta-version/testflight-overview/)

---

## Prerequisites

- [ ] Running on William's Mac with **Xcode 26.1.1+** (recommended for UE 5.9) and iOS/iPadOS 17+ deployment target.
- [ ] William's Apple Developer signing certificate and provisioning profile installed and valid.
- [ ] Target iPad Pro (M5) UDID registered in Apple Developer Portal (for ad hoc / direct Xcode install), or sister added as an **Internal** App Store Connect user (for TestFlight — never use External TestFlight or App Store review).
- [ ] Clean `main` commit in Git and synced `Content/` snapshot in Diversion/Perforce.
- [ ] All unit, automation, and determinism tests green.

---

## Procedure

### 1. Verify Build Flags & Personal-Content Gate
1. Confirm the build configuration (`Development` for profiling/debug, `Shipping` for sister playtests/releases).
2. Check the **Personal Touches data-asset flag** (`Docs/GDD.md#personal-touches`):
   - `false` for William's dev/test builds (so surprises stay unspoiled).
   - `true` **only** when packaging a build specifically for her iPad.
3. Increment the iOS bundle version / build number (`CFBundleVersion`) monotonically and note the Git SHA + Content revision.

### 2. Cook & Package for iOS (Metal)
1. Confirm `Config/DefaultDeviceProfiles.ini` targets `iPadPro_M5` budgets and Mobile Metal renderer (no Lumen, no Nanite).
2. Run Unreal `BuildCookRun` (or Editor → Platforms → iOS → Package Project) for `Shipping` (or `Development` for profiling):
   - Verify shader compilation finishes cleanly with zero Metal shader compile errors.
   - Verify baked lightmaps and precomputed visibility are up to date (CPU Lightmass on Mac).
3. Produce the `.ipa` / Xcode archive cleanly without stripping required `GCController` entitlements or `HydeControllerExtras` plugin symbols.

### 3. Sign & Archive in Xcode
1. Open the generated Xcode workspace/project if archiving via Xcode, select the **Any iOS Device (arm64)** destination, and run **Product → Archive**.
2. Sign using William's Apple Developer team and the matching provisioning profile:
   - **Ad hoc install (preferred for persistent personal builds — no 90-day expiry):** Export an Ad Hoc `.ipa` signed for her registered iPad UDID.
   - **Internal TestFlight (preferred for remote updates — 90-day expiry, no Beta App Review):** Upload archive to App Store Connect and assign to the internal tester group.
   - **Direct Xcode dev install:** Connect iPad via USB and deploy directly for rapid profiling.

### 4. Install & Smoke Test on Device
1. Install on the target iPad Pro (M5) and launch with a paired Xbox / DualSense controller.
2. Verify:
   - App boots cleanly to menu and loads the target Redhook map without crash or missing materials.
   - Controller input, focus navigation (CommonUI), and DualSense light bar / haptics (or fallback rumble) work.
   - Touch fallback controls appear when controller is disconnected.
   - No `Shipping` debug overlays left visible (unless `Development` build).
3. Run the scripted perf check ([perf-capture-and-budget-check.md](perf-capture-and-budget-check.md)) before delivering the build.

### 5. Record Build Log
Append an entry to the release/build log (GitHub release notes or weekly Producer report) containing:
- Build number (`CFBundleVersion`) and date
- Git commit SHA & Diversion/Perforce changelist
- Configuration (`Development` / `Shipping`), distribution path (`Ad hoc` / `Internal TestFlight` / `USB`)
- Personal-content flag (`On` / `Off`)
- Perf summary (fps, draw calls, triangles, peak memory)
- Expiry date (if TestFlight: build date + 90 days)

---

## Exit Gate

- [ ] Signed build installs and runs on iPad Pro (M5) without crash.
- [ ] Controller + touch fallback smoke-tested.
- [ ] Personal-content flag verified for target recipient.
- [ ] Build number, commit SHA, and perf capture logged.
