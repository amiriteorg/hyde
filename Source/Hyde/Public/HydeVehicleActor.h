#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HydeVehicleActor.generated.h"

class UAudioComponent;
class UCameraComponent;
class UStaticMeshComponent;
class USpotLightComponent;
class UPointLightComponent;

UENUM(BlueprintType)
enum class EHydeVehicleStyle : uint8
{
    AshgrovePatrolDark   UMETA(DisplayName = "Ashgrove PD Dark Interceptor"),
    AshgrovePatrolWhite  UMETA(DisplayName = "Ashgrove PD White Cruiser"),
    BrooklynYellowCab    UMETA(DisplayName = "Brooklyn Yellow Taxi"),
    NoirSedanCharcoal    UMETA(DisplayName = "Noir Charcoal Sedan"),
    NoirSedanMidnight    UMETA(DisplayName = "Midnight Green Sedan"),
    LuxuryDarkSedan      UMETA(DisplayName = "Luxury Obsidian Sedan"),
    ForensicVan          UMETA(DisplayName = "Crime Scene Unit Van")
};

/**
 * Playable high-detail multi-part UE 5.9 Matrix Awakens / CitySampleVehicles vehicle actor:
 * - Full-detail No_Wheel chassis + real smoked rain-gloss SM_All_Trans glass/taillights/lightbar
 * - 4 independent pivot-recentered wheel assemblies that spin proportionally to road speed & steer into turns
 * - Real playable GTA V-style driving physics (throttle, braking, reverse, handbrake drift, sweep collision,
 *   suspension squat/dive/roll, live MPH/gear/RPM telemetry) + First-Person Rainy Windshield Cockpit Camera!
 * - Authentic vehicle13 Police Interceptor with sculpted roof lightbar & rotating double-flash volumetric strobes
 */
UCLASS()
class HYDE_API AHydeVehicleActor : public AActor
{
    GENERATED_BODY()

public:
    AHydeVehicleActor();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicle")
    void ConfigureVehicle(EHydeVehicleStyle InStyle, bool bInHeadlightsOn = true, bool bInEmergencyStrobes = false);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicle")
    void ApplyMotionKinematics(float ForwardSpeedCmPerSec, float SteerAngleDeg, float AccelCmPerSec2, float DeltaSeconds);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicle")
    void SetPlayerDriving(bool bInPlayerDriven);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicle")
    void DriveInput(float Throttle, float Steer, bool bHandbrake, float DeltaSeconds);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicle")
    void ToggleEmergencyStrobes();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicle")
    void ToggleHeadlights();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Pursuit")
    void SetPursuitActive(bool bInPursuit, float InLateralOffsetCm = 0.0f);

    UFUNCTION(BlueprintPure, Category = "Hyde|Pursuit")
    bool IsPursuitActive() const { return bPursuitActive; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Sandbox")
    bool StashBodyInTrunk(const FString& VictimDisplayName);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Sandbox")
    FString RetrieveBodyFromTrunk();

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    bool HasBodyInTrunk() const { return bHasBodyInTrunk; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    FString GetTrunkVictimName() const { return TrunkVictimName; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Sandbox")
    FVector GetTrunkWorldLocation() const;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicle")
    void ForcePreviewSpeedMPH(float TargetMph);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicle")
    void ForcePreviewDrift(float TargetMph, float SteerDeg);

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicle")
    bool IsDrifting() const { return bDriftActive || (FMath::Abs(CurrentSteerDeg) > 15.0f && GetSpeedMPH() > 16.0f); }

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicle")
    float GetCurrentSteerDeg() const { return CurrentSteerDeg; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicle")
    bool IsPlayerDriven() const { return bPlayerDriven; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicle")
    bool IsPoliceVehicle() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicle")
    bool AreStrobesActive() const { return bEmergencyStrobes; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicle")
    float GetSpeedMPH() const { return FMath::Abs(CurrentSpeedCmPerSec) * 0.0223694f; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicle")
    int32 GetCurrentGear() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicle")
    FString GetDisplayName() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicle")
    FVector GetDriverExitLocation() const;

    UCameraComponent* GetCockpitCamera() const { return CockpitCamera; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Vehicle")
    EHydeVehicleStyle VehicleStyle = EHydeVehicleStyle::NoirSedanCharcoal;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Vehicle")
    bool bHeadlightsOn = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Vehicle")
    bool bEmergencyStrobes = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Vehicle")
    bool bEngineIdling = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Vehicle")
    float VehicleScale = 0.92f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Traffic")
    bool bAutoCruise = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Traffic")
    float CruiseSpeedCmPerSec = 520.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Traffic")
    float CruiseMinX = 2400.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Traffic")
    float CruiseMaxX = 11500.0f;

    /** Optional multi-block borough circuit waypoints (turns real 90-deg NYC intersections around Vanguard, Mercer, Hicks & Waterfront!) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Traffic")
    TArray<FVector> PatrolWaypoints;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Traffic")
    int32 CurrentWaypointIndex = 0;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<USceneComponent> RootScene;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<USceneComponent> BodyPivot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Camera")
    TObjectPtr<UCameraComponent> CockpitCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> ChassisMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> GlassMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> LightbarRedPod;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> LightbarBluePod;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> HeadlightBulbL;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> HeadlightBulbR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> LiveryStripeL;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> LiveryStripeR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<USceneComponent> WheelPivotFL;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<USceneComponent> WheelPivotFR;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<USceneComponent> WheelPivotRL;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<USceneComponent> WheelPivotRR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> WheelMeshFL;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> WheelMeshFR;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> WheelMeshRL;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Vehicle")
    TObjectPtr<UStaticMeshComponent> WheelMeshRR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Lights")
    TObjectPtr<USpotLightComponent> HeadlightSpotL;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Lights")
    TObjectPtr<USpotLightComponent> HeadlightSpotR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Lights")
    TObjectPtr<UPointLightComponent> TaillightGlow;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Lights")
    TObjectPtr<USpotLightComponent> RedStrobeSpot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Lights")
    TObjectPtr<USpotLightComponent> BlueStrobeSpot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Lights")
    TObjectPtr<UPointLightComponent> RedBounceLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Lights")
    TObjectPtr<UPointLightComponent> BlueBounceLight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Audio")
    TObjectPtr<UAudioComponent> EngineAudioComp;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Audio")
    TObjectPtr<UAudioComponent> SirenAudioComp;

private:
    void RebuildVehicleAssembly();
    void SetupWheelAssembly(USceneComponent* Pivot, UStaticMeshComponent* MeshComp, const TCHAR* MeshPath);
    void RefreshHeadlightAndStrobeVisibility();

    bool bPlayerDriven = false;
    bool bWasAutoCruiseBeforeDrive = false;
    bool bPursuitActive = false;
    bool bDriftActive = false;
    bool bPreviewSpeedHold = false;
    float PursuitLateralOffsetCm = 0.0f;
    bool bHasBodyInTrunk = false;
    FString TrunkVictimName;
    float CurrentSpeedCmPerSec = 0.0f;
    float CurrentSteerDeg = 0.0f;
    float WheelRadiusCm = 35.0f;
    float WheelSpinPitchDeg = 0.0f;
    float SmoothedSteerDeg = 0.0f;
    float SmoothedBodyPitch = 0.0f;
    float SmoothedBodyRoll = 0.0f;
    float StrobeClock = 0.0f;
    float EngineClock = 0.0f;
};
