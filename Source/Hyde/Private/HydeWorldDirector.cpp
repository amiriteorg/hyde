#include "HydeWorldDirector.h"
#include "HydeMetaHumanActor.h"
#include "HydeNoirAudioSynthesizer.h"
#include "HydeSimSubsystem.h"
#include "HydeVehicleActor.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameInstance.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/SpotLight.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"

AHydeWorldDirector::AHydeWorldDirector()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AHydeWorldDirector::BeginPlay()
{
    Super::BeginPlay();
    if (!NoirAudioSynth)
    {
        NoirAudioSynth = NewObject<UHydeNoirAudioSynthesizer>(this, TEXT("HydeNoirAudioSynth"));
        if (NoirAudioSynth)
        {
            NoirAudioSynth->RegisterComponent();
        }
    }
    SyncWorldEntities(0.016f);
}

void AHydeWorldDirector::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    SyncWorldEntities(DeltaSeconds);
    UpdateCruiserStrobes(DeltaSeconds);
    UpdateStormAndElectricArcs(DeltaSeconds);
}

void AHydeWorldDirector::TriggerStormLightningFlash(float PeakIntensity)
{
    LightningFlashAlpha = 1.0f;
    LightningPeakIntensity = FMath::Clamp(PeakIntensity, 1.0f, 5.0f);
    PendingThunderDelay = 1.6f;
    TriggerProceduralFoleyCue(EHydeFoleyCue::RainThunder);
}

void AHydeWorldDirector::Activate480VSparkArcAt(const FVector& WorldLocationUE, float DurationSeconds)
{
    UWorld* W = GetWorld();
    if (!W) return;
    SparkArcRemaining = FMath::Max(SparkArcRemaining, DurationSeconds);
    if (!ActiveSparkLightActor)
    {
        FActorSpawnParameters SP;
        SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (APointLight* Arc = W->SpawnActor<APointLight>(APointLight::StaticClass(), WorldLocationUE + FVector(0.0, 0.0, 28.0), FRotator::ZeroRotator, SP))
        {
            if (UPointLightComponent* PL = Cast<UPointLightComponent>(Arc->GetLightComponent()))
            {
                PL->SetMobility(EComponentMobility::Movable);
                PL->SetIntensityUnits(ELightUnits::Lumens);
                PL->SetIntensity(220.0f);
                PL->SetLightColor(FLinearColor(0.14f, 0.64f, 1.0f));
                PL->SetAttenuationRadius(480.0f);
                PL->SetSourceRadius(24.0f);
                PL->SpecularScale = 0.25f;
                PL->SetCastShadows(false);
            }
            ActiveSparkLightActor = Arc;
        }
    }
    else
    {
        ActiveSparkLightActor->SetActorLocation(WorldLocationUE + FVector(0.0, 0.0, 28.0));
    }
}

void AHydeWorldDirector::UpdateStormAndElectricArcs(float DeltaSeconds)
{
    UWorld* W = GetWorld();
    if (!W) return;

    // Pass V42: Rain-Washout Forensic Decay (active storm gradually degrades outdoor surface traces!)
    const float DecayRate = (ActiveWeatherPhase == EHydeWeatherPhase::StormDownpour) ? 0.008f
                          : ((ActiveWeatherPhase == EHydeWeatherPhase::CoastalFog) ? 0.0015f : 0.0f);
    if (DecayRate > 0.0f && OutdoorForensicIntegrity > 0.34f)
    {
        OutdoorForensicIntegrity = FMath::Max(0.34f, OutdoorForensicIntegrity - DecayRate * DeltaSeconds);
        const float SimAge = (1.0f - OutdoorForensicIntegrity) * 900.0f;
        for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
        {
            if (It->IsDowned() && !It->IsHiddenInContainer() && It->GetActorLocation().Y > -4500.0 && It->GetActorLocation().Y < 5000.0)
            {
                It->SetBloodOxidationAgeSeconds(SimAge);
            }
        }
    }

    if (ActiveWeatherPhase == EHydeWeatherPhase::StormDownpour && LightningFlashAlpha <= 0.001f)
    {
        AmbientLightningTimer -= DeltaSeconds;
        if (AmbientLightningTimer <= 0.0f)
        {
            AmbientLightningTimer = 28.0f;
            TriggerStormLightningFlash(1.8f);
        }
    }

    if (LightningFlashAlpha > 0.001f)
    {
        LightningFlashAlpha = FMath::Max(0.0f, LightningFlashAlpha - DeltaSeconds * 2.2f);
        const float Flicker = (LightningFlashAlpha > 0.55f) ? 1.0f : (0.35f + 0.65f * FMath::Abs(FMath::Sin(StrobeClock * 42.0f)));
        const float BaseMoon = (ActiveWeatherPhase == EHydeWeatherPhase::PreDawnMist) ? 1.15f
                             : ((ActiveWeatherPhase == EHydeWeatherPhase::CoastalFog) ? 0.32f : 0.42f);
        for (TActorIterator<ADirectionalLight> It(W); It; ++It)
        {
            if (UDirectionalLightComponent* DL = Cast<UDirectionalLightComponent>(It->GetLightComponent()))
            {
                DL->SetIntensity(BaseMoon + LightningPeakIntensity * LightningFlashAlpha * Flicker);
            }
        }
    }

    if (PendingThunderDelay > 0.0f)
    {
        PendingThunderDelay -= DeltaSeconds;
        if (PendingThunderDelay <= 0.0f)
        {
            if (USoundWave* Thunder = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Harbor_Thunder.SFX_Harbor_Thunder")))
            {
                UGameplayStatics::PlaySound2D(this, Thunder, 0.42f);
            }
        }
    }

    if (SparkArcRemaining > 0.0f && ActiveSparkLightActor)
    {
        SparkArcRemaining = FMath::Max(0.0f, SparkArcRemaining - DeltaSeconds);
        if (APointLight* Arc = Cast<APointLight>(ActiveSparkLightActor.Get()))
        {
            if (UPointLightComponent* PL = Cast<UPointLightComponent>(Arc->GetLightComponent()))
            {
                const float ArcJitter = (SparkArcRemaining > 0.05f)
                    ? (160.0f + 180.0f * FMath::Abs(FMath::Sin(StrobeClock * 31.0f) * FMath::Cos(StrobeClock * 19.0f)))
                    : 0.0f;
                PL->SetIntensity(ArcJitter);
            }
        }
    }

    if (bWarrantRoadblockActive && WarrantSearchlightActor)
    {
        // Sweeping Ashgrove PD Helicopter / Tactical Searchlight cone across the roadblock!
        const float SweepYaw = FMath::Sin(StrobeClock * 0.85f) * 16.0f;
        const float SweepPitch = -56.0f + FMath::Cos(StrobeClock * 0.65f) * 6.0f;
        WarrantSearchlightActor->SetActorRotation(FRotator(SweepPitch, SweepYaw, 0.0f));
    }
}

FString AHydeWorldDirector::ActivateWarrantRoadblock(const FVector& RoadblockCenter, const FString& SuspectName)
{
    UWorld* W = GetWorld();
    if (!W) return TEXT("");
    bWarrantRoadblockActive = true;
    bSuspectInCustody = false;
    WarrantRoadblockOrigin = RoadblockCenter;
    if (!SuspectName.IsEmpty())
    {
        WarrantSuspectName = SuspectName;
    }

    // Angle 2 Ashgrove PD Crown Victoria cruisers into a chevron tactical roadblock with blazing lightbars!
    int32 CruiserIdx = 0;
    for (TActorIterator<AHydeVehicleActor> VIt(W); VIt; ++VIt)
    {
        if (!VIt->IsPoliceVehicle()) continue;
        if (CruiserIdx == 0)
        {
            VIt->SetActorLocationAndRotation(
                FVector(RoadblockCenter.X + 260.0, RoadblockCenter.Y - 195.0, 1.5),
                FRotator(0.0f, 148.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
            VIt->bAutoCruise = false;
            VIt->bHeadlightsOn = true;
            VIt->bEmergencyStrobes = true;
            VIt->SetPursuitActive(false);
            VIt->ToggleEmergencyStrobes(); // Re-engage blazing red/blue lightbars while parked!
            ++CruiserIdx;
        }
        else if (CruiserIdx == 1)
        {
            VIt->SetActorLocationAndRotation(
                FVector(RoadblockCenter.X + 290.0, RoadblockCenter.Y + 215.0, 1.5),
                FRotator(0.0f, -148.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
            VIt->bAutoCruise = false;
            VIt->bHeadlightsOn = true;
            VIt->bEmergencyStrobes = true;
            VIt->SetPursuitActive(false);
            VIt->ToggleEmergencyStrobes();
            ++CruiserIdx;
            break;
        }
    }

    // Spawn volumetric Ashgrove PD Aerial Searchlight cone slicing straight down through coastal mist onto the roadblock!
    if (!WarrantSearchlightActor)
    {
        FActorSpawnParameters SP;
        SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FVector HeliPos(RoadblockCenter.X - 420.0, RoadblockCenter.Y - 80.0, 1480.0);
        if (ASpotLight* HeliSpot = W->SpawnActor<ASpotLight>(ASpotLight::StaticClass(), HeliPos, FRotator(-56.0f, 0.0f, 0.0f), SP))
        {
            if (USpotLightComponent* SL = Cast<USpotLightComponent>(HeliSpot->GetLightComponent()))
            {
                SL->SetMobility(EComponentMobility::Movable);
                SL->SetIntensityUnits(ELightUnits::Lumens);
                SL->SetIntensity(36000.0f);
                SL->SetLightColor(FLinearColor(0.84f, 0.92f, 1.0f));
                SL->SetInnerConeAngle(9.0f);
                SL->SetOuterConeAngle(22.0f);
                SL->SetAttenuationRadius(3400.0f);
                SL->SetVolumetricScatteringIntensity(8.5f);
                SL->SpecularScale = 0.45f;
                SL->SetCastShadows(false);
            }
            WarrantSearchlightActor = HeliSpot;
        }
    }

    return FString::Printf(TEXT("ASHGROVE PD DRAGNET ACTIVE — Tactical Roadblock & Aerial Searchlight Locked on %s!"), *WarrantSuspectName);
}

FString AHydeWorldDirector::CompleteFieldArrest()
{
    bSuspectInCustody = true;
    bBoroughPursuitActive = false;
    return FString::Printf(TEXT("CASE CLOSED — %s Taken into Custody by Precinct 76th Task Force! Press [N] for Redhook Ledger Edition"), *WarrantSuspectName);
}

FString AHydeWorldDirector::TriggerMercerWestBlackout(const FVector& BreakerWorldPos)
{
    UWorld* W = GetWorld();
    if (!W) return TEXT("Mercer Grid #2 offline");
    bMercerWestBlackoutActive = true;

    // Extinguish Mercer Street (Y in [-6200..-4100]) & Ravenhill Park perimeter lamps cleanly without touching editor-only labels!
    int32 Extinguished = 0;
    for (TActorIterator<ASpotLight> It(W); It; ++It)
    {
        const FVector Loc = It->GetActorLocation();
        if (Loc.Y <= -4100.0 && Loc.Y >= -6300.0 && Loc.Z > 450.0)
        {
            if (ULightComponent* LC = It->GetLightComponent())
            {
                LC->SetIntensity(0.0f);
                ++Extinguished;
            }
        }
    }
    for (TActorIterator<APointLight> It(W); It; ++It)
    {
        const FVector Loc = It->GetActorLocation();
        const bool bMercerOrPark = (Loc.Y <= -4100.0 && Loc.Y >= -6300.0 && Loc.Z > 220.0)
                                || (Loc.X >= 4700.0 && Loc.X <= 7600.0 && Loc.Y <= -1200.0 && Loc.Y >= -3600.0 && Loc.Z > 240.0);
        if (bMercerOrPark)
        {
            if (ULightComponent* LC = It->GetLightComponent())
            {
                LC->SetIntensity(LC->Intensity * 0.12f);
                ++Extinguished;
            }
        }
    }
    Activate480VSparkArcAt(BreakerWorldPos, 22.0f);
    return FString::Printf(TEXT("MERCER GRID #2 BLACKOUT — %d West-Borough Lamps & CCTV Nodes Offline (-45%% Witness Sightlines)"), Extinguished);
}

FString AHydeWorldDirector::ActivateBoroughPursuitChase(const FVector& TargetLocation, float TargetYawDeg)
{
    UWorld* W = GetWorld();
    if (!W) return TEXT("");
    bBoroughPursuitActive = true;

    const FRotator ChaseRot(0.0f, TargetYawDeg, 0.0f);
    const FVector Fwd = ChaseRot.Vector();
    const FVector Right = FRotationMatrix(ChaseRot).GetUnitAxis(EAxis::Y);

    int32 Dispatched = 0;
    for (TActorIterator<AHydeVehicleActor> VIt(W); VIt; ++VIt)
    {
        if (!VIt->IsPoliceVehicle() || VIt->IsPlayerDriven()) continue;
        const float BackDist = (Dispatched == 0) ? 740.0f : 1180.0f;
        const float LatOff   = (Dispatched == 0) ? -175.0f : 185.0f;
        const FVector SpawnPos = TargetLocation - Fwd * BackDist + Right * LatOff;
        VIt->SetActorLocationAndRotation(FVector(SpawnPos.X, SpawnPos.Y, 1.5), ChaseRot, false, nullptr, ETeleportType::TeleportPhysics);
        VIt->SetPursuitActive(true, LatOff);
        VIt->ForcePreviewSpeedMPH(34.0f - Dispatched * 3.0f);
        ++Dispatched;
        if (Dispatched >= 2) break;
    }
    return FString::Printf(TEXT("ASHGROVE PD MULTI-BLOCK PURSUIT — %d Interceptors Locking Ashgrove / Vanguard Corridor!"), Dispatched);
}

FString AHydeWorldDirector::GetWeatherPhaseLabel() const
{
    switch (ActiveWeatherPhase)
    {
        case EHydeWeatherPhase::CoastalFog:  return TEXT("COASTAL FOG");
        case EHydeWeatherPhase::PreDawnMist: return TEXT("PRE-DAWN");
        case EHydeWeatherPhase::StormDownpour:
        default:                             return TEXT("RAIN");
    }
}

FString AHydeWorldDirector::GetWeatherClockOverride() const
{
    switch (ActiveWeatherPhase)
    {
        case EHydeWeatherPhase::CoastalFog:  return TEXT("00:15");
        case EHydeWeatherPhase::PreDawnMist: return TEXT("04:30");
        case EHydeWeatherPhase::StormDownpour:
        default:                             return TEXT("21:40");
    }
}

FString AHydeWorldDirector::SetWeatherPhase(EHydeWeatherPhase NewPhase)
{
    ActiveWeatherPhase = NewPhase;
    bDynamicWeatherOverrideActive = true;
    ApplyWeatherPhaseAtmosphere(NewPhase);
    switch (NewPhase)
    {
        case EHydeWeatherPhase::CoastalFog:
            return TEXT("00:15 COASTAL HARBOR FOG — Rain clearing; dense East River volumetric mist lowers witness sightlines (-35%)");
        case EHydeWeatherPhase::PreDawnMist:
            return TEXT("04:30 PRE-DAWN TWILIGHT — Storm cleared over Manhattan Bridge; Ashgrove PD morning shift sweep active!");
        case EHydeWeatherPhase::StormDownpour:
        default:
            OutdoorForensicIntegrity = 0.86f;
            return TEXT("21:40 STORM DOWNPOUR — Heavy coastal rain actively washing out outdoor blood & UV traces!");
    }
}

FString AHydeWorldDirector::CycleWeatherPhase()
{
    const int32 NextIdx = (static_cast<int32>(ActiveWeatherPhase) + 1) % 3;
    return SetWeatherPhase(static_cast<EHydeWeatherPhase>(NextIdx));
}

void AHydeWorldDirector::ApplyWeatherPhaseAtmosphere(EHydeWeatherPhase Phase)
{
    UWorld* W = GetWorld();
    if (!W) return;

    const bool bShowRain = (Phase == EHydeWeatherPhase::StormDownpour);
    for (TActorIterator<AStaticMeshActor> It(W); It; ++It)
    {
        if (UStaticMeshComponent* SMC = It->GetStaticMeshComponent())
        {
            if (UMaterialInterface* Mat0 = SMC->GetMaterial(0))
            {
                if (Mat0->GetName().Contains(TEXT("RainStreaks")))
                {
                    It->SetActorHiddenInGame(!bShowRain);
                }
            }
        }
    }

    for (TActorIterator<AExponentialHeightFog> It(W); It; ++It)
    {
        if (UExponentialHeightFogComponent* Fog = It->GetComponent())
        {
            if (Phase == EHydeWeatherPhase::CoastalFog)
            {
                Fog->SetFogDensity(0.052f);
                Fog->SetFogInscatteringColor(FLinearColor(0.068f, 0.118f, 0.165f, 1.0f));
                Fog->SetVolumetricFogExtinctionScale(2.85f);
                Fog->SetVolumetricFogScatteringDistribution(0.72f);
            }
            else if (Phase == EHydeWeatherPhase::PreDawnMist)
            {
                Fog->SetFogDensity(0.019f);
                Fog->SetFogInscatteringColor(FLinearColor(0.145f, 0.175f, 0.285f, 1.0f));
                Fog->SetVolumetricFogExtinctionScale(1.35f);
                Fog->SetVolumetricFogScatteringDistribution(0.58f);
            }
            else
            {
                Fog->SetFogDensity(0.026f);
                Fog->SetFogInscatteringColor(FLinearColor(0.042f, 0.062f, 0.095f, 1.0f));
                Fog->SetVolumetricFogExtinctionScale(1.55f);
                Fog->SetVolumetricFogScatteringDistribution(0.62f);
            }
            Fog->MarkRenderStateDirty();
        }
    }

    for (TActorIterator<ADirectionalLight> It(W); It; ++It)
    {
        if (UDirectionalLightComponent* DL = Cast<UDirectionalLightComponent>(It->GetLightComponent()))
        {
            if (Phase == EHydeWeatherPhase::CoastalFog)
            {
                DL->SetIntensity(0.30f);
                DL->SetLightColor(FLinearColor(0.46f, 0.68f, 0.86f));
                It->SetActorRotation(FRotator(-34.0f, -45.0f, 0.0f));
            }
            else if (Phase == EHydeWeatherPhase::PreDawnMist)
            {
                DL->SetIntensity(1.35f);
                DL->SetLightColor(FLinearColor(0.64f, 0.72f, 1.0f));
                It->SetActorRotation(FRotator(-14.0f, 18.0f, 0.0f));
            }
            else
            {
                DL->SetIntensity(0.42f);
                DL->SetLightColor(FLinearColor(0.52f, 0.66f, 0.90f));
                It->SetActorRotation(FRotator(-38.0f, -45.0f, 0.0f));
            }
        }
    }

    for (TActorIterator<ASkyLight> It(W); It; ++It)
    {
        if (USkyLightComponent* SL = It->GetLightComponent())
        {
            if (Phase == EHydeWeatherPhase::CoastalFog)
            {
                SL->SetIntensity(0.88f);
                SL->SetLightColor(FLinearColor(0.38f, 0.58f, 0.76f));
            }
            else if (Phase == EHydeWeatherPhase::PreDawnMist)
            {
                SL->SetIntensity(1.55f);
                SL->SetLightColor(FLinearColor(0.56f, 0.66f, 0.96f));
            }
            else
            {
                SL->SetIntensity(1.05f);
                SL->SetLightColor(FLinearColor(0.42f, 0.56f, 0.80f));
            }
        }
    }
}

void AHydeWorldDirector::UpdateCruiserStrobes(float DeltaSeconds)
{
    StrobeClock += DeltaSeconds;
    UWorld* World = GetWorld();
    if (!World) return;

    // Fallback alternating strobe for any legacy static point lights
    const float Phase = FMath::Sin(StrobeClock * 11.0f);
    const float RedIntensity  = (Phase >= 0.0f) ? 620.0f : 90.0f;
    const float BlueIntensity = (Phase <  0.0f) ? 720.0f : 95.0f;

    for (TActorIterator<APointLight> It(World); It; ++It)
    {
        const FString Name = It->GetName();
        if (Name.Contains(TEXT("RedBounce")))
        {
            if (UPointLightComponent* PL = Cast<UPointLightComponent>(It->GetLightComponent()))
            {
                PL->SetIntensity(RedIntensity);
            }
        }
        else if (Name.Contains(TEXT("BlueBounce")))
        {
            if (UPointLightComponent* PL = Cast<UPointLightComponent>(It->GetLightComponent()))
            {
                PL->SetIntensity(BlueIntensity);
            }
        }
    }
}

void AHydeWorldDirector::SyncWorldEntities(float DeltaSeconds)
{
    UGameInstance* GI = GetGameInstance();
    UWorld* World = GetWorld();
    if (!GI || !World)
    {
        return;
    }

    UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>();
    if (!Sim)
    {
        return;
    }

    const hyde::HydeWorld& Raw = Sim->GetRawWorld();

    // 1. Live atmosphere, rain-calibrated fog & district power blackout streetlamp control!
    //    (Preserves rich moody 0.025..0.029 coastal-noir mist instead of flattening to 0.0075!)
    const int32 HourNow = static_cast<int32>((Raw.Now() / hyde::kSecondsPerHour) % 24);
    const int32 WeatherNow = static_cast<int32>(Raw.Weather());
    const int32 HeatNow = static_cast<int32>(Raw.Police().heat);
    if (HourNow != LastReportedHour || WeatherNow != LastReportedWeather || HeatNow != LastReportedHeat)
    {
        LastReportedHour = HourNow;
        LastReportedWeather = WeatherNow;
        LastReportedHeat = HeatNow;
        OnAtmosphereUpdated(HourNow, WeatherNow, HeatNow);

        if (!bDynamicWeatherOverrideActive)
        {
            // Weather enum: 0=Clear/Overcast, 1=Rain, 2=HeavyStorm, 3=Fog
            const float TargetFog = (WeatherNow == 2) ? 0.030f
                                  : (WeatherNow == 3) ? 0.032f
                                  : (WeatherNow == 1) ? 0.026f : 0.022f;
            for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
            {
                if (UExponentialHeightFogComponent* FogComp = It->GetComponent())
                {
                    FogComp->SetFogDensity(TargetFog);
                }
            }
        }
    }

    const bool bCorlissBlackout = Sim->IsDistrictBlackedOut(0);
    if (bCorlissBlackout != bLastCorlissBlackout)
    {
        bLastCorlissBlackout = bCorlissBlackout;
        for (TActorIterator<ASpotLight> It(World); It; ++It)
        {
            if (It->GetActorLocation().X < 2500.0)
            {
                if (USpotLightComponent* Comp = Cast<USpotLightComponent>(It->GetLightComponent()))
                {
                    Comp->SetIntensityUnits(ELightUnits::Lumens);
                    Comp->SetIntensity(bCorlissBlackout ? 0.0f : 1750.0f);
                }
            }
        }
    }

    // 2. Sync Diverse Adult Male & Female MetaHuman Residents + Ashgrove PD Officers along wet Redhook sidewalks!
    const float SafeDt = FMath::Max(0.01f, DeltaSeconds);
    for (const FHydeResidentView& Res : Sim->GetResidentSnapshots())
    {
        const bool bHiddenState = (Res.StateRaw >= 3 && Res.StateRaw <= 6);
        const bool bHeroKeepout = (Res.LocationUE.X > -550.0 && Res.LocationUE.X < 2500.0 && FMath::Abs(Res.LocationUE.Y) < 1200.0);
        const bool bSalsAlleyKeepout = (Res.LocationUE.Y < -3400.0);
        const bool bOnSidewalk = (FMath::Abs(Res.LocationUE.Y) >= 680.0 && FMath::Abs(Res.LocationUE.Y) <= 1040.0 && Res.LocationUE.X >= -3400.0 && Res.LocationUE.X <= 10500.0);
        const bool bVisibleOnMap = !bHiddenState && bOnSidewalk && !bHeroKeepout && !bSalsAlleyKeepout;

        TObjectPtr<AActor>* Found = SpawnedResidents.Find(Res.ActorId);
        AActor* Actor = Found ? Found->Get() : nullptr;

        if (!Actor && bVisibleOnMap)
        {
            TSubclassOf<AActor> ClassToSpawn = Res.bIsPolice ? PoliceOfficerActorClass : ResidentActorClass;
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            const FVector SpawnLoc(Res.LocationUE.X, Res.LocationUE.Y, FMath::Abs(Res.LocationUE.Y) >= 820.0 ? 18.0 : 0.0);

            if (ClassToSpawn)
            {
                Actor = World->SpawnActor<AActor>(ClassToSpawn, SpawnLoc, FRotator(0.0f, Res.YawDegreesUE, 0.0f), Params);
            }
            else if (AHydeMetaHumanActor* MH = World->SpawnActor<AHydeMetaHumanActor>(AHydeMetaHumanActor::StaticClass(), SpawnLoc, FRotator(0.0f, Res.YawDegreesUE, 0.0f), Params))
            {
                if (Res.bIsPolice)
                {
                    MH->Stance = EHydeCharacterStance::OfficerInterview;
                    MH->ConfigureWardrobe(EHydeWardrobePreset::AshgrovePD, 1);
                }
                else
                {
                    const int32 Variant = FMath::Abs(Res.ActorId) % 3;
                    const EHydeWardrobePreset Preset = (Variant == 0)
                        ? EHydeWardrobePreset::CivilianOlive
                        : (Variant == 1 ? EHydeWardrobePreset::CivilianSlate : EHydeWardrobePreset::CivilianChestnut);
                    // Adult Male (2..4) AND Adult Female (5..7) pedestrians with umbrellas & phone stances!
                    const int32 PedIdentity = 2 + (FMath::Abs(Res.ActorId) % 6);
                    MH->bHoldUmbrella = (FMath::Abs(Res.ActorId) % 2 == 0);
                    MH->Stance = MH->bHoldUmbrella
                        ? EHydeCharacterStance::UmbrellaStroll
                        : ((FMath::Abs(Res.ActorId) % 3 == 0) ? EHydeCharacterStance::PhoneTalk : EHydeCharacterStance::RelaxedIdle);
                    MH->ConfigureWardrobe(Preset, PedIdentity);
                }
                MH->SetAnimationOffset(FMath::Frac(Res.ActorId * 0.37f));
                Actor = MH;
            }
            if (Actor)
            {
                SpawnedResidents.Add(Res.ActorId, Actor);
                LastResidentLocations.Add(Res.ActorId, SpawnLoc);
            }
        }

        if (Actor)
        {
            if (AHydeMetaHumanActor* MH = Cast<AHydeMetaHumanActor>(Actor))
            {
                // Live UE gameplay interactions (noir chat, hostage shield, takedown, 911 witness) own this NPC!
                if (MH->GetAiState() != EHydeNpcAiState::Routine || MH->IsHostageShield())
                {
                    continue;
                }
            }
            Actor->SetActorHiddenInGame(!bVisibleOnMap);
            if (bVisibleOnMap)
            {
                const FVector GroundLoc(Res.LocationUE.X, Res.LocationUE.Y, FMath::Abs(Res.LocationUE.Y) >= 820.0 ? 18.0 : 0.0);
                const FRotator TargetRot = (Res.StateRaw == 2)
                    ? FRotator(90.0f, Res.YawDegreesUE, 0.0f)
                    : FRotator(0.0f, Res.YawDegreesUE, 0.0f);
                const FRotator SmoothRot = FMath::RInterpTo(Actor->GetActorRotation(), TargetRot, SafeDt, 7.5f);
                Actor->SetActorLocationAndRotation(GroundLoc, SmoothRot);

                if (AHydeMetaHumanActor* MH = Cast<AHydeMetaHumanActor>(Actor))
                {
                    const FVector PrevLoc = LastResidentLocations.FindRef(Res.ActorId);
                    const float MoveSpeed = FVector::Dist2D(PrevLoc, GroundLoc) / SafeDt;
                    const bool bMoving = (Res.StateRaw != 2 && MoveSpeed > 16.0f);
                    MH->SetWalkingState(bMoving);
                    MH->SetWalkSpeedRatio(MoveSpeed);
                    LastResidentLocations.Add(Res.ActorId, GroundLoc);
                }
            }
        }

        if (Res.StateRaw == 2 && CrimeScenePerimeterClass && !SpawnedCrimeScenes.Contains(Res.ActorId))
        {
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            if (AActor* TapeActor = World->SpawnActor<AActor>(CrimeScenePerimeterClass, Res.LocationUE, FRotator::ZeroRotator, Params))
            {
                SpawnedCrimeScenes.Add(Res.ActorId, TapeActor);
            }
        }
    }

    // 3. Sync High-Detail Multi-Part AHydeVehicleActor Traffic, NYC Cabs & Patrol Cruisers (Spinning/Steerable Wheels!)
    for (const FHydeVehicleView& Veh : Sim->GetVehicleSnapshots())
    {
        TObjectPtr<AActor>* Found = SpawnedVehicles.Find(Veh.VehicleId);
        AActor* Actor = Found ? Found->Get() : nullptr;

        const bool bVehKeepout = (Veh.LocationUE.X > -550.0 && Veh.LocationUE.X < 2600.0 && !Veh.bOccupiedByPlayer) || (Veh.LocationUE.Y < -5200.0);
        const bool bOnCorlissRoad = (FMath::Abs(Veh.LocationUE.Y) <= 520.0 && Veh.LocationUE.X >= -3000.0 && Veh.LocationUE.X <= 10200.0);
        const bool bOnAshgroveBlvd = (Veh.LocationUE.X >= 3720.0 && Veh.LocationUE.X <= 4480.0 && FMath::Abs(Veh.LocationUE.Y) <= 4600.0);
        const bool bOnRoad = (bOnCorlissRoad || bOnAshgroveBlvd) && !bVehKeepout;

        if (!Actor && bOnRoad)
        {
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            const FVector RoadLoc(Veh.LocationUE.X, Veh.LocationUE.Y, 1.5);

            if (AHydeVehicleActor* HV = World->SpawnActor<AHydeVehicleActor>(AHydeVehicleActor::StaticClass(), RoadLoc, FRotator(0.0f, Veh.YawDegreesUE, 0.0f), Params))
            {
                EHydeVehicleStyle Style = EHydeVehicleStyle::NoirSedanCharcoal;
                if (Veh.bIsPolice)
                {
                    Style = (Veh.VehicleId % 2 == 0) ? EHydeVehicleStyle::AshgrovePatrolDark : EHydeVehicleStyle::AshgrovePatrolWhite;
                }
                else
                {
                    static const EHydeVehicleStyle CivFleet[] = {
                        EHydeVehicleStyle::BrooklynYellowCab,
                        EHydeVehicleStyle::NoirSedanCharcoal,
                        EHydeVehicleStyle::NoirSedanMidnight,
                        EHydeVehicleStyle::LuxuryDarkSedan,
                        EHydeVehicleStyle::ForensicVan,
                    };
                    Style = CivFleet[FMath::Abs(Veh.VehicleId) % UE_ARRAY_COUNT(CivFleet)];
                }
                HV->ConfigureVehicle(Style, true, Veh.bIsPolice);
                Actor = HV;
                SpawnedVehicles.Add(Veh.VehicleId, Actor);
                LastVehicleLocations.Add(Veh.VehicleId, RoadLoc);
                LastVehicleSpeeds.Add(Veh.VehicleId, 0.0f);
                LastVehicleYaws.Add(Veh.VehicleId, Veh.YawDegreesUE);
            }
        }

        if (Actor)
        {
            Actor->SetActorHiddenInGame(!bOnRoad);
            if (bOnRoad)
            {
                const FVector RoadLoc(Veh.LocationUE.X, Veh.LocationUE.Y, 1.5);
                const FVector PrevLoc = LastVehicleLocations.FindRef(Veh.VehicleId);
                const float PrevSpd   = LastVehicleSpeeds.FindRef(Veh.VehicleId);
                const float PrevYaw   = LastVehicleYaws.FindRef(Veh.VehicleId);

                const FVector Delta = RoadLoc - PrevLoc;
                const FVector Fwd = FRotator(0.0f, Veh.YawDegreesUE, 0.0f).Vector();
                const float SignedSpeed = FVector::DotProduct(Delta, Fwd) / SafeDt;
                const float Accel = (SignedSpeed - PrevSpd) / SafeDt;
                const float YawRateDeg = FMath::FindDeltaAngleDegrees(PrevYaw, Veh.YawDegreesUE) / SafeDt;
                const float SteerAngle = FMath::Clamp(YawRateDeg * 0.45f, -32.0f, 32.0f);

                Actor->SetActorLocationAndRotation(RoadLoc, FRotator(0.0f, Veh.YawDegreesUE, 0.0f));
                if (AHydeVehicleActor* HV = Cast<AHydeVehicleActor>(Actor))
                {
                    HV->ApplyMotionKinematics(SignedSpeed, SteerAngle, Accel, SafeDt);
                }
                LastVehicleLocations.Add(Veh.VehicleId, RoadLoc);
                LastVehicleSpeeds.Add(Veh.VehicleId, SignedSpeed);
                LastVehicleYaws.Add(Veh.VehicleId, Veh.YawDegreesUE);
            }
        }
    }

    // 4. Spawn Persistent Candlelight Memorial Shrines for Discovered Murders
    for (const hyde::MemorialShrine& Mem : Raw.Memorials())
    {
        if (!SpawnedMemorials.Contains(Mem.id))
        {
            const FVector LocUE = UHydeSimSubsystem::HydeMetersToUE(Mem.pos) + FVector(0.0, 0.0, 48.0);
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            if (APointLight* Candle = World->SpawnActor<APointLight>(APointLight::StaticClass(), LocUE, FRotator::ZeroRotator, Params))
            {
                if (UPointLightComponent* PL = Cast<UPointLightComponent>(Candle->GetLightComponent()))
                {
                    PL->SetMobility(EComponentMobility::Movable);
                    PL->SetIntensityUnits(ELightUnits::Lumens);
                    PL->SetIntensity(180.0f);
                    PL->SetCastShadows(false);
                    PL->SetLightColor(FLinearColor(1.0f, 0.60f, 0.16f));
                    PL->SetAttenuationRadius(480.0f);
                }
                SpawnedMemorials.Add(Mem.id, Candle);
            }
        }
    }

    // 5. Sync Forensic Blood & Luminol Decals
    if (EvidenceDecalClass)
    {
        for (const FHydeEvidenceView& Ev : Sim->GetEvidenceSnapshots())
        {
            if (!SpawnedEvidence.Contains(Ev.EvidenceId))
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                if (AActor* DecalActor = World->SpawnActor<AActor>(EvidenceDecalClass, Ev.LocationUE, FRotator::ZeroRotator, Params))
                {
                    SpawnedEvidence.Add(Ev.EvidenceId, DecalActor);
                }
            }
        }
    }

    // 6. Pass V50: Evaluate Adaptive 4-State Noir Audio Mood & Rain Acoustic Surface Layer!
    FVector AudioRefLoc = Sim->GetPlayerLocationUE();
    bool bStealthOrRoof = false;
    bool bDreadState = (Raw.Police().heat >= hyde::HeatLevel::Lockdown || Raw.IsStrikeImminent());
    if (APlayerController* PC = World->GetFirstPlayerController())
    {
        if (APawn* P = PC->GetPawn())
        {
            AudioRefLoc = P->GetActorLocation();
            bStealthOrRoof = (AudioRefLoc.Z > 850.0 || Raw.Player().sneaking);
            if (Raw.Metabolism().phase == hyde::SerumPhase::ApexHyde || Raw.Player().bloodyClothing)
            {
                bDreadState = true;
            }
        }
    }
    UpdateAdaptiveAudioDirector(AudioRefLoc, bBoroughPursuitActive || bWarrantRoadblockActive, bStealthOrRoof, bDreadState);
}

void AHydeWorldDirector::UpdateAdaptiveAudioDirector(const FVector& PlayerLocUE, bool bPursuit, bool bStealthOrElevated, bool bDreadTrigger)
{
    const bool bInInterior = (PlayerLocUE.Y < -10000.0) ||
                             (PlayerLocUE.X >= 3420.0 && PlayerLocUE.X <= 4780.0 && PlayerLocUE.Y >= 6220.0 && PlayerLocUE.Y <= 7400.0) ||
                             (PlayerLocUE.X >= 820.0  && PlayerLocUE.X <= 2080.0 && PlayerLocUE.Y >= -6760.0 && PlayerLocUE.Y <= -5640.0);
    const bool bUnderAwning = !bInInterior &&
                              ((FMath::Abs(PlayerLocUE.Y) > 740.0 && FMath::Abs(PlayerLocUE.Y) < 980.0) ||
                               (PlayerLocUE.X <= -4420.0 && PlayerLocUE.Y <= -1200.0 && PlayerLocUE.Y >= -1900.0));

    const EHydeRainSurface NextSurface = bInInterior ? EHydeRainSurface::InteriorMuffled
                                       : (bUnderAwning ? EHydeRainSurface::AwningMetal : EHydeRainSurface::OpenStreet);
    const EHydeAudioMood NextMood = bPursuit ? EHydeAudioMood::Pursuit
                                  : (bDreadTrigger ? EHydeAudioMood::Dread
                                  : (bStealthOrElevated ? EHydeAudioMood::Stalk : EHydeAudioMood::Calm));

    if (NextMood != ActiveAudioMood || NextSurface != ActiveRainSurface)
    {
        ActiveAudioMood = NextMood;
        ActiveRainSurface = NextSurface;
        OnAdaptiveAudioStateChanged(ActiveAudioMood, ActiveRainSurface);
    }
    if (NoirAudioSynth)
    {
        float HeartBpm = 72.0f;
        if (UGameInstance* GI = GetGameInstance())
        {
            if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
            {
                HeartBpm = Sim->GetHeartbeatBpm();
            }
        }
        NoirAudioSynth->SetAudioState(ActiveAudioMood, ActiveRainSurface, HeartBpm);
    }
}

void AHydeWorldDirector::TriggerProceduralFoleyCue(EHydeFoleyCue Cue)
{
    if (NoirAudioSynth)
    {
        NoirAudioSynth->TriggerFoley(Cue);
    }
    switch (Cue)
    {
        case EHydeFoleyCue::TakedownImpact: LastFoleyCueLabel = TEXT("Foley: Takedown Impact"); break;
        case EHydeFoleyCue::GarrotePull:    LastFoleyCueLabel = TEXT("Foley: Taut Garrote Wire"); break;
        case EHydeFoleyCue::UVScannerHum:   LastFoleyCueLabel = TEXT("Foley: 395nm UV Hum"); break;
        case EHydeFoleyCue::VHSDeckClunk:   LastFoleyCueLabel = TEXT("Foley: Bodega VHS Clunk"); break;
        case EHydeFoleyCue::RainThunder:    LastFoleyCueLabel = TEXT("Foley: Coastal Thunder"); break;
    }
}

FString AHydeWorldDirector::GetAudioMoodLabel() const
{
    switch (ActiveAudioMood)
    {
        case EHydeAudioMood::Calm:    return TEXT("CALM");
        case EHydeAudioMood::Stalk:   return TEXT("STALK");
        case EHydeAudioMood::Pursuit: return TEXT("PURSUIT");
        case EHydeAudioMood::Dread:   return TEXT("DREAD");
    }
    return TEXT("CALM");
}

FString AHydeWorldDirector::GetRainSurfaceLabel() const
{
    switch (ActiveRainSurface)
    {
        case EHydeRainSurface::OpenStreet:      return TEXT("STREET RAIN");
        case EHydeRainSurface::AwningMetal:     return TEXT("AWNING RAIN");
        case EHydeRainSurface::InteriorMuffled: return TEXT("INTERIOR MUFFLED");
    }
    return TEXT("STREET RAIN");
}
