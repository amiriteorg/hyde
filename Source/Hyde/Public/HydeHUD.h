#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HydeHUD.generated.h"

class UHydeSimSubsystem;

UENUM(BlueprintType)
enum class EHydeOverlayMode : uint8
{
    None,
    Corkboard,
    Ledger,
    CaseMenu,
    WorldMap,
    WarrantForm
};

/**
 * Grounded GTA V / Hitman 47 real-time HUD & Interactive Investigation Overlays on UE 5.9 Metal Canvas:
 * - Top-Left: Role pill (KILLER/DETECTIVE), Clock/Weather, Zone/District, Heat 0..5 ladder, Disguise/Cash/Blackout
 * - Top-Right: Live Tactical Redhook Minimap
 * - Bottom-Right: Live Contextual Unbounded Action Prompts ([E], [2..5])
 * - Top-Center: Consequence Toast & Breaking Redhook Ledger ticker
 * - [B] Detective Corkboard & Forensic Evidence Wall Overlay (with [R] suspect cycle & [Enter] arrest warrant)
 * - [N] Live "The Redhook Ledger" Front Page Broadsheet Overlay
 */
UCLASS()
class HYDE_API AHydeHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    void ShowToast(const FString& Message, float DurationSeconds = 5.0f);

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    void ToggleCorkboard();

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    void ToggleLedger();

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    void ToggleCaseMenu();

    UFUNCTION(BlueprintPure, Category = "Hyde|HUD")
    bool IsCaseMenuOpen() const { return OverlayMode == EHydeOverlayMode::CaseMenu; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    void ToggleWorldMap();

    UFUNCTION(BlueprintPure, Category = "Hyde|HUD")
    bool IsWorldMapOpen() const { return OverlayMode == EHydeOverlayMode::WorldMap; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    void CycleMapWaypoint();

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    FString FastTravelToSelectedWaypoint();

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    void ToggleWarrantForm();

    UFUNCTION(BlueprintPure, Category = "Hyde|HUD")
    bool IsWarrantFormOpen() const { return OverlayMode == EHydeOverlayMode::WarrantForm; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    void CycleWarrantField(int32 FieldIndex);

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    FString SubmitCurrentWarrantForm(UHydeSimSubsystem* Sim);

    UFUNCTION(BlueprintCallable, Category = "Hyde|Save")
    int64 RollNextProceduralSeed();

    UFUNCTION(BlueprintPure, Category = "Hyde|Save")
    int64 GetCurrentSeedNumber() const { return CurrentSeedNumber; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|Save")
    void RecordSaveExported(const FString& Path, int32 ByteCount);

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    void CycleSelectedSuspect();

    UFUNCTION(BlueprintPure, Category = "Hyde|HUD")
    bool IsCorkboardOpen() const { return OverlayMode == EHydeOverlayMode::Corkboard; }

    UFUNCTION(BlueprintCallable, Category = "Hyde|HUD")
    void TriggerWarrantOutcome(bool bSolvedCorrectly, const FString& VerdictSummary);

    int32 GetSelectedSuspectActorId(UHydeSimSubsystem* Sim) const;

private:
    void DrawRoundedPill(float X, float Y, float W, float H, float Radius, const FLinearColor& Fill, const FLinearColor& Border);
    void DrawGlassCard(float X, float Y, float W, float H, float Radius, const FLinearColor& Fill, const FLinearColor& AccentBorder);
    void DrawCircleFilled(float CX, float CY, float Radius, const FLinearColor& Fill);
    void DrawCircleOutline(float CX, float CY, float Radius, const FLinearColor& Color, float Thickness = 1.5f, int32 Segs = 64);
    void DrawClippedRadarSegment(float CX, float CY, float MaxR, const FVector2D& A, const FVector2D& B, const FLinearColor& Color, float Thickness);
    void DrawKeycapChip(float X, float Y, float H, const FString& KeyGlyph, const FString& ActionText, const FLinearColor& BadgeColor, float Scale, float& OutWidth);
    void DrawWeaponVectorIcon(int32 MethodIndex, float CX, float CY, float Scale, const FLinearColor& Color);
    void DrawShadowText(const FString& Text, const FLinearColor& Color, float X, float Y, UFont* Font, float FontScale);
    void DrawHydeAtmosphereOverlay(float Scale);
    void DrawStatusPanel(UHydeSimSubsystem* Sim, float Scale);
    void DrawMinimap(UHydeSimSubsystem* Sim, float Scale);
    void DrawHydeTriadPanel(float Scale);
    void DrawListeningOverlay(float Scale);
    void DrawMindsEyeOverlay(UHydeSimSubsystem* Sim, float Scale);
    void DrawForensicToolsOverlay(UHydeSimSubsystem* Sim, float Scale);
    void DrawConversationPanel(float Scale);
    void DrawActionPrompts(UHydeSimSubsystem* Sim, float Scale);
    void DrawWorldSpeechCallouts(float Scale);
    void DrawVehicleTelemetry(float Scale);
    void DrawConsequenceBanner(UHydeSimSubsystem* Sim, float Scale);
    void DrawCorkboardOverlay(UHydeSimSubsystem* Sim, float Scale);
    void DrawLedgerOverlay(UHydeSimSubsystem* Sim, float Scale);
    void DrawCaseMenuOverlay(UHydeSimSubsystem* Sim, float Scale);
    void DrawWorldMapOverlay(UHydeSimSubsystem* Sim, float Scale);
    void DrawWarrantFormOverlay(UHydeSimSubsystem* Sim, float Scale);
    void DrawBelfryReconOverlay(float Scale);

    FString ActiveToast;
    double ToastExpireTime = 0.0;
    EHydeOverlayMode OverlayMode = EHydeOverlayMode::None;
    int32 SelectedSuspectIndex = 0;
    int32 SelectedMapWaypointIndex = 0;
    int32 WarrantWeaponIndex = 0;
    int32 WarrantZoneIndex = 0;
    int32 WarrantExhibitIndex = 0;
    bool bHasGradedWarrantVerdict = false;
    bool bGradedWarrantAccepted = false;
    bool bGradedWarrantSolved = false;
    int32 LastGradedWarrantScore = 0;
    FString LastGradedWarrantGrade = TEXT("—");
    FString LastGradedWarrantBreakdown;
    bool bWarrantIssued = false;
    bool bWarrantSolvedCorrectly = false;
    FString WarrantVerdictHeadline;
    int64 CurrentSeedNumber = 20261216;
    FString LastSaveExportStatus = TEXT("SaveV2 Ready · Press [E / A] to export JSON");
};
