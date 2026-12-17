#include "HydeISMBatchActor.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

AHydeISMBatchActor::AHydeISMBatchActor()
{
    PrimaryActorTick.bCanEverTick = false;

    HISM = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("HISM"));
    SetRootComponent(HISM);
    HISM->SetMobility(EComponentMobility::Static);
    HISM->bEnableDensityScaling = false;
    HISM->bAffectDynamicIndirectLighting = true;
}
