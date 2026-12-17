#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HydeWorldDirector.h"
#include "HydeNoirAudioSynthesizer.generated.h"

class UAudioComponent;
class USoundWaveProcedural;

/**
 * Pass V51: 100% Procedural Real-Time Adaptive Noir Audio & Priority Foley Engine.
 * - Zero external unlicensed recordings (100% pure C++ DSP via UE 5.9 USoundWaveProcedural).
 * - Smoothly crossfades 4 Adaptive Noir Moods: Calm / Stalk / Pursuit / Dread.
 * - Synthesizes 3 Rain Acoustic Surface Layers: OpenStreet / AwningMetal / InteriorMuffled.
 * - Mixes 5 Priority Procedural Foley One-Shots: Takedown, Garrote, UV Scanner Hum, VHS Clunk, Thunder.
 * - Headless / -NOSOUND safe: skips buffer queueing automatically when sound device is disabled.
 */
UCLASS(ClassGroup=(Hyde), meta=(BlueprintSpawnableComponent))
class HYDE_API UHydeNoirAudioSynthesizer : public UActorComponent
{
    GENERATED_BODY()

public:
    UHydeNoirAudioSynthesizer();

    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

    void SetAudioState(EHydeAudioMood InMood, EHydeRainSurface InSurface, float InHeartbeatBpm);
    void TriggerFoley(EHydeFoleyCue Cue);

    FString GetSynthesizerTelemetry() const;

private:
    struct FActiveFoleyVoice
    {
        EHydeFoleyCue Cue = EHydeFoleyCue::RainThunder;
        float ElapsedSec = 0.0f;
        float DurationSec = 0.35f;
        float Gain = 0.65f;
    };

    void SynthesizeAndQueueChunk(int32 NumFrames);
    float NextNoiseSample();

    UPROPERTY(Transient)
    TObjectPtr<UAudioComponent> OutputAudioComp;

    UPROPERTY(Transient)
    TObjectPtr<USoundWaveProcedural> ProceduralWave;

    EHydeAudioMood TargetMood = EHydeAudioMood::Calm;
    EHydeRainSurface TargetSurface = EHydeRainSurface::OpenStreet;
    float TargetHeartbeatBpm = 72.0f;

    // Smoothed crossfade weights (0..1)
    float MoodWeights[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
    float SurfaceWeights[3] = { 1.0f, 0.0f, 0.0f };

    // DSP oscillators & one-pole filters
    double SampleClockSec = 0.0;
    float PinkState = 0.0f;
    float RainLpState = 0.0f;
    float RainHpState = 0.0f;
    float PrevWhite = 0.0f;
    uint32 RngState = 0x51A7F3C9u;

    TArray<FActiveFoleyVoice> ActiveVoices;
    bool bAudioEngineEnabled = false;
    static constexpr int32 SampleRateHz = 24000;
};
