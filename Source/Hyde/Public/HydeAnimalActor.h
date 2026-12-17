#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HydeAnimalActor.generated.h"

class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EHydeAnimalSpecies : uint8
{
    AlleyRat      UMETA(DisplayName = "Brooklyn Alley Rat"),
    StrayCat      UMETA(DisplayName = "Stray Alley Cat"),
    GuardDog      UMETA(DisplayName = "Brooklyn Stray / Guard Dog"),
    HarborCoyote  UMETA(DisplayName = "Coastal Harbor Coyote"),
    HarborBird    UMETA(DisplayName = "Flocking Harbor Pigeon / Gull")
};

/**
 * Living Urban Wildlife AI Actor for Hyde: Redhook:
 * - Rats scurry along wet storm grates & dumpsters, bolting when approached or startled
 * - Stray cats prowl stoops & Sal's Diner alley trash bags
 * - Stray/Guard dogs patrol curbs and BARK to alert nearby witnesses/officers if you carry a bloody coat or weapon!
 * - Harbor coyotes stalk the misty outer edges of Corliss campus fence
 */
UCLASS()
class HYDE_API AHydeAnimalActor : public AActor
{
    GENERATED_BODY()

public:
    AHydeAnimalActor();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Wildlife")
    void ConfigureAnimal(EHydeAnimalSpecies InSpecies, float InPatrolRadius = 420.0f);

    UFUNCTION(BlueprintPure, Category = "Hyde|Wildlife")
    FString GetActiveAlertCallout(double WorldTimeSeconds) const;

    UFUNCTION(BlueprintCallable, Category = "Hyde|Wildlife")
    void StartleIntoFlight(const FVector& ThreatLocation);

    UFUNCTION(BlueprintPure, Category = "Hyde|Wildlife")
    bool IsAirborne() const { return bIsFlying; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Wildlife")
    EHydeAnimalSpecies Species = EHydeAnimalSpecies::AlleyRat;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Wildlife")
    float PatrolRadius = 420.0f;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Wildlife")
    TObjectPtr<USceneComponent> RootScene;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Wildlife")
    TObjectPtr<UStaticMeshComponent> AnimalMesh;

private:
    void RefreshSpeciesMesh();

    FVector HomePos = FVector::ZeroVector;
    FVector TargetPos = FVector::ZeroVector;
    float MoveSpeed = 120.0f;
    float GaitPhase = 0.0f;
    float PauseTimer = 0.0f;
    float AlertCooldown = 0.0f;
    bool bIsFlying = false;
    float FlightElapsed = 0.0f;
    FVector FlightVelocity = FVector::ZeroVector;
    FString ActiveCallout;
    double CalloutExpireTime = 0.0;
};
