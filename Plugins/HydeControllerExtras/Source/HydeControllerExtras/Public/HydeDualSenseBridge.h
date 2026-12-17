#pragma once

#include <cstdint>

#if defined(__GNUC__) || defined(__clang__)
#define HYDE_CTRL_EXPORT __attribute__((visibility("default")))
#elif defined(_WIN32)
#define HYDE_CTRL_EXPORT __declspec(dllexport)
#else
#define HYDE_CTRL_EXPORT
#endif

namespace hyde::controller {

enum class LightbarMood : uint8_t {
    CalmBlue = 0,       // Normal / unobserved
    WatchedAmber = 1,   // Nearby witness suspicion / Dolan tailing
    ReportRed = 2       // Witness reporting / Heat 4-5 Manhunt
};

enum class TriggerResistanceMode : uint8_t {
    Off = 0,
    DeliberateStrike = 1,  // Heavy feedback resistance while holding RT/R2
    LockpickTension = 2    // Subtle vibration feedback
};

// Pure C++ entrypoints implemented in Objective-C++ on iOS/iPadOS/macOS,
// safely no-oping (degrading to standard rumble) on unsupported controllers/platforms.
HYDE_CTRL_EXPORT void SetHeatLightbar(LightbarMood mood);
HYDE_CTRL_EXPORT void SetRightTriggerResistance(TriggerResistanceMode mode, float strength01);
HYDE_CTRL_EXPORT void PlayHeartbeatPulse(float intensity01);
HYDE_CTRL_EXPORT void PlayImpactJolt(float intensity01);

}  // namespace hyde::controller
