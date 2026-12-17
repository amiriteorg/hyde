#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HydeMetaHumanActor.generated.h"

class USkeletalMeshComponent;
class UPoseableMeshComponent;
class UStaticMeshComponent;
class USpotLightComponent;
class UGroomComponent;
class UAnimSequence;
class AHydeSmartJobSlotActor;

UENUM(BlueprintType)
enum class EHydeWardrobePreset : uint8
{
    KillerObsidian     UMETA(DisplayName = "Killer Obsidian Coat"),
    DetectiveTrench    UMETA(DisplayName = "Detective Raincoat"),
    AshgrovePD         UMETA(DisplayName = "Ashgrove PD Uniform"),
    CivilianOlive      UMETA(DisplayName = "Civilian Olive Coat"),
    CivilianSlate      UMETA(DisplayName = "Civilian Charcoal Coat"),
    CivilianChestnut   UMETA(DisplayName = "Civilian Taupe Coat")
};

UENUM(BlueprintType)
enum class EHydeCharacterStance : uint8
{
    RelaxedIdle        UMETA(DisplayName = "Relaxed Rain Idle"),
    StrollWalk         UMETA(DisplayName = "Natural Sidewalk Walk"),
    BriskHurry         UMETA(DisplayName = "Brisk Rain Hurry"),
    UmbrellaStroll     UMETA(DisplayName = "Umbrella Stroll"),
    PhoneTalk          UMETA(DisplayName = "Talking On Phone"),
    PhoneLook          UMETA(DisplayName = "Checking Phone"),
    OfficerInterview   UMETA(DisplayName = "Officer Witness Interview"),
    WitnessAnxious     UMETA(DisplayName = "Anxious Crime Witness"),
    ForensicKneel      UMETA(DisplayName = "Forensic One-Knee Kneel"),
    ClipboardInspect   UMETA(DisplayName = "Inspecting Clipboard"),
    SocialChat         UMETA(DisplayName = "Conversing Sidewalk Pair"),
    GuardRadioWatch    UMETA(DisplayName = "Security Radio Watch"),
    CowerFear          UMETA(DisplayName = "Defensive Cower")
};

USTRUCT(BlueprintType)
struct FHydeForensicAutopsyRecord
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    bool bValid = false;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FString CauseOfDeath = TEXT("Undetermined");

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FString WeaponSignature = TEXT("Unknown");

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FString TraceDnaMatch = TEXT("Steel-Silver Hair Fiber · Rain Diluted");

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    float CulpritMassKg = 72.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FVector BallisticOriginWorld = FVector::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FVector ImpactPointWorld = FVector::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    bool bHasBallisticTrajectory = false;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    bool bHasLatentUVSweat = false;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    bool bEvidenceTagged = false;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    int32 EvidenceTagNumber = 0;
};

UENUM(BlueprintType)
enum class EHydeNpcAiState : uint8
{
    Routine            UMETA(DisplayName = "Routine"),
    Curious            UMETA(DisplayName = "Curious"),
    Talking            UMETA(DisplayName = "Talking"),
    CallingPolice      UMETA(DisplayName = "Calling 911"),
    Fleeing            UMETA(DisplayName = "Fleeing"),
    Investigating      UMETA(DisplayName = "Investigating"),
    Downed             UMETA(DisplayName = "Downed")
};

/**
 * Photorealistic Epic Games CitySampleCrowd MetaHuman adult character actor (Male 0..4 & Female 5..7):
 * - Reactive crowd AI state machine (Routine, Curious, Talking, CallingPolice 911, Fleeing, Investigating, Downed)
 * - Contextual Redhook noir dialogue & floating world-space callouts
 * - Hitman-style grounded downed-body pose + instant wet crimson blood/Luminol pool + body dragging support!
 */
UCLASS()
class HYDE_API AHydeMetaHumanActor : public AActor
{
    GENERATED_BODY()

public:
    AHydeMetaHumanActor();

    virtual void BeginPlay() override;
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Character")
    void ConfigureWardrobe(EHydeWardrobePreset Preset, int32 HairStyleIndex = 0);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Character")
    void SetStance(EHydeCharacterStance NewStance);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Character")
    void SetWalkingState(bool bInWalking);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Character")
    void SetWalkSpeedRatio(float SpeedCmPerSec);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Character")
    void SetAnimationOffset(float NormalizedStartPhase);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Character")
    void ApplyForensicCrouchPose();

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    FString InteractDialogue(bool bPlayerBloody, bool bBlackoutActive, bool bDetectiveMode);

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    FString RespondToChatChoice(int32 ChoiceIndex, bool bHasPowerBonus, bool bPlayerBloody);

    // Master Spec Dual-Axis Interrogation (Compliance vs. Panic) & Blood Oxidation Forensics
    UFUNCTION(BlueprintCallable, Category = "Hyde|Interrogation")
    FString ApplyInterrogationTactic(int32 ChoiceIndex, bool bDetectiveMode, bool bHasPowerBonus);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    void WipeBloodToLatentLuminol();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    void SetBloodOxidationAgeSeconds(float AgeSeconds);

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    float GetBloodOxidationAlpha() const { return FMath::Clamp(BloodOxidationAgeSec / 900.0f, 0.0f, 1.0f); }

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    bool IsBloodWipedLatent() const { return bBloodWipedLatent; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Interrogation")
    float GetInterrogationCompliance() const { return InterrogationCompliance; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Interrogation")
    float GetInterrogationPanic() const { return InterrogationPanic; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Interrogation")
    float GetCardiacBpm() const { return CardiacBpm; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Interrogation")
    bool HasFalseConfessionFlag() const { return bFalseConfessionTriggered; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Trauma")
    void InflictAnatomicalLegTrauma();

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    void PauseForConversation(const FVector& LookAtPos);

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    void ResumeFromConversation();

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    void SetHostageShieldState(bool bInHostage);

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    void UpdateHostageShieldTransform(const FVector& HolderLoc, const FVector& HolderFwd, float DeltaSeconds);

    UFUNCTION(BlueprintPure, Category = "Hyde|AI")
    bool IsHostageShield() const { return bIsHostageShield; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    void SetFacialExpression(int32 ExpressionMode);

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    void TriggerDownedState(const FVector& HitFromDir, bool bLethal, float BloodPoolScale = 1.0f);

    // Synchronized Two-Actor Takedown Choreography & Forensic Autopsy Metadata!
    UFUNCTION(BlueprintCallable, Category = "Hyde|Combat")
    void BeginSynchronizedTakedown(int32 MethodRaw, const FVector& AttackerLoc, const FVector& AttackerFwd);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Combat")
    void UpdateSynchronizedTakedownPose(int32 MethodRaw, float Alpha, const FVector& AttackerLoc, const FVector& AttackerFwd);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Combat")
    void FinishSynchronizedTakedown(const FVector& HitDir, bool bLethal, float BloodScale,
                                    const FString& CauseOfDeath, const FString& WeaponSig,
                                    float CulpritMassKg, bool bHasBallistic, const FVector& BallisticOrigin);

    UFUNCTION(BlueprintPure, Category = "Hyde|Combat")
    bool IsInTakedownSequence() const { return bInTakedownSequence; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Character")
    FVector GetWorldBoneLocation(FName BoneName) const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    const FHydeForensicAutopsyRecord& GetForensicAutopsyRecord() const { return AutopsyRecord; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    void MarkForensicEvidenceTagged(int32 TagNum);

    UFUNCTION(BlueprintPure, Category = "Hyde|AI")
    float GetSuspicionLevel() const { return SuspicionLevel; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    void TriggerPoisonedDelayed(float DelaySeconds = 5.5f);

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    void HideBodyInContainer();

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    bool SilenceWitness911();

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    void TriggerWitnessAlarm(const FVector& CrimeLocation, bool bPreferCallPolice);

    UFUNCTION(BlueprintCallable, Category = "Hyde|AI")
    void UpdateDraggedPosition(const FVector& CarrierLoc, const FVector& CarrierFwd, float DeltaSeconds, bool bPowerShoulderCarry = false);

    UFUNCTION(BlueprintPure, Category = "Hyde|AI")
    bool IsDowned() const { return AiState == EHydeNpcAiState::Downed; }

    UFUNCTION(BlueprintPure, Category = "Hyde|AI")
    bool IsHiddenInContainer() const { return bBodyHiddenInContainer; }

    UFUNCTION(BlueprintPure, Category = "Hyde|AI")
    EHydeNpcAiState GetAiState() const { return AiState; }

    UFUNCTION(BlueprintPure, Category = "Hyde|AI")
    FString GetActiveSpeechText(double WorldTimeSeconds) const;

    UFUNCTION(BlueprintPure, Category = "Hyde|AI")
    FString GetAmbientWhisperText() const { return AmbientWhisperLine; }

    UFUNCTION(BlueprintPure, Category = "Hyde|AI")
    FString GetNpcDisplayName() const { return DisplayName; }

    UFUNCTION(BlueprintPure, Category = "Hyde|AI")
    FString GetNpcRoleLabel() const { return RoleLabel; }

    // Pass V41: Living City Gossip & Alibi Cross-Check Consequences!
    UFUNCTION(BlueprintCallable, Category = "Hyde|Gossip")
    void SetDynamicGossipLine(const FString& InRumor, const FString& InAlibiContradiction = TEXT(""));

    UFUNCTION(BlueprintPure, Category = "Hyde|Gossip")
    FString GetDynamicGossipLine() const { return DynamicGossipLine; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Gossip")
    bool HasAlibiContradiction() const { return !ActiveAlibiContradiction.IsEmpty(); }

    UFUNCTION(BlueprintPure, Category = "Hyde|Gossip")
    FString GetAlibiContradictionText() const { return ActiveAlibiContradiction; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    EHydeWardrobePreset WardrobePreset = EHydeWardrobePreset::CivilianSlate;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    EHydeCharacterStance Stance = EHydeCharacterStance::RelaxedIdle;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    int32 IdentityIndex = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Identity")
    FString DisplayName = TEXT("Redhook Resident");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Identity")
    FString RoleLabel = TEXT("Civilian");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Dialogue")
    FString DialogueLine1 = TEXT("Keep your head down tonight. Sirens haven't stopped since nine.");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Dialogue")
    FString DialogueLine2 = TEXT("Someone cut power down near Corliss Hall last week too. Police have nothing.");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Dialogue")
    FString DialogueAlertLine = TEXT("Wait—is that blood on your coat?! Stay back!");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Dialogue")
    FString DialogueQuestionReply = TEXT("Around 21:15 a figure in a dark rain slicker cut past the Corliss breaker room heading toward the subway.");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Dialogue")
    FString DialogueIntimidateReply = TEXT("Alright, alright—keep your voice down! I didn't see your face and I'm not calling Ashgrove PD.");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Dialogue")
    FString DialogueThreatenReply = TEXT("Get away from me! Somebody help!");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Dialogue")
    FString AmbientWhisperLine = TEXT("...did you hear the sirens by Sal's Diner? Forensics found silver hair by the alley grate...");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    bool bEnableForensicCrouchPose = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    bool bHoldUmbrella = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    bool bStartWalking = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    bool bCanBeTakenDown = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    bool bAmbientPatrolWalk = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    float PatrolSpeedCmPerSec = 138.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    float PatrolMinX = 1650.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    float PatrolMaxX = 4800.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Character")
    FVector ForensicTargetWorldPos = FVector(3755.0, -4355.0, 2.0);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<USceneComponent> RootScene;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<UPoseableMeshComponent> PoseDriver;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<USkeletalMeshComponent> BodyMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<USkeletalMeshComponent> TrousersMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<USkeletalMeshComponent> ShoesMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<USkeletalMeshComponent> BodySkinMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<USkeletalMeshComponent> FaceMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<UGroomComponent> HairGroom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<UGroomComponent> BeardGroom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Props")
    TObjectPtr<UStaticMeshComponent> RightHandProp;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Props")
    TObjectPtr<UStaticMeshComponent> LeftHandProp;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Props")
    TObjectPtr<UStaticMeshComponent> UVBeamCone;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Props")
    TObjectPtr<USpotLightComponent> UVSpotLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Forensics")
    TObjectPtr<UStaticMeshComponent> BloodPoolMesh;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> IdleAnim;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> WalkAnim;

private:
    void RefreshAssemblyAndProps();
    void ApplyGroundedDownedPose();
    void UpdateLivingNpcAwareness(float DeltaSeconds);
    void UpdateSmartJobRoutine(float DeltaSeconds);
    void ReleaseClaimedJobSlot();
    void ShowSpeechBubble(const FString& Line, float DurationSeconds);
    void AttachPhoneProp();
    UAnimSequence* ResolveAnimForStance(bool bIsFemale, EHydeCharacterStance InStance) const;

    EHydeNpcAiState AiState = EHydeNpcAiState::Routine;
    FString ActiveSpeechText;
    double SpeechExpireTime = 0.0;
    int32 DialogueCounter = 0;
    float CallPoliceTimer = 0.0f;
    float PoisonCountdown = -1.0f;
    bool bPoliceCallCompleted = false;
    bool bBodyHiddenInContainer = false;
    bool bIsHostageShield = false;
    bool bInTakedownSequence = false;
    float SuspicionLevel = 0.0f;
    float SuspicionWarnCooldown = 0.0f;
    FHydeForensicAutopsyRecord AutopsyRecord;
    float BloodPoolExpandAlpha = 1.0f;
    float BloodPoolTargetScale = 1.0f;
    float BloodOxidationAgeSec = 0.0f;
    bool bBloodWipedLatent = false;
    float InterrogationCompliance = 0.28f;
    float InterrogationPanic = 0.12f;
    float CardiacBpm = 74.0f;
    bool bFalseConfessionTriggered = false;
    bool bLegLimpTrauma = false;
    FString DynamicGossipLine;
    FString ActiveAlibiContradiction;
    UPROPERTY(Transient)
    TObjectPtr<UMaterialInstanceDynamic> BloodPoolMID;
    FVector FleeDir = FVector::ForwardVector;
    FVector InvestigateTarget = FVector::ZeroVector;
    bool bIsWalking = false;
    bool bAnimInitialized = false;
    float LiveMotionClock = 0.0f;
    FRotator BaseTorchWorldRot = FRotator::ZeroRotator;
    UPROPERTY(Transient)
    TWeakObjectPtr<AHydeSmartJobSlotActor> ClaimedJobSlot;
    float JobSlotStayTimer = 0.0f;
    float JobSearchCooldown = 0.0f;
};
