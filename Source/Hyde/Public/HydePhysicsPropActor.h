#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HydePhysicsPropActor.generated.h"

class UStaticMeshComponent;
class USkeletalMeshComponent;

UENUM(BlueprintType)
enum class EHydePropKind : uint8
{
    Brick             UMETA(DisplayName = "Brooklyn Brick (Throw / Stun)"),
    GlassBottle       UMETA(DisplayName = "2K Photogrammetry Wine Bottle (Throw / Shatter)"),
    BurnerPhone       UMETA(DisplayName = "Prepaid Burner Phone (Plant / Decoy)"),
    TrafficCone       UMETA(DisplayName = "NYC Traffic Cone (Physics)"),
    WoodenCrate       UMETA(DisplayName = "2K Delivery Crate (Two-Hand Carry)"),
    TrashCan          UMETA(DisplayName = "2K Steel Trash Can (Physics)"),
    ForensicExhibit   UMETA(DisplayName = "2K Forensic Evidence Toolbox"),
    Crowbar           UMETA(DisplayName = "2K Steel Crowbar (Grab / Force Lock)"),
    Hammer            UMETA(DisplayName = "2K Forged Hammer (Grab / Blunt)"),
    BoltCutters       UMETA(DisplayName = "2K Industrial Bolt Cutters (Trap Rig)"),
    BleachJug         UMETA(DisplayName = "2K Bleach Jug (Blood Cleanup)"),
    AcidBottle        UMETA(DisplayName = "2K Drain Acid (CHEM-02 Slag-Wash)"),
    SlrCamera         UMETA(DisplayName = "2K 35mm Forensic Camera"),
    DieselJerrycan    UMETA(DisplayName = "2K Steel Diesel Jerrycan (TRAP-05)"),
    PropaneTank       UMETA(DisplayName = "2K Industrial Propane Tank (TRAP-03)"),
    CigaretteCase     UMETA(DisplayName = "2K Silver Cigarette Case (Plant Evidence)"),
    FireExtinguisher  UMETA(DisplayName = "2K Industrial Fire Extinguisher"),
    SteelDrum         UMETA(DisplayName = "2K Weathered 55-Gal Alley Drum")
};

/**
 * Real UE 5.9 Chaos Rigid-Body Physics Grabbable / Throwable / Plantable Object!
 * - Knockable by walking, fighting, or drifting vehicles (real SimulatePhysics!)
 * - Pickable right into the player's curled hand ([U] / [X] on controller)
 * - Throwable with physics velocity arc -> lures nearby NPCs/officers on impact OR knocks out targets!
 * - Plantable as False Evidence ([J]) to frame rivals in Kira vs L mind-games!
 */
UCLASS()
class HYDE_API AHydePhysicsPropActor : public AActor
{
    GENERATED_BODY()

public:
    AHydePhysicsPropActor();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category = "Hyde|PhysicsProp")
    void ConfigureProp(EHydePropKind InKind, const FString& InLabel);

    UFUNCTION(BlueprintCallable, Category = "Hyde|PhysicsProp")
    void PickUpIntoHand(USceneComponent* HandMesh, FName SocketName = TEXT("hand_r"));

    UFUNCTION(BlueprintCallable, Category = "Hyde|PhysicsProp")
    void ThrowInDirection(const FVector& Direction, float LaunchSpeed = 1280.0f);

    UFUNCTION(BlueprintCallable, Category = "Hyde|PhysicsProp")
    void PlantAtLocation(const FVector& WorldPos, const FString& InFramedSuspect);

    UFUNCTION(BlueprintPure, Category = "Hyde|PhysicsProp")
    bool IsGrabbable() const { return bGrabbable && !bIsHeld; }

    UFUNCTION(BlueprintPure, Category = "Hyde|PhysicsProp")
    bool IsPlantedEvidence() const { return bPlantedFalseEvidence; }

    UFUNCTION(BlueprintPure, Category = "Hyde|PhysicsProp")
    FString GetPropDisplayName() const { return DisplayName; }

    UFUNCTION(BlueprintPure, Category = "Hyde|PhysicsProp")
    FString GetFramedSuspectName() const { return FramedSuspectName; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|PhysicsProp")
    void ShatterIntoDebris(const FVector& ImpactPos);

    UFUNCTION(BlueprintPure, Category = "Hyde|PhysicsProp")
    bool IsShattered() const { return bShattered; }

    UFUNCTION(BlueprintPure, Category = "Hyde|PhysicsProp")
    bool RequiresTwoHandCarry() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|PhysicsProp")
    bool IsTopHandleCarry() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|PhysicsProp")
    int32 GetPreferredGripStyleRaw() const;

    void UpdateHeldWorldTransform(const FVector& PalmRWorld, const FVector& PalmLWorld,
                                  const FRotator& ActorRot, float WalkSwingPhase, float SpeedRatio);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|PhysicsProp")
    EHydePropKind PropKind = EHydePropKind::Brick;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|PhysicsProp")
    FString DisplayName = TEXT("Chipped Brick");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|PhysicsProp")
    bool bGrabbable = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|PhysicsProp")
    bool bPlantedFalseEvidence = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|PhysicsProp")
    FString FramedSuspectName;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|PhysicsProp")
    TObjectPtr<UStaticMeshComponent> PropMesh;

private:
    void RefreshMeshAndPhysics();
    void TriggerImpactDistraction();

    bool bIsHeld = false;
    bool bInFlightThrow = false;
    bool bShattered = false;
    float FlightTimer = 0.0f;
};
