#include "HydeInteractPortalActor.h"

AHydeInteractPortalActor::AHydeInteractPortalActor()
{
    PrimaryActorTick.bCanEverTick = false;
    RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
    SetRootComponent(RootScene);
}
