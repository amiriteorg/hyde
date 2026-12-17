#include "HydeRedhookGameMode.h"
#include "HydeCharacter.h"
#include "HydeHUD.h"
#include "HydePlayerController.h"
#include "HydeSimSubsystem.h"
#include "HydeWorldDirector.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AHydeRedhookGameMode::AHydeRedhookGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = AHydeCharacter::StaticClass();
    PlayerControllerClass = AHydePlayerController::StaticClass();
    HUDClass = AHydeHUD::StaticClass();
}

void AHydeRedhookGameMode::BeginPlay()
{
    Super::BeginPlay();
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            Sim->SyncDualSenseHardware();
        }
    }

    // Ensure a WorldDirector exists if the level didn't place a customized Blueprint subclass
    if (UWorld* World = GetWorld())
    {
        TActorIterator<AHydeWorldDirector> It(World);
        if (!It)
        {
            World->SpawnActor<AHydeWorldDirector>(AHydeWorldDirector::StaticClass());
        }
    }
}

void AHydeRedhookGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UGameInstance* GI = GetGameInstance();
    if (!GI)
    {
        return;
    }
    if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
    {
        SimAccumulator += static_cast<double>(FMath::Min(DeltaSeconds, 0.05f)) * 48.0 * static_cast<double>(DaySpeedMultiplier);
        if (SimAccumulator >= 1.0)
        {
            const int32 WholeSeconds = static_cast<int32>(SimAccumulator);
            SimAccumulator -= static_cast<double>(WholeSeconds);
            Sim->StepSimSeconds(WholeSeconds);
        }
    }
}
