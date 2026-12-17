#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "HydePlayerController.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHydeToastMessage, const FString&, Message);

UCLASS()
class HYDE_API AHydePlayerController : public APlayerController
{
    GENERATED_BODY()

public:
    virtual void SetupInputComponent() override;
    virtual void PlayerTick(float DeltaTime) override;

    UPROPERTY(BlueprintAssignable, Category = "Hyde|HUD")
    FOnHydeToastMessage OnToastMessage;

protected:
    void HandleMoveForward(float Value);
    void HandleMoveRight(float Value);
    void HandleLookYaw(float Value);
    void HandleLookPitch(float Value);

    void HandleContextInteract();
    void HandleActionSlot2();
    void HandleActionSlot3();
    void HandleActionSlot4();
    void HandleActionSlot5();
    void HandleCallFakeTip();
    void HandleSwapShoulder();
    void HandleCrouchOrDrop();
    void HandleToggleTorch();
    void HandleSprayLuminol();
    void HandleSprintPressed();
    void HandleSprintReleased();
    void HandleFocusPressed();
    void HandleFocusReleased();
    void HandleUseToolOrStrike();
    void HandleVehicleCamera();
    void HandleVehicleSiren();
    void HandleHandbrakePressed();
    void HandleHandbrakeReleased();
    void HandleHydeIntelligence();
    void HandleHydePower();
    void HandleHydeRage();
    void HandleDialogueExit();
    void HandleCycleKillMethod();
    void HandleListeningMode();
    void HandleGrabOrThrowObject();
    void HandleHostageGrab();
    void HandlePlantFalseEvidence();
    void HandleCameraZoomCycle();
    void HandleMindsEyeReplay();
    void HandleCycleAlchemy();
    void HandleUseAlchemy();

    void HandleToggleCorkboard();
    void HandleToggleLedger();
    void HandleSwitchRole();
    void HandleCycleSuspect();
    void HandleConfirmAccuse();
    void HandleSabotageGrid();
    void HandleCycleWeather();
    void HandleToggleCaseMenu();
    void HandleToggleWorldMap();
    void HandleToggleWarrantForm();

private:
    void ExecuteActionSlot(int32 SlotIndex);
    void BroadcastToast(const FString& Msg);

    float CachedThrottle = 0.0f;
    float CachedSteer = 0.0f;
};
