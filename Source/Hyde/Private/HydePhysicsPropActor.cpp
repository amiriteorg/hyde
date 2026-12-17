#include "HydePhysicsPropActor.h"
#include "HydeAnimalActor.h"
#include "HydeMetaHumanActor.h"
#include "HydeSimSubsystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

AHydePhysicsPropActor::AHydePhysicsPropActor()
{
    PrimaryActorTick.bCanEverTick = true;

    PropMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PropMesh"));
    SetRootComponent(PropMesh);
    PropMesh->SetMobility(EComponentMobility::Movable);
    PropMesh->SetCastShadow(true);
    PropMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
    PropMesh->SetLinearDamping(0.35f);
    PropMesh->SetAngularDamping(0.55f);
}

void AHydePhysicsPropActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RefreshMeshAndPhysics();
}

void AHydePhysicsPropActor::BeginPlay()
{
    Super::BeginPlay();
    RefreshMeshAndPhysics();
    if (PropMesh)
    {
        PropMesh->SetLinearDamping(1.35f);
        PropMesh->SetAngularDamping(2.2f);
        // Keep street traffic cones stably grounded until grabbed/thrown so road curbs & jersey barriers never launch them!
        const bool bAutoSim = (PropKind != EHydePropKind::TrafficCone && PropKind != EHydePropKind::SteelDrum);
        PropMesh->SetSimulatePhysics(bAutoSim);
        PropMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
        PropMesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
    }
}

void AHydePhysicsPropActor::ConfigureProp(EHydePropKind InKind, const FString& InLabel)
{
    PropKind = InKind;
    if (!InLabel.IsEmpty()) DisplayName = InLabel;
    RefreshMeshAndPhysics();
}

void AHydePhysicsPropActor::RefreshMeshAndPhysics()
{
    if (!PropMesh) return;
    const TCHAR* MeshPath = TEXT("/Game/ArtKit/HeroWeaponsV8/SM_Obj_Brick_HQ.SM_Obj_Brick_HQ");
    float MassKg = 2.4f;
    FVector Scale(1.0f);
    bGrabbable = true;

    switch (PropKind)
    {
        case EHydePropKind::Brick:
            MeshPath = TEXT("/Game/ArtKit/HeroWeaponsV8/SM_Obj_Brick_HQ.SM_Obj_Brick_HQ");
            MassKg = 2.5f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Brooklyn Brick");
            break;
        case EHydePropKind::GlassBottle:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV10/SM_PH_wine_bottles_01.SM_PH_wine_bottles_01");
            MassKg = 1.1f;
            Scale = FVector(1.05f);
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Green Glass Wine Bottle");
            break;
        case EHydePropKind::BurnerPhone:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_vintage_radio_transceiver.SM_PH_vintage_radio_transceiver");
            MassKg = 0.65f;
            Scale = FVector(0.85f);
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Precinct Radio / Burner");
            break;
        case EHydePropKind::TrafficCone:
            MeshPath = TEXT("/Game/ArtKit/HeroWeaponsV8/SM_Obj_TrafficCone_HQ.SM_Obj_TrafficCone_HQ");
            MassKg = 4.2f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("NYC Traffic Cone");
            break;
        case EHydePropKind::WoodenCrate:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV10/SM_PH_wooden_crate_01.SM_PH_wooden_crate_01");
            MassKg = 14.0f;
            bGrabbable = true;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Delivery Crate");
            break;
        case EHydePropKind::TrashCan:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenProps/SM_PH_metal_trash_can.SM_PH_metal_trash_can");
            MassKg = 16.0f;
            bGrabbable = false;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Corrugated Trash Can");
            break;
        case EHydePropKind::ForensicExhibit:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_metal_toolbox.SM_PH_metal_toolbox");
            MassKg = 4.5f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Forensic Evidence Toolbox");
            break;
        case EHydePropKind::Crowbar:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_crowbar_01.SM_PH_crowbar_01");
            MassKg = 3.2f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Weathered Steel Crowbar");
            break;
        case EHydePropKind::Hammer:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_cross_pein_hammer.SM_PH_cross_pein_hammer");
            MassKg = 1.8f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Forged Cross-Pein Hammer");
            break;
        case EHydePropKind::BoltCutters:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_bolt_cutters_01.SM_PH_bolt_cutters_01");
            MassKg = 4.1f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Heavy Steel Bolt Cutters");
            break;
        case EHydePropKind::BleachJug:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_bleach_bottle.SM_PH_bleach_bottle");
            MassKg = 1.6f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Industrial Bleach Jug");
            break;
        case EHydePropKind::AcidBottle:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_drain_cleaner.SM_PH_drain_cleaner");
            MassKg = 1.3f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Corrosive Drain Acid (CHEM-02)");
            break;
        case EHydePropKind::SlrCamera:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_Camera_01.SM_PH_Camera_01");
            MassKg = 0.9f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("35mm Forensic SLR Camera");
            break;
        case EHydePropKind::DieselJerrycan:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_metal_jerrycan.SM_PH_metal_jerrycan");
            MassKg = 8.5f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Steel Diesel Jerrycan (TRAP-05)");
            break;
        case EHydePropKind::PropaneTank:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_propane_tank.SM_PH_propane_tank");
            MassKg = 12.0f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Pressurized Propane Cylinder");
            break;
        case EHydePropKind::CigaretteCase:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_cigarette_case.SM_PH_cigarette_case");
            MassKg = 0.25f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Silver Cigarette Case (False Evidence)");
            break;
        case EHydePropKind::FireExtinguisher:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_korean_fire_extinguisher_01.SM_PH_korean_fire_extinguisher_01");
            MassKg = 6.2f;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Industrial Fire Extinguisher");
            break;
        case EHydePropKind::SteelDrum:
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_Barrel_01.SM_PH_Barrel_01");
            MassKg = 28.0f;
            bGrabbable = false;
            if (DisplayName.IsEmpty()) DisplayName = TEXT("Weathered 55-Gallon Alley Drum");
            break;
    }

    UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, MeshPath);
    if (!SM && PropKind == EHydePropKind::GlassBottle)
        SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroWeaponsV8/SM_Obj_GlassBottle_HQ.SM_Obj_GlassBottle_HQ"));
    if (!SM && PropKind == EHydePropKind::BurnerPhone)
        SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroWeaponsV8/SM_Obj_BurnerPhone_HQ.SM_Obj_BurnerPhone_HQ"));
    if (SM)
    {
        PropMesh->SetStaticMesh(SM);
    }
    PropMesh->SetRelativeScale3D(Scale);
    PropMesh->SetMassOverrideInKg(NAME_None, MassKg, true);
}

bool AHydePhysicsPropActor::RequiresTwoHandCarry() const
{
    return PropKind == EHydePropKind::WoodenCrate ||
           PropKind == EHydePropKind::PropaneTank ||
           PropKind == EHydePropKind::BoltCutters;
}

bool AHydePhysicsPropActor::IsTopHandleCarry() const
{
    return PropKind == EHydePropKind::DieselJerrycan ||
           PropKind == EHydePropKind::ForensicExhibit ||
           PropKind == EHydePropKind::BleachJug;
}

int32 AHydePhysicsPropActor::GetPreferredGripStyleRaw() const
{
    // 0=Relaxed, 1=PowerToolGrip, 2=CylinderBottleGrip, 3=TriggerSprayGrip, 4=WideObjectCarry
    switch (PropKind)
    {
        case EHydePropKind::Crowbar:
        case EHydePropKind::Hammer:
        case EHydePropKind::BoltCutters:
        case EHydePropKind::DieselJerrycan:
        case EHydePropKind::ForensicExhibit:
            return 1;
        case EHydePropKind::GlassBottle:
        case EHydePropKind::BleachJug:
        case EHydePropKind::AcidBottle:
        case EHydePropKind::FireExtinguisher:
            return 2;
        case EHydePropKind::Brick:
        case EHydePropKind::WoodenCrate:
        case EHydePropKind::PropaneTank:
        case EHydePropKind::SlrCamera:
        case EHydePropKind::CigaretteCase:
        case EHydePropKind::BurnerPhone:
        default:
            return 4;
    }
}

void AHydePhysicsPropActor::PickUpIntoHand(USceneComponent* HandMesh, FName SocketName)
{
    if (!PropMesh || !HandMesh) return;
    bIsHeld = true;
    bInFlightThrow = false;
    PropMesh->SetSimulatePhysics(false);
    PropMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    // Top-handle suitcase carry & two-hand cradle carry drive exact world transforms from palm bones every frame
    // so forearms & coat sleeves NEVER clip through heavy 2K Jerrycans, Toolboxes, or Crates!
    if (IsTopHandleCarry() || PropKind == EHydePropKind::WoodenCrate || PropKind == EHydePropKind::PropaneTank)
    {
        DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
        return;
    }

    AttachToComponent(HandMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, SocketName);

    // Ergonomic per-object palm-handle socket calibration so fingers & thumb wrap the actual grip!
    FVector HoldLoc(5.5f, 3.2f, -1.5f);
    FRotator HoldRot(0.0f, 90.0f, 0.0f);
    switch (PropKind)
    {
        case EHydePropKind::Crowbar:
            HoldLoc = FVector(6.0f, 3.0f, -2.0f);
            HoldRot = FRotator(-78.0f, 14.0f, 8.0f);
            break;
        case EHydePropKind::Hammer:
            HoldLoc = FVector(6.5f, 3.2f, -1.0f);
            HoldRot = FRotator(-84.0f, 10.0f, 0.0f);
            break;
        case EHydePropKind::BoltCutters:
            HoldLoc = FVector(8.5f, 4.0f, -3.0f);
            HoldRot = FRotator(-24.0f, 75.0f, 12.0f);
            break;
        case EHydePropKind::GlassBottle:
            HoldLoc = FVector(6.5f, 3.0f, -8.5f);
            HoldRot = FRotator(8.0f, 85.0f, 0.0f);
            break;
        case EHydePropKind::AcidBottle:
            HoldLoc = FVector(6.0f, 3.5f, -7.0f);
            HoldRot = FRotator(4.0f, 92.0f, 0.0f);
            break;
        case EHydePropKind::SlrCamera:
            HoldLoc = FVector(7.5f, 2.5f, 1.0f);
            HoldRot = FRotator(0.0f, 180.0f, 0.0f);
            break;
        default:
            break;
    }
    SetActorRelativeLocation(HoldLoc);
    SetActorRelativeRotation(HoldRot);
}

void AHydePhysicsPropActor::UpdateHeldWorldTransform(const FVector& PalmRWorld, const FVector& PalmLWorld,
                                                     const FRotator& ActorRot, float WalkSwingPhase, float SpeedRatio)
{
    if (!bIsHeld || !PropMesh) return;
    UStaticMesh* SM = PropMesh->GetStaticMesh();
    if (!SM) return;

    const FBox Box = SM->GetBoundingBox();
    const FVector Sc = PropMesh->GetRelativeScale3D();
    const float SizeX = (Box.Max.X - Box.Min.X) * Sc.X;
    const float SizeY = (Box.Max.Y - Box.Min.Y) * Sc.Y;
    const float CenterX = (Box.Min.X + Box.Max.X) * 0.5f * Sc.X;
    const float CenterY = (Box.Min.Y + Box.Max.Y) * 0.5f * Sc.Y;
    const float CenterZ = (Box.Min.Z + Box.Max.Z) * 0.5f * Sc.Z;
    const FVector ActorFwd   = FRotator(0.0f, ActorRot.Yaw, 0.0f).Vector();
    const FVector ActorRight = FRotationMatrix(FRotator(0.0f, ActorRot.Yaw, 0.0f)).GetScaledAxis(EAxis::Y);

    if (IsTopHandleCarry())
    {
        // Suitcase / Top-Handle Carry: align long axis parallel to walking direction, hang cleanly BELOW the fist!
        const float YawAlign = (SizeX >= SizeY) ? 0.0f : -90.0f;
        const float PendulumPitch = FMath::Sin(WalkSwingPhase) * 8.5f * FMath::Clamp(SpeedRatio, 0.0f, 1.0f);
        const FRotator WorldRot(PendulumPitch, ActorRot.Yaw + YawAlign, 7.5f);
        const float HandleZ = FMath::Max(6.0f, Box.Max.Z * Sc.Z - 2.8f);
        const FVector HandleLocal(CenterX, CenterY, HandleZ);
        const FVector WorldOrigin = PalmRWorld - WorldRot.RotateVector(HandleLocal) + ActorRight * 2.5f;
        SetActorLocationAndRotation(WorldOrigin, WorldRot);
    }
    else if (PropKind == EHydePropKind::WoodenCrate || PropKind == EHydePropKind::PropaneTank)
    {
        // Two-hand front cradle carry: place crate cleanly IN FRONT of both palms so arms cup outer edges!
        const FVector MidHands = (PalmRWorld + PalmLWorld) * 0.5f;
        const float HalfDepth = FMath::Min(SizeX, SizeY) * 0.5f;
        const FRotator WorldRot(4.0f, ActorRot.Yaw, 0.0f);
        const FVector CenterLocal(CenterX, CenterY, CenterZ);
        const FVector WorldOrigin = MidHands + ActorFwd * (HalfDepth + 3.0f) - WorldRot.RotateVector(CenterLocal);
        SetActorLocationAndRotation(WorldOrigin, WorldRot);
    }
}

void AHydePhysicsPropActor::ThrowInDirection(const FVector& Direction, float LaunchSpeed)
{
    if (!PropMesh) return;
    DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    bIsHeld = false;
    bInFlightThrow = true;
    FlightTimer = 0.0f;
    PropMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    PropMesh->SetSimulatePhysics(true);
    const FVector Vel = Direction.GetSafeNormal() * LaunchSpeed + FVector(0.0f, 0.0f, 220.0f);
    PropMesh->SetPhysicsLinearVelocity(Vel);
    PropMesh->SetPhysicsAngularVelocityInDegrees(FVector(240.0f, -310.0f, 180.0f));
}

void AHydePhysicsPropActor::PlantAtLocation(const FVector& WorldPos, const FString& InFramedSuspect)
{
    DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    bIsHeld = false;
    bInFlightThrow = false;
    bPlantedFalseEvidence = true;
    FramedSuspectName = InFramedSuspect;
    SetActorLocation(WorldPos);
    if (PropMesh)
    {
        PropMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        PropMesh->SetSimulatePhysics(true);
        PropMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
    }
}

void AHydePhysicsPropActor::ShatterIntoDebris(const FVector& ImpactPos)
{
    if (bShattered) return;
    bShattered = true;
    bGrabbable = false;
    if (PropMesh)
    {
        PropMesh->SetSimulatePhysics(false);
        PropMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        PropMesh->SetVisibility(false);
    }

    UWorld* W = GetWorld();
    if (!W) return;

    // Register immutable micro-debris EvidenceNode in Forensic Causality DAG!
    if (UGameInstance* GI = W->GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            Sim->RegisterShatteredDebrisUE(ImpactPos, FString::Printf(TEXT("Shattered %s Shards"), *DisplayName));
        }
    }

    // Spawn sharp irregular jagged emerald glass splinters along wet curb/asphalt (NEVER blocky grey cubes!)
    UStaticMesh* ShardMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cone.Cone"));
    UMaterialInterface* GlassMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/HeroWeaponsV8/M_Poison_EmeraldGlass.M_Poison_EmeraldGlass"));
    if (!GlassMat) GlassMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/M_AAA_WindowGlassDark.M_AAA_WindowGlassDark"));
    if (ShardMesh)
    {
        for (int32 i = 0; i < 8; ++i)
        {
            const float Angle = (2.0f * PI * i) / 8.0f + FMath::FRandRange(-0.35f, 0.35f);
            const float Rad = FMath::FRandRange(10.0f, 44.0f);
            const FVector ShardPos = ImpactPos + FVector(FMath::Cos(Angle) * Rad, FMath::Sin(Angle) * Rad, 0.8f);
            const FRotator ShardRot(FMath::FRandRange(82.0f, 96.0f), FMath::FRandRange(0.0f, 360.0f), FMath::FRandRange(-15.0f, 15.0f));
            FActorSpawnParameters SP;
            SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            if (AStaticMeshActor* Shard = W->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), ShardPos, ShardRot, SP))
            {
                if (UStaticMeshComponent* SMC = Shard->GetStaticMeshComponent())
                {
                    SMC->SetMobility(EComponentMobility::Movable);
                    SMC->SetStaticMesh(ShardMesh);
                    SMC->SetWorldScale3D(FVector(FMath::FRandRange(0.015f, 0.032f), FMath::FRandRange(0.004f, 0.008f), FMath::FRandRange(0.045f, 0.11f)));
                    if (GlassMat) SMC->SetMaterial(0, GlassMat);
                    SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                }
            }
        }
    }

    // Startle nearby Harbor Birds into immediate flapping flight!
    for (TActorIterator<AHydeAnimalActor> It(W); It; ++It)
    {
        if (FVector::Dist2D(ImpactPos, It->GetActorLocation()) < 1100.0f)
        {
            It->StartleIntoFlight(ImpactPos);
        }
    }
}

void AHydePhysicsPropActor::TriggerImpactDistraction()
{
    bInFlightThrow = false;
    if (USoundWave* ImpactSfx = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Takedown_Impact.SFX_Takedown_Impact")))
    {
        UGameplayStatics::PlaySoundAtLocation(this, ImpactSfx, GetActorLocation(), 0.55f, 1.35f);
    }
    UWorld* W = GetWorld();
    if (!W) return;

    const FVector ImpactLoc = GetActorLocation();
    if (PropKind == EHydePropKind::GlassBottle)
    {
        ShatterIntoDebris(ImpactLoc);
    }
    for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
    {
        if (It->IsDowned() || It->bEnableForensicCrouchPose || It->IsHidden()) continue;
        const float D = FVector::Dist2D(ImpactLoc, It->GetActorLocation());
        if (D < 120.0f && (PropKind == EHydePropKind::Brick || PropKind == EHydePropKind::GlassBottle))
        {
            // Direct thrown headshot/body hit stuns the target!
            It->TriggerDownedState((It->GetActorLocation() - ImpactLoc).GetSafeNormal2D(), false, 0.0f);
            break;
        }
        else if (D < 1150.0f)
        {
            // Distract nearest witness or officer to investigate the sound!
            It->TriggerWitnessAlarm(ImpactLoc, false);
            break;
        }
    }
}

void AHydePhysicsPropActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (bInFlightThrow && PropMesh)
    {
        FlightTimer += DeltaSeconds;
        const FVector Loc = GetActorLocation();
        const float Speed = PropMesh->GetPhysicsLinearVelocity().Size();
        if (FlightTimer > 0.18f && (Loc.Z < 32.0f || Speed < 180.0f || FlightTimer > 1.8f))
        {
            TriggerImpactDistraction();
        }
    }
}
