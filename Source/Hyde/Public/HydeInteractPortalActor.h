#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HydeInteractPortalActor.generated.h"

UENUM(BlueprintType)
enum class EHydePortalKind : uint8
{
    EnterBuilding    UMETA(DisplayName = "Enter Building Interior"),
    ExitBuilding     UMETA(DisplayName = "Exit To Street"),
    SubwayTransit    UMETA(DisplayName = "Subway Rapid Transit"),
    WashBlood        UMETA(DisplayName = "Wash Bloody Coat"),
    DisguiseLocker   UMETA(DisplayName = "Swap Disguise Uniform"),
    SabotageCCTV     UMETA(DisplayName = "Cut District Power / CCTV"),
    PayphoneTip      UMETA(DisplayName = "Call Fake Police Tip"),
    HideBodyDumpster UMETA(DisplayName = "Hide Body In Dumpster"),
    PickupWeapon     UMETA(DisplayName = "Pick Up Weapon / Kill Tool"),
    PoisonStation    UMETA(DisplayName = "Spike Drink With Poison"),
    ElectrocuteTrap     UMETA(DisplayName = "Sabotage High-Voltage Puddle"),
    ReadNewspaperBox    UMETA(DisplayName = "Read The Redhook Ledger"),
    TamperEvidenceVault UMETA(DisplayName = "Tamper / Audit Precinct Evidence Vault"),
    AlchemyBench        UMETA(DisplayName = "Synthesize CHEM-01..06 Alchemy Serum"),
    HarborBodyDump      UMETA(DisplayName = "Pier 14 Harbor Disposal / Tidal Sonar")
};

/**
 * Interactive world doorway, subway stairwell, alley dumpster, weapon pickup,
 * poison station, high-voltage puddle trap, washbasin, uniform locker, CCTV breaker,
 * newspaper box, or corner payphone!
 */
UCLASS()
class HYDE_API AHydeInteractPortalActor : public AActor
{
    GENERATED_BODY()

public:
    AHydeInteractPortalActor();

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Portal")
    EHydePortalKind PortalKind = EHydePortalKind::EnterBuilding;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Portal")
    FString PromptLabel = TEXT("Enter Building");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Portal")
    FString DestinationZoneTitle = TEXT("Corliss College  ·  Redhook");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Portal")
    FVector DestinationLocation = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Portal")
    float DestinationYaw = 0.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Portal")
    float InteractionRadius = 230.0f;

    // For PickupWeapon: 1=GarroteWire, 2=HeavyBlunt, 3=CombatBlade, 4=PoisonVial
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Portal")
    int32 GrantKillMethodIndex = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hyde|Portal")
    bool bConsumed = false;

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hyde|Portal")
    TObjectPtr<USceneComponent> RootScene;
};
