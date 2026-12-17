#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "HydeWorld.h"
#include "HydeSimSubsystem.generated.h"

UENUM(BlueprintType)
enum class EHydePlayerRole : uint8
{
    Killer    UMETA(DisplayName = "Killer"),
    Detective UMETA(DisplayName = "Detective"),
    FreeLife  UMETA(DisplayName = "Free Life")
};

USTRUCT(BlueprintType)
struct HYDE_API FHydeResidentView
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    int32 ActorId = -1;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    FString DisplayName;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    FString RoleTitle;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    FVector LocationUE = FVector::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    float YawDegreesUE = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    int32 StateRaw = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    int32 OutfitRaw = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    bool bIsPolice = false;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    bool bIsNamed = false;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    float SuspicionOfPlayer = 0.0f;
};

USTRUCT(BlueprintType)
struct HYDE_API FHydeVehicleView
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    int32 VehicleId = -1;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    FString Name;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    FVector LocationUE = FVector::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    float YawDegreesUE = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    bool bIsPolice = false;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|World")
    bool bOccupiedByPlayer = false;
};

USTRUCT(BlueprintType)
struct HYDE_API FHydeEvidenceView
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    int32 EvidenceId = -1;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    int32 KindRaw = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FVector LocationUE = FVector::ZeroVector;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    float NakedEyeVisibility = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    float LuminolVisibility = 0.0f;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Forensics")
    FString Summary;
};

USTRUCT(BlueprintType)
struct HYDE_API FHydeContextActionView
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Actions")
    int32 KindRaw = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Actions")
    int32 TargetId = -1;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Actions")
    int32 SecondaryId = -1;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Actions")
    FString Label;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Actions")
    FString Subtitle;

    UPROPERTY(BlueprintReadOnly, Category = "Hyde|Actions")
    bool bIsDangerous = false;
};

/**
 * Owns the deterministic C++20 hyde::HydeWorld simulation inside Unreal Engine 5.9,
 * exposing Blueprint/CommonUI queries, coordinate conversion (Hyde meters -> UE cm),
 * and iPadOS DualSense hardware feedback sync.
 */
UCLASS()
class HYDE_API UHydeSimSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // Coordinate bridge: Hyde meters (X east, Y up, Z south) <-> Unreal cm (X forward, Y right, Z up)
    static FVector HydeMetersToUE(const hyde::Vec3& Pos);
    static hyde::Vec3 UEToHydeMeters(const FVector& LocUE);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Life")
    void StartNewLife(int64 Seed, EHydePlayerRole Role, int32 IdentityRaw = 0, int32 GoreModeRaw = 2);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Life")
    EHydePlayerRole TogglePlayerRole();

    UFUNCTION(BlueprintPure, Category = "Hyde|Life")
    EHydePlayerRole GetCurrentRole() const;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    FString AccuseSuspectById(int32 SuspectActorId);

    UFUNCTION(BlueprintCallable, Category = "Hyde|World")
    FString TriggerCorlissBlackout();

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    TArray<FString> GetRecentFeedHeadlines(int32 MaxCount = 8) const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    TArray<FHydeResidentView> GetNamedSuspects() const;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Simulation")
    void StepSimSeconds(int32 DeltaSimSeconds);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Player")
    void SetPlayerPoseUE(const FVector& LocationUE, float YawDegreesUE);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    FString SprayLuminolNearPlayer();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    FString ScanUVNearPlayer();

    UFUNCTION(BlueprintCallable, Category = "Hyde|Actions")
    FString PerformPrimaryNearbyAction(float MaxRangeMeters = 4.5f);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Actions")
    FString PerformNearbyActionIndex(int32 ActionIndex, float MaxRangeMeters = 5.2f);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Actions")
    FString CallFakePoliceTip(const FString& DiversionZoneId = TEXT("ravenhill_park"));

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicles")
    void DriveVehicleInput(float Throttle, float Steer, float DeltaSeconds);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Vehicles")
    FString ExitCurrentVehicle();

    UFUNCTION(BlueprintPure, Category = "Hyde|Vehicles")
    bool IsDrivingVehicle() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    FString GetWeatherName() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    FString GetDistrictName() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Player")
    FString GetDisguiseName() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Player")
    int32 GetPlayerCash() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Player")
    bool IsPlayerBloody() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    bool IsDolanTailing() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    bool IsDistrictBlackedOut(int32 DistrictRaw) const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    FString GetLatestFeedHeadline() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    TArray<FVector> GetMemorialLocationsUE() const;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Save")
    FString ExportSeedCode() const;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Save")
    FString SerializeSaveV2() const;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Hardware")
    void SyncDualSenseHardware() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    FString GetFormattedClock() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    int32 GetHeatLevel() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    FString GetPlayerZoneName() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    FVector GetPlayerLocationUE() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    TArray<FHydeResidentView> GetResidentSnapshots() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    TArray<FHydeVehicleView> GetVehicleSnapshots() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    TArray<FHydeEvidenceView> GetEvidenceSnapshots() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Actions")
    TArray<FHydeContextActionView> GetNearbyActions(float MaxRangeMeters = 4.5f) const;

    // Master Spec Systems: Metabolism, Alchemy, Industrial Traps, Causality DAG, Mind's Eye & Precinct GOAP
    UFUNCTION(BlueprintPure, Category = "Hyde|Metabolism")
    float GetSerumLevel() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Metabolism")
    FString GetSerumPhaseLabel() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Metabolism")
    float GetBodyMassKg() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Metabolism")
    float GetHeartbeatBpm() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Metabolism")
    bool IsPlayerScentMasked() const;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Metabolism")
    FString AdjustSerum(float DeltaSerum);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Alchemy")
    FString CraftAndDeployAlchemy(int32 CompoundRaw, int32 TargetActorId = -1);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Traps")
    FString ArmOrTriggerIndustrialTrap(int32 TrapId, bool bTriggerNow);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    FString RegisterShatteredDebrisUE(const FVector& WorldPosUE, const FString& DebrisKind);

    UFUNCTION(BlueprintPure, Category = "Hyde|Police")
    float GetPrecinctMorale() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Police")
    FString GetPrecinctPostureLabel() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    FString GetMindsEyeSummary(const FString& ZoneId = TEXT("")) const;

    // Pass V50: Graded Arrest Warrant, Strike-Again Clock, Jekyll Facade & Cross-Case Ledger Accessors
    UFUNCTION(BlueprintPure, Category = "Hyde|Forensics")
    FString GetStrikeAgainCountdownLabel() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Player")
    float GetFacadeAlibiQuality() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|Player")
    bool IsWelfareCheckTriggered() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    int32 GetCaseNumber() const;

    UFUNCTION(BlueprintPure, Category = "Hyde|World")
    int32 GetPriorCaseTraceCount() const;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Forensics")
    FString SubmitGradedWarrantForm(int32 SuspectActorId, int32 WeaponTagRaw, const FString& CrimeZoneId, int32 ExhibitId);

    hyde::HydeWorld& GetRawWorld() { return WorldSim; }
    const hyde::HydeWorld& GetRawWorld() const { return WorldSim; }

private:
    hyde::HydeWorld WorldSim;
    bool bInitializedLife = false;
};
