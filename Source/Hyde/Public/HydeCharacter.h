#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HydeCharacter.generated.h"

class UAudioComponent;
class USoundWave;
class USpringArmComponent;
class UCameraComponent;
class USpotLightComponent;
class USkeletalMeshComponent;
class UPoseableMeshComponent;
class UGroomComponent;
class UAnimSequence;
class UBlendSpace1D;
class AHydeVehicleActor;
class AHydeMetaHumanActor;
class AHydeInteractPortalActor;
class AHydePhysicsPropActor;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EHydeDetectiveTool : uint8
{
    UVTorch395nm        UMETA(DisplayName = "395nm Forensic UV Torch"),
    LuminolSpray        UMETA(DisplayName = "Luminol Reagent Spray"),
    ForensicCamera35mm  UMETA(DisplayName = "35mm Forensic SLR Camera"),
    DNASwabKit          UMETA(DisplayName = "DNA Swab & Magnifying Loupe"),
    TrajectoryLaser     UMETA(DisplayName = "3D Ballistic & Cast-Off Laser")
};

USTRUCT(BlueprintType)
struct FHydeForensicInspectionCard
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    bool bVisible = false;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FString HeaderTitle;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FString SubjectName;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FString TraumaSummary;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FString TraceChemistry;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FString SuspectBiomechanics;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FString LogicAnomalyNote;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FVector AnchorWorldPos = FVector::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    bool bAnomalyDetected = false;
};

UENUM(BlueprintType)
enum class EHydeHandGripStyle : uint8
{
    RelaxedNatural     UMETA(DisplayName = "Relaxed Natural Curve"),
    PowerToolGrip      UMETA(DisplayName = "Power Tool / Blade / Crowbar Wrap"),
    CylinderBottleGrip UMETA(DisplayName = "Bottle / Torch Cylindrical Wrap"),
    TriggerSprayGrip   UMETA(DisplayName = "Luminol Spray Index-Trigger Grip"),
    WideObjectCarry    UMETA(DisplayName = "Wide Object / Two-Hand Carry"),
    ReachOpenPalm      UMETA(DisplayName = "Anticipatory Reach Pre-Shape")
};

UENUM(BlueprintType)
enum class EHydePersonaMode : uint8
{
    Intelligence  UMETA(DisplayName = "Intelligence (Cold Focus & Listening)"),
    Power         UMETA(DisplayName = "Power (Dominance & Fast Carry)"),
    Rage          UMETA(DisplayName = "Rage (Unleashed Hyde Surge)")
};

UENUM(BlueprintType)
enum class EHydeKillMethod : uint8
{
    BareHandsSubdue   UMETA(DisplayName = "Silent Chokehold (Non-Lethal)"),
    GarroteWire       UMETA(DisplayName = "Piano-Wire Garrote (Silent Lethal)"),
    HeavyBlunt        UMETA(DisplayName = "2K Steel Crowbar (Heavy Blunt)"),
    CombatBlade       UMETA(DisplayName = "2K Forged Blade (Arterial)"),
    PoisonVial        UMETA(DisplayName = "Corliss Alchemy Vial (Silent Delay)"),
    SuppressedPistol  UMETA(DisplayName = "Suppressed .380 Sidearm (Ballistic)")
};

/**
 * Playable Third-Person Over-the-Shoulder GTA V / Hitman 47 Protagonist in UE 5.9:
 * - Signature HYDE TRIAD: [1] INTELLIGENCE · [2] POWER · [3] RAGE with live Surge meter,
 *   dynamic locomotion scaling, camera/vignette feel & procedural heartbeat audio!
 * - 6 Kill / Subdue Methods ([G] cycle): Chokehold, Garrote Wire, Lead Pipe, Chef Knife,
 *   Delayed Poison Vial, plus Environmental High-Voltage Traps & Dumpster Body Hiding!
 * - Multi-Choice Interactive Noir Chatting ([E] -> [1] Question · [2] Intimidate · [3] Threaten)
 * - Active Listening & Eavesdropping Mode ([X] / [MMB]): hear whispers through walls & rain!
 * - Live Procedural Audio Engine: Rainstorm, Diner Interior Hum, Stride-Synced Wet Footsteps,
 *   Thunder, Heartbeat Surge, and Takedown Impacts!
 */
UCLASS()
class HYDE_API AHydeCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AHydeCharacter();

    virtual void BeginPlay() override;
    virtual void PossessedBy(AController* NewController) override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Camera")
    void SwapCameraShoulder();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Camera")
    FString CycleCameraZoomPreset();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Stealth")
    void ToggleSneakState();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Movement")
    void SetSprintActive(bool bActive);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Tools")
    void ToggleFlashlight();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Tools")
    void SetFocusModeActive(bool bActive);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    void TriggerLuminolSpray();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Character")
    void ApplyRoleWardrobe(bool bDetectiveMode);

    // HYDE TRIAD: Rage / Power / Intelligence
    UFUNCTION(BlueprintCallable, Category = "Hyde|Triad")
    FString SetHydePersonaMode(EHydePersonaMode NewMode);

    UFUNCTION(BlueprintPure, Category = "Hyde|Triad")
    EHydePersonaMode GetHydePersonaMode() const { return PersonaMode; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Triad")
    float GetHydeRageMeter() const { return HydeRageMeter; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Triad")
    FString GetHydeModeLabel() const;

    // Health, Stamina & Kira vs L Genius Mind-Game Economy
    UFUNCTION(BlueprintPure, Category = "Hyde|Vitals")
    float GetHealthPercent() const { return Health / 100.0f; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Vitals")
    float GetStaminaPercent() const { return Stamina / 100.0f; }

    UFUNCTION(BlueprintPure, Category = "Hyde|MindGame")
    float GetDeceptionScore() const { return HydeDeceptionScore; }

    UFUNCTION(BlueprintPure, Category = "Hyde|MindGame")
    float GetCaseCertainty() const { return DetectiveCaseCertainty; }

    UFUNCTION(BlueprintPure, Category = "Hyde|MindGame")
    int32 GetPlantedEvidenceCount() const { return PlantedEvidenceCount; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Stance")
    FString GetCurrentStanceBadge() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    FString GetActiveDetectiveToolLabel() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    EHydeDetectiveTool GetActiveDetectiveTool() const { return ActiveDetectiveTool; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    void SetActiveDetectiveTool(EHydeDetectiveTool NewTool);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    FString CycleDetectiveTool();

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    bool IsForensicCameraViewfinderActive() const { return bDetectiveRoleActive && ActiveDetectiveTool == EHydeDetectiveTool::ForensicCamera35mm && bCameraViewfinderActive; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    float GetCameraFlashAlpha() const { return CameraFlashAlpha; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    const FHydeForensicInspectionCard& GetActiveInspectionCard() const { return ActiveInspectionCard; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    int32 GetTaggedEvidenceCount() const { return TaggedEvidenceCount; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Combat")
    bool ForcePreviewTakedownPose(AHydeMetaHumanActor* Target, EHydeKillMethod Method, float FreezeAlpha = 0.58f);

    UFUNCTION(BlueprintPure, Category = "Hyde|Combat")
    bool IsInSynchronizedTakedown() const { return ActiveTakedownTarget != nullptr; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    void SpawnEvidenceTentAt(const FVector& WorldPos, int32 TagIndex);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Combat")
    void SpawnSpentShellCasingAt(const FVector& WorldPos, const FVector& EjectDir);

    // Physical Object Grab/Throw, Hostage Human Shield & Kira vs L False Evidence Planting!
    UFUNCTION(BlueprintCallable, Category = "Hyde|Sandbox")
    FString TryGrabOrThrowObject();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Sandbox")
    bool ForceHoldPropActor(AHydePhysicsPropActor* Prop);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Sandbox")
    void BeginReachGrabVisual(const FVector& TargetWorldPos);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Sandbox")
    FString TryToggleHostageShield();

    UFUNCTION(BlueprintCallable, Category = "Hyde|MindGame")
    FString TryPlantFalseEvidence();

    UFUNCTION(BlueprintCallable, Category = "Hyde|MindGame")
    FString TryDetectiveScanOrExposePlant();

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    bool IsHoldingHostage() const { return HostageNpc != nullptr; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    bool IsHoldingObject() const { return HeldPhysicsProp != nullptr; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    AHydePhysicsPropActor* GetHeldPhysicsProp() const { return HeldPhysicsProp; }

    // 6 Hitman-Style Kill & Subdue Methods
    UFUNCTION(BlueprintCallable, Category = "Hyde|Combat")
    FString CycleKillMethod();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Combat")
    void UnlockAndEquipKillMethod(EHydeKillMethod Method);

    UFUNCTION(BlueprintPure, Category = "Hyde|Combat")
    EHydeKillMethod GetActiveKillMethod() const { return ActiveKillMethod; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Combat")
    FString GetActiveKillMethodLabel() const;

    // Active Listening / Eavesdropping Mode
    UFUNCTION(BlueprintCallable, Category = "Hyde|Perception")
    FString ToggleListeningMode();

    UFUNCTION(BlueprintPure, Category = "Hyde|Perception")
    bool IsListeningModeActive() const { return bListeningModeActive; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Perception")
    float GetEffectiveHearingRadiusCm() const;

    // Master Spec Systems: Rain Exposure Physics, Mind's Eye Replay & 6-Recipe Alchemy
    UFUNCTION(BlueprintPure, Category = "Hyde|Physics")
    float GetRainWetness() const { return RainWetness; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Physics")
    bool IsUnderRainShelter() const { return bUnderRainShelter; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    FString ToggleMindsEyeReplay();

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    bool IsMindsEyeActive() const { return bMindsEyeReplayActive; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Alchemy")
    FString CycleAlchemyCompound();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Alchemy")
    FString UseActiveAlchemyCompound();

    UFUNCTION(BlueprintPure, Category = "Hyde|Alchemy")
    FString GetActiveAlchemyLabel() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Character")
    bool IsDetectiveRoleActive() const { return bDetectiveRoleActive; }

    // Interactive Multi-Turn Chatting
    UFUNCTION(BlueprintPure, Category = "Hyde|Chat")
    bool IsInConversation() const { return ActiveChatNpc != nullptr; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Chat")
    AHydeMetaHumanActor* GetActiveChatNpc() const { return ActiveChatNpc; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Chat")
    FString GetLastChatNpcLine() const { return LastChatNpcLine; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Chat")
    void StartConversationWith(AHydeMetaHumanActor* Npc, const FString& OpeningLine);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Chat")
    FString ChooseChatOption(int32 ChoiceIndex);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Chat")
    void EndConversation();

    // Unified Open-World Sandbox Interactions
    UFUNCTION(BlueprintCallable, Category = "Hyde|Sandbox")
    FString TryPrimaryInteract();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Sandbox")
    FString TryMeleeOrStealthTakedown();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicles")
    void EnterVehicleActor(AHydeVehicleActor* Vehicle);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicles")
    void ExitVehicleActor();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicles")
    void ToggleVehicleCamera();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicles")
    FString ToggleVehicleSiren();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicles")
    void SetHandbrakeActive(bool bActive) { bHandbrakeActive = bActive; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicles")
    void ApplyVehicleDriveInput(float Throttle, float Steer, float DeltaSeconds);

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicles")
    bool IsDrivingLocalVehicle() const { return DrivenVehicle != nullptr; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicles")
    bool IsCockpitCameraActive() const { return DrivenVehicle != nullptr && bCockpitCamera; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicles")
    AHydeVehicleActor* GetDrivenVehicle() const { return DrivenVehicle; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    bool IsDraggingBody() const { return DraggedBody != nullptr; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    bool IsLocallyBloody() const { return bLocalBloody; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    FString GetCurrentLocationLabel() const { return CurrentLocationLabel; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Sandbox")
    void SetCurrentLocationLabel(const FString& Label);

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    FString GetPrimaryContextPrompt() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    FString GetSecondaryContextPrompt() const;

    // Pass V41: Waterfront Pier 14 Harbor Disposal, Detective Tidal Sonar & Citywide Gossip/Alibi Consequences!
    UFUNCTION(BlueprintCallable, Category = "Hyde|Harbor")
    FString TriggerHarborBodyDisposal(const FString& VictimName);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Harbor")
    FString TriggerHarborSonarScan();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Gossip")
    void BroadcastWorldConsequenceRumor(const FString& RumorHeadline, const FString& AlibiContradiction = TEXT(""));

    UFUNCTION(BlueprintPure, Category = "Hyde|Harbor")
    bool HasHarborBodyDumped() const { return bHarborBodyDumped; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Harbor")
    bool IsHarborSonarScanActive() const { return bHarborSonarScanActive; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Harbor")
    FString GetHarborDumpedVictimName() const { return HarborDumpedVictimName; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Harbor")
    FVector GetHarborDumpOriginWorld() const { return HarborDumpOriginWorld; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Harbor")
    FVector GetHarborDriftBundleWorld() const { return HarborDriftBundleWorld; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Gossip")
    FString GetActiveCityRumorHeadline() const { return ActiveCityRumorHeadline; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Gossip")
    FString GetActiveAlibiContradiction() const { return ActiveAlibiContradiction; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Gossip")
    bool IsAlibiContradictionExposed() const { return bAlibiContradictionExposed; }

    // Pass V47: Multi-Block Mercer West-Grid Blackout & Vanguard Rear Annex Chain-of-Custody Causality!
    UFUNCTION(BlueprintCallable, Category = "Hyde|Borough")
    FString TriggerMercerGridBreaker2();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Borough")
    FString TriggerVanguardCustodyDrop();

    UFUNCTION(BlueprintPure, Category = "Hyde|Borough")
    bool IsMercerBlackoutTriggered() const { return bMercerBlackoutTriggered; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Borough")
    bool IsMercerSabotageInvestigated() const { return bMercerSabotageInvestigated; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Borough")
    bool IsVanguardCustodyForged() const { return bVanguardCustodyForged; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Borough")
    bool IsVanguardForgeryExposed() const { return bVanguardForgeryExposed; }

    // Pass V48: South Redhook 24HR Bodega Surveillance VHS Tape Wipe / Seize Loop!
    UFUNCTION(BlueprintCallable, Category = "Hyde|Borough")
    FString TriggerBodegaVHSTape();

    UFUNCTION(BlueprintPure, Category = "Hyde|Borough")
    bool IsBodegaVHSWiped() const { return bBodegaVHSWiped; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Borough")
    bool IsBodegaVHSSeized() const { return bBodegaVHSSeized; }

    UFUNCTION(BlueprintImplementableEvent, Category = "Hyde|Appearance")
    void OnDisguiseOrBloodStateChanged(int32 DisguiseRaw, bool bIsBloody);

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Tools")
    TObjectPtr<USpotLightComponent> TorchSpotLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Audio")
    TObjectPtr<UAudioComponent> RainAudioComp;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Audio")
    TObjectPtr<UAudioComponent> InteriorAudioComp;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Audio")
    TObjectPtr<UAudioComponent> HeartbeatAudioComp;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<UPoseableMeshComponent> PoseOverlayDriver;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Character")
    TObjectPtr<USkeletalMeshComponent> CoatVisualMesh;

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

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Equipment")
    TObjectPtr<UStaticMeshComponent> RightHandItemMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Equipment")
    TObjectPtr<UStaticMeshComponent> LeftHandItemMesh;

    UPROPERTY(Transient)
    TObjectPtr<UBlendSpace1D> LocomotionBlendSpace;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> IdleAnim;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> WalkAnim;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> SprintAnim;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> CrouchIdleAnim;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> CrouchWalkAnim;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> WeaponHoldIdleAnim;

    UPROPERTY(Transient)
    TObjectPtr<UAnimSequence> GrabReachAnim;

    UPROPERTY(Transient)
    TObjectPtr<USoundWave> FootstepWetSfx;

    UPROPERTY(Transient)
    TObjectPtr<USoundWave> TakedownImpactSfx;

    UPROPERTY(Transient)
    TObjectPtr<USoundWave> ThunderSfx;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Camera")
    float DefaultArmLength = 258.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Camera")
    float FocusArmLength = 152.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Camera")
    float ShoulderOffsetY = 44.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Movement")
    float WalkSpeed = 178.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Movement")
    float SprintSpeed = 358.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Movement")
    float SneakSpeed = 124.0f;

private:
    void RefreshMovementSpeed();
    void RefreshRightHandWeaponVisual();
    void UpdateRealTimeSkeletalPoseOverlay(float SafeDt, float GroundSpeed);
    void UpdateRainWetnessPhysics(float SafeDt);
    void UpdateAmbientAudioMix();
    void UpdateAdaptiveCinematicCamera(float SafeDt, float GroundSpeed);
    AHydeInteractPortalActor* FindNearestPortal(float MaxDist = 250.0f) const;
    AHydeVehicleActor* FindNearestVehicle(float MaxDist = 340.0f) const;
    AHydeMetaHumanActor* FindNearestNpc(float MaxDist = 250.0f, bool bOnlyAlive = false) const;
    AHydePhysicsPropActor* FindNearestGrabbableProp(float MaxDist = 230.0f) const;

    UPROPERTY(Transient)
    TObjectPtr<AHydeVehicleActor> DrivenVehicle;

    UPROPERTY(Transient)
    TObjectPtr<AHydeMetaHumanActor> DraggedBody;

    UPROPERTY(Transient)
    TObjectPtr<AHydeMetaHumanActor> HostageNpc;

    UPROPERTY(Transient)
    TObjectPtr<AHydePhysicsPropActor> HeldPhysicsProp;

    UPROPERTY(Transient)
    TObjectPtr<AHydeMetaHumanActor> ActiveChatNpc;

    UPROPERTY(Transient)
    TObjectPtr<AHydeMetaHumanActor> ActiveTakedownTarget;

    EHydeKillMethod ActiveTakedownMethod = EHydeKillMethod::GarroteWire;
    float TakedownElapsed = 0.0f;
    float TakedownDuration = 1.25f;
    bool bTakedownPreviewFrozen = false;
    float TakedownPreviewAlpha = 0.58f;
    bool bCameraViewfinderActive = false;
    float CameraFlashAlpha = 0.0f;
    int32 TaggedEvidenceCount = 0;
    FHydeForensicInspectionCard ActiveInspectionCard;

    EHydePersonaMode PersonaMode = EHydePersonaMode::Intelligence;
    EHydeKillMethod ActiveKillMethod = EHydeKillMethod::GarroteWire;
    EHydeDetectiveTool ActiveDetectiveTool = EHydeDetectiveTool::UVTorch395nm;
    uint32 UnlockedKillMask = (1u << 0) | (1u << 1) | (1u << 2) | (1u << 3) | (1u << 4) | (1u << 5); // Full 6-weapon Hitman tactical arsenal ready!
    float HydeRageMeter = 32.0f;
    float Health = 100.0f;
    float Stamina = 100.0f;
    float HydeDeceptionScore = 38.0f;     // Kira: planted evidence, forged alibis, silenced witnesses!
    float DetectiveCaseCertainty = 42.0f; // L: forensic exhibits, exposed fabrications, logical links!
    int32 PlantedEvidenceCount = 0;
    int32 CameraZoomPreset = 1;           // 0 = Close Hitman, 1 = Standard Noir, 2 = Wide GTA Vista
    int32 ActiveAnimStateId = -1;
    float GrabAnimTimer = 0.0f;
    FVector GrabReachTargetWorld = FVector::ZeroVector;
    bool bHasGrabReachTarget = false;
    float CrouchPoseBlend = 0.0f;
    float SprintPoseBlend = 0.0f;
    float WeaponHoldBlend = 0.0f;
    float GrabPoseBlend = 0.0f;
    bool bDetectiveRoleActive = false;
    bool bListeningModeActive = false;
    bool bMindsEyeReplayActive = false;
    bool bUnderRainShelter = false;
    float RainWetness = 0.85f;
    int32 ActiveAlchemyIndex = 4; // Starts on Cold-Ghost Carbon-Ammonia Wash!
    float CurrentSkeletalScale = 1.0f;
    FString LastChatNpcLine;
    FString CurrentLocationLabel = TEXT("Corliss College  ·  Redhook");

    bool bRightShoulder = true;
    bool bFlashlightOn = false;
    bool bFocusActive = false;
    bool bSprintActive = false;
    bool bCockpitCamera = false;
    bool bHandbrakeActive = false;
    bool bLocalBloody = false;
    bool bUsingBlendSpace = false;
    bool bWalkingAnimActive = false;
    bool bAnimStarted = false;
    bool bPrevFootstepSign = false;
    float StrikeAnimTimer = 0.0f;
    float ThunderTimer = 18.0f;
    float SmoothedGaitSpeed = 0.0f;
    float PrevActorYaw = 0.0f;
    float PrevSpeed = 0.0f;
    float SmoothedLeanRoll = 0.0f;
    float SmoothedLeanPitch = 0.0f;
    float CameraBobPhase = 0.0f;
    float BreathPhase = 0.0f;
    float LuminolRemainingSeconds = 0.0f;
    int32 LastDisguiseRaw = -1;
    bool bLastBloody = false;

    // Pass V41: Pier 14 Harbor Disposal & Detective Tidal Sonar + Citywide Gossip/Alibi State
    bool bHarborBodyDumped = false;
    bool bHarborSonarScanActive = false;
    FString HarborDumpedVictimName = TEXT("Marcus Vance");
    FVector HarborDumpOriginWorld = FVector(11825.0, 0.0, -52.0);
    FVector HarborDriftBundleWorld = FVector(12340.0, 120.0, -58.0);
    FString ActiveCityRumorHeadline;
    FString ActiveAlibiContradiction;
    bool bAlibiContradictionExposed = false;
    bool bMercerBlackoutTriggered = false;
    bool bMercerSabotageInvestigated = false;
    bool bVanguardCustodyForged = false;
    bool bVanguardForgeryExposed = false;
    bool bBodegaVHSWiped = false;
    bool bBodegaVHSSeized = false;
};
