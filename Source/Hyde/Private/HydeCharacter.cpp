#include "HydeCharacter.h"
#include "HydeHUD.h"
#include "HydeInteractPortalActor.h"
#include "HydeMetaHumanActor.h"
#include "HydePhysicsPropActor.h"
#include "HydeSimSubsystem.h"
#include "HydeVehicleActor.h"
#include "HydeWorldDirector.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace1D.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GroomAsset.h"
#include "GroomBindingAsset.h"
#include "GroomComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
void RotateSingleBoneCS(UPoseableMeshComponent* Pose, FName Bone, const FQuat& DeltaCS)
{
    if (!Pose || Pose->GetBoneIndex(Bone) == INDEX_NONE) return;
    FTransform TF = Pose->GetBoneTransformByName(Bone, EBoneSpaces::ComponentSpace);
    TF.SetRotation((DeltaCS * TF.GetRotation()).GetNormalized());
    Pose->SetBoneTransformByName(Bone, TF, EBoneSpaces::ComponentSpace);
    Pose->RefreshBoneTransforms();
    Pose->FinalizeBoneTransform();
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

void AimSingleBoneCS(UPoseableMeshComponent* Pose, FName Bone, FName AimTargetChild, const FVector& DesiredDirCS)
{
    if (!Pose || Pose->GetBoneIndex(Bone) == INDEX_NONE || Pose->GetBoneIndex(AimTargetChild) == INDEX_NONE) return;
    const FVector P0 = Pose->GetBoneTransformByName(Bone, EBoneSpaces::ComponentSpace).GetLocation();
    const FVector P1 = Pose->GetBoneTransformByName(AimTargetChild, EBoneSpaces::ComponentSpace).GetLocation();
    const FVector CurDir = (P1 - P0).GetSafeNormal();
    const FVector DesDir = DesiredDirCS.GetSafeNormal();
    if (CurDir.IsNearlyZero() || DesDir.IsNearlyZero()) return;
    RotateSingleBoneCS(Pose, Bone, FQuat::FindBetweenNormals(CurDir, DesDir));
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

void PoseHeroHandAnatomical(UPoseableMeshComponent* Pose, bool bRightHand, EHydeHandGripStyle Style, float Weight)
{
    if (!Pose || Weight <= 0.01f) return;
    const TCHAR* Suffix = bRightHand ? TEXT("_r") : TEXT("_l");
    const FName HandBone(*FString::Printf(TEXT("hand%s"), Suffix));
    const FName Idx1(*FString::Printf(TEXT("index_01%s"), Suffix));
    const FName Mid1(*FString::Printf(TEXT("middle_01%s"), Suffix));
    const FName Pnk1(*FString::Printf(TEXT("pinky_01%s"), Suffix));
    if (Pose->GetBoneIndex(HandBone) == INDEX_NONE ||
        Pose->GetBoneIndex(Idx1) == INDEX_NONE ||
        Pose->GetBoneIndex(Pnk1) == INDEX_NONE) return;

    const FVector PHand = Pose->GetBoneTransformByName(HandBone, EBoneSpaces::ComponentSpace).GetLocation();
    const FVector PIdx  = Pose->GetBoneTransformByName(Idx1, EBoneSpaces::ComponentSpace).GetLocation();
    const FVector PPnk  = Pose->GetBoneTransformByName(Pnk1, EBoneSpaces::ComponentSpace).GetLocation();
    const FVector PMid  = (Pose->GetBoneIndex(Mid1) != INDEX_NONE)
        ? Pose->GetBoneTransformByName(Mid1, EBoneSpaces::ComponentSpace).GetLocation()
        : (PIdx + PPnk) * 0.5f;

    // Anatomical knuckle flexion axis (index -> pinky) & forward palm axis!
    const FVector KnuckleAxis = (PPnk - PIdx).GetSafeNormal();
    const FVector PalmFwd     = (PMid - PHand).GetSafeNormal();
    const FVector PalmNormal  = FVector::CrossProduct(PalmFwd, KnuckleAxis).GetSafeNormal();
    if (KnuckleAxis.IsNearlyZero() || PalmNormal.IsNearlyZero()) return;

    const float HandSign = bRightHand ? 1.0f : -1.0f;

    // Anatomically graduated phalanx angles [finger 0..3: index, middle, ring, pinky][seg 0..2]
    float FingerDeg[4][3] = {
        { 14.0f, 18.0f, 12.0f },
        { 18.0f, 22.0f, 14.0f },
        { 22.0f, 26.0f, 16.0f },
        { 26.0f, 30.0f, 18.0f }
    };
    float ThumbOpposeDeg = 12.0f;
    float ThumbFlex1 = 10.0f;
    float ThumbFlex2 = 12.0f;
    float ThumbFlex3 = 10.0f;

    switch (Style)
    {
        case EHydeHandGripStyle::PowerToolGrip:
            // Firm graduated wrap (crowbar, fish knife, pipe wrench, hammer) + locking thumb across index!
            FingerDeg[0][0] = 56.0f; FingerDeg[0][1] = 74.0f; FingerDeg[0][2] = 48.0f;
            FingerDeg[1][0] = 64.0f; FingerDeg[1][1] = 82.0f; FingerDeg[1][2] = 56.0f;
            FingerDeg[2][0] = 72.0f; FingerDeg[2][1] = 86.0f; FingerDeg[2][2] = 62.0f;
            FingerDeg[3][0] = 78.0f; FingerDeg[3][1] = 88.0f; FingerDeg[3][2] = 66.0f;
            ThumbOpposeDeg = 42.0f; ThumbFlex1 = 30.0f; ThumbFlex2 = 38.0f; ThumbFlex3 = 28.0f;
            break;

        case EHydeHandGripStyle::CylinderBottleGrip:
            // Smooth contoured cylindrical wrap (wine bottle, bleach jug, acid bottle, signal flashlight)
            FingerDeg[0][0] = 42.0f; FingerDeg[0][1] = 56.0f; FingerDeg[0][2] = 38.0f;
            FingerDeg[1][0] = 46.0f; FingerDeg[1][1] = 60.0f; FingerDeg[1][2] = 42.0f;
            FingerDeg[2][0] = 50.0f; FingerDeg[2][1] = 64.0f; FingerDeg[2][2] = 44.0f;
            FingerDeg[3][0] = 54.0f; FingerDeg[3][1] = 66.0f; FingerDeg[3][2] = 46.0f;
            ThumbOpposeDeg = 34.0f; ThumbFlex1 = 22.0f; ThumbFlex2 = 28.0f; ThumbFlex3 = 20.0f;
            break;

        case EHydeHandGripStyle::TriggerSprayGrip:
            // Index finger extended onto spray trigger while middle/ring/pinky wrap neck!
            FingerDeg[0][0] = 18.0f; FingerDeg[0][1] = 36.0f; FingerDeg[0][2] = 20.0f;
            FingerDeg[1][0] = 58.0f; FingerDeg[1][1] = 74.0f; FingerDeg[1][2] = 50.0f;
            FingerDeg[2][0] = 66.0f; FingerDeg[2][1] = 80.0f; FingerDeg[2][2] = 56.0f;
            FingerDeg[3][0] = 72.0f; FingerDeg[3][1] = 84.0f; FingerDeg[3][2] = 60.0f;
            ThumbOpposeDeg = 30.0f; ThumbFlex1 = 24.0f; ThumbFlex2 = 26.0f; ThumbFlex3 = 18.0f;
            break;

        case EHydeHandGripStyle::WideObjectCarry:
            // Wide supportive palm cup (brick, toolbox handle, jerrycan, SLR camera, crate)
            FingerDeg[0][0] = 28.0f; FingerDeg[0][1] = 42.0f; FingerDeg[0][2] = 26.0f;
            FingerDeg[1][0] = 32.0f; FingerDeg[1][1] = 46.0f; FingerDeg[1][2] = 28.0f;
            FingerDeg[2][0] = 36.0f; FingerDeg[2][1] = 48.0f; FingerDeg[2][2] = 30.0f;
            FingerDeg[3][0] = 40.0f; FingerDeg[3][1] = 52.0f; FingerDeg[3][2] = 32.0f;
            ThumbOpposeDeg = 24.0f; ThumbFlex1 = 18.0f; ThumbFlex2 = 22.0f; ThumbFlex3 = 16.0f;
            break;

        case EHydeHandGripStyle::ReachOpenPalm:
            // Open anticipatory pre-shape right before fingers close on object!
            FingerDeg[0][0] =  8.0f; FingerDeg[0][1] = 12.0f; FingerDeg[0][2] =  8.0f;
            FingerDeg[1][0] = 10.0f; FingerDeg[1][1] = 14.0f; FingerDeg[1][2] = 10.0f;
            FingerDeg[2][0] = 12.0f; FingerDeg[2][1] = 16.0f; FingerDeg[2][2] = 10.0f;
            FingerDeg[3][0] = 14.0f; FingerDeg[3][1] = 18.0f; FingerDeg[3][2] = 12.0f;
            ThumbOpposeDeg = 18.0f; ThumbFlex1 = 6.0f; ThumbFlex2 = 8.0f; ThumbFlex3 = 6.0f;
            break;

        case EHydeHandGripStyle::RelaxedNatural:
        default:
            break;
    }

    const TCHAR* Fingers[4] = { TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") };
    for (int32 f = 0; f < 4; ++f)
    {
        for (int32 Seg = 1; Seg <= 3; ++Seg)
        {
            const FName BName(*FString::Printf(TEXT("%s_0%d%s"), Fingers[f], Seg, Suffix));
            if (Pose->GetBoneIndex(BName) != INDEX_NONE)
            {
                const float Deg = HandSign * FingerDeg[f][Seg - 1] * Weight;
                RotateSingleBoneCS(Pose, BName, FQuat(KnuckleAxis, FMath::DegreesToRadians(Deg)));
            }
        }
    }

    // Opposing Thumb Kinematics (abduction/opposition around PalmFwd + flexion around PalmNormal!)
    const FName Th1(*FString::Printf(TEXT("thumb_01%s"), Suffix));
    const FName Th2(*FString::Printf(TEXT("thumb_02%s"), Suffix));
    const FName Th3(*FString::Printf(TEXT("thumb_03%s"), Suffix));
    if (Pose->GetBoneIndex(Th1) != INDEX_NONE)
    {
        const FQuat OppQ(PalmFwd, FMath::DegreesToRadians(-HandSign * ThumbOpposeDeg * Weight));
        const FQuat FlxQ(PalmNormal, FMath::DegreesToRadians(HandSign * ThumbFlex1 * Weight));
        RotateSingleBoneCS(Pose, Th1, (FlxQ * OppQ).GetNormalized());
    }
    if (Pose->GetBoneIndex(Th2) != INDEX_NONE)
    {
        RotateSingleBoneCS(Pose, Th2, FQuat(PalmNormal, FMath::DegreesToRadians(HandSign * ThumbFlex2 * Weight)));
    }
    if (Pose->GetBoneIndex(Th3) != INDEX_NONE)
    {
        RotateSingleBoneCS(Pose, Th3, FQuat(PalmNormal, FMath::DegreesToRadians(HandSign * ThumbFlex3 * Weight)));
    }
}
} // namespace

AHydeCharacter::AHydeCharacter()
{
    PrimaryActorTick.bCanEverTick = true;

    GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);

    // Hidden base skeletal locomotion driver (plays Epic mocap BlendSpace cleanly!)
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> BaseDriverAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_base.m_tal_nrw_base"));
    if (BaseDriverAsset.Succeeded() && GetMesh())
    {
        GetMesh()->SetSkeletalMesh(BaseDriverAsset.Object);
        GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
        GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
        GetMesh()->SetVisibility(false, false);
        GetMesh()->SetCastShadow(false);
        GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    }

    // Real-time PoseableMesh overlay driver (blends mocap locomotion + Stealth Squat + Sprint + Hand Grip + Grab!)
    PoseOverlayDriver = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("PoseOverlayDriver"));
    PoseOverlayDriver->SetupAttachment(RootComponent);
    PoseOverlayDriver->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
    PoseOverlayDriver->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
    PoseOverlayDriver->SetVisibility(true, false);
    PoseOverlayDriver->SetCastShadow(false);
    PoseOverlayDriver->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    PoseOverlayDriver->SetBoundsScale(8.0f);
    if (BaseDriverAsset.Succeeded())
    {
        PoseOverlayDriver->SetSkinnedAssetAndUpdate(BaseDriverAsset.Object, true);
    }

    CoatVisualMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CoatVisualMesh"));
    CoatVisualMesh->SetupAttachment(PoseOverlayDriver);
    CoatVisualMesh->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> CoatAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_turtleneck_blazer.m_tal_nrw_turtleneck_blazer"));
    if (CoatAsset.Succeeded()) CoatVisualMesh->SetSkeletalMesh(CoatAsset.Object);

    TrousersMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("TrousersMesh"));
    TrousersMesh->SetupAttachment(PoseOverlayDriver);
    TrousersMesh->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> SlacksAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_slacks_belt.m_tal_nrw_slacks_belt"));
    if (SlacksAsset.Succeeded()) TrousersMesh->SetSkeletalMesh(SlacksAsset.Object);

    ShoesMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ShoesMesh"));
    ShoesMesh->SetupAttachment(PoseOverlayDriver);
    ShoesMesh->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> ShoesAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_oxfords.m_tal_nrw_oxfords"));
    if (ShoesAsset.Succeeded()) ShoesMesh->SetSkeletalMesh(ShoesAsset.Object);

    BodySkinMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("BodySkinMesh"));
    BodySkinMesh->SetupAttachment(PoseOverlayDriver);
    BodySkinMesh->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> BodySkinAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Meshes/m_tal_nrw_body.m_tal_nrw_body"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodySkinMat(
        TEXT("/Game/CitySampleCrowd/Character/Male/NormalWeight/Materials/M_BodySynthesized.M_BodySynthesized"));
    if (BodySkinAsset.Succeeded())
    {
        BodySkinMesh->SetSkeletalMesh(BodySkinAsset.Object);
        if (BodySkinMat.Succeeded()) BodySkinMesh->SetMaterial(0, BodySkinMat.Object);
    }

    FaceMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FaceMesh"));
    FaceMesh->SetupAttachment(PoseOverlayDriver);
    FaceMesh->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> FaceAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/m_003/Face/m_003_nrw_FaceMesh.m_003_nrw_FaceMesh"));
    if (FaceAsset.Succeeded()) FaceMesh->SetSkeletalMesh(FaceAsset.Object);

    HairGroom = CreateDefaultSubobject<UGroomComponent>(TEXT("HairGroom"));
    HairGroom->SetupAttachment(FaceMesh);
    HairGroom->SetCastShadow(true);
    static ConstructorHelpers::FObjectFinder<UGroomAsset> HairAsset(
        TEXT("/Game/CitySampleCrowd/Character/Male/m_003/Hair/Hair/Hair_M_SideSweptFringe.Hair_M_SideSweptFringe"));
    static ConstructorHelpers::FObjectFinder<UGroomBindingAsset> HairBinding(
        TEXT("/Game/CitySampleCrowd/Character/Male/GroomBindings/GB_m_003_nrw_FaceMesh_Hair_M_SideSweptFringe.GB_m_003_nrw_FaceMesh_Hair_M_SideSweptFringe"));
    if (HairAsset.Succeeded())
    {
        HairGroom->SetGroomAsset(HairAsset.Object);
        if (HairBinding.Succeeded()) HairGroom->SetBindingAsset(HairBinding.Object);
        HairGroom->SetForcedLOD(0);
    }

    // Visible sculpted handheld Weapons & Detective Kit Tools attached to curled hand sockets!
    RightHandItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightHandItemMesh"));
    RightHandItemMesh->SetupAttachment(PoseOverlayDriver, FName(TEXT("hand_r")));
    RightHandItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RightHandItemMesh->SetCastShadow(true);
    RightHandItemMesh->SetVisibility(false);

    LeftHandItemMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftHandItemMesh"));
    LeftHandItemMesh->SetupAttachment(PoseOverlayDriver, FName(TEXT("hand_l")));
    LeftHandItemMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LeftHandItemMesh->SetCastShadow(true);
    LeftHandItemMesh->SetVisibility(false);

    static ConstructorHelpers::FObjectFinder<UAnimSequence> IdleAsset(
        TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Idle_B.MTN_N_Idle_B"));
    if (IdleAsset.Succeeded()) IdleAnim = IdleAsset.Object;

    static ConstructorHelpers::FObjectFinder<UAnimSequence> WalkAsset(
        TEXT("/Game/CitySampleCrowd/Character/Anims/Loco/MTN_Set/MTN_N_Walk_F_VarB.MTN_N_Walk_F_VarB"));
    if (WalkAsset.Succeeded()) WalkAnim = WalkAsset.Object;

    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    UCharacterMovementComponent* MoveComp = GetCharacterMovement();
    MoveComp->bOrientRotationToMovement = true;
    MoveComp->RotationRate = FRotator(0.0f, 340.0f, 0.0f);
    MoveComp->MaxWalkSpeed = WalkSpeed;
    MoveComp->MaxWalkSpeedCrouched = SneakSpeed;
    MoveComp->MaxAcceleration = 760.0f;
    MoveComp->BrakingDecelerationWalking = 980.0f;
    MoveComp->GroundFriction = 5.6f;
    MoveComp->BrakingFrictionFactor = 1.35f;
    MoveComp->NavAgentProps.bCanCrouch = true;

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = DefaultArmLength;
    CameraBoom->SocketOffset = FVector(0.0f, ShoulderOffsetY, 48.0f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bDoCollisionTest = false;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 9.5f;
    CameraBoom->bEnableCameraRotationLag = true;
    CameraBoom->CameraRotationLagSpeed = 14.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->SetFieldOfView(54.0f);

    TorchSpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("TorchSpotLight"));
    TorchSpotLight->SetupAttachment(RightHandItemMesh);
    TorchSpotLight->SetRelativeLocation(FVector(16.0f, 0.0f, 0.0f));
    TorchSpotLight->SetMobility(EComponentMobility::Movable);
    TorchSpotLight->SetIntensityUnits(ELightUnits::Lumens);
    TorchSpotLight->SetIntensity(0.0f);
    TorchSpotLight->SetInnerConeAngle(16.0f);
    TorchSpotLight->SetOuterConeAngle(38.0f);
    TorchSpotLight->SetAttenuationRadius(2600.0f);
    TorchSpotLight->SpecularScale = 0.25f;
    TorchSpotLight->SetLightColor(FLinearColor(0.95f, 0.90f, 0.78f));

    RainAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("RainAudioComp"));
    RainAudioComp->SetupAttachment(RootComponent);
    RainAudioComp->bAutoActivate = false;

    InteriorAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("InteriorAudioComp"));
    InteriorAudioComp->SetupAttachment(RootComponent);
    InteriorAudioComp->bAutoActivate = false;

    HeartbeatAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("HeartbeatAudioComp"));
    HeartbeatAudioComp->SetupAttachment(RootComponent);
    HeartbeatAudioComp->bAutoActivate = false;
}

void AHydeCharacter::BeginPlay()
{
    Super::BeginPlay();
    PrevActorYaw = GetActorRotation().Yaw;

    FootstepWetSfx    = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Footstep_WetAsphalt.SFX_Footstep_WetAsphalt"));
    TakedownImpactSfx = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Takedown_Impact.SFX_Takedown_Impact"));
    ThunderSfx        = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Harbor_Thunder.SFX_Harbor_Thunder"));

    if (RainAudioComp)
    {
        if (USoundWave* RainLoop = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Rain_StormLoop.SFX_Rain_StormLoop")))
        {
            RainAudioComp->SetSound(RainLoop);
            RainAudioComp->SetVolumeMultiplier(0.28f);
            RainAudioComp->Play();
        }
    }
    if (InteriorAudioComp)
    {
        if (USoundWave* DinerAmb = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Diner_InteriorAmb.SFX_Diner_InteriorAmb")))
        {
            InteriorAudioComp->SetSound(DinerAmb);
            InteriorAudioComp->SetVolumeMultiplier(0.0f);
            InteriorAudioComp->Play();
        }
    }
    if (HeartbeatAudioComp)
    {
        if (USoundWave* Beat = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Hyde_RageHeartbeat.SFX_Hyde_RageHeartbeat")))
        {
            HeartbeatAudioComp->SetSound(Beat);
            HeartbeatAudioComp->SetVolumeMultiplier(0.0f);
            HeartbeatAudioComp->Play();
        }
    }

    if (GetMesh() && PoseOverlayDriver)
    {
        if (CoatVisualMesh)
        {
            CoatVisualMesh->SetLeaderPoseComponent(PoseOverlayDriver, true);
            if (UMaterialInterface* TurtleneckM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Killer_Turtleneck.MI_AAA_Killer_Turtleneck")))
                CoatVisualMesh->SetMaterial(0, TurtleneckM);
        }
        if (TrousersMesh)
        {
            TrousersMesh->SetLeaderPoseComponent(PoseOverlayDriver, true);
            if (UMaterialInterface* SlacksM = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Killer_Slacks.MI_AAA_Killer_Slacks")))
                TrousersMesh->SetMaterial(0, SlacksM);
        }
        if (ShoesMesh) ShoesMesh->SetLeaderPoseComponent(PoseOverlayDriver, true);
        if (BodySkinMesh) BodySkinMesh->SetLeaderPoseComponent(PoseOverlayDriver, true); // Keep Epic's high-res textured M_BodySynthesized skin!
        if (FaceMesh) FaceMesh->SetLeaderPoseComponent(PoseOverlayDriver, true);

        if (HairGroom)
        {
            HairGroom->SetUseCards(true);
            HairGroom->SetForcedLOD(0);
            UMaterialInterface* SilverCards = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/MI_Hyde_HeroHair_SteelSilver.MI_Hyde_HeroHair_SteelSilver"));
            if (!SilverCards) SilverCards = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_SilverCards.M_AAA_HeroHair_SilverCards"));
            if (!SilverCards) SilverCards = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroHair_Cards.M_AAA_HeroHair_Cards"));
            if (SilverCards)
                for (int32 SlotIdx = 0; SlotIdx < FMath::Max(3, HairGroom->GetNumMaterials()); ++SlotIdx)
                    HairGroom->SetMaterial(SlotIdx, SilverCards);
        }

        LocomotionBlendSpace = LoadObject<UBlendSpace1D>(nullptr, TEXT("/Game/ArtKit/AAA_Anims/BS_Hyde_Locomotion.BS_Hyde_Locomotion"));
        if (LocomotionBlendSpace)
        {
            GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
            GetMesh()->PlayAnimation(LocomotionBlendSpace, true);
            if (UAnimSingleNodeInstance* SingleNode = GetMesh()->GetSingleNodeInstance())
            {
                SingleNode->SetBlendSpacePosition(FVector(0.0f, 0.0f, 0.0f));
                SingleNode->SetPlayRate(1.0f);
            }
            GetMesh()->TickAnimation(0.12f, false);
            GetMesh()->RefreshBoneTransforms();
            bUsingBlendSpace = true;
            bAnimStarted = true;
        }
        else if (IdleAnim)
        {
            GetMesh()->PlayAnimation(IdleAnim, true);
            GetMesh()->TickAnimation(0.15f, false);
            GetMesh()->RefreshBoneTransforms();
            bAnimStarted = true;
        }
        PoseOverlayDriver->CopyPoseFromSkeletalComponent(GetMesh());
    }

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            const FVector FeetLoc = GetActorLocation() - FVector(0.0, 0.0, 88.0);
            Sim->SetPlayerPoseUE(FeetLoc, GetActorRotation().Yaw);
            ApplyRoleWardrobe(Sim->GetCurrentRole() == EHydePlayerRole::Detective);
        }
    }
    if (AController* PC = GetController()) PC->SetControlRotation(FRotator(-4.5f, 2.5f, 0.0f));
    RefreshMovementSpeed();
    RefreshRightHandWeaponVisual();
}

void AHydeCharacter::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);
    if (NewController) NewController->SetControlRotation(FRotator(-4.5f, 2.5f, 0.0f));
}

void AHydeCharacter::SetCurrentLocationLabel(const FString& Label)
{
    CurrentLocationLabel = Label;
    UpdateAmbientAudioMix();
}

void AHydeCharacter::UpdateAmbientAudioMix()
{
    const bool bIndoor = CurrentLocationLabel.Contains(TEXT("Interior")) ||
                         CurrentLocationLabel.Contains(TEXT("Foyer")) ||
                         CurrentLocationLabel.Contains(TEXT("Subway"));
    if (RainAudioComp) RainAudioComp->SetVolumeMultiplier(bListeningModeActive ? 0.09f : (bIndoor ? 0.07f : 0.28f));
    if (InteriorAudioComp) InteriorAudioComp->SetVolumeMultiplier(bIndoor ? (bListeningModeActive ? 0.14f : 0.34f) : 0.0f);
    if (HeartbeatAudioComp)
    {
        const float BeatVol = (PersonaMode == EHydePersonaMode::Rage) ? 0.44f : (bListeningModeActive ? 0.18f : 0.0f);
        HeartbeatAudioComp->SetVolumeMultiplier(BeatVol);
        HeartbeatAudioComp->SetPitchMultiplier((PersonaMode == EHydePersonaMode::Rage) ? 1.24f : 0.88f);
    }
}

// ---------------------------------------------------------------------------
// HYDE TRIAD: INTELLIGENCE / POWER / RAGE
// ---------------------------------------------------------------------------
FString AHydeCharacter::SetHydePersonaMode(EHydePersonaMode NewMode)
{
    PersonaMode = NewMode;
    if (NewMode == EHydePersonaMode::Rage)
    {
        HydeRageMeter = FMath::Max(HydeRageMeter, 86.0f);
        Stamina = FMath::Min(100.0f, Stamina + 40.0f); // Rage adrenaline stamina burst!
    }
    RefreshMovementSpeed();
    UpdateAmbientAudioMix();
    RefreshRightHandWeaponVisual();

    switch (PersonaMode)
    {
        case EHydePersonaMode::Intelligence:
            return TEXT("HYDE · INTELLIGENCE — Cold genius: 24m acoustic eavesdropping, stealth & deception mastery");
        case EHydePersonaMode::Power:
            return TEXT("HYDE · POWER — Dominance: fast shoulder-carry, intimidate 911 callers & heavy blunt force");
        case EHydePersonaMode::Rage:
            return TEXT("HYDE · RAGE SURGE — Unleashed adrenaline: lethal strikes, stamina burst & explosive sprint!");
    }
    return TEXT("");
}

FString AHydeCharacter::GetHydeModeLabel() const
{
    switch (PersonaMode)
    {
        case EHydePersonaMode::Intelligence: return TEXT("INTELLIGENCE");
        case EHydePersonaMode::Power:        return TEXT("POWER");
        case EHydePersonaMode::Rage:         return TEXT("RAGE");
    }
    return TEXT("INTELLIGENCE");
}

FString AHydeCharacter::GetCurrentStanceBadge() const
{
    if (DrivenVehicle) return TEXT("DRIVING");
    if (HostageNpc) return TEXT("HOSTAGE SHIELD");
    if (DraggedBody) return (PersonaMode == EHydePersonaMode::Power || PersonaMode == EHydePersonaMode::Rage) ? TEXT("SHOULDER CARRY") : TEXT("DRAGGING BODY");
    if (HeldPhysicsProp) return FString::Printf(TEXT("HOLDING %s"), *HeldPhysicsProp->GetPropDisplayName().ToUpper());
    if (bIsCrouched) return TEXT("STEALTH SQUAT");
    if (bSprintActive && GetVelocity().Size2D() > 210.0f) return TEXT("SPRINTING");
    return bDetectiveRoleActive ? TEXT("DETECTIVE · L") : TEXT("HYDE · STANDING");
}

// ---------------------------------------------------------------------------
// WEAPONS & DETECTIVE L MULTI-TOOL FORENSIC KIT
// ---------------------------------------------------------------------------
FString AHydeCharacter::GetActiveKillMethodLabel() const
{
    switch (ActiveKillMethod)
    {
        case EHydeKillMethod::BareHandsSubdue:  return TEXT("Chokehold");
        case EHydeKillMethod::GarroteWire:      return TEXT("Garrote Wire");
        case EHydeKillMethod::HeavyBlunt:       return TEXT("Steel Crowbar");
        case EHydeKillMethod::CombatBlade:      return TEXT("Forged Blade");
        case EHydeKillMethod::PoisonVial:       return TEXT("Alchemy Vial");
        case EHydeKillMethod::SuppressedPistol: return TEXT("Suppressed .380");
    }
    return TEXT("Garrote Wire");
}

FString AHydeCharacter::GetActiveDetectiveToolLabel() const
{
    switch (ActiveDetectiveTool)
    {
        case EHydeDetectiveTool::UVTorch395nm:       return TEXT("395nm UV Torch");
        case EHydeDetectiveTool::LuminolSpray:       return TEXT("Luminol Sprayer");
        case EHydeDetectiveTool::ForensicCamera35mm: return TEXT("35mm SLR Camera");
        case EHydeDetectiveTool::DNASwabKit:         return TEXT("DNA Loupe & Swab");
        case EHydeDetectiveTool::TrajectoryLaser:    return TEXT("3D Laser Sight");
    }
    return TEXT("395nm UV Torch");
}

void AHydeCharacter::SetActiveDetectiveTool(EHydeDetectiveTool NewTool)
{
    ActiveDetectiveTool = NewTool;
    bCameraViewfinderActive = (NewTool == EHydeDetectiveTool::ForensicCamera35mm);
    if (NewTool == EHydeDetectiveTool::UVTorch395nm) bFlashlightOn = true;
    RefreshRightHandWeaponVisual();
}

FString AHydeCharacter::CycleDetectiveTool()
{
    ActiveDetectiveTool = static_cast<EHydeDetectiveTool>((static_cast<int32>(ActiveDetectiveTool) + 1) % 5);
    bCameraViewfinderActive = (ActiveDetectiveTool == EHydeDetectiveTool::ForensicCamera35mm);
    RefreshRightHandWeaponVisual();
    return FString::Printf(TEXT("Detective Kit: %s"), *GetActiveDetectiveToolLabel());
}

void AHydeCharacter::UnlockAndEquipKillMethod(EHydeKillMethod Method)
{
    UnlockedKillMask |= (1u << static_cast<uint32>(Method));
    ActiveKillMethod = Method;
    RefreshRightHandWeaponVisual();
}

FString AHydeCharacter::CycleKillMethod()
{
    if (bDetectiveRoleActive) return CycleDetectiveTool();
    int32 Cur = static_cast<int32>(ActiveKillMethod);
    for (int32 Step = 1; Step <= 6; ++Step)
    {
        const int32 Next = (Cur + Step) % 6;
        if (UnlockedKillMask & (1u << static_cast<uint32>(Next)))
        {
            ActiveKillMethod = static_cast<EHydeKillMethod>(Next);
            break;
        }
    }
    RefreshRightHandWeaponVisual();
    return FString::Printf(TEXT("Equipped: %s"), *GetActiveKillMethodLabel());
}

void AHydeCharacter::RefreshRightHandWeaponVisual()
{
    if (!RightHandItemMesh) return;
    if (DrivenVehicle || HeldPhysicsProp != nullptr)
    {
        RightHandItemMesh->SetVisibility(false);
        if (LeftHandItemMesh) LeftHandItemMesh->SetVisibility(false);
        return;
    }

    const TCHAR* MeshPath = nullptr;
    const TCHAR* LeftMeshPath = nullptr;
    FVector RelLoc(6.0f, 3.5f, -1.5f);
    FRotator RelRot(0.0f, 82.0f, 12.0f);
    FVector RelScale(1.0f);

    if (bDetectiveRoleActive)
    {
        if (ActiveDetectiveTool == EHydeDetectiveTool::ForensicCamera35mm)
        {
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_Camera_01.SM_PH_Camera_01");
            RelLoc = FVector(8.5f, 3.5f, 1.5f);
            RelRot = FRotator(0.0f, 180.0f, 0.0f);
            RelScale = FVector(1.02f);
        }
        else if (ActiveDetectiveTool == EHydeDetectiveTool::LuminolSpray)
        {
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV10/SM_PH_all_purpose_cleaner.SM_PH_all_purpose_cleaner");
            RelLoc = FVector(6.0f, 3.0f, -6.5f);
            RelRot = FRotator(0.0f, 90.0f, 0.0f);
            RelScale = FVector(0.86f);
        }
        else if (ActiveDetectiveTool == EHydeDetectiveTool::DNASwabKit)
        {
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_magnifying_glass_01.SM_PH_magnifying_glass_01");
            RelLoc = FVector(7.0f, 3.2f, -1.0f);
            RelRot = FRotator(-24.0f, 82.0f, 0.0f);
            RelScale = FVector(1.12f);
            LeftMeshPath = TEXT("/Game/ArtKit/PolyHavenV10/SM_PH_clipboard.SM_PH_clipboard");
        }
        else
        {
            MeshPath = TEXT("/Game/ArtKit/PolyHavenV10/SM_PH_signal_flashlight.SM_PH_signal_flashlight");
            RelLoc = FVector(7.0f, 2.5f, -3.0f);
            RelRot = FRotator(-10.0f, 90.0f, 0.0f);
            RelScale = FVector(0.95f);
        }
    }
    else
    {
        switch (ActiveKillMethod)
        {
            case EHydeKillMethod::CombatBlade:
                MeshPath = TEXT("/Game/ArtKit/PolyHavenV10/SM_PH_fish_knife.SM_PH_fish_knife");
                RelLoc = FVector(6.5f, 2.8f, -1.2f);
                RelRot = FRotator(-12.0f, 92.0f, 6.0f);
                RelScale = FVector(1.12f);
                break;
            case EHydeKillMethod::HeavyBlunt:
                MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_crowbar_01.SM_PH_crowbar_01");
                RelLoc = FVector(6.2f, 3.0f, -1.8f);
                RelRot = FRotator(-78.0f, 14.0f, 6.0f);
                RelScale = FVector(1.0f);
                break;
            case EHydeKillMethod::GarroteWire:
                if (bIsCrouched || bFocusActive || PersonaMode == EHydePersonaMode::Rage || ActiveTakedownTarget != nullptr)
                {
                    MeshPath = TEXT("/Game/ArtKit/HeroV35/SM_Weapon_GarroteWire_V35.SM_Weapon_GarroteWire_V35");
                    RelLoc = FVector(7.0f, -15.0f, 0.0f);
                    RelRot = FRotator(0.0f, 0.0f, 0.0f);
                    RelScale = FVector(1.05f);
                }
                else
                {
                    MeshPath = nullptr;
                }
                break;
            case EHydeKillMethod::PoisonVial:
                MeshPath = TEXT("/Game/ArtKit/PolyHavenV33/SM_PH_drain_cleaner.SM_PH_drain_cleaner");
                RelLoc = FVector(6.2f, 3.2f, -6.5f);
                RelRot = FRotator(0.0f, 90.0f, 0.0f);
                RelScale = FVector(0.86f);
                break;
            case EHydeKillMethod::SuppressedPistol:
                MeshPath = TEXT("/Game/ArtKit/HeroV35/SM_Weapon_SuppressedPistol_V35.SM_Weapon_SuppressedPistol_V35");
                RelLoc = FVector(7.2f, 2.8f, -1.2f);
                RelRot = FRotator(4.0f, 88.0f, 0.0f);
                RelScale = FVector(1.12f);
                break;
            case EHydeKillMethod::BareHandsSubdue:
            default:
                MeshPath = nullptr;
                break;
        }
    }

    if (LeftHandItemMesh)
    {
        if (LeftMeshPath)
        {
            if (UStaticMesh* LSM = LoadObject<UStaticMesh>(nullptr, LeftMeshPath))
            {
                LeftHandItemMesh->SetStaticMesh(LSM);
                LeftHandItemMesh->SetRelativeLocation(FVector(6.5f, -3.5f, 3.5f));
                LeftHandItemMesh->SetRelativeRotation(FRotator(22.0f, -84.0f, 10.0f));
                LeftHandItemMesh->SetRelativeScale3D(FVector(0.92f));
                LeftHandItemMesh->SetVisibility(true);
            }
        }
        else
        {
            LeftHandItemMesh->SetVisibility(false);
        }
    }

    if (MeshPath)
    {
        UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, MeshPath);
        if (!SM && ActiveKillMethod == EHydeKillMethod::GarroteWire)
            SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroWeaponsV8/SM_Weapon_Garrote_HQ.SM_Weapon_Garrote_HQ"));
        if (!SM && ActiveKillMethod == EHydeKillMethod::HeavyBlunt)
            SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/PolyHavenV10/SM_PH_pipe_wrench.SM_PH_pipe_wrench"));
        if (!SM && ActiveKillMethod == EHydeKillMethod::CombatBlade)
            SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroV9/SM_Weapon_ChefKnife_V9.SM_Weapon_ChefKnife_V9"));
        if (SM)
        {
            RightHandItemMesh->SetStaticMesh(SM);
            RightHandItemMesh->SetRelativeLocation(RelLoc);
            RightHandItemMesh->SetRelativeRotation(RelRot);
            RightHandItemMesh->SetRelativeScale3D(RelScale);
            RightHandItemMesh->SetVisibility(true);
            return;
        }
    }
    RightHandItemMesh->SetVisibility(false);
}

// ---------------------------------------------------------------------------
// ACTIVE LISTENING / DETECTIVE L MIND-PALACE MODE
// ---------------------------------------------------------------------------
FString AHydeCharacter::ToggleListeningMode()
{
    bListeningModeActive = !bListeningModeActive;
    UpdateAmbientAudioMix();
    if (bDetectiveRoleActive)
    {
        return bListeningModeActive
            ? TEXT("L-DEDUCTION MIND PALACE [X] — Forensic trajectories, planted evidence & witness stress highlighted")
            : TEXT("Forensic Deduction Sense disengaged");
    }
    return bListeningModeActive
        ? TEXT("ACTIVE LISTENING [X] — Eavesdropping through rain & brick walls (24m acoustic gain)")
        : TEXT("Listening Mode disengaged");
}

float AHydeCharacter::GetEffectiveHearingRadiusCm() const
{
    if (bListeningModeActive)
        return (PersonaMode == EHydePersonaMode::Intelligence || bDetectiveRoleActive) ? 2400.0f : 1850.0f;
    return (PersonaMode == EHydePersonaMode::Intelligence) ? 1150.0f : 650.0f;
}

// ---------------------------------------------------------------------------
// MULTI-TURN INTERACTIVE NOIR CHATTING & DETECTIVE CROSS-EXAMINATION
// ---------------------------------------------------------------------------
void AHydeCharacter::StartConversationWith(AHydeMetaHumanActor* Npc, const FString& OpeningLine)
{
    if (ActiveChatNpc && ActiveChatNpc != Npc) ActiveChatNpc->ResumeFromConversation();
    ActiveChatNpc = Npc;
    LastChatNpcLine = OpeningLine;
    if (ActiveChatNpc) ActiveChatNpc->PauseForConversation(GetActorLocation());
}

FString AHydeCharacter::ChooseChatOption(int32 ChoiceIndex)
{
    if (!ActiveChatNpc) return TEXT("");
    if (ChoiceIndex >= 4 || ChoiceIndex <= 0)
    {
        EndConversation();
        return TEXT("Ended conversation");
    }
    const bool bPowerBonus = (PersonaMode == EHydePersonaMode::Power || PersonaMode == EHydePersonaMode::Rage);
    const FString Reply = bDetectiveRoleActive
        ? ActiveChatNpc->ApplyInterrogationTactic(ChoiceIndex, true, bPowerBonus)
        : ActiveChatNpc->RespondToChatChoice(ChoiceIndex, bPowerBonus, bLocalBloody);
    LastChatNpcLine = Reply;

    if (bDetectiveRoleActive)
    {
        if (ChoiceIndex == 1 || ChoiceIndex == 2) DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 11.0f, 0.0f, 100.0f);
    }
    else
    {
        if (ChoiceIndex == 1) HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 6.0f, 0.0f, 100.0f);
        else if (ChoiceIndex == 2)
        {
            HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 12.0f, 0.0f, 100.0f);
            HydeRageMeter = FMath::Clamp(HydeRageMeter + 8.0f, 0.0f, 100.0f);
        }
        else if (ChoiceIndex == 3)
        {
            HydeRageMeter = FMath::Clamp(HydeRageMeter + 18.0f, 0.0f, 100.0f);
            EndConversation();
        }
    }
    return Reply;
}

void AHydeCharacter::EndConversation()
{
    if (ActiveChatNpc) ActiveChatNpc->ResumeFromConversation();
    ActiveChatNpc = nullptr;
    LastChatNpcLine.Empty();
}

// ---------------------------------------------------------------------------
// GRAB / THROW PHYSICS OBJECTS, HOSTAGE HUMAN SHIELD & KIRA VS L SCHEMES!
// ---------------------------------------------------------------------------
AHydePhysicsPropActor* AHydeCharacter::FindNearestGrabbableProp(float MaxDist) const
{
    UWorld* W = GetWorld();
    if (!W) return nullptr;
    AHydePhysicsPropActor* Best = nullptr;
    float BestD = MaxDist;
    const FVector MyLoc = GetActorLocation();
    for (TActorIterator<AHydePhysicsPropActor> It(W); It; ++It)
    {
        if (!It->IsGrabbable()) continue;
        const float D = FVector::Dist2D(MyLoc, It->GetActorLocation());
        if (D < BestD)
        {
            BestD = D;
            Best = *It;
        }
    }
    return Best;
}

FString AHydeCharacter::TryGrabOrThrowObject()
{
    if (DrivenVehicle || IsInConversation() || HostageNpc) return TEXT("");
    GrabAnimTimer = 0.55f;

    if (HeldPhysicsProp)
    {
        const FString Name = HeldPhysicsProp->GetPropDisplayName();
        const FVector AimDir = FollowCamera ? FollowCamera->GetForwardVector() : GetActorForwardVector();
        const float LaunchSpeed = (PersonaMode == EHydePersonaMode::Power || PersonaMode == EHydePersonaMode::Rage) ? 1620.0f : 1240.0f;
        HeldPhysicsProp->ThrowInDirection(AimDir, LaunchSpeed);
        HeldPhysicsProp = nullptr;
        RefreshRightHandWeaponVisual();
        return FString::Printf(TEXT("Threw %s — acoustic distraction lures nearby witnesses & patrols!"), *Name);
    }

    if (AHydePhysicsPropActor* Prop = FindNearestGrabbableProp(245.0f))
    {
        GrabReachTargetWorld = Prop->GetActorLocation();
        bHasGrabReachTarget = true;
        HeldPhysicsProp = Prop;
        Prop->PickUpIntoHand(PoseOverlayDriver, FName(TEXT("hand_r")));
        RefreshRightHandWeaponVisual();
        return FString::Printf(TEXT("Grabbed %s — press [U / X] to throw distraction or [J] to plant false evidence"), *Prop->GetPropDisplayName());
    }
    return TEXT("");
}

bool AHydeCharacter::ForceHoldPropActor(AHydePhysicsPropActor* Prop)
{
    if (!Prop || !PoseOverlayDriver) return false;
    HeldPhysicsProp = Prop;
    bHasGrabReachTarget = false;
    GrabAnimTimer = 0.0f;
    Prop->PickUpIntoHand(PoseOverlayDriver, FName(TEXT("hand_r")));
    RefreshRightHandWeaponVisual();
    return true;
}

void AHydeCharacter::BeginReachGrabVisual(const FVector& TargetWorldPos)
{
    GrabReachTargetWorld = TargetWorldPos;
    bHasGrabReachTarget = true;
    GrabAnimTimer = 0.45f;
}

FString AHydeCharacter::TryToggleHostageShield()
{
    if (DrivenVehicle || IsInConversation() || DraggedBody) return TEXT("");
    if (HostageNpc)
    {
        const FString Name = HostageNpc->GetNpcDisplayName();
        HostageNpc->SetHostageShieldState(false);
        HostageNpc = nullptr;
        RefreshMovementSpeed();
        return FString::Printf(TEXT("Shoved %s free — make your break!"), *Name);
    }
    if (AHydeMetaHumanActor* Target = FindNearestNpc(215.0f, true))
    {
        if (!Target->bCanBeTakenDown) return TEXT("");
        HostageNpc = Target;
        Target->SetHostageShieldState(true);
        UnlockAndEquipKillMethod(EHydeKillMethod::SuppressedPistol);
        GrabAnimTimer = 0.65f;
        HydeRageMeter = FMath::Clamp(HydeRageMeter + 16.0f, 0.0f, 100.0f);
        RefreshMovementSpeed();
        if (UWorld* W = GetWorld())
        {
            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
            {
                if (*It == Target || It->IsDowned() || It->bEnableForensicCrouchPose) continue;
                if (FVector::Dist2D(GetActorLocation(), It->GetActorLocation()) < 1450.0f)
                {
                    It->TriggerWitnessAlarm(GetActorLocation(), true);
                }
            }
        }
        return FString::Printf(TEXT("HUMAN SHIELD — Holding %s hostage with .380 Sidearm! Witnesses panicking · [LMB] Execute · [Z] Release"), *Target->GetNpcDisplayName());
    }
    return TEXT("");
}

FString AHydeCharacter::TryPlantFalseEvidence()
{
    if (DrivenVehicle) return TEXT("");
    if (bDetectiveRoleActive) return TryDetectiveScanOrExposePlant();

    GrabAnimTimer = 0.55f;
    static const TCHAR* SuspectNames[] = { TEXT("Marcus Vance"), TEXT("Dean Arthur Shaw"), TEXT("Theo Hart"), TEXT("Victor Hale") };
    const FString FramedName = SuspectNames[PlantedEvidenceCount % 4];
    const FVector PlantPos = GetActorLocation() + GetActorForwardVector() * 68.0f + FVector(0.0f, 0.0f, -68.0f);

    if (HeldPhysicsProp)
    {
        HeldPhysicsProp->PlantAtLocation(PlantPos, FramedName);
        HeldPhysicsProp = nullptr;
        RefreshRightHandWeaponVisual();
    }
    else if (UWorld* W = GetWorld())
    {
        FActorSpawnParameters SP;
        SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        if (AHydePhysicsPropActor* Planted = W->SpawnActor<AHydePhysicsPropActor>(AHydePhysicsPropActor::StaticClass(), PlantPos, FRotator::ZeroRotator, SP))
        {
            Planted->ConfigureProp(EHydePropKind::BurnerPhone, FString::Printf(TEXT("Planted Burner (%s)"), *FramedName));
            Planted->PlantAtLocation(PlantPos, FramedName);
        }
    }

    ++PlantedEvidenceCount;
    HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 18.0f, 0.0f, 100.0f);
    DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty - 10.0f, 0.0f, 100.0f);
    if (UGameInstance* GI = GetGameInstance())
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
            Sim->CallFakePoliceTip(TEXT("corliss_ave"));

    return FString::Printf(TEXT("KIRA SCHEME — Planted forged burner phone framing %s! (Deception %.0f%%)"), *FramedName, HydeDeceptionScore);
}

void AHydeCharacter::SpawnEvidenceTentAt(const FVector& WorldPos, int32 TagIndex)
{
    UWorld* W = GetWorld();
    if (!W) return;
    const TCHAR* TentPath = (TagIndex == 1)
        ? TEXT("/Game/ArtKit/Meshes/SM_EvidenceTent_01.SM_EvidenceTent_01")
        : ((TagIndex == 2) ? TEXT("/Game/ArtKit/Meshes/SM_EvidenceTent_02.SM_EvidenceTent_02")
                           : TEXT("/Game/ArtKit/HeroV35/SM_Forensic_EvidenceTent_V35.SM_Forensic_EvidenceTent_V35"));
    UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, TentPath);
    if (!SM) SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroV35/SM_Forensic_EvidenceTent_V35.SM_Forensic_EvidenceTent_V35"));
    if (!SM) return;

    FActorSpawnParameters SP;
    SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector GroundPos(WorldPos.X, WorldPos.Y, FMath::Max(1.0, WorldPos.Z));
    if (AStaticMeshActor* Tent = W->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), GroundPos, FRotator(0.0f, GetActorRotation().Yaw + 18.0f, 0.0f), SP))
    {
        if (UStaticMeshComponent* SMC = Tent->GetStaticMeshComponent())
        {
            SMC->SetMobility(EComponentMobility::Movable);
            SMC->SetStaticMesh(SM);
            SMC->SetWorldScale3D(FVector(1.35f));
            SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            SMC->SetCastShadow(true);
        }
    }
}

void AHydeCharacter::SpawnSpentShellCasingAt(const FVector& WorldPos, const FVector& EjectDir)
{
    UWorld* W = GetWorld();
    if (!W) return;
    UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroV35/SM_Forensic_ShellCasing_V35.SM_Forensic_ShellCasing_V35"));
    if (!SM) return;
    FActorSpawnParameters SP;
    SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector LandPos(WorldPos.X + EjectDir.X * 62.0, WorldPos.Y + EjectDir.Y * 62.0, 2.2);
    if (AStaticMeshActor* Shell = W->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), LandPos, FRotator(0.0f, FMath::FRandRange(0.0f, 360.0f), 0.0f), SP))
    {
        if (UStaticMeshComponent* SMC = Shell->GetStaticMeshComponent())
        {
            SMC->SetMobility(EComponentMobility::Movable);
            SMC->SetStaticMesh(SM);
            SMC->SetWorldScale3D(FVector(2.2f)); // Crisp legible brass glint on wet rain asphalt!
            SMC->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }
    }
}

FString AHydeCharacter::TryDetectiveScanOrExposePlant()
{
    UWorld* W = GetWorld();
    if (!W) return TEXT("");
    if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
    {
        DIt->TriggerProceduralFoleyCue(EHydeFoleyCue::UVScannerHum);
    }
    GrabAnimTimer = 0.45f;
    const FVector MyLoc = GetActorLocation();

    // 1. Check for planted false evidence (L-Logic Forgery Exposure!)
    AHydePhysicsPropActor* FoundPlant = nullptr;
    for (TActorIterator<AHydePhysicsPropActor> It(W); It; ++It)
    {
        if (It->IsPlantedEvidence() && FVector::Dist2D(MyLoc, It->GetActorLocation()) < 520.0f)
        {
            FoundPlant = *It;
            break;
        }
    }

    // 2. Check for nearest downed forensic victim with Autopsy Record (generous 11m range for ballistic laser reconstructions!)
    AHydeMetaHumanActor* NearestBody = nullptr;
    float BestBodyDist = 1100.0f;
    for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
    {
        if (!It->IsDowned() || It->IsHiddenInContainer()) continue;
        const float D = FVector::Dist2D(MyLoc, It->GetActorLocation());
        if (D < BestBodyDist)
        {
            BestBodyDist = D;
            NearestBody = *It;
        }
    }

    // Populate live Diegetic Forensic Inspection Card for the HUD!
    ActiveInspectionCard = FHydeForensicInspectionCard();
    ActiveInspectionCard.bVisible = true;
    ActiveInspectionCard.AnchorWorldPos = NearestBody ? (NearestBody->GetActorLocation() + FVector(0.0, 0.0, 32.0))
                                        : (FoundPlant ? FoundPlant->GetActorLocation()
                                                      : (MyLoc + GetActorForwardVector() * 140.0 + FVector(0.0, 0.0, -76.0)));

    if (ActiveDetectiveTool == EHydeDetectiveTool::ForensicCamera35mm)
    {
        bCameraViewfinderActive = true;
        CameraFlashAlpha = 1.0f;
        ++TaggedEvidenceCount;
        SpawnEvidenceTentAt(ActiveInspectionCard.AnchorWorldPos + FVector(38.0, 22.0, 0.0), TaggedEvidenceCount);
        if (NearestBody) NearestBody->MarkForensicEvidenceTagged(TaggedEvidenceCount);
        DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 14.0f, 0.0f, 100.0f);

        ActiveInspectionCard.HeaderTitle = FString::Printf(TEXT("35MM SLR EXHIBIT #%02d LOGGED"), TaggedEvidenceCount);
        ActiveInspectionCard.SubjectName = NearestBody ? FString::Printf(TEXT("VICTIM: %s"), *NearestBody->GetNpcDisplayName().ToUpper()) : TEXT("CRIME SCENE EVIDENCE");
        ActiveInspectionCard.TraumaSummary = (NearestBody && NearestBody->GetForensicAutopsyRecord().bValid)
            ? FString::Printf(TEXT("%s · %s"), *NearestBody->GetForensicAutopsyRecord().CauseOfDeath, *NearestBody->GetForensicAutopsyRecord().WeaponSignature)
            : TEXT("Luminol Rag-Wipe Arc · Blood Oxidation 42s (#9E0B0F)");
        ActiveInspectionCard.TraceChemistry = TEXT("f/2.0 · ISO 1600 · Flash Sync · Pinned to Corkboard DAG");
        ActiveInspectionCard.SuspectBiomechanics = (NearestBody && NearestBody->GetForensicAutopsyRecord().bValid)
            ? FString::Printf(TEXT("EST. CULPRIT MASS: %.0f KG · %s"), NearestBody->GetForensicAutopsyRecord().CulpritMassKg, *NearestBody->GetForensicAutopsyRecord().TraceDnaMatch)
            : TEXT("EST. CULPRIT MASS: 118 KG (APEX HYDE SURGE) · SIZE 10 BOOT");
        return FString::Printf(TEXT("35mm Forensic SLR — Photographed & Placed Evidence Tent #%02d (Case Certainty %.0f%%)"), TaggedEvidenceCount, DetectiveCaseCertainty);
    }

    if (FoundPlant)
    {
        const FString Framed = FoundPlant->GetFramedSuspectName();
        FoundPlant->bPlantedFalseEvidence = false;
        DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 26.0f, 0.0f, 100.0f);
        HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore - 18.0f, 0.0f, 100.0f);

        ActiveInspectionCard.HeaderTitle = TEXT("L-LOGIC FORENSIC ANOMALY EXPOSED");
        ActiveInspectionCard.SubjectName = FString::Printf(TEXT("PLANTED EXHIBIT: %s"), *FoundPlant->GetPropDisplayName().ToUpper());
        ActiveInspectionCard.TraumaSummary = FString::Printf(TEXT("FABRICATED TO FRAME: %s"), *Framed.ToUpper());
        ActiveInspectionCard.TraceChemistry = TEXT("SURFACE RAIN HYDRATION: 0% (AMBIENT DOWNPOUR 98%)");
        ActiveInspectionCard.SuspectBiomechanics = TEXT("DEDUCTION: Placed < 45 seconds ago by killer wearing gloves");
        ActiveInspectionCard.LogicAnomalyNote = TEXT("! FORGED EVIDENCE INVALIDATED — KIRA DECEPTION PENALIZED !");
        ActiveInspectionCard.bAnomalyDetected = true;
        return FString::Printf(TEXT("L-DEDUCTION BREAKTHROUGH — Exposed forged evidence meant to frame %s! (Case Certainty %.0f%%)"), *Framed, DetectiveCaseCertainty);
    }

    if (ActiveDetectiveTool == EHydeDetectiveTool::LuminolSpray)
    {
        TriggerLuminolSpray();
        DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 10.0f, 0.0f, 100.0f);
        ActiveInspectionCard.HeaderTitle = TEXT("LUMINOL CHEMILUMINESCENCE REAGENT");
        ActiveInspectionCard.SubjectName = NearestBody ? FString::Printf(TEXT("HEMOGLOBIN TRACE · %s"), *NearestBody->GetNpcDisplayName().ToUpper()) : TEXT("LATENT BLEACHED BLOOD POOL");
        ActiveInspectionCard.TraumaSummary = TEXT("425nm Blue Luminescence Positive · Rag-Wipe Arcs Exposed");
        ActiveInspectionCard.TraceChemistry = NearestBody
            ? FString::Printf(TEXT("OXIDATION INDEX: %.0f%% · Fresh Scarlet -> Coagulating"), NearestBody->GetBloodOxidationAlpha() * 100.0f)
            : TEXT("OXIDATION INDEX: 5% · Fresh Scarlet #9E0B0F (ToD ±15s)");
        ActiveInspectionCard.SuspectBiomechanics = TEXT("Trace Ammonia Bleach Detected (CHEM-05 Cleanup Attempt)");
        return FString::Printf(TEXT("Luminol Reagent Sprayed — Latent blood wipe exposed (Case Certainty %.0f%%)"), DetectiveCaseCertainty);
    }

    if (ActiveDetectiveTool == EHydeDetectiveTool::TrajectoryLaser)
    {
        DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 12.0f, 0.0f, 100.0f);
        ActiveInspectionCard.HeaderTitle = TEXT("3D BALLISTIC & CAST-OFF LASER RECONSTRUCTION");
        ActiveInspectionCard.SubjectName = NearestBody ? FString::Printf(TEXT("TRAJECTORY LOCK · %s"), *NearestBody->GetNpcDisplayName().ToUpper()) : TEXT("ALLEY BALLISTIC & CAST-OFF VECTOR");
        ActiveInspectionCard.TraumaSummary = (NearestBody && NearestBody->GetForensicAutopsyRecord().bValid)
            ? FString::Printf(TEXT("%s · %s"), *NearestBody->GetForensicAutopsyRecord().CauseOfDeath, *NearestBody->GetForensicAutopsyRecord().WeaponSignature)
            : TEXT("Left-to-Right Arterial Cast-Off · 14° Downward Entry Vector");
        ActiveInspectionCard.TraceChemistry = TEXT(".380 Brass Striation Match + Micro-GSR Cloud within 1.8m");
        ActiveInspectionCard.SuspectBiomechanics = (NearestBody && NearestBody->GetForensicAutopsyRecord().bValid)
            ? FString::Printf(TEXT("SHOOTER HEIGHT: %.2fm · MASS: %.0f KG"), (NearestBody->GetForensicAutopsyRecord().CulpritMassKg >= 100.0f) ? 1.96f : 1.82f, NearestBody->GetForensicAutopsyRecord().CulpritMassKg)
            : TEXT("ATTACKER HEIGHT: 1.96m (HYDE SURGE) · RIGHT-HAND DOMINANT");
        return FString::Printf(TEXT("3D Trajectory Laser Locked — Projected vector back to attacker stance (Certainty %.0f%%)"), DetectiveCaseCertainty);
    }

    // Default: DNA Swab & Magnifying Loupe OR 395nm UV Torch!
    DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 10.0f, 0.0f, 100.0f);
    ActiveInspectionCard.HeaderTitle = (ActiveDetectiveTool == EHydeDetectiveTool::DNASwabKit)
        ? TEXT("DNA SWAB & MAGNIFYING LOUPE AUTOPSY")
        : TEXT("395NM UV FORENSIC BIO-SCAN");
    ActiveInspectionCard.SubjectName = NearestBody ? FString::Printf(TEXT("AUTOPSY: %s"), *NearestBody->GetNpcDisplayName().ToUpper()) : TEXT("WET ASPHALT TRACE SAMPLE");
    ActiveInspectionCard.TraumaSummary = (NearestBody && NearestBody->GetForensicAutopsyRecord().bValid)
        ? FString::Printf(TEXT("%s · %s"), *NearestBody->GetForensicAutopsyRecord().CauseOfDeath, *NearestBody->GetForensicAutopsyRecord().WeaponSignature)
        : TEXT("Latent Fingerprint Ridge + Steel-Silver Hair Follicle");
    ActiveInspectionCard.TraceChemistry = (NearestBody && NearestBody->GetForensicAutopsyRecord().bValid)
        ? NearestBody->GetForensicAutopsyRecord().TraceDnaMatch
        : TEXT("CHEM-06 Fluorescent UV Sweat · Corliss Lab Reagent Signature");
    ActiveInspectionCard.SuspectBiomechanics = (NearestBody && NearestBody->GetForensicAutopsyRecord().bValid)
        ? FString::Printf(TEXT("CULPRIT BIOMECHANICS: %.0f KG · %s"), NearestBody->GetForensicAutopsyRecord().CulpritMassKg, NearestBody->GetForensicAutopsyRecord().bHasLatentUVSweat ? TEXT("APEX HYDE SURGE") : TEXT("JEKYLL BASELINE"))
        : TEXT("CULPRIT BIOMECHANICS: 72 KG -> 118 KG METABOLIC SHIFT");
    return FString::Printf(TEXT("Completed %s Forensic Analysis — Case Certainty %.0f%%"), *GetActiveDetectiveToolLabel(), DetectiveCaseCertainty);
}

void AHydeCharacter::RefreshMovementSpeed()
{
    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        if (HostageNpc) MoveComp->MaxWalkSpeed = 122.0f;
        else if (DraggedBody)
            MoveComp->MaxWalkSpeed = (PersonaMode == EHydePersonaMode::Power || PersonaMode == EHydePersonaMode::Rage) ? 205.0f : 108.0f;
        else if (bIsCrouched)
            MoveComp->MaxWalkSpeed = (PersonaMode == EHydePersonaMode::Intelligence) ? 142.0f : SneakSpeed;
        else
        {
            const bool bCanSprintNow = bSprintActive && (Stamina > 5.0f);
            if (PersonaMode == EHydePersonaMode::Rage) MoveComp->MaxWalkSpeed = bCanSprintNow ? 485.0f : 232.0f;
            else if (PersonaMode == EHydePersonaMode::Power) MoveComp->MaxWalkSpeed = bCanSprintNow ? 425.0f : 204.0f;
            else MoveComp->MaxWalkSpeed = bCanSprintNow ? SprintSpeed : WalkSpeed;
        }
    }
}

void AHydeCharacter::SetSprintActive(bool bActive)
{
    bSprintActive = bActive;
    if (bSprintActive && bIsCrouched) UnCrouch();
    RefreshMovementSpeed();
}

void AHydeCharacter::ApplyRoleWardrobe(bool bDetectiveMode)
{
    bDetectiveRoleActive = bDetectiveMode;
    if (!CoatVisualMesh) return;
    const TCHAR* PrimaryCoat = TEXT("/Game/ArtKit/AAA_Mats/M_AAA_HeroCoat_BlackLeather.M_AAA_HeroCoat_BlackLeather");
    const TCHAR* FallbackCoat = bDetectiveMode
        ? TEXT("/Game/ArtKit/AAA_Mats/M_AAA_WetLeather_Detective.M_AAA_WetLeather_Detective")
        : TEXT("/Game/ArtKit/AAA_Mats/M_AAA_WetLeather_Killer.M_AAA_WetLeather_Killer");

    UMaterialInterface* CoatMat = LoadObject<UMaterialInterface>(nullptr, PrimaryCoat);
    if (!CoatMat) CoatMat = LoadObject<UMaterialInterface>(nullptr, FallbackCoat);
    if (CoatMat) CoatVisualMesh->SetMaterial(1, CoatMat);
    RefreshRightHandWeaponVisual();
}

// ---------------------------------------------------------------------------
// PROXIMITY QUERIES & CONTEXT PROMPTS
// ---------------------------------------------------------------------------
AHydeInteractPortalActor* AHydeCharacter::FindNearestPortal(float MaxDist) const
{
    UWorld* W = GetWorld();
    if (!W) return nullptr;
    AHydeInteractPortalActor* Best = nullptr;
    float BestD = MaxDist;
    const FVector MyLoc = GetActorLocation();
    for (TActorIterator<AHydeInteractPortalActor> It(W); It; ++It)
    {
        if (It->bConsumed) continue;
        if (It->PortalKind == EHydePortalKind::HideBodyDumpster && !DraggedBody) continue;
        const float Limit = FMath::Min(MaxDist, It->InteractionRadius);
        const float D = FVector::Dist2D(MyLoc, It->GetActorLocation());
        if (D < Limit && D < BestD) { BestD = D; Best = *It; }
    }
    return Best;
}

AHydeVehicleActor* AHydeCharacter::FindNearestVehicle(float MaxDist) const
{
    UWorld* W = GetWorld();
    if (!W) return nullptr;
    AHydeVehicleActor* Best = nullptr;
    float BestD = MaxDist;
    const FVector MyLoc = GetActorLocation();
    for (TActorIterator<AHydeVehicleActor> It(W); It; ++It)
    {
        if (It->IsHidden()) continue;
        const float D = FVector::Dist2D(MyLoc, It->GetActorLocation());
        if (D < BestD) { BestD = D; Best = *It; }
    }
    return Best;
}

AHydeMetaHumanActor* AHydeCharacter::FindNearestNpc(float MaxDist, bool bOnlyAlive) const
{
    UWorld* W = GetWorld();
    if (!W) return nullptr;
    AHydeMetaHumanActor* Best = nullptr;
    float BestD = MaxDist;
    const FVector MyLoc = GetActorLocation();
    for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
    {
        if (It->IsHidden() || It->bEnableForensicCrouchPose || It->IsHiddenInContainer() || It->IsHostageShield()) continue;
        if (bOnlyAlive && It->IsDowned()) continue;
        const float D = FVector::Dist2D(MyLoc, It->GetActorLocation());
        if (D < BestD) { BestD = D; Best = *It; }
    }
    return Best;
}

FString AHydeCharacter::GetPrimaryContextPrompt() const
{
    if (IsInConversation()) return TEXT("");
    if (DrivenVehicle) return FString::Printf(TEXT("(A / E) Exit %s"), *DrivenVehicle->GetDisplayName());
    if (HostageNpc) return FString::Printf(TEXT("[RT / LMB] Eliminate Hostage   ·   [Z] Release %s"), *HostageNpc->GetNpcDisplayName());
    if (AHydeInteractPortalActor* Portal = FindNearestPortal())
    {
        if (Portal->PortalKind == EHydePortalKind::HarborBodyDump)
        {
            return bDetectiveRoleActive
                ? TEXT("(A / E) Deploy East River Sonar & Tidal Drift Reconstruction")
                : TEXT("(A / E) Weight & Dump Target into East River (Pier 14)");
        }
        return FString::Printf(TEXT("(A / E) %s"), *Portal->PromptLabel);
    }
    if (DraggedBody)
    {
        if (AHydeVehicleActor* TrunkVeh = FindNearestVehicle(360.0f))
        {
            if (!TrunkVeh->HasBodyInTrunk())
            {
                return FString::Printf(TEXT("(A / E) Stash %s in Trunk of %s"), *DraggedBody->GetNpcDisplayName(), *TrunkVeh->GetDisplayName());
            }
        }
        return FString::Printf(TEXT("(A / E) Drop %s"), *DraggedBody->GetNpcDisplayName());
    }
    // Prioritize picking up an immediate downed body at player's feet (<185cm) before entering a nearby vehicle!
    if (AHydeMetaHumanActor* CloseBody = FindNearestNpc(185.0f, false))
    {
        if (CloseBody->IsDowned())
            return FString::Printf(TEXT("(A / E) %s %s"), (PersonaMode == EHydePersonaMode::Power || PersonaMode == EHydePersonaMode::Rage) ? TEXT("Shoulder-Carry") : TEXT("Drag"), *CloseBody->GetNpcDisplayName());
    }

    if (AHydeVehicleActor* Veh = FindNearestVehicle())
        return FString::Printf(TEXT("(A / E) Drive %s"), *Veh->GetDisplayName());
    if (AHydeMetaHumanActor* Npc = FindNearestNpc())
    {
        if (Npc->IsDowned())
            return FString::Printf(TEXT("(A / E) %s %s"), (PersonaMode == EHydePersonaMode::Power || PersonaMode == EHydePersonaMode::Rage) ? TEXT("Shoulder-Carry") : TEXT("Drag"), *Npc->GetNpcDisplayName());
        if (Npc->GetAiState() == EHydeNpcAiState::CallingPolice && PersonaMode == EHydePersonaMode::Power)
            return FString::Printf(TEXT("(A / E) Silence 911 Call (%s)"), *Npc->GetNpcDisplayName());
        if (bDetectiveRoleActive)
        {
            if (UWorld* W = GetWorld())
            {
                if (TActorIterator<AHydeWorldDirector> DIt(W); DIt && DIt->IsWarrantRoadblockActive() && !DIt->IsSuspectInCustody())
                {
                    return FString::Printf(TEXT("(A / E) Execute Field Arrest — Take %s into Custody"), *Npc->GetNpcDisplayName());
                }
            }
            return FString::Printf(TEXT("(A / E) Cross-Examine %s"), *Npc->GetNpcDisplayName());
        }
        return FString::Printf(TEXT("(A / E) Chat with %s"), *Npc->GetNpcDisplayName());
    }
    if (AHydePhysicsPropActor* Prop = FindNearestGrabbableProp(230.0f))
        return FString::Printf(TEXT("(X / U) Grab %s"), *Prop->GetPropDisplayName());
    return TEXT("");
}

FString AHydeCharacter::GetSecondaryContextPrompt() const
{
    if (IsInConversation() || HostageNpc) return TEXT("");
    if (DrivenVehicle)
    {
        return DrivenVehicle->IsPoliceVehicle()
            ? (bCockpitCamera ? TEXT("[V] Chase Cam   [H] Sirens") : TEXT("[V] Cockpit Cam   [H] Sirens"))
            : (bCockpitCamera ? TEXT("[V] Chase Cam") : TEXT("[V] Cockpit Cam"));
    }
    if (HeldPhysicsProp) return FString::Printf(TEXT("(X / U) Throw %s   ·   [J] Plant False Evidence"), *HeldPhysicsProp->GetPropDisplayName());
    if (!DraggedBody && !bDetectiveRoleActive)
    {
        if (AHydeMetaHumanActor* Npc = FindNearestNpc(240.0f, true))
        {
            if (Npc->bCanBeTakenDown)
                return FString::Printf(TEXT("[RT / LMB] %s   ·   [Z] Hostage (%s)"), *GetActiveKillMethodLabel(), *Npc->GetNpcDisplayName());
        }
    }
    return TEXT("");
}

// ---------------------------------------------------------------------------
// VEHICLES
// ---------------------------------------------------------------------------
void AHydeCharacter::EnterVehicleActor(AHydeVehicleActor* Vehicle)
{
    if (!Vehicle || DrivenVehicle) return;
    EndConversation();
    if (HostageNpc) { HostageNpc->SetHostageShieldState(false); HostageNpc = nullptr; }
    DraggedBody = nullptr;
    DrivenVehicle = Vehicle;
    bCockpitCamera = false;
    DrivenVehicle->SetPlayerDriving(true);

    if (PoseOverlayDriver) PoseOverlayDriver->SetVisibility(false, true);
    if (GetCapsuleComponent()) GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (UCharacterMovementComponent* Mv = GetCharacterMovement())
    {
        Mv->StopMovementImmediately();
        Mv->SetMovementMode(MOVE_None);
    }
    SetActorLocationAndRotation(DrivenVehicle->GetActorLocation() + FVector(0.0, 0.0, 88.0), DrivenVehicle->GetActorRotation());
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
        PC->SetControlRotation(FRotator(-8.0f, DrivenVehicle->GetActorRotation().Yaw, 0.0f));
}

void AHydeCharacter::ExitVehicleActor()
{
    if (!DrivenVehicle) return;
    const FVector ExitLoc = DrivenVehicle->GetDriverExitLocation();
    const FRotator ExitRot(0.0f, DrivenVehicle->GetActorRotation().Yaw, 0.0f);
    if (APlayerController* PC = Cast<APlayerController>(GetController())) PC->SetViewTargetWithBlend(this, 0.15f);
    DrivenVehicle->SetPlayerDriving(false);
    DrivenVehicle = nullptr;
    bCockpitCamera = false;
    bHandbrakeActive = false;

    SetActorLocationAndRotation(ExitLoc, ExitRot, false, nullptr, ETeleportType::TeleportPhysics);
    if (GetCapsuleComponent()) GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    if (UCharacterMovementComponent* Mv = GetCharacterMovement()) Mv->SetMovementMode(MOVE_Walking);
    if (PoseOverlayDriver) PoseOverlayDriver->SetVisibility(true, true);
    RefreshMovementSpeed();
    RefreshRightHandWeaponVisual();
}

void AHydeCharacter::ToggleVehicleCamera()
{
    if (!DrivenVehicle) return;
    bCockpitCamera = !bCockpitCamera;
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
        PC->SetViewTargetWithBlend(bCockpitCamera ? static_cast<AActor*>(DrivenVehicle) : static_cast<AActor*>(this), 0.18f);
}

FString AHydeCharacter::ToggleVehicleSiren()
{
    if (!DrivenVehicle) return TEXT("");
    if (!DrivenVehicle->IsPoliceVehicle()) return TEXT("This vehicle has no emergency lightbar.");
    DrivenVehicle->ToggleEmergencyStrobes();
    return DrivenVehicle->AreStrobesActive()
        ? TEXT("Ashgrove PD emergency lightbar & wail siren ENGAGED")
        : TEXT("Emergency lightbar & siren silenced");
}

void AHydeCharacter::ApplyVehicleDriveInput(float Throttle, float Steer, float DeltaSeconds)
{
    if (!DrivenVehicle) return;
    DrivenVehicle->DriveInput(Throttle, Steer, bHandbrakeActive, DeltaSeconds);
    SetActorLocation(DrivenVehicle->GetActorLocation() + FVector(0.0, 0.0, 88.0));
    SetActorRotation(DrivenVehicle->GetActorRotation());
    if (!bCockpitCamera)
    {
        if (APlayerController* PC = Cast<APlayerController>(GetController()))
        {
            if (FMath::Abs(Throttle) > 0.1f)
            {
                const FRotator Cur = PC->GetControlRotation();
                PC->SetControlRotation(FMath::RInterpTo(Cur, FRotator(-9.0f, DrivenVehicle->GetActorRotation().Yaw, 0.0f), DeltaSeconds, 2.8f));
            }
        }
    }
}

// ---------------------------------------------------------------------------
// UNIFIED [E / A] INTERACT & [LMB / RT] KILL METHODS
// ---------------------------------------------------------------------------
FString AHydeCharacter::TryPrimaryInteract()
{
    if (IsInConversation())
    {
        EndConversation();
        return TEXT("Ended conversation");
    }
    if (DrivenVehicle)
    {
        const FString Name = DrivenVehicle->GetDisplayName();
        ExitVehicleActor();
        return FString::Printf(TEXT("Exited %s"), *Name);
    }

    if (AHydeInteractPortalActor* Portal = FindNearestPortal())
    {
        GrabAnimTimer = 0.45f;
        UHydeSimSubsystem* Sim = GetGameInstance() ? GetGameInstance()->GetSubsystem<UHydeSimSubsystem>() : nullptr;
        switch (Portal->PortalKind)
        {
            case EHydePortalKind::HideBodyDumpster:
                if (DraggedBody)
                {
                    const FString Name = DraggedBody->GetNpcDisplayName();
                    DraggedBody->HideBodyInContainer();
                    DraggedBody = nullptr;
                    HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 12.0f, 0.0f, 100.0f);
                    RefreshMovementSpeed();
                    return FString::Printf(TEXT("Hid %s inside steel dumpster — body concealed from patrols!"), *Name);
                }
                break;

            case EHydePortalKind::PickupWeapon:
            {
                const EHydeKillMethod Method = static_cast<EHydeKillMethod>(FMath::Clamp(Portal->GrantKillMethodIndex, 0, 5));
                UnlockAndEquipKillMethod(Method);
                Portal->bConsumed = true;
                return FString::Printf(TEXT("Acquired & gripped %s — [LB / G] to cycle methods"), *GetActiveKillMethodLabel());
            }

            case EHydePortalKind::PoisonStation:
                UnlockAndEquipKillMethod(EHydeKillMethod::PoisonVial);
                HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 15.0f, 0.0f, 100.0f);
                if (AHydeMetaHumanActor* Target = FindNearestNpc(520.0f, true))
                {
                    Target->TriggerPoisonedDelayed(5.5f);
                    return FString::Printf(TEXT("Spiked coffee with Corliss sedative — %s will collapse silently in ~5s (zero blood)!"), *Target->GetNpcDisplayName());
                }
                return TEXT("Spiked diner coffee pot with Corliss Lab Poison Vial");

            case EHydePortalKind::ElectrocuteTrap:
                HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 16.0f, 0.0f, 100.0f);
                if (AHydeMetaHumanActor* Victim = FindNearestNpc(620.0f, true))
                {
                    Victim->TriggerDownedState(FVector::ForwardVector, false, 0.0f);
                    if (TakedownImpactSfx) UGameplayStatics::PlaySound2D(this, TakedownImpactSfx, 0.85f);
                    return FString::Printf(TEXT("HIGH-VOLTAGE PUDDLE ACCIDENT — %s electrocuted (zero blood, ruled accidental)!"), *Victim->GetNpcDisplayName());
                }
                return Sim ? Sim->TriggerCorlissBlackout() : TEXT("High-voltage junction arced into wet alley puddle!");

            case EHydePortalKind::ReadNewspaperBox:
                if (APlayerController* PC = Cast<APlayerController>(GetController()))
                    if (AHydeHUD* HUD = Cast<AHydeHUD>(PC->GetHUD())) HUD->ToggleLedger();
                return TEXT("Opened The Redhook Ledger street edition");

            case EHydePortalKind::EnterBuilding:
            case EHydePortalKind::ExitBuilding:
            case EHydePortalKind::SubwayTransit:
                SetActorLocationAndRotation(Portal->DestinationLocation, FRotator(0.0f, Portal->DestinationYaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                if (AController* PC = GetController()) PC->SetControlRotation(FRotator(-4.0f, Portal->DestinationYaw, 0.0f));
                SetCurrentLocationLabel(Portal->DestinationZoneTitle);
                if (Portal->PortalKind == EHydePortalKind::SubwayTransit)
                {
                    if (UWorld* W = GetWorld())
                    {
                        for (TActorIterator<AHydeVehicleActor> VIt(W); VIt; ++VIt)
                        {
                            if (VIt->IsPoliceVehicle() && VIt->IsPursuitActive())
                            {
                                VIt->SetPursuitActive(false);
                            }
                        }
                    }
                    BroadcastWorldConsequenceRumor(
                        TEXT("Metro Turnstile Cam #4 flagged a silver-haired figure boarding the Ashgrove Express during the blackout."),
                        TEXT("21:44 Subway Express swipe contradicts Corliss Hall study alibi"));
                    return FString::Printf(TEXT("SUBWAY EXPRESS ESCAPE — Police pursuit shaken! Arrived at %s"), *Portal->DestinationZoneTitle);
                }
                return FString::Printf(TEXT("%s — %s"), *Portal->PromptLabel, *Portal->DestinationZoneTitle);

            case EHydePortalKind::WashBlood:
                bLocalBloody = false;
                Health = FMath::Min(100.0f, Health + 25.0f);
                return TEXT("Washed blood off hands & leather coat — forensic trace wiped clean");

            case EHydePortalKind::DisguiseLocker:
                bLocalBloody = false;
                HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 10.0f, 0.0f, 100.0f);
                if (CoatVisualMesh)
                    if (UMaterialInterface* CleanCoat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/ArtKit/AAA_Mats/MI_AAA_Ped_Coat_Olive.MI_AAA_Ped_Coat_Olive")))
                        CoatVisualMesh->SetMaterial(1, CleanCoat);
                return TEXT("Swapped into clean Redhook campus overcoat — witness description broken");

            case EHydePortalKind::SabotageCCTV:
                if (Portal->GetActorLocation().Y < -11000.0 && Portal->GetActorLocation().Y > -17000.0)
                {
                    return TriggerBodegaVHSTape();
                }
                if (Portal->GetActorLocation().Y < -4000.0)
                {
                    return TriggerMercerGridBreaker2();
                }
                HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 14.0f, 0.0f, 100.0f);
                BroadcastWorldConsequenceRumor(
                    TEXT("Half of Corliss Ave went pitch-dark when Circuit 1 popped — right when Marcus Vance vanished!"),
                    TEXT("Corliss Circuit 1 breaker forced open at 21:41"));
                return Sim ? Sim->TriggerCorlissBlackout() : TEXT("District Circuit 1 tripped — streetlights & CCTV offline");

            case EHydePortalKind::PayphoneTip:
                HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 12.0f, 0.0f, 100.0f);
                return Sim ? Sim->CallFakePoliceTip(TEXT("ravenhill_park")) : TEXT("Called anonymous police tip — patrols diverted");

            case EHydePortalKind::TamperEvidenceVault:
                if (Portal->GetActorLocation().Y > 4500.0 && Portal->GetActorLocation().Y < 6000.0)
                {
                    return TriggerVanguardCustodyDrop();
                }
                if (bDetectiveRoleActive)
                {
                    DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 18.0f, 0.0f, 100.0f);
                    return FString::Printf(TEXT("PRECINCT LAB AUDIT — Sealed Sal's Alley exhibit verified in vault (Case Certainty %.0f%%)"), DetectiveCaseCertainty);
                }
                else
                {
                    bLocalBloody = false;
                    HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 24.0f, 0.0f, 100.0f);
                    DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty - 25.0f, 0.0f, 100.0f);
                    return FString::Printf(TEXT("PRECINCT 76 HEIST — Swapped DNA & wiped Sal's Diner exhibit in vault! (Deception %.0f%%)"), HydeDeceptionScore);
                }

            case EHydePortalKind::AlchemyBench:
                UnlockAndEquipKillMethod(EHydeKillMethod::PoisonVial);
                HydeRageMeter = 100.0f;
                HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 14.0f, 0.0f, 100.0f);
                return FString::Printf(TEXT("CORLISS ALCHEMY BENCH — Synthesized %s (Apex Surge Ready)"), *GetActiveAlchemyLabel());

            case EHydePortalKind::HarborBodyDump:
                if (bDetectiveRoleActive)
                {
                    return TriggerHarborSonarScan();
                }
                else
                {
                    FString VictimToDump;
                    if (DraggedBody)
                    {
                        VictimToDump = DraggedBody->GetNpcDisplayName();
                        DraggedBody->HideBodyInContainer();
                        DraggedBody = nullptr;
                        RefreshMovementSpeed();
                    }
                    else if (AHydeVehicleActor* PierVeh = FindNearestVehicle(1150.0f))
                    {
                        if (PierVeh->HasBodyInTrunk())
                        {
                            VictimToDump = PierVeh->RetrieveBodyFromTrunk();
                        }
                    }
                    if (!VictimToDump.IsEmpty())
                    {
                        return TriggerHarborBodyDisposal(VictimToDump);
                    }
                    return TEXT("PIER 14 SEAWALL — Bring a downed target or trunk-concealed vehicle here to dump in the East River");
                }
        }
    }

    if (DraggedBody)
    {
        const FString Name = DraggedBody->GetNpcDisplayName();
        if (AHydeVehicleActor* TrunkVeh = FindNearestVehicle(360.0f))
        {
            if (!TrunkVeh->HasBodyInTrunk() && TrunkVeh->StashBodyInTrunk(Name))
            {
                DraggedBody->HideBodyInContainer();
                DraggedBody = nullptr;
                HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 16.0f, 0.0f, 100.0f);
                BroadcastWorldConsequenceRumor(
                    FString::Printf(TEXT("Someone stuffed a heavy canvas load into a %s trunk on Corliss Ave and peeled north toward Pier 14!"), *TrunkVeh->GetDisplayName()),
                    TEXT("Trunk-rubber scuff & fresh blood smear on charcoal coupe bumper"));
                RefreshMovementSpeed();
                return FString::Printf(TEXT("TRUNK CONCEALMENT — Stashed %s in %s trunk! Drive to Waterfront Piers to dump in East River"), *Name, *TrunkVeh->GetDisplayName());
            }
        }
        DraggedBody = nullptr;
        RefreshMovementSpeed();
        return FString::Printf(TEXT("Dropped %s — hide in a dumpster or vehicle trunk ([E]) to prevent discovery"), *Name);
    }

    // Prioritize picking up an immediate downed body at player's feet (<185cm) before entering a nearby vehicle!
    if (AHydeMetaHumanActor* CloseBody = FindNearestNpc(185.0f, false))
    {
        if (CloseBody->IsDowned())
        {
            DraggedBody = CloseBody;
            bSprintActive = false;
            RefreshMovementSpeed();
            return FString::Printf(TEXT("Carrying %s — approach a vehicle trunk or dumpster and press [A / E] to conceal"), *CloseBody->GetNpcDisplayName());
        }
    }

    if (AHydeVehicleActor* Veh = FindNearestVehicle())
    {
        EnterVehicleActor(Veh);
        return Veh->IsPoliceVehicle()
            ? FString::Printf(TEXT("Commandeered %s — [V] Cockpit Cam · [H] Sirens · [E] Exit"), *Veh->GetDisplayName())
            : FString::Printf(TEXT("Driving %s — [W/S] Drive · [A/D] Steer · [Space] Drift · [V] Cockpit"), *Veh->GetDisplayName());
    }

    if (AHydeMetaHumanActor* Npc = FindNearestNpc())
    {
        if (Npc->IsDowned())
        {
            DraggedBody = Npc;
            bSprintActive = false;
            RefreshMovementSpeed();
            const bool bCarry = (PersonaMode == EHydePersonaMode::Power || PersonaMode == EHydePersonaMode::Rage);
            return FString::Printf(TEXT("%s %s — bring to an alley dumpster ([E]) to conceal"),
                                   bCarry ? TEXT("Shoulder-carrying") : TEXT("Dragging"), *Npc->GetNpcDisplayName());
        }
        if (Npc->GetAiState() == EHydeNpcAiState::CallingPolice && (PersonaMode == EHydePersonaMode::Power || PersonaMode == EHydePersonaMode::Rage))
        {
            if (Npc->SilenceWitness911())
            {
                HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 10.0f, 0.0f, 100.0f);
                return FString::Printf(TEXT("Intimidated %s — 911 call cut off before dispatch!"), *Npc->GetNpcDisplayName());
            }
        }
        if (bDetectiveRoleActive)
        {
            if (UWorld* W = GetWorld())
            {
                if (TActorIterator<AHydeWorldDirector> DIt(W); DIt && DIt->IsWarrantRoadblockActive() && !DIt->IsSuspectInCustody())
                {
                    DetectiveCaseCertainty = 100.0f;
                    Npc->SetFacialExpression(2);
                    return DIt->CompleteFieldArrest();
                }
            }
        }
        bool bBlackout = false;
        bool bDet = bDetectiveRoleActive;
        if (UGameInstance* GI = GetGameInstance())
            if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
            {
                bBlackout = Sim->IsDistrictBlackedOut(0);
                bDet = (Sim->GetCurrentRole() == EHydePlayerRole::Detective);
            }
        const FString Opening = Npc->InteractDialogue(bLocalBloody, bBlackout, bDet);
        if (!Npc->IsDowned() && Npc->GetAiState() != EHydeNpcAiState::CallingPolice && Npc->GetAiState() != EHydeNpcAiState::Fleeing)
        {
            StartConversationWith(Npc, Opening);
        }
        return Opening;
    }

    return TEXT("");
}

bool AHydeCharacter::ForcePreviewTakedownPose(AHydeMetaHumanActor* Target, EHydeKillMethod Method, float FreezeAlpha)
{
    if (!Target) return false;
    UnlockAndEquipKillMethod(Method);
    ActiveTakedownTarget = Target;
    ActiveTakedownMethod = Method;
    bTakedownPreviewFrozen = true;
    TakedownPreviewAlpha = FMath::Clamp(FreezeAlpha, 0.05f, 0.95f);
    TakedownElapsed = TakedownPreviewAlpha * TakedownDuration;

    const FVector HitDir = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
    const FVector SafeFwd = HitDir.IsNearlyZero() ? GetActorForwardVector() : HitDir;
    SetActorRotation(SafeFwd.Rotation());

    // Position victim at exact ergonomic close-quarters distance (TeleportPhysics -> zero capsule pushback!)
    if (Method == EHydeKillMethod::GarroteWire || Method == EHydeKillMethod::BareHandsSubdue || Method == EHydeKillMethod::CombatBlade)
    {
        const float Sep = (Method == EHydeKillMethod::GarroteWire) ? 31.0f : 35.0f;
        Target->SetActorLocationAndRotation(
            FVector(GetActorLocation().X + SafeFwd.X * Sep,
                    GetActorLocation().Y + SafeFwd.Y * Sep,
                    FMath::Max(2.0, GetActorLocation().Z - 88.0)),
            SafeFwd.Rotation(), false, nullptr, ETeleportType::TeleportPhysics);
    }
    RefreshRightHandWeaponVisual();
    Target->BeginSynchronizedTakedown(static_cast<int32>(Method), GetActorLocation(), SafeFwd);
    Target->UpdateSynchronizedTakedownPose(static_cast<int32>(Method), TakedownPreviewAlpha, GetActorLocation(), SafeFwd);
    return true;
}

FString AHydeCharacter::TryMeleeOrStealthTakedown()
{
    if (DrivenVehicle || DraggedBody || IsInConversation() || ActiveTakedownTarget != nullptr) return TEXT("");
    if (HeldPhysicsProp) return TryGrabOrThrowObject();
    if (bDetectiveRoleActive) return TryDetectiveScanOrExposePlant();

    const float MaxRange = (ActiveKillMethod == EHydeKillMethod::SuppressedPistol) ? 1650.0f : 255.0f;
    AHydeMetaHumanActor* Target = HostageNpc ? HostageNpc.Get() : FindNearestNpc(MaxRange, true);
    if (!Target || !Target->bCanBeTakenDown) return TEXT("");

    if (HostageNpc)
    {
        HostageNpc->SetHostageShieldState(false);
        HostageNpc = nullptr;
    }

    const FVector HitDir = (Target->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
    SetActorRotation(HitDir.Rotation());
    StrikeAnimTimer = 0.55f;
    GrabAnimTimer = 0.55f;
    Stamina = FMath::Max(0.0f, Stamina - 14.0f);

    if (TakedownImpactSfx)
    {
        const float Vol = (ActiveKillMethod == EHydeKillMethod::GarroteWire ||
                           ActiveKillMethod == EHydeKillMethod::PoisonVial ||
                           ActiveKillMethod == EHydeKillMethod::SuppressedPistol) ? 0.36f : 0.90f;
        UGameplayStatics::PlaySound2D(this, TakedownImpactSfx, Vol);
    }

    if (ActiveKillMethod == EHydeKillMethod::PoisonVial)
    {
        Target->TriggerPoisonedDelayed(5.0f);
        HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 14.0f, 0.0f, 100.0f);
        return FString::Printf(TEXT("Slipped Corliss Alchemy Vial into %s — silent delayed collapse in 5s (zero blood)!"), *Target->GetNpcDisplayName());
    }

    // Launch real-time synchronized two-actor takedown animation (finishes cleanly inside Tick!)
    ActiveTakedownTarget = Target;
    ActiveTakedownMethod = ActiveKillMethod;
    bTakedownPreviewFrozen = false;
    TakedownElapsed = 0.0f;
    TakedownDuration = (ActiveKillMethod == EHydeKillMethod::SuppressedPistol) ? 0.55f
                     : ((ActiveKillMethod == EHydeKillMethod::GarroteWire || ActiveKillMethod == EHydeKillMethod::BareHandsSubdue) ? 1.35f : 0.92f);

    if (ActiveKillMethod == EHydeKillMethod::GarroteWire || ActiveKillMethod == EHydeKillMethod::BareHandsSubdue || ActiveKillMethod == EHydeKillMethod::CombatBlade)
    {
        const float Sep = (ActiveKillMethod == EHydeKillMethod::GarroteWire) ? 38.0f : 42.0f;
        Target->SetActorLocation(FVector(GetActorLocation().X + HitDir.X * Sep,
                                         GetActorLocation().Y + HitDir.Y * Sep,
                                         FMath::Max(2.0, GetActorLocation().Z - 88.0)));
    }
    else if (ActiveKillMethod == EHydeKillMethod::SuppressedPistol)
    {
        // Eject physical .380 spent brass shell casing to the right onto the wet pavement!
        SpawnSpentShellCasingAt(GetActorLocation(), GetActorRightVector());
    }

    RefreshRightHandWeaponVisual();
    Target->BeginSynchronizedTakedown(static_cast<int32>(ActiveKillMethod), GetActorLocation(), HitDir);

    switch (ActiveKillMethod)
    {
        case EHydeKillMethod::GarroteWire:
            return FString::Printf(TEXT("GARROTE WIRE LOCK — Strangling %s (near-zero blood · silent lethal)"), *Target->GetNpcDisplayName());
        case EHydeKillMethod::CombatBlade:
            return FString::Printf(TEXT("ARTERIAL BLADE TAKEDOWN — Executing %s (blood cast-off trace!)"), *Target->GetNpcDisplayName());
        case EHydeKillMethod::HeavyBlunt:
            return FString::Printf(TEXT("HEAVY CROWBAR STRIKE — Crushing %s (cranial trauma trace!)"), *Target->GetNpcDisplayName());
        case EHydeKillMethod::SuppressedPistol:
            return FString::Printf(TEXT("SUPPRESSED .380 SHOT — Downed %s (spent brass casing & ballistic trail left!)"), *Target->GetNpcDisplayName());
        case EHydeKillMethod::BareHandsSubdue:
        default:
            return FString::Printf(TEXT("REAR CHOKEHOLD — Subduing %s (silent non-lethal · zero blood)"), *Target->GetNpcDisplayName());
    }
}

// ---------------------------------------------------------------------------
// REAL-TIME PROCEDURAL-OVER-MOCAP SKELETAL POSE OVERLAY (SQUAT / SPRINT / HAND GRIP / GRAB!)
// ---------------------------------------------------------------------------
void AHydeCharacter::UpdateRealTimeSkeletalPoseOverlay(float SafeDt, float GroundSpeed)
{
    if (!GetMesh() || !PoseOverlayDriver || DrivenVehicle) return;

    // 1. Drive Epic's base mocap BlendSpace on hidden driver mesh
    if (bUsingBlendSpace)
    {
        if (UAnimSingleNodeInstance* SingleNode = GetMesh()->GetSingleNodeInstance())
        {
            const float BlendSpeed = bIsCrouched ? FMath::Min(GroundSpeed, 145.0f) : SmoothedGaitSpeed;
            SingleNode->SetBlendSpacePosition(FVector(FMath::Clamp(BlendSpeed, 0.0f, 360.0f), 0.0f, 0.0f));
            const float PlayRate = (GroundSpeed > 250.0f) ? 1.52f : ((GroundSpeed > 20.0f) ? FMath::Clamp(GroundSpeed / 165.0f, 0.72f, 1.38f) : 1.0f);
            SingleNode->SetPlayRate(PlayRate);
        }
    }
    GetMesh()->TickAnimation(SafeDt, false);
    GetMesh()->RefreshBoneTransforms();

    // 2. Copy base mocap skeleton into PoseOverlayDriver
    PoseOverlayDriver->CopyPoseFromSkeletalComponent(GetMesh());

    // 3. Smoothly compute target pose weights (Stealth Squat, Sprint, Hand Weapon Grip, Grab/Hostage!)
    const float TargetCrouch = bIsCrouched ? 1.0f : 0.0f;
    const float TargetSprint = (!bIsCrouched && bSprintActive && GroundSpeed > 220.0f) ? 1.0f : 0.0f;
    const bool bHoldingVisibleItem = (HeldPhysicsProp != nullptr) || (RightHandItemMesh && RightHandItemMesh->IsVisible());
    const float TargetHold = bHoldingVisibleItem ? 1.0f : 0.0f;
    const float TargetGrab = (HostageNpc != nullptr || GrabAnimTimer > 0.0f) ? 1.0f : 0.0f;

    CrouchPoseBlend = FMath::FInterpTo(CrouchPoseBlend, TargetCrouch, SafeDt, 9.5f);
    SprintPoseBlend = FMath::FInterpTo(SprintPoseBlend, TargetSprint, SafeDt, 8.5f);
    WeaponHoldBlend = FMath::FInterpTo(WeaponHoldBlend, TargetHold,   SafeDt, 10.0f);
    GrabPoseBlend   = FMath::FInterpTo(GrabPoseBlend,   TargetGrab,   SafeDt, 12.0f);

    // 4. TRUE ANALYTIC 2-BONE IK STEALTH SQUAT (ComponentSpace: +Y=forward, -X=right, +Z=up!)
    if (CrouchPoseBlend > 0.01f)
    {
        const FVector FootLOrig = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("foot_l")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector FootROrig = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("foot_r")), EBoneSpaces::ComponentSpace).GetLocation();

        TranslateSingleBoneCS(PoseOverlayDriver, FName(TEXT("pelvis")), FVector(0.0f, 6.0f * CrouchPoseBlend, -34.0f * CrouchPoseBlend));
        // Pitch upper torso stealthily forward around CS X-axis (forward = +Y, up = +Z -> X-axis pitch leans +Y!)
        RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_01")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(-14.0f * CrouchPoseBlend)));
        RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_02")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(-10.0f * CrouchPoseBlend)));
        RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("neck_01")),  FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(14.0f * CrouchPoseBlend)));
        RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("head")),     FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(10.0f * CrouchPoseBlend)));

        // Pin both feet firmly onto the wet pavement via 2-bone analytic leg IK with knees bent forward (+Y)!
        const FVector FootLTarget = FMath::Lerp(FootLOrig, FVector(FootLOrig.X + 4.0f, FootLOrig.Y + 14.0f, FootLOrig.Z), CrouchPoseBlend);
        const FVector FootRTarget = FMath::Lerp(FootROrig, FVector(FootROrig.X - 4.0f, FootROrig.Y - 12.0f, FootROrig.Z), CrouchPoseBlend);
        SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("thigh_l")), FName(TEXT("calf_l")), FName(TEXT("foot_l")), FootLTarget, FootLTarget + FVector(6.0f, 68.0f, 38.0f));
        SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("thigh_r")), FName(TEXT("calf_r")), FName(TEXT("foot_r")), FootRTarget, FootRTarget + FVector(-6.0f, 68.0f, 38.0f));
    }

    // 5. ATHLETIC FULL SPRINT OVERLAY (forward runner drive + pumping bent elbows via 2-bone IK!)
    if (SprintPoseBlend > 0.01f)
    {
        RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_01")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(-12.0f * SprintPoseBlend)));
        const FVector ShR = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("upperarm_r")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector ShL = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("upperarm_l")), EBoneSpaces::ComponentSpace).GetLocation();
        const float Swing = FMath::Sin(CameraBobPhase) * 20.0f * SprintPoseBlend;
        const FVector HandRCur = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("hand_r")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector HandLCur = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("hand_l")), EBoneSpaces::ComponentSpace).GetLocation();
        SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")),
                          FMath::Lerp(HandRCur, ShR + FVector(-8.0f, 24.0f + Swing, -24.0f), SprintPoseBlend), ShR + FVector(-14.0f, -38.0f, -26.0f));
        SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")),
                          FMath::Lerp(HandLCur, ShL + FVector( 8.0f, 24.0f - Swing, -24.0f), SprintPoseBlend), ShL + FVector( 14.0f, -38.0f, -26.0f));
    }

    // 6. SYNCHRONIZED ANIMATED TAKEDOWNS + TWO-HAND PISTOL WEAVER AIM + 35MM CAMERA VIEWFINDER + ANATOMICAL WEAPON/OBJECT GRIPS!
    const bool bInTakedownNow = (ActiveTakedownTarget != nullptr);
    const bool bPistolAimNow = (!bDetectiveRoleActive && !HeldPhysicsProp && ActiveKillMethod == EHydeKillMethod::SuppressedPistol);
    const bool bCameraAimNow = (bDetectiveRoleActive && !HeldPhysicsProp && ActiveDetectiveTool == EHydeDetectiveTool::ForensicCamera35mm);
    const bool bLoupeInspectNow = (bDetectiveRoleActive && !HeldPhysicsProp && ActiveDetectiveTool == EHydeDetectiveTool::DNASwabKit);
    const bool bTwoHandCarry = (HeldPhysicsProp != nullptr && HeldPhysicsProp->RequiresTwoHandCarry());
    const bool bTopHandleCarry = (HeldPhysicsProp != nullptr && HeldPhysicsProp->IsTopHandleCarry());
    EHydeHandGripStyle ActiveRightGrip = EHydeHandGripStyle::RelaxedNatural;
    if (HeldPhysicsProp)
    {
        ActiveRightGrip = static_cast<EHydeHandGripStyle>(FMath::Clamp(HeldPhysicsProp->GetPreferredGripStyleRaw(), 1, 4));
    }
    else if (RightHandItemMesh && RightHandItemMesh->IsVisible())
    {
        if (bPistolAimNow || (bDetectiveRoleActive && ActiveDetectiveTool == EHydeDetectiveTool::LuminolSpray))
            ActiveRightGrip = EHydeHandGripStyle::TriggerSprayGrip;
        else if (bCameraAimNow)
            ActiveRightGrip = EHydeHandGripStyle::WideObjectCarry;
        else if (bDetectiveRoleActive || ActiveKillMethod == EHydeKillMethod::PoisonVial)
            ActiveRightGrip = EHydeHandGripStyle::CylinderBottleGrip;
        else
            ActiveRightGrip = EHydeHandGripStyle::PowerToolGrip;
    }

    if (bInTakedownNow)
    {
        const float A = bTakedownPreviewFrozen ? TakedownPreviewAlpha : FMath::Clamp(TakedownElapsed / FMath::Max(0.1f, TakedownDuration), 0.0f, 1.0f);
        const FVector ShR = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("upperarm_r")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector ShL = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("upperarm_l")), EBoneSpaces::ComponentSpace).GetLocation();

        if (ActiveTakedownMethod == EHydeKillMethod::GarroteWire)
        {
            // HITMAN 47 GARROTE WIRE CHOREOGRAPHY: Wide elbow poles pass cleanly outside victim shoulders while locking BOTH hands on opposite sides of victim's throat!
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_01")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(-5.0f)));
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_r")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(-12.0f)));
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_l")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians( 12.0f)));
            const FVector VicNeckW = ActiveTakedownTarget->GetWorldBoneLocation(FName(TEXT("neck_01")));
            const FVector VicNeckCS = PoseOverlayDriver->GetComponentTransform().InverseTransformPosition(VicNeckW);
            const FVector TargetR = VicNeckCS + FVector(-14.0f, 5.5f, -2.5f);
            const FVector TargetL = VicNeckCS + FVector( 14.0f, 5.5f, -2.5f);
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")), TargetR, ShR + FVector(-48.0f, -6.0f, -22.0f));
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")), TargetL, ShL + FVector( 48.0f, -6.0f, -22.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, true,  EHydeHandGripStyle::PowerToolGrip, 1.0f);
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::PowerToolGrip, 1.0f);
        }
        else if (ActiveTakedownMethod == EHydeKillMethod::CombatBlade)
        {
            // ARTERIAL BLADE TAKEDOWN: Coiled muscular stance — left hand clamps victim's mouth/jaw, right hand holds gleaming 2K Forged Steel Knife beside carotid!
            const float Thrust = FMath::Sin(FMath::Min(1.0f, A * 1.35f) * PI * 0.5f);
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_02")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(8.0f * Thrust)));
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_l")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(16.0f)));
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_r")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(-14.0f * Thrust)));
            const FVector VicHeadCS = PoseOverlayDriver->GetComponentTransform().InverseTransformPosition(ActiveTakedownTarget->GetWorldBoneLocation(FName(TEXT("head"))));
            const FVector VicNeckCS = PoseOverlayDriver->GetComponentTransform().InverseTransformPosition(ActiveTakedownTarget->GetWorldBoneLocation(FName(TEXT("neck_01"))));
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")), VicHeadCS + FVector(4.0f, 9.0f, -5.0f), ShL + FVector(46.0f, -6.0f, -18.0f));
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")), VicNeckCS + FVector(-16.5f, 7.5f, -4.5f), ShR + FVector(-48.0f, -14.0f, -24.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, true,  EHydeHandGripStyle::PowerToolGrip, 1.0f);
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::WideObjectCarry, 1.0f);
        }
        else if (ActiveTakedownMethod == EHydeKillMethod::HeavyBlunt)
        {
            // HEAVY CROWBAR OVERHEAD-DIAGONAL SWING!
            const float SwingT = (A < 0.38f) ? (-A / 0.38f) : FMath::Min(1.0f, (A - 0.38f) / 0.40f);
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_02")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(22.0f * SwingT)));
            const FVector TargetR = (SwingT < 0.0f)
                ? (ShR + FVector(-24.0f, 8.0f, 34.0f * (-SwingT)))
                : (ShR + FVector( 14.0f * SwingT, 44.0f, -14.0f));
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")), TargetR, ShR + FVector(-34.0f, -6.0f, 8.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, true,  EHydeHandGripStyle::PowerToolGrip, 1.0f);
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::RelaxedNatural, 1.0f);
        }
        else if (ActiveTakedownMethod == EHydeKillMethod::SuppressedPistol)
        {
            // CRISP TWO-HAND WEAVER PISTOL RECOIL!
            const float Recoil = FMath::Sin(FMath::Min(1.0f, A * 2.5f) * PI) * 5.0f;
            const FVector AimR = ShR + FVector(12.0f, 52.0f, -1.0f + Recoil);
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")), AimR, ShR + FVector(-26.0f, 12.0f, -24.0f));
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")), AimR + FVector(2.0f, -4.0f, -2.0f), ShL + FVector(28.0f, 12.0f, -24.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, true,  EHydeHandGripStyle::TriggerSprayGrip, 1.0f);
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::WideObjectCarry, 1.0f);
        }
        else
        {
            // REAR-NAKED CHOKEHOLD (Non-Lethal Subdue!)
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")), ShL + FVector(-18.0f, 40.0f, 10.0f), ShL + FVector(32.0f, 18.0f, -4.0f));
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")), ShR + FVector( 12.0f, 38.0f, 12.0f), ShR + FVector(-30.0f, 12.0f, -6.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, true,  EHydeHandGripStyle::PowerToolGrip, 1.0f);
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::PowerToolGrip, 1.0f);
        }
    }
    else if (WeaponHoldBlend > 0.01f && HostageNpc == nullptr && !bHasGrabReachTarget)
    {
        // Engage clavicle & subtle upper-spine counterbalance so heavy objects connect organically to the torso!
        const float ClavTilt = bTopHandleCarry ? -4.0f : -10.0f;
        RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_r")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(ClavTilt * WeaponHoldBlend)));
        if (bTopHandleCarry)
        {
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_02")), FQuat(FVector(0, 1, 0), FMath::DegreesToRadians(-3.5f * WeaponHoldBlend)));
        }
        else
        {
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_03")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(6.0f * WeaponHoldBlend)));
        }

        const FVector ShR = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("upperarm_r")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector HandRCur = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("hand_r")), EBoneSpaces::ComponentSpace).GetLocation();

        FVector ReadyTargetR = ShR + FVector(-10.0f, 36.0f, -24.0f);
        FVector ElbowPoleR   = ShR + FVector(-26.0f, -26.0f, -26.0f);
        if (bPistolAimNow)
        {
            // Authentic Hitman 47 / Agent 47 Two-Hand Weaver Suppressed Pistol Aim!
            ReadyTargetR = ShR + FVector(12.0f, 52.0f, -3.0f);
            ElbowPoleR   = ShR + FVector(-24.0f, 10.0f, -24.0f);
        }
        else if (bCameraAimNow)
        {
            // Authentic Detective Two-Hand Eye-Level 35mm SLR Camera Viewfinder Hold!
            ReadyTargetR = ShR + FVector(10.0f, 24.0f, 14.0f);
            ElbowPoleR   = ShR + FVector(-28.0f, 4.0f, -20.0f);
        }
        else if (bLoupeInspectNow)
        {
            // Detective Magnifying Loupe leaning forward examining forensic trace + Clipboard in left hand!
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_01")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(-10.0f * WeaponHoldBlend)));
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_02")), FQuat(FVector(1, 0, 0), FMath::DegreesToRadians( -8.0f * WeaponHoldBlend)));
            ReadyTargetR = ShR + FVector(2.0f, 40.0f, -24.0f);
            ElbowPoleR   = ShR + FVector(-28.0f, -10.0f, -20.0f);
        }
        else if (bTopHandleCarry)
        {
            ReadyTargetR = ShR + FVector(-14.0f, 11.0f, -50.0f);
            ElbowPoleR   = ShR + FVector(-26.0f, -14.0f, -24.0f);
        }
        else if (bTwoHandCarry)
        {
            ReadyTargetR = ShR + FVector(2.0f, 34.0f, -20.0f);
            ElbowPoleR   = ShR + FVector(-36.0f, -12.0f, -26.0f);
        }
        else if (ActiveRightGrip == EHydeHandGripStyle::CylinderBottleGrip || ActiveRightGrip == EHydeHandGripStyle::TriggerSprayGrip)
        {
            ReadyTargetR = ShR + FVector(-6.0f, 38.0f, -16.0f);
            ElbowPoleR   = ShR + FVector(-24.0f, -22.0f, -26.0f);
        }

        SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")),
                          FMath::Lerp(HandRCur, ReadyTargetR, WeaponHoldBlend), ElbowPoleR);

        // Forearm pronation/supination twist + firm wrist alignment!
        const FVector ForeAxisR = (PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("hand_r")), EBoneSpaces::ComponentSpace).GetLocation()
                                 - PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("lowerarm_r")), EBoneSpaces::ComponentSpace).GetLocation()).GetSafeNormal();
        if (!ForeAxisR.IsNearlyZero())
        {
            const float SupinationDeg = (bTopHandleCarry || bPistolAimNow) ? 4.0f : ((ActiveRightGrip == EHydeHandGripStyle::WideObjectCarry) ? -24.0f : 18.0f);
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("lowerarm_twist_01_r")), FQuat(ForeAxisR, FMath::DegreesToRadians(SupinationDeg * WeaponHoldBlend)));
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("hand_r")), FQuat(ForeAxisR, FMath::DegreesToRadians((SupinationDeg * 0.65f) * WeaponHoldBlend)));
        }
        PoseHeroHandAnatomical(PoseOverlayDriver, true, ActiveRightGrip, WeaponHoldBlend);

        const FVector ShL = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("upperarm_l")), EBoneSpaces::ComponentSpace).GetLocation();
        const FVector HandLCur = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("hand_l")), EBoneSpaces::ComponentSpace).GetLocation();
        if (bPistolAimNow)
        {
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_l")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(12.0f * WeaponHoldBlend)));
            const FVector SupportL = ReadyTargetR + FVector(3.0f, -4.0f, -2.0f);
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")),
                              FMath::Lerp(HandLCur, SupportL, WeaponHoldBlend), ShL + FVector(26.0f, 10.0f, -24.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::WideObjectCarry, WeaponHoldBlend);
        }
        else if (bCameraAimNow)
        {
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_l")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(10.0f * WeaponHoldBlend)));
            const FVector LensL = ReadyTargetR + FVector(12.0f, 4.0f, -2.0f);
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")),
                              FMath::Lerp(HandLCur, LensL, WeaponHoldBlend), ShL + FVector(28.0f, 6.0f, -20.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::WideObjectCarry, WeaponHoldBlend);
        }
        else if (bLoupeInspectNow)
        {
            const FVector ClipL = ShL + FVector(2.0f, 30.0f, -20.0f);
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")),
                              FMath::Lerp(HandLCur, ClipL, WeaponHoldBlend), ShL + FVector(24.0f, -14.0f, -26.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::WideObjectCarry, WeaponHoldBlend);
        }
        else if (bTwoHandCarry)
        {
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_l")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(10.0f * WeaponHoldBlend)));
            const FVector SupportL = ReadyTargetR + FVector(24.0f, 4.0f, -2.0f);
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")),
                              FMath::Lerp(HandLCur, SupportL, WeaponHoldBlend), ShL + FVector(36.0f, -12.0f, -26.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::WideObjectCarry, WeaponHoldBlend);
        }
        else
        {
            const FVector GuardL = bTopHandleCarry
                ? (ShL + FVector(14.0f, 10.0f, -46.0f))
                : (ShL + FVector(10.0f, 18.0f, -38.0f));
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")),
                              FMath::Lerp(HandLCur, GuardL, WeaponHoldBlend * 0.72f), ShL + FVector(22.0f, -28.0f, -30.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::RelaxedNatural, 1.0f);
        }
    }
    else if (HostageNpc == nullptr && GrabPoseBlend <= 0.05f)
    {
        // Even with empty hands, apply subtle organic resting finger curvature — never flat mannequin paddles!
        PoseHeroHandAnatomical(PoseOverlayDriver, true,  EHydeHandGripStyle::RelaxedNatural, 1.0f);
        PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::RelaxedNatural, 1.0f);
    }

    // 7. WORLD-SPACE REACH-TO-GRAB IK OR TWO-HAND HOSTAGE SHIELD LOCK!
    if (GrabPoseBlend > 0.01f)
    {
        if (HostageNpc != nullptr)
        {
            // CINEMATIC HUMAN-SHIELD GUN STANDOFF: Left forearm wraps tightly across hostage's collarbone, right hand aims Suppressed .380 past hostage's right shoulder!
            const FVector ShR = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("upperarm_r")), EBoneSpaces::ComponentSpace).GetLocation();
            const FVector ShL = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("upperarm_l")), EBoneSpaces::ComponentSpace).GetLocation();
            const FVector HandRCur = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("hand_r")), EBoneSpaces::ComponentSpace).GetLocation();
            const FVector HandLCur = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("hand_l")), EBoneSpaces::ComponentSpace).GetLocation();
            const FVector HostNeckCS = PoseOverlayDriver->GetComponentTransform().InverseTransformPosition(HostageNpc->GetWorldBoneLocation(FName(TEXT("neck_01"))));
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_l")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(16.0f * GrabPoseBlend)));
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_r")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(-12.0f * GrabPoseBlend)));
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_l")), FName(TEXT("lowerarm_l")), FName(TEXT("hand_l")),
                              FMath::Lerp(HandLCur, HostNeckCS + FVector(-4.0f, 6.0f, -10.0f), GrabPoseBlend), ShL + FVector(44.0f, -4.0f, -16.0f));
            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")),
                              FMath::Lerp(HandRCur, ShR + FVector(-16.0f, 48.0f, -2.0f), GrabPoseBlend), ShR + FVector(-36.0f, -4.0f, -22.0f));
            PoseHeroHandAnatomical(PoseOverlayDriver, true,  EHydeHandGripStyle::TriggerSprayGrip, GrabPoseBlend);
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::PowerToolGrip, GrabPoseBlend);
        }
        else if (bHasGrabReachTarget)
        {
            // True World-Space Reach-to-Grab IK: leans torso & protracting right clavicle smoothly toward object!
            const FVector TargetCS = PoseOverlayDriver->GetComponentTransform().InverseTransformPosition(GrabReachTargetWorld);
            const FVector ShR = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("upperarm_r")), EBoneSpaces::ComponentSpace).GetLocation();
            const FVector HandRCur = PoseOverlayDriver->GetBoneTransformByName(FName(TEXT("hand_r")), EBoneSpaces::ComponentSpace).GetLocation();

            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_01")),   FQuat(FVector(1, 0, 0), FMath::DegreesToRadians(-10.0f * GrabPoseBlend)));
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("spine_02")),   FQuat(FVector(1, 0, 0), FMath::DegreesToRadians( -8.0f * GrabPoseBlend)));
            RotateSingleBoneCS(PoseOverlayDriver, FName(TEXT("clavicle_r")), FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(-16.0f * GrabPoseBlend)));

            // Clamp reach target to natural anatomical arm length (<= 66 cm from shoulder)
            FVector Offset = TargetCS - ShR;
            const float Dist = Offset.Size();
            if (Dist > 64.0f) Offset = Offset.GetSafeNormal() * 64.0f;
            const FVector ClampedTargetCS = ShR + Offset;

            SolveTwoBoneIK_CS(PoseOverlayDriver, FName(TEXT("upperarm_r")), FName(TEXT("lowerarm_r")), FName(TEXT("hand_r")),
                              FMath::Lerp(HandRCur, ClampedTargetCS, GrabPoseBlend), ShR + FVector(-26.0f, -18.0f, -18.0f));

            // Anticipatory open-palm pre-shape as hand approaches, snapping to tight grip at peak!
            const EHydeHandGripStyle ReachStyle = (GrabAnimTimer > 0.25f) ? EHydeHandGripStyle::ReachOpenPalm : ActiveRightGrip;
            PoseHeroHandAnatomical(PoseOverlayDriver, true, ReachStyle, GrabPoseBlend);
            PoseHeroHandAnatomical(PoseOverlayDriver, false, EHydeHandGripStyle::RelaxedNatural, 1.0f);
            if (GrabAnimTimer <= 0.02f) bHasGrabReachTarget = false;
        }
    }

    // Momentum torso banking & lunge pitch
    const float CurYaw = GetActorRotation().Yaw;
    const float YawRate = FMath::FindDeltaAngleDegrees(PrevActorYaw, CurYaw) / SafeDt;
    const float SpeedAccel = (GroundSpeed - PrevSpeed) / SafeDt;
    PrevActorYaw = CurYaw;
    PrevSpeed = GroundSpeed;

    const float SpeedFactor = FMath::Clamp(GroundSpeed / 260.0f, 0.0f, 1.0f);
    const float StrikeLungePitch = (StrikeAnimTimer > 0.0f) ? (-15.0f * (StrikeAnimTimer / 0.42f)) : 0.0f;
    const float TargetRoll  = FMath::Clamp(YawRate * 0.022f * SpeedFactor, -5.0f, 5.0f);
    const float TargetPitch = FMath::Clamp(-SpeedAccel * 0.0045f, -3.0f, 2.2f) + StrikeLungePitch;
    SmoothedLeanRoll  = FMath::FInterpTo(SmoothedLeanRoll,  TargetRoll,  SafeDt, 8.5f);
    SmoothedLeanPitch = FMath::FInterpTo(SmoothedLeanPitch, TargetPitch, SafeDt, 10.5f);
    PoseOverlayDriver->SetRelativeRotation(FRotator(SmoothedLeanRoll, -90.0f, SmoothedLeanPitch));
}

// ---------------------------------------------------------------------------
// ADAPTIVE CINEMATIC SMART CAMERA (PANNING, ZOOMING, TWO-SHOT CHAT, WALL CLEARANCE!)
// ---------------------------------------------------------------------------
FString AHydeCharacter::CycleCameraZoomPreset()
{
    CameraZoomPreset = (CameraZoomPreset + 1) % 3;
    switch (CameraZoomPreset)
    {
        case 0: return TEXT("Camera Framing: Close Hitman Noir");
        case 1: return TEXT("Camera Framing: Standard Cinematic OTS");
        case 2: return TEXT("Camera Framing: Wide GTA Redhook Vista");
    }
    return TEXT("");
}

void AHydeCharacter::UpdateAdaptiveCinematicCamera(float SafeDt, float GroundSpeed)
{
    const float MoveFrac = FMath::Clamp(SmoothedGaitSpeed / SprintSpeed, 0.0f, 1.35f);
    const float BobZ = (GroundSpeed > 20.0f)
        ? (FMath::Sin(CameraBobPhase * 2.0f) * (1.25f + MoveFrac * 1.1f))
        : (FMath::Sin(BreathPhase) * (PersonaMode == EHydePersonaMode::Rage ? 0.95f : 0.40f));
    const float BobY = (GroundSpeed > 20.0f)
        ? (FMath::Cos(CameraBobPhase) * (0.65f + MoveFrac * 0.55f))
        : (FMath::Cos(BreathPhase * 0.5f) * 0.16f);

    if (DrivenVehicle)
    {
        const float SpeedStretch = FMath::Clamp(DrivenVehicle->GetSpeedMPH() * 2.8f, 0.0f, 115.0f);
        CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, 490.0f + SpeedStretch, SafeDt, 6.0f);
        CameraBoom->SocketOffset.Y  = FMath::FInterpTo(CameraBoom->SocketOffset.Y, 0.0f, SafeDt, 8.0f);
        CameraBoom->SocketOffset.Z  = FMath::FInterpTo(CameraBoom->SocketOffset.Z, 128.0f, SafeDt, 8.0f);
        FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, 58.0f + FMath::Clamp(DrivenVehicle->GetSpeedMPH() * 0.25f, 0.0f, 12.0f), SafeDt, 6.0f));
        return;
    }

    const float PresetArm = (CameraZoomPreset == 0) ? 206.0f : ((CameraZoomPreset == 2) ? 318.0f : DefaultArmLength);
    float TargetArm = PresetArm;
    float TargetY   = (bRightShoulder ? ShoulderOffsetY : -ShoulderOffsetY) + BobY;
    float TargetZ   = (bIsCrouched ? 20.0f : 48.0f) + BobZ;
    float TargetFOV = 54.0f;

    if (ActiveTakedownTarget != nullptr)
    {
        // Dramatic cinematic Hitman 47 takedown framing with full headroom for both heads & weapons!
        TargetArm = 238.0f;
        TargetY   = 18.0f;
        TargetZ   = 34.0f;
        TargetFOV = 50.0f;
    }
    else if (IsInConversation() && ActiveChatNpc)
    {
        // Cinematic OTS Two-Shot Framing: keeps BOTH Hero silhouette & NPC expressive face cleanly above dialogue box!
        TargetArm = 216.0f;
        TargetY   = (bRightShoulder ? 60.0f : -60.0f);
        TargetZ   = 44.0f;
        TargetFOV = 48.0f;
    }
    else if (HostageNpc)
    {
        TargetArm = 256.0f;
        TargetY   = 18.0f;
        TargetZ   = 30.0f;
        TargetFOV = 52.0f;
    }
    else if (bFocusActive)
    {
        TargetArm = FocusArmLength;
        TargetFOV = 41.0f;
    }
    else if (bListeningModeActive)
    {
        TargetArm = PresetArm - 26.0f;
        TargetFOV = 47.0f;
    }
    else
    {
        const float SprintArm = (bSprintActive && GroundSpeed > 220.0f) ? 32.0f : 0.0f;
        const float CrouchArm = bIsCrouched ? -42.0f : 0.0f;
        const float StrikeArm = (StrikeAnimTimer > 0.0f) ? -34.0f : 0.0f;
        TargetArm = PresetArm + SprintArm + CrouchArm + StrikeArm;
        TargetFOV = (PersonaMode == EHydePersonaMode::Rage) ? 60.0f
                  : ((bSprintActive && GroundSpeed > 220.0f) ? 58.5f : (bIsCrouched ? 50.0f : 54.0f));
    }

    // Automatic Wall-Clearance Shoulder Avoidance (prevents brick-wall/diner clipping!)
    if (UWorld* W = GetWorld())
    {
        FHitResult SideHit;
        FCollisionQueryParams QP;
        QP.AddIgnoredActor(this);
        const FVector EyeStart = GetActorLocation() + FVector(0.0, 0.0, TargetZ);
        const FVector SideDir = FollowCamera ? FollowCamera->GetRightVector() : GetActorRightVector();
        const float SideSign = (TargetY >= 0.0f) ? 1.0f : -1.0f;
        if (W->LineTraceSingleByChannel(SideHit, EyeStart, EyeStart + SideDir * SideSign * 92.0f, ECC_WorldStatic, QP))
        {
            TargetY *= FMath::Clamp(SideHit.Time, 0.25f, 1.0f);
        }
    }

    CameraBoom->TargetArmLength = FMath::FInterpTo(CameraBoom->TargetArmLength, TargetArm, SafeDt, 7.5f);
    CameraBoom->SocketOffset.Y  = FMath::FInterpTo(CameraBoom->SocketOffset.Y,  TargetY,   SafeDt, 8.5f);
    CameraBoom->SocketOffset.Z  = FMath::FInterpTo(CameraBoom->SocketOffset.Z,  TargetZ,   SafeDt, 8.5f);
    FollowCamera->SetFieldOfView(FMath::FInterpTo(FollowCamera->FieldOfView, TargetFOV, SafeDt, 7.5f));
}

void AHydeCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const float SafeDt = FMath::Clamp(DeltaSeconds, 0.001f, 0.1f);
    const float GroundSpeed = GetVelocity().Size2D();
    SmoothedGaitSpeed = FMath::FInterpTo(SmoothedGaitSpeed, GroundSpeed, SafeDt, 9.0f);

    if (StrikeAnimTimer > 0.0f) StrikeAnimTimer = FMath::Max(0.0f, StrikeAnimTimer - SafeDt);
    if (GrabAnimTimer > 0.0f)   GrabAnimTimer   = FMath::Max(0.0f, GrabAnimTimer - SafeDt);
    if (CameraFlashAlpha > 0.0f) CameraFlashAlpha = FMath::Max(0.0f, CameraFlashAlpha - SafeDt * 3.8f);

    // Advance live Synchronized Two-Actor Takedown Choreography & execute forensic consequences on completion!
    if (ActiveTakedownTarget)
    {
        const FVector Fwd = GetActorForwardVector();
        if (bTakedownPreviewFrozen)
        {
            ActiveTakedownTarget->UpdateSynchronizedTakedownPose(static_cast<int32>(ActiveTakedownMethod), TakedownPreviewAlpha, GetActorLocation(), Fwd);
        }
        else
        {
            TakedownElapsed += SafeDt;
            const float Alpha = FMath::Clamp(TakedownElapsed / FMath::Max(0.1f, TakedownDuration), 0.0f, 1.0f);
            ActiveTakedownTarget->UpdateSynchronizedTakedownPose(static_cast<int32>(ActiveTakedownMethod), Alpha, GetActorLocation(), Fwd);
            if (Alpha >= 1.0f)
            {
                const bool bIsRage = (PersonaMode == EHydePersonaMode::Rage);
                const float MassKg = bIsRage ? 118.0f : 72.0f;
                bool bLethal = true;
                float BloodScale = 1.0f;
                float AlertRadius = 1150.0f;
                FString CauseStr = TEXT("Arterial Laceration");
                FString WeaponSig = GetActiveKillMethodLabel();
                bool bBallistic = false;

                switch (ActiveTakedownMethod)
                {
                    case EHydeKillMethod::BareHandsSubdue:
                        bLethal = bIsRage; BloodScale = bIsRage ? 0.65f : 0.0f; AlertRadius = bIsRage ? 1200.0f : 480.0f;
                        CauseStr = bIsRage ? TEXT("Cervical Fracture (Apex Hyde)") : TEXT("Carotid Compression (Unconscious)");
                        break;
                    case EHydeKillMethod::GarroteWire:
                        bLethal = true; BloodScale = 0.14f; AlertRadius = 520.0f;
                        CauseStr = TEXT("Hyoid Ligature Asphyxiation"); WeaponSig = TEXT("0.8mm Piano-Wire Garrote");
                        break;
                    case EHydeKillMethod::HeavyBlunt:
                        bLethal = true; BloodScale = 0.95f; AlertRadius = 1350.0f;
                        CauseStr = TEXT("Depressed Cranial Blunt Trauma"); WeaponSig = TEXT("Weathered Steel Crowbar");
                        break;
                    case EHydeKillMethod::SuppressedPistol:
                        bLethal = true; BloodScale = 0.85f; AlertRadius = 720.0f; bBallistic = true;
                        CauseStr = TEXT("Subsonic .380 Thoracic Entry Wound"); WeaponSig = TEXT("Suppressed .380 ACP · Spent Brass");
                        break;
                    case EHydeKillMethod::CombatBlade:
                    default:
                        bLethal = true; BloodScale = bIsRage ? 1.55f : 1.18f; AlertRadius = bIsRage ? 1650.0f : 1200.0f;
                        CauseStr = TEXT("Deep Carotid Arterial Laceration"); WeaponSig = TEXT("18cm Forged Steel Blade");
                        break;
                }

                AHydeMetaHumanActor* CompletedTarget = ActiveTakedownTarget;
                ActiveTakedownTarget = nullptr;
                CompletedTarget->FinishSynchronizedTakedown(Fwd, bLethal, BloodScale, CauseStr, WeaponSig, MassKg,
                                                            bBallistic, GetActorLocation() + FVector(0.0, 0.0, 48.0));
                if (bLethal && BloodScale > 0.45f) bLocalBloody = true;
                HydeRageMeter = FMath::Clamp(HydeRageMeter + (bLethal ? 24.0f : 10.0f), 0.0f, 100.0f);
                RefreshRightHandWeaponVisual();

                if (UWorld* W = GetWorld())
                {
                    int32 WitnessCount = 0;
                    for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                    {
                        AHydeMetaHumanActor* Other = *It;
                        if (!Other || Other == CompletedTarget || Other->IsDowned() || Other->bEnableForensicCrouchPose || Other->IsHidden()) continue;
                        if (FVector::Dist2D(CompletedTarget->GetActorLocation(), Other->GetActorLocation()) <= AlertRadius)
                        {
                            Other->TriggerWitnessAlarm(CompletedTarget->GetActorLocation(), (WitnessCount % 2 == 0));
                            ++WitnessCount;
                        }
                    }
                }
            }
        }
    }

    // Health & Stamina Economy!
    const bool bExerting = (!DrivenVehicle && ((bSprintActive && GroundSpeed > 220.0f) || DraggedBody != nullptr || HostageNpc != nullptr));
    if (bExerting)
    {
        const float DrainMul = (PersonaMode == EHydePersonaMode::Power) ? 0.55f : ((PersonaMode == EHydePersonaMode::Rage) ? 0.35f : 1.0f);
        Stamina = FMath::Max(0.0f, Stamina - SafeDt * 13.5f * DrainMul);
        if (Stamina <= 1.0f && bSprintActive) { bSprintActive = false; RefreshMovementSpeed(); }
    }
    else
    {
        Stamina = FMath::Min(100.0f, Stamina + SafeDt * 18.0f);
    }
    if (Health < 100.0f && PersonaMode != EHydePersonaMode::Rage)
    {
        Health = FMath::Min(100.0f, Health + SafeDt * 1.4f);
    }

    // Hyde Surge meter & distant coastal thunderclap ambience
    if (PersonaMode == EHydePersonaMode::Rage)
    {
        HydeRageMeter = FMath::Clamp(HydeRageMeter - SafeDt * 1.1f, 22.0f, 100.0f);
        if (HeartbeatAudioComp) HeartbeatAudioComp->SetVolumeMultiplier(0.35f + (HydeRageMeter / 100.0f) * 0.25f);
    }
    else
    {
        HydeRageMeter = FMath::Clamp(HydeRageMeter - SafeDt * 2.2f, 0.0f, 100.0f);
    }

    ThunderTimer -= SafeDt;
    if (ThunderTimer <= 0.0f)
    {
        ThunderTimer = 28.0f + FMath::FRandRange(0.0f, 22.0f);
        if (ThunderSfx && !CurrentLocationLabel.Contains(TEXT("Subway")))
            UGameplayStatics::PlaySound2D(this, ThunderSfx, CurrentLocationLabel.Contains(TEXT("Interior")) ? 0.12f : 0.34f);
    }

    if (ActiveChatNpc && FVector::Dist2D(GetActorLocation(), ActiveChatNpc->GetActorLocation()) > 440.0f)
    {
        EndConversation();
    }

    if (HostageNpc)
    {
        HostageNpc->UpdateHostageShieldTransform(GetActorLocation(), GetActorForwardVector(), SafeDt);
    }
    if (DraggedBody)
    {
        const bool bShoulder = (PersonaMode == EHydePersonaMode::Power || PersonaMode == EHydePersonaMode::Rage);
        DraggedBody->UpdateDraggedPosition(GetActorLocation(), GetActorForwardVector(), SafeDt, bShoulder);
    }

    // Stride-synced wet asphalt footsteps
    BreathPhase += SafeDt * (PersonaMode == EHydePersonaMode::Rage ? 4.2f : 2.1f);
    const float MoveFrac = FMath::Clamp(SmoothedGaitSpeed / SprintSpeed, 0.0f, 1.35f);
    CameraBobPhase += SafeDt * (4.6f + MoveFrac * 5.4f);
    const bool bCurFootSign = (FMath::Sin(CameraBobPhase) >= 0.0f);
    if (!DrivenVehicle && GroundSpeed > 45.0f && bCurFootSign != bPrevFootstepSign && FootstepWetSfx)
    {
        const float StepVol = bIsCrouched ? 0.14f : (bSprintActive ? 0.54f : 0.30f);
        UGameplayStatics::PlaySound2D(this, FootstepWetSfx, StepVol, FMath::FRandRange(0.90f, 1.12f));
    }
    bPrevFootstepSign = bCurFootSign;

    // Update Real-Time Rain Exposure Shelter Raycast & Jekyll <-> Hyde Skeletal Mass Shift!
    UpdateRainWetnessPhysics(SafeDt);
    if (PoseOverlayDriver)
    {
        const float TargetScale = (PersonaMode == EHydePersonaMode::Rage) ? 1.075f
                                : ((PersonaMode == EHydePersonaMode::Power) ? 1.035f : 1.0f);
        CurrentSkeletalScale = FMath::FInterpTo(CurrentSkeletalScale, TargetScale, SafeDt, 4.5f);
        PoseOverlayDriver->SetRelativeScale3D(FVector(CurrentSkeletalScale, CurrentSkeletalScale, FMath::Lerp(1.0f, CurrentSkeletalScale, 0.72f)));
    }

    // Update Real-Time Skeletal Squat / Sprint / Weapon-Grip / Grab Overlay!
    UpdateRealTimeSkeletalPoseOverlay(SafeDt, GroundSpeed);

    // Sync world-space top-handle carry (Jerrycan / Forensic Toolbox) & two-hand cradle carry (Crate / Propane Tank) to exact finger palm bones!
    if (HeldPhysicsProp && PoseOverlayDriver)
    {
        const FVector HandRW = PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("hand_r")), EBoneSpaces::WorldSpace);
        const FVector MidRW  = (PoseOverlayDriver->GetBoneIndex(FName(TEXT("middle_01_r"))) != INDEX_NONE)
            ? PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("middle_01_r")), EBoneSpaces::WorldSpace)
            : HandRW;
        const FVector PalmRWorld = (HandRW + MidRW) * 0.5f;
        const FVector HandLW = PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("hand_l")), EBoneSpaces::WorldSpace);
        HeldPhysicsProp->UpdateHeldWorldTransform(PalmRWorld, HandLW, GetActorRotation(), CameraBobPhase, FMath::Clamp(GroundSpeed / WalkSpeed, 0.0f, 1.0f));
    }
    // Exact palm-to-palm alignment for Garrote Wire (spools locked in hand_l & hand_r!) and World-Aimed Suppressed .380 Sidearm!
    else if (RightHandItemMesh && RightHandItemMesh->IsVisible() && PoseOverlayDriver && !DrivenVehicle)
    {
        if (!bDetectiveRoleActive && ActiveKillMethod == EHydeKillMethod::GarroteWire && ActiveTakedownTarget != nullptr)
        {
            const FVector HandRW = PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("hand_r")), EBoneSpaces::WorldSpace);
            const FVector HandLW = PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("hand_l")), EBoneSpaces::WorldSpace);
            const FVector MidW = (HandRW + HandLW) * 0.5f + GetActorForwardVector() * 2.2f;
            const FVector Span = (HandRW - HandLW);
            const float SpanLen = FMath::Clamp(Span.Size(), 20.0f, 44.0f);
            const FVector AxisY = Span.GetSafeNormal();
            const FVector AxisZ = FVector::UpVector;
            const FVector AxisX = FVector::CrossProduct(AxisY, AxisZ).GetSafeNormal();
            const FMatrix Mat(AxisX, AxisY, FVector::CrossProduct(AxisX, AxisY).GetSafeNormal(), MidW);
            RightHandItemMesh->SetWorldLocationAndRotation(MidW, Mat.Rotator());
            RightHandItemMesh->SetWorldScale3D(FVector(1.38f, SpanLen / 30.0f, 1.38f));
        }
        else if (!bDetectiveRoleActive && ActiveKillMethod == EHydeKillMethod::CombatBlade && ActiveTakedownTarget != nullptr)
        {
            const FVector HandRW = PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("hand_r")), EBoneSpaces::WorldSpace);
            const FVector MidRW  = (PoseOverlayDriver->GetBoneIndex(FName(TEXT("middle_01_r"))) != INDEX_NONE)
                ? PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("middle_01_r")), EBoneSpaces::WorldSpace)
                : HandRW;
            const FVector KnifeLoc = (HandRW + MidRW) * 0.5f + GetActorForwardVector() * 2.0f;
            RightHandItemMesh->SetWorldLocationAndRotation(KnifeLoc, FRotator(8.0f, GetActorRotation().Yaw - 76.0f, 0.0f));
            RightHandItemMesh->SetWorldScale3D(FVector(1.22f));
        }
        else if (!bDetectiveRoleActive && ActiveKillMethod == EHydeKillMethod::SuppressedPistol)
        {
            const FVector HandRW = PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("hand_r")), EBoneSpaces::WorldSpace);
            const FVector MidRW  = (PoseOverlayDriver->GetBoneIndex(FName(TEXT("middle_01_r"))) != INDEX_NONE)
                ? PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("middle_01_r")), EBoneSpaces::WorldSpace)
                : HandRW;
            const FVector AimLoc = (HandRW + MidRW) * 0.5f + GetActorForwardVector() * 3.0f;
            RightHandItemMesh->SetWorldLocationAndRotation(AimLoc, FRotator(0.0f, GetActorRotation().Yaw, 0.0f));
            RightHandItemMesh->SetWorldScale3D(FVector(1.12f));
        }
        else if (bDetectiveRoleActive && ActiveDetectiveTool == EHydeDetectiveTool::ForensicCamera35mm)
        {
            const FVector HandRW = PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("hand_r")), EBoneSpaces::WorldSpace);
            const FVector HandLW = PoseOverlayDriver->GetBoneLocationByName(FName(TEXT("hand_l")), EBoneSpaces::WorldSpace);
            const FVector CamLoc = (HandRW + HandLW) * 0.5f + GetActorForwardVector() * 4.5f;
            RightHandItemMesh->SetWorldLocationAndRotation(CamLoc, FRotator(0.0f, GetActorRotation().Yaw + 90.0f, 0.0f));
            RightHandItemMesh->SetWorldScale3D(FVector(1.02f));
        }
    }

    // Update Torch / UV 395nm / Luminol SpotLight
    if (LuminolRemainingSeconds > 0.0f)
    {
        LuminolRemainingSeconds = FMath::Max(0.0f, LuminolRemainingSeconds - SafeDt);
        TorchSpotLight->SetLightColor(FLinearColor(0.28f, 0.56f, 1.0f));
        TorchSpotLight->SetIntensity(1250.0f);
    }
    else if (bDetectiveRoleActive && ActiveDetectiveTool == EHydeDetectiveTool::UVTorch395nm && !DrivenVehicle)
    {
        TorchSpotLight->SetLightColor(FLinearColor(0.38f, 0.22f, 1.0f));
        TorchSpotLight->SetIntensity(920.0f);
    }
    else if (bFlashlightOn && !DrivenVehicle)
    {
        TorchSpotLight->SetLightColor(FLinearColor(0.96f, 0.90f, 0.76f));
        TorchSpotLight->SetIntensity(900.0f);
    }
    else
    {
        TorchSpotLight->SetIntensity(0.0f);
    }

    // Update Adaptive Smart Camera Rig!
    UpdateAdaptiveCinematicCamera(SafeDt, GroundSpeed);

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            const FVector FeetLoc = GetActorLocation() - FVector(0.0, 0.0, 88.0);
            Sim->SetPlayerPoseUE(FeetLoc, GetActorRotation().Yaw);

            const hyde::PlayerState& P = Sim->GetRawWorld().Player();
            const int32 DisguiseNow = static_cast<int32>(P.disguise);
            const bool bBloodNow = P.bloodyClothing || bLocalBloody;
            if (DisguiseNow != LastDisguiseRaw || bBloodNow != bLastBloody)
            {
                LastDisguiseRaw = DisguiseNow;
                bLastBloody = bBloodNow;
                OnDisguiseOrBloodStateChanged(DisguiseNow, bBloodNow);
            }
        }
    }
}

void AHydeCharacter::SwapCameraShoulder() { bRightShoulder = !bRightShoulder; }

void AHydeCharacter::ToggleSneakState()
{
    if (DrivenVehicle) return;
    if (IsInConversation()) { EndConversation(); return; }
    if (bIsCrouched) UnCrouch();
    else { bSprintActive = false; Crouch(); }
    RefreshMovementSpeed();
    if (UGameInstance* GI = GetGameInstance())
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
            Sim->GetRawWorld().SetPlayerSneaking(bIsCrouched);
}

void AHydeCharacter::ToggleFlashlight()
{
    if (DrivenVehicle) { DrivenVehicle->ToggleHeadlights(); return; }
    bFlashlightOn = !bFlashlightOn;
    if (UGameInstance* GI = GetGameInstance())
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
            Sim->GetRawWorld().SetPlayerFlashlight(bFlashlightOn);
}

void AHydeCharacter::SetFocusModeActive(bool bActive)
{
    bFocusActive = bActive;
    UGameplayStatics::SetGlobalTimeDilation(this, bActive ? 0.38f : 1.0f);
    if (UGameInstance* GI = GetGameInstance())
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
            Sim->GetRawWorld().SetPlayerFocusMode(bActive);
}

void AHydeCharacter::TriggerLuminolSpray()
{
    LuminolRemainingSeconds = 6.0f;
    if (UGameInstance* GI = GetGameInstance())
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
            Sim->SprayLuminolNearPlayer();
}

void AHydeCharacter::UpdateRainWetnessPhysics(float SafeDt)
{
    UWorld* W = GetWorld();
    if (!W) return;

    // Skyward Raycast (3.6m overhang/portico check — ONLY real architectural ceilings, ignoring rain planes/trees/props!)
    TArray<FHitResult> SkyHits;
    FCollisionQueryParams QP;
    QP.AddIgnoredActor(this);
    const FVector HeadStart = GetActorLocation() + FVector(0.0, 0.0, 96.0);
    W->LineTraceMultiByChannel(SkyHits, HeadStart, HeadStart + FVector(0.0, 0.0, 360.0), ECC_WorldStatic, QP);
    bool bHitSolidRoof = false;
    for (const FHitResult& Hit : SkyHits)
    {
        if (AActor* HitAct = Hit.GetActor())
        {
            const FString N = HitAct->GetName();
            if (N.Contains(TEXT("Roof")) || N.Contains(TEXT("Ceiling")) || N.Contains(TEXT("Portico")) || N.Contains(TEXT("Canopy")))
            {
                bHitSolidRoof = true;
                break;
            }
        }
    }
    bUnderRainShelter = bHitSolidRoof
                     || CurrentLocationLabel.Contains(TEXT("Interior"))
                     || CurrentLocationLabel.Contains(TEXT("Subway"))
                     || CurrentLocationLabel.Contains(TEXT("Foyer"))
                     || CurrentLocationLabel.Contains(TEXT("Lab"))
                     || CurrentLocationLabel.Contains(TEXT("Lobby"));

    const float TargetWet = bUnderRainShelter ? 0.14f : 0.98f;
    RainWetness = FMath::FInterpTo(RainWetness, TargetWet, SafeDt, bUnderRainShelter ? 0.45f : 1.80f);

    if (RainAudioComp && RainAudioComp->IsPlaying())
    {
        const float ShelterVol = bUnderRainShelter ? 0.16f : (bListeningModeActive ? 0.24f : 0.44f);
        RainAudioComp->SetVolumeMultiplier(ShelterVol);
    }
}

FString AHydeCharacter::ToggleMindsEyeReplay()
{
    bMindsEyeReplayActive = !bMindsEyeReplayActive;
    if (bMindsEyeReplayActive)
    {
        LuminolRemainingSeconds = FMath::Max(LuminolRemainingSeconds, 12.0f);
        return TEXT("MIND'S EYE SPATIAL REPLAY LOCKED — Projecting 3D forensic trajectory splines & blood oxidation timeline");
    }
    return TEXT("Mind's Eye spatial projection disengaged");
}

FString AHydeCharacter::CycleAlchemyCompound()
{
    ActiveAlchemyIndex = (ActiveAlchemyIndex + 1) % 6;
    return FString::Printf(TEXT("Alchemy Kit Selected: %s"), *GetActiveAlchemyLabel());
}

FString AHydeCharacter::GetActiveAlchemyLabel() const
{
    static const TCHAR* Names[6] = {
        TEXT("CHEM-01 Babel Compound (Neuro-Laudanum)"),
        TEXT("CHEM-02 Slag-Wash (Fluorosulfuric Acid)"),
        TEXT("CHEM-03 Neon Foxfire (White Phosphorus)"),
        TEXT("CHEM-04 Styptic Paralytic (Curare Paste)"),
        TEXT("CHEM-05 Cold-Ghost (Carbon-Ammonia Mask)"),
        TEXT("CHEM-06 Crimson Surge (Apex Hyde Serum)")
    };
    return Names[FMath::Clamp(ActiveAlchemyIndex, 0, 5)];
}

FString AHydeCharacter::UseActiveAlchemyCompound()
{
    GrabAnimTimer = 0.55f;
    if (ActiveAlchemyIndex == 4)
    {
        bLocalBloody = false;
    }
    else if (ActiveAlchemyIndex == 5)
    {
        HydeRageMeter = 100.0f;
        SetHydePersonaMode(EHydePersonaMode::Rage);
    }
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            return Sim->CraftAndDeployAlchemy(ActiveAlchemyIndex, 2);
        }
    }
    return FString::Printf(TEXT("Deployed %s"), *GetActiveAlchemyLabel());
}

// ---------------------------------------------------------------------------
// PASS V41: PIER 14 HARBOR BODY DISPOSAL, DETECTIVE TIDAL SONAR & GOSSIP CHAIN
// ---------------------------------------------------------------------------
FString AHydeCharacter::TriggerHarborBodyDisposal(const FString& VictimName)
{
    bHarborBodyDumped = true;
    HarborDumpedVictimName = VictimName.IsEmpty() ? TEXT("Marcus Vance") : VictimName;
    HarborDumpOriginWorld  = FVector(11885.0, 55.0, -56.0);
    HarborDriftBundleWorld = FVector(12295.0, 145.0, -58.0);
    bLocalBloody = false;
    HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 24.0f, 0.0f, 100.0f);
    DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty - 18.0f, 0.0f, 100.0f);

    if (UWorld* W = GetWorld())
    {
        if (UStaticMesh* BundleSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroV41/SM_Harbor_WeightedBundle_V41.SM_Harbor_WeightedBundle_V41")))
        {
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            if (AStaticMeshActor* BundleActor = W->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), HarborDriftBundleWorld, FRotator(0.0f, 34.0f, 0.0f), Params))
            {
                BundleActor->SetMobility(EComponentMobility::Movable);
                if (UStaticMeshComponent* SMC = BundleActor->GetStaticMeshComponent())
                {
                    SMC->SetStaticMesh(BundleSM);
                    SMC->SetWorldScale3D(FVector(1.22f, 1.22f, 1.22f));
                    SMC->SetCastShadow(true);
                }
            }
        }
    }

    BroadcastWorldConsequenceRumor(
        FString::Printf(TEXT("A dockhand spotted a charcoal coupe reversing down Pier 14 — heard an iron ballast splash off the seawall!")),
        TEXT("Pier 14 wet tire tread & iron ballast drag mark contradict 21:40 Corliss alibi"));

    return FString::Printf(TEXT("PIER 14 HARBOR DISPOSAL — Weighted %s sunk in East River ebb tide! Trunk wiped clean (Deception %.0f%%)"),
                           *HarborDumpedVictimName, HydeDeceptionScore);
}

FString AHydeCharacter::TriggerHarborSonarScan()
{
    bHarborSonarScanActive = true;
    bAlibiContradictionExposed = true;
    HarborDumpOriginWorld  = FVector(11885.0, 55.0, -56.0);
    HarborDriftBundleWorld = FVector(12295.0, 145.0, -58.0);
    DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 26.0f, 0.0f, 100.0f);

    // Ensure the drifting weighted canvas bundle is physically visible on the East River for forensic inspection!
    if (!bHarborBodyDumped)
    {
        bHarborBodyDumped = true;
        if (UWorld* W = GetWorld())
        {
            if (UStaticMesh* BundleSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/ArtKit/HeroV41/SM_Harbor_WeightedBundle_V41.SM_Harbor_WeightedBundle_V41")))
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                if (AStaticMeshActor* BundleActor = W->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), HarborDriftBundleWorld, FRotator(0.0f, 34.0f, 0.0f), Params))
                {
                    BundleActor->SetMobility(EComponentMobility::Movable);
                    if (UStaticMeshComponent* SMC = BundleActor->GetStaticMeshComponent())
                    {
                        SMC->SetStaticMesh(BundleSM);
                        SMC->SetWorldScale3D(FVector(1.22f, 1.22f, 1.22f));
                    }
                }
            }
        }
    }

    ActiveInspectionCard.bVisible = true;
    ActiveInspectionCard.bAnomalyDetected = true;
    ActiveInspectionCard.HeaderTitle = TEXT("EAST RIVER TIDAL SONAR · PIER 14 RECONSTRUCTION");
    ActiveInspectionCard.SubjectName = FString::Printf(TEXT("WEIGHTED BUNDLE: %s"), *HarborDumpedVictimName.ToUpper());
    ActiveInspectionCard.TraumaSummary = TEXT("Ebb Current 1.4 kts SE · Iron Ballast + Hemp Lashings · Depth 4.8m");
    ActiveInspectionCard.TraceChemistry = TEXT("Trunk-Rubber Tire Tread Match on Pier 14 Apron · Saltwater Hemolysis < 14m");
    ActiveInspectionCard.SuspectBiomechanics = TEXT("118 KG APEX HYDE LIFT · Single-Person Seawall Drop Vector");
    ActiveInspectionCard.LogicAnomalyNote = TEXT("ALIBI CONTRADICTION EXPOSED — Coupe Seen at Pier 14 Breaks Corliss 21:40 Alibi!");
    ActiveInspectionCard.AnchorWorldPos = HarborDriftBundleWorld + FVector(0.0, 0.0, 32.0);

    BroadcastWorldConsequenceRumor(
        TEXT("Ashgrove Harbor Unit locked onto a weighted canvas bundle drifting off Pier 14 — Detective L is pulling sonar telemetry!"),
        TEXT("Pier 14 tire tread & 1.4kt ebb drift vector"));

    return FString::Printf(TEXT("HARBOR SONAR LOCK — Located weighted %s drifting off Pier 14 · Alibi Contradiction Exposed (Certainty %.0f%%)"),
                           *HarborDumpedVictimName, DetectiveCaseCertainty);
}

FString AHydeCharacter::TriggerMercerGridBreaker2()
{
    UWorld* W = GetWorld();
    const FVector BreakerPos(2950.0, -4625.0, 95.0);
    if (bDetectiveRoleActive)
    {
        bMercerSabotageInvestigated = true;
        DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 14.0f, 0.0f, 100.0f);
        BroadcastWorldConsequenceRumor(
            TEXT("Detective L just pulled silver fibers and wire-cutter marks off the Mercer Street grid panel!"),
            TEXT("Mercer Grid #2 severed with 12-gauge cutters -> matches Corliss Chemistry Annex toolkit"));
        return FString::Printf(TEXT("MERCER GRID #2 FORENSICS — Insulated Wire-Cutter Striations & Silver Hair Recovered (Case Certainty %.0f%%)"), DetectiveCaseCertainty);
    }

    bMercerBlackoutTriggered = true;
    HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 16.0f, 0.0f, 100.0f);
    FString BlackoutMsg = TEXT("MERCER GRID #2 BLACKOUT — West Borough Lamps & CCTV Offline");
    if (W)
    {
        if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
        {
            BlackoutMsg = DIt->TriggerMercerWestBlackout(BreakerPos);
        }
        if (USoundWave* ArcSfx = LoadObject<USoundWave>(nullptr, TEXT("/Game/ArtKit/Audio/SFX_Takedown_Impact.SFX_Takedown_Impact")))
        {
            UGameplayStatics::PlaySoundAtLocation(this, ArcSfx, BreakerPos, 0.72f, 1.45f);
        }
    }
    BroadcastWorldConsequenceRumor(
        TEXT("The whole west block past Ravenhill Park just went pitch dark — Mercer Street breaker blew sky-high!"),
        TEXT("Mercer Grid #2 sabotaged to shroud Corliss Annex escape corridor"));
    return FString::Printf(TEXT("%s (Deception %.0f%%)"), *BlackoutMsg, HydeDeceptionScore);
}

FString AHydeCharacter::TriggerVanguardCustodyDrop()
{
    if (bDetectiveRoleActive)
    {
        bVanguardForgeryExposed = true;
        bAlibiContradictionExposed = true;
        DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 16.0f, 0.0f, 100.0f);
        ActiveAlibiContradiction = TEXT("Vanguard Annex Drop Manifest Forged @ 22:08 — Ink Matches Corliss Lab Pen");
        BroadcastWorldConsequenceRumor(
            TEXT("Precinct 76th just flagged a forged chain-of-custody transfer hidden in the Vanguard rear drop box!"),
            ActiveAlibiContradiction);
        return FString::Printf(TEXT("VANGUARD ANNEX AUDIT — Forged Chain-of-Custody Transfer Caught! (Case Certainty %.0f%%)"), DetectiveCaseCertainty);
    }

    bVanguardCustodyForged = true;
    HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 18.0f, 0.0f, 100.0f);
    DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty - 12.0f, 0.0f, 100.0f);
    BroadcastWorldConsequenceRumor(
        TEXT("Word behind 76th Precinct is the Sal's Diner evidence box got misrouted at the Vanguard rear annex."),
        TEXT("Forged transfer order diverts Sal's Diner forensic bag off-site"));
    return FString::Printf(TEXT("VANGUARD REAR ANNEX — Planted Forged Precinct Chain-of-Custody Manifest! (Deception %.0f%%)"), HydeDeceptionScore);
}

FString AHydeCharacter::TriggerBodegaVHSTape()
{
    if (UWorld* W = GetWorld())
    {
        if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
        {
            DIt->TriggerProceduralFoleyCue(EHydeFoleyCue::VHSDeckClunk);
        }
    }
    if (bDetectiveRoleActive)
    {
        bBodegaVHSSeized = true;
        DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty + 15.0f, 0.0f, 100.0f);
        BroadcastWorldConsequenceRumor(
            TEXT("Detective L just seized the 24HR Hicks Street bodega VHS reel showing a dark coupe fleeing at 21:44!"),
            TEXT("Hicks St Bodega VHS @ 21:44 captures Charcoal Coupe plate leaving Corliss blackout zone"));
        return FString::Printf(TEXT("HICKS BODEGA VHS SEIZED — 21:44 Getaway Coupe Plate Logged! (Case Certainty %.0f%%)"), DetectiveCaseCertainty);
    }

    bBodegaVHSWiped = true;
    HydeDeceptionScore = FMath::Clamp(HydeDeceptionScore + 15.0f, 0.0f, 100.0f);
    DetectiveCaseCertainty = FMath::Clamp(DetectiveCaseCertainty - 14.0f, 0.0f, 100.0f);
    BroadcastWorldConsequenceRumor(
        TEXT("Tomasz says his Hicks Street bodega VCR suddenly erased last night's whole corner tape to static."),
        TEXT("Hicks St 24HR Bodega surveillance tape magnetically wiped"));
    return FString::Printf(TEXT("HICKS BODEGA VHS WIPED — 21:44 Corner Surveillance Footage Erased! (Deception %.0f%%)"), HydeDeceptionScore);
}

void AHydeCharacter::BroadcastWorldConsequenceRumor(const FString& RumorHeadline, const FString& AlibiContradiction)
{
    ActiveCityRumorHeadline = RumorHeadline;
    if (!AlibiContradiction.IsEmpty())
    {
        ActiveAlibiContradiction = AlibiContradiction;
    }

    if (UWorld* W = GetWorld())
    {
        int32 WitnessIdx = 0;
        for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
        {
            if (It->IsDowned() || It->IsHiddenInContainer()) continue;
            FString Personalized = RumorHeadline;
            const int32 Variant = (WitnessIdx++) % 3;
            if (RumorHeadline.Contains(TEXT("Pier 14")))
            {
                if (Variant == 0)
                    Personalized = TEXT("Heard a heavy iron splash off Pier 14 right after Circuit 1 blew.");
                else if (Variant == 1)
                    Personalized = TEXT("Charcoal coupe peeled north past Corliss with its trunk cracked!");
                else
                    Personalized = TEXT("Harbor Patrol just swept Pier 14 — someone's alibi doesn't hold.");
            }
            It->SetDynamicGossipLine(Personalized, AlibiContradiction);
        }
    }
}
