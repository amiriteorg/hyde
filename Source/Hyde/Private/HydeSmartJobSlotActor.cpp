#include "HydeSmartJobSlotActor.h"
#include "Components/SceneComponent.h"

AHydeSmartJobSlotActor::AHydeSmartJobSlotActor()
{
    PrimaryActorTick.bCanEverTick = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("JobSlotAnchor"));
}

bool AHydeSmartJobSlotActor::TryClaimSlot(AActor* Worker)
{
    if (!Worker) return false;
    if (ClaimingWorker.IsValid() && ClaimingWorker.Get() != Worker)
    {
        return false;
    }
    ClaimingWorker = Worker;
    return true;
}

void AHydeSmartJobSlotActor::ReleaseSlot(AActor* Worker)
{
    if (!Worker || ClaimingWorker.Get() == Worker)
    {
        ClaimingWorker.Reset();
    }
}
