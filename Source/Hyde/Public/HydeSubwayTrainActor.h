#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HydeSubwayTrainActor.generated.h"

class UStaticMeshComponent;
class USpotLightComponent;
class UPointLightComponent;

/**
 * Animated two-car Redhook Express Underground Subway Train!
 * Glides cleanly into Redhook Ave platform with blazing warm-white tunnel headlights,
 * illuminated cabin interiors, rhythmic platform dwell, and real-time boarding state.
 */
UCLASS()
class HYDE_API AHydeSubwayTrainActor : public AActor
{
    GENERATED_BODY()

public:
    AHydeSubwayTrainActor();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    /** Snaps the express train cleanly into platform arrival/boarding position for deterministic showcase & gameplay states. */
    UFUNCTION(BlueprintCallable, Category = "Hyde|Subway")
    void ForcePlatformBoardingPose();

    UFUNCTION(BlueprintPure, Category = "Hyde|Subway")
    bool IsBoardingAtPlatform() const { return bBoardingAtPlatform; }

    UFUNCTION(BlueprintPure, Category = "Hyde|Subway")
    FString GetArrivalStatusLabel() const;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Subway")
    float PlatformStopX = 1320.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Subway")
    float TunnelStartX = -140.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Subway")
    float TunnelExitX = 2780.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Subway")
    bool bFreezeForPreview = false;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Subway")
    TObjectPtr<USceneComponent> RootScene;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Subway")
    TObjectPtr<UStaticMeshComponent> FrontCarMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Subway")
    TObjectPtr<UStaticMeshComponent> RearCarMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Subway")
    TObjectPtr<UStaticMeshComponent> HeadlightBulbL;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Subway")
    TObjectPtr<UStaticMeshComponent> HeadlightBulbR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Subway")
    TObjectPtr<USpotLightComponent> HeadlightSpotL;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Subway")
    TObjectPtr<USpotLightComponent> HeadlightSpotR;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Subway")
    TObjectPtr<UPointLightComponent> CabinWarmGlowFront;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Subway")
    TObjectPtr<UPointLightComponent> CabinWarmGlowRear;

private:
    float CycleTimer = 7.5f; // Starts arriving smoothly onto the platform!
    bool bBoardingAtPlatform = true;
    float BaseY = 0.0f;
    float BaseZ = 0.0f;
};
