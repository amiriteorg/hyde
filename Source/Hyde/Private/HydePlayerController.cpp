#include "HydePlayerController.h"
#include "HydeCharacter.h"
#include "HydeHUD.h"
#include "HydeSimSubsystem.h"
#include "HydeVehicleActor.h"
#include "HydeWorldDirector.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void AHydePlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!InputComponent)
    {
        return;
    }

    InputComponent->BindAxis(TEXT("MoveForward"), this, &AHydePlayerController::HandleMoveForward);
    InputComponent->BindAxis(TEXT("MoveRight"), this, &AHydePlayerController::HandleMoveRight);
    InputComponent->BindAxis(TEXT("LookYaw"), this, &AHydePlayerController::HandleLookYaw);
    InputComponent->BindAxis(TEXT("LookPitch"), this, &AHydePlayerController::HandleLookPitch);

    InputComponent->BindAction(TEXT("ContextInteract"), IE_Pressed, this, &AHydePlayerController::HandleContextInteract);
    InputComponent->BindAction(TEXT("ActionSlot2"), IE_Pressed, this, &AHydePlayerController::HandleActionSlot2);
    InputComponent->BindAction(TEXT("ActionSlot3"), IE_Pressed, this, &AHydePlayerController::HandleActionSlot3);
    InputComponent->BindAction(TEXT("ActionSlot4"), IE_Pressed, this, &AHydePlayerController::HandleActionSlot4);
    InputComponent->BindAction(TEXT("ActionSlot5"), IE_Pressed, this, &AHydePlayerController::HandleActionSlot5);
    InputComponent->BindAction(TEXT("CallFakeTip"), IE_Pressed, this, &AHydePlayerController::HandleCallFakeTip);
    InputComponent->BindAction(TEXT("SwapShoulder"), IE_Pressed, this, &AHydePlayerController::HandleSwapShoulder);
    InputComponent->BindAction(TEXT("CrouchOrDrop"), IE_Pressed, this, &AHydePlayerController::HandleCrouchOrDrop);
    InputComponent->BindAction(TEXT("ToggleTorch"), IE_Pressed, this, &AHydePlayerController::HandleToggleTorch);
    InputComponent->BindAction(TEXT("SprayLuminol"), IE_Pressed, this, &AHydePlayerController::HandleSprayLuminol);
    InputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AHydePlayerController::HandleSprintPressed);
    InputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AHydePlayerController::HandleSprintReleased);
    InputComponent->BindAction(TEXT("FocusMode"), IE_Pressed, this, &AHydePlayerController::HandleFocusPressed);
    InputComponent->BindAction(TEXT("FocusMode"), IE_Released, this, &AHydePlayerController::HandleFocusReleased);
    InputComponent->BindAction(TEXT("UseToolOrStrike"), IE_Pressed, this, &AHydePlayerController::HandleUseToolOrStrike);
    InputComponent->BindAction(TEXT("VehicleCamera"), IE_Pressed, this, &AHydePlayerController::HandleVehicleCamera);
    InputComponent->BindAction(TEXT("VehicleSiren"), IE_Pressed, this, &AHydePlayerController::HandleVehicleSiren);
    InputComponent->BindAction(TEXT("Handbrake"), IE_Pressed, this, &AHydePlayerController::HandleHandbrakePressed);
    InputComponent->BindAction(TEXT("Handbrake"), IE_Released, this, &AHydePlayerController::HandleHandbrakeReleased);
    InputComponent->BindAction(TEXT("HydeIntelligence"), IE_Pressed, this, &AHydePlayerController::HandleHydeIntelligence);
    InputComponent->BindAction(TEXT("HydePower"), IE_Pressed, this, &AHydePlayerController::HandleHydePower);
    InputComponent->BindAction(TEXT("HydeRage"), IE_Pressed, this, &AHydePlayerController::HandleHydeRage);
    InputComponent->BindAction(TEXT("DialogueExit"), IE_Pressed, this, &AHydePlayerController::HandleDialogueExit);
    InputComponent->BindAction(TEXT("CycleKillMethod"), IE_Pressed, this, &AHydePlayerController::HandleCycleKillMethod);
    InputComponent->BindAction(TEXT("ListeningMode"), IE_Pressed, this, &AHydePlayerController::HandleListeningMode);
    InputComponent->BindAction(TEXT("GrabOrThrowObject"), IE_Pressed, this, &AHydePlayerController::HandleGrabOrThrowObject);
    InputComponent->BindAction(TEXT("HostageGrab"), IE_Pressed, this, &AHydePlayerController::HandleHostageGrab);
    InputComponent->BindAction(TEXT("PlantFalseEvidence"), IE_Pressed, this, &AHydePlayerController::HandlePlantFalseEvidence);
    InputComponent->BindAction(TEXT("CameraZoomCycle"), IE_Pressed, this, &AHydePlayerController::HandleCameraZoomCycle);
    InputComponent->BindAction(TEXT("MindsEyeReplay"), IE_Pressed, this, &AHydePlayerController::HandleMindsEyeReplay);
    InputComponent->BindAction(TEXT("CycleAlchemy"), IE_Pressed, this, &AHydePlayerController::HandleCycleAlchemy);
    InputComponent->BindAction(TEXT("UseAlchemy"), IE_Pressed, this, &AHydePlayerController::HandleUseAlchemy);

    InputComponent->BindAction(TEXT("ToggleBoardOrJournal"), IE_Pressed, this, &AHydePlayerController::HandleToggleCorkboard);
    InputComponent->BindAction(TEXT("ToggleLedger"), IE_Pressed, this, &AHydePlayerController::HandleToggleLedger);
    InputComponent->BindAction(TEXT("SwitchRole"), IE_Pressed, this, &AHydePlayerController::HandleSwitchRole);
    InputComponent->BindAction(TEXT("CycleSuspect"), IE_Pressed, this, &AHydePlayerController::HandleCycleSuspect);
    InputComponent->BindAction(TEXT("ConfirmAccuse"), IE_Pressed, this, &AHydePlayerController::HandleConfirmAccuse);
    InputComponent->BindAction(TEXT("SabotageGrid"), IE_Pressed, this, &AHydePlayerController::HandleSabotageGrid);
    InputComponent->BindAction(TEXT("CycleWeather"), IE_Pressed, this, &AHydePlayerController::HandleCycleWeather);
    InputComponent->BindAction(TEXT("ToggleCaseMenu"), IE_Pressed, this, &AHydePlayerController::HandleToggleCaseMenu);
    InputComponent->BindAction(TEXT("ToggleWorldMap"), IE_Pressed, this, &AHydePlayerController::HandleToggleWorldMap);
    InputComponent->BindAction(TEXT("ToggleWarrantForm"), IE_Pressed, this, &AHydePlayerController::HandleToggleWarrantForm);
}

void AHydePlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsDrivingLocalVehicle())
        {
            Char->ApplyVehicleDriveInput(CachedThrottle, CachedSteer, DeltaTime);
            return;
        }
    }
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            if (Sim->IsDrivingVehicle())
            {
                Sim->DriveVehicleInput(CachedThrottle, CachedSteer, DeltaTime);
            }
        }
    }
}

void AHydePlayerController::HandleMoveForward(float Value)
{
    CachedThrottle = Value;
    if (FMath::IsNearlyZero(Value)) return;
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsDrivingLocalVehicle()) return;
    }
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            if (Sim->IsDrivingVehicle()) return;
        }
    }
    if (APawn* P = GetPawn())
    {
        const FRotator YawRot(0.0f, GetControlRotation().Yaw, 0.0f);
        P->AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::X), Value);
    }
}

void AHydePlayerController::HandleMoveRight(float Value)
{
    CachedSteer = Value;
    if (FMath::IsNearlyZero(Value)) return;
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsDrivingLocalVehicle()) return;
    }
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            if (Sim->IsDrivingVehicle()) return;
        }
    }
    if (APawn* P = GetPawn())
    {
        const FRotator YawRot(0.0f, GetControlRotation().Yaw, 0.0f);
        P->AddMovementInput(FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y), Value);
    }
}

void AHydePlayerController::HandleLookYaw(float Value)
{
    // Smooth controller right-stick exponential curve + deadzone for iPad M5 Pro & MacBook controllers!
    const float AbsV = FMath::Abs(Value);
    if (AbsV < 0.02f) return;
    const float Shaped = (AbsV <= 1.0f) ? (FMath::Sign(Value) * FMath::Pow(AbsV, 1.35f) * 1.65f) : Value;
    AddYawInput(Shaped);
}

void AHydePlayerController::HandleLookPitch(float Value)
{
    const float AbsV = FMath::Abs(Value);
    if (AbsV < 0.02f) return;
    const float Shaped = (AbsV <= 1.0f) ? (FMath::Sign(Value) * FMath::Pow(AbsV, 1.35f) * 1.25f) : Value;
    AddPitchInput(Shaped);
}

void AHydePlayerController::BroadcastToast(const FString& Msg)
{
    if (Msg.IsEmpty()) return;
    OnToastMessage.Broadcast(Msg);
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        HydeHUD->ShowToast(Msg, 6.0f);
    }
}

void AHydePlayerController::ExecuteActionSlot(int32 SlotIndex)
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            BroadcastToast(Sim->PerformNearbyActionIndex(SlotIndex, 12.0f));
        }
    }
}

void AHydePlayerController::HandleContextInteract()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        if (HydeHUD->IsCorkboardOpen())
        {
            HandleConfirmAccuse();
            return;
        }
        if (HydeHUD->IsWorldMapOpen())
        {
            HydeHUD->CycleMapWaypoint();
            return;
        }
        if (HydeHUD->IsWarrantFormOpen())
        {
            HandleConfirmAccuse();
            return;
        }
        if (HydeHUD->IsCaseMenuOpen())
        {
            // SaveV2 JSON export straight from Case & Seed Console!
            if (UGameInstance* GI = GetGameInstance())
            {
                if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
                {
                    const FString SaveJson = Sim->SerializeSaveV2();
                    const FString SavePath = FPaths::ProjectSavedDir() / TEXT("HydeSaves/hyde_save_v2.json");
                    FFileHelper::SaveStringToFile(SaveJson, *SavePath);
                    HydeHUD->RecordSaveExported(SavePath, SaveJson.Len());
                    BroadcastToast(FString::Printf(TEXT("SAVE V2 EXPORTED — %d bytes written to Saved/HydeSaves/hyde_save_v2.json"), SaveJson.Len()));
                }
            }
            return;
        }
    }
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        const FString LocalResult = Char->TryPrimaryInteract();
        if (!LocalResult.IsEmpty())
        {
            BroadcastToast(LocalResult);
            return;
        }
    }
    ExecuteActionSlot(0);
}
void AHydePlayerController::HandleActionSlot2() { ExecuteActionSlot(1); }
void AHydePlayerController::HandleActionSlot3() { ExecuteActionSlot(2); }
void AHydePlayerController::HandleActionSlot4() { ExecuteActionSlot(3); }
void AHydePlayerController::HandleActionSlot5() { ExecuteActionSlot(4); }

void AHydePlayerController::HandleCallFakeTip()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            BroadcastToast(Sim->CallFakePoliceTip(TEXT("ravenhill_park")));
        }
    }
}

void AHydePlayerController::HandleSwapShoulder()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsDrivingLocalVehicle())
        {
            Char->ToggleVehicleCamera();
            BroadcastToast(Char->IsCockpitCameraActive() ? TEXT("Cockpit View — Rainy Windshield") : TEXT("GTA Chase Camera"));
            return;
        }
        Char->SwapCameraShoulder();
    }
}

void AHydePlayerController::HandleCrouchOrDrop()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsDrivingLocalVehicle())
        {
            Char->SetHandbrakeActive(true);
            return;
        }
        Char->ToggleSneakState();
    }
}

void AHydePlayerController::HandleToggleTorch()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        Char->ToggleFlashlight();
    }
}

void AHydePlayerController::HandleSprayLuminol()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsDrivingLocalVehicle())
        {
            const FString SirenMsg = Char->ToggleVehicleSiren();
            if (!SirenMsg.IsEmpty()) BroadcastToast(SirenMsg);
            return;
        }
        if (Char->IsDetectiveRoleActive())
        {
            const FString ScanMsg = Char->TryDetectiveScanOrExposePlant();
            if (!ScanMsg.IsEmpty()) BroadcastToast(ScanMsg);
            return;
        }
        // In Hyde Mode on DualSense/Xbox controller: [RB] executes Hostage Shield behind an NPC, Plants False Evidence while crouched, or triggers Active Alchemy!
        const FString HostageMsg = Char->TryToggleHostageShield();
        if (!HostageMsg.IsEmpty()) { BroadcastToast(HostageMsg); return; }
        if (Char->bIsCrouched) { BroadcastToast(Char->TryPlantFalseEvidence()); return; }
        BroadcastToast(Char->UseActiveAlchemyCompound());
    }
}

void AHydePlayerController::HandleSprintPressed()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsDrivingLocalVehicle())
        {
            const FString SirenMsg = Char->ToggleVehicleSiren();
            if (!SirenMsg.IsEmpty()) BroadcastToast(SirenMsg);
            return;
        }
        Char->SetSprintActive(true);
    }
}

void AHydePlayerController::HandleSprintReleased()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        Char->SetSprintActive(false);
    }
}

void AHydePlayerController::HandleFocusPressed()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        Char->SetFocusModeActive(true);
    }
}

void AHydePlayerController::HandleFocusReleased()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        Char->SetFocusModeActive(false);
    }
}

void AHydePlayerController::HandleUseToolOrStrike()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        const FString Result = Char->TryMeleeOrStealthTakedown();
        if (!Result.IsEmpty())
        {
            BroadcastToast(Result);
        }
    }
}

void AHydePlayerController::HandleVehicleCamera()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsDrivingLocalVehicle())
        {
            Char->ToggleVehicleCamera();
            BroadcastToast(Char->IsCockpitCameraActive() ? TEXT("Cockpit View — Rainy Windshield") : TEXT("GTA Chase Camera"));
        }
    }
}

void AHydePlayerController::HandleVehicleSiren()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        const FString Msg = Char->ToggleVehicleSiren();
        if (!Msg.IsEmpty()) BroadcastToast(Msg);
    }
}

void AHydePlayerController::HandleHandbrakePressed()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn())) Char->SetHandbrakeActive(true);
}

void AHydePlayerController::HandleHandbrakeReleased()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn())) Char->SetHandbrakeActive(false);
}

void AHydePlayerController::HandleHydeIntelligence()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        if (HydeHUD->IsWarrantFormOpen())
        {
            HydeHUD->CycleWarrantField(0);
            return;
        }
        if (HydeHUD->IsWorldMapOpen())
        {
            HydeHUD->CycleMapWaypoint();
            return;
        }
        if (HydeHUD->IsCaseMenuOpen())
        {
            if (UGameInstance* GI = GetGameInstance())
                if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
                {
                    Sim->StartNewLife(HydeHUD->GetCurrentSeedNumber(), EHydePlayerRole::Killer, 0, 2);
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn())) Char->ApplyRoleWardrobe(false);
                    BroadcastToast(TEXT("NEW LIFE STARTED — KILLER SANDBOX (JEKYLL / HYDE)"));
                }
            return;
        }
    }
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsInConversation())
        {
            BroadcastToast(Char->ChooseChatOption(1));
        }
        else
        {
            BroadcastToast(Char->SetHydePersonaMode(EHydePersonaMode::Intelligence));
        }
    }
}

void AHydePlayerController::HandleHydePower()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        if (HydeHUD->IsWarrantFormOpen())
        {
            HydeHUD->CycleWarrantField(1);
            return;
        }
        if (HydeHUD->IsWorldMapOpen())
        {
            HydeHUD->CycleMapWaypoint();
            return;
        }
        if (HydeHUD->IsCaseMenuOpen())
        {
            if (UGameInstance* GI = GetGameInstance())
                if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
                {
                    Sim->StartNewLife(HydeHUD->GetCurrentSeedNumber(), EHydePlayerRole::Detective, 0, 2);
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn())) Char->ApplyRoleWardrobe(true);
                    BroadcastToast(TEXT("NEW LIFE STARTED — DETECTIVE L (PRECINCT 76TH)"));
                }
            return;
        }
    }
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsInConversation())
        {
            BroadcastToast(Char->ChooseChatOption(2));
        }
        else
        {
            BroadcastToast(Char->SetHydePersonaMode(EHydePersonaMode::Power));
        }
    }
}

void AHydePlayerController::HandleHydeRage()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        if (HydeHUD->IsWarrantFormOpen())
        {
            HydeHUD->CycleWarrantField(2);
            return;
        }
        if (HydeHUD->IsWorldMapOpen())
        {
            HydeHUD->CycleMapWaypoint();
            return;
        }
        if (HydeHUD->IsCaseMenuOpen())
        {
            if (UGameInstance* GI = GetGameInstance())
                if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
                {
                    Sim->StartNewLife(HydeHUD->GetCurrentSeedNumber(), EHydePlayerRole::FreeLife, 0, 2);
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn())) Char->ApplyRoleWardrobe(false);
                    BroadcastToast(TEXT("NEW LIFE STARTED — UNBOUNDED FREE LIFE SANDBOX"));
                }
            return;
        }
    }
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsInConversation())
        {
            BroadcastToast(Char->ChooseChatOption(3));
        }
        else
        {
            BroadcastToast(Char->SetHydePersonaMode(EHydePersonaMode::Rage));
        }
    }
}

void AHydePlayerController::HandleDialogueExit()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        if (HydeHUD->IsWarrantFormOpen())
        {
            HydeHUD->CycleWarrantField(3);
            return;
        }
    }
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsInConversation())
        {
            BroadcastToast(Char->ChooseChatOption(4));
        }
    }
}

void AHydePlayerController::HandleCycleKillMethod()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        if (HydeHUD->IsCorkboardOpen())
        {
            HydeHUD->CycleSelectedSuspect();
            return;
        }
    }
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        BroadcastToast(Char->CycleKillMethod());
    }
}

void AHydePlayerController::HandleListeningMode()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        BroadcastToast(Char->ToggleListeningMode());
    }
}

void AHydePlayerController::HandleGrabOrThrowObject()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        if (Char->IsDrivingLocalVehicle())
        {
            Char->SetHandbrakeActive(true);
            return;
        }
        const FString Msg = Char->TryGrabOrThrowObject();
        if (!Msg.IsEmpty()) BroadcastToast(Msg);
    }
}

void AHydePlayerController::HandleHostageGrab()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        const FString Msg = Char->TryToggleHostageShield();
        if (!Msg.IsEmpty()) BroadcastToast(Msg);
    }
}

void AHydePlayerController::HandlePlantFalseEvidence()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        const FString Msg = Char->TryPlantFalseEvidence();
        if (!Msg.IsEmpty()) BroadcastToast(Msg);
    }
}

void AHydePlayerController::HandleCameraZoomCycle()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        const FString Msg = Char->CycleCameraZoomPreset();
        if (!Msg.IsEmpty()) BroadcastToast(Msg);
    }
}

void AHydePlayerController::HandleMindsEyeReplay()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        BroadcastToast(Char->ToggleMindsEyeReplay());
    }
}

void AHydePlayerController::HandleCycleAlchemy()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        BroadcastToast(Char->CycleAlchemyCompound());
    }
}

void AHydePlayerController::HandleUseAlchemy()
{
    if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
    {
        BroadcastToast(Char->UseActiveAlchemyCompound());
    }
}

void AHydePlayerController::HandleToggleCorkboard()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        HydeHUD->ToggleCorkboard();
    }
}

void AHydePlayerController::HandleToggleLedger()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        HydeHUD->ToggleLedger();
    }
}

void AHydePlayerController::HandleSwitchRole()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            const EHydePlayerRole NewRole = Sim->TogglePlayerRole();
            const bool bDetective = (NewRole == EHydePlayerRole::Detective);
            if (AHydeCharacter* Char = Cast<AHydeCharacter>(GetPawn()))
            {
                Char->ApplyRoleWardrobe(bDetective);
                if (bDetective)
                {
                    // Place Detective right at Zone 2 Ashgrove / Sal's Diner Cobblestone Alley UV crime scene!
                    Char->SetActorLocation(FVector(3280.0, -22440.0, 96.0), false, nullptr, ETeleportType::TeleportPhysics);
                    SetControlRotation(FRotator(-6.0f, 10.0f, 0.0f));
                }
                else
                {
                    // Place Killer squarely at Zone 1 Corliss College / Redhook Avenue!
                    Char->SetActorLocation(FVector(160.0, -245.0, 96.0), false, nullptr, ETeleportType::TeleportPhysics);
                    SetControlRotation(FRotator(-4.5f, 2.5f, 0.0f));
                }
            }
            BroadcastToast(bDetective
                ? TEXT("DETECTIVE MODE ACTIVE — Inspect Ashgrove Alley UV/Luminol clues & press [B] for Corkboard")
                : TEXT("KILLER SANDBOX ACTIVE — All actions unbounded; every trace forms Redhook's history"));
        }
    }
}

void AHydePlayerController::HandleCycleSuspect()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        if (HydeHUD->IsWarrantFormOpen())
        {
            HydeHUD->CycleWarrantField(0);
            return;
        }
        if (HydeHUD->IsWorldMapOpen())
        {
            HydeHUD->CycleMapWaypoint();
            return;
        }
        if (HydeHUD->IsCaseMenuOpen())
        {
            if (UGameInstance* GI = GetGameInstance())
            {
                if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
                {
                    const int64 NewSeed = HydeHUD->RollNextProceduralSeed();
                    Sim->StartNewLife(NewSeed, Sim->GetCurrentRole(), 0, 2);
                    BroadcastToast(FString::Printf(TEXT("NEW PROCEDURAL SEED ROLLED — %s (Fresh Culprit, Motives & Alibis!)"), *Sim->ExportSeedCode()));
                }
            }
            return;
        }
        HydeHUD->CycleSelectedSuspect();
    }
}

void AHydePlayerController::HandleConfirmAccuse()
{
    AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD());
    if (!HydeHUD) return;
    if (HydeHUD->IsWorldMapOpen())
    {
        const FString Msg = HydeHUD->FastTravelToSelectedWaypoint();
        if (!Msg.IsEmpty()) BroadcastToast(Msg);
        return;
    }
    if (HydeHUD->IsWarrantFormOpen())
    {
        if (UGameInstance* GI = GetGameInstance())
        {
            if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
            {
                const FString Verdict = HydeHUD->SubmitCurrentWarrantForm(Sim);
                if (!Verdict.IsEmpty()) BroadcastToast(Verdict);
                if (UWorld* W = GetWorld())
                {
                    if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                    {
                        const FVector Anchor = GetPawn() ? GetPawn()->GetActorLocation() + FVector(380.0, 0.0, 0.0) : FVector(1680.0, 0.0, 0.0);
                        DIt->ActivateWarrantRoadblock(Anchor, TEXT("Graded Warrant Target"));
                    }
                }
            }
        }
        return;
    }
    if (!HydeHUD->IsCorkboardOpen()) return;

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            const int32 SuspectId = HydeHUD->GetSelectedSuspectActorId(Sim);
            const FString SimOutcome = (SuspectId > 0) ? Sim->AccuseSuspectById(SuspectId) : TEXT("WARRANT ISSUED — Ashgrove PD mobilizing!");
            const bool bSolved = !SimOutcome.Contains(TEXT("wrong")) && !SimOutcome.Contains(TEXT("innocent")) && !SimOutcome.Contains(TEXT("mistake"));
            HydeHUD->TriggerWarrantOutcome(bSolved, SimOutcome);
            if (UWorld* W = GetWorld())
            {
                if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                {
                    const FVector Anchor = GetPawn() ? GetPawn()->GetActorLocation() + FVector(380.0, 0.0, 0.0) : FVector(1680.0, 0.0, 0.0);
                    DIt->ActivateWarrantRoadblock(Anchor, TEXT("Prime Suspect"));
                }
            }
            BroadcastToast(SimOutcome);
        }
    }
}

void AHydePlayerController::HandleSabotageGrid()
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UHydeSimSubsystem* Sim = GI->GetSubsystem<UHydeSimSubsystem>())
        {
            BroadcastToast(Sim->TriggerCorlissBlackout());
        }
    }
}

void AHydePlayerController::HandleCycleWeather()
{
    if (UWorld* W = GetWorld())
    {
        if (TActorIterator<AHydeWorldDirector> It(W); It)
        {
            BroadcastToast(It->CycleWeatherPhase());
            return;
        }
    }
}

void AHydePlayerController::HandleToggleCaseMenu()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        HydeHUD->ToggleCaseMenu();
    }
}

void AHydePlayerController::HandleToggleWorldMap()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        HydeHUD->ToggleWorldMap();
    }
}

void AHydePlayerController::HandleToggleWarrantForm()
{
    if (AHydeHUD* HydeHUD = Cast<AHydeHUD>(GetHUD()))
    {
        HydeHUD->ToggleWarrantForm();
    }
}
