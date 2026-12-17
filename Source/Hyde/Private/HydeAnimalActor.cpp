#include "HydeAnimalActor.h"
#include "HydeCharacter.h"
#include "HydeMetaHumanActor.h"
#include "HydeSimSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

AHydeAnimalActor::AHydeAnimalActor()
{
    PrimaryActorTick.bCanEverTick = true;

    RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
    SetRootComponent(RootScene);

    AnimalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AnimalMesh"));
    AnimalMesh->SetupAttachment(RootScene);
    AnimalMesh->SetCastShadow(true);
    AnimalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AHydeAnimalActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RefreshSpeciesMesh();
}

void AHydeAnimalActor::BeginPlay()
{
    Super::BeginPlay();
    RefreshSpeciesMesh();
    HomePos = GetActorLocation();
    TargetPos = HomePos + GetActorForwardVector() * FMath::Min(220.0f, PatrolRadius);
    GaitPhase = FMath::FRandRange(0.0f, 6.28f);
}

void AHydeAnimalActor::ConfigureAnimal(EHydeAnimalSpecies InSpecies, float InPatrolRadius)
{
    Species = InSpecies;
    PatrolRadius = FMath::Max(120.0f, InPatrolRadius);
    RefreshSpeciesMesh();
}

void AHydeAnimalActor::RefreshSpeciesMesh()
{
    if (!AnimalMesh) return;
    const TCHAR* Path = TEXT("/Game/ArtKit/HeroV9/SM_Animal_Rat_V9.SM_Animal_Rat_V9");
    switch (Species)
    {
        case EHydeAnimalSpecies::AlleyRat:
            Path = TEXT("/Game/ArtKit/PolyHavenV10/SM_PH_street_rat.SM_PH_street_rat");
            MoveSpeed = 165.0f;
            break;
        case EHydeAnimalSpecies::StrayCat:
            Path = TEXT("/Game/ArtKit/HeroV9/SM_Animal_Cat_V9.SM_Animal_Cat_V9");
            MoveSpeed = 110.0f;
            break;
        case EHydeAnimalSpecies::GuardDog:
            Path = TEXT("/Game/ArtKit/HeroV9/SM_Animal_Dog_V9.SM_Animal_Dog_V9");
            MoveSpeed = 135.0f;
            break;
        case EHydeAnimalSpecies::HarborCoyote:
            Path = TEXT("/Game/ArtKit/HeroV9/SM_Animal_Coyote_V9.SM_Animal_Coyote_V9");
            MoveSpeed = 155.0f;
            break;
        case EHydeAnimalSpecies::HarborBird:
            Path = bIsFlying
                ? TEXT("/Game/ArtKit/HeroV9/SM_Animal_Pigeon_Flying_HQ.SM_Animal_Pigeon_Flying_HQ")
                : TEXT("/Game/ArtKit/HeroV9/SM_Animal_Pigeon_HQ.SM_Animal_Pigeon_HQ");
            MoveSpeed = 62.0f;
            break;
    }
    if (UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, Path))
    {
        AnimalMesh->SetStaticMesh(SM);
        if (Species == EHydeAnimalSpecies::AlleyRat)
        {
            AnimalMesh->SetRelativeScale3D(FVector(1.65f));
        }
        else if (Species == EHydeAnimalSpecies::HarborBird)
        {
            AnimalMesh->SetRelativeScale3D(FVector(1.15f));
        }
        else
        {
            AnimalMesh->SetRelativeScale3D(FVector(1.0f));
        }
    }
}

void AHydeAnimalActor::StartleIntoFlight(const FVector& ThreatLocation)
{
    if (Species != EHydeAnimalSpecies::HarborBird || bIsFlying) return;
    bIsFlying = true;
    FlightElapsed = 0.0f;
    RefreshSpeciesMesh();
    FVector Away = (GetActorLocation() - ThreatLocation).GetSafeNormal2D();
    if (Away.IsNearlyZero()) Away = FVector(1.0f, 0.2f, 0.0f).GetSafeNormal();
    const float YawJitter = FMath::FRandRange(-28.0f, 28.0f);
    Away = Away.RotateAngleAxis(YawJitter, FVector::UpVector);
    FlightVelocity = Away * FMath::FRandRange(220.0f, 320.0f) + FVector(0.0f, 0.0f, FMath::FRandRange(135.0f, 195.0f));
    if (UWorld* W = GetWorld())
    {
        ActiveCallout = TEXT("[FLOCK STARTLED — WINGBEATS ECHO DOWN CORLISS]");
        CalloutExpireTime = W->GetTimeSeconds() + 3.2;
    }
}

FString AHydeAnimalActor::GetActiveAlertCallout(double WorldTimeSeconds) const
{
    if (ActiveCallout.IsEmpty() || WorldTimeSeconds >= CalloutExpireTime) return TEXT("");
    return ActiveCallout;
}

void AHydeAnimalActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float SafeDt = FMath::Clamp(DeltaSeconds, 0.001f, 0.05f);
    if (AlertCooldown > 0.0f) AlertCooldown = FMath::Max(0.0f, AlertCooldown - SafeDt);

    UWorld* W = GetWorld();
    AHydeCharacter* Player = W ? Cast<AHydeCharacter>(UGameplayStatics::GetPlayerCharacter(W, 0)) : nullptr;

    // Flocking Harbor Birds: parabolic flapping flight & gentle coastal glide back to curb!
    if (Species == EHydeAnimalSpecies::HarborBird && bIsFlying)
    {
        FlightElapsed += SafeDt;
        FVector Loc = GetActorLocation() + FlightVelocity * SafeDt;
        FlightVelocity.Z = FMath::Max(-55.0f, FlightVelocity.Z - 48.0f * SafeDt);
        SetActorLocation(Loc);
        SetActorRotation(FRotator(FMath::Clamp(FlightVelocity.Z * 0.08f, -18.0f, 22.0f), FlightVelocity.Rotation().Yaw, FMath::Sin(FlightElapsed * 18.0f) * 16.0f));
        if (AnimalMesh)
        {
            const float WingFlapZ = 0.72f + 0.56f * FMath::Sin(FlightElapsed * 22.0f);
            AnimalMesh->SetRelativeScale3D(FVector(1.15f, 1.15f, WingFlapZ));
        }
        if (FlightElapsed > 4.8f)
        {
            bIsFlying = false;
            RefreshSpeciesMesh();
            SetActorLocation(HomePos + FVector(FMath::FRandRange(-180.0f, 180.0f), FMath::FRandRange(-80.0f, 80.0f), 0.0f));
            if (AnimalMesh) AnimalMesh->SetRelativeScale3D(FVector(1.15f));
        }
        return;
    }

    bool bPlayerScentMasked = false;
    if (W)
    {
        if (UGameInstance* GI = W->GetGameInstance())
        {
            if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
            {
                bPlayerScentMasked = Sim->IsPlayerScentMasked();
            }
        }
    }

    float CurSpeed = MoveSpeed;
    bool bFleeing = false;
    if (Player)
    {
        const float DistToPlayer = FVector::Dist2D(GetActorLocation(), Player->GetActorLocation());
        if (Species == EHydeAnimalSpecies::HarborBird && DistToPlayer < 420.0f)
        {
            StartleIntoFlight(Player->GetActorLocation());
            return;
        }
        // Rats, cats & coyotes bolt away if player sprints or gets close!
        if (Species != EHydeAnimalSpecies::GuardDog && DistToPlayer < 320.0f)
        {
            const FVector Away = (GetActorLocation() - Player->GetActorLocation()).GetSafeNormal2D();
            TargetPos = GetActorLocation() + Away * 450.0f;
            CurSpeed = MoveSpeed * 2.15f;
            bFleeing = true;
            PauseTimer = 0.0f;
        }
        // Guard Dogs smell bloody coats / sense hostile Apex Hyde — UNLESS masked by Cold-Ghost Carbon-Ammonia Wash!
        else if (Species == EHydeAnimalSpecies::GuardDog && DistToPlayer < 520.0f && AlertCooldown <= 0.0f &&
                 (Player->IsLocallyBloody() || Player->GetHydePersonaMode() == EHydePersonaMode::Rage))
        {
            if (bPlayerScentMasked)
            {
                AlertCooldown = 6.0f;
                ActiveCallout = TEXT("[GUARD DOG SNIFFS — COLD-GHOST AMMONIA MASKED YOUR SCENT]");
                CalloutExpireTime = W->GetTimeSeconds() + 3.5;
            }
            else
            {
                AlertCooldown = 8.0f;
                ActiveCallout = TEXT("[STRAY DOG BARKING — TRACKED BLOOD & MUTAGEN SCENT!]");
                CalloutExpireTime = W->GetTimeSeconds() + 4.0;
                for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                {
                    if (!It->IsDowned() && !It->bEnableForensicCrouchPose && FVector::Dist2D(GetActorLocation(), It->GetActorLocation()) < 1400.0f)
                    {
                        It->TriggerWitnessAlarm(Player->GetActorLocation(), false);
                        break;
                    }
                }
            }
        }
    }

    // Alley rats magnetically converge near uncleaned downed corpses when safe!
    if (Species == EHydeAnimalSpecies::AlleyRat && !bFleeing && W)
    {
        for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
        {
            if (It->IsDowned() && !It->IsHiddenInContainer())
            {
                const float DBody = FVector::Dist2D(GetActorLocation(), It->GetActorLocation());
                if (DBody < 950.0f && DBody > 85.0f)
                {
                    TargetPos = It->GetActorLocation() + FVector(55.0f, -40.0f, 0.0f);
                    PauseTimer = 0.0f;
                    break;
                }
            }
        }
    }

    if (PauseTimer > 0.0f && !bFleeing)
    {
        PauseTimer -= SafeDt;
        // Subtle sniffing idle nod
        if (AnimalMesh)
        {
            GaitPhase += SafeDt * 3.0f;
            AnimalMesh->SetRelativeRotation(FRotator(FMath::Sin(GaitPhase) * 2.5f, 0.0f, 0.0f));
        }
        return;
    }

    FVector ToTarget = TargetPos - GetActorLocation();
    ToTarget.Z = 0.0;
    const float Dist = ToTarget.Size();
    if (Dist < 28.0f)
    {
        PauseTimer = FMath::FRandRange(1.2f, 3.8f);
        const float Ang = FMath::FRandRange(0.0f, 2.0f * PI);
        const float Rad = FMath::FRandRange(100.0f, PatrolRadius);
        TargetPos = HomePos + FVector(FMath::Cos(Ang) * Rad, FMath::Sin(Ang) * Rad, 0.0f);
        return;
    }

    const FVector Dir = ToTarget / Dist;
    const FRotator DesiredRot(0.0f, Dir.Rotation().Yaw, 0.0f);
    SetActorRotation(FMath::RInterpTo(GetActorRotation(), DesiredRot, SafeDt, 7.5f));
    FVector NewLoc = GetActorLocation() + Dir * (CurSpeed * SafeDt);
    NewLoc.Z = HomePos.Z;
    SetActorLocation(NewLoc);

    // Organic quadrupedal stride hop & side sway!
    GaitPhase += SafeDt * (bFleeing ? 18.0f : (Species == EHydeAnimalSpecies::AlleyRat ? 16.0f : 9.5f));
    if (AnimalMesh)
    {
        const float BounceZ = FMath::Abs(FMath::Sin(GaitPhase)) * (Species == EHydeAnimalSpecies::AlleyRat ? 2.2f : 4.2f);
        const float PitchOsc = FMath::Sin(GaitPhase) * (bFleeing ? 8.0f : 4.2f);
        const float RollOsc  = FMath::Cos(GaitPhase * 0.5f) * 3.5f;
        AnimalMesh->SetRelativeLocation(FVector(0.0f, 0.0f, BounceZ));
        AnimalMesh->SetRelativeRotation(FRotator(PitchOsc, 0.0f, RollOsc));
    }
}
