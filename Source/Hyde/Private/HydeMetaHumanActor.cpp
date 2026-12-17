#include "HydeMetaHumanActor.h"
#include "HydeCharacter.h"
#include "HydeSimSubsystem.h"
#include "HydeSmartJobSlotActor.h"
#include "EngineUtils.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GroomAsset.h"
#include "GroomBindingAsset.h"
#include "GroomComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
UMaterialInterface* LoadMatObj(const TCHAR* Path)
{
    return LoadObject<UMaterialInterface>(nullptr, Path);
}

struct FIdentitySpec
{
    bool bIsFemale;
    const TCHAR* FacePath;
    const TCHAR* HairGroomPath;
    const TCHAR* HairBindingPath;
    const TCHAR* BeardGroomPath;
    const TCHAR* BeardBindingPath;
};

FIdentitySpec GetIdentitySpec(int32 Index)
{
    static const FIdentitySpec Specs[] = {
        {
            false,
            TEXT("/Game/CitySampleCrowd/Character/Male/m_003/Face/m_003_nrw_FaceMesh.m_003_nrw_FaceMesh"),
            TEXT("/Game/CitySampleCrowd/Character/Male/m_003/Hair/Hair/Hair_M_SideSweptFringe.Hair_M_SideSweptFringe"),
            TEXT("/Game/CitySampleCrowd/Character/Male/GroomBindings/GB_m_003_nrw_FaceMesh_Hair_M_SideSweptFringe.GB_m_003_nrw_FaceMesh_Hair_M_SideSweptFringe"),
            TEXT("/Game/CitySampleCrowd/Character/Male/m_001/Hair/Hair/Beard_S_Stubble.Beard_S_Stubble"),
            TEXT("/Game/CitySampleCrowd/Character/Male/GroomBindings/GB_m_003_nrw_FaceMesh_Beard_S_Stubble.GB_m_003_nrw_FaceMesh_Beard_S_Stubble"),
        },
        {
            false,
            TEXT("/Game/CitySampleCrowd/Character/Male/m_004/Face/m_004_nrw_FaceMesh.m_004_nrw_FaceMesh"),
            TEXT("/Game/CitySampleCrowd/Character/Male/m_004/Hair/Hair/Hair_S_PulledBack.Hair_S_PulledBack"),
            TEXT("/Game/CitySampleCrowd/Character/Male/GroomBindings/GB_m_004_nrw_FaceMesh_Hair_S_PulledBack.GB_m_004_nrw_FaceMesh_Hair_S_PulledBack"),
            nullptr, nullptr,
        },
        {
            false,
            TEXT("/Game/CitySampleCrowd/Character/Male/m_002/Face/m_002_nrw_FaceMesh.m_002_nrw_FaceMesh"),
            TEXT("/Game/CitySampleCrowd/Character/Male/m_003/Hair/Hair/Hair_M_SideSweptFringe.Hair_M_SideSweptFringe"),
            TEXT("/Game/CitySampleCrowd/Character/Male/GroomBindings/GB_m_002_nrw_FaceMesh_Hair_M_SideSweptFringe.GB_m_002_nrw_FaceMesh_Hair_M_SideSweptFringe"),
            nullptr, nullptr,
        },
        {
            false,
            TEXT("/Game/CitySampleCrowd/Character/Male/m_001/Face/m_001_nrw_FaceMesh.m_001_nrw_FaceMesh"),
            TEXT("/Game/CitySampleCrowd/Character/Male/m_001/Hair/Hair/Hair_S_AfroFade.Hair_S_AfroFade"),
            TEXT("/Game/CitySampleCrowd/Character/Male/GroomBindings/GB_m_001_nrw_FaceMesh_Hair_S_AfroFade.GB_m_001_nrw_FaceMesh_Hair_S_AfroFade"),
            nullptr, nullptr,
        },
        {
            false,
            TEXT("/Game/CitySampleCrowd/Character/Male/m_005/Face/m_005_nrw_FaceMesh.m_005_nrw_FaceMesh"),
            TEXT("/Game/CitySampleCrowd/Character/Male/m_004/Hair/Hair/Hair_S_PulledBack.Hair_S_PulledBack"),
            TEXT("/Game/CitySampleCrowd/Character/Male/GroomBindings/GB_m_005_nrw_FaceMesh_Hair_S_PulledBack.GB_m_005_nrw_FaceMesh_Hair_S_PulledBack"),
            nullptr, nullptr,
        },
        {
            true,
            TEXT("/Game/CitySampleCrowd/Character/Female/f_001/Face/f_001_nrw_FaceMesh.f_001_nrw_FaceMesh"),
            TEXT("/Game/CitySampleCrowd/Character/Female/f_001/Hair/Hair/Hair_S_Coil.Hair_S_Coil"),
            TEXT("/Game/CitySampleCrowd/Character/Female/GroomBindings/GB_f_001_nrw_FaceMesh_Hair_S_Coil.GB_f_001_nrw_FaceMesh_Hair_S_Coil"),
            nullptr, nullptr,
        },
        {
            true,
            TEXT("/Game/CitySampleCrowd/Character/Female/f_002/Face/f_002_nrw_FaceMesh.f_002_nrw_FaceMesh"),
            TEXT("/Game/CitySampleCrowd/Character/Female/f_002/Hair/Hair/Hair_M_BobCurly.Hair_M_BobCurly"),
            TEXT("/Game/CitySampleCrowd/Character/Female/GroomBindings/GB_f_002_nrw_FaceMesh_Hair_M_BobCurly.GB_f_002_nrw_FaceMesh_Hair_M_BobCurly"),
            nullptr, nullptr,
        },
        {
            true,
            TEXT("/Game/CitySampleCrowd/Character/Female/f_003/Face/f_003_nrw_FaceMesh.f_003_nrw_FaceMesh"),
            TEXT("/Game/CitySampleCrowd/Character/Female/f_003/Hair/Hair/Hair_S_Pixie.Hair_S_Pixie"),
            TEXT("/Game/CitySampleCrowd/Character/Female/GroomBindings/GB_f_003_nrw_FaceMesh_Hair_S_Pixie.GB_f_003_nrw_FaceMesh_Hair_S_Pixie"),
            nullptr, nullptr,
        },
    };
    return Specs[FMath::Abs(Index) % UE_ARRAY_COUNT(Specs)];
}

void RotateSingleBoneCS(UPoseableMeshComponent* Pose, FName Bone, const FQuat& DeltaCS)
{
    if (!Pose || Pose->GetBoneIndex(Bone) == INDEX_NONE) return;
    FTransform TF = Pose->GetBoneTransformByName(Bone, EBoneSpaces::ComponentSpace);
    TF.SetRotation((DeltaCS * TF.GetRotation()).GetNormalized());
    Pose->SetBoneTransformByName(Bone, TF, EBoneSpaces::ComponentSpace);
    Pose->RefreshBoneTransforms();
    Pose->FinalizeBoneTransform();
}

void AimSingleBoneCS(UPoseableMeshComponent* Pose, FName Bone, FName AimTargetChild, const FVector& DesiredDirCS)
{
    if (!Pose || Pose->GetBoneIndex(Bone) == INDEX_NONE || Pose->GetBoneIndex(AimTargetChild) == INDEX_NONE) return;
    const FVector P0 = Pose->GetBoneTransformByName(Bone, EBoneSpaces::ComponentSpace).GetLocation();
    const FVector P1 = Pose->GetBoneTransformByName(AimTargetChild, EBoneSpaces::ComponentSpace).GetLocation();
    const FVector CurDir = (P1 - P0).GetSafeNormal();
    const FVector DesDir = DesiredDirCS.GetSafeNormal();
    if (CurDir.IsNearlyZero() || DesDir.IsNearlyZero()) return;
    const FQuat DeltaQ = FQuat::FindBetweenNormals(CurDir, DesDir);
    RotateSingleBoneCS(Pose, Bone, DeltaQ);
}

void TranslateSingleBoneCS(UPoseableMeshComponent* Pose, FName Bone, const FVector& DeltaPosCS)
{
    if (!Pose || Pose->GetBoneIndex(Bone) == INDEX_NONE) return;
    FTransform TF = Pose->GetBoneTransformByName(Bone, EBoneSpaces::ComponentSpace);
    TF.SetLocation(TF.GetLocation() + DeltaPosCS);
    Pose->SetBoneTransformByName(Bone, TF, EBoneSpaces::ComponentSpace);
    Pose->RefreshBoneTransforms();
    Pose->FinalizeBoneTransform();
}

void SolveTwoBoneIK_CS(UPoseableMeshComponent* Pose, FName RootBone, FName MidBone, FName EndBone,
                       const FVector& TargetEndCS, const FVector& PolePosCS)
{
    if (!Pose) return;
    if (Pose->GetBoneIndex(RootBone) == INDEX_NONE ||
        Pose->GetBoneIndex(MidBone) == INDEX_NONE ||
        Pose->GetBoneIndex(EndBone) == INDEX_NONE) return;

    const FVector P0 = Pose->GetBoneTransformByName(RootBone, EBoneSpaces::ComponentSpace).GetLocation();
    const FVector P1 = Pose->GetBoneTransformByName(MidBone,  EBoneSpaces::ComponentSpace).GetLocation();
    const FVector P2 = Pose->GetBoneTransformByName(EndBone,  EBoneSpaces::ComponentSpace).GetLocation();
    const float L1 = (P1 - P0).Size();
    const float L2 = (P2 - P1).Size();
    if (L1 < 1.0f || L2 < 1.0f) return;

    const FVector ToTarget = TargetEndCS - P0;
    const float Dist = FMath::Clamp(ToTarget.Size(), FMath::Abs(L1 - L2) + 1.5f, (L1 + L2) - 0.5f);
    const FVector Dir = ToTarget.GetSafeNormal();
    if (Dir.IsNearlyZero()) return;

    FVector PoleVec = (PolePosCS - P0) - Dir * FVector::DotProduct(PolePosCS - P0, Dir);
    if (PoleVec.SizeSquared() < 1e-4f) PoleVec = FVector::CrossProduct(Dir, FVector::UpVector);
    const FVector BendDir = PoleVec.GetSafeNormal();

    const float CosAlpha = FMath::Clamp((L1 * L1 + Dist * Dist - L2 * L2) / (2.0f * L1 * Dist), -0.999f, 0.999f);
    const float SinAlpha = FMath::Sqrt(FMath::Max(0.0f, 1.0f - CosAlpha * CosAlpha));
    const FVector DesiredMidCS = P0 + Dir * (L1 * CosAlpha) + BendDir * (L1 * SinAlpha);

    AimSingleBoneCS(Pose, RootBone, MidBone, DesiredMidCS - P0);
    const FVector UpdatedMid = Pose->GetBoneTransformByName(MidBone, EBoneSpaces::ComponentSpace).GetLocation();
    AimSingleBoneCS(Pose, MidBone, EndBone, TargetEndCS - UpdatedMid);
}

void CurlHandGrip(UPoseableMeshComponent* Pose, bool bRightHand, float CurlDegrees)
{
    if (!Pose) return;
    const TCHAR* Suffix = bRightHand ? TEXT("_r") : TEXT("_l");
    const FName Idx1Bone(*FString::Printf(TEXT("index_01%s"), Suffix));
    const FName Pnk1Bone(*FString::Printf(TEXT("pinky_01%s"), Suffix));
    if (Pose->GetBoneIndex(Idx1Bone) == INDEX_NONE || Pose->GetBoneIndex(Pnk1Bone) == INDEX_NONE) return;
    const FVector PIdx = Pose->GetBoneTransformByName(Idx1Bone, EBoneSpaces::ComponentSpace).GetLocation();
    const FVector PPnk = Pose->GetBoneTransformByName(Pnk1Bone, EBoneSpaces::ComponentSpace).GetLocation();
    const FVector KnuckleAxis = (PPnk - PIdx).GetSafeNormal();
    if (KnuckleAxis.IsNearlyZero()) return;

    const float SignedAngle = bRightHand ? CurlDegrees : -CurlDegrees;
    const FQuat GripQ(KnuckleAxis, FMath::DegreesToRadians(SignedAngle));
    const TCHAR* Fingers[] = { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
    for (const TCHAR* Finger : Fingers)
    {
        for (int32 Seg = 1; Seg <= 3; ++Seg)
        {
            const FName BoneName(*FString::Printf(TEXT("%s_0%d%s"), Finger, Seg, Suffix));
            if (Pose->GetBoneIndex(BoneName) != INDEX_NONE) RotateSingleBoneCS(Pose, BoneName, GripQ);
        }
    }
}
} // namespace

AHydeMetaHumanActor::AHydeMetaHumanActor()
{
    PrimaryActorTick.bCanEverTick = true;

    RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
    SetRootComponent(RootScene);

    PoseDriver = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("PoseDriver"));
    PoseDriver->SetupAttachment(RootScene);
    PoseDriver->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
    PoseDriver->SetVisibility(true, false);
    PoseDriver->SetCastShadow(false);
    PoseDriver->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    PoseDriver->bUseAttachParentBound = false;
    PoseDriver->SetBoundsScale(12.0f);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> BaseDriverAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_base.m_tal_nrw_base"));
    if (BaseDriverAsset.Succeeded())
    {
        PoseDriver->SetSkinnedAssetAndUpdate(BaseDriverAsset.Object, true);
    }

    BodyMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodyMesh"));
    BodyMesh->SetupAttachment(RootScene);
    BodyMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
    BodyMesh->SetCastShadow(true);
    BodyMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> CoatAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_buttonDown_blazer.m_tal_nrw_buttonDown_blazer"));
    if (CoatAsset.Succeeded()) BodyMesh->SetSkeletalMesh(CoatAsset.Object);

    TrousersMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("TrousersMesh"));
    TrousersMesh->SetupAttachment(BodyMesh);
    TrousersMesh->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> SlacksAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_slacks_belt.m_tal_nrw_slacks_belt"));
    if (SlacksAsset.Succeeded()) TrousersMesh->SetSkeletalMesh(SlacksAsset.Object);

    ShoesMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ShoesMesh"));
    ShoesMesh->SetupAttachment(BodyMesh);
    ShoesMesh->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> ShoesAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_oxfords.m_tal_nrw_oxfords"));
    if (ShoesAsset.Succeeded()) ShoesMesh->SetSkeletalMesh(ShoesAsset.Object);

    BodySkinMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodySkinMesh"));
    BodySkinMesh->SetupAttachment(BodyMesh);
    BodySkinMesh->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> SkinAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_body.m_tal_nrw_body"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> SkinMat(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/M_BodySynthesized.M_BodySynthesized"));
    if (SkinAsset.Succeeded())
    {
        BodySkinMesh->SetSkeletalMesh(SkinAsset.Object);
        if (SkinMat.Succeeded()) BodySkinMesh->SetMaterial(0, SkinMat.Object);
    }

    FaceMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FaceMesh"));
    FaceMesh->SetupAttachment(BodyMesh);
    FaceMesh->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> DefaultFace(
        TEXT("/Game/CitySampleCrowd/Character/Male/m_003/Face/m_003_nrw_FaceMesh.m_003_nrw_FaceMesh"));
    if (DefaultFace.Succeeded()) FaceMesh->SetSkeletalMesh(DefaultFace.Object);

    HairGroom = CreateDefaultSubobject<UGroomComponent>(TEXT("HairGroom"));
    HairGroom->SetupAttachment(FaceMesh);
    HairGroom->SetCastShadow(true);

    BeardGroom = CreateDefaultSubobject<UGroomComponent>(TEXT("BeardGroom"));
    BeardGroom->SetupAttachment(FaceMesh);
    BeardGroom->SetCastShadow(false);

    RightHandProp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightHandProp"));
    RightHandProp->SetupAttachment(BodyMesh, FName(TEXT("hand_r")));
    RightHandProp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RightHandProp->SetCastShadow(true);

    LeftHandProp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftHandProp"));
    LeftHandProp->SetupAttachment(BodyMesh, FName(TEXT("hand_l")));
    LeftHandProp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LeftHandProp->SetCastShadow(true);

    UVBeamCone = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("UVBeamCone"));
    UVBeamCone->SetupAttachment(RightHandProp);
    UVBeamCone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    UVBeamCone->SetCastShadow(false);
    UVBeamCone->SetVisibility(false);

    UVSpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("UVSpotLight"));
    UVSpotLight->SetupAttachment(RightHandProp);
    UVSpotLight->SetRelativeLocation(FVector(10.0f, 0.0f, 0.0f));
    UVSpotLight->SetMobility(EComponentMobility::Movable);
    UVSpotLight->SetIntensityUnits(ELightUnits::Lumens);
    UVSpotLight->SetIntensity(0.0f);
    UVSpotLight->SetLightColor(FLinearColor(0.36f, 0.24f, 1.0f));
    UVSpotLight->SetInnerConeAngle(9.0f);
    UVSpotLight->SetOuterConeAngle(22.0f);
    UVSpotLight->SetAttenuationRadius(460.0f);
    UVSpotLight->SetVolumetricScatteringIntensity(18.0f);
    UVSpotLight->SpecularScale = 0.22f;
    UVSpotLight->SetCastShadows(true);

    // Wet crimson forensic blood pool spawned beneath downed body on lethal takedown
    BloodPoolMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BloodPoolMesh"));
    BloodPoolMesh->SetupAttachment(RootScene);
    BloodPoolMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    BloodPoolMesh->SetCastShadow(false);
    BloodPoolMesh->SetVisibility(false);

    static ConstructorHelpers::FObjectFinder<UAnimSequence> IdleAsset(
        TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle_B.MTN_N_Idle_B"));
    if (IdleAsset.Succeeded()) IdleAnim = IdleAsset.Object;

    static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkAsset(
        TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Walk_F_VarB.MTN_N_Walk_F_VarB"));
    if (WalkAsset.Succeeded()) WalkAnim = WalkAsset.Object;
}

void AHydeMetaHumanActor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    RefreshAssemblyAndProps();
}

void AHydeMetaHumanActor::BeginPlay()
{
    Super::BeginPlay();
    RefreshAssemblyAndProps();
}

void AHydeMetaHumanActor::ConfigureWardrobe(EHydeWardrobePreset Preset, int32 HairStyleIndex)
{
    WardrobePreset = Preset;
    IdentityIndex = HairStyleIndex;
    RefreshAssemblyAndProps();
}

void AHydeMetaHumanActor::SetStance(EHydeCharacterStance NewStance)
{
    Stance = NewStance;
    bEnableForensicCrouchPose = (Stance == EHydeCharacterStance::ForensicKneel);
    bStartWalking = (Stance == EHydeCharacterStance::StrollWalk ||
                     Stance == EHydeCharacterStance::BriskHurry ||
                     Stance == EHydeCharacterStance::UmbrellaStroll);
    RefreshAssemblyAndProps();
}

void AHydeMetaHumanActor::ShowSpeechBubble(const FString& Line, float DurationSeconds)
{
    ActiveSpeechText = Line;
    if (UWorld* W = GetWorld())
    {
        SpeechExpireTime = W->GetTimeSeconds() + static_cast<double>(DurationSeconds);
    }
}

FString AHydeMetaHumanActor::GetActiveSpeechText(double WorldTimeSeconds) const
{
    if (ActiveSpeechText.IsEmpty() || WorldTimeSeconds > SpeechExpireTime)
    {
        return TEXT("");
    }
    return ActiveSpeechText;
}

void AHydeMetaHumanActor::AttachPhoneProp()
{
    if (!RightHandProp || !BodyMesh) return;
    UStaticMesh* DeviceMesh = (WardrobePreset == EHydeWardrobePreset::AshgrovePD)
        ? LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_vintage_radio_transceiver.SM_PH_vintage_radio_transceiver"))
        : LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroWeaponsV8/SM_Obj_BurnerPhone_HQ.SM_Obj_BurnerPhone_HQ"));
    if (!DeviceMesh) DeviceMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_cigarette_case.SM_PH_cigarette_case"));
    if (DeviceMesh)
    {
        RightHandProp->AttachToComponent(BodyMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName(TEXT("hand_r")));
        RightHandProp->SetStaticMesh(DeviceMesh);
        if (WardrobePreset == EHydeWardrobePreset::AshgrovePD)
        {
            RightHandProp->SetRelativeLocation(FVector(5.5f, 3.0f, -1.0f));
            RightHandProp->SetRelativeRotation(FRotator(8.0f, 85.0f, 0.0f));
            RightHandProp->SetRelativeScale3D(FVector(0.24f)); // Realistic handheld NYPD patrol walkie-talkie!
        }
        else
        {
            RightHandProp->SetRelativeLocation(FVector(5.8f, 3.0f, 1.5f));
            RightHandProp->SetRelativeRotation(FRotator(14.0f, 80.0f, 0.0f));
            RightHandProp->SetRelativeScale3D(FVector(0.95f));
        }
        RightHandProp->SetVisibility(true);
    }
}

FString AHydeMetaHumanActor::InteractDialogue(bool bPlayerBloody, bool bBlackoutActive, bool bDetectiveMode)
{
    if (IsDowned()) return TEXT("");
    if (AiState == EHydeNpcAiState::CallingPolice || AiState == EHydeNpcAiState::Fleeing)
    {
        return ActiveSpeechText;
    }

    bAmbientPatrolWalk = false;
    AiState = EHydeNpcAiState::Talking;
    SetWalkingState(false);

    // Face player naturally
    if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
    {
        const FVector ToPlayer = PlayerPawn->GetActorLocation() - GetActorLocation();
        if (!ToPlayer.IsNearlyZero())
        {
            SetActorRotation(FRotator(0.0f, ToPlayer.Rotation().Yaw, 0.0f));
        }
    }

    FString Spoken;
    if (bPlayerBloody)
    {
        Spoken = DialogueAlertLine;
        TriggerWitnessAlarm(GetActorLocation(), true);
        return FString::Printf(TEXT("%s: \"%s\""), *DisplayName, *Spoken);
    }
    else if (bBlackoutActive)
    {
        Spoken = TEXT("Whole block just went dark—somebody hit the breaker behind Corliss Hall!");
    }
    else if (bDetectiveMode && WardrobePreset == EHydeWardrobePreset::AshgrovePD)
    {
        Spoken = TEXT("Perimeter's locked, Detective. Luminol popped strong right behind Sal's Diner.");
    }
    else
    {
        Spoken = (DialogueCounter % 2 == 0) ? DialogueLine1 : DialogueLine2;
        ++DialogueCounter;
    }

    ShowSpeechBubble(FString::Printf(TEXT("%s: \"%s\""), *DisplayName, *Spoken), 6.5f);
    return ActiveSpeechText;
}

void AHydeMetaHumanActor::TriggerWitnessAlarm(const FVector& CrimeLocation, bool bPreferCallPolice)
{
    if (IsDowned() || bEnableForensicCrouchPose) return;

    bAmbientPatrolWalk = false;
    bHoldUmbrella = false;

    if (WardrobePreset == EHydeWardrobePreset::AshgrovePD)
    {
        AiState = EHydeNpcAiState::Investigating;
        InvestigateTarget = CrimeLocation;
        SetStance(EHydeCharacterStance::BriskHurry);
        ShowSpeechBubble(TEXT("Ashgrove PD: \"Dispatch, disturbance on my location—moving in!\""), 6.0f);
        return;
    }

    if (bPreferCallPolice)
    {
        AiState = EHydeNpcAiState::CallingPolice;
        CallPoliceTimer = 0.0f;
        bPoliceCallCompleted = false;
        const FVector ToCrime = CrimeLocation - GetActorLocation();
        if (!ToCrime.IsNearlyZero())
        {
            SetActorRotation(FRotator(0.0f, ToCrime.Rotation().Yaw, 0.0f));
        }
        Stance = EHydeCharacterStance::PhoneTalk;
        bStartWalking = false;
        bAnimInitialized = false;
        const FIdentitySpec Spec = GetIdentitySpec(IdentityIndex);
        const bool bFemale = Spec.bIsFemale;
        if (UAnimSequence* PhoneAnim = ResolveAnimForStance(bFemale, EHydeCharacterStance::PhoneTalk))
        {
            if (BodyMesh)
            {
                BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
                BodyMesh->OverrideAnimationData(PhoneAnim, true, true, 0.1f, 1.15f);
            }
        }
        AttachPhoneProp();
        ShowSpeechBubble(FString::Printf(TEXT("%s [911]: \"OH GOD! Somebody attacked someone—send police!\""), *DisplayName), 7.5f);
    }
    else
    {
        AiState = EHydeNpcAiState::Fleeing;
        FleeDir = (GetActorLocation() - CrimeLocation).GetSafeNormal2D();
        if (FleeDir.IsNearlyZero()) FleeDir = FVector::ForwardVector;
        SetActorRotation(FleeDir.Rotation());
        Stance = EHydeCharacterStance::BriskHurry;
        bStartWalking = true;
        bAnimInitialized = false;
        SetWalkingState(true);
        SetWalkSpeedRatio(295.0f);
        if (RightHandProp) RightHandProp->SetVisibility(false);
        ShowSpeechBubble(FString::Printf(TEXT("%s: \"Stay away from me! Help!\""), *DisplayName), 5.5f);
    }
}

void AHydeMetaHumanActor::ApplyGroundedDownedPose()
{
    if (!PoseDriver || !BodyMesh) return;

    // Seed PoseDriver from natural idle, then lay flat on wet ground in realistic unconscious/downed sprawl!
    if (IdleAnim)
    {
        BodyMesh->SetLeaderPoseComponent(nullptr);
        BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        BodyMesh->OverrideAnimationData(IdleAnim, true, true, 0.1f, 1.0f);
        BodyMesh->TickAnimation(0.02f, false);
        BodyMesh->RefreshBoneTransforms();
        PoseDriver->CopyPoseFromSkeletalComponent(BodyMesh);
        PoseDriver->RefreshBoneTransforms();
        PoseDriver->FinalizeBoneTransform();
    }

    // Rotate pelvis back -86 deg onto wet asphalt/cobbles and drop flush to ground (Z ≈ 15cm)!
    const float PelvisZ = PoseDriver->GetBoneTransformByName(FName(TEXT("pelvis")), EBoneSpaces::ComponentSpace).GetLocation().Z;
    const float DropZ = (PelvisZ > 40.0f) ? (15.0f - PelvisZ) : -79.0f;
    TranslateSingleBoneCS(PoseDriver, FName(TEXT("pelvis")), FVector(0.0f, 0.0f, DropZ));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("pelvis")), FQuat(FVector(1.0f, 0.0f, 0.0f), FMath::DegreesToRadians(-87.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("pelvis")), FQuat(FVector(0.0f, 1.0f, 0.0f), FMath::DegreesToRadians(11.0f)));

    // Natural asymmetric limp sprawl (slightly flexed left hip/knee, relaxed splayed right elbow, natural head rest — ZERO stiff plank!)
    RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_01")), FQuat(FVector(0.0f, 0.0f, 1.0f), FMath::DegreesToRadians(-10.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_02")), FQuat(FVector(1.0f, 0.0f, 0.0f), FMath::DegreesToRadians(8.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("thigh_l")),  FQuat(FVector(1.0f, 0.0f, 0.0f), FMath::DegreesToRadians(-18.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("calf_l")),   FQuat(FVector(1.0f, 0.0f, 0.0f), FMath::DegreesToRadians(42.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("thigh_r")),  FQuat(FVector(0.0f, 0.0f, 1.0f), FMath::DegreesToRadians(-12.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("calf_r")),   FQuat(FVector(1.0f, 0.0f, 0.0f), FMath::DegreesToRadians(18.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("upperarm_l")), FQuat(FVector(0.0f, 0.0f, 1.0f), FMath::DegreesToRadians(-44.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("lowerarm_l")), FQuat(FVector(0.0f, 0.0f, 1.0f), FMath::DegreesToRadians(32.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("upperarm_r")), FQuat(FVector(0.0f, 0.0f, 1.0f), FMath::DegreesToRadians(58.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("lowerarm_r")), FQuat(FVector(0.0f, 0.0f, 1.0f), FMath::DegreesToRadians(-28.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("neck_01")),    FQuat(FVector(0.0f, 0.0f, 1.0f), FMath::DegreesToRadians(34.0f)));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("head")),       FQuat(FVector(1.0f, 0.0f, 0.0f), FMath::DegreesToRadians(12.0f)));
    CurlHandGrip(PoseDriver, true, 24.0f);
    CurlHandGrip(PoseDriver, false, 20.0f);

    PoseDriver->UpdateComponentToWorld();

    BodyMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (TrousersMesh) TrousersMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (ShoesMesh)    ShoesMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (BodySkinMesh) BodySkinMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (FaceMesh)     FaceMesh->SetLeaderPoseComponent(PoseDriver, true);

    // Sync hair groom cleanly to downed head!
    if (HairGroom)
    {
        FTransform RefHeadCS = FTransform::Identity;
        if (const USkinnedAsset* SkAsset = PoseDriver->GetSkinnedAsset())
        {
            const FReferenceSkeleton& RefSkel = SkAsset->GetRefSkeleton();
            const TArray<FTransform>& RefPoses = RefSkel.GetRefBonePose();
            int32 BoneIdx = RefSkel.FindBoneIndex(FName(TEXT("head")));
            while (BoneIdx != INDEX_NONE && RefPoses.IsValidIndex(BoneIdx))
            {
                RefHeadCS = RefHeadCS * RefPoses[BoneIdx];
                BoneIdx = RefSkel.GetParentIndex(BoneIdx);
            }
        }
        const FTransform DownedHeadCS = PoseDriver->GetBoneTransformByName(FName(TEXT("head")), EBoneSpaces::ComponentSpace);
        const FTransform HairWorldTF = (RefHeadCS.Inverse() * DownedHeadCS) * PoseDriver->GetComponentTransform();
        HairGroom->AttachToComponent(RootScene, FAttachmentTransformRules::KeepWorldTransform);
        HairGroom->SetWorldTransform(HairWorldTF);
    }
}

FString AHydeMetaHumanActor::ApplyInterrogationTactic(int32 ChoiceIndex, bool bDetectiveMode, bool bHasPowerBonus)
{
    if (IsDowned()) return TEXT("");
    if (!bDetectiveMode)
    {
        return RespondToChatChoice(ChoiceIndex, bHasPowerBonus, false);
    }

    FString Reply;
    if (ChoiceIndex == 1)
    {
        // Present Physical Evidence -> Safe Compliance Gain (shatters contradictory alibi if physical proof conflicts!)
        InterrogationCompliance = FMath::Clamp(InterrogationCompliance + (HasAlibiContradiction() ? 0.42f : 0.34f), 0.0f, 1.0f);
        InterrogationPanic = FMath::Clamp(InterrogationPanic + (HasAlibiContradiction() ? 0.14f : 0.08f), 0.0f, 1.0f);
        if (HasAlibiContradiction())
        {
            Reply = FString::Printf(TEXT("ALIBI SHATTERED — Wait! How did you pull the %s?! Fine—I saw the charcoal coupe backing straight down Pier 14 with its trunk cracked!"), *ActiveAlibiContradiction);
        }
        else
        {
            Reply = TEXT("Okay—fine! That silver-haired figure dropped a vial by Sal's alley drain right before Circuit 1 blew!");
        }
        AiState = EHydeNpcAiState::Talking;
    }
    else if (ChoiceIndex == 2)
    {
        // Offer Witness Immunity -> Calms Panic, boosts truthful Compliance!
        InterrogationCompliance = FMath::Clamp(InterrogationCompliance + 0.30f, 0.0f, 1.0f);
        InterrogationPanic = FMath::Clamp(InterrogationPanic - 0.16f, 0.0f, 1.0f);
        Reply = TEXT("Keep my name out of the Redhook Ledger and I'll sign the affidavit. He walked with an unnatural heavy limp after the surge.");
        AiState = EHydeNpcAiState::Talking;
    }
    else
    {
        // Enhanced Coercion (Wall Slam / 30Hz Xenon Strobe) -> Spikes Panic & risks Synthetic False Confession!
        InterrogationCompliance = FMath::Clamp(InterrogationCompliance + 0.06f, 0.0f, 1.0f);
        InterrogationPanic = FMath::Clamp(InterrogationPanic + 0.44f, 0.0f, 1.0f);
        SetFacialExpression(2);
        if (UGameInstance* GI = GetGameInstance())
        {
            if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
            {
                Sim->GetRawWorld().InterrogateResident(2, hyde::InterrogationTactic::XenonStrobe30Hz);
            }
        }
        if (InterrogationPanic >= 0.75f && InterrogationCompliance < 0.60f)
        {
            bFalseConfessionTriggered = true;
            Reply = TEXT("STOP THE STROBE! OKAY—I DID IT! I KILLED THEM BEHIND SAL'S DINER—JUST LET ME BREATHE!");
        }
        else
        {
            Reply = TEXT("Get your hands off me! You're breaking procedure—I can't think straight with that strobe!");
        }
        AiState = EHydeNpcAiState::Talking;
    }

    CardiacBpm = FMath::Clamp(72.0f + InterrogationPanic * 118.0f, 64.0f, 196.0f);
    const FString Formatted = FString::Printf(TEXT("%s: \"%s\""), *DisplayName, *Reply);
    ShowSpeechBubble(Formatted, 8.0f);
    return Formatted;
}

void AHydeMetaHumanActor::WipeBloodToLatentLuminol()
{
    if (!BloodPoolMesh) return;
    bBloodWipedLatent = true;
    if (UMaterialInterface* LumMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_LuminolWipe_Crisp.M_AAA_LuminolWipe_Crisp")))
    {
        BloodPoolMesh->SetMaterial(0, LumMat);
    }
}

void AHydeMetaHumanActor::SetBloodOxidationAgeSeconds(float AgeSeconds)
{
    BloodOxidationAgeSec = FMath::Max(0.0f, AgeSeconds);
    if (BloodPoolMID && !bBloodWipedLatent)
    {
        const float Ox = FMath::Clamp(BloodOxidationAgeSec / 900.0f, 0.0f, 1.0f);
        BloodPoolMID->SetScalarParameterValue(TEXT("Oxidation"), Ox);
    }
}

void AHydeMetaHumanActor::InflictAnatomicalLegTrauma()
{
    bLegLimpTrauma = true;
    PatrolSpeedCmPerSec = FMath::Min(PatrolSpeedCmPerSec, 74.0f);
    ShowSpeechBubble(FString::Printf(TEXT("%s: \"Argh—my leg! Can't run!\""), *DisplayName), 4.5f);
}

void AHydeMetaHumanActor::SetDynamicGossipLine(const FString& InRumor, const FString& InAlibiContradiction)
{
    DynamicGossipLine = InRumor;
    if (!InAlibiContradiction.IsEmpty())
    {
        ActiveAlibiContradiction = InAlibiContradiction;
    }
    if (!IsDowned() && !InRumor.IsEmpty())
    {
        AmbientWhisperLine = InRumor;
        DialogueLine2 = InRumor;
    }
}

FString AHydeMetaHumanActor::RespondToChatChoice(int32 ChoiceIndex, bool bHasPowerBonus, bool bPlayerBloody)
{
    if (IsDowned()) return TEXT("");

    FString Reply;
    if (ChoiceIndex == 1)
    {
        // Intelligence: Calm analytical questioning -> extracts concrete alibi/clue intel!
        Reply = DialogueQuestionReply;
        AiState = EHydeNpcAiState::Talking;
    }
    else if (ChoiceIndex == 2)
    {
        // Power: Cold intimidation -> silences 911 witness or extracts secret!
        if (WardrobePreset == EHydeWardrobePreset::AshgrovePD && !bHasPowerBonus)
        {
            Reply = TEXT("Watch your tone, citizen. Keep your hands where I can see them.");
            AiState = EHydeNpcAiState::Curious;
        }
        else
        {
            SilenceWitness911();
            Reply = DialogueIntimidateReply;
            AiState = EHydeNpcAiState::Talking;
        }
    }
    else
    {
        // Rage: Brutal provocation -> civilians flee in terror, officers move in!
        Reply = DialogueThreatenReply;
        if (WardrobePreset == EHydeWardrobePreset::AshgrovePD)
        {
            TriggerWitnessAlarm(GetActorLocation(), false);
        }
        else
        {
            TriggerWitnessAlarm(GetActorLocation(), false);
        }
    }

    const FString Formatted = FString::Printf(TEXT("%s: \"%s\""), *DisplayName, *Reply);
    ShowSpeechBubble(Formatted, 7.0f);
    return Formatted;
}

bool AHydeMetaHumanActor::SilenceWitness911()
{
    if (AiState == EHydeNpcAiState::CallingPolice)
    {
        AiState = EHydeNpcAiState::Talking;
        CallPoliceTimer = 0.0f;
        bPoliceCallCompleted = false;
        if (RightHandProp) RightHandProp->SetVisibility(false);
        ShowSpeechBubble(FString::Printf(TEXT("%s: \"Okay! Phone's off—I won't say a word!\""), *DisplayName), 5.5f);
        return true;
    }
    return false;
}

void AHydeMetaHumanActor::TriggerPoisonedDelayed(float DelaySeconds)
{
    if (IsDowned() || PoisonCountdown > 0.0f) return;
    PoisonCountdown = FMath::Max(1.0f, DelaySeconds);
    ShowSpeechBubble(FString::Printf(TEXT("%s: \"Ugh... something tastes bitter in this coffee...\""), *DisplayName), 4.0f);
}

void AHydeMetaHumanActor::HideBodyInContainer()
{
    if (!IsDowned()) return;
    bBodyHiddenInContainer = true;
    SetActorHiddenInGame(true);
    SetActorEnableCollision(false);
    if (BloodPoolMesh) BloodPoolMesh->SetVisibility(false);
    ActiveSpeechText.Empty();
}

void AHydeMetaHumanActor::TriggerDownedState(const FVector& HitFromDir, bool bLethal, float BloodPoolScale)
{
    if (IsDowned()) return;

    AiState = EHydeNpcAiState::Downed;
    PoisonCountdown = -1.0f;
    bAmbientPatrolWalk = false;
    bHoldUmbrella = false;
    bStartWalking = false;

    if (RightHandProp) RightHandProp->SetVisibility(false);
    if (LeftHandProp)  LeftHandProp->SetVisibility(false);

    if (!HitFromDir.IsNearlyZero())
    {
        SetActorRotation(FRotator(0.0f, HitFromDir.Rotation().Yaw, 0.0f));
    }

    ApplyGroundedDownedPose();

    if (bLethal && BloodPoolScale > 0.05f && BloodPoolMesh)
    {
        if (UStaticMesh* PlaneSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")))
        {
            BloodPoolMesh->SetStaticMesh(PlaneSM);
            BloodPoolMesh->SetRelativeLocation(FVector(-42.0f, 0.0f, 1.4f));
            BloodPoolMesh->SetRelativeScale3D(FVector(1.85f * BloodPoolScale, 1.55f * BloodPoolScale, 1.0f));
            UMaterialInterface* BloodMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_WetBloodPool.M_AAA_WetBloodPool"));
            if (!BloodMat) BloodMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_LuminolWipe_Crisp.M_AAA_LuminolWipe_Crisp"));
            if (BloodMat)
            {
                BloodPoolMID = UMaterialInstanceDynamic::Create(BloodMat, this);
                BloodPoolMesh->SetMaterial(0, BloodPoolMID ? static_cast<UMaterialInterface*>(BloodPoolMID.Get()) : BloodMat);
            }
            BloodOxidationAgeSec = 0.0f;
            bBloodWipedLatent = false;
            BloodPoolMesh->SetVisibility(true);
        }
    }

    ShowSpeechBubble(bLethal ? TEXT("[DOWNED · FORENSIC EVIDENCE LEFT]") : TEXT("[SUBDUED · UNCONSCIOUS]"), 4.5f);
}

void AHydeMetaHumanActor::BeginSynchronizedTakedown(int32 MethodRaw, const FVector& AttackerLoc, const FVector& AttackerFwd)
{
    if (IsDowned() || bEnableForensicCrouchPose) return;
    bInTakedownSequence = true;
    bAmbientPatrolWalk = false;
    bHoldUmbrella = false;
    bStartWalking = false;
    if (RightHandProp) RightHandProp->SetVisibility(false);
    if (LeftHandProp)  LeftHandProp->SetVisibility(false);

    // For rear stealth takedowns (Chokehold/Garrote/Blade), align victim cleanly facing away from attacker so limbs lock anatomically!
    const bool bRearStealth = (MethodRaw == 0 || MethodRaw == 1 || MethodRaw == 3);
    if (bRearStealth)
    {
        SetActorRotation(FRotator(0.0f, AttackerFwd.Rotation().Yaw, 0.0f));
    }
    SetFacialExpression(2); // Panicked struggle expression
    ShowSpeechBubble(MethodRaw == 1 ? FString::Printf(TEXT("%s: \"Ghk—!\""), *DisplayName)
                   : (MethodRaw == 3 ? FString::Printf(TEXT("%s: \"Mmph—!\""), *DisplayName)
                                     : FString::Printf(TEXT("%s: \"Argh—!\""), *DisplayName)), 2.2f);
}

FVector AHydeMetaHumanActor::GetWorldBoneLocation(FName BoneName) const
{
    if (PoseDriver && PoseDriver->GetBoneIndex(BoneName) != INDEX_NONE)
    {
        return PoseDriver->GetBoneLocationByName(BoneName, EBoneSpaces::WorldSpace);
    }
    if (BodyMesh && BodyMesh->GetBoneIndex(BoneName) != INDEX_NONE)
    {
        return BodyMesh->GetBoneLocation(BoneName);
    }
    return GetActorLocation() + FVector(0.0, 0.0, 148.0);
}

void AHydeMetaHumanActor::UpdateSynchronizedTakedownPose(int32 MethodRaw, float Alpha, const FVector& AttackerLoc, const FVector& AttackerFwd)
{
    if (!bInTakedownSequence || !PoseDriver || !BodyMesh) return;
    const float A = FMath::Clamp(Alpha, 0.0f, 1.0f);

    // Pin victim cleanly at coiled close-quarters contact separation (TeleportPhysics -> natural ~35 deg elbow bend, zero clipping!)
    if (MethodRaw == 0 || MethodRaw == 1 || MethodRaw == 3)
    {
        const float Sep = (MethodRaw == 1) ? 40.0f : ((MethodRaw == 3) ? 42.0f : 39.0f);
        const FVector LockedPos(AttackerLoc.X + AttackerFwd.X * Sep,
                                AttackerLoc.Y + AttackerFwd.Y * Sep,
                                FMath::Max(2.0, AttackerLoc.Z - 88.0));
        SetActorLocationAndRotation(LockedPos, FRotator(0.0f, AttackerFwd.Rotation().Yaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
    }

    if (IdleAnim)
    {
        BodyMesh->SetLeaderPoseComponent(nullptr);
        BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        BodyMesh->OverrideAnimationData(IdleAnim, true, true, 0.12f, 1.0f);
        BodyMesh->TickAnimation(0.01f, false);
        BodyMesh->RefreshBoneTransforms();
        PoseDriver->CopyPoseFromSkeletalComponent(BodyMesh);
        PoseDriver->RefreshBoneTransforms();
        PoseDriver->FinalizeBoneTransform();
    }

    if (MethodRaw == 1 || MethodRaw == 0)
    {
        // GARROTE WIRE / CHOKEHOLD STRUGGLE: Subtle upright arch (never clipping backward into attacker!), head thrown up gasping, BOTH hands clawing right at own neck/wire!
        const float Struggle = FMath::Sin(A * PI * 1.15f);
        const float KneeDrop = FMath::Max(0.0f, (A - 0.58f) / 0.42f) * 26.0f;
        TranslateSingleBoneCS(PoseDriver, FName(TEXT("pelvis")), FVector(0.0f, 0.0f, -KneeDrop));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_01")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(4.0f * Struggle)));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_02")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(5.0f * Struggle)));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("neck_01")),  FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(16.0f * Struggle)));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("head")),     FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(12.0f * Struggle)));
        PoseDriver->RefreshBoneTransforms();

        const FVector NeckPos = PoseDriver->GetBoneTransformByName(FName(TEXT("neck_01")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector ShR     = PoseDriver->GetBoneTransformByName(FName(TEXT("upperarm_r")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector ShL     = PoseDriver->GetBoneTransformByName(FName(TEXT("upperarm_l")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector ThroatL = NeckPos + FVector( 10.5f,  9.0f, -2.0f);
        const FVector ThroatR = NeckPos + FVector(-10.5f,  9.0f, -2.0f);
        SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")), ThroatL, ShL + FVector(34.0f, 16.0f, -18.0f));
        SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")), ThroatR, ShR + FVector(-34.0f, 16.0f, -18.0f));
        CurlHandGrip(PoseDriver, true, 64.0f);
        CurlHandGrip(PoseDriver, false, 64.0f);

        if (KneeDrop > 1.0f)
        {
            const FVector FootL = PoseDriver->GetBoneTransformByName(FName(TEXT("foot_l")), EBoneSpaces::ComponentSpace).GetLocation();
            const FVector FootR = PoseDriver->GetBoneTransformByName(FName(TEXT("foot_r")), EBoneSpaces::ComponentSpace).GetLocation();
            SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("thigh_l")), FName(TEXT("calf_l")), FName(TEXT("foot_l")), FVector(FootL.X, FootL.Y, 9.0f), FootL + FVector(6.0f, 58.0f, 36.0f));
            SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("thigh_r")), FName(TEXT("calf_r")), FName(TEXT("foot_r")), FVector(FootR.X, FootR.Y, 9.0f), FootR + FVector(-6.0f, 58.0f, 36.0f));
        }
    }
    else if (MethodRaw == 3)
    {
        // ARTERIAL BLADE TAKEDOWN: Head pulled back against attacker's left jaw-clamp, right arm dropped defensive so right neck & 2K blade stay crystal clear!
        const float Recoil = FMath::Sin(FMath::Min(1.0f, A * 1.25f) * PI * 0.5f);
        TranslateSingleBoneCS(PoseDriver, FName(TEXT("pelvis")), FVector(0.0f, 2.0f * Recoil, -10.0f * A));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_02")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(5.0f * Recoil)));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_03")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(-10.0f * Recoil)));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("neck_01")),  FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(14.0f * Recoil)));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("head")),     FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(10.0f * Recoil)));
        PoseDriver->RefreshBoneTransforms();

        const FVector NeckPos = PoseDriver->GetBoneTransformByName(FName(TEXT("neck_01")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector ShR     = PoseDriver->GetBoneTransformByName(FName(TEXT("upperarm_r")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector ShL     = PoseDriver->GetBoneTransformByName(FName(TEXT("upperarm_l")), EBoneSpaces::ComponentSpace).GetLocation();
        SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")), NeckPos + FVector(12.0f, 10.0f, 4.0f), ShL + FVector(34.0f, 14.0f, -14.0f));
        SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")), ShR + FVector(-18.0f, 16.0f, -26.0f), ShR + FVector(-30.0f, -8.0f, -22.0f));
        CurlHandGrip(PoseDriver, true, 48.0f);
        CurlHandGrip(PoseDriver, false, 58.0f);
    }
    else
    {
        const FVector ShR = PoseDriver->GetBoneTransformByName(FName(TEXT("upperarm_r")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector ShL = PoseDriver->GetBoneTransformByName(FName(TEXT("upperarm_l")), EBoneSpaces::ComponentSpace).GetLocation();
        // HEAVY BLUNT / SUPPRESSED PISTOL IMPACT RECOIL: Sharp thoracic knockback whip before collapsing!
        const float Impact = FMath::Clamp((A - 0.25f) / 0.75f, 0.0f, 1.0f);
        TranslateSingleBoneCS(PoseDriver, FName(TEXT("pelvis")), FVector(0.0f, -18.0f * Impact, -26.0f * Impact));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_01")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(24.0f * Impact)));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_02")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(18.0f * Impact)));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("neck_01")),  FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(26.0f * Impact)));
        SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")), ShL + FVector(22.0f, 26.0f, 8.0f * Impact), ShL + FVector(30.0f, -10.0f, -20.0f));
        SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")), ShR + FVector(-22.0f, 26.0f, 8.0f * Impact), ShR + FVector(-30.0f, -10.0f, -20.0f));
    }

    PoseDriver->UpdateComponentToWorld();
    BodyMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (TrousersMesh) TrousersMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (ShoesMesh)    ShoesMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (BodySkinMesh) BodySkinMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (FaceMesh)     FaceMesh->SetLeaderPoseComponent(PoseDriver, true);
}

void AHydeMetaHumanActor::FinishSynchronizedTakedown(const FVector& HitDir, bool bLethal, float BloodScale,
                                                      const FString& CauseOfDeath, const FString& WeaponSig,
                                                      float CulpritMassKg, bool bHasBallistic, const FVector& BallisticOrigin)
{
    bInTakedownSequence = false;
    AutopsyRecord.bValid = true;
    AutopsyRecord.CauseOfDeath = CauseOfDeath;
    AutopsyRecord.WeaponSignature = WeaponSig;
    AutopsyRecord.CulpritMassKg = CulpritMassKg;
    AutopsyRecord.bHasBallisticTrajectory = bHasBallistic;
    AutopsyRecord.BallisticOriginWorld = BallisticOrigin;
    AutopsyRecord.ImpactPointWorld = GetActorLocation() + FVector(0.0, 0.0, 22.0);
    AutopsyRecord.bHasLatentUVSweat = (CulpritMassKg >= 100.0f);
    AutopsyRecord.TraceDnaMatch = (CulpritMassKg >= 100.0f)
        ? TEXT("CHEM-06 UV Sweat + Steel-Silver Hair Fiber")
        : TEXT("Steel-Silver Hair Fiber · Wet Obsidian Leather Thread");
    TriggerDownedState(HitDir, bLethal, BloodScale);
}

void AHydeMetaHumanActor::MarkForensicEvidenceTagged(int32 TagNum)
{
    AutopsyRecord.bEvidenceTagged = true;
    AutopsyRecord.EvidenceTagNumber = TagNum;
}

void AHydeMetaHumanActor::UpdateLivingNpcAwareness(float DeltaSeconds)
{
    if (bEnableForensicCrouchPose || IsDowned() || bInTakedownSequence || bIsHostageShield) return;
    if (AiState == EHydeNpcAiState::CallingPolice || AiState == EHydeNpcAiState::Fleeing || AiState == EHydeNpcAiState::Talking) return;

    if (SuspicionWarnCooldown > 0.0f) SuspicionWarnCooldown = FMath::Max(0.0f, SuspicionWarnCooldown - DeltaSeconds);

    APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
    AHydeCharacter* PlayerChar = Cast<AHydeCharacter>(PlayerPawn);
    if (!PlayerChar || PlayerChar->IsHidden() || PlayerChar->IsDetectiveRoleActive()) return;

    const FVector ToPlayer = PlayerChar->GetActorLocation() - GetActorLocation();
    const float Dist2D = ToPlayer.Size2D();
    if (Dist2D > 950.0f)
    {
        SuspicionLevel = FMath::Max(0.0f, SuspicionLevel - DeltaSeconds * 0.25f);
        if (AiState == EHydeNpcAiState::Curious && SuspicionLevel <= 0.05f)
        {
            AiState = EHydeNpcAiState::Routine;
            SetFacialExpression(0);
            if (bAmbientPatrolWalk) SetWalkingState(true);
        }
        return;
    }

    const bool bBloody = PlayerChar->IsLocallyBloody();
    const EHydeKillMethod Equip = PlayerChar->GetActiveKillMethod();
    const bool bArmedVisible = (Equip == EHydeKillMethod::CombatBlade ||
                                Equip == EHydeKillMethod::HeavyBlunt ||
                                Equip == EHydeKillMethod::SuppressedPistol) && !PlayerChar->IsDrivingLocalVehicle();
    const bool bDragging = PlayerChar->IsDraggingBody();

    float GainRate = 0.0f;
    if (bDragging && Dist2D < 820.0f) GainRate = 1.65f;
    else if (bBloody && Dist2D < 620.0f) GainRate = 0.85f;
    else if (bArmedVisible && Dist2D < 480.0f) GainRate = 0.55f;

    if (GainRate > 0.0f)
    {
        SuspicionLevel = FMath::Clamp(SuspicionLevel + GainRate * DeltaSeconds, 0.0f, 1.0f);
        if (SuspicionLevel >= 0.35f && AiState == EHydeNpcAiState::Routine)
        {
            AiState = EHydeNpcAiState::Curious;
            SetWalkingState(false);
            SetFacialExpression(3); // Suspicious stare
            if (SuspicionWarnCooldown <= 0.0f)
            {
                SuspicionWarnCooldown = 7.5f;
                const FString Line = bDragging ? TEXT("Wait—are you dragging somebody?!")
                                   : (bBloody  ? TEXT("Hold on—is that blood on your coat?!")
                                               : TEXT("Hey—keep that weapon away from me!"));
                ShowSpeechBubble(FString::Printf(TEXT("%s: \"%s\""), *DisplayName, *Line), 4.5f);
            }
        }
        if (AiState == EHydeNpcAiState::Curious)
        {
            const FRotator LookRot(0.0f, ToPlayer.Rotation().Yaw, 0.0f);
            SetActorRotation(FMath::RInterpTo(GetActorRotation(), LookRot, DeltaSeconds, 5.5f));
        }
        if (SuspicionLevel >= 0.98f)
        {
            TriggerWitnessAlarm(PlayerChar->GetActorLocation(), (IdentityIndex % 2 == 0));
        }
    }
    else
    {
        SuspicionLevel = FMath::Max(0.0f, SuspicionLevel - DeltaSeconds * 0.28f);
    }
}

void AHydeMetaHumanActor::UpdateDraggedPosition(const FVector& CarrierLoc, const FVector& CarrierFwd, float DeltaSeconds, bool bPowerShoulderCarry)
{
    if (!IsDowned() || bBodyHiddenInContainer) return;
    const FVector TargetLoc = bPowerShoulderCarry
        ? (CarrierLoc - CarrierFwd * 46.0f + FVector(0.0, 0.0, 48.0))
        : (CarrierLoc - CarrierFwd * 88.0f);
    const double TargetZ = bPowerShoulderCarry ? (CarrierLoc.Z - 30.0) : FMath::Max(1.0, CarrierLoc.Z - 88.0);
    FVector NewLoc = FMath::VInterpTo(GetActorLocation(), FVector(TargetLoc.X, TargetLoc.Y, TargetZ), DeltaSeconds, bPowerShoulderCarry ? 12.0f : 7.5f);
    NewLoc.Z = TargetZ;
    const FRotator TargetRot(0.0f, CarrierFwd.Rotation().Yaw, 0.0f);
    SetActorLocationAndRotation(NewLoc, FMath::RInterpTo(GetActorRotation(), TargetRot, DeltaSeconds, 7.0f));
}

UAnimSequence* AHydeMetaHumanActor::ResolveAnimForStance(bool bIsFemale, EHydeCharacterStance InStance) const
{
    const TCHAR* Path = nullptr;
    if (bIsFemale)
    {
        switch (InStance)
        {
            case EHydeCharacterStance::StrollWalk:
            case EHydeCharacterStance::UmbrellaStroll:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/FTN_Set/FTN_N_Walk_F_VarB.FTN_N_Walk_F_VarB");
                break;
            case EHydeCharacterStance::BriskHurry:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/FTN_Set/FTN_N_Walk_F_Quickly.FTN_N_Walk_F_Quickly");
                break;
            case EHydeCharacterStance::PhoneTalk:
            case EHydeCharacterStance::PhoneLook:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/FTN_Set/FTN_CellPhoneIdle_1.FTN_CellPhoneIdle_1");
                break;
            case EHydeCharacterStance::WitnessAnxious:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/FTN_Set/FTN_N_Idle_VarC.FTN_N_Idle_VarC");
                break;
            default:
                Path = (IdentityIndex % 2 == 0)
                    ? TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/FTN_Set/FTN_N_Idle_VarA.FTN_N_Idle_VarA")
                    : TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/FTN_Set/FTN_N_Idle_VarB.FTN_N_Idle_VarB");
                break;
        }
    }
    else
    {
        switch (InStance)
        {
            case EHydeCharacterStance::StrollWalk:
            case EHydeCharacterStance::UmbrellaStroll:
                Path = (IdentityIndex % 2 == 0)
                    ? TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Walk_F_VarB.MTN_N_Walk_F_VarB")
                    : TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Walk_F_VarE.MTN_N_Walk_F_VarE");
                break;
            case EHydeCharacterStance::BriskHurry:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_N_WalkQuickly_F.MTN_N_WalkQuickly_F");
                break;
            case EHydeCharacterStance::PhoneTalk:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_Phone_Talk_A.MTN_Phone_Talk_A");
                break;
            case EHydeCharacterStance::PhoneLook:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_Phone_LookAt_A.MTN_Phone_LookAt_A");
                break;
            case EHydeCharacterStance::OfficerInterview:
            case EHydeCharacterStance::ClipboardInspect:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle_D.MTN_N_Idle_D");
                break;
            case EHydeCharacterStance::SocialChat:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle_C.MTN_N_Idle_C");
                break;
            case EHydeCharacterStance::GuardRadioWatch:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_Phone_LookAt_A.MTN_Phone_LookAt_A");
                break;
            case EHydeCharacterStance::WitnessAnxious:
            case EHydeCharacterStance::CowerFear:
                Path = TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle_E.MTN_N_Idle_E");
                break;
            default:
                Path = (IdentityIndex % 2 == 0)
                    ? TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle_B.MTN_N_Idle_B")
                    : TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle_C.MTN_N_Idle_C");
                break;
        }
    }
    if (Path)
    {
        if (UAnimSequence* Loaded = LoadObject<UAnimSequence>(nullptr, Path)) return Loaded;
    }
    return bStartWalking ? WalkAnim.Get() : IdleAnim.Get();
}

void AHydeMetaHumanActor::RefreshAssemblyAndProps()
{
    const FIdentitySpec Spec = GetIdentitySpec(IdentityIndex);
    const bool bFemale = Spec.bIsFemale && WardrobePreset != EHydeWardrobePreset::DetectiveTrench &&
                         WardrobePreset != EHydeWardrobePreset::KillerObsidian &&
                         WardrobePreset != EHydeWardrobePreset::AshgrovePD;
    const bool bIsHeroCharacter = (WardrobePreset == EHydeWardrobePreset::DetectiveTrench ||
                                   WardrobePreset == EHydeWardrobePreset::KillerObsidian);

    const TCHAR* CoatMeshPath = bFemale
        ? TEXT("/Game/CitySampleCrowd/Character/Female/NormalWeight/Meshes/f_tal_nrw_turtleneck_blazer.f_tal_nrw_turtleneck_blazer")
        : TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_buttonDown_blazer.m_tal_nrw_buttonDown_blazer");
    const TCHAR* SlacksMeshPath = bFemale
        ? TEXT("/Game/CitySampleCrowd/Character/Female/NormalWeight/Meshes/f_tal_nrw_slacks_belt.f_tal_nrw_slacks_belt")
        : TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_slacks_belt.m_tal_nrw_slacks_belt");
    const TCHAR* ShoesMeshPath = bFemale
        ? TEXT("/Game/CitySampleCrowd/Character/Female/NormalWeight/Meshes/f_tal_nrw_oxfords.f_tal_nrw_oxfords")
        : TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_oxfords.m_tal_nrw_oxfords");
    const TCHAR* SkinMeshPath = bFemale
        ? TEXT("/Game/CitySampleCrowd/Character/Female/NormalWeight/Meshes/f_tal_nrw_body.f_tal_nrw_body")
        : TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_body.m_tal_nrw_body");

    const TCHAR* CoatMatPath  = TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Ped_Coat_Charcoal.MI_AAA_Ped_Coat_Charcoal");
    const TCHAR* ShirtMatPath = nullptr;
    const TCHAR* SlacksMatPath = TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Killer_Slacks.MI_AAA_Killer_Slacks");
    bool bEnableBeard = false;

    switch (WardrobePreset)
    {
        case EHydeWardrobePreset::KillerObsidian:
            CoatMeshPath = TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_turtleneck_blazer.m_tal_nrw_turtleneck_blazer");
            ShirtMatPath = TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Killer_Turtleneck.MI_AAA_Killer_Turtleneck");
            CoatMatPath  = TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroCoat_BlackLeather.M_AAA_HeroCoat_BlackLeather");
            break;
        case EHydeWardrobePreset::DetectiveTrench:
            CoatMeshPath = TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_turtleneck_blazer.m_tal_nrw_turtleneck_blazer");
            ShirtMatPath = TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Killer_Turtleneck.MI_AAA_Killer_Turtleneck");
            CoatMatPath  = TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroCoat_BlackLeather.M_AAA_HeroCoat_BlackLeather");
            bEnableBeard = true;
            break;
        case EHydeWardrobePreset::AshgrovePD:
            CoatMeshPath  = TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_buttonDown_tie.m_tal_nrw_buttonDown_tie");
            ShirtMatPath  = TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Officer_NavyShirt.MI_AAA_Officer_NavyShirt");
            CoatMatPath   = nullptr;
            SlacksMatPath = TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Officer_NavySlacks.MI_AAA_Officer_NavySlacks");
            break;
        case EHydeWardrobePreset::CivilianOlive:
            CoatMatPath = TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Ped_Coat_Olive.MI_AAA_Ped_Coat_Olive");
            break;
        case EHydeWardrobePreset::CivilianSlate:
            CoatMatPath = TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Ped_Coat_Charcoal.MI_AAA_Ped_Coat_Charcoal");
            break;
        case EHydeWardrobePreset::CivilianChestnut:
            CoatMatPath = TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Ped_Coat_Taupe.MI_AAA_Ped_Coat_Taupe");
            break;
    }

    if (BodyMesh)
    {
        if (USkeletalMesh* CM = LoadObject<USkeletalMesh>(nullptr, CoatMeshPath))
            if (BodyMesh->GetSkeletalMeshAsset() != CM) BodyMesh->SetSkeletalMesh(CM);
        if (ShirtMatPath)
            if (UMaterialInterface* M0 = LoadMatObj(ShirtMatPath)) BodyMesh->SetMaterial(0, M0);
        if (CoatMatPath)
        {
            UMaterialInterface* M1 = LoadMatObj(CoatMatPath);
            if (!M1 && WardrobePreset == EHydeWardrobePreset::DetectiveTrench)
                M1 = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Detective_WetTrench.MI_AAA_Detective_WetTrench"));
            if (!M1 && WardrobePreset == EHydeWardrobePreset::KillerObsidian)
                M1 = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Killer_WetCoat.MI_AAA_Killer_WetCoat"));
            if (M1) BodyMesh->SetMaterial(1, M1);
        }
    }
    if (TrousersMesh)
    {
        if (USkeletalMesh* SM = LoadObject<USkeletalMesh>(nullptr, SlacksMeshPath))
            if (TrousersMesh->GetSkeletalMeshAsset() != SM) TrousersMesh->SetSkeletalMesh(SM);
        if (SlacksMatPath)
            if (UMaterialInterface* MS = LoadMatObj(SlacksMatPath)) TrousersMesh->SetMaterial(0, MS);
    }
    if (ShoesMesh)
    {
        if (USkeletalMesh* ShM = LoadObject<USkeletalMesh>(nullptr, ShoesMeshPath))
            if (ShoesMesh->GetSkeletalMeshAsset() != ShM) ShoesMesh->SetSkeletalMesh(ShM);
    }
    if (BodySkinMesh)
    {
        if (USkeletalMesh* SkM = LoadObject<USkeletalMesh>(nullptr, SkinMeshPath))
            if (BodySkinMesh->GetSkeletalMeshAsset() != SkM) BodySkinMesh->SetSkeletalMesh(SkM);
    }
    if (FaceMesh && Spec.FacePath)
    {
        if (USkeletalMesh* FM = LoadObject<USkeletalMesh>(nullptr, Spec.FacePath))
            if (FaceMesh->GetSkeletalMeshAsset() != FM) FaceMesh->SetSkeletalMesh(FM);
    }
    if (HairGroom && Spec.HairGroomPath)
    {
        if (UGroomAsset* GA = LoadObject<UGroomAsset>(nullptr, Spec.HairGroomPath))
        {
            HairGroom->SetGroomAsset(GA);
            if (Spec.HairBindingPath)
                if (UGroomBindingAsset* GB = LoadObject<UGroomBindingAsset>(nullptr, Spec.HairBindingPath))
                    HairGroom->SetBindingAsset(GB);
            HairGroom->SetForcedLOD(0);
            const bool bIsSideSwept = FString(Spec.HairGroomPath).Contains(TEXT("SideSwept"));
            if (bIsSideSwept) HairGroom->SetUseCards(true);

            UMaterialInterface* ChosenMat = nullptr;
            if (bIsHeroCharacter && bIsSideSwept)
            {
                ChosenMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/MI_Hyde_HeroHair_SteelSilver.MI_Hyde_HeroHair_SteelSilver"));
                if (!ChosenMat) ChosenMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_SilverCards.M_AAA_HeroHair_SilverCards"));
            }
            if (!ChosenMat && bIsSideSwept)
                ChosenMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_Cards.M_AAA_HeroHair_Cards"));
            if (!ChosenMat)
                ChosenMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_Strands.M_AAA_HeroHair_Strands"));
            if (ChosenMat)
                for (int32 SlotIdx = 0; SlotIdx < FMath::Max(3, HairGroom->GetNumMaterials()); ++SlotIdx)
                    HairGroom->SetMaterial(SlotIdx, ChosenMat);
            HairGroom->SetVisibility(true);
        }
    }
    if (BeardGroom)
    {
        if (bEnableBeard && Spec.BeardGroomPath)
        {
            if (UGroomAsset* BA = LoadObject<UGroomAsset>(nullptr, Spec.BeardGroomPath))
            {
                BeardGroom->SetGroomAsset(BA);
                if (Spec.BeardBindingPath)
                    if (UGroomBindingAsset* BB = LoadObject<UGroomBindingAsset>(nullptr, Spec.BeardBindingPath))
                        BeardGroom->SetBindingAsset(BB);
                UMaterialInterface* BeardMat = bIsHeroCharacter
                    ? LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroBeard_SilverStubble.M_AAA_HeroBeard_SilverStubble"))
                    : LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_Strands.M_AAA_HeroHair_Strands"));
                if (!BeardMat) BeardMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_Strands.M_AAA_HeroHair_Strands"));
                if (BeardMat) BeardGroom->SetMaterial(0, BeardMat);
                BeardGroom->SetVisibility(true);
            }
        }
        else
        {
            BeardGroom->SetVisibility(false);
        }
    }

    if (bEnableForensicCrouchPose || Stance == EHydeCharacterStance::ForensicKneel)
    {
        ApplyForensicCrouchPose();
    }
    else
    {
        if (BodyMesh)
        {
            BodyMesh->SetLeaderPoseComponent(nullptr);
            if (TrousersMesh) TrousersMesh->SetLeaderPoseComponent(BodyMesh, true);
            if (ShoesMesh)    ShoesMesh->SetLeaderPoseComponent(BodyMesh, true);
            if (BodySkinMesh) BodySkinMesh->SetLeaderPoseComponent(BodyMesh, true);
            if (FaceMesh)     FaceMesh->SetLeaderPoseComponent(BodyMesh, true);
        }

        EHydeCharacterStance EffStance = Stance;
        if (bStartWalking && EffStance == EHydeCharacterStance::RelaxedIdle)
        {
            EffStance = bHoldUmbrella ? EHydeCharacterStance::UmbrellaStroll : EHydeCharacterStance::StrollWalk;
        }
        if (UAnimSequence* TargetAnim = ResolveAnimForStance(bFemale, EffStance))
        {
            bIsWalking = (EffStance == EHydeCharacterStance::StrollWalk ||
                          EffStance == EHydeCharacterStance::BriskHurry ||
                          EffStance == EHydeCharacterStance::UmbrellaStroll);
            bAnimInitialized = true;
            if (BodyMesh)
            {
                BodyMesh->SetUpdateAnimationInEditor(true);
                BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
                const float StartPhase = FMath::Frac(IdentityIndex * 0.27f + 0.14f);
                BodyMesh->OverrideAnimationData(TargetAnim, true, true, StartPhase, 1.0f);
                BodyMesh->TickAnimation(0.05f, false);
                BodyMesh->RefreshBoneTransforms();
            }
        }

        if (RightHandProp)
        {
            if (bHoldUmbrella)
            {
                if (UStaticMesh* Umb = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroPropsV5/SM_BlackUmbrella_HQ.SM_BlackUmbrella_HQ")))
                {
                    RightHandProp->AttachToComponent(RootScene, FAttachmentTransformRules::KeepRelativeTransform);
                    RightHandProp->SetStaticMesh(Umb);
                    RightHandProp->SetRelativeLocation(FVector(14.0f, 18.0f, 118.0f));
                    RightHandProp->SetRelativeRotation(FRotator(-6.0f, 0.0f, 4.0f));
                    RightHandProp->SetRelativeScale3D(FVector(1.06f));
                    RightHandProp->SetVisibility(true);
                }
            }
            else if (Stance == EHydeCharacterStance::PhoneTalk || Stance == EHydeCharacterStance::PhoneLook || Stance == EHydeCharacterStance::GuardRadioWatch)
            {
                AttachPhoneProp();
            }
            else
            {
                RightHandProp->SetStaticMesh(nullptr);
                RightHandProp->SetVisibility(false);
            }
        }
        if (LeftHandProp)
        {
            if (Stance == EHydeCharacterStance::ClipboardInspect)
            {
                if (UStaticMesh* ClipSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/PolyHavenV10/SM_PH_clipboard.SM_PH_clipboard")))
                {
                    LeftHandProp->AttachToComponent(BodyMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName(TEXT("hand_l")));
                    LeftHandProp->SetStaticMesh(ClipSM);
                    LeftHandProp->SetRelativeLocation(FVector(6.0f, -3.5f, 3.0f));
                    LeftHandProp->SetRelativeRotation(FRotator(24.0f, -80.0f, 12.0f));
                    LeftHandProp->SetRelativeScale3D(FVector(0.95f));
                    LeftHandProp->SetVisibility(true);
                }
            }
            else
            {
                LeftHandProp->SetStaticMesh(nullptr);
                LeftHandProp->SetVisibility(false);
            }
        }
        if (UVBeamCone) UVBeamCone->SetVisibility(false);
        if (UVSpotLight) UVSpotLight->SetIntensity(0.0f);
    }
}

void AHydeMetaHumanActor::ApplyForensicCrouchPose()
{
    if (!PoseDriver || !BodyMesh) return;

    FTransform RefHeadCS = FTransform::Identity;
    if (const USkinnedAsset* SkAsset = PoseDriver->GetSkinnedAsset())
    {
        const FReferenceSkeleton& RefSkel = SkAsset->GetRefSkeleton();
        const TArray<FTransform>& RefPoses = RefSkel.GetRefBonePose();
        int32 BoneIdx = RefSkel.FindBoneIndex(FName(TEXT("head")));
        while (BoneIdx != INDEX_NONE && RefPoses.IsValidIndex(BoneIdx))
        {
            RefHeadCS = RefHeadCS * RefPoses[BoneIdx];
            BoneIdx = RefSkel.GetParentIndex(BoneIdx);
        }
    }

    if (IdleAnim)
    {
        BodyMesh->SetLeaderPoseComponent(nullptr);
        BodyMesh->SetUpdateAnimationInEditor(true);
        BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        BodyMesh->OverrideAnimationData(IdleAnim, true, true, 0.1f, 1.0f);
        BodyMesh->TickAnimation(0.05f, false);
        BodyMesh->RefreshBoneTransforms();
        PoseDriver->CopyPoseFromSkeletalComponent(BodyMesh);
        PoseDriver->RefreshBoneTransforms();
        PoseDriver->FinalizeBoneTransform();
        PoseDriver->UpdateComponentToWorld();
    }

    const float ThighLX = PoseDriver->GetBoneTransformByName(FName(TEXT("thigh_l")), EBoneSpaces::ComponentSpace).GetLocation().X;
    const float SignL = (ThighLX >= 0.0f) ? 1.0f : -1.0f;
    const float SignR = -SignL;

    const float PelvisZBefore = PoseDriver->GetBoneTransformByName(FName(TEXT("pelvis")), EBoneSpaces::ComponentSpace).GetLocation().Z;
    const float PelvisDrop = (PelvisZBefore > 60.0f && PelvisZBefore < 130.0f) ? (46.0f - PelvisZBefore) : -50.0f;
    TranslateSingleBoneCS(PoseDriver, FName(TEXT("pelvis")), FVector(0.0f, 0.0f, PelvisDrop));

    const FQuat Spine1Rot = FQuat(FVector(1.0f, 0.0f, 0.0f), FMath::DegreesToRadians(-11.0f)) *
                            FQuat(FVector(0.0f, 0.0f, 1.0f), FMath::DegreesToRadians(-SignL * 10.0f));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_01")), Spine1Rot);
    RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_03")), FQuat(FVector(1.0f, 0.0f, 0.0f), FMath::DegreesToRadians(-10.0f)));

    const FQuat HeadLook = FQuat(FVector(0.0f, 0.0f, 1.0f), FMath::DegreesToRadians(-SignL * 36.0f)) *
                           FQuat(FVector(1.0f, 0.0f, 0.0f), FMath::DegreesToRadians(-15.0f));
    RotateSingleBoneCS(PoseDriver, FName(TEXT("neck_01")), HeadLook);

    SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("thigh_l")), FName(TEXT("calf_l")), FName(TEXT("foot_l")),
                      FVector(SignL * 15.0f, 30.0f, 9.0f),
                      FVector(SignL * 20.0f, 76.0f, 68.0f));
    AimSingleBoneCS(PoseDriver, FName(TEXT("foot_l")), FName(TEXT("ball_l")), FVector(SignL * 0.10f, 0.99f, -0.06f));

    const FVector ThighRPos = PoseDriver->GetBoneTransformByName(FName(TEXT("thigh_r")), EBoneSpaces::ComponentSpace).GetLocation();
    const FVector GroundKneeR(SignR * 12.0f, 10.0f, 7.5f);
    AimSingleBoneCS(PoseDriver, FName(TEXT("thigh_r")), FName(TEXT("calf_r")), GroundKneeR - ThighRPos);
    AimSingleBoneCS(PoseDriver, FName(TEXT("calf_r")),  FName(TEXT("foot_r")), FVector(SignR * 0.04f, -0.99f, 0.03f));
    AimSingleBoneCS(PoseDriver, FName(TEXT("foot_r")),  FName(TEXT("ball_r")), FVector(0.0f, -0.25f, -0.96f));

    SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")),
                      FVector(SignR * 18.0f, 44.0f, 76.0f),
                      FVector(SignR * 32.0f,  8.0f, 50.0f));
    CurlHandGrip(PoseDriver, true, 56.0f);

    SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")),
                      FVector(SignL * 2.0f, 47.0f, 54.0f),
                      FVector(SignL * 32.0f, 18.0f, 64.0f));
    CurlHandGrip(PoseDriver, false, 52.0f);

    const float FootLZ = PoseDriver->GetBoneTransformByName(FName(TEXT("foot_l")), EBoneSpaces::ComponentSpace).GetLocation().Z - 8.5f;
    const float KneeRZ = PoseDriver->GetBoneTransformByName(FName(TEXT("calf_r")), EBoneSpaces::ComponentSpace).GetLocation().Z - 7.0f;
    const float MinContactZ = FMath::Min(FootLZ, KneeRZ);
    if (MinContactZ > -60.0f && MinContactZ < 60.0f)
    {
        TranslateSingleBoneCS(PoseDriver, FName(TEXT("pelvis")), FVector(0.0f, 0.0f, -MinContactZ));
    }
    PoseDriver->UpdateComponentToWorld();

    BodyMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (TrousersMesh) TrousersMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (ShoesMesh)    ShoesMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (BodySkinMesh) BodySkinMesh->SetLeaderPoseComponent(PoseDriver, true);
    if (FaceMesh)     FaceMesh->SetLeaderPoseComponent(PoseDriver, true);

    const FTransform CrouchedHeadCS = PoseDriver->GetBoneTransformByName(FName(TEXT("head")), EBoneSpaces::ComponentSpace);
    const FTransform HairWorldTF = (RefHeadCS.Inverse() * CrouchedHeadCS) * PoseDriver->GetComponentTransform();
    const FIdentitySpec Spec = GetIdentitySpec(IdentityIndex);
    if (HairGroom && Spec.HairGroomPath)
    {
        HairGroom->AttachToComponent(RootScene, FAttachmentTransformRules::KeepWorldTransform);
        if (UGroomAsset* GA = LoadObject<UGroomAsset>(nullptr, Spec.HairGroomPath)) HairGroom->SetGroomAsset(GA, nullptr, false);
        HairGroom->SetUseCards(true);
        HairGroom->SetForcedLOD(0);
        HairGroom->bUseAttachParentBound = false;
        HairGroom->SetBoundsScale(8.0f);
        HairGroom->SetWorldTransform(HairWorldTF);
        UMaterialInterface* SilverCards = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/MI_Hyde_HeroHair_SteelSilver.MI_Hyde_HeroHair_SteelSilver"));
        if (!SilverCards) SilverCards = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_SilverCards.M_AAA_HeroHair_SilverCards"));
        if (!SilverCards) SilverCards = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_Cards.M_AAA_HeroHair_Cards"));
        if (SilverCards)
            for (int32 SlotIdx = 0; SlotIdx < FMath::Max(3, HairGroom->GetNumMaterials()); ++SlotIdx)
                HairGroom->SetMaterial(SlotIdx, SilverCards);
        HairGroom->SetVisibility(true);
    }
    if (BeardGroom && Spec.BeardGroomPath)
    {
        BeardGroom->AttachToComponent(RootScene, FAttachmentTransformRules::KeepWorldTransform);
        if (UGroomAsset* BA = LoadObject<UGroomAsset>(nullptr, Spec.BeardGroomPath)) BeardGroom->SetGroomAsset(BA, nullptr, false);
        BeardGroom->SetForcedLOD(0);
        BeardGroom->bUseAttachParentBound = false;
        BeardGroom->SetBoundsScale(8.0f);
        BeardGroom->SetWorldTransform(HairWorldTF);
        UMaterialInterface* BeardMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroBeard_SilverStubble.M_AAA_HeroBeard_SilverStubble"));
        if (!BeardMat) BeardMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_Strands.M_AAA_HeroHair_Strands"));
        if (BeardMat) BeardGroom->SetMaterial(0, BeardMat);
        BeardGroom->SetVisibility(true);
    }

    const FVector HandRWorld = PoseDriver->GetBoneTransformByName(FName(TEXT("hand_r")), EBoneSpaces::WorldSpace).GetLocation();
    const FVector HandLWorld = PoseDriver->GetBoneTransformByName(FName(TEXT("hand_l")), EBoneSpaces::WorldSpace).GetLocation();

    if (RightHandProp)
    {
        if (UStaticMesh* Torch = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroPropsV5/SM_UV_Flashlight_HQ.SM_UV_Flashlight_HQ")))
        {
            RightHandProp->AttachToComponent(RootScene, FAttachmentTransformRules::KeepWorldTransform);
            RightHandProp->SetStaticMesh(Torch);
            const FVector SafeRBase = (HandRWorld.Z > GetActorLocation().Z + 35.0 && HandRWorld.Z < GetActorLocation().Z + 145.0)
                ? HandRWorld : GetActorTransform().TransformPosition(FVector(36.0, 14.0, 80.0));
            const FVector AimDir = (ForensicTargetWorldPos - SafeRBase).GetSafeNormal();
            const FVector SafeR = SafeRBase + AimDir * 7.5f + FVector(0.0f, 0.0f, -1.5f);
            const float Dist = FMath::Clamp((ForensicTargetWorldPos - SafeR).Size(), 65.0f, 340.0f);
            RightHandProp->SetWorldLocation(SafeR);
            BaseTorchWorldRot = (ForensicTargetWorldPos - SafeR).Rotation();
            RightHandProp->SetWorldRotation(BaseTorchWorldRot);
            RightHandProp->SetWorldScale3D(FVector(1.26f));
            RightHandProp->SetVisibility(true);

            if (UVBeamCone)
            {
                if (UStaticMesh* ConeSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/Characters/SM_UV_LightBeamCone.SM_UV_LightBeamCone")))
                {
                    UVBeamCone->SetStaticMesh(ConeSM);
                    if (UMaterialInterface* BeamMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_UVBeam_395nm.M_AAA_UVBeam_395nm")))
                        UVBeamCone->SetMaterial(0, BeamMat);
                    UVBeamCone->SetRelativeLocation(FVector(9.6f, 0.0f, 0.0f));
                    UVBeamCone->SetRelativeRotation(FRotator::ZeroRotator);
                    UVBeamCone->SetRelativeScale3D(FVector((Dist * 0.92f) / 115.0f, 0.72f, 0.72f));
                    UVBeamCone->SetVisibility(true);
                }
            }
            if (UVSpotLight)
            {
                UVSpotLight->SetIntensity(175.0f);
                UVSpotLight->SetLightColor(FLinearColor(0.30f, 0.24f, 1.0f));
                UVSpotLight->SetInnerConeAngle(11.0f);
                UVSpotLight->SetOuterConeAngle(26.0f);
                UVSpotLight->SetVolumetricScatteringIntensity(14.0f);
            }
        }
    }
    if (LeftHandProp)
    {
        UStaticMesh* Bottle = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/PolyHavenProps/SM_PH_all_purpose_cleaner.SM_PH_all_purpose_cleaner"));
        if (!Bottle) Bottle = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroPropsV5/SM_Luminol_SprayBottle_HQ.SM_Luminol_SprayBottle_HQ"));
        if (Bottle)
        {
            LeftHandProp->AttachToComponent(RootScene, FAttachmentTransformRules::KeepWorldTransform);
            LeftHandProp->SetStaticMesh(Bottle);
            if (UMaterialInterface* WhiteBottleMat = LoadMatObj(TEXT("/Game/ArtKit/AAA_Mats/M_AAA_LuminolSprayBottle_White.M_AAA_LuminolSprayBottle_White")))
            {
                LeftHandProp->SetMaterial(0, WhiteBottleMat);
            }
            const FVector SafeL = (HandLWorld.Z > GetActorLocation().Z + 20.0 && HandLWorld.Z < GetActorLocation().Z + 125.0)
                ? (HandLWorld + GetActorForwardVector() * 4.5f + FVector(0.0f, 0.0f, -11.5f))
                : GetActorTransform().TransformPosition(FVector(44.0, -4.0, 38.0));
            LeftHandProp->SetWorldLocation(SafeL);
            LeftHandProp->SetWorldRotation(GetActorRotation() + FRotator(0.0f, 10.0f, 0.0f));
            LeftHandProp->SetWorldScale3D(FVector(0.86f));
            LeftHandProp->SetVisibility(true);
        }
    }
}

void AHydeMetaHumanActor::PauseForConversation(const FVector& LookAtPos)
{
    if (IsDowned() || bEnableForensicCrouchPose) return;
    AiState = EHydeNpcAiState::Talking;
    SetWalkingState(false);
    SetFacialExpression(1); // Concerned / attentive noir face
    const FVector ToSpeaker = (LookAtPos - GetActorLocation()).GetSafeNormal2D();
    if (!ToSpeaker.IsNearlyZero())
    {
        SetActorRotation(FRotator(0.0f, ToSpeaker.Rotation().Yaw, 0.0f));
    }
}

void AHydeMetaHumanActor::ResumeFromConversation()
{
    if (AiState == EHydeNpcAiState::Talking)
    {
        AiState = EHydeNpcAiState::Routine;
        SetFacialExpression(0);
        if (bAmbientPatrolWalk)
        {
            SetWalkingState(true);
        }
    }
}

void AHydeMetaHumanActor::SetHostageShieldState(bool bInHostage)
{
    if (IsDowned() || bEnableForensicCrouchPose) return;
    bIsHostageShield = bInHostage;
    if (bInHostage)
    {
        AiState = EHydeNpcAiState::Talking;
        SetWalkingState(false);
        SetFacialExpression(2); // Terrified / angry hostage face!
        if (RightHandProp) RightHandProp->SetVisibility(false); // Drop umbrella / phone immediately when grabbed!
        ShowSpeechBubble(FString::Printf(TEXT("%s: \"Don't shoot! He's got me—please!\""), *DisplayName), 6.0f);
    }
    else
    {
        AiState = EHydeNpcAiState::Fleeing;
        FleeDir = GetActorForwardVector();
        SetWalkingState(true);
        SetWalkSpeedRatio(290.0f);
        SetFacialExpression(2);
        ShowSpeechBubble(FString::Printf(TEXT("%s: \"Stay away from me! Help!\""), *DisplayName), 4.5f);
    }
}

void AHydeMetaHumanActor::UpdateHostageShieldTransform(const FVector& HolderLoc, const FVector& HolderFwd, float DeltaSeconds)
{
    if (!bIsHostageShield || IsDowned()) return;
    const FVector RightVec = FVector::CrossProduct(FVector::UpVector, HolderFwd).GetSafeNormal();
    const FVector TargetLoc(HolderLoc.X + HolderFwd.X * 40.0 - RightVec.X * 6.0,
                            HolderLoc.Y + HolderFwd.Y * 40.0 - RightVec.Y * 6.0,
                            FMath::Max(2.0, HolderLoc.Z - 88.0));
    SetActorLocationAndRotation(TargetLoc, FRotator(0.0f, HolderFwd.Rotation().Yaw + 6.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);

    // Real-time terrified surrender posture (raised trembling palms near shoulders + braced neck!)
    if (PoseDriver && BodyMesh && IdleAnim)
    {
        BodyMesh->SetLeaderPoseComponent(nullptr);
        BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        BodyMesh->OverrideAnimationData(IdleAnim, true, true, 0.14f, 1.0f);
        BodyMesh->TickAnimation(0.01f, false);
        BodyMesh->RefreshBoneTransforms();
        PoseDriver->CopyPoseFromSkeletalComponent(BodyMesh);
        PoseDriver->RefreshBoneTransforms();
        PoseDriver->FinalizeBoneTransform();

        RotateSingleBoneCS(PoseDriver, FName(TEXT("spine_02")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(-5.0f)));
        RotateSingleBoneCS(PoseDriver, FName(TEXT("neck_01")),  FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(-14.0f)));
        PoseDriver->RefreshBoneTransforms();

        const FVector ShR = PoseDriver->GetBoneTransformByName(FName(TEXT("upperarm_r")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector ShL = PoseDriver->GetBoneTransformByName(FName(TEXT("upperarm_l")), EBoneSpaces::ComponentSpace).GetLocation();
        SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")), ShL + FVector(16.0f, 22.0f, 12.0f), ShL + FVector(34.0f, -6.0f, -24.0f));
        SolveTwoBoneIK_CS(PoseDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")), ShR + FVector(-14.0f, 22.0f, 10.0f), ShR + FVector(-34.0f, -6.0f, -24.0f));
        CurlHandGrip(PoseDriver, true, 12.0f);
        CurlHandGrip(PoseDriver, false, 12.0f);

        PoseDriver->UpdateComponentToWorld();
        BodyMesh->SetLeaderPoseComponent(PoseDriver, true);
        if (TrousersMesh) TrousersMesh->SetLeaderPoseComponent(PoseDriver, true);
        if (ShoesMesh)    ShoesMesh->SetLeaderPoseComponent(PoseDriver, true);
        if (BodySkinMesh) BodySkinMesh->SetLeaderPoseComponent(PoseDriver, true);
        if (FaceMesh)     FaceMesh->SetLeaderPoseComponent(PoseDriver, true);
    }
}

void AHydeMetaHumanActor::SetFacialExpression(int32 ExpressionMode)
{
    if (!FaceMesh || bEnableForensicCrouchPose) return;
    const TCHAR* AnimPath = TEXT("/Game/CitySampleCrowd/Character/Anims/Facial/Crowd_Neutral.Crowd_Neutral");
    switch (ExpressionMode)
    {
        case 1: AnimPath = TEXT("/Game/CitySampleCrowd/Character/Anims/Facial/Crowd_Concerned.Crowd_Concerned"); break;
        case 2: AnimPath = TEXT("/Game/CitySampleCrowd/Character/Anims/Facial/Crowd_Angry.Crowd_Angry"); break;
        case 3: AnimPath = TEXT("/Game/CitySampleCrowd/Character/Anims/Facial/Crowd_Stare.Crowd_Stare"); break;
        case 4: AnimPath = TEXT("/Game/CitySampleCrowd/Character/Anims/Facial/Crowd_Reaction_002.Crowd_Reaction_002"); break;
        default: break;
    }
    if (UAnimSequence* FaceAnim = LoadObject<UAnimSequence>(nullptr, AnimPath))
    {
        FaceMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        FaceMesh->PlayAnimation(FaceAnim, true);
    }
}

void AHydeMetaHumanActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    LiveMotionClock += DeltaSeconds;

    if (AiState == EHydeNpcAiState::Downed)
    {
        if (BloodPoolMesh && BloodPoolMesh->IsVisible())
        {
            if (BloodPoolExpandAlpha < 1.0f)
            {
                BloodPoolExpandAlpha = FMath::Min(1.0f, BloodPoolExpandAlpha + DeltaSeconds * 0.65f);
                const float CurS = FMath::Lerp(0.35f, BloodPoolTargetScale, BloodPoolExpandAlpha);
                BloodPoolMesh->SetRelativeScale3D(FVector(1.32f * CurS, 0.94f * CurS, 1.0f));
            }
            // Real-time blood oxidation progression (Fresh Scarlet -> Coagulating Crimson -> Desiccated Rust)
            BloodOxidationAgeSec += DeltaSeconds * 6.0f;
            if (BloodPoolMID && !bBloodWipedLatent)
            {
                BloodPoolMID->SetScalarParameterValue(TEXT("Oxidation"), FMath::Clamp(BloodOxidationAgeSec / 900.0f, 0.0f, 1.0f));
            }
        }
        return;
    }
    if (bIsHostageShield || bInTakedownSequence)
    {
        return;
    }

    // Living crowd suspicion & witness awareness (bloody coat / visible blade / body drag -> Curious -> 911/Flee!)
    UpdateLivingNpcAwareness(DeltaSeconds);

    // Delayed silent Hitman poison collapse (zero blood, zero immediate alarm!)
    if (PoisonCountdown > 0.0f)
    {
        PoisonCountdown -= DeltaSeconds;
        if (PoisonCountdown <= 0.0f)
        {
            TriggerDownedState(GetActorForwardVector(), false, 0.0f);
            ShowSpeechBubble(TEXT("[POISONED · SILENT COLLAPSE — ZERO BLOOD TRACE]"), 5.5f);
            return;
        }
    }

    // 1. Live forensic UV torch scanning sweep on kneeling Detective
    if (bEnableForensicCrouchPose && RightHandProp && RightHandProp->IsVisible())
    {
        const float SweepYaw   = FMath::Sin(LiveMotionClock * 0.85f) * 5.5f;
        const float SweepPitch = FMath::Cos(LiveMotionClock * 0.62f) * 2.2f;
        RightHandProp->SetWorldRotation(BaseTorchWorldRot + FRotator(SweepPitch, SweepYaw, 0.0f));
        return;
    }

    // 2. Reactive Crowd AI behaviors!
    if (AiState == EHydeNpcAiState::CallingPolice)
    {
        CallPoliceTimer += DeltaSeconds;
        if (!bPoliceCallCompleted && CallPoliceTimer >= 4.2f)
        {
            bPoliceCallCompleted = true;
            if (UGameInstance* GI = GetGameInstance())
            {
                if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
                {
                    Sim->CallFakePoliceTip(TEXT("corliss_ave"));
                }
            }
            ShowSpeechBubble(FString::Printf(TEXT("%s: \"Ashgrove PD is on the way! Stay back!\""), *DisplayName), 5.0f);
            // Switch to fleeing after completing the 911 call!
            AiState = EHydeNpcAiState::Fleeing;
            FleeDir = -GetActorForwardVector();
            SetActorRotation(FleeDir.Rotation());
            SetWalkingState(true);
            SetWalkSpeedRatio(285.0f);
        }
        return;
    }

    if (AiState == EHydeNpcAiState::Fleeing)
    {
        FVector Loc = GetActorLocation() + FleeDir * (275.0f * DeltaSeconds);
        Loc.X = FMath::Clamp(Loc.X, -2800.0, 10200.0);
        SetActorLocation(Loc);
        SetWalkSpeedRatio(275.0f);
        return;
    }

    if (AiState == EHydeNpcAiState::Investigating)
    {
        const FVector ToTarget = InvestigateTarget - GetActorLocation();
        const float Dist2D = ToTarget.Size2D();
        if (Dist2D > 160.0f)
        {
            const FVector Dir = ToTarget.GetSafeNormal2D();
            SetActorRotation(FMath::RInterpTo(GetActorRotation(), Dir.Rotation(), DeltaSeconds, 6.0f));
            SetActorLocation(GetActorLocation() + Dir * (195.0f * DeltaSeconds));
            SetWalkingState(true);
            SetWalkSpeedRatio(195.0f);
        }
        else
        {
            SetWalkingState(false);
        }
        return;
    }

    // 3. Ambient sidewalk umbrella patrol loop OR Smart-Object urban job claim routine!
    if (AiState == EHydeNpcAiState::Routine)
    {
        if (bAmbientPatrolWalk)
        {
            const FVector Fwd = GetActorForwardVector();
            FVector Loc = GetActorLocation() + Fwd * (PatrolSpeedCmPerSec * DeltaSeconds);
            if (Fwd.X >= 0.0f && Loc.X > PatrolMaxX) Loc.X = PatrolMinX;
            else if (Fwd.X < 0.0f && Loc.X < PatrolMinX) Loc.X = PatrolMaxX;
            SetActorLocation(Loc);
            SetWalkSpeedRatio(PatrolSpeedCmPerSec);
        }
        else
        {
            UpdateSmartJobRoutine(DeltaSeconds);
        }
    }
}

void AHydeMetaHumanActor::ReleaseClaimedJobSlot()
{
    if (AHydeSmartJobSlotActor* Slot = ClaimedJobSlot.Get())
    {
        Slot->ReleaseSlot(this);
    }
    ClaimedJobSlot.Reset();
    JobSlotStayTimer = 0.0f;
}

void AHydeMetaHumanActor::UpdateSmartJobRoutine(float DeltaSeconds)
{
    if (bEnableForensicCrouchPose || IsDowned() || bInTakedownSequence || bIsHostageShield)
    {
        ReleaseClaimedJobSlot();
        return;
    }

    UWorld* W = GetWorld();
    if (!W) return;

    if (!ClaimedJobSlot.IsValid())
    {
        JobSearchCooldown -= DeltaSeconds;
        if (JobSearchCooldown > 0.0f) return;
        JobSearchCooldown = 2.5f;

        const bool bIsOfficer = (WardrobePreset == EHydeWardrobePreset::AshgrovePD);
        AHydeSmartJobSlotActor* BestSlot = nullptr;
        float BestDist = 1400.0f; // Claim nearby urban work slots within 14m of worker's beat
        for (TActorIterator<AHydeSmartJobSlotActor> SIt(W); SIt; ++SIt)
        {
            if (SIt->IsClaimed()) continue;
            if (SIt->bPoliceOnly != bIsOfficer) continue;
            const float D = FVector::Dist2D(GetActorLocation(), SIt->GetActorLocation());
            if (D < BestDist)
            {
                BestDist = D;
                BestSlot = *SIt;
            }
        }
        if (BestSlot && BestSlot->TryClaimSlot(this))
        {
            ClaimedJobSlot = BestSlot;
            JobSlotStayTimer = BestSlot->ShiftDurationSeconds;
        }
        return;
    }

    AHydeSmartJobSlotActor* Slot = ClaimedJobSlot.Get();
    const FVector TargetLoc = Slot->GetActorLocation();
    const FVector ToSlot = TargetLoc - GetActorLocation();
    const float Dist2D = ToSlot.Size2D();
    if (Dist2D > 42.0f)
    {
        const FVector Dir = ToSlot.GetSafeNormal2D();
        SetActorRotation(FMath::RInterpTo(GetActorRotation(), Dir.Rotation(), DeltaSeconds, 5.0f));
        FVector NextPos = GetActorLocation() + Dir * (115.0f * DeltaSeconds);
        NextPos.Z = TargetLoc.Z;
        SetActorLocation(NextPos);
        SetWalkingState(true);
        SetWalkSpeedRatio(115.0f);
    }
    else
    {
        const FRotator UprightSlotRot(0.0f, Slot->GetActorRotation().Yaw, 0.0f);
        SetActorRotation(FMath::RInterpTo(GetActorRotation(), UprightSlotRot, DeltaSeconds, 5.5f));
        SetWalkingState(false);
        const EHydeCharacterStance DesiredStance = static_cast<EHydeCharacterStance>(FMath::Clamp(Slot->RequiredStanceRaw, 0, 12));
        if (Stance != DesiredStance)
        {
            SetStance(DesiredStance);
        }
        JobSlotStayTimer -= DeltaSeconds;
        if (JobSlotStayTimer <= 0.0f)
        {
            ReleaseClaimedJobSlot();
            JobSearchCooldown = 4.0f;
        }
    }
}

void AHydeMetaHumanActor::SetWalkingState(bool bInWalking)
{
    if (bEnableForensicCrouchPose || IsDowned()) return;
    if (bAnimInitialized && bInWalking == bIsWalking) return;
    bIsWalking = bInWalking;
    bAnimInitialized = true;

    const FIdentitySpec Spec = GetIdentitySpec(IdentityIndex);
    const bool bFemale = Spec.bIsFemale && WardrobePreset != EHydeWardrobePreset::AshgrovePD;
    const EHydeCharacterStance TargetStance = bIsWalking
        ? (Stance == EHydeCharacterStance::BriskHurry ? EHydeCharacterStance::BriskHurry
            : (bHoldUmbrella ? EHydeCharacterStance::UmbrellaStroll : EHydeCharacterStance::StrollWalk))
        : (Stance == EHydeCharacterStance::StrollWalk || Stance == EHydeCharacterStance::UmbrellaStroll || Stance == EHydeCharacterStance::BriskHurry
            ? EHydeCharacterStance::RelaxedIdle
            : Stance);

    if (UAnimSequence* TargetAnim = ResolveAnimForStance(bFemale, TargetStance))
    {
        if (BodyMesh)
        {
            BodyMesh->SetUpdateAnimationInEditor(true);
            BodyMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            BodyMesh->OverrideAnimationData(TargetAnim, true, true, 0.2f, 1.0f);
            BodyMesh->TickAnimation(0.05f, false);
            BodyMesh->RefreshBoneTransforms();
        }
    }
}

void AHydeMetaHumanActor::SetWalkSpeedRatio(float SpeedCmPerSec)
{
    if (bEnableForensicCrouchPose || IsDowned() || !BodyMesh) return;
    if (UAnimSingleNodeInstance* Inst = BodyMesh->GetSingleNodeInstance())
    {
        const float Rate = bIsWalking ? FMath::Clamp(SpeedCmPerSec / 155.0f, 0.72f, 1.55f) : 1.0f;
        Inst->SetPlayRate(Rate);
    }
}

void AHydeMetaHumanActor::SetAnimationOffset(float NormalizedStartPhase)
{
    if (bEnableForensicCrouchPose || IsDowned()) return;
    if (BodyMesh && BodyMesh->GetAnimationMode() == EAnimationMode::AnimationSingleNode)
    {
        UAnimSingleNodeInstance* Inst = BodyMesh->GetSingleNodeInstance();
        const float Len = Inst ? Inst->GetLength() : 1.0f;
        BodyMesh->SetPosition(FMath::Clamp(NormalizedStartPhase, 0.0f, 0.99f) * FMath::Max(0.1f, Len));
        BodyMesh->TickAnimation(0.0f, false);
        BodyMesh->RefreshBoneTransforms();
    }
}
