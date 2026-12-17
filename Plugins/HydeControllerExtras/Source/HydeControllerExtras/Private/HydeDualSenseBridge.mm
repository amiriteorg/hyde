#include "HydeDualSenseBridge.h"

#if defined(__APPLE__)
#import <CoreHaptics/CoreHaptics.h>
#import <GameController/GameController.h>
#endif

namespace hyde::controller {

void SetHeatLightbar(LightbarMood mood) {
#if defined(__APPLE__)
    if (@available(iOS 14.0, macOS 11.0, *)) {
        float r = 0.08f, g = 0.35f, b = 0.78f;  // Calm blue
        if (mood == LightbarMood::WatchedAmber) {
            r = 0.85f; g = 0.56f; b = 0.17f;    // Sodium amber
        } else if (mood == LightbarMood::ReportRed) {
            r = 0.62f; g = 0.10f; b = 0.10f;    // Arterial red
        }
        GCColor* color = [[GCColor alloc] initWithRed:r green:g blue:b];
        for (GCController* ctrl in [GCController controllers]) {
            if (ctrl.light != nil) {
                ctrl.light.color = color;
            }
        }
    }
#else
    (void)mood;
#endif
}

void SetRightTriggerResistance(TriggerResistanceMode mode, float strength01) {
#if defined(__APPLE__)
    if (@available(iOS 14.5, macOS 11.3, *)) {
        float clamped = strength01 < 0.0f ? 0.0f : (strength01 > 1.0f ? 1.0f : strength01);
        for (GCController* ctrl in [GCController controllers]) {
            if ([ctrl.extendedGamepad isKindOfClass:[GCDualSenseGamepad class]]) {
                GCDualSenseGamepad* ds = (GCDualSenseGamepad*)ctrl.extendedGamepad;
                GCDualSenseAdaptiveTrigger* rt = ds.rightTrigger;
                if (rt == nil) continue;
                if (mode == TriggerResistanceMode::Off) {
                    [rt setModeOff];
                } else if (mode == TriggerResistanceMode::DeliberateStrike) {
                    [rt setModeFeedbackWithStartPosition:0.15f resistiveStrength:clamped];
                } else if (mode == TriggerResistanceMode::LockpickTension) {
                    [rt setModeVibrationWithStartPosition:0.20f amplitude:clamped * 0.55f frequency:0.35f];
                }
            }
        }
    }
#else
    (void)mode;
    (void)strength01;
#endif
}

static void PlayTransientHaptic(float intensity01, float sharpness01) {
#if defined(__APPLE__)
    if (@available(iOS 14.0, macOS 11.0, *)) {
        float clamped = intensity01 < 0.05f ? 0.05f : (intensity01 > 1.0f ? 1.0f : intensity01);
        for (GCController* ctrl in [GCController controllers]) {
            if (ctrl.haptics == nil) continue;
            CHHapticEngine* engine = [ctrl.haptics createEngineWithLocality:GCHapticsLocalityDefault];
            if (engine == nil) continue;
            NSError* err = nil;
            [engine startAndReturnError:&err];
            if (err != nil) continue;
            CHHapticEventParameter* pInt = [[CHHapticEventParameter alloc] initWithParameterID:CHHapticEventParameterIDHapticIntensity value:clamped];
            CHHapticEventParameter* pShp = [[CHHapticEventParameter alloc] initWithParameterID:CHHapticEventParameterIDHapticSharpness value:sharpness01];
            CHHapticEvent* ev = [[CHHapticEvent alloc] initWithEventType:CHHapticEventTypeHapticTransient parameters:@[pInt, pShp] relativeTime:0.0];
            CHHapticPattern* pat = [[CHHapticPattern alloc] initWithEvents:@[ev] parameters:@[] error:&err];
            if (pat != nil && err == nil) {
                id<CHHapticPatternPlayer> player = [engine createPlayerWithPattern:pat error:&err];
                if (player != nil && err == nil) {
                    [player startAtTime:CHHapticTimeImmediate error:&err];
                }
            }
        }
    }
#else
    (void)intensity01;
    (void)sharpness01;
#endif
}

void PlayHeartbeatPulse(float intensity01) {
    PlayTransientHaptic(intensity01 * 0.65f, 0.25f);
}

void PlayImpactJolt(float intensity01) {
    PlayTransientHaptic(intensity01, 0.90f);
}

}  // namespace hyde::controller
