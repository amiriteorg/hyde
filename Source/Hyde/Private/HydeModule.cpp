#include "HydeModule.h"

DEFINE_LOG_CATEGORY_STATIC(LogHyde, Log, All);

void FHydeModule::StartupModule()
{
    UE_LOG(LogHyde, Log, TEXT("Hyde: Redhook UE 5.9 runtime module loaded."));
}

void FHydeModule::ShutdownModule()
{
    UE_LOG(LogHyde, Log, TEXT("Hyde: Redhook UE 5.9 runtime module unloaded."));
}

IMPLEMENT_PRIMARY_GAME_MODULE(FHydeModule, Hyde, "Hyde");
