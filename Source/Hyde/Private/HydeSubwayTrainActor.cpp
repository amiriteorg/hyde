#include "HydeSubwayTrainActor.h"

#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

AHydeSubwayTrainActor::AHydeSubwayTrainActor()
{
    PrimaryActorTick.bCanEverTick = true;

    RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
    SetRootComponent(RootScene);

    FrontCarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrontCarMesh"));
    FrontCarMesh->SetupAttachment(RootScene);
    FrontCarMesh->SetCastShadow(true);

    RearCarMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RearCarMesh"));
    RearCarMesh->SetupAttachment(RootScene);
    RearCarMesh->SetRelativeLocation(FVector(1320.0f, 0.0f, 0.0f));
    RearCarMesh->SetCastShadow(true);

    HeadlightBulbL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadlightBulbL"));
    HeadlightBulbL->SetupAttachment(RootScene);
    HeadlightBulbL->SetCastShadow(false);
    HeadlightBulbL->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    HeadlightBulbR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadlightBulbR"));
    HeadlightBulbR->SetupAttachment(RootScene);
    HeadlightBulbR->SetCastShadow(false);
    HeadlightBulbR->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    HeadlightSpotL = CreateDefaultSubobject<USpotLightComponent>(TEXT("HeadlightSpotL"));
    HeadlightSpotL->SetupAttachment(RootScene);
    HeadlightSpotL->SetMobility(EComponentMobility::Movable);
    HeadlightSpotL->SetIntensityUnits(ELightUnits::Lumens);
    HeadlightSpotL->SetIntensity(3600.0f);
    HeadlightSpotL->SetLightColor(FLinearColor(1.0f, 0.88f, 0.66f));
    HeadlightSpotL->SetInnerConeAngle(14.0f);
    HeadlightSpotL->SetOuterConeAngle(42.0f);
    HeadlightSpotL->SetAttenuationRadius(2600.0f);
    HeadlightSpotL->SetVolumetricScatteringIntensity(3.6f);
    HeadlightSpotL->SetCastShadows(false);

    HeadlightSpotR = CreateDefaultSubobject<USpotLightComponent>(TEXT("HeadlightSpotR"));
    HeadlightSpotR->SetupAttachment(RootScene);
    HeadlightSpotR->SetMobility(EComponentMobility::Movable);
    HeadlightSpotR->SetIntensityUnits(ELightUnits::Lumens);
    HeadlightSpotR->SetIntensity(3600.0f);
    HeadlightSpotR->SetLightColor(FLinearColor(1.0f, 0.88f, 0.66f));
    HeadlightSpotR->SetInnerConeAngle(14.0f);
    HeadlightSpotR->SetOuterConeAngle(42.0f);
    HeadlightSpotR->SetAttenuationRadius(2600.0f);
    HeadlightSpotR->SetVolumetricScatteringIntensity(3.6f);
    HeadlightSpotR->SetCastShadows(false);

    CabinWarmGlowFront = CreateDefaultSubobject<UPointLightComponent>(TEXT("CabinWarmGlowFront"));
    CabinWarmGlowFront->SetupAttachment(RootScene);
    CabinWarmGlowFront->SetMobility(EComponentMobility::Movable);
    CabinWarmGlowFront->SetIntensityUnits(ELightUnits::Lumens);
    CabinWarmGlowFront->SetIntensity(1150.0f);
    CabinWarmGlowFront->SetLightColor(FLinearColor(1.0f, 0.82f, 0.50f));
    CabinWarmGlowFront->SetAttenuationRadius(1200.0f);
    CabinWarmGlowFront->SetSourceRadius(42.0f);
    CabinWarmGlowFront->SpecularScale = 0.24f;
    CabinWarmGlowFront->SetCastShadows(false);

    CabinWarmGlowRear = CreateDefaultSubobject<UPointLightComponent>(TEXT("CabinWarmGlowRear"));
    CabinWarmGlowRear->SetupAttachment(RootScene);
    CabinWarmGlowRear->SetMobility(EComponentMobility::Movable);
    CabinWarmGlowRear->SetIntensityUnits(ELightUnits::Lumens);
    CabinWarmGlowRear->SetIntensity(920.0f);
    CabinWarmGlowRear->SetLightColor(FLinearColor(1.0f, 0.80f, 0.48f));
    CabinWarmGlowRear->SetAttenuationRadius(1100.0f);
    CabinWarmGlowRear->SetSourceRadius(42.0f);
    CabinWarmGlowRear->SpecularScale = 0.22f;
    CabinWarmGlowRear->SetCastShadows(false);
}

void AHydeSubwayTrainActor::BeginPlay()
{
    Super::BeginPlay();

    const FVector Loc = GetActorLocation();
    BaseY = Loc.Y;
    BaseZ = Loc.Z;

    if (UStaticMesh* Car1 = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ModularSubwayTunnels/Meshes/Train/SM_MK2-15.SM_MK2-15")))
    {
        FrontCarMesh->SetStaticMesh(Car1);
    }
    if (UStaticMesh* Car2 = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ModularSubwayTunnels/Meshes/Train/SM_train_3.SM_train_3")))
    {
        RearCarMesh->SetStaticMesh(Car2);
    }

    if (UStaticMesh* SphereSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
    {
        UMaterialInterface* LedMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/M_AAA_VehicleHeadLED.M_AAA_VehicleHeadLED"));
        HeadlightBulbL->SetStaticMesh(SphereSM);
        HeadlightBulbR->SetStaticMesh(SphereSM);
        HeadlightBulbL->SetRelativeLocation(FVector(-635.0f, -68.0f, 165.0f));
        HeadlightBulbR->SetRelativeLocation(FVector(-635.0f,  68.0f, 165.0f));
        HeadlightBulbL->SetRelativeScale3D(FVector(0.08f, 0.16f, 0.16f));
        HeadlightBulbR->SetRelativeScale3D(FVector(0.08f, 0.16f, 0.16f));
        if (LedMat)
        {
            HeadlightBulbL->SetMaterial(0, LedMat);
            HeadlightBulbR->SetMaterial(0, LedMat);
        }
    }

    HeadlightSpotL->SetRelativeLocation(FVector(-655.0f, -68.0f, 165.0f));
    HeadlightSpotR->SetRelativeLocation(FVector(-655.0f,  68.0f, 165.0f));
    HeadlightSpotL->SetRelativeRotation(FRotator(-6.0f, 180.0f, 0.0f));
    HeadlightSpotR->SetRelativeRotation(FRotator(-6.0f, 180.0f, 0.0f));

    CabinWarmGlowFront->SetRelativeLocation(FVector(40.0f, -95.0f, 260.0f));
    CabinWarmGlowRear->SetRelativeLocation(FVector(1260.0f, -95.0f, 260.0f));
}

void AHydeSubwayTrainActor::ForcePlatformBoardingPose()
{
    bFreezeForPreview = true;
    bBoardingAtPlatform = true;
    CycleTimer = 10.0f;
    SetActorLocation(FVector(PlatformStopX, BaseY != 0.0f ? BaseY : GetActorLocation().Y, BaseZ != 0.0f ? BaseZ : GetActorLocation().Z));
}

FString AHydeSubwayTrainActor::GetArrivalStatusLabel() const
{
    if (bBoardingAtPlatform)
    {
        return TEXT("A EXPRESS · BOARDING ASHGROVE HEIGHTS");
    }
    return TEXT("A EXPRESS · APPROACHING REDHOOK AVE");
}

void AHydeSubwayTrainActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bFreezeForPreview) return;

    // 26-second realistic NYC metro cycle: 6s smooth arrival glide -> 14s platform boarding dwell -> 6s smooth departure!
    const float SafeDt = FMath::Clamp(DeltaSeconds, 0.0f, 0.05f);
    CycleTimer = FMath::Fmod(CycleTimer + SafeDt, 26.0f);

    float CurX = PlatformStopX;
    float RumbleZ = 0.0f;
    if (CycleTimer < 6.0f)
    {
        const float Alpha = FMath::InterpEaseOut(0.0f, 1.0f, CycleTimer / 6.0f, 2.4f);
        CurX = FMath::Lerp(TunnelExitX, PlatformStopX, Alpha);
        bBoardingAtPlatform = (Alpha > 0.92f);
        RumbleZ = FMath::Sin(CycleTimer * 36.0f) * 0.45f * (1.0f - Alpha);
    }
    else if (CycleTimer < 20.0f)
    {
        CurX = PlatformStopX;
        bBoardingAtPlatform = true;
        RumbleZ = FMath::Sin(CycleTimer * 22.0f) * 0.14f;
    }
    else
    {
        const float Alpha = FMath::InterpEaseIn(0.0f, 1.0f, (CycleTimer - 20.0f) / 6.0f, 2.2f);
        CurX = FMath::Lerp(PlatformStopX, TunnelStartX, Alpha);
        bBoardingAtPlatform = false;
        RumbleZ = FMath::Sin(CycleTimer * 38.0f) * 0.50f * Alpha;
    }

    SetActorLocation(FVector(CurX, BaseY, BaseZ + RumbleZ));
}
