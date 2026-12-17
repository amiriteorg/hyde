#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HydeISMBatchActor.generated.h"

class UHierarchicalInstancedStaticMeshComponent;

/**
 * Pass V46 Cyberpunk-Grade GPU Instancing Batch Actor:
 * Collapses hundreds of repeated Brooklyn brownstone cores, roofs, window modules,
 * fire escapes, water towers, and Manhattan skyline towers into a single
 * UHierarchicalInstancedStaticMeshComponent with spatial cluster culling & GPU instancing.
 */
UCLASS()
class HYDE_API AHydeISMBatchActor : public AActor
{
    GENERATED_BODY()

public:
    AHydeISMBatchActor();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Batch")
    TObjectPtr<UHierarchicalInstancedStaticMeshComponent> HISM;
};
