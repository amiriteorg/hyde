#include "HydeVehicleActor.h"
#include "HydeMetaHumanActor.h"
#include "HydePhysicsPropActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"

namespace
{
struct FVehicleMeshSpec
{
    const TCHAR* Folder;
    const TCHAR* Tag;
    const TCHAR* PaintMatPath;
    const TCHAR* FriendlyName;
    bool bIsPolice;
    bool bWhiteLivery;
};

FVehicleMeshSpec GetVehicleSpec(EHydeVehicleStyle Style)
{
    switch (Style)
    {
        case EHydeVehicleStyle::AshgrovePatrolDark:
            return {
                TEXT("vehicle13_Car"), TEXT("vehCar_vehicle13"),
                TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_PoliceNavy.M_AAA_VehiclePaint_PoliceNavy"),
                TEXT("Ashgrove PD Interceptor"), true, false
            };
        case EHydeVehicleStyle::AshgrovePatrolWhite:
            return {
                TEXT("vehicle13_Car"), TEXT("vehCar_vehicle13"),
                TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_PoliceWhite.M_AAA_VehiclePaint_PoliceWhite"),
                TEXT("Redhook PD Cruiser"), true, true
            };
        case EHydeVehicleStyle::BrooklynYellowCab:
            return {
                TEXT("vehicle03_Car"), TEXT("vehCar_vehicle03"),
                TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_TaxiYellow.M_AAA_VehiclePaint_TaxiYellow"),
                TEXT("Brooklyn Yellow Cab"), false, false
            };
        case EHydeVehicleStyle::NoirSedanMidnight:
            return {
                TEXT("vehicle05_Car"), TEXT("vehCar_vehicle05"),
                TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_MidnightGreen.M_AAA_VehiclePaint_MidnightGreen"),
                TEXT("Midnight Sedan"), false, false
            };
        case EHydeVehicleStyle::LuxuryDarkSedan:
            return {
                TEXT("vehicle07_Car"), TEXT("vehCar_vehicle07"),
                TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_NoirCharcoal.M_AAA_VehiclePaint_NoirCharcoal"),
                TEXT("Obsidian Executive Sedan"), false, false
            };
        case EHydeVehicleStyle::ForensicVan:
            return {
                TEXT("vehicle09_Van"), TEXT("vehVan_vehicle09"),
                TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_PoliceNavy.M_AAA_VehiclePaint_PoliceNavy"),
                TEXT("Forensic CSU Van"), false, false
            };
        case EHydeVehicleStyle::NoirSedanCharcoal:
        default:
            return {
                TEXT("vehicle06_Car"), TEXT("vehCar_vehicle06"),
                TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehiclePaint_NoirCharcoal.M_AAA_VehiclePaint_NoirCharcoal"),
                TEXT("Charcoal Coupe"), false, false
            };
    }
}
} // namespace

AHydeVehicleActor::AHydeVehicleActor()
{
    PrimaryActorTick.bCanEverTick = true;

    RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
    SetRootComponent(RootScene);

    BodyPivot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyPivot"));
    BodyPivot->SetupAttachment(RootScene);

    // First-Person Rainy Windshield / Over-Hood Cockpit Camera ([V] while driving!)
    CockpitCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("CockpitCamera"));
    CockpitCamera->SetupAttachment(BodyPivot);
    CockpitCamera->SetRelativeLocation(FVector(72.0f, -30.0f, 130.0f));
    CockpitCamera->SetRelativeRotation(FRotator(-3.2f, 0.0f, 0.0f));
    CockpitCamera->SetFieldOfView(68.0f);

    ChassisMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ChassisMesh"));
    ChassisMesh->SetupAttachment(BodyPivot);
    ChassisMesh->SetCastShadow(true);
    ChassisMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    GlassMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GlassMesh"));
    GlassMesh->SetupAttachment(BodyPivot);
    GlassMesh->SetCastShadow(false);
    GlassMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    LightbarRedPod = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LightbarRedPod"));
    LightbarRedPod->SetupAttachment(BodyPivot);
    LightbarRedPod->SetCastShadow(false);
    LightbarRedPod->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LightbarRedPod->SetVisibility(false);

    LightbarBluePod = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LightbarBluePod"));
    LightbarBluePod->SetupAttachment(BodyPivot);
    LightbarBluePod->SetCastShadow(false);
    LightbarBluePod->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LightbarBluePod->SetVisibility(false);

    HeadlightBulbL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadlightBulbL"));
    HeadlightBulbL->SetupAttachment(BodyPivot);
    HeadlightBulbL->SetCastShadow(false);
    HeadlightBulbL->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    HeadlightBulbR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadlightBulbR"));
    HeadlightBulbR->SetupAttachment(BodyPivot);
    HeadlightBulbR->SetCastShadow(false);
    HeadlightBulbR->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    LiveryStripeL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LiveryStripeL"));
    LiveryStripeL->SetupAttachment(BodyPivot);
    LiveryStripeL->SetCastShadow(false);
    LiveryStripeL->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LiveryStripeL->SetVisibility(false);

    LiveryStripeR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LiveryStripeR"));
    LiveryStripeR->SetupAttachment(BodyPivot);
    LiveryStripeR->SetCastShadow(false);
    LiveryStripeR->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LiveryStripeR->SetVisibility(false);

    auto MakeWheel = [this](const TCHAR* PivotName, const TCHAR* MeshName,
                            TObjectPtr<USceneComponent>& OutPivot, TObjectPtr<UStaticMeshComponent>& OutMesh)
    {
        OutPivot = CreateDefaultSubobject<USceneComponent>(PivotName);
        OutPivot->SetupAttachment(RootScene);
        OutMesh = CreateDefaultSubobject<UStaticMeshComponent>(MeshName);
        OutMesh->SetupAttachment(OutPivot);
        OutMesh->SetCastShadow(false);
        OutMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    };
    MakeWheel(TEXT("WheelPivotFL"), TEXT("WheelMeshFL"), WheelPivotFL, WheelMeshFL);
    MakeWheel(TEXT("WheelPivotFR"), TEXT("WheelMeshFR"), WheelPivotFR, WheelMeshFR);
    MakeWheel(TEXT("WheelPivotRL"), TEXT("WheelMeshRL"), WheelPivotRL, WheelMeshRL);
    MakeWheel(TEXT("WheelPivotRR"), TEXT("WheelMeshRR"), WheelPivotRR, WheelMeshRR);

    HeadlightSpotL = CreateDefaultSubobject<USpotLightComponent>(TEXT("HeadlightSpotL"));
    HeadlightSpotL->SetupAttachment(BodyPivot);
    HeadlightSpotL->SetMobility(EComponentMobility::Movable);
    HeadlightSpotL->SetIntensityUnits(ELightUnits::Lumens);
    HeadlightSpotL->SetLightColor(FLinearColor(1.0f, 0.84f, 0.56f));
    HeadlightSpotL->SetInnerConeAngle(15.0f);
    HeadlightSpotL->SetOuterConeAngle(42.0f);
    HeadlightSpotL->SetAttenuationRadius(2100.0f);
    HeadlightSpotL->SetVolumetricScatteringIntensity(1.8f);
    HeadlightSpotL->SpecularScale = 0.16f;
    HeadlightSpotL->SetCastShadows(false);
    HeadlightSpotL->MaxDrawDistance = 7200.0f;
    HeadlightSpotL->MaxDistanceFadeRange = 1400.0f;

    HeadlightSpotR = CreateDefaultSubobject<USpotLightComponent>(TEXT("HeadlightSpotR"));
    HeadlightSpotR->SetupAttachment(BodyPivot);
    HeadlightSpotR->SetMobility(EComponentMobility::Movable);
    HeadlightSpotR->SetIntensityUnits(ELightUnits::Lumens);
    HeadlightSpotR->SetLightColor(FLinearColor(1.0f, 0.84f, 0.56f));
    HeadlightSpotR->SetInnerConeAngle(15.0f);
    HeadlightSpotR->SetOuterConeAngle(42.0f);
    HeadlightSpotR->SetAttenuationRadius(2100.0f);
    HeadlightSpotR->SetVolumetricScatteringIntensity(1.8f);
    HeadlightSpotR->SpecularScale = 0.16f;
    HeadlightSpotR->SetCastShadows(false);
    HeadlightSpotR->MaxDrawDistance = 7200.0f;
    HeadlightSpotR->MaxDistanceFadeRange = 1400.0f;

    TaillightGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("TaillightGlow"));
    TaillightGlow->SetupAttachment(BodyPivot);
    TaillightGlow->SetMobility(EComponentMobility::Movable);
    TaillightGlow->SetIntensityUnits(ELightUnits::Lumens);
    TaillightGlow->SetLightColor(FLinearColor(1.0f, 0.08f, 0.05f));
    TaillightGlow->SetAttenuationRadius(680.0f);
    TaillightGlow->SetSourceRadius(22.0f);
    TaillightGlow->SpecularScale = 0.65f;
    TaillightGlow->SetCastShadows(false);
    TaillightGlow->MaxDrawDistance = 4800.0f;
    TaillightGlow->MaxDistanceFadeRange = 950.0f;

    RedStrobeSpot = CreateDefaultSubobject<USpotLightComponent>(TEXT("RedStrobeSpot"));
    RedStrobeSpot->SetupAttachment(BodyPivot);
    RedStrobeSpot->SetMobility(EComponentMobility::Movable);
    RedStrobeSpot->SetIntensityUnits(ELightUnits::Lumens);
    RedStrobeSpot->SetLightColor(FLinearColor(1.0f, 0.09f, 0.08f));
    RedStrobeSpot->SetInnerConeAngle(18.0f);
    RedStrobeSpot->SetOuterConeAngle(52.0f);
    RedStrobeSpot->SetAttenuationRadius(1550.0f);
    RedStrobeSpot->SetVolumetricScatteringIntensity(4.2f);
    RedStrobeSpot->SetCastShadows(false);
    RedStrobeSpot->MaxDrawDistance = 7800.0f;
    RedStrobeSpot->MaxDistanceFadeRange = 1400.0f;

    BlueStrobeSpot = CreateDefaultSubobject<USpotLightComponent>(TEXT("BlueStrobeSpot"));
    BlueStrobeSpot->SetupAttachment(BodyPivot);
    BlueStrobeSpot->SetMobility(EComponentMobility::Movable);
    BlueStrobeSpot->SetIntensityUnits(ELightUnits::Lumens);
    BlueStrobeSpot->SetLightColor(FLinearColor(0.12f, 0.38f, 1.0f));
    BlueStrobeSpot->SetInnerConeAngle(18.0f);
    BlueStrobeSpot->SetOuterConeAngle(52.0f);
    BlueStrobeSpot->SetAttenuationRadius(1550.0f);
    BlueStrobeSpot->SetVolumetricScatteringIntensity(4.2f);
    BlueStrobeSpot->SetCastShadows(false);
    BlueStrobeSpot->MaxDrawDistance = 7800.0f;
    BlueStrobeSpot->MaxDistanceFadeRange = 1400.0f;

    RedBounceLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RedBounceLight"));
    RedBounceLight->SetupAttachment(BodyPivot);
    RedBounceLight->SetMobility(EComponentMobility::Movable);
    RedBounceLight->SetIntensityUnits(ELightUnits::Lumens);
    RedBounceLight->SetLightColor(FLinearColor(1.0f, 0.10f, 0.09f));
    RedBounceLight->SetAttenuationRadius(1250.0f);
    RedBounceLight->SetSourceRadius(16.0f);
    RedBounceLight->SetCastShadows(false);
    RedBounceLight->MaxDrawDistance = 6800.0f;
    RedBounceLight->MaxDistanceFadeRange = 1200.0f;

    BlueBounceLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BlueBounceLight"));
    BlueBounceLight->SetupAttachment(BodyPivot);
    BlueBounceLight->SetMobility(EComponentMobility::Movable);
    BlueBounceLight->SetIntensityUnits(ELightUnits::Lumens);
    BlueBounceLight->SetLightColor(FLinearColor(0.14f, 0.42f, 1.0f));
    BlueBounceLight->SetAttenuationRadius(1250.0f);
    BlueBounceLight->SetSourceRadius(16.0f);
    BlueBounceLight->SetCastShadows(false);
    BlueBounceLight->MaxDrawDistance = 6800.0f;
    BlueBounceLight->MaxDistanceFadeRange = 1200.0f;

    EngineAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("EngineAudioComp"));
    EngineAudioComp->SetupAttachment(BodyPivot);
    EngineAudioComp->bAutoActivate = false;

    SirenAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("SirenAudioComp"));
    SirenAudioComp->SetupAttachment(BodyPivot);
    SirenAudioComp->bAutoActivate = false;
}

void AHydeVehicleActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RebuildVehicleAssembly();
}

void AHydeVehicleActor::BeginPlay()
{
    Super::BeginPlay();
    RebuildVehicleAssembly();
}

void AHydeVehicleActor::ConfigureVehicle(EHydeVehicleStyle InStyle, bool bInHeadlightsOn, bool bInEmergencyStrobes)
{
    VehicleStyle = InStyle;
    bHeadlightsOn = bInHeadlightsOn;
    bEmergencyStrobes = bInEmergencyStrobes;
    RebuildVehicleAssembly();
}

bool AHydeVehicleActor::IsPoliceVehicle() const
{
    return GetVehicleSpec(VehicleStyle).bIsPolice;
}

FString AHydeVehicleActor::GetDisplayName() const
{
    return GetVehicleSpec(VehicleStyle).FriendlyName;
}

int32 AHydeVehicleActor::GetCurrentGear() const
{
    if (CurrentSpeedCmPerSec < -20.0f) return -1; // Reverse
    const float Mph = GetSpeedMPH();
    if (Mph < 1.5f)  return 0;  // Park/Neutral
    if (Mph < 14.0f) return 1;
    if (Mph < 26.0f) return 2;
    if (Mph < 38.0f) return 3;
    return 4;
}

FVector AHydeVehicleActor::GetDriverExitLocation() const
{
    return GetActorLocation() - GetActorRightVector() * 175.0f + FVector(0.0f, 0.0f, 94.0f);
}

void AHydeVehicleActor::SetPursuitActive(bool bInPursuit, float InLateralOffsetCm)
{
    if (!IsPoliceVehicle()) return;
    bPursuitActive = bInPursuit;
    PursuitLateralOffsetCm = InLateralOffsetCm;
    if (bPursuitActive)
    {
        bAutoCruise = false;
        bHeadlightsOn = true;
        bEmergencyStrobes = true;
        RefreshHeadlightAndStrobeVisibility();
        if (SirenAudioComp && !SirenAudioComp->IsPlaying())
        {
            if (USoundWave* Siren = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Police_Siren.SFX_Police_Siren")))
            {
                SirenAudioComp->SetSound(Siren);
                SirenAudioComp->SetVolumeMultiplier(0.32f);
                SirenAudioComp->Play();
            }
        }
    }
    else
    {
        bEmergencyStrobes = false;
        bPreviewSpeedHold = false;
        RefreshHeadlightAndStrobeVisibility();
        if (SirenAudioComp && SirenAudioComp->IsPlaying())
        {
            SirenAudioComp->Stop();
        }
    }
}

bool AHydeVehicleActor::StashBodyInTrunk(const FString& VictimDisplayName)
{
    if (bHasBodyInTrunk) return false;
    bHasBodyInTrunk = true;
    TrunkVictimName = VictimDisplayName;
    return true;
}

FString AHydeVehicleActor::RetrieveBodyFromTrunk()
{
    if (!bHasBodyInTrunk) return TEXT("");
    const FString Out = TrunkVictimName;
    bHasBodyInTrunk = false;
    TrunkVictimName.Reset();
    return Out;
}

FVector AHydeVehicleActor::GetTrunkWorldLocation() const
{
    return GetActorLocation() - GetActorForwardVector() * 235.0f + FVector(0.0f, 0.0f, 65.0f);
}

void AHydeVehicleActor::ForcePreviewSpeedMPH(float TargetMph)
{
    CurrentSpeedCmPerSec = FMath::Max(0.0f, TargetMph) / 0.0223694f;
    bPreviewSpeedHold = (TargetMph > 1.0f);
    bDriftActive = false;
    ApplyMotionKinematics(CurrentSpeedCmPerSec, 0.0f, 0.0f, 0.016f);
}

void AHydeVehicleActor::ForcePreviewDrift(float TargetMph, float SteerDeg)
{
    CurrentSpeedCmPerSec = FMath::Max(0.0f, TargetMph) / 0.0223694f;
    CurrentSteerDeg = FMath::Clamp(SteerDeg, -32.0f, 32.0f);
    bPreviewSpeedHold = (TargetMph > 1.0f);
    bDriftActive = true;
    ApplyMotionKinematics(CurrentSpeedCmPerSec, CurrentSteerDeg, -180.0f, 0.05f);
    if (TaillightGlow)
    {
        TaillightGlow->SetVisibility(true);
        TaillightGlow->SetIntensity(780.0f);
    }
}

void AHydeVehicleActor::SetPlayerDriving(bool bInPlayerDriven)
{
    if (bInPlayerDriven && !bPlayerDriven)
    {
        bWasAutoCruiseBeforeDrive = bAutoCruise;
        bAutoCruise = false;
        bPlayerDriven = true;
        bEngineIdling = true;
        bHeadlightsOn = true;
        RefreshHeadlightAndStrobeVisibility();
        if (EngineAudioComp)
        {
            if (USoundWave* V8 = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Vehicle_V8Idle.SFX_Vehicle_V8Idle")))
            {
                EngineAudioComp->SetSound(V8);
                EngineAudioComp->SetVolumeMultiplier(0.42f);
                EngineAudioComp->SetPitchMultiplier(0.85f);
                EngineAudioComp->Play();
            }
        }
    }
    else if (!bInPlayerDriven && bPlayerDriven)
    {
        bPlayerDriven = false;
        CurrentSpeedCmPerSec = 0.0f;
        CurrentSteerDeg = 0.0f;
        ApplyMotionKinematics(0.0f, 0.0f, 0.0f, 0.016f);
        if (EngineAudioComp && EngineAudioComp->IsPlaying()) EngineAudioComp->Stop();
        if (SirenAudioComp && SirenAudioComp->IsPlaying()) SirenAudioComp->Stop();
    }
}

void AHydeVehicleActor::ToggleEmergencyStrobes()
{
    if (!IsPoliceVehicle()) return;
    bEmergencyStrobes = !bEmergencyStrobes;
    RefreshHeadlightAndStrobeVisibility();
    if (SirenAudioComp)
    {
        if (bEmergencyStrobes && bPlayerDriven)
        {
            if (USoundWave* Siren = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Police_SirenWail.SFX_Police_SirenWail")))
            {
                SirenAudioComp->SetSound(Siren);
                SirenAudioComp->SetVolumeMultiplier(0.32f);
                SirenAudioComp->Play();
            }
        }
        else if (SirenAudioComp->IsPlaying())
        {
            SirenAudioComp->Stop();
        }
    }
}

void AHydeVehicleActor::ToggleHeadlights()
{
    bHeadlightsOn = !bHeadlightsOn;
    RefreshHeadlightAndStrobeVisibility();
}

void AHydeVehicleActor::RefreshHeadlightAndStrobeVisibility()
{
    if (HeadlightBulbL) HeadlightBulbL->SetVisibility(bHeadlightsOn);
    if (HeadlightBulbR) HeadlightBulbR->SetVisibility(bHeadlightsOn);
    if (HeadlightSpotL) HeadlightSpotL->SetIntensity(bHeadlightsOn ? 265.0f : 0.0f);
    if (HeadlightSpotR) HeadlightSpotR->SetIntensity(bHeadlightsOn ? 265.0f : 0.0f);
    if (TaillightGlow)  TaillightGlow->SetIntensity(bHeadlightsOn ? 195.0f : 0.0f);

    const bool bShowPoliceBar = IsPoliceVehicle() && bEmergencyStrobes;
    if (LightbarRedPod)  LightbarRedPod->SetVisibility(bShowPoliceBar);
    if (LightbarBluePod) LightbarBluePod->SetVisibility(bShowPoliceBar);
    if (!bShowPoliceBar)
    {
        if (RedStrobeSpot)   RedStrobeSpot->SetIntensity(0.0f);
        if (BlueStrobeSpot)  BlueStrobeSpot->SetIntensity(0.0f);
        if (RedBounceLight)  RedBounceLight->SetIntensity(0.0f);
        if (BlueBounceLight) BlueBounceLight->SetIntensity(0.0f);
    }
}

void AHydeVehicleActor::DriveInput(float Throttle, float Steer, bool bHandbrake, float DeltaSeconds)
{
    const float SafeDt = FMath::Clamp(DeltaSeconds, 0.001f, 0.05f);
    if (bPreviewSpeedHold)
    {
        if (FMath::Abs(Throttle) > 0.05f || bHandbrake)
        {
            bPreviewSpeedHold = false;
        }
        else
        {
            ApplyMotionKinematics(CurrentSpeedCmPerSec, 0.0f, 0.0f, SafeDt);
            return;
        }
    }
    const float MaxForwardSpeed = IsPoliceVehicle() ? 1950.0f : 1650.0f; // ~44 mph / ~37 mph realistic rain city pace
    const float MaxReverseSpeed = -520.0f;

    float Accel = 0.0f;
    if (bHandbrake)
    {
        const float BrakeDecel = 1900.0f;
        if (FMath::Abs(CurrentSpeedCmPerSec) <= BrakeDecel * SafeDt)
        {
            Accel = -CurrentSpeedCmPerSec / SafeDt;
            CurrentSpeedCmPerSec = 0.0f;
        }
        else
        {
            const float Sign = FMath::Sign(CurrentSpeedCmPerSec);
            Accel = -Sign * BrakeDecel;
            CurrentSpeedCmPerSec += Accel * SafeDt;
        }
    }
    else if (Throttle > 0.05f)
    {
        const float Push = (CurrentSpeedCmPerSec < -10.0f) ? 1800.0f : (IsPoliceVehicle() ? 1180.0f : 960.0f);
        Accel = Throttle * Push;
        CurrentSpeedCmPerSec = FMath::Min(MaxForwardSpeed, CurrentSpeedCmPerSec + Accel * SafeDt);
    }
    else if (Throttle < -0.05f)
    {
        const float Push = (CurrentSpeedCmPerSec > 10.0f) ? 1850.0f : 720.0f;
        Accel = Throttle * Push;
        CurrentSpeedCmPerSec = FMath::Max(MaxReverseSpeed, CurrentSpeedCmPerSec + Accel * SafeDt);
    }
    else
    {
        // Natural rain asphalt rolling resistance & engine drag
        const float Drag = 380.0f;
        if (FMath::Abs(CurrentSpeedCmPerSec) <= Drag * SafeDt)
        {
            Accel = -CurrentSpeedCmPerSec / SafeDt;
            CurrentSpeedCmPerSec = 0.0f;
        }
        else
        {
            const float Sign = FMath::Sign(CurrentSpeedCmPerSec);
            Accel = -Sign * Drag;
            CurrentSpeedCmPerSec += Accel * SafeDt;
        }
    }

    // Speed-sensitive Ackermann steering + wet-road handbrake drift tail-swing!
    const float MaxSteerNow = FMath::Lerp(32.0f, 17.0f, FMath::Clamp(FMath::Abs(CurrentSpeedCmPerSec) / MaxForwardSpeed, 0.0f, 1.0f));
    CurrentSteerDeg = FMath::FInterpTo(CurrentSteerDeg, Steer * MaxSteerNow, SafeDt, 8.5f);

    const float SpeedRatio = FMath::Clamp(FMath::Abs(CurrentSpeedCmPerSec) / 260.0f, 0.0f, 1.0f);
    const float DirectionSign = (CurrentSpeedCmPerSec >= 0.0f) ? 1.0f : -1.0f;
    const float DriftMul = bHandbrake ? 1.65f : 1.0f;
    bDriftActive = bHandbrake && (GetSpeedMPH() > 14.0f) && (FMath::Abs(Steer) > 0.25f);
    const float YawRateDeg = CurrentSteerDeg * 2.15f * SpeedRatio * DirectionSign * DriftMul;

    FRotator NewRot = GetActorRotation();
    NewRot.Yaw += YawRateDeg * SafeDt;
    SetActorRotation(NewRot);

    const FVector StepDelta = GetActorForwardVector() * (CurrentSpeedCmPerSec * SafeDt);
    FVector Candidate = GetActorLocation() + StepDelta;
    // Seamless Multi-Block Redhook Borough Road Corridor Containment (Corliss Ave, Ashgrove Blvd, Waterfront Dr, Vanguard St, Mercer St, Hicks St!)
    if (Candidate.Y > -7500.0)
    {
        auto IsOnBoroughRoad = [](double X, double Y) -> bool
        {
            const bool bCorliss   = (FMath::Abs(Y) <= 640.0 && X >= -2450.0 && X <= 10380.0);
            const bool bVanguard  = (FMath::Abs(Y - 5550.0) <= 500.0 && X >= -4580.0 && X <= 10380.0);
            const bool bMercer    = (FMath::Abs(Y + 5080.0) <= 480.0 && X >= -4580.0 && X <= 10380.0);
            const bool bAshgrove  = (X >= 3640.0 && X <= 4560.0 && Y >= -5550.0 && Y <= 3680.0);
            const bool bHicks     = (X >= -4580.0 && X <= -3620.0 && Y >= -5550.0 && Y <= 6040.0);
            const bool bWaterfront = (X >= 9520.0 && X <= 10380.0 && Y >= -5550.0 && Y <= 6040.0);
            return bCorliss || bVanguard || bMercer || bAshgrove || bHicks || bWaterfront;
        };
        Candidate.X = FMath::Clamp(Candidate.X, -4580.0, 10380.0);
        Candidate.Y = FMath::Clamp(Candidate.Y, -5550.0, 6040.0);
        if (!IsOnBoroughRoad(Candidate.X, Candidate.Y))
        {
            // Slide smoothly along the curb axis that stays on pavement instead of clipping brick buildings!
            const FVector Prev = GetActorLocation();
            if (IsOnBoroughRoad(Candidate.X, Prev.Y))
            {
                Candidate.Y = Prev.Y;
                CurrentSpeedCmPerSec *= 0.92f;
            }
            else if (IsOnBoroughRoad(Prev.X, Candidate.Y))
            {
                Candidate.X = Prev.X;
                CurrentSpeedCmPerSec *= 0.92f;
            }
            else
            {
                Candidate.X = Prev.X;
                Candidate.Y = Prev.Y;
                CurrentSpeedCmPerSec *= 0.55f;
            }
        }
    }
    else if (Candidate.Y > -28000.0)
    {
        Candidate.X = FMath::Clamp(Candidate.X, 4200.0, 9600.0);
        Candidate.Y = FMath::Clamp(Candidate.Y, -22700.0, -21200.0);
    }
    Candidate.Z = 1.5;
    // 4-Wheel Per-Corner Spring-Damper Ground Raycast & Real Chaos Physics Prop / NPC Impact!
    if (UWorld* W = GetWorld())
    {
        FHitResult RoadHit;
        FCollisionQueryParams QP;
        QP.AddIgnoredActor(this);
        const FVector TraceStart(Candidate.X, Candidate.Y, Candidate.Z + 95.0);
        const FVector TraceEnd(Candidate.X, Candidate.Y, Candidate.Z - 65.0);
        if (W->LineTraceSingleByChannel(RoadHit, TraceStart, TraceEnd, ECC_WorldStatic, QP))
        {
            Candidate.Z = FMath::Lerp(Candidate.Z, RoadHit.ImpactPoint.Z + 1.5, FMath::Clamp(SafeDt * 14.0f, 0.0f, 1.0f));
        }

        // Knock physics props (cones, crates, trash cans, bottles, bricks) violently on vehicle impact!
        if (FMath::Abs(CurrentSpeedCmPerSec) > 140.0f)
        {
            const FVector BumperPos = Candidate + GetActorForwardVector() * (CurrentSpeedCmPerSec > 0.0f ? 215.0f : -215.0f);
            for (TActorIterator<AHydePhysicsPropActor> It(W); It; ++It)
            {
                if (FVector::Dist2D(BumperPos, It->GetActorLocation()) < 155.0f)
                {
                    if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(It->GetRootComponent()))
                    {
                        if (Prim->IsSimulatingPhysics())
                        {
                            const FVector Launch = (GetActorForwardVector() * FMath::Sign(CurrentSpeedCmPerSec) * 0.85f +
                                                    (It->GetActorLocation() - Candidate).GetSafeNormal2D() * 0.45f +
                                                    FVector(0.0f, 0.0f, 0.55f)).GetSafeNormal();
                            Prim->AddImpulse(Launch * FMath::Abs(CurrentSpeedCmPerSec) * 2.2f, NAME_None, true);
                        }
                    }
                }
            }
            // High-speed vehicle impact downs & launches obstructing NPCs with immediate witness panic!
            if (FMath::Abs(CurrentSpeedCmPerSec) > 420.0f)
            {
                for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                {
                    if (It->IsDowned() || It->bEnableForensicCrouchPose || It->IsHidden()) continue;
                    if (FVector::Dist2D(BumperPos, It->GetActorLocation()) < 125.0f)
                    {
                        It->TriggerDownedState(GetActorForwardVector() * FMath::Sign(CurrentSpeedCmPerSec), true, 0.95f);
                        if (USoundWave* ImpactSfx = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Takedown_Impact.SFX_Takedown_Impact")))
                        {
                            UGameplayStatics::PlaySoundAtLocation(this, ImpactSfx, BumperPos, 0.88f, 0.85f);
                        }
                    }
                }
            }
        }
    }
    SetActorLocation(Candidate);

    ApplyMotionKinematics(CurrentSpeedCmPerSec, CurrentSteerDeg, Accel, SafeDt);

    if (EngineAudioComp && EngineAudioComp->IsPlaying())
    {
        const float Pitch = FMath::Clamp(0.82f + GetSpeedMPH() * 0.032f, 0.80f, 2.15f);
        EngineAudioComp->SetPitchMultiplier(Pitch);
    }
}

void AHydeVehicleActor::SetupWheelAssembly(USceneComponent* Pivot, UStaticMeshComponent* MeshComp, const TCHAR* MeshPath)
{
    if (!Pivot || !MeshComp) return;
    if (UStaticMesh* WSM = LoadObject<UStaticMesh>(nullptr, MeshPath))
    {
        MeshComp->SetStaticMesh(WSM);
        const FBox B = WSM->GetBoundingBox();
        const FVector Center = B.GetCenter();
        WheelRadiusCm = FMath::Max(22.0f, (B.Max.Z - B.Min.Z) * 0.5f);
        Pivot->SetRelativeLocation(Center);
        Pivot->SetRelativeRotation(FRotator::ZeroRotator);
        MeshComp->SetRelativeLocation(-Center);
        MeshComp->SetRelativeRotation(FRotator::ZeroRotator);
    }
}

void AHydeVehicleActor::RebuildVehicleAssembly()
{
    const FVehicleMeshSpec Spec = GetVehicleSpec(VehicleStyle);
    const FString BasePath = FString::Printf(TEXT("/Game/CitySampleVehicles/%s/Mesh"), Spec.Folder);

    const FString ChassisPath = FString::Printf(TEXT("%s/SM_%s_No_Wheel.SM_%s_No_Wheel"), *BasePath, Spec.Tag, Spec.Tag);
    const FString GlassPath   = FString::Printf(TEXT("%s/SM_All_Trans_%s.SM_All_Trans_%s"), *BasePath, Spec.Tag, Spec.Tag);

    UStaticMesh* BodySM = LoadObject<UStaticMesh>(nullptr, *ChassisPath);
    if (!BodySM) return;

    ChassisMesh->SetStaticMesh(BodySM);
    const FBox B = BodySM->GetBoundingBox();
    const float FrontX = B.Max.X - 10.0f;
    const float RearX  = B.Min.X + 8.0f;
    const float HalfW  = (B.Max.Y - B.Min.Y) * 0.5f;
    const float RoofZ  = B.Max.Z;

    // Position cockpit camera cleanly over the rain-wet hood right at driver eye-level!
    if (CockpitCamera)
    {
        const float EyeZ = FMath::Clamp(RoofZ * 0.78f, 110.0f, 168.0f);
        CockpitCamera->SetRelativeLocation(FVector(FrontX * 0.24f, -HalfW * 0.34f, EyeZ));
        CockpitCamera->SetRelativeRotation(FRotator(-3.8f, 0.0f, 0.0f));
    }

    UMaterialInterface* PaintMat   = LoadObject<UMaterialInterface>(nullptr, Spec.PaintMatPath);
    UMaterialInterface* DarkIntMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/M_AAA_CruiserDarkInterior.M_AAA_CruiserDarkInterior"));
    const TArray<FStaticMaterial>& ChassisSlots = BodySM->GetStaticMaterials();
    for (int32 i = 0; i < ChassisSlots.Num(); ++i)
    {
        const FString SName = ChassisSlots[i].MaterialSlotName.ToString().ToLower();
        if (PaintMat && (SName.Contains(TEXT("carpaint")) || SName.Contains(TEXT("paint"))))
        {
            ChassisMesh->SetMaterial(i, PaintMat);
        }
        else if (DarkIntMat && (SName.Contains(TEXT("interior")) || SName.Contains(TEXT("seat")) || SName.Contains(TEXT("leather"))))
        {
            ChassisMesh->SetMaterial(i, DarkIntMat);
        }
    }

    if (UStaticMesh* GlassSM = LoadObject<UStaticMesh>(nullptr, *GlassPath))
    {
        GlassMesh->SetStaticMesh(GlassSM);
        UMaterialInterface* DarkGlassMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehicleGlass_DarkTint.M_AAA_VehicleGlass_DarkTint"));
        UMaterialInterface* TailRedMat   = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehicleTailRed.M_AAA_VehicleTailRed"));
        UMaterialInterface* AmberMat     = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehicleAmberGlow.M_AAA_VehicleAmberGlow"));
        const TArray<FStaticMaterial>& GlassSlots = GlassSM->GetStaticMaterials();
        for (int32 i = 0; i < GlassSlots.Num(); ++i)
        {
            const FString SName = GlassSlots[i].MaterialSlotName.ToString().ToLower();
            if (bHeadlightsOn && TailRedMat && SName.Contains(TEXT("glass_red")))
            {
                GlassMesh->SetMaterial(i, TailRedMat);
            }
            else if (bHeadlightsOn && AmberMat && SName.Contains(TEXT("glass_amber")))
            {
                GlassMesh->SetMaterial(i, AmberMat);
            }
            else if (DarkGlassMat && (SName.Contains(TEXT("window")) || SName.Contains(TEXT("windshield")) ||
                     (SName.Contains(TEXT("glass")) && !SName.Contains(TEXT("lightbar")))))
            {
                GlassMesh->SetMaterial(i, DarkGlassMat);
            }
        }
    }

    SetupWheelAssembly(WheelPivotFL, WheelMeshFL, *FString::Printf(TEXT("%s/SM_Wheel_Front_L_%s.SM_Wheel_Front_L_%s"), *BasePath, Spec.Tag, Spec.Tag));
    SetupWheelAssembly(WheelPivotFR, WheelMeshFR, *FString::Printf(TEXT("%s/SM_Wheel_Front_R_%s.SM_Wheel_Front_R_%s"), *BasePath, Spec.Tag, Spec.Tag));
    SetupWheelAssembly(WheelPivotRL, WheelMeshRL, *FString::Printf(TEXT("%s/SM_Wheel_Rear_L_%s.SM_Wheel_Rear_L_%s"),   *BasePath, Spec.Tag, Spec.Tag));
    SetupWheelAssembly(WheelPivotRR, WheelMeshRR, *FString::Printf(TEXT("%s/SM_Wheel_Rear_R_%s.SM_Wheel_Rear_R_%s"),   *BasePath, Spec.Tag, Spec.Tag));

    SetActorScale3D(FVector(VehicleScale));

    UStaticMesh* SphereSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    UMaterialInterface* HeadLED = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehicleHeadLED.M_AAA_VehicleHeadLED"));
    const float HLY = HalfW * 0.56f;
    const float HLZ = FMath::Clamp(RoofZ * 0.43f, 62.0f, 88.0f);
    if (SphereSM)
    {
        HeadlightBulbL->SetStaticMesh(SphereSM);
        HeadlightBulbR->SetStaticMesh(SphereSM);
        HeadlightBulbL->SetRelativeLocation(FVector(FrontX - 20.0f, -HLY, HLZ - 12.0f));
        HeadlightBulbR->SetRelativeLocation(FVector(FrontX - 20.0f,  HLY, HLZ - 12.0f));
        HeadlightBulbL->SetRelativeScale3D(FVector(0.05f, 0.14f, 0.07f));
        HeadlightBulbR->SetRelativeScale3D(FVector(0.05f, 0.14f, 0.07f));
        if (HeadLED)
        {
            HeadlightBulbL->SetMaterial(0, HeadLED);
            HeadlightBulbR->SetMaterial(0, HeadLED);
        }
    }

    HeadlightSpotL->SetRelativeLocation(FVector(FrontX + 8.0f, -HLY, HLZ));
    HeadlightSpotR->SetRelativeLocation(FVector(FrontX + 8.0f,  HLY, HLZ));
    HeadlightSpotL->SetRelativeRotation(FRotator(-9.5f, 0.0f, 0.0f));
    HeadlightSpotR->SetRelativeRotation(FRotator(-9.5f, 0.0f, 0.0f));
    HeadlightSpotL->SpecularScale = 0.28f;
    HeadlightSpotR->SpecularScale = 0.28f;

    TaillightGlow->SetRelativeLocation(FVector(RearX - 24.0f, 0.0f, HLZ + 8.0f));

    UStaticMesh* CubeSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    UMaterialInterface* RedMat  = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/Materials/M_ArtKit_BeaconRed.M_ArtKit_BeaconRed"));
    UMaterialInterface* BlueMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/Materials/M_ArtKit_BeaconBlue.M_ArtKit_BeaconBlue"));
    if (CubeSM && Spec.bIsPolice)
    {
        LightbarRedPod->SetStaticMesh(CubeSM);
        LightbarBluePod->SetStaticMesh(CubeSM);
        LightbarRedPod->SetRelativeLocation(FVector(-43.5f, -35.0f, 161.5f));
        LightbarBluePod->SetRelativeLocation(FVector(-43.5f,  35.0f, 161.5f));
        LightbarRedPod->SetRelativeScale3D(FVector(0.18f, 0.44f, 0.08f));
        LightbarBluePod->SetRelativeScale3D(FVector(0.18f, 0.44f, 0.08f));
        if (RedMat)  LightbarRedPod->SetMaterial(0, RedMat);
        if (BlueMat) LightbarBluePod->SetMaterial(0, BlueMat);
    }

    RedStrobeSpot->SetRelativeLocation(FVector(-43.5f, -42.0f, 186.0f));
    BlueStrobeSpot->SetRelativeLocation(FVector(-43.5f,  42.0f, 186.0f));
    RedBounceLight->SetRelativeLocation(FVector(-43.5f, -48.0f, 204.0f));
    BlueBounceLight->SetRelativeLocation(FVector(-43.5f,  48.0f, 204.0f));

    if (Spec.bWhiteLivery)
    {
        UStaticMesh* PlaneSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
        UMaterialInterface* LiveryMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/Materials/M_ArtKit_PoliceStripe.M_ArtKit_PoliceStripe"));
        if (PlaneSM)
        {
            LiveryStripeL->SetStaticMesh(PlaneSM);
            LiveryStripeR->SetStaticMesh(PlaneSM);
            LiveryStripeL->SetRelativeLocation(FVector(-8.0f, -(HalfW + 1.4f), RoofZ * 0.41f));
            LiveryStripeR->SetRelativeLocation(FVector(-8.0f,  (HalfW + 1.4f), RoofZ * 0.41f));
            LiveryStripeL->SetRelativeRotation(FRotator(90.0f, 90.0f, 0.0f));
            LiveryStripeR->SetRelativeRotation(FRotator(90.0f, -90.0f, 0.0f));
            LiveryStripeL->SetRelativeScale3D(FVector(0.32f, 2.55f, 1.0f));
            LiveryStripeR->SetRelativeScale3D(FVector(0.32f, 2.55f, 1.0f));
            if (LiveryMat)
            {
                LiveryStripeL->SetMaterial(0, LiveryMat);
                LiveryStripeR->SetMaterial(0, LiveryMat);
            }
            LiveryStripeL->SetVisibility(true);
            LiveryStripeR->SetVisibility(true);
        }
    }
    else
    {
        LiveryStripeL->SetVisibility(false);
        LiveryStripeR->SetVisibility(false);
    }

    RefreshHeadlightAndStrobeVisibility();
}

void AHydeVehicleActor::ApplyMotionKinematics(float ForwardSpeedCmPerSec, float SteerAngleDeg, float AccelCmPerSec2, float DeltaSeconds)
{
    const float SafeDt = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
    const float DeltaSpinDeg = -(ForwardSpeedCmPerSec * SafeDt / FMath::Max(20.0f, WheelRadiusCm)) * (180.0f / PI);
    WheelSpinPitchDeg = FMath::Fmod(WheelSpinPitchDeg + DeltaSpinDeg, 360.0f);
    SmoothedSteerDeg = FMath::FInterpTo(SmoothedSteerDeg, FMath::Clamp(SteerAngleDeg, -34.0f, 34.0f), SafeDt, 9.0f);

    if (WheelPivotFL) WheelPivotFL->SetRelativeRotation(FRotator(WheelSpinPitchDeg, SmoothedSteerDeg, 0.0f));
    if (WheelPivotFR) WheelPivotFR->SetRelativeRotation(FRotator(WheelSpinPitchDeg, SmoothedSteerDeg, 0.0f));
    if (WheelPivotRL) WheelPivotRL->SetRelativeRotation(FRotator(WheelSpinPitchDeg, 0.0f, 0.0f));
    if (WheelPivotRR) WheelPivotRR->SetRelativeRotation(FRotator(WheelSpinPitchDeg, 0.0f, 0.0f));

    const float TargetPitch = FMath::Clamp(AccelCmPerSec2 * 0.0044f, -3.6f, 3.2f);
    const float TargetRoll  = FMath::Clamp(-SmoothedSteerDeg * (ForwardSpeedCmPerSec / 780.0f) * 0.22f, -4.8f, 4.8f);
    SmoothedBodyPitch = FMath::FInterpTo(SmoothedBodyPitch, TargetPitch, SafeDt, 6.8f);
    SmoothedBodyRoll  = FMath::FInterpTo(SmoothedBodyRoll,  TargetRoll,  SafeDt, 6.8f);

    EngineClock += SafeDt;
    const float RoadRippleZ = (FMath::Abs(ForwardSpeedCmPerSec) > 40.0f)
        ? (FMath::Sin(EngineClock * (14.0f + FMath::Abs(ForwardSpeedCmPerSec) * 0.015f)) * 0.85f)
        : (bEngineIdling ? (FMath::Sin(EngineClock * 52.0f) * 0.14f) : 0.0f);
    if (BodyPivot)
    {
        BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, RoadRippleZ));
        BodyPivot->SetRelativeRotation(FRotator(SmoothedBodyPitch, 0.0f, SmoothedBodyRoll));
    }

    if (TaillightGlow && bHeadlightsOn)
    {
        const bool bBraking = (AccelCmPerSec2 < -60.0f) || bDriftActive;
        TaillightGlow->SetIntensity(bBraking ? 760.0f : 195.0f);
    }
}

void AHydeVehicleActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (bPursuitActive && IsPoliceVehicle() && !bPlayerDriven)
    {
        // Active Ashgrove PD Pursuit AI: tracks player vehicle/on-foot lane with staggered formation offset so cruisers never collide!
        if (APawn* TargetPawn = UGameplayStatics::GetPlayerPawn(this, 0))
        {
            const FVector TargetGoal = TargetPawn->GetActorLocation() + TargetPawn->GetActorRightVector() * PursuitLateralOffsetCm;
            const FVector ToTarget = TargetGoal - GetActorLocation();
            const float Dist2D = ToTarget.Size2D();
            if (Dist2D > 620.0f && Dist2D < 14000.0f)
            {
                const FVector Dir = ToTarget.GetSafeNormal2D();
                const FRotator DesiredRot(0.0f, Dir.Rotation().Yaw, 0.0f);
                const float YawDelta = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, DesiredRot.Yaw);
                SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRot, DeltaSeconds, 2.6f));
                const float PursuitSpeed = FMath::Clamp((Dist2D - 540.0f) * 0.90f, 240.0f, 800.0f);
                CurrentSpeedCmPerSec = FMath::FInterpTo(CurrentSpeedCmPerSec, PursuitSpeed, DeltaSeconds, 3.2f);
                const FVector NewLoc = GetActorLocation() + GetActorForwardVector() * (CurrentSpeedCmPerSec * DeltaSeconds);
                SetActorLocation(FVector(NewLoc.X, NewLoc.Y, 1.5), false);
                ApplyMotionKinematics(CurrentSpeedCmPerSec, FMath::Clamp(YawDelta * 1.4f, -28.0f, 28.0f), 120.0f, DeltaSeconds);
            }
            else if (!bPreviewSpeedHold)
            {
                CurrentSpeedCmPerSec = FMath::FInterpTo(CurrentSpeedCmPerSec, 0.0f, DeltaSeconds, 5.5f);
                ApplyMotionKinematics(CurrentSpeedCmPerSec, 0.0f, -220.0f, DeltaSeconds);
            }
            else
            {
                ApplyMotionKinematics(CurrentSpeedCmPerSec, 0.0f, 0.0f, DeltaSeconds);
            }
        }
    }
    else if (bAutoCruise && !bPlayerDriven)
    {
        if (PatrolWaypoints.Num() >= 2)
        {
            // Corner-turning Multi-Block Brooklyn Circuit AI (smoothly decelerates into 90-deg turns & loops borough avenues!)
            CurrentWaypointIndex = FMath::Clamp(CurrentWaypointIndex, 0, PatrolWaypoints.Num() - 1);
            const FVector CurLoc = GetActorLocation();
            const FVector TargetWP = PatrolWaypoints[CurrentWaypointIndex];
            const FVector ToWP = TargetWP - CurLoc;
            const float Dist2D = ToWP.Size2D();
            if (Dist2D < 280.0f)
            {
                CurrentWaypointIndex = (CurrentWaypointIndex + 1) % PatrolWaypoints.Num();
            }
            const FVector Dir = (PatrolWaypoints[CurrentWaypointIndex] - CurLoc).GetSafeNormal2D();
            const float TargetYaw = Dir.Rotation().Yaw;
            const float YawDelta = FMath::FindDeltaAngleDegrees(GetActorRotation().Yaw, TargetYaw);
            const float CornerFactor = FMath::Clamp(1.0f - FMath::Abs(YawDelta) / 95.0f, 0.34f, 1.0f);
            float DesiredSpeed = CruiseSpeedCmPerSec * CornerFactor;

            // Yield smoothly for the player if crossing right in front of the bumper!
            if (APawn* P = UGameplayStatics::GetPlayerPawn(this, 0))
            {
                const FVector ToP = P->GetActorLocation() - CurLoc;
                const float PDist = ToP.Size2D();
                if (PDist < 540.0f && FVector::DotProduct(GetActorForwardVector(), ToP.GetSafeNormal2D()) > 0.62f)
                {
                    DesiredSpeed = 0.0f;
                }
            }

            const float PrevSpd = CurrentSpeedCmPerSec;
            CurrentSpeedCmPerSec = FMath::FInterpTo(CurrentSpeedCmPerSec, DesiredSpeed, DeltaSeconds, 2.8f);
            const float TurnRate = FMath::Clamp(CurrentSpeedCmPerSec / 260.0f, 0.45f, 2.6f);
            const FRotator NewRot = FMath::RInterpTo(GetActorRotation(), FRotator(0.0f, TargetYaw, 0.0f), DeltaSeconds, TurnRate * 1.65f);
            SetActorRotation(NewRot);
            const FVector NextLoc = CurLoc + GetActorForwardVector() * (CurrentSpeedCmPerSec * DeltaSeconds);
            SetActorLocation(FVector(NextLoc.X, NextLoc.Y, 1.5), false);
            const float Accel = (CurrentSpeedCmPerSec - PrevSpd) / FMath::Max(0.005f, DeltaSeconds);
            ApplyMotionKinematics(CurrentSpeedCmPerSec, FMath::Clamp(YawDelta * 0.95f, -30.0f, 30.0f), Accel, DeltaSeconds);
        }
        else
        {
            const FVector Fwd = GetActorForwardVector();
            FVector Loc = GetActorLocation() + Fwd * (CruiseSpeedCmPerSec * DeltaSeconds);
            if (Fwd.X < -0.1f && Loc.X < CruiseMinX)
            {
                Loc.X = CruiseMaxX;
            }
            else if (Fwd.X > 0.1f && Loc.X > CruiseMaxX)
            {
                Loc.X = CruiseMinX;
            }
            SetActorLocation(Loc);
            ApplyMotionKinematics(CruiseSpeedCmPerSec, 0.0f, 0.0f, DeltaSeconds);
        }
    }
    else if (bEngineIdling && !bPlayerDriven)
    {
        EngineClock += DeltaSeconds;
        if (BodyPivot)
        {
            BodyPivot->SetRelativeLocation(FVector(0.0f, 0.0f, FMath::Sin(EngineClock * 48.0f) * 0.12f));
        }
    }

    if (bEmergencyStrobes && IsPoliceVehicle())
    {
        StrobeClock += DeltaSeconds;
        const float SweepYaw = FMath::Fmod(StrobeClock * 280.0f, 360.0f);
        if (RedStrobeSpot)  RedStrobeSpot->SetRelativeRotation(FRotator(-10.0f, SweepYaw, 0.0f));
        if (BlueStrobeSpot) BlueStrobeSpot->SetRelativeRotation(FRotator(-10.0f, SweepYaw + 180.0f, 0.0f));

        const float Cycle = FMath::Fmod(StrobeClock * 2.2f, 1.0f);
        const bool bRedFlash  = (Cycle < 0.16f) || (Cycle > 0.24f && Cycle < 0.42f);
        const bool bBlueFlash = (Cycle > 0.50f && Cycle < 0.66f) || (Cycle > 0.74f && Cycle < 0.92f);
        if (RedStrobeSpot)   RedStrobeSpot->SetIntensity(bRedFlash ? 680.0f : 110.0f);
        if (BlueStrobeSpot)  BlueStrobeSpot->SetIntensity(bBlueFlash ? 720.0f : 120.0f);
        if (RedBounceLight)  RedBounceLight->SetIntensity(bRedFlash ? 440.0f : 90.0f);
        if (BlueBounceLight) BlueBounceLight->SetIntensity(bBlueFlash ? 480.0f : 95.0f);
    }
}
