#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "HydeRedhookGameMode.generated.h"

/**
 * Default UE 5.9 GameMode for Redhook. Advances UHydeSimSubsystem deterministically
 * (~48 sim-seconds per real second => ~30 real minutes per in-game day) and drives
 * world-level visual hooks (weather, streetlamps, crime scenes, vehicles, crowd actors).
 */
UCLASS()
class HYDE_API AHydeRedhookGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AHydeRedhookGameMode();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    /** Real-to-sim time compression multiplier (1.0 = 48 sim-sec/real-sec). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Clock")
    float DaySpeedMultiplier = 1.0f;

private:
    double SimAccumulator = 0.0;
};
