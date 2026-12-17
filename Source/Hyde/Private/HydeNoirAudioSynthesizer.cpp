#include "HydeNoirAudioSynthesizer.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Sound/SoundWaveProcedural.h"

UHydeNoirAudioSynthesizer::UHydeNoirAudioSynthesizer()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UHydeNoirAudioSynthesizer::BeginPlay()
{
    Super::BeginPlay();

    bAudioEngineEnabled = (GEngine != nullptr && GEngine->UseSound() && !IsRunningCommandlet());
    if (!bAudioEngineEnabled)
    {
        return;
    }

    AActor* Owner = GetOwner();
    if (!Owner) return;

    ProceduralWave = NewObject<USoundWaveProcedural>(this);
    if (!ProceduralWave) return;
    ProceduralWave->SetSampleRate(SampleRateHz);
    ProceduralWave->NumChannels = 1;
    ProceduralWave->Duration = INDEFINITELY_LOOPING_DURATION;
    ProceduralWave->SoundGroup = SOUNDGROUP_Default;
    ProceduralWave->bLooping = false;

    OutputAudioComp = NewObject<UAudioComponent>(Owner);
    if (OutputAudioComp)
    {
        OutputAudioComp->bAutoActivate = false;
        OutputAudioComp->bIsUISound = true;
        OutputAudioComp->bAllowSpatialization = false;
        OutputAudioComp->SetVolumeMultiplier(0.42f);
        OutputAudioComp->RegisterComponent();
        OutputAudioComp->SetSound(ProceduralWave);

        // Pre-prime 120ms of ambient wet noir rain so playback begins glitch-free
        SynthesizeAndQueueChunk(SampleRateHz / 8);
        OutputAudioComp->Play();
    }
}

void UHydeNoirAudioSynthesizer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (OutputAudioComp)
    {
        OutputAudioComp->Stop();
        OutputAudioComp = nullptr;
    }
    ProceduralWave = nullptr;
    Super::EndPlay(EndPlayReason);
}

void UHydeNoirAudioSynthesizer::SetAudioState(EHydeAudioMood InMood, EHydeRainSurface InSurface, float InHeartbeatBpm)
{
    TargetMood = InMood;
    TargetSurface = InSurface;
    TargetHeartbeatBpm = FMath::Clamp(InHeartbeatBpm, 58.0f, 215.0f);
}

void UHydeNoirAudioSynthesizer::TriggerFoley(EHydeFoleyCue Cue)
{
    FActiveFoleyVoice Voice;
    Voice.Cue = Cue;
    Voice.ElapsedSec = 0.0f;
    switch (Cue)
    {
        case EHydeFoleyCue::TakedownImpact: Voice.DurationSec = 0.24f; Voice.Gain = 0.85f; break;
        case EHydeFoleyCue::GarrotePull:    Voice.DurationSec = 0.40f; Voice.Gain = 0.70f; break;
        case EHydeFoleyCue::UVScannerHum:   Voice.DurationSec = 0.34f; Voice.Gain = 0.58f; break;
        case EHydeFoleyCue::VHSDeckClunk:   Voice.DurationSec = 0.44f; Voice.Gain = 0.68f; break;
        case EHydeFoleyCue::RainThunder:    Voice.DurationSec = 1.65f; Voice.Gain = 0.90f; break;
    }
    if (ActiveVoices.Num() >= 8)
    {
        ActiveVoices.RemoveAt(0);
    }
    ActiveVoices.Add(Voice);
}

FString UHydeNoirAudioSynthesizer::GetSynthesizerTelemetry() const
{
    const TCHAR* MoodStr = (TargetMood == EHydeAudioMood::Pursuit) ? TEXT("PURSUIT")
                         : (TargetMood == EHydeAudioMood::Dread)   ? TEXT("DREAD")
                         : (TargetMood == EHydeAudioMood::Stalk)   ? TEXT("STALK") : TEXT("CALM");
    const TCHAR* SurfStr = (TargetSurface == EHydeRainSurface::InteriorMuffled) ? TEXT("INTERIOR")
                         : (TargetSurface == EHydeRainSurface::AwningMetal)     ? TEXT("AWNING") : TEXT("STREET");
    return FString::Printf(TEXT("AUDIO: %s · %s RAIN · %.0f BPM"), MoodStr, SurfStr, TargetHeartbeatBpm);
}

float UHydeNoirAudioSynthesizer::NextNoiseSample()
{
    RngState ^= RngState << 13;
    RngState ^= RngState >> 17;
    RngState ^= RngState << 5;
    return (static_cast<float>(RngState & 0xFFFFu) / 32768.0f) - 1.0f;
}

void UHydeNoirAudioSynthesizer::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!bAudioEngineEnabled || !ProceduralWave || !OutputAudioComp)
    {
        // Still advance active foley timers cleanly in silent/commandlet mode so telemetry stays accurate
        for (int32 i = ActiveVoices.Num() - 1; i >= 0; --i)
        {
            ActiveVoices[i].ElapsedSec += DeltaTime;
            if (ActiveVoices[i].ElapsedSec >= ActiveVoices[i].DurationSec)
            {
                ActiveVoices.RemoveAtSwap(i);
            }
        }
        return;
    }

    // Maintain ~160ms of queued PCM headroom (2 bytes/sample @ 24kHz = 7680 bytes)
    const int32 QueuedBytes = ProceduralWave->GetAvailableAudioByteCount();
    const int32 TargetBytes = (SampleRateHz * sizeof(int16) * 16) / 100;
    if (QueuedBytes < TargetBytes)
    {
        const int32 NeededFrames = FMath::Clamp((TargetBytes - QueuedBytes) / static_cast<int32>(sizeof(int16)), 256, 2400);
        SynthesizeAndQueueChunk(NeededFrames);
    }
}

void UHydeNoirAudioSynthesizer::SynthesizeAndQueueChunk(int32 NumFrames)
{
    if (!ProceduralWave || NumFrames <= 0) return;

    TArray<int16> PcmBuffer;
    PcmBuffer.SetNumUninitialized(NumFrames);

    const float Dt = 1.0f / static_cast<float>(SampleRateHz);
    const float BlendStep = FMath::Clamp(Dt * 2.2f, 0.0f, 0.02f);
    const int32 MoodIdx = FMath::Clamp(static_cast<int32>(TargetMood), 0, 3);
    const int32 SurfIdx = FMath::Clamp(static_cast<int32>(TargetSurface), 0, 2);

    for (int32 n = 0; n < NumFrames; ++n)
    {
        SampleClockSec += static_cast<double>(Dt);
        const float T = static_cast<float>(SampleClockSec);

        for (int32 m = 0; m < 4; ++m)
        {
            MoodWeights[m] += ((m == MoodIdx ? 1.0f : 0.0f) - MoodWeights[m]) * BlendStep;
        }
        for (int32 s = 0; s < 3; ++s)
        {
            SurfaceWeights[s] += ((s == SurfIdx ? 1.0f : 0.0f) - SurfaceWeights[s]) * BlendStep;
        }

        // 1. 3-Surface Procedural Rain Synthesizer (Street Wash / Awning Metal Patter / Muffled Interior)
        const float White = NextNoiseSample();
        PinkState = 0.92f * PinkState + 0.08f * White;
        RainLpState = 0.86f * RainLpState + 0.14f * PinkState;
        RainHpState = 0.72f * (RainHpState + White - PrevWhite);
        PrevWhite = White;

        const float DripGate = ((RngState & 0x3FFu) < 4u) ? (White * 0.55f) : 0.0f;
        const float StreetRain   = PinkState * 0.34f + RainHpState * 0.08f;
        const float AwningRain   = PinkState * 0.24f + RainHpState * 0.16f + DripGate * 0.35f;
        const float InteriorRain = RainLpState * 0.28f;
        const float RainMix = SurfaceWeights[0] * StreetRain
                            + SurfaceWeights[1] * AwningRain
                            + SurfaceWeights[2] * InteriorRain;

        // 2. 4-State Adaptive Noir Score Bed (Calm / Stalk / Pursuit / Dread)
        const float CalmDrone = (FMath::Sin(2.0f * PI * 65.41f * T) * 0.14f +
                                 FMath::Sin(2.0f * PI * 98.00f * T) * 0.07f) * (0.75f + 0.25f * FMath::Sin(0.32f * T));
        const float StalkPulse = FMath::Sin(2.0f * PI * 55.0f * T) * (0.14f + 0.10f * FMath::Max(0.0f, FMath::Sin(2.0f * PI * 1.1f * T)))
                               + FMath::Sin(2.0f * PI * 310.0f * T + 0.8f * FMath::Sin(0.5f * T)) * 0.03f;
        const float PursuitBeat = FMath::Pow(FMath::Max(0.0f, FMath::Sin(2.0f * PI * 2.2f * T)), 6.0f) * FMath::Sin(2.0f * PI * 74.0f * T) * 0.32f
                                + FMath::Sin(2.0f * PI * (560.0f + 130.0f * FMath::Sin(2.0f * PI * 0.85f * T)) * T) * 0.045f;
        const float BpmHz = TargetHeartbeatBpm / 60.0f;
        const float BeatPhase = FMath::Frac(T * BpmHz);
        const float LubDub = (BeatPhase < 0.12f ? FMath::Sin(PI * BeatPhase / 0.12f) : 0.0f)
                           + (BeatPhase > 0.22f && BeatPhase < 0.33f ? 0.65f * FMath::Sin(PI * (BeatPhase - 0.22f) / 0.11f) : 0.0f);
        const float DreadBed = (FMath::Sin(2.0f * PI * 65.41f * T) + FMath::Sin(2.0f * PI * 92.50f * T)) * 0.11f
                             + LubDub * FMath::Sin(2.0f * PI * 48.0f * T) * 0.30f;

        const float ScoreMix = MoodWeights[0] * CalmDrone
                             + MoodWeights[1] * StalkPulse
                             + MoodWeights[2] * PursuitBeat
                             + MoodWeights[3] * DreadBed;

        // 3. Mix Priority Procedural Foley One-Shots!
        float FoleyMix = 0.0f;
        for (int32 v = ActiveVoices.Num() - 1; v >= 0; --v)
        {
            FActiveFoleyVoice& V = ActiveVoices[v];
            V.ElapsedSec += Dt;
            if (V.ElapsedSec >= V.DurationSec)
            {
                ActiveVoices.RemoveAtSwap(v);
                continue;
            }
            const float U = V.ElapsedSec / FMath::Max(0.01f, V.DurationSec);
            const float Env = FMath::Sin(PI * FMath::Min(1.0f, U * 6.0f)) * FMath::Pow(1.0f - U, 1.8f);
            float Sample = 0.0f;
            switch (V.Cue)
            {
                case EHydeFoleyCue::TakedownImpact:
                    Sample = (FMath::Sin(2.0f * PI * (120.0f - 78.0f * U) * V.ElapsedSec) * 0.7f + White * 0.3f) * Env;
                    break;
                case EHydeFoleyCue::GarrotePull:
                    Sample = (FMath::Sin(2.0f * PI * (920.0f + 480.0f * U) * V.ElapsedSec) * 0.45f + RainHpState * 0.55f) * Env;
                    break;
                case EHydeFoleyCue::UVScannerHum:
                    Sample = (FMath::Sin(2.0f * PI * 180.0f * V.ElapsedSec) * 0.5f + FMath::Sin(2.0f * PI * 1320.0f * V.ElapsedSec) * 0.25f) * Env;
                    break;
                case EHydeFoleyCue::VHSDeckClunk:
                    Sample = (U < 0.22f ? (FMath::Sin(2.0f * PI * 145.0f * V.ElapsedSec) + White * 0.45f) : FMath::Sin(2.0f * PI * 240.0f * V.ElapsedSec) * 0.35f) * Env;
                    break;
                case EHydeFoleyCue::RainThunder:
                    Sample = (RainLpState * 1.4f + FMath::Sin(2.0f * PI * 42.0f * V.ElapsedSec) * 0.35f) * FMath::Pow(1.0f - U, 1.35f);
                    break;
            }
            FoleyMix += Sample * V.Gain;
        }

        const float Out = FMath::Clamp((RainMix + ScoreMix + FoleyMix) * 0.85f, -0.98f, 0.98f);
        PcmBuffer[n] = static_cast<int16>(Out * 32767.0f);
    }

    ProceduralWave->QueueAudio(reinterpret_cast<const uint8*>(PcmBuffer.GetData()), PcmBuffer.Num() * sizeof(int16));
}
