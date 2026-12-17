#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HydeSmartJobSlotActor.generated.h"

UENUM(BlueprintType)
enum class EHydeJobSlotType : uint8
{
    UtilityBreakerCheck UMETA(DisplayName = "ConEd Utility Cabinet Inspection"),
    LoadingDockCrate    UMETA(DisplayName = "Harbor Pier Freight Check"),
    PrecinctPatrolBeat  UMETA(DisplayName = "Ashgrove PD Street Beat"),
    BusStopCommuter     UMETA(DisplayName = "Bus Shelter Commuter Wait"),
    BodegaRestock       UMETA(DisplayName = "24HR Bodega Curbside Restock"),
    ParkWatchPost       UMETA(DisplayName = "Ravenhill Park Promenade Watch"),
    DinerBreakSpot      UMETA(DisplayName = "Sal's Diner Curbside Break")
};

/**
 * Pass V52: Claimable Smart-Object Urban Job & Activity Slot Actor.
 * Ambient MetaHuman residents & workers claim unoccupied slots matching their
 * role, walk cleanly to the work anchor, perform their contextual stance/job,
 * and rotate beats while remaining 100% inspectable witnesses for HydeSimCore.
 */
UCLASS()
class HYDE_API AHydeSmartJobSlotActor : public AActor
{
    GENERATED_BODY()

public:
    AHydeSmartJobSlotActor();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|SmartJob")
    EHydeJobSlotType SlotType = EHydeJobSlotType::UtilityBreakerCheck;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|SmartJob")
    FString JobTitle = TEXT("ConEd Utility Grid Inspection");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|SmartJob")
    FString AmbientWorkLine = TEXT("Voltage readings on Corliss Circuit 1 are still fluctuating after that trip.");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|SmartJob")
    int32 RequiredStanceRaw = 9; // EHydeCharacterStance::ClipboardInspect

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|SmartJob")
    bool bPoliceOnly = false;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|SmartJob")
    float ShiftDurationSeconds = 22.0f;

    UFUNCTION(BlueprintCallable, Category = "Hyde|SmartJob")
    bool TryClaimSlot(AActor* Worker);

    UFUNCTION(BlueprintCallable, Category = "Hyde|SmartJob")
    void ReleaseSlot(AActor* Worker);

    UFUNCTION(BlueprintPure, Category = "Hyde|SmartJob")
    bool IsClaimed() const { return ClaimingWorker.IsValid(); }

    UFUNCTION(BlueprintPure, Category = "Hyde|SmartJob")
    bool IsClaimedBy(const AActor* Worker) const { return ClaimingWorker.Get() == Worker; }

private:
    UPROPERTY(Transient)
    TWeakObjectPtr<AActor> ClaimingWorker;
};
