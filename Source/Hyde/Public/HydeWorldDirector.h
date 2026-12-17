#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HydeWorldDirector.generated.h"

class AHydeMetaHumanActor;
class AHydeVehicleActor;
class UHydeNoirAudioSynthesizer;

UENUM(BlueprintType)
enum class EHydeWeatherPhase : uint8
{
    StormDownpour UMETA(DisplayName = "21:40 · Storm Downpour (Active Washout)"),
    CoastalFog    UMETA(DisplayName = "00:15 · Coastal Harbor Fog (Stealth Cover)"),
    PreDawnMist   UMETA(DisplayName = "04:30 · Pre-Dawn Twilight Mist")
};

UENUM(BlueprintType)
enum class EHydeAudioMood : uint8
{
    Calm    UMETA(DisplayName = "Calm · Rain & Distant Harbor Foghorn"),
    Stalk   UMETA(DisplayName = "Stalk · Low Bass Pulse & Rooftop Wind"),
    Pursuit UMETA(DisplayName = "Pursuit · Percussion Drive & PD Sirens"),
    Dread   UMETA(DisplayName = "Dread · Sub-Bass Tremolo & Heartbeat")
};

UENUM(BlueprintType)
enum class EHydeRainSurface : uint8
{
    OpenStreet      UMETA(DisplayName = "Wet Asphalt & Brick"),
    AwningMetal     UMETA(DisplayName = "Corrugated Awning & Stoop"),
    InteriorMuffled UMETA(DisplayName = "Muffled Interior Glass")
};

UENUM(BlueprintType)
enum class EHydeFoleyCue : uint8
{
    TakedownImpact UMETA(DisplayName = "Takedown Impact"),
    GarrotePull    UMETA(DisplayName = "Taut Garrote Wire Pull"),
    UVScannerHum   UMETA(DisplayName = "395nm UV Scanner Hum"),
    VHSDeckClunk   UMETA(DisplayName = "Bodega VHS Deck Clunk"),
    RainThunder    UMETA(DisplayName = "Coastal Storm Thunder")
};

/**
 * Live UE 5.9 Open-World Bridge & Living City Director for Hyde: Redhook.
 * - Spawns & animates diverse Adult Male + Female MetaHuman pedestrians & Ashgrove PD officers
 *   with smooth rotation interpolation, velocity-matched stride PlayRates, umbrellas & phone stances
 * - Spawns & drives high-detail multi-part AHydeVehicleActor traffic sedans, NYC cabs & patrol cruisers
 *   with real spinning/steerable wheels, dynamic brake lights, headlights & rotating volumetric strobes
 * - Extinguishes district sodium streetlamps on power-grid sabotage blackouts
 * - Spawns persistent sidewalk candlelight memorial shrines for discovered murders
 * - Syncs moody coastal-noir weather fog density without overwriting rainy mist!
 */
UCLASS()
class HYDE_API AHydeWorldDirector : public AActor
{
    GENERATED_BODY()

public:
    AHydeWorldDirector();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Spawning")
    TSubclassOf<AActor> ResidentActorClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Spawning")
    TSubclassOf<AActor> PoliceOfficerActorClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Spawning")
    TSubclassOf<AActor> CivilianVehicleClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Spawning")
    TSubclassOf<AActor> PoliceCruiserClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Forensics")
    TSubclassOf<AActor> CrimeScenePerimeterClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Forensics")
    TSubclassOf<AActor> EvidenceDecalClass;

    UFUNCTION(BlueprintImplementableEvent, Category = "Hyde|Atmosphere")
    void OnAtmosphereUpdated(int32 CurrentHour, int32 WeatherRaw, int32 HeatLevel);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Atmosphere")
    void TriggerStormLightningFlash(float PeakIntensity = 2.6f);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Traps")
    void Activate480VSparkArcAt(const FVector& WorldLocationUE, float DurationSeconds = 12.0f);

    // Pass V42: Dynamic Coastal Weather Cycle & Rain-Washout Forensic Decay!
    UFUNCTION(BlueprintCallable, Category = "Hyde|Weather")
    FString SetWeatherPhase(EHydeWeatherPhase NewPhase);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Weather")
    FString CycleWeatherPhase();

    UFUNCTION(BlueprintPure, Category = "Hyde|Weather")
    EHydeWeatherPhase GetWeatherPhase() const { return ActiveWeatherPhase; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Weather")
    FString GetWeatherPhaseLabel() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Weather")
    FString GetWeatherClockOverride() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Weather")
    float GetOutdoorForensicIntegrity() const { return OutdoorForensicIntegrity; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Weather")
    bool IsDynamicWeatherOverrideActive() const { return bDynamicWeatherOverrideActive; }

    // Pass V43: Live Arrest Warrant Tactical Roadblock, Sweeping Searchlight & Field Arrest!
    UFUNCTION(BlueprintCallable, Category = "Hyde|Warrant")
    FString ActivateWarrantRoadblock(const FVector& RoadblockCenter, const FString& SuspectName);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Warrant")
    FString CompleteFieldArrest();

    UFUNCTION(BlueprintPure, Category = "Hyde|Warrant")
    bool IsWarrantRoadblockActive() const { return bWarrantRoadblockActive; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Warrant")
    bool IsSuspectInCustody() const { return bSuspectInCustody; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Warrant")
    FString GetWarrantSuspectName() const { return WarrantSuspectName; }

    // Pass V47: Multi-Block Mercer West-Grid Blackout & Borough Pursuit Choreography!
    UFUNCTION(BlueprintCallable, Category = "Hyde|Borough")
    FString TriggerMercerWestBlackout(const FVector& BreakerWorldPos);

    UFUNCTION(BlueprintPure, Category = "Hyde|Borough")
    bool IsMercerWestBlackoutActive() const { return bMercerWestBlackoutActive; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Borough")
    FString ActivateBoroughPursuitChase(const FVector& TargetLocation, float TargetYawDeg);

    UFUNCTION(BlueprintPure, Category = "Hyde|Borough")
    bool IsBoroughPursuitActive() const { return bBoroughPursuitActive; }

    // Pass V50: 4-State Adaptive Noir Audio & Procedural Foley Priority Director (Calm/Stalk/Pursuit/Dread)
    UFUNCTION(BlueprintCallable, Category = "Hyde|Audio")
    void TriggerProceduralFoleyCue(EHydeFoleyCue Cue);

    UFUNCTION(BlueprintPure, Category = "Hyde|Audio")
    EHydeAudioMood GetActiveAudioMood() const { return ActiveAudioMood; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Audio")
    EHydeRainSurface GetActiveRainSurface() const { return ActiveRainSurface; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Audio")
    FString GetAudioMoodLabel() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Audio")
    FString GetRainSurfaceLabel() const;

    UFUNCTION(BlueprintImplementableEvent, Category = "Hyde|Audio")
    void OnAdaptiveAudioStateChanged(EHydeAudioMood NewMood, EHydeRainSurface NewSurface);

private:
    void SyncWorldEntities(float DeltaSeconds);
    void UpdateAdaptiveAudioDirector(const FVector& PlayerLocUE, bool bPursuit, bool bStealthOrElevated, bool bDreadTrigger);
    void UpdateCruiserStrobes(float DeltaSeconds);
    void UpdateStormAndElectricArcs(float DeltaSeconds);
    void ApplyWeatherPhaseAtmosphere(EHydeWeatherPhase Phase);

    UPROPERTY(Transient)
    TMap<int32, TObjectPtr<AActor>> SpawnedResidents;

    UPROPERTY(Transient)
    TMap<int32, FVector> LastResidentLocations;

    UPROPERTY(Transient)
    TMap<int32, TObjectPtr<AActor>> SpawnedVehicles;

    UPROPERTY(Transient)
    TMap<int32, FVector> LastVehicleLocations;

    UPROPERTY(Transient)
    TMap<int32, float> LastVehicleSpeeds;

    UPROPERTY(Transient)
    TMap<int32, float> LastVehicleYaws;

    UPROPERTY(Transient)
    TMap<int32, TObjectPtr<AActor>> SpawnedEvidence;

    UPROPERTY(Transient)
    TMap<int32, TObjectPtr<AActor>> SpawnedCrimeScenes;

    UPROPERTY(Transient)
    TMap<int32, TObjectPtr<AActor>> SpawnedMemorials;

    int32 LastReportedHour = -1;
    int32 LastReportedWeather = -1;
    int32 LastReportedHeat = -1;
    bool bLastCorlissBlackout = false;
    float StrobeClock = 0.0f;
    float LightningFlashAlpha = 0.0f;
    float LightningPeakIntensity = 0.0f;
    float PendingThunderDelay = -1.0f;
    float SparkArcRemaining = 0.0f;
    EHydeWeatherPhase ActiveWeatherPhase = EHydeWeatherPhase::StormDownpour;
    bool bDynamicWeatherOverrideActive = false;
    float OutdoorForensicIntegrity = 1.0f;
    float AmbientLightningTimer = 26.0f;
    bool bWarrantRoadblockActive = false;
    bool bSuspectInCustody = false;
    bool bMercerWestBlackoutActive = false;
    bool bBoroughPursuitActive = false;
    EHydeAudioMood ActiveAudioMood = EHydeAudioMood::Calm;
    EHydeRainSurface ActiveRainSurface = EHydeRainSurface::OpenStreet;
    FString LastFoleyCueLabel = TEXT("Ambient Rain");
    FString WarrantSuspectName = TEXT("Dean Evangeline Shaw");
    FVector WarrantRoadblockOrigin = FVector(1680.0, 0.0, 0.0);
    UPROPERTY(Transient)
    TObjectPtr<AActor> WarrantSearchlightActor;
    UPROPERTY(Transient)
    TObjectPtr<AActor> ActiveSparkLightActor;

    UPROPERTY(Transient)
    TObjectPtr<UHydeNoirAudioSynthesizer> NoirAudioSynth;
};
