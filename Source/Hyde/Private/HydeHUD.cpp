#include "HydeHUD.h"
#include "HydeAnimalActor.h"
#include "HydeCharacter.h"
#include "HydeInteractPortalActor.h"
#include "HydeMetaHumanActor.h"
#include "HydePhysicsPropActor.h"
#include "HydeSimSubsystem.h"
#include "HydeSubwayTrainActor.h"
#include "HydeVehicleActor.h"
#include "HydeWorldDirector.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameInstance.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"

namespace
{
FORCEINLINE FString GetHydeActorTag(const AActor* Actor)
{
#if WITH_EDITOR
    return Actor ? Actor->GetActorLabel() : FString();
#else
    return Actor ? Actor->GetName() : FString();
#endif
}

struct FHydeMapWaypoint
{
    const TCHAR* Name;
    const TCHAR* DistrictLabel;
    const TCHAR* IntelTag;
    FVector DestPos;
    float DestYaw;
    bool bIsElevated;
    bool bHasInterior;
};

static const FHydeMapWaypoint GRedhookWaypoints[8] = {
    { TEXT("CORLISS COLLEGE AVE"),    TEXT("Corliss College  ·  Main Ave"),          TEXT("Grid #1 · Alchemy Lab · Spawn"),      FVector(160.0,   -245.0,  94.0),   2.5f,  false, true  },
    { TEXT("ASHGROVE CROSSROADS"),    TEXT("Ashgrove Crossroads  ·  4-Way"),         TEXT("Clock Tower · PD Pursuit Hub"),       FVector(3420.0,  -340.0,  94.0), -26.0f,  false, false },
    { TEXT("CORLISS ROOFTOPS (+14M)"),TEXT("Corliss Rooftops  ·  Ashgrove Bridge"),  TEXT("Sky-Bridge Parkour · 3.5x Recon"),    FVector(3740.0,  1220.0, 1528.0), -22.0f, true,  false },
    { TEXT("PRECINCT 76TH HQ"),       TEXT("Ashgrove Precinct 76  ·  East Blvd"),    TEXT("Enterable HQ · Evidence Vault"),      FVector(3860.0,  2420.0,  94.0),  84.0f,  false, true  },
    { TEXT("RAVENHILL PARK"),         TEXT("Ravenhill Park  ·  South Quad"),         TEXT("Gazebo · Witnesses · Cut-Through"),   FVector(4650.0, -2450.0,  94.0), 135.0f,  false, false },
    { TEXT("WATERFRONT PIER 14"),     TEXT("Waterfront Piers  ·  Pier 14 Quay"),     TEXT("East River Drop · Tidal Sonar"),      FVector(10080.0, -230.0,  94.0),   5.0f,  false, false },
    { TEXT("MERCER ST GRID #2"),      TEXT("Mercer Street  ·  West Substation"),     TEXT("480V Breaker · Campus Blackout"),     FVector(2540.0, -4820.0,  94.0),  14.0f,  false, false },
    { TEXT("HICKS ST 24HR BODEGA"),   TEXT("Hicks Street  ·  24HR Bodega"),          TEXT("Enterable Store · 21:44 VHS Deck"),   FVector(-4320.0,-2140.0,  94.0), 114.0f,  false, true  }
};
static constexpr int32 GRedhookWaypointCount = UE_ARRAY_COUNT(GRedhookWaypoints);
} // namespace

void AHydeHUD::ShowToast(const FString& Message, float DurationSeconds)
{
    if (Message.IsEmpty())
    {
        return;
    }
    ActiveToast = Message;
    if (UWorld* W = GetWorld())
    {
        ToastExpireTime = W->GetTimeSeconds() + static_cast<double>(DurationSeconds);
    }
}

void AHydeHUD::ToggleCorkboard()
{
    OverlayMode = (OverlayMode == EHydeOverlayMode::Corkboard) ? EHydeOverlayMode::None : EHydeOverlayMode::Corkboard;
}

void AHydeHUD::ToggleLedger()
{
    OverlayMode = (OverlayMode == EHydeOverlayMode::Ledger) ? EHydeOverlayMode::None : EHydeOverlayMode::Ledger;
}

void AHydeHUD::ToggleCaseMenu()
{
    OverlayMode = (OverlayMode == EHydeOverlayMode::CaseMenu) ? EHydeOverlayMode::None : EHydeOverlayMode::CaseMenu;
}

void AHydeHUD::ToggleWorldMap()
{
    OverlayMode = (OverlayMode == EHydeOverlayMode::WorldMap) ? EHydeOverlayMode::None : EHydeOverlayMode::WorldMap;
}

void AHydeHUD::CycleMapWaypoint()
{
    SelectedMapWaypointIndex = (SelectedMapWaypointIndex + 1) % GRedhookWaypointCount;
}

FString AHydeHUD::FastTravelToSelectedWaypoint()
{
    const int32 Idx = FMath::Abs(SelectedMapWaypointIndex) % GRedhookWaypointCount;
    const FHydeMapWaypoint& WP = GRedhookWaypoints[Idx];
    if (APlayerController* PC = GetOwningPlayerController())
    {
        if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
        {
            if (Char->IsDrivingLocalVehicle())
            {
                Char->ExitVehicleActor();
            }
            if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
            {
                Mv->StopMovementImmediately();
                Mv->GravityScale = 1.0f;
                Mv->SetMovementMode(MOVE_Walking);
            }
            Char->SetActorLocationAndRotation(WP.DestPos, FRotator(0.0f, WP.DestYaw, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
            Char->SetCurrentLocationLabel(WP.DistrictLabel);
            PC->SetControlRotation(FRotator(WP.bIsElevated ? -11.0f : -5.0f, WP.DestYaw, 0.0f));
        }
    }
    OverlayMode = EHydeOverlayMode::None;
    const FString Msg = FString::Printf(TEXT("FAST-TRAVELED -> %s  (%s)"), WP.Name, WP.IntelTag);
    ShowToast(Msg, 5.5f);
    return Msg;
}

namespace
{
static const TCHAR* GWarrantWeaponLabels[6] = {
    TEXT("Forged Combat Blade (Sharp)"),
    TEXT("Heavy Iron Pipe (Blunt)"),
    TEXT("Taut Piano Wire (Garrote)"),
    TEXT("Corliss Lab Toxin (Poison)"),
    TEXT("Staged Rooftop Fall (Fall)"),
    TEXT("480V Electrified Puddle (Electrical)")
};
static const hyde::WeaponTag GWarrantWeaponTags[6] = {
    hyde::WeaponTag::Sharp,
    hyde::WeaponTag::Blunt,
    hyde::WeaponTag::Garrotte,
    hyde::WeaponTag::Poison,
    hyde::WeaponTag::Fall,
    hyde::WeaponTag::Electrical
};
static const TCHAR* GWarrantZoneLabels[6] = {
    TEXT("Corliss College Courtyard"),
    TEXT("Sal's Diner Back Alley"),
    TEXT("Ashgrove Precinct & Heights"),
    TEXT("Ravenhill Park Promenade"),
    TEXT("Waterfront Pier 14 Quay"),
    TEXT("Redhook Underground Subway")
};
static const char* GWarrantZoneIds[6] = {
    "college_courtyard",
    "diner_alley",
    "ashgrove_heights",
    "ravenhill_park",
    "waterfront_piers",
    "subway_station"
};
} // namespace

void AHydeHUD::ToggleWarrantForm()
{
    OverlayMode = (OverlayMode == EHydeOverlayMode::WarrantForm) ? EHydeOverlayMode::None : EHydeOverlayMode::WarrantForm;
}

void AHydeHUD::CycleWarrantField(int32 FieldIndex)
{
    switch (FieldIndex)
    {
        case 0: ++SelectedSuspectIndex; break;
        case 1: WarrantWeaponIndex = (WarrantWeaponIndex + 1) % 6; break;
        case 2: WarrantZoneIndex = (WarrantZoneIndex + 1) % 6; break;
        case 3: ++WarrantExhibitIndex; break;
        default: break;
    }
}

FString AHydeHUD::SubmitCurrentWarrantForm(UHydeSimSubsystem* Sim)
{
    if (!Sim) return TEXT("Simulation unavailable.");
    hyde::HydeWorld& Raw = Sim->GetRawWorld();
    const TArray<FHydeResidentView> Suspects = Sim->GetNamedSuspects();
    const int32 SuspectId = (Suspects.Num() > 0) ? Suspects[FMath::Abs(SelectedSuspectIndex) % Suspects.Num()].ActorId : hyde::kInvalidActor;

    TArray<int32> CollectedIds;
    for (const auto& Ev : Raw.Evidence())
    {
        if (Ev.collectedByPlayer) CollectedIds.Add(Ev.id);
    }
    const int32 ExhibitId = (CollectedIds.Num() > 0)
        ? CollectedIds[FMath::Abs(WarrantExhibitIndex) % CollectedIds.Num()]
        : hyde::kInvalidEvidence;

    hyde::WarrantForm Form;
    Form.suspectId = SuspectId;
    Form.murderWeapon = GWarrantWeaponTags[FMath::Abs(WarrantWeaponIndex) % 6];
    Form.crimeZoneId = GWarrantZoneIds[FMath::Abs(WarrantZoneIndex) % 6];
    Form.corroboratingExhibitId = ExhibitId;

    const hyde::WarrantGradeResult Res = Raw.SubmitGradedWarrant(Form);
    bHasGradedWarrantVerdict = true;
    bGradedWarrantAccepted = Res.accepted;
    bGradedWarrantSolved = Res.solvedCorrectly;
    LastGradedWarrantScore = Res.score;
    LastGradedWarrantGrade = UTF8_TO_TCHAR(Res.grade.c_str());
    LastGradedWarrantBreakdown = UTF8_TO_TCHAR(Res.breakdown.c_str());
    if (Res.accepted)
    {
        bWarrantIssued = true;
        bWarrantSolvedCorrectly = Res.solvedCorrectly;
        WarrantVerdictHeadline = UTF8_TO_TCHAR(Res.verdictSummary.c_str());
    }
    Sim->SyncDualSenseHardware();
    return UTF8_TO_TCHAR(Res.verdictSummary.c_str());
}

int64 AHydeHUD::RollNextProceduralSeed()
{
    CurrentSeedNumber = (CurrentSeedNumber * 6364136223846793005LL + 1442695040888963407LL) & 0x7FFFFFFFLL;
    if (CurrentSeedNumber < 100000) CurrentSeedNumber += 20261216;
    return CurrentSeedNumber;
}

void AHydeHUD::RecordSaveExported(const FString& Path, int32 ByteCount)
{
    LastSaveExportStatus = FString::Printf(TEXT("SAVED · %d bytes -> Saved/HydeSaves/hyde_save_v2.json"), ByteCount);
}

void AHydeHUD::CycleSelectedSuspect()
{
    ++SelectedSuspectIndex;
}

void AHydeHUD::TriggerWarrantOutcome(bool bSolvedCorrectly, const FString& VerdictSummary)
{
    bWarrantIssued = true;
    bWarrantSolvedCorrectly = bSolvedCorrectly;
    WarrantVerdictHeadline = VerdictSummary;
}

int32 AHydeHUD::GetSelectedSuspectActorId(UHydeSimSubsystem* Sim) const
{
    if (!Sim) return -1;
    const TArray<FHydeResidentView> Suspects = Sim->GetNamedSuspects();
    if (Suspects.Num() == 0) return -1;
    return Suspects[FMath::Abs(SelectedSuspectIndex) % Suspects.Num()].ActorId;
}

void AHydeHUD::DrawRoundedPill(float X, float Y, float W, float H, float Radius, const FLinearColor& Fill, const FLinearColor& Border)
{
    const float R = FMath::Clamp(Radius, 0.0f, FMath::Min(W, H) * 0.48f);
    // Smooth horizontal scanline slices forming crisp anti-aliased rounded corners
    const int32 Steps = FMath::Max(1, FMath::RoundToInt(R));
    if (H > 2.0f * R)
    {
        DrawRect(Fill, X, Y + R, W, H - 2.0f * R);
    }
    for (int32 i = 0; i < Steps; ++i)
    {
        const float dy = R - (static_cast<float>(i) + 0.5f);
        const float inset = R - FMath::Sqrt(FMath::Max(0.0f, R * R - dy * dy));
        DrawRect(Fill, X + inset, Y + static_cast<float>(i), W - 2.0f * inset, 1.25f);
        DrawRect(Fill, X + inset, Y + H - 1.0f - static_cast<float>(i), W - 2.0f * inset, 1.25f);
    }
    if (Border.A > 0.01f)
    {
        DrawLine(X + R, Y, X + W - R, Y, Border, 1.0f);
        DrawLine(X + R, Y + H, X + W - R, Y + H, Border, 1.0f);
        DrawLine(X, Y + R, X, Y + H - R, Border, 1.0f);
        DrawLine(X + W, Y + R, X + W, Y + H - R, Border, 1.0f);
    }
}

void AHydeHUD::DrawGlassCard(float X, float Y, float W, float H, float Radius, const FLinearColor& Fill, const FLinearColor& AccentBorder)
{
    DrawRoundedPill(X, Y, W, H, Radius, Fill, FLinearColor(AccentBorder.R * 0.55f, AccentBorder.G * 0.55f, AccentBorder.B * 0.55f, 0.34f));
    // Crisp top specular glass bevel edge (clean modern frosted obsidian — zero chunky retro brackets!)
    DrawLine(X + Radius, Y + 1.0f, X + W - Radius, Y + 1.0f, FLinearColor(0.92f, 0.96f, 1.0f, 0.22f), 1.0f);
}

void AHydeHUD::DrawCircleFilled(float CX, float CY, float Radius, const FLinearColor& Fill)
{
    if (Radius <= 0.5f || Fill.A <= 0.005f) return;
    const int32 Steps = FMath::Max(2, FMath::CeilToInt(Radius));
    for (int32 i = 0; i < Steps; ++i)
    {
        const float dy = static_cast<float>(i) + 0.5f;
        if (dy >= Radius) break;
        const float HalfW = FMath::Sqrt(FMath::Max(0.0f, Radius * Radius - dy * dy));
        DrawRect(Fill, CX - HalfW, CY - dy - 0.5f, HalfW * 2.0f, 1.35f);
        DrawRect(Fill, CX - HalfW, CY + dy - 0.5f, HalfW * 2.0f, 1.35f);
    }
}

void AHydeHUD::DrawCircleOutline(float CX, float CY, float Radius, const FLinearColor& Color, float Thickness, int32 Segs)
{
    if (Radius <= 0.5f || Color.A <= 0.005f) return;
    const int32 N = FMath::Max(12, Segs);
    for (int32 s = 0; s < N; ++s)
    {
        const float A0 = (2.0f * PI * s) / N;
        const float A1 = (2.0f * PI * (s + 1)) / N;
        DrawLine(CX + FMath::Cos(A0) * Radius, CY + FMath::Sin(A0) * Radius,
                 CX + FMath::Cos(A1) * Radius, CY + FMath::Sin(A1) * Radius, Color, Thickness);
    }
}

void AHydeHUD::DrawClippedRadarSegment(float CX, float CY, float MaxR, const FVector2D& A, const FVector2D& B, const FLinearColor& Color, float Thickness)
{
    const FVector2D Center(CX, CY);
    FVector2D P0 = A - Center;
    FVector2D P1 = B - Center;
    const float R2 = MaxR * MaxR;
    if (P0.SizeSquared() <= R2 && P1.SizeSquared() <= R2)
    {
        DrawLine(A.X, A.Y, B.X, B.Y, Color, Thickness);
        return;
    }
    const FVector2D D = P1 - P0;
    const float a = D.SizeSquared();
    if (a < 1e-4f) return;
    const float b = 2.0f * FVector2D::DotProduct(P0, D);
    const float c = P0.SizeSquared() - R2;
    const float Disc = b * b - 4.0f * a * c;
    if (Disc <= 0.0f) return;
    const float Sq = FMath::Sqrt(Disc);
    const float T0 = FMath::Clamp((-b - Sq) / (2.0f * a), 0.0f, 1.0f);
    const float T1 = FMath::Clamp((-b + Sq) / (2.0f * a), 0.0f, 1.0f);
    if (T1 <= T0 + 0.001f) return;
    const FVector2D C0 = Center + P0 + D * T0;
    const FVector2D C1 = Center + P0 + D * T1;
    DrawLine(C0.X, C0.Y, C1.X, C1.Y, Color, Thickness);
}

void AHydeHUD::DrawKeycapChip(float X, float Y, float H, const FString& KeyGlyph, const FString& ActionText, const FLinearColor& BadgeColor, float Scale, float& OutWidth)
{
    UFont* SmallFont = GEngine->GetSmallFont();
    float KeyW = 0.0f, KeyH = 0.0f;
    float ActW = 0.0f, ActH = 0.0f;
    const float KeyScale = 0.78f * Scale;
    const float ActScale = 0.86f * Scale;
    Canvas->TextSize(SmallFont, KeyGlyph, KeyW, KeyH, KeyScale, KeyScale);
    Canvas->TextSize(SmallFont, ActionText, ActW, ActH, ActScale, ActScale);

    const float BadgeH = H - 8.0f * Scale;
    const float BadgeW = FMath::Max(BadgeH, KeyW + 10.0f * Scale);
    const float TotalW = 6.0f * Scale + BadgeW + 8.0f * Scale + ActW + 12.0f * Scale;
    OutWidth = TotalW;

    DrawRoundedPill(X, Y, TotalW, H, H * 0.48f,
                    FLinearColor(0.032f, 0.048f, 0.072f, 0.78f),
                    FLinearColor(0.68f, 0.78f, 0.90f, 0.22f));
    DrawLine(X + H * 0.48f, Y + 1.0f, X + TotalW - H * 0.48f, Y + 1.0f, FLinearColor(0.92f, 0.96f, 1.0f, 0.16f), 1.0f);

    const float BX = X + 5.0f * Scale;
    const float BY = Y + 4.0f * Scale;
    DrawRoundedPill(BX, BY, BadgeW, BadgeH, BadgeH * 0.48f,
                    FLinearColor(BadgeColor.R * 0.28f, BadgeColor.G * 0.28f, BadgeColor.B * 0.28f, 0.94f),
                    FLinearColor(BadgeColor.R, BadgeColor.G, BadgeColor.B, 0.82f));
    DrawShadowText(KeyGlyph, FLinearColor(0.98f, 0.99f, 1.0f, 1.0f),
                   BX + (BadgeW - KeyW) * 0.5f, BY + (BadgeH - KeyH) * 0.5f - 1.0f * Scale, SmallFont, KeyScale);
    DrawShadowText(ActionText, FLinearColor(0.92f, 0.95f, 0.98f, 0.96f),
                   BX + BadgeW + 8.0f * Scale, Y + (H - ActH) * 0.5f - 1.0f * Scale, SmallFont, ActScale);
}

void AHydeHUD::DrawWeaponVectorIcon(int32 MethodIndex, float CX, float CY, float Scale, const FLinearColor& Color)
{
    const float S = 9.0f * Scale;
    switch (MethodIndex)
    {
        case 0: // BareHandsSubdue - twin grip brackets
            DrawLine(CX - S, CY - S * 0.5f, CX - S * 0.3f, CY - S * 0.5f, Color, 2.0f);
            DrawLine(CX - S, CY - S * 0.5f, CX - S, CY + S * 0.5f, Color, 2.0f);
            DrawLine(CX + S, CY - S * 0.5f, CX + S * 0.3f, CY - S * 0.5f, Color, 2.0f);
            DrawLine(CX + S, CY - S * 0.5f, CX + S, CY + S * 0.5f, Color, 2.0f);
            break;
        case 1: // GarroteWire - twin spools + taut wire
            DrawRect(Color, CX - S, CY - S * 0.45f, 3.0f * Scale, 8.0f * Scale);
            DrawRect(Color, CX + S - 3.0f * Scale, CY - S * 0.45f, 3.0f * Scale, 8.0f * Scale);
            DrawLine(CX - S + 2.0f, CY, CX + S - 2.0f, CY, Color, 1.4f);
            break;
        case 2: // HeavyBlunt - diagonal iron lead pipe + elbow
            DrawLine(CX - S, CY + S * 0.6f, CX + S * 0.8f, CY - S * 0.6f, Color, 3.2f);
            DrawLine(CX + S * 0.6f, CY - S * 0.7f, CX + S, CY - S * 0.25f, Color, 2.4f);
            break;
        case 3: // CombatBlade - sleek chef knife silhouette
            DrawLine(CX - S, CY + S * 0.4f, CX - S * 0.2f, CY + S * 0.1f, Color, 3.0f);
            DrawLine(CX - S * 0.2f, CY + S * 0.1f, CX + S, CY - S * 0.55f, Color, 2.4f);
            DrawLine(CX - S * 0.1f, CY + S * 0.35f, CX + S, CY - S * 0.55f, Color, 1.5f);
            break;
        case 4: // PoisonVial - lab flask
            DrawLine(CX - S * 0.3f, CY - S * 0.7f, CX + S * 0.3f, CY - S * 0.7f, Color, 2.0f);
            DrawLine(CX - S * 0.25f, CY - S * 0.7f, CX - S * 0.6f, CY + S * 0.65f, Color, 1.8f);
            DrawLine(CX + S * 0.25f, CY - S * 0.7f, CX + S * 0.6f, CY + S * 0.65f, Color, 1.8f);
            DrawLine(CX - S * 0.6f, CY + S * 0.65f, CX + S * 0.6f, CY + S * 0.65f, Color, 2.2f);
            break;
        case 5: // SuppressedPistol - sleek blued slide + extended cylindrical suppressor + grip!
        default:
            DrawLine(CX - S * 0.85f, CY - S * 0.22f, CX + S * 0.25f, CY - S * 0.22f, Color, 3.0f);
            DrawLine(CX + S * 0.25f, CY - S * 0.22f, CX + S * 1.15f, CY - S * 0.22f, Color, 2.2f);
            DrawLine(CX - S * 0.62f, CY - S * 0.15f, CX - S * 0.80f, CY + S * 0.65f, Color, 3.0f);
            break;
    }
}

void AHydeHUD::DrawShadowText(const FString& Text, const FLinearColor& Color, float X, float Y, UFont* Font, float FontScale)
{
    DrawText(Text, FLinearColor(0.01f, 0.015f, 0.02f, 0.78f), X + 1.5f, Y + 1.5f, Font, FontScale);
    DrawText(Text, Color, X, Y, Font, FontScale);
}

void AHydeHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GEngine)
    {
        return;
    }
    UGameInstance* GI = GetGameInstance();
    UHydeSimSubsystem* Sim = GI ? GI->GetSubsystem<UHydeSimSubsystem>() : nullptr;
    if (!Sim)
    {
        return;
    }

    const float Scale = FMath::Clamp(Canvas->SizeY / 900.0f, 0.80f, 1.6f);
    const bool bDet = (Sim->GetCurrentRole() == EHydePlayerRole::Detective);
    static const FString CaptureModeCheck = FPlatformMisc::GetEnvironmentVariable(TEXT("HYDE_AUTO_CAPTURE_MODE"));
    const bool bHideHUDForStill = CaptureModeCheck.EndsWith(TEXT("_still"), ESearchCase::IgnoreCase)
                               || CaptureModeCheck.StartsWith(TEXT("map_aerial_"), ESearchCase::IgnoreCase);
    static int32 FrameCounter = 0;

    if (!bHideHUDForStill)
    {
        APlayerController* HudPC = GetOwningPlayerController();
        AHydeCharacter* HudChar = HudPC ? Cast<AHydeCharacter>(HudPC->GetPawn()) : nullptr;
        const bool bMindsEyeOpen = (HudChar && HudChar->IsMindsEyeActive());
        const bool bInChat = (HudChar && HudChar->IsInConversation());

        DrawHydeAtmosphereOverlay(Scale);
        DrawListeningOverlay(Scale);
        DrawMindsEyeOverlay(Sim, Scale);
        DrawForensicToolsOverlay(Sim, Scale);
        DrawBelfryReconOverlay(Scale);
        if (!bInChat)
        {
            DrawWorldSpeechCallouts(Scale);
        }
        DrawStatusPanel(Sim, Scale);
        // Show the stunning circular tactical radar in BOTH Hyde & Detective modes (auto-hides during Mind's Eye telemetry card!)
        if (!bMindsEyeOpen && OverlayMode == EHydeOverlayMode::None)
        {
            DrawMinimap(Sim, Scale);
        }
        // Sleek minimal bottom-left micro-dock adapts cleanly between Hyde Triad & Detective Forensic Kit (hides in dialogue!)
        if (!bInChat && OverlayMode == EHydeOverlayMode::None)
        {
            DrawHydeTriadPanel(Scale);
        }
        DrawVehicleTelemetry(Scale);
        DrawConversationPanel(Scale);
        DrawActionPrompts(Sim, Scale);
        DrawConsequenceBanner(Sim, Scale);
    }

    if (OverlayMode == EHydeOverlayMode::Corkboard)
    {
        DrawCorkboardOverlay(Sim, Scale);
    }
    else if (OverlayMode == EHydeOverlayMode::Ledger)
    {
        DrawLedgerOverlay(Sim, Scale);
    }
    else if (OverlayMode == EHydeOverlayMode::CaseMenu)
    {
        DrawCaseMenuOverlay(Sim, Scale);
    }
    else if (OverlayMode == EHydeOverlayMode::WorldMap)
    {
        DrawWorldMapOverlay(Sim, Scale);
    }
    else if (OverlayMode == EHydeOverlayMode::WarrantForm)
    {
        DrawWarrantFormOverlay(Sim, Scale);
    }

    // Automated live-gameplay capture & Metal FPS telemetry profiler!
    static const FString CaptureOut = FPlatformMisc::GetEnvironmentVariable(TEXT("HYDE_AUTO_CAPTURE_PATH"));
    static const FString CaptureMode = FPlatformMisc::GetEnvironmentVariable(TEXT("HYDE_AUTO_CAPTURE_MODE"));
    static const FString PerfLogOut = FPlatformMisc::GetEnvironmentVariable(TEXT("HYDE_PERF_LOG_PATH"));
    static TArray<double> PerfSamplesMs;
    static double LastPerfWallSec = 0.0;
    if (!PerfLogOut.IsEmpty())
    {
        const double NowWall = FPlatformTime::Seconds();
        if (LastPerfWallSec > 0.0 && FrameCounter >= 80 && FrameCounter <= 200)
        {
            const double DtMs = (NowWall - LastPerfWallSec) * 1000.0;
            if (DtMs > 1.0 && DtMs < 250.0) PerfSamplesMs.Add(DtMs);
        }
        LastPerfWallSec = NowWall;
        if (FrameCounter == 205 && PerfSamplesMs.Num() > 0)
        {
            PerfSamplesMs.Sort();
            double SumMs = 0.0;
            for (double v : PerfSamplesMs) SumMs += v;
            const double AvgMs = SumMs / static_cast<double>(PerfSamplesMs.Num());
            const double P95Ms = PerfSamplesMs[FMath::Clamp(static_cast<int32>(PerfSamplesMs.Num() * 0.95), 0, PerfSamplesMs.Num() - 1)];
            const double MaxMs = PerfSamplesMs.Last();
            const double AvgFps = 1000.0 / FMath::Max(0.1, AvgMs);
            const double MinFps = 1000.0 / FMath::Max(0.1, MaxMs);
            const FString Json = FString::Printf(
                TEXT("{\"mode\":\"%s\",\"res\":\"%dx%d\",\"samples\":%d,\"avg_fps\":%.1f,\"min_fps\":%.1f,\"avg_ms\":%.2f,\"p95_ms\":%.2f}\n"),
                *CaptureMode, Canvas->SizeX, Canvas->SizeY, PerfSamplesMs.Num(), AvgFps, MinFps, AvgMs, P95Ms);
            FFileHelper::SaveStringToFile(Json, *PerfLogOut);
        }
    }
    if (!CaptureOut.IsEmpty())
    {
        static bool bRequested = false;
        static bool bSetupDone = false;
        ++FrameCounter;

        // Suppress all UE editor/debug screen warnings ("Preparing Shaders", "Reflection Captures", etc.)
        if (FrameCounter == 1 && GetWorld())
        {
            GEngine->Exec(GetWorld(), TEXT("DISABLEALLSCREENMESSAGES"));
        }

        const bool bDetMode = CaptureMode.StartsWith(TEXT("detective"), ESearchCase::IgnoreCase)
                           || CaptureMode.Equals(TEXT("corkboard"), ESearchCase::IgnoreCase)
                           || CaptureMode.Equals(TEXT("v32_minds_eye_replay"), ESearchCase::IgnoreCase);
        if (!bSetupDone && FrameCounter == 5)
        {
            bSetupDone = true;
            if (bDetMode)
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Char->ApplyRoleWardrobe(true);
                        Char->SetActorHiddenInGame(true);
                    }
                    // Snap view target to the placed Sal's Diner Ashgrove Alley Detective camera!
                    if (UWorld* W = GetWorld())
                    {
                        for (TActorIterator<ACameraActor> It(W); It; ++It)
                        {
                            if (GetHydeActorTag(*It).Contains(TEXT("Cam_02_DetectiveArtMatch")) || It->GetName().Contains(TEXT("Cam_02_DetectiveArtMatch")))
                            {
                                PC->SetViewTarget(*It);
                                break;
                            }
                        }
                    }
                }
                if (CaptureMode.Equals(TEXT("corkboard"), ESearchCase::IgnoreCase))
                {
                    OverlayMode = EHydeOverlayMode::Corkboard;
                }
                else if (CaptureMode.Equals(TEXT("v32_minds_eye_replay"), ESearchCase::IgnoreCase))
                {
                    if (APlayerController* PC = GetOwningPlayerController())
                    {
                        if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                        {
                            if (!Char->IsMindsEyeActive()) Char->ToggleMindsEyeReplay();
                        }
                    }
                    ShowToast(TEXT("MIND'S EYE 3D REPLAY [Y] — 4 Causal DAG Nodes · Blood Oxidation 42s Fresh Scarlet · Suspect Mass 118 kg"), 10.0f);
                }
            }
            else if (CaptureMode.Equals(TEXT("v32_interrogation_coercion"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 4, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetActorLocationAndRotation(FVector(1220.0, -305.0, 92.0), FRotator(0.0f, -28.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-4.5f, -24.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (It->GetNpcDisplayName().Contains(TEXT("Priya")))
                                {
                                    It->SetActorLocationAndRotation(FVector(1410.0, -415.0, 18.0), FRotator(0.0f, 152.0f, 0.0f));
                                    Char->StartConversationWith(*It, TEXT("I didn't see anything—please turn that strobe off!"));
                                    // Trigger two coercive rounds so Panic >= 75% shows live False Confession Risk & Morale drop!
                                    Char->ChooseChatOption(3);
                                    Char->ChooseChatOption(3);
                                    break;
                                }
                            }
                        }
                        ShowToast(TEXT("COERCION WARNING — Panic 88% vs Compliance 40%: SYNTHETIC FALSE CONFESSION RISK · Precinct Morale Dropped!"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v32_apex_hyde_alchemy_trap"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->UnlockAndEquipKillMethod(EHydeKillMethod::CombatBlade);
                        Char->SetHydePersonaMode(EHydePersonaMode::Rage);
                        Sim->AdjustSerum(88.0f);
                        Sim->ArmOrTriggerIndustrialTrap(4, true);
                        Char->SetActorLocationAndRotation(FVector(1440.0, -215.0, 90.0), FRotator(0.0f, 11.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-8.5f, 11.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeWorldDirector> It(W); It; ++It)
                            {
                                It->Activate480VSparkArcAt(FVector(1890.0, -35.0, 12.0), 15.0f);
                            }
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1")))
                                {
                                    It->SetActorLocation(FVector(1815.0, -75.0, 2.0));
                                    It->TriggerDownedState(FVector(0.25f, 0.96f, 0.0f), true, 0.95f);
                                    It->SetBloodOxidationAgeSeconds(38.0f);
                                }
                                else if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_2")))
                                {
                                    It->SetActorLocation(FVector(2160.0, -35.0, 2.0));
                                    It->TriggerWitnessAlarm(FVector(1815.0, -75.0, 2.0), true);
                                }
                            }
                        }
                        ShowToast(TEXT("APEX HYDE (118 KG · 215 BPM) — 480V Rain Puddle Arc · Fresh Scarlet Blood Oxidizing (38s)"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v32_storm_wildlife_physics"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetActorLocationAndRotation(FVector(420.0, -245.0, 92.0), FRotator(0.0f, 4.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-5.0f, 4.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            // Trigger coastal storm sheet lightning + shatter foreground glass bottle into physical micro-debris + startle harbor birds!
                            for (TActorIterator<AHydeWorldDirector> It(W); It; ++It)
                            {
                                It->TriggerStormLightningFlash(2.4f);
                            }
                            FActorSpawnParameters SP;
                            SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                            if (AHydePhysicsPropActor* Bottle = W->SpawnActor<AHydePhysicsPropActor>(AHydePhysicsPropActor::StaticClass(), FVector(810.0, -490.0, 14.0), FRotator::ZeroRotator, SP))
                            {
                                Bottle->ConfigureProp(EHydePropKind::GlassBottle, TEXT("Green Glass Wine Bottle"));
                                Bottle->ShatterIntoDebris(FVector(810.0, -490.0, 2.0));
                            }
                            // Place Brooklyn Harbor Pigeons naturally on the wet sidewalk gutter & stone plinth steps (NEVER middle of active traffic lane!)
                            static const FVector PigeonSpots[4] = {
                                FVector(910.0, -565.0, 18.0),
                                FVector(965.0, -615.0, 18.0),
                                FVector(1035.0, -585.0, 18.0),
                                FVector(1105.0, -630.0, 18.0)
                            };
                            for (int32 b = 0; b < 4; ++b)
                            {
                                if (AHydeAnimalActor* Bird = W->SpawnActor<AHydeAnimalActor>(AHydeAnimalActor::StaticClass(), PigeonSpots[b], FRotator(0.0f, -25.0f + b * 22.0f, 0.0f), SP))
                                {
                                    Bird->ConfigureAnimal(EHydeAnimalSpecies::HarborBird, 240.0f);
                                    if (b >= 2)
                                    {
                                        Bird->StartleIntoFlight(FVector(810.0, -490.0, 14.0));
                                    }
                                }
                            }
                        }
                        ShowToast(TEXT("COASTAL STORM PHYSICS — Sheet Lightning · Shattered Glass Micro-Debris Logged · Harbor Flock Startled"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v33_closeup_grab_hands"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Power);
                        Char->SetActorLocationAndRotation(FVector(780.0, -345.0, 92.0), FRotator(0.0f, -22.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        // Tight dramatic 3/4 side-profile angle showcasing clavicle, elbow, forearm supination, opposing thumb & graduated fingers gripping 2K Crowbar + 2K Photogrammetry Props on steps!
                        PC->SetControlRotation(FRotator(-10.0f, -118.0f, 0.0f));
                        Char->CycleCameraZoomPreset(); // Close Hitman Noir zoom!
                        Char->CycleCameraZoomPreset(); // Cycle to Close preset 0!
                        if (UWorld* W = GetWorld())
                        {
                            FActorSpawnParameters SP;
                            SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                            if (AHydePhysicsPropActor* Crowbar = W->SpawnActor<AHydePhysicsPropActor>(AHydePhysicsPropActor::StaticClass(), FVector(800.0, -345.0, 90.0), FRotator::ZeroRotator, SP))
                            {
                                Crowbar->ConfigureProp(EHydePropKind::Crowbar, TEXT("Weathered Steel Crowbar"));
                                Char->ForceHoldPropActor(Crowbar);
                            }
                            // Foreground 2K Photogrammetry Objects arrayed cleanly on wet Corliss stone plinth steps right in frame!
                            auto SpawnShowcaseProp = [&](EHydePropKind K, const TCHAR* N, FVector L, float Yw) {
                                if (AHydePhysicsPropActor* P = W->SpawnActor<AHydePhysicsPropActor>(AHydePhysicsPropActor::StaticClass(), L, FRotator(0.0f, Yw, 0.0f), SP))
                                {
                                    P->ConfigureProp(K, N);
                                    if (UPrimitiveComponent* Prim = Cast<UPrimitiveComponent>(P->GetRootComponent()))
                                    {
                                        Prim->SetSimulatePhysics(false);
                                    }
                                }
                            };
                            SpawnShowcaseProp(EHydePropKind::ForensicExhibit, TEXT("Steel Forensic Toolbox"), FVector(745.0, -495.0, 48.0), 22.0f);
                            SpawnShowcaseProp(EHydePropKind::GlassBottle,     TEXT("2K Wine Bottle"),         FVector(795.0, -478.0, 48.0), -14.0f);
                            SpawnShowcaseProp(EHydePropKind::BoltCutters,     TEXT("Industrial Bolt Cutters"),FVector(835.0, -492.0, 49.0), 38.0f);
                            SpawnShowcaseProp(EHydePropKind::BleachJug,       TEXT("Bleach Jug"),             FVector(878.0, -482.0, 48.0), -25.0f);
                            SpawnShowcaseProp(EHydePropKind::SlrCamera,       TEXT("35mm Forensic SLR"),      FVector(770.0, -525.0, 66.0), 18.0f);
                            SpawnShowcaseProp(EHydePropKind::Hammer,          TEXT("Cross-Pein Hammer"),      FVector(818.0, -520.0, 66.0), -42.0f);
                        }
                        ShowToast(TEXT("V33 ANATOMICAL HAND GRIP & 2K PHOTOGRAMMETRY PROPS — Opposing Thumb + Graduated Finger Wrap + Forearm Twist"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v33_twohand_carry_reach"), ESearchCase::IgnoreCase) ||
                     CaptureMode.Equals(TEXT("v34_suitcase_jerrycan"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Power);
                        Char->SetActorLocationAndRotation(FVector(960.0, -280.0, 92.0), FRotator(0.0f, 18.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-8.0f, -62.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            FActorSpawnParameters SP;
                            SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                            if (AHydePhysicsPropActor* Can = W->SpawnActor<AHydePhysicsPropActor>(AHydePhysicsPropActor::StaticClass(), FVector(980.0, -280.0, 90.0), FRotator::ZeroRotator, SP))
                            {
                                Can->ConfigureProp(EHydePropKind::DieselJerrycan, TEXT("Steel Diesel Jerrycan (TRAP-05)"));
                                Char->ForceHoldPropActor(Can);
                            }
                        }
                        ShowToast(TEXT("TOP-HANDLE CARRY — Opposing Thumb & Fingers Gripping 2K Steel Diesel Jerrycan · Zero Clipping"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v34_city_waterfront"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Waterfront Piers  ·  Cutter's Row"));
                        Char->SetActorLocationAndRotation(FVector(10080.0, -230.0, 92.0), FRotator(0.0f, 5.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-5.5f, 5.0f, 0.0f));
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v34_city_crossroads_park"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Ashgrove Blvd  ·  Ravenhill Park"));
                        Char->SetActorLocationAndRotation(FVector(3420.0, -340.0, 92.0), FRotator(0.0f, -26.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-4.5f, -26.0f, 0.0f));
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v35_takedown_garrote"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        // Open well-lit Corliss sidewalk stretch framed from front-right 3/4 noir angle showing BOTH faces & taut brass-spooled garrote wire!
                        Char->SetActorLocationAndRotation(FVector(1040.0, -560.0, 106.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-6.5f, 142.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1")))
                                {
                                    It->SetActorLocationAndRotation(FVector(1086.0, -554.0, 18.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                    Char->ForcePreviewTakedownPose(*It, EHydeKillMethod::GarroteWire, 0.52f);
                                    break;
                                }
                            }
                        }
                        ShowToast(TEXT("SYNCHRONIZED GARROTE TAKEDOWN — Taut Piano Wire Locked Across Throat · Near-Zero Blood Trace"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v35_takedown_blade"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Rage);
                        Char->SetActorLocationAndRotation(FVector(1040.0, -560.0, 106.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-6.5f, 132.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1")))
                                {
                                    It->SetActorLocationAndRotation(FVector(1088.0, -553.0, 18.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                    Char->ForcePreviewTakedownPose(*It, EHydeKillMethod::CombatBlade, 0.58f);
                                    break;
                                }
                            }
                        }
                        ShowToast(TEXT("SYNCHRONIZED BLADE EXECUTION — Left-Hand Jaw Clamp + 2K Steel Knife Arterial Thrust"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v35_pistol_ballistics"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->UnlockAndEquipKillMethod(EHydeKillMethod::SuppressedPistol);
                        Char->SetActorLocationAndRotation(FVector(1360.0, -245.0, 92.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-7.5f, -38.0f, 0.0f));
                        Char->SpawnSpentShellCasingAt(FVector(1360.0, -245.0, 92.0), FVector(0.15, 0.98, 0.0));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1")))
                                {
                                    It->SetActorLocation(FVector(1980.0, -160.0, 2.0));
                                    It->FinishSynchronizedTakedown(FVector(0.98, 0.14, 0.0), true, 0.85f,
                                        TEXT("Subsonic .380 Thoracic Entry Wound"), TEXT("Suppressed .380 ACP · Spent Brass"),
                                        72.0f, true, FVector(1390.0, -240.0, 142.0));
                                    break;
                                }
                            }
                        }
                        ShowToast(TEXT("SUPPRESSED .380 NOIR SIDEARM — Two-Hand Weaver Aim · Spent Brass Casing & Ballistic Vector Logged"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v35_detective_camera_forensics"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetActiveDetectiveTool(EHydeDetectiveTool::ForensicCamera35mm);
                        Char->SetActorLocationAndRotation(FVector(1540.0, -290.0, 92.0), FRotator(0.0f, 16.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-10.5f, 16.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1")))
                                {
                                    It->SetActorLocation(FVector(1890.0, -185.0, 2.0));
                                    It->FinishSynchronizedTakedown(FVector(0.92, 0.35, 0.0), true, 1.05f,
                                        TEXT("Deep Carotid Arterial Laceration"), TEXT("18cm Forged Steel Blade"),
                                        118.0f, false, FVector(1650.0, -245.0, 146.0));
                                    break;
                                }
                            }
                        }
                        Char->TryDetectiveScanOrExposePlant(); // Logs Exhibit #01, places yellow Evidence Tent, activates Viewfinder & Autopsy Card!
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v35_detective_laser_ballistics"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetActiveDetectiveTool(EHydeDetectiveTool::TrajectoryLaser);
                        // Stand on left side of Corliss Ave looking diagonally across the glowing 3D ballistic laser -> victim + Evidence Tents 01 & 02!
                        Char->SetActorLocationAndRotation(FVector(1360.0, -455.0, 92.0), FRotator(0.0f, 34.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-10.0f, 24.0f, 0.0f));
                        Char->SpawnSpentShellCasingAt(FVector(1635.0, -295.0, 92.0), FVector(0.0, 0.0, 0.0));
                        Char->SpawnEvidenceTentAt(FVector(1665.0, -280.0, 2.0), 1);
                        Char->SpawnEvidenceTentAt(FVector(2040.0,  20.0, 2.0), 2);
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1")))
                                {
                                    It->SetActorLocation(FVector(2015.0, 55.0, 2.0));
                                    It->FinishSynchronizedTakedown(FVector(0.86, 0.50, 0.0), true, 0.95f,
                                        TEXT("Subsonic .380 Thoracic Entry Wound"), TEXT("Suppressed .380 ACP · Spent Brass"),
                                        72.0f, true, FVector(1635.0, -295.0, 148.0));
                                    break;
                                }
                            }
                        }
                        Char->TryDetectiveScanOrExposePlant(); // Projects diagonal 3D Ballistic Laser + Full Autopsy Card!
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v35_living_npcs_precinct"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Ashgrove Precinct 76  ·  East Blvd"));
                        Char->SetActorLocationAndRotation(FVector(3860.0, 2420.0, 92.0), FRotator(0.0f, 84.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-4.5f, 84.0f, 0.0f));
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v35_corkboard_noir"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (UWorld* W = GetWorld())
                    {
                        for (TActorIterator<ACameraActor> It(W); It; ++It)
                        {
                            if (GetHydeActorTag(*It).Contains(TEXT("Cam_02_DetectiveArtMatch")))
                            {
                                PC->SetViewTarget(*It);
                                break;
                            }
                        }
                    }
                }
                OverlayMode = EHydeOverlayMode::Corkboard;
            }
            else if (CaptureMode.Equals(TEXT("v36_hostage_standoff"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Power);
                        // Position on clear open wet Corliss curb lane facing +162° so camera (+24°) has zero sidewalk photobombers & frames Hero, hostage, .380 & wet brick avenue!
                        Char->SetActorLocationAndRotation(FVector(2040.0, -210.0, 92.0), FRotator(0.0f, 162.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-6.0f, 24.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1")))
                                {
                                    It->SetActorLocationAndRotation(FVector(2002.0, -198.0, 2.0), FRotator(0.0f, 162.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                }
                                else if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_2")))
                                {
                                    It->SetActorLocationAndRotation(FVector(2440.0, -90.0, 2.0), FRotator(0.0f, -150.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                }
                            }
                        }
                        ShowToast(Char->TryToggleHostageShield(), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v36_detective_llogic_forgery"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetActiveDetectiveTool(EHydeDetectiveTool::DNASwabKit);
                        Char->SetActorLocationAndRotation(FVector(1540.0, -340.0, 92.0), FRotator(0.0f, 22.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-12.0f, 12.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            FActorSpawnParameters SP;
                            SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                            const FVector PlantPos(1685.0, -280.0, 12.0);
                            if (AHydePhysicsPropActor* Forged = W->SpawnActor<AHydePhysicsPropActor>(AHydePhysicsPropActor::StaticClass(), PlantPos, FRotator(0.0f, 35.0f, 0.0f), SP))
                            {
                                Forged->ConfigureProp(EHydePropKind::BurnerPhone, TEXT("Burner Phone (Dry Screen)"));
                                Forged->PlantAtLocation(PlantPos, TEXT("Marcus Vance"));
                                Forged->SetActorScale3D(FVector(1.55f));
                            }
                            Char->SpawnEvidenceTentAt(FVector(1725.0, -255.0, 2.0), 1);
                        }
                        Char->ToggleSneakState(); // Kneel/crouch into authentic forensic inspection posture!
                        ShowToast(Char->TryDetectiveScanOrExposePlant(), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v36_street_interrogation"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        // Crisp classic Over-the-Shoulder Two-Shot: Hero on left foreground, Elena Kovac facing camera cleanly center-right above dialogue box!
                        Char->SetActorLocationAndRotation(FVector(1220.0, -520.0, 106.0), FRotator(0.0f, 14.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-5.0f, 10.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_2")))
                                {
                                    It->SetActorLocationAndRotation(FVector(1430.0, -405.0, 18.0), FRotator(0.0f, -155.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                    Char->StartConversationWith(*It, It->RespondToChatChoice(1, false, false));
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v37_interior_precinct_76"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Ashgrove Precinct 76  ·  Interior Lobby"));
                        // Stand 340cm clear of South Wall so 3P camera frames entire Lobby: Duty Desk, Interrogation Suite & Evidence Vault!
                        Char->SetActorLocationAndRotation(FVector(4060.0, 6610.0, 106.0), FRotator(0.0f, 82.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-6.0f, 82.0f, 0.0f));
                        ShowToast(TEXT("ASHGROVE PRECINCT 76TH INTERIOR — Reception Desk · Evidence Vault Heist · Noir Interrogation Room"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v37_interior_alchemy_lab"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Power);
                        Char->SetCurrentLocationLabel(TEXT("Corliss College Hall  ·  Alchemy Lab"));
                        Char->SetActorLocationAndRotation(FVector(1430.0, -5940.0, 106.0), FRotator(0.0f, -124.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-6.0f, -124.0f, 0.0f));
                        ShowToast(TEXT("CORLISS CHEMISTRY & ALCHEMY LAB — Synthesize CHEM-01..06 Serums · Cut CCTV Breaker · Swap Disguise"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v37_interior_sals_diner"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Sal's Diner  ·  Interior"));
                        // Stand on Sal's Diner customer aisle with generous south clearance framing booths, espresso/pie dome & Sal Moretti!
                        Char->SetActorLocationAndRotation(FVector(5295.0, -22735.0, 134.0), FRotator(0.0f, 78.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-5.5f, 78.0f, 0.0f));
                        ShowToast(TEXT("SAL'S DINER INTERIOR — Spike Coffee Pot · Grab Chef Knife · Interrogate Sal Moretti"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v38_cruiser_pursuit_chase"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UWorld* W = GetWorld())
                        {
                            AHydeVehicleActor* PlayerCar = nullptr;
                            TArray<AHydeVehicleActor*> Cruisers;
                            for (TActorIterator<AHydeVehicleActor> It(W); It; ++It)
                            {
                                if (It->IsPoliceVehicle()) Cruisers.Add(*It);
                                else if (!PlayerCar && It->VehicleStyle == EHydeVehicleStyle::NoirSedanCharcoal) PlayerCar = *It;
                            }
                            if (PlayerCar)
                            {
                                PlayerCar->SetActorLocationAndRotation(FVector(1580.0, 145.0, 1.5), FRotator(0.0f, 4.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                PlayerCar->StashBodyInTrunk(TEXT("Marcus Vance"));
                                Char->EnterVehicleActor(PlayerCar);
                                PlayerCar->ForcePreviewSpeedMPH(46.0f);
                                Char->SetCurrentLocationLabel(TEXT("Corliss Avenue  ·  Police Pursuit"));
                                PC->SetControlRotation(FRotator(-10.0f, 162.0f, 0.0f)); // Dramatic front-3/4 chase view looking back past Charcoal Coupe into twin blazing PD interceptors!
                            }
                            if (Cruisers.Num() >= 1)
                            {
                                Cruisers[0]->SetActorLocationAndRotation(FVector(1030.0, 215.0, 1.5), FRotator(0.0f, 6.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                Cruisers[0]->SetPursuitActive(true, 165.0f);
                                Cruisers[0]->ForcePreviewSpeedMPH(49.0f);
                            }
                            if (Cruisers.Num() >= 2)
                            {
                                Cruisers[1]->SetActorLocationAndRotation(FVector(760.0, -185.0, 1.5), FRotator(0.0f, -5.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                Cruisers[1]->SetPursuitActive(true, -235.0f);
                                Cruisers[1]->ForcePreviewSpeedMPH(51.0f);
                            }
                            ShowToast(TEXT("ASHGROVE PD PURSUIT — Escaping in Charcoal Coupe w/ Concealed Trunk Target · Break Line of Sight!"), 10.0f);
                        }
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v38_cockpit_rain_wiper"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeVehicleActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_PatrolCruiser_Hero")))
                                {
                                    It->SetActorLocationAndRotation(FVector(1320.0, 165.0, 1.5), FRotator(0.0f, 2.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                    It->ConfigureVehicle(It->VehicleStyle, true, true);
                                    Char->EnterVehicleActor(*It);
                                    Char->ToggleVehicleCamera(); // First-Person Rainy Windshield Cockpit Cam!
                                    It->ForcePreviewSpeedMPH(42.0f);
                                    Char->SetCurrentLocationLabel(TEXT("Corliss Avenue  ·  Interceptor Cockpit"));
                                    ShowToast(TEXT("FIRST-PERSON INTERCEPTOR COCKPIT — Wipers Sweeping · [V] Chase Cam · [H] Sirens · [E] Exit"), 10.0f);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v38_trunk_body_conceal"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Power);
                        if (UWorld* W = GetWorld())
                        {
                            AHydeVehicleActor* Coupe = nullptr;
                            for (TActorIterator<AHydeVehicleActor> It(W); It; ++It)
                            {
                                if (It->VehicleStyle == EHydeVehicleStyle::NoirSedanCharcoal) { Coupe = *It; break; }
                            }
                            if (Coupe)
                            {
                                Coupe->SetActorLocationAndRotation(FVector(1680.0, -185.0, 1.5), FRotator(0.0f, 6.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                            }
                            Char->SetActorLocationAndRotation(FVector(1380.0, -210.0, 92.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                            PC->SetControlRotation(FRotator(-8.0f, -24.0f, 0.0f));
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1")))
                                {
                                    It->SetActorLocationAndRotation(FVector(1435.0, -205.0, 2.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                    It->FinishSynchronizedTakedown(FVector(1.0, 0.0, 0.0), true, 0.45f,
                                        TEXT("Hyoid Ligature Asphyxiation"), TEXT("0.8mm Piano-Wire Garrote"),
                                        72.0f, false, FVector(1350.0, -210.0, 140.0));
                                    Char->TryPrimaryInteract(); // Picks up downed Marcus Vance right behind the Charcoal Coupe trunk!
                                    break;
                                }
                            }
                        }
                        ShowToast(TEXT("VEHICLE TRUNK CONCEALMENT — Press [A / E] to Stash Victim in Trunk & Drive to Waterfront Harbor!"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v40_detective_uv_footprints"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetActiveDetectiveTool(EHydeDetectiveTool::UVTorch395nm);
                        Char->SetActorLocationAndRotation(FVector(1340.0, -390.0, 92.0), FRotator(0.0f, 18.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-12.0f, 14.0f, 0.0f));
                        Char->SpawnEvidenceTentAt(FVector(1680.0, -275.0, 2.0), 1);
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1")))
                                {
                                    It->SetActorLocation(FVector(1640.0, -310.0, 2.0));
                                    It->FinishSynchronizedTakedown(FVector(0.95, 0.25, 0.0), true, 1.05f,
                                        TEXT("Deep Carotid Arterial Laceration"), TEXT("18cm Forged Steel Blade"),
                                        118.0f, false, FVector(1520.0, -340.0, 140.0));
                                    break;
                                }
                            }
                        }
                        Char->TryDetectiveScanOrExposePlant();
                        ShowToast(TEXT("395NM UV BIO-TRACE — 118 KG Apex Hyde Bootprint Trail Illuminated Across Wet Asphalt!"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v40_precinct_interrogation_room"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetCurrentLocationLabel(TEXT("Ashgrove Precinct 76  ·  Interrogation Room"));
                        // Crisp L.A. Noire Over-The-Shoulder two-shot completely clear of Sergeant's Desk: Detective left foreground, Marcus Reyes unobstructed center-right across bolted steel table with Case Wall Board behind!
                        Char->SetActorLocationAndRotation(FVector(3718.0, 6910.0, 106.0), FRotator(0.0f, 166.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-5.0f, 158.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("PrecinctInt_Detainee_MarcusReyes")))
                                {
                                    It->SetActorLocationAndRotation(FVector(3542.0, 6960.0, 16.0), FRotator(0.0f, -14.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                    Char->StartConversationWith(*It, It->RespondToChatChoice(1, false, false));
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v40_ravenhill_gazebo_deaddrop"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Ravenhill Park  ·  Midnight Gazebo"));
                        Char->SetActorLocationAndRotation(FVector(5375.0, -1615.0, 106.0), FRotator(0.0f, -39.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-1.5f, -39.0f, 0.0f));
                        ShowToast(TEXT("RAVENHILL PARK DEAD-DROP — Informant Arthur Sterling Waiting Under Rain-Soaked Gothic Gazebo"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v41_pier14_harbor_dump"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Power);
                        Char->SetCurrentLocationLabel(TEXT("Redhook Waterfront  ·  Pier 14 Seawall"));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeVehicleActor> It(W); It; ++It)
                            {
                                if (It->VehicleStyle == EHydeVehicleStyle::NoirSedanCharcoal)
                                {
                                    It->SetActorLocationAndRotation(FVector(11695.0, -250.0, 22.0), FRotator(0.0f, 168.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                    It->bHeadlightsOn = true;
                                    break;
                                }
                            }
                        }
                        Char->SetActorLocationAndRotation(FVector(11480.0, -105.0, 114.0), FRotator(0.0f, 14.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-10.5f, 14.0f, 0.0f));
                        Char->TriggerHarborBodyDisposal(TEXT("Marcus Vance"));
                        ShowToast(TEXT("PIER 14 HARBOR DISPOSAL — Weighted Bundle Sunk Off Seawall · Trunk Wiped Clean!"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v41_detective_harbor_sonar"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetActiveDetectiveTool(EHydeDetectiveTool::UVTorch395nm);
                        Char->SetCurrentLocationLabel(TEXT("Redhook Waterfront  ·  Pier 14 Sonar"));
                        Char->SetActorLocationAndRotation(FVector(11520.0, -125.0, 114.0), FRotator(0.0f, 16.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-11.0f, 16.0f, 0.0f));
                        Char->TriggerHarborSonarScan();
                        ShowToast(TEXT("EAST RIVER TIDAL SONAR — Weighted Bundle Locked at 4.8m · Alibi Contradiction Exposed!"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v41_subway_express_escape"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Redhook Ave  ·  Subway Platform"));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeSubwayTrainActor> TIt(W); TIt; ++TIt)
                            {
                                TIt->ForcePlatformBoardingPose();
                            }
                        }
                        Char->SetActorLocationAndRotation(FVector(1420.0, -36060.0, 108.0), FRotator(0.0f, 22.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-2.5f, 22.0f, 0.0f));
                        ShowToast(TEXT("REDHOOK SUBWAY EXPRESS — Board Train to Shake Ashgrove PD Pursuit & Cross to Ashgrove Heights"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v41_corliss_steam_gossip"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Corliss College  ·  Redhook"));
                        Char->BroadcastWorldConsequenceRumor(
                            TEXT("Dockhand saw a charcoal coupe reversing down Pier 14 right after Circuit 1 blew!"),
                            TEXT("Pier 14 tire tread & 21:41 Circuit 1 blackout"));
                        Char->SetActorLocationAndRotation(FVector(1040.0, -295.0, 92.0), FRotator(0.0f, -6.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-4.5f, -6.0f, 0.0f));
                        if (!Char->IsListeningModeActive())
                        {
                            Char->ToggleListeningMode();
                        }
                        ShowToast(TEXT("LIVING REDHOOK GOSSIP NETWORK — Citizens Reacting Live to Your Pier 14 Disposal & Blackout!"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v42_coastal_fog_corliss"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Corliss College  ·  Coastal Fog"));
                        Char->SetActorLocationAndRotation(FVector(1060.0, -310.0, 92.0), FRotator(0.0f, 4.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-3.5f, 4.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeWorldDirector> DIt(W); DIt; ++DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::CoastalFog);
                            }
                        }
                        ShowToast(TEXT("00:15 COASTAL HARBOR FOG — East River Mist Cuts Witness Sightlines (-35%) · Stealth Window Open"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v42_predawn_waterfront"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetCurrentLocationLabel(TEXT("Redhook Waterfront  ·  Pre-Dawn Pier 14"));
                        Char->SetActorLocationAndRotation(FVector(11080.0, -240.0, 114.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-4.0f, 8.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeWorldDirector> DIt(W); DIt; ++DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::PreDawnMist);
                            }
                        }
                        ShowToast(TEXT("04:30 PRE-DAWN TWILIGHT — Storm Cleared Over Manhattan Bridge · Ashgrove PD Morning Shift Sweep"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v42_corkboard_warrant_finale"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetActorLocationAndRotation(FVector(1080.0, -290.0, 92.0), FRotator(0.0f, 6.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-4.0f, 6.0f, 0.0f));
                        Char->TriggerHarborSonarScan();
                        OverlayMode = EHydeOverlayMode::Corkboard;
                        SelectedSuspectIndex = 0;
                        TriggerWarrantOutcome(true, TEXT("ARREST WARRANT ISSUED — ASHGROVE PD UNITS CONVERGING ON CORLISS HALL!"));
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v43_warrant_roadblock_showdown"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetCurrentLocationLabel(TEXT("Corliss College  ·  Warrant Dragnet"));
                        Char->SetActorLocationAndRotation(FVector(1220.0, -40.0, 92.0), FRotator(0.0f, 3.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-4.5f, 3.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::CoastalFog);
                                DIt->ActivateWarrantRoadblock(FVector(1680.0, 0.0, 0.0), TEXT("Marcus Reyes"));
                            }
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1")))
                                {
                                    It->SetActorLocationAndRotation(FVector(1425.0, -10.0, 18.0), FRotator(0.0f, 180.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                    It->SetFacialExpression(2);
                                    break;
                                }
                            }
                        }
                        ShowToast(TEXT("ASHGROVE PD DRAGNET — Tactical Cruiser Roadblock & Aerial Searchlight Locked on Prime Suspect!"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v43_redhook_ledger_broadsheet"), ESearchCase::IgnoreCase))
            {
                Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                Sim->TriggerCorlissBlackout();
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->ApplyRoleWardrobe(true);
                        Char->SetActorLocationAndRotation(FVector(1060.0, -310.0, 92.0), FRotator(0.0f, 4.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-3.5f, 4.0f, 0.0f));
                        Char->TriggerHarborSonarScan();
                        if (UWorld* W = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::CoastalFog);
                                DIt->ActivateWarrantRoadblock(FVector(1680.0, 0.0, 0.0), TEXT("Dean Evangeline Shaw"));
                                DIt->CompleteFieldArrest();
                            }
                        }
                        TriggerWarrantOutcome(true, TEXT("SUSPECT TAKEN INTO CUSTODY AT CORLISS HALL"));
                        OverlayMode = EHydeOverlayMode::Ledger;
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v44_belfry_rooftop_overlook"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Corliss Hall  ·  Belfry Overlook"));
                        Char->SetActorLocationAndRotation(FVector(3055.0, -1120.0, 1152.0), FRotator(0.0f, 16.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-10.5f, 16.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::CoastalFog);
                            }
                        }
                        ShowToast(TEXT("CORLISS BELFRY VANTAGE (+11.2m) — 360° Rooftop Recon Overlooking Clock Tower, Crossroads & Bridge"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v44_case_seed_console"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Corliss Hall  ·  Belfry Overlook"));
                        Char->SetActorLocationAndRotation(FVector(3055.0, -1120.0, 1152.0), FRotator(0.0f, 16.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-10.5f, 16.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::CoastalFog);
                            }
                        }
                        const FString SaveJson = Sim->SerializeSaveV2();
                        RecordSaveExported(TEXT("Saved/HydeSaves/hyde_save_v2.json"), SaveJson.Len());
                        OverlayMode = EHydeOverlayMode::CaseMenu;
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v46_vanguard_precinct_patrol"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Sim->StartNewLife(20261216, EHydePlayerRole::Killer, 0, 2);
                        Char->ApplyRoleWardrobe(false);
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetActorLocationAndRotation(FVector(2150.0, 5260.0, 92.0), FRotator(0.0f, 12.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        Char->SetCurrentLocationLabel(TEXT("Vanguard Street  ·  Precinct Rear"));
                        PC->SetControlRotation(FRotator(-4.5f, 12.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::StormDownpour);
                            }
                        }
                        ShowToast(TEXT("Vanguard St Rear Precinct Beat — Corner-Turning Cruisers, Beat Patrol & Chain-of-Custody Drop Live"), 8.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v46_mercer_campus_cruising"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                        Char->ApplyRoleWardrobe(true);
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetActorLocationAndRotation(FVector(1820.0, -4960.0, 92.0), FRotator(0.0f, -10.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        Char->SetCurrentLocationLabel(TEXT("Mercer Street  ·  Corliss West"));
                        PC->SetControlRotation(FRotator(-4.5f, -10.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::CoastalFog);
                            }
                        }
                        ShowToast(TEXT("Mercer St West Corridor — Cruising Yellow Cab Circuit, Corliss Faculty & Grid Breaker #2"), 8.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v47_borough_pursuit_drift"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Sim->StartNewLife(20261216, EHydePlayerRole::Killer, 0, 2);
                        Char->ApplyRoleWardrobe(false);
                        if (UWorld* W = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::StormDownpour);
                            }
                            AHydeVehicleActor* PlayerCar = nullptr;
                            for (TActorIterator<AHydeVehicleActor> VIt(W); VIt; ++VIt)
                            {
                                if (!VIt->IsPoliceVehicle() && VIt->VehicleStyle == EHydeVehicleStyle::NoirSedanCharcoal)
                                {
                                    PlayerCar = *VIt;
                                    break;
                                }
                            }
                            if (PlayerCar)
                            {
                                PlayerCar->bAutoCruise = false;
                                PlayerCar->SetActorLocationAndRotation(FVector(3860.0, -40.0, 1.5), FRotator(0.0f, 34.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                Char->EnterVehicleActor(PlayerCar);
                                PlayerCar->ForcePreviewDrift(36.0f, 26.0f);
                                Char->SetCurrentLocationLabel(TEXT("Ashgrove Crossroads  ·  Borough Pursuit"));
                            }
                            // Position 2 cleanly separated Ashgrove PD Interceptors closing on Ashgrove 4-Way Crossroads w/ blazing red/blue strobes (zero car-on-car overlap!)
                            int32 CopIdx = 0;
                            for (TActorIterator<AHydeVehicleActor> VIt(W); VIt; ++VIt)
                            {
                                if (VIt->IsPlayerDriven()) continue;
                                if (!VIt->IsPoliceVehicle())
                                {
                                    // Keep stray traffic clear of the 4-way drift apex
                                    const FVector VL = VIt->GetActorLocation();
                                    if (VL.X > 3200.0 && VL.X < 5200.0 && FMath::Abs(VL.Y) < 950.0)
                                    {
                                        VIt->SetActorLocation(FVector(7400.0, VL.Y, 1.5));
                                    }
                                    continue;
                                }
                                VIt->bAutoCruise = false;
                                if (CopIdx == 0)
                                {
                                    VIt->SetActorLocationAndRotation(FVector(4460.0, -270.0, 1.5), FRotator(0.0f, 166.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                    VIt->SetPursuitActive(true, -160.0f);
                                    VIt->ForcePreviewSpeedMPH(32.0f);
                                    ++CopIdx;
                                }
                                else if (CopIdx == 1)
                                {
                                    VIt->SetActorLocationAndRotation(FVector(4540.0, 490.0, 1.5), FRotator(0.0f, -132.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                    VIt->SetPursuitActive(true, 160.0f);
                                    VIt->ForcePreviewSpeedMPH(30.0f);
                                    ++CopIdx;
                                }
                                else
                                {
                                    // Move any 3rd cruiser well clear of the crossroads so zero overlap can occur
                                    const FVector VL = VIt->GetActorLocation();
                                    if (VL.X > 2800.0 && VL.X < 5600.0 && FMath::Abs(VL.Y) < 1200.0)
                                    {
                                        VIt->SetActorLocation(FVector(1400.0, 220.0, 1.5));
                                    }
                                }
                            }
                            PC->SetControlRotation(FRotator(-10.5f, 16.0f, 0.0f));
                            ShowToast(TEXT("ASHGROVE PD MULTI-BLOCK PURSUIT — Wet Corner Drift Across Ashgrove Crossroads · 2 Interceptors Closing!"), 10.0f);
                        }
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v47_mercer_west_blackout"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Sim->StartNewLife(20261216, EHydePlayerRole::Killer, 0, 2);
                        Char->ApplyRoleWardrobe(false);
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetActorLocationAndRotation(FVector(2540.0, -4820.0, 92.0), FRotator(0.0f, 14.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        Char->SetCurrentLocationLabel(TEXT("Mercer Street  ·  West Blackout"));
                        PC->SetControlRotation(FRotator(-5.0f, 14.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::CoastalFog);
                            }
                        }
                        const FString Msg = Char->TriggerMercerGridBreaker2();
                        ShowToast(Msg, 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v47_vanguard_custody_corkboard"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                        Char->ApplyRoleWardrobe(true);
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetActorLocationAndRotation(FVector(2420.0, 5260.0, 92.0), FRotator(0.0f, 12.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-5.0f, 12.0f, 0.0f));
                        Char->TriggerMercerGridBreaker2();
                        Char->TriggerVanguardCustodyDrop();
                        OverlayMode = EHydeOverlayMode::Corkboard;
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v47_hicks_street_south_life"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Sim->StartNewLife(20261216, EHydePlayerRole::Killer, 0, 2);
                        Char->ApplyRoleWardrobe(false);
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetActorLocationAndRotation(FVector(-4060.0, -2420.0, 92.0), FRotator(0.0f, 86.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        Char->SetCurrentLocationLabel(TEXT("Hicks Street  ·  South Redhook"));
                        PC->SetControlRotation(FRotator(-4.5f, 86.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::StormDownpour);
                            }
                        }
                        ShowToast(TEXT("Hicks St South Redhook — Bodega Night Watch, Outer-Perimeter Sedan Circuit & Dumpster Hideout"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v48_hicks_bodega_exterior"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Sim->StartNewLife(20261216, EHydePlayerRole::Killer, 0, 2);
                        Char->ApplyRoleWardrobe(false);
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetActorLocationAndRotation(FVector(-4320.0, -2140.0, 92.0), FRotator(0.0f, 114.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        Char->SetCurrentLocationLabel(TEXT("Hicks Street  ·  24HR Bodega"));
                        PC->SetControlRotation(FRotator(-4.5f, 114.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::StormDownpour);
                            }
                        }
                        ShowToast(TEXT("Redhook 24HR Bodega (Hicks St) — Enterable Corner Storefront, Tomasz & Sealed North Canyon"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v48_hicks_bodega_interior_vhs"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                        Char->ApplyRoleWardrobe(true);
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetActorLocationAndRotation(FVector(-4255.0, -14690.0, 108.0), FRotator(0.0f, 44.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        Char->SetCurrentLocationLabel(TEXT("Hicks Street  ·  24HR Bodega"));
                        PC->SetControlRotation(FRotator(-5.0f, 44.0f, 0.0f));
                        const FString Msg = Char->TriggerBodegaVHSTape();
                        ShowToast(Msg, 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v48_bodega_ledger_breaking"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Sim->StartNewLife(20261216, EHydePlayerRole::Detective, 0, 2);
                        Char->ApplyRoleWardrobe(true);
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetActorLocationAndRotation(FVector(-4255.0, -14690.0, 108.0), FRotator(0.0f, 44.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-5.0f, 44.0f, 0.0f));
                        Char->TriggerBodegaVHSTape();
                        OverlayMode = EHydeOverlayMode::Ledger;
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v49_rooftop_catwalk_parkour"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetActorLocationAndRotation(FVector(3740.0, 1220.0, 1528.0), FRotator(0.0f, -22.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        Char->SetCurrentLocationLabel(TEXT("Corliss Rooftops  ·  Ashgrove Sky-Bridge"));
                        PC->SetControlRotation(FRotator(-15.0f, -22.0f, 0.0f));
                        ShowToast(TEXT("PASS V49 ROOFTOP PARKOUR (+14.3M) — Walkable Ashgrove Sky-Bridge · 3.5x Stealth Recon Active"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v49_interactive_borough_map"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetActorLocationAndRotation(FVector(3420.0, -340.0, 94.0), FRotator(0.0f, -26.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-5.0f, -26.0f, 0.0f));
                        SelectedMapWaypointIndex = 2; // Highlight CORLISS ROOFTOPS (+14M)
                        OverlayMode = EHydeOverlayMode::WorldMap;
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v51_graded_warrant_exam"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Sim->StartNewLife(2026121702LL, EHydePlayerRole::Detective, 0, 2);
                        Char->ApplyRoleWardrobe(true);
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetActorLocationAndRotation(FVector(3420.0, -340.0, 94.0), FRotator(0.0f, -26.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-5.0f, -26.0f, 0.0f));

                        // Advance past Strike-Again Clock so real murder, clues & fallible witness memories populate organically!
                        hyde::HydeWorld& Raw = Sim->GetRawWorld();
                        const int32 WaitSec = Raw.SecondsUntilNextStrike();
                        if (WaitSec >= 0) Raw.Step(WaitSec + 3600);

                        const hyde::ActorId TrueKiller = Raw.KillerAI().killerActorId;
                        int32 RealEvIdx = 0;
                        int32 MatchedZoneIdx = 0;
                        int32 MatchedWeaponIdx = 0;
                        for (int32 w = 0; w < 6; ++w)
                        {
                            if (GWarrantWeaponTags[w] == Raw.KillerAI().preferredMethod) { MatchedWeaponIdx = w; break; }
                        }
                        int32 CollectCount = 0;
                        for (const auto& Ev : Raw.Evidence())
                        {
                            if (Ev.sourceActorId == TrueKiller)
                            {
                                Raw.InspectEvidence(Ev.id);
                                RealEvIdx = CollectCount;
                                for (int32 z = 0; z < 6; ++z)
                                {
                                    if (Ev.zoneId == GWarrantZoneIds[z]) { MatchedZoneIdx = z; break; }
                                }
                                break;
                            }
                            if (Ev.collectedByPlayer) ++CollectCount;
                        }
                        // Populate authentic live witness memories (unobstructed hooded coat-only sighting + wall-occluded loud disturbance + face sighting!)
                        for (const auto& P : Raw.Props())
                        {
                            if (P.isLocked && P.pos.y >= -0.5f)
                            {
                                Raw.SetPlayerPose(P.pos, 0.0f);
                                Raw.EquipDisguise(hyde::DisguiseType::HoodedRaincoat);
                                Raw.ForceLockLoud(P.id);
                                break;
                            }
                        }
                        if (Raw.InspectWitnessMemories().size() < 2)
                        {
                            for (const auto& P : Raw.Props())
                            {
                                if ((P.tags & hyde::kTagFlammable) != 0)
                                {
                                    Raw.SetPlayerPose(P.pos, 0.0f);
                                    Raw.EquipDisguise(hyde::DisguiseType::CivilianCoat);
                                    Raw.SetPropOnFire(P.id);
                                    break;
                                }
                            }
                        }
                        // Also step 5 minutes so witnesses react and rumour distortion/occlusion states finalize
                        Raw.Step(300);

                        // Align form selection with true killer & collected exhibit, then file real S-Grade warrant!
                        const TArray<FHydeResidentView> Suspects = Sim->GetNamedSuspects();
                        for (int32 s = 0; s < Suspects.Num(); ++s)
                        {
                            if (Suspects[s].ActorId == TrueKiller) { SelectedSuspectIndex = s; break; }
                        }
                        WarrantWeaponIndex = MatchedWeaponIdx;
                        WarrantZoneIndex = MatchedZoneIdx;
                        WarrantExhibitIndex = RealEvIdx;
                        SubmitCurrentWarrantForm(Sim);
                        OverlayMode = EHydeOverlayMode::WarrantForm;
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v51_ledger_facade_crosscase"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        // Case #1 Killer run leaves physical traces -> carries into Case #2 via Redhook Ledger + triggers Jekyll Facade Welfare Check!
                        hyde::HydeWorld PriorCase;
                        hyde::WorldConfig PriorCfg;
                        PriorCfg.seed = 2026121703ULL;
                        PriorCfg.role = hyde::Role::Killer;
                        PriorCfg.townMemoryCarryOver = true;
                        PriorCase.Init(PriorCfg);
                        if (const hyde::Resident* V = PriorCase.FindResident(2))
                        {
                            PriorCase.SetPlayerPose(V->pos, 0.0f);
                            PriorCase.AttackResident(V->id, hyde::WeaponTag::Sharp);
                        }
                        const auto CarriedTraces = PriorCase.ExtractCarryOverTraces();

                        Sim->StartNewLife(2026121704LL, EHydePlayerRole::Killer, 0, 2);
                        hyde::HydeWorld& Raw = Sim->GetRawWorld();
                        Raw.ImportPriorCaseTraces(CarriedTraces, 2);
                        Raw.AdjustSerumLevel(85.0f);
                        Raw.Step(62 * hyde::kSecondsPerHour); // Erode Jekyll facade -> trigger welfare check at realistic cracked level!

                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetActorLocationAndRotation(FVector(160.0, -245.0, 94.0), FRotator(0.0f, 2.5f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-4.5f, 2.5f, 0.0f));
                        OverlayMode = EHydeOverlayMode::Ledger;
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v52_smart_jobs_street_dressing"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetCurrentLocationLabel(TEXT("Corliss Avenue  ·  Smart-Object Work Beat"));
                        Char->SetActorLocationAndRotation(FVector(2160.0, -350.0, 94.0), FRotator(0.0f, -20.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-6.0f, -20.0f, 0.0f));
                        ShowToast(TEXT("PASS V52 URBAN LIFE — GPU HISM Street Dressing (0 Extra Draw Calls) · ConEd Tech & Courier Claiming Smart Job Slots"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v52_thermal_burnin_soak"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Rage);
                        Char->SetCurrentLocationLabel(TEXT("Ashgrove Crossroads  ·  Storm Burn-In Stress"));
                        // Raised south sidewalk curb completely clear of asphalt pursuit lanes!
                        Char->SetActorLocationAndRotation(FVector(3240.0, -760.0, 108.0), FRotator(0.0f, 26.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-5.5f, 26.0f, 0.0f));
                        if (UWorld* Wld = GetWorld())
                        {
                            if (TActorIterator<AHydeWorldDirector> DIt(Wld); DIt)
                            {
                                DIt->SetWeatherPhase(EHydeWeatherPhase::StormDownpour);
                                DIt->ActivateBoroughPursuitChase(FVector(4250.0, 60.0, 1.5), 14.0f);
                                DIt->TriggerStormLightningFlash(2.0f);
                            }
                        }
                        ShowToast(TEXT("PASS V52 THERMAL BURN-IN SOAK — Storm Rain + Active PD Pursuit Strobes + HISM City + Smart-Object Workers"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.StartsWith(TEXT("map_aerial_"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (UWorld* W = GetWorld())
                    {
                        if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
                        {
                            DIt->SetWeatherPhase(EHydeWeatherPhase::PreDawnMist);
                        }
                        // Crisp high-altitude aerial visibility so every avenue, building, park & harbor pier reads cleanly!
                        for (TActorIterator<AExponentialHeightFog> FIt(W); FIt; ++FIt)
                        {
                            if (UExponentialHeightFogComponent* Fog = FIt->GetComponent())
                            {
                                Fog->SetFogDensity(0.0042f);
                                Fog->MarkRenderStateDirty();
                            }
                        }
                        FVector CamLoc(-1350.0, -1950.0, 2850.0);
                        FRotator CamRot(-24.0f, 16.0f, 0.0f);
                        float CamFov = 74.0f;
                        if (CaptureMode.Equals(TEXT("map_aerial_crossroads_park"), ESearchCase::IgnoreCase))
                        {
                            CamLoc = FVector(2150.0, -3450.0, 2650.0);
                            CamRot = FRotator(-30.0f, 36.0f, 0.0f);
                            CamFov = 76.0f;
                        }
                        else if (CaptureMode.Equals(TEXT("map_aerial_waterfront_harbor"), ESearchCase::IgnoreCase))
                        {
                            CamLoc = FVector(8450.0, -2550.0, 2350.0);
                            CamRot = FRotator(-27.0f, 28.0f, 0.0f);
                            CamFov = 76.0f;
                        }
                        else if (CaptureMode.Equals(TEXT("map_aerial_sals_diner_alley"), ESearchCase::IgnoreCase))
                        {
                            CamLoc = FVector(2550.0, -21400.0, 1280.0);
                            CamRot = FRotator(-24.0f, -22.0f, 0.0f);
                            CamFov = 74.0f;
                        }
                        FActorSpawnParameters SP;
                        SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                        if (ACameraActor* AerialCam = W->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), CamLoc, CamRot, SP))
                        {
                            if (UCameraComponent* CC = AerialCam->GetCameraComponent())
                            {
                                CC->SetFieldOfView(CamFov);
                            }
                            PC->SetViewTarget(AerialCam);
                        }
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("ledger"), ESearchCase::IgnoreCase))
            {
                Sim->TriggerCorlissBlackout();
                OverlayMode = EHydeOverlayMode::Ledger;
            }
            else if (CaptureMode.Equals(TEXT("driving_cockpit"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeVehicleActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_PatrolCruiser_Hero")))
                                {
                                    It->SetActorLocationAndRotation(FVector(920.0, 185.0, 1.5), FRotator(0.0f, 3.0f, 0.0f));
                                    Char->EnterVehicleActor(*It);
                                    Char->ToggleVehicleCamera(); // Enter First-Person Rainy Windshield Cockpit Cam!
                                    Char->SetCurrentLocationLabel(TEXT("Corliss Avenue  ·  Patrol Pursuit"));
                                    ShowToast(TEXT("Commandeered Ashgrove PD Interceptor — [V] Cockpit Cam · [H] Sirens · [E] Exit"), 10.0f);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("takedown_witness"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->SetActorLocationAndRotation(FVector(1540.0, -210.0, 90.0), FRotator(0.0f, 12.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-9.0f, 12.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            AHydeMetaHumanActor* Victim = nullptr;
                            AHydeMetaHumanActor* Witness = nullptr;
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1"))) Victim = *It;
                                else if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_2"))) Witness = *It;
                            }
                            if (Victim)
                            {
                                Victim->SetActorLocation(FVector(1810.0, -135.0, 2.0));
                                Victim->TriggerDownedState(FVector(0.85f, 0.45f, 0.0f), true);
                            }
                            if (Witness)
                            {
                                Witness->SetActorLocation(FVector(2120.0, -70.0, 2.0));
                                Witness->TriggerWitnessAlarm(FVector(1810.0, -135.0, 2.0), true);
                            }
                            ShowToast(TEXT("Eliminated Marcus Vance — BLOOD TRACE LEFT & WITNESS CALLING 911! Press [E] to Drag Body"), 10.0f);
                        }
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("hyde_rage"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->UnlockAndEquipKillMethod(EHydeKillMethod::CombatBlade);
                        Char->SetHydePersonaMode(EHydePersonaMode::Rage);
                        Char->SetActorLocationAndRotation(FVector(1480.0, -215.0, 90.0), FRotator(0.0f, 11.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-8.5f, 11.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            AHydeMetaHumanActor* Victim = nullptr;
                            AHydeMetaHumanActor* Witness = nullptr;
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_1"))) Victim = *It;
                                else if (GetHydeActorTag(*It).Contains(TEXT("Corliss_UmbrellaPed_2"))) Witness = *It;
                            }
                            if (Victim)
                            {
                                Victim->SetActorLocation(FVector(1765.0, -145.0, 2.0));
                                Victim->TriggerDownedState(FVector(0.85f, 0.45f, 0.0f), true, 1.35f);
                            }
                            if (Witness)
                            {
                                Witness->SetActorLocation(FVector(2090.0, -75.0, 2.0));
                                Witness->TriggerWitnessAlarm(FVector(1765.0, -145.0, 2.0), true);
                            }
                            ShowToast(TEXT("HYDE RAGE SURGE — Chef Knife arterial takedown · [E] Shoulder-Carry to Dumpster"), 10.0f);
                        }
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("hyde_listening"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (It->bEnableForensicCrouchPose) It->SetActorHiddenInGame(true);
                            }
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        if (!Char->IsListeningModeActive()) Char->ToggleListeningMode();
                        Char->SetCurrentLocationLabel(TEXT("Ashgrove Heights  ·  Sal's Diner Alley"));
                        Char->SetActorLocationAndRotation(FVector(4220.0, -22265.0, 90.0), FRotator(0.0f, 10.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-4.5f, 10.0f, 0.0f));
                        ShowToast(TEXT("ACTIVE LISTENING [X] — Eavesdropping through rain & brick walls (24m gain)"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v20_stealth_weapon"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->UnlockAndEquipKillMethod(EHydeKillMethod::CombatBlade);
                        Char->SetHydePersonaMode(EHydePersonaMode::Power);
                        if (!Char->bIsCrouched) Char->ToggleSneakState();
                        Char->SetActorLocationAndRotation(FVector(880.0, -340.0, 90.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-6.0f, 8.0f, 0.0f));
                        ShowToast(TEXT("STEALTH SQUAT [C / B] · Gripping Chef Knife in curled hand · [U / X] Grab Brick or Bottle"), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("v20_hostage_scheme"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                        }
                        Char->UnlockAndEquipKillMethod(EHydeKillMethod::CombatBlade);
                        Char->SetHydePersonaMode(EHydePersonaMode::Rage);
                        Char->SetActorLocationAndRotation(FVector(1220.0, -240.0, 90.0), FRotator(0.0f, 12.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-6.5f, 12.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (It->GetNpcDisplayName().Contains(TEXT("Marcus")))
                                {
                                    It->SetActorLocation(FVector(1275.0, -230.0, 2.0));
                                    break;
                                }
                            }
                        }
                        Char->TryPlantFalseEvidence();
                        ShowToast(Char->TryToggleHostageShield(), 10.0f);
                    }
                }
            }
            else if (CaptureMode.Equals(TEXT("hyde_chatting"), ESearchCase::IgnoreCase) || CaptureMode.Equals(TEXT("v20_chatting_twoshot"), ESearchCase::IgnoreCase))
            {
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (UCharacterMovementComponent* Mv = Char->GetCharacterMovement())
                        {
                            Mv->StopMovementImmediately();
                            Mv->GravityScale = 0.0f;
                            Mv->SetMovementMode(MOVE_None);
                        }
                        Char->SetHydePersonaMode(EHydePersonaMode::Intelligence);
                        Char->SetActorLocationAndRotation(FVector(1220.0, -305.0, 92.0), FRotator(0.0f, -28.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        PC->SetControlRotation(FRotator(-4.5f, -24.0f, 0.0f));
                        if (UWorld* W = GetWorld())
                        {
                            for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                            {
                                if (It->GetNpcDisplayName().Contains(TEXT("Priya")))
                                {
                                    It->SetActorLocationAndRotation(FVector(1410.0, -415.0, 18.0), FRotator(0.0f, 152.0f, 0.0f));
                                    Char->StartConversationWith(*It, TEXT("Did you hear Circuit 1 blow behind Corliss Hall? Someone in a dark wet coat ducked right past this payphone five minutes ago."));
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            else if (CaptureMode.StartsWith(TEXT("interior_"), ESearchCase::IgnoreCase))
            {
                const TCHAR* TargetCam = TEXT("Cam_03_InteriorDiner");
                const TCHAR* ZoneLabel = TEXT("Sal's Diner  ·  Interior");
                if (CaptureMode.Equals(TEXT("interior_corliss"), ESearchCase::IgnoreCase))
                {
                    TargetCam = TEXT("Cam_04_InteriorCorliss");
                    ZoneLabel = TEXT("Corliss College Hall  ·  Foyer");
                }
                else if (CaptureMode.Equals(TEXT("interior_subway"), ESearchCase::IgnoreCase))
                {
                    TargetCam = TEXT("Cam_05_InteriorSubway");
                    ZoneLabel = TEXT("Redhook Ave  ·  Subway Platform");
                }
                if (APlayerController* PC = GetOwningPlayerController())
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Char->SetCurrentLocationLabel(ZoneLabel);
                    }
                    if (UWorld* W = GetWorld())
                    {
                        for (TActorIterator<ACameraActor> It(W); It; ++It)
                        {
                            if (GetHydeActorTag(*It).Contains(TargetCam) || It->GetName().Contains(TargetCam))
                            {
                                PC->SetViewTarget(*It);
                                break;
                            }
                        }
                    }
                }
            }
        }

        const bool bStandardKillerPose = CaptureMode.Equals(TEXT("killer"), ESearchCase::IgnoreCase) ||
                                         CaptureMode.Equals(TEXT("killer_still"), ESearchCase::IgnoreCase) ||
                                         CaptureMode.Equals(TEXT("v19_corliss_realism"), ESearchCase::IgnoreCase) ||
                                         CaptureMode.Equals(TEXT("v20_corliss_aaa"), ESearchCase::IgnoreCase) ||
                                         CaptureMode.Equals(TEXT("ledger"), ESearchCase::IgnoreCase);
        if (APlayerController* PC = GetOwningPlayerController())
        {
            if (FrameCounter <= 210)
            {
                if (bStandardKillerPose)
                {
                    // Exact Target Art A live gameplay over-the-shoulder Corliss Avenue framing (matches still_01 identically!)
                    PC->SetControlRotation(FRotator(-4.5f, 2.5f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(160.0, -245.0, 94.0), FRotator(0.0f, 2.5f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        if (ACharacter* Ch = Cast<ACharacter>(P))
                        {
                            if (UCharacterMovementComponent* Mv = Ch->GetCharacterMovement())
                            {
                                Mv->StopMovementImmediately();
                                Mv->GravityScale = 0.0f;
                            }
                        }
                    }
                    // Keep stray cruising traffic from photobombing right in front of the foreground lens!
                    if (UWorld* W = GetWorld())
                    {
                        for (TActorIterator<AHydeVehicleActor> It(W); It; ++It)
                        {
                            const FVector VL = It->GetActorLocation();
                            if (VL.X > -400.0 && VL.X < 1300.0 && FMath::Abs(VL.Y) < 600.0)
                            {
                                It->SetActorLocation(FVector(4200.0, VL.Y, VL.Z));
                            }
                        }
                    }
                }
                else if (CaptureMode.Equals(TEXT("takedown_witness"), ESearchCase::IgnoreCase))
                {
                    // Keep protagonist firmly grounded on wet asphalt facing the downed body & panicking 911 witness!
                    PC->SetControlRotation(FRotator(-9.0f, 12.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(1540.0, -210.0, 90.0), FRotator(0.0f, 12.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("hyde_rage"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-8.5f, 11.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(1480.0, -215.0, 90.0), FRotator(0.0f, 11.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("hyde_listening"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-4.5f, 10.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(4220.0, -22265.0, 90.0), FRotator(0.0f, 10.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v20_stealth_weapon"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-6.0f, 8.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(880.0, -340.0, 90.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v20_hostage_scheme"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-6.5f, 12.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(1220.0, -240.0, 90.0), FRotator(0.0f, 12.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("hyde_chatting"), ESearchCase::IgnoreCase) || CaptureMode.Equals(TEXT("v20_chatting_twoshot"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-4.5f, -24.0f, 0.0f));
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        Char->SetActorLocationAndRotation(FVector(1220.0, -305.0, 92.0), FRotator(0.0f, -28.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                        if (!Char->IsInConversation())
                        {
                            if (UWorld* W = GetWorld())
                                for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
                                    if (It->GetNpcDisplayName().Contains(TEXT("Priya")))
                                    {
                                        It->SetActorLocationAndRotation(FVector(1410.0, -415.0, 18.0), FRotator(0.0f, 152.0f, 0.0f));
                                        Char->StartConversationWith(*It, TEXT("Did you hear Circuit 1 blow behind Corliss Hall? Someone in a dark wet coat ducked right past this payphone five minutes ago."));
                                        break;
                                    }
                        }
                    }
                }
                else if (CaptureMode.Equals(TEXT("v32_interrogation_coercion"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-4.5f, -24.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(1220.0, -305.0, 92.0), FRotator(0.0f, -28.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v32_apex_hyde_alchemy_trap"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-8.5f, 11.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(1440.0, -215.0, 90.0), FRotator(0.0f, 11.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v32_storm_wildlife_physics"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-5.0f, 4.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(420.0, -245.0, 92.0), FRotator(0.0f, 4.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    if (FrameCounter == 198)
                    {
                        if (UWorld* W = GetWorld())
                            for (TActorIterator<AHydeWorldDirector> It(W); It; ++It)
                                It->TriggerStormLightningFlash(2.2f);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v33_closeup_grab_hands"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-10.0f, -118.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(780.0, -345.0, 92.0), FRotator(0.0f, -22.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v33_twohand_carry_reach"), ESearchCase::IgnoreCase) ||
                         CaptureMode.Equals(TEXT("v34_suitcase_jerrycan"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-8.0f, -62.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(960.0, -280.0, 92.0), FRotator(0.0f, 18.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v34_city_waterfront"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-5.5f, 5.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(10080.0, -230.0, 92.0), FRotator(0.0f, 5.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v34_city_crossroads_park"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-4.5f, -26.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(3420.0, -340.0, 92.0), FRotator(0.0f, -26.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v35_takedown_garrote"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-6.0f, -58.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(1040.0, -560.0, 106.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v35_takedown_blade"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-7.0f, -52.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(1040.0, -560.0, 106.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v35_pistol_ballistics"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-7.5f, -38.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(1360.0, -245.0, 92.0), FRotator(0.0f, 8.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v35_detective_camera_forensics"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-10.5f, 16.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(1540.0, -290.0, 92.0), FRotator(0.0f, 16.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v35_detective_laser_ballistics"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-10.0f, 24.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(1360.0, -455.0, 92.0), FRotator(0.0f, 34.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v35_living_npcs_precinct"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-4.5f, 84.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                        P->SetActorLocationAndRotation(FVector(3860.0, 2420.0, 92.0), FRotator(0.0f, 84.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                }
                else if (CaptureMode.Equals(TEXT("v46_vanguard_precinct_patrol"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-4.5f, 12.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(2150.0, 5260.0, 92.0), FRotator(0.0f, 12.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v46_mercer_campus_cruising"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-4.5f, -10.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(1820.0, -4960.0, 92.0), FRotator(0.0f, -10.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v47_borough_pursuit_drift"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-10.5f, 16.0f, 0.0f));
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        if (AHydeVehicleActor* Veh = Char->GetDrivenVehicle())
                        {
                            Veh->ForcePreviewDrift(36.0f, 26.0f);
                        }
                    }
                    if (UWorld* Wld = GetWorld())
                    {
                        int32 HoldIdx = 0;
                        for (TActorIterator<AHydeVehicleActor> VIt(Wld); VIt; ++VIt)
                        {
                            if (!VIt->IsPoliceVehicle() || !VIt->IsPursuitActive()) continue;
                            if (HoldIdx == 0)
                            {
                                VIt->SetActorLocationAndRotation(FVector(4460.0, -270.0, 1.5), FRotator(0.0f, 166.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                VIt->ForcePreviewSpeedMPH(32.0f);
                                ++HoldIdx;
                            }
                            else if (HoldIdx == 1)
                            {
                                VIt->SetActorLocationAndRotation(FVector(4540.0, 490.0, 1.5), FRotator(0.0f, -132.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                                VIt->ForcePreviewSpeedMPH(30.0f);
                                ++HoldIdx;
                            }
                        }
                    }
                }
                else if (CaptureMode.Equals(TEXT("v47_mercer_west_blackout"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-5.0f, 14.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(2540.0, -4820.0, 92.0), FRotator(0.0f, 14.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v47_hicks_street_south_life"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-4.5f, 86.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(-4060.0, -2420.0, 92.0), FRotator(0.0f, 86.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v48_hicks_bodega_exterior"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-4.5f, 114.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(-4320.0, -2140.0, 92.0), FRotator(0.0f, 114.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v48_hicks_bodega_interior_vhs"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-5.0f, 44.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(-4255.0, -14690.0, 108.0), FRotator(0.0f, 44.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v49_rooftop_catwalk_parkour"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-15.0f, -22.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(3740.0, 1220.0, 1528.0), FRotator(0.0f, -22.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v49_interactive_borough_map"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-5.0f, -26.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(3420.0, -340.0, 94.0), FRotator(0.0f, -26.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v51_graded_warrant_exam"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-5.0f, -26.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(3420.0, -340.0, 94.0), FRotator(0.0f, -26.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v51_ledger_facade_crosscase"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-4.5f, 2.5f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(160.0, -245.0, 94.0), FRotator(0.0f, 2.5f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v52_smart_jobs_street_dressing"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-6.0f, -20.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(2160.0, -350.0, 94.0), FRotator(0.0f, -20.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("v52_thermal_burnin_soak"), ESearchCase::IgnoreCase))
                {
                    PC->SetControlRotation(FRotator(-5.5f, 26.0f, 0.0f));
                    if (APawn* P = PC->GetPawn())
                    {
                        P->SetActorLocationAndRotation(FVector(3240.0, -760.0, 108.0), FRotator(0.0f, 26.0f, 0.0f), false, nullptr, ETeleportType::TeleportPhysics);
                    }
                }
                else if (CaptureMode.Equals(TEXT("driving_cockpit"), ESearchCase::IgnoreCase))
                {
                    if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
                    {
                        // Accelerate smoothly down rain-wet Corliss Ave right through the capture frame (live ~31 MPH · GEAR 3!)
                        if (FrameCounter >= 120 && FrameCounter <= 215)
                        {
                            Char->ApplyVehicleDriveInput(0.72f, 0.0f, 0.016f);
                        }
                    }
                }
            }
        }

        if (FrameCounter == 210 && !bRequested)
        {
            bRequested = true;
            FScreenshotRequest::RequestScreenshot(CaptureOut, true, false);
        }
        else if (FrameCounter >= 240)
        {
            FGenericPlatformMisc::RequestExit(false);
        }
    }
}

void AHydeHUD::DrawHydeAtmosphereOverlay(float Scale)
{
    APlayerController* PC = GetOwningPlayerController();
    AHydeCharacter* Char = PC ? Cast<AHydeCharacter>(PC->GetPawn()) : nullptr;
    if (!Char || !Canvas) return;

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;

    if (Char->GetHydePersonaMode() == EHydePersonaMode::Rage)
    {
        const float Pulse = 0.72f + 0.28f * FMath::Sin(TimeSec * 7.2f);
        const int32 Bands = 8;
        const float MaxThick = 64.0f * Scale;
        for (int32 i = 0; i < Bands; ++i)
        {
            const float Frac = 1.0f - (static_cast<float>(i) / static_cast<float>(Bands));
            const float Alpha = Frac * Frac * 0.24f * Pulse;
            const float Thick = (MaxThick / static_cast<float>(Bands)) * (static_cast<float>(i) + 1.0f);
            const FLinearColor Crim(0.52f, 0.02f, 0.02f, Alpha);
            DrawRect(Crim, 0.0f, 0.0f, W, Thick);
            DrawRect(Crim, 0.0f, H - Thick, W, Thick);
            DrawRect(Crim, 0.0f, Thick, Thick * 1.15f, H - 2.0f * Thick);
            DrawRect(Crim, W - Thick * 1.15f, Thick, Thick * 1.15f, H - 2.0f * Thick);
        }
    }
    else if (Char->IsListeningModeActive())
    {
        const float Pulse = 0.80f + 0.20f * FMath::Sin(TimeSec * 3.4f);
        const int32 Bands = 6;
        const float MaxThick = 46.0f * Scale;
        for (int32 i = 0; i < Bands; ++i)
        {
            const float Frac = 1.0f - (static_cast<float>(i) / static_cast<float>(Bands));
            const float Alpha = Frac * Frac * 0.16f * Pulse;
            const float Thick = (MaxThick / static_cast<float>(Bands)) * (static_cast<float>(i) + 1.0f);
            const FLinearColor Cool(0.05f, 0.16f, 0.26f, Alpha);
            DrawRect(Cool, 0.0f, 0.0f, W, Thick);
            DrawRect(Cool, 0.0f, H - Thick, W, Thick);
            DrawRect(Cool, 0.0f, Thick, Thick, H - 2.0f * Thick);
            DrawRect(Cool, W - Thick, Thick, Thick, H - 2.0f * Thick);
        }
    }
}

void AHydeHUD::DrawHydeTriadPanel(float Scale)
{
    APlayerController* PC = GetOwningPlayerController();
    AHydeCharacter* Char = PC ? Cast<AHydeCharacter>(PC->GetPawn()) : nullptr;
    if (!Char || Char->IsDrivingLocalVehicle()) return;

    UGameInstance* GI = GetGameInstance();
    UHydeSimSubsystem* Sim = GI ? GI->GetSubsystem<UHydeSimSubsystem>() : nullptr;
    const bool bDet = Sim ? (Sim->GetCurrentRole() == EHydePlayerRole::Detective) : Char->IsDetectiveRoleActive();

    UFont* SmallFont = GEngine->GetSmallFont();
    const float W = 284.0f * Scale;
    const float H = 56.0f * Scale;
    const float X = 26.0f * Scale;
    const float Y = Canvas->SizeY - H - 22.0f * Scale;

    if (bDet)
    {
        // Modern Minimalist Detective Forensic Micro-Dock (matches Hyde capsule symmetry!)
        const float Morale = Sim ? FMath::Clamp(Sim->GetPrecinctMorale(), 0.0f, 1.0f) : 0.85f;
        const FLinearColor DetCyan(0.28f, 0.86f, 1.0f, 0.98f);
        const FLinearColor MorCol = (Morale < 0.45f) ? FLinearColor(0.96f, 0.28f, 0.24f, 0.96f) : DetCyan;

        DrawGlassCard(X, Y, W, H, 10.0f * Scale, FLinearColor(0.028f, 0.048f, 0.074f, 0.82f), DetCyan);

        // Flush integrated 3px Precinct Morale hairline along top inner rim
        const float BarW = W - 24.0f * Scale;
        DrawRect(FLinearColor(0.10f, 0.16f, 0.22f, 0.78f), X + 12.0f * Scale, Y + 5.0f * Scale, BarW, 2.5f * Scale);
        DrawRect(MorCol, X + 12.0f * Scale, Y + 5.0f * Scale, BarW * Morale, 2.5f * Scale);

        // Row 1: Sleek borderless 5-Tool Detective Forensic Suite tabs (UV · LUM · 35MM · DNA · LASER)
        const TCHAR* Tabs[5] = { TEXT("UV"), TEXT("LUM"), TEXT("35MM"), TEXT("DNA"), TEXT("LASER") };
        const int32 ActiveTab = static_cast<int32>(Char->GetActiveDetectiveTool());
        const float TabOffsets[5] = { 12.0f, 38.0f, 72.0f, 114.0f, 148.0f };
        const float TabWidths[5]  = { 18.0f, 26.0f, 34.0f,  26.0f,  38.0f };
        for (int32 i = 0; i < 5; ++i)
        {
            const bool bAct = (i == ActiveTab);
            const float TX = X + TabOffsets[i] * Scale;
            const float TY = Y + 12.0f * Scale;
            DrawShadowText(Tabs[i], bAct ? FLinearColor(0.98f, 0.99f, 1.0f, 1.0f) : FLinearColor(0.48f, 0.58f, 0.68f, 0.80f),
                           TX, TY, SmallFont, 0.74f * Scale);
            if (bAct)
            {
                DrawRect(DetCyan, TX, TY + 14.0f * Scale, TabWidths[i] * Scale, 2.0f * Scale);
            }
        }
        const FString MorStr = FString::Printf(TEXT("MOR %d%%"), FMath::RoundToInt(Morale * 100.0f));
        DrawShadowText(MorStr, MorCol, X + W - 56.0f * Scale, Y + 12.0f * Scale, SmallFont, 0.74f * Scale);

        // Row 2: Case Certainty + Active Forensic Instrument + Shortcut
        const FString CaseStr = FString::Printf(TEXT("CASE %.0f%%  ·  %s"), Char->GetCaseCertainty(), *Char->GetActiveDetectiveToolLabel().Left(17));
        DrawShadowText(CaseStr, FLinearColor(0.84f, 0.90f, 0.96f, 0.92f), X + 12.0f * Scale, Y + 34.0f * Scale, SmallFont, 0.75f * Scale);
        DrawShadowText(Char->IsMindsEyeActive() ? TEXT("DAG ON") : TEXT("[LB] TOOL"),
                       Char->IsMindsEyeActive() ? DetCyan : FLinearColor(0.58f, 0.68f, 0.78f, 0.86f),
                       X + W - 62.0f * Scale, Y + 34.0f * Scale, SmallFont, 0.72f * Scale);
        return;
    }

    // Modern Minimalist HYDE Triad Floating Capsule (HALF the footprint, ZERO bulky boxes!)
    const EHydePersonaMode Mode = Char->GetHydePersonaMode();
    FLinearColor Accent(0.36f, 0.80f, 0.98f, 0.98f);
    if (Mode == EHydePersonaMode::Power) Accent = FLinearColor(0.94f, 0.68f, 0.24f, 0.98f);
    else if (Mode == EHydePersonaMode::Rage) Accent = FLinearColor(0.96f, 0.24f, 0.22f, 1.0f);

    DrawGlassCard(X, Y, W, H, 10.0f * Scale, FLinearColor(0.028f, 0.044f, 0.068f, 0.82f), Accent);

    // Flush integrated 2.5px Health (left emerald) & Stamina (right amber) micro-bars on top rim!
    const float HalfBarW = (W - 30.0f * Scale) * 0.5f;
    const float BarY = Y + 5.0f * Scale;
    const float HpFrac = FMath::Clamp(Char->GetHealthPercent(), 0.0f, 1.0f);
    const float StFrac = FMath::Clamp(Char->GetStaminaPercent(), 0.0f, 1.0f);
    DrawRect(FLinearColor(0.10f, 0.14f, 0.19f, 0.78f), X + 12.0f * Scale, BarY, HalfBarW, 2.5f * Scale);
    DrawRect(FLinearColor(0.20f, 0.84f, 0.52f, 0.94f), X + 12.0f * Scale, BarY, HalfBarW * HpFrac, 2.5f * Scale);
    DrawRect(FLinearColor(0.10f, 0.14f, 0.19f, 0.78f), X + 18.0f * Scale + HalfBarW, BarY, HalfBarW, 2.5f * Scale);
    DrawRect(FLinearColor(0.94f, 0.74f, 0.28f, 0.94f), X + 18.0f * Scale + HalfBarW, BarY, HalfBarW * StFrac, 2.5f * Scale);

    // Row 1: Clean borderless segmented tabs (INTEL · POWER · RAGE) + compact Surge/Mass telemetry!
    const TCHAR* Labels[3] = { TEXT("INTEL"), TEXT("POWER"), TEXT("RAGE") };
    const FLinearColor Colors[3] = {
        FLinearColor(0.36f, 0.80f, 0.98f, 1.0f),
        FLinearColor(0.94f, 0.68f, 0.24f, 1.0f),
        FLinearColor(0.96f, 0.24f, 0.22f, 1.0f)
    };
    const float TabX[3] = { 12.0f, 64.0f, 120.0f };
    const float TabW[3] = { 38.0f, 44.0f, 36.0f };
    for (int32 i = 0; i < 3; ++i)
    {
        const bool bActive = (static_cast<int32>(Mode) == i);
        const float TX = X + TabX[i] * Scale;
        const float TY = Y + 12.0f * Scale;
        DrawShadowText(Labels[i], bActive ? FLinearColor(0.98f, 0.99f, 1.0f, 1.0f) : FLinearColor(0.50f, 0.58f, 0.68f, 0.80f),
                       TX, TY, SmallFont, 0.78f * Scale);
        if (bActive)
        {
            DrawRect(Colors[i], TX, TY + 14.0f * Scale, TabW[i] * Scale, 2.0f * Scale);
        }
    }

    const int32 SurgePct = FMath::RoundToInt(FMath::Clamp(Char->GetHydeRageMeter(), 0.0f, 100.0f));
    const FString MassTag = (Mode == EHydePersonaMode::Rage)
        ? FString::Printf(TEXT("APEX %d%% · 118KG"), SurgePct)
        : (Char->bIsCrouched
            ? FString::Printf(TEXT("SQUAT · %d%%"), SurgePct)
            : FString::Printf(TEXT("%d%% · 72KG"), SurgePct));
    float MassW = 0.0f, MassH = 0.0f;
    Canvas->TextSize(SmallFont, MassTag, MassW, MassH, 0.74f * Scale, 0.74f * Scale);
    DrawShadowText(MassTag, Accent, X + W - MassW - 12.0f * Scale, Y + 12.0f * Scale, SmallFont, 0.74f * Scale);

    // Row 2: Sleek Vector Tool Icon + Active Equipped Method/Held Prop + Clean [X] LISTEN Toggle!
    DrawWeaponVectorIcon(static_cast<int32>(Char->GetActiveKillMethod()), X + 21.0f * Scale, Y + 41.0f * Scale, 0.84f * Scale, Accent);
    FString EquipStr = Char->GetActiveKillMethodLabel();
    if (AHydePhysicsPropActor* Held = Char->GetHeldPhysicsProp())
    {
        EquipStr = Held->GetPropDisplayName();
    }
    DrawShadowText(EquipStr.Left(25), FLinearColor(0.90f, 0.94f, 0.98f, 0.95f), X + 36.0f * Scale, Y + 34.0f * Scale, SmallFont, 0.76f * Scale);

    const bool bListen = Char->IsListeningModeActive();
    const FString ListenTxt = bListen ? TEXT("LISTEN ON") : TEXT("[X] LISTEN");
    float LisW = 0.0f, LisH = 0.0f;
    Canvas->TextSize(SmallFont, ListenTxt, LisW, LisH, 0.74f * Scale, 0.74f * Scale);
    DrawShadowText(ListenTxt,
                   bListen ? FLinearColor(0.36f, 0.88f, 1.0f, 1.0f) : FLinearColor(0.56f, 0.66f, 0.76f, 0.84f),
                   X + W - LisW - 12.0f * Scale, Y + 34.0f * Scale, SmallFont, 0.74f * Scale);
}

void AHydeHUD::DrawListeningOverlay(float Scale)
{
    APlayerController* PC = GetOwningPlayerController();
    AHydeCharacter* Char = PC ? Cast<AHydeCharacter>(PC->GetPawn()) : nullptr;
    UWorld* W = GetWorld();
    if (!Char || !W || !Canvas || !Char->IsListeningModeActive()) return;

    UFont* SmallFont = GEngine->GetSmallFont();
    const FVector MyLoc = Char->GetActorLocation();
    const float HearingRadius = Char->GetEffectiveHearingRadiusCm();
    const float TimeSec = W->GetTimeSeconds();
    const float Pulse = 1.0f + 0.22f * FMath::Sin(TimeSec * 4.5f);

    struct FHeardWhisper
    {
        float DistMeters;
        FString Speaker;
        FString Line;
    };
    TArray<FHeardWhisper> Whispers;

    // 1. Acoustic sonar brackets around all nearby NPCs (visible through rain & walls!)
    for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
    {
        if (It->IsHidden() || It->IsHiddenInContainer() || It->bEnableForensicCrouchPose) continue;
        const float DistCm = FVector::Dist(MyLoc, It->GetActorLocation());
        if (DistCm > HearingRadius) continue;

        const float DistM = DistCm / 100.0f;
        const FVector TargetPos = It->GetActorLocation() + FVector(0.0, 0.0, It->IsDowned() ? 38.0 : 125.0);
        const FVector ScreenPos = Canvas->Project(TargetPos);
        if (ScreenPos.Z > 0.0 && ScreenPos.X > 20.0 && ScreenPos.X < Canvas->SizeX - 20.0 && ScreenPos.Y > 20.0 && ScreenPos.Y < Canvas->SizeY - 20.0)
        {
            const bool bHostile = (It->GetAiState() == EHydeNpcAiState::CallingPolice || It->GetAiState() == EHydeNpcAiState::Fleeing);
            const bool bPolice = It->GetNpcRoleLabel().Contains(TEXT("Police")) || It->GetNpcRoleLabel().Contains(TEXT("Officer")) || It->WardrobePreset == EHydeWardrobePreset::AshgrovePD;
            const FLinearColor RingCol = bHostile
                ? FLinearColor(0.96f, 0.24f, 0.20f, 0.92f)
                : (bPolice ? FLinearColor(0.96f, 0.72f, 0.22f, 0.90f) : FLinearColor(0.36f, 0.84f, 1.0f, 0.88f));

            const float R = (22.0f * Scale) * Pulse;
            const float SX = static_cast<float>(ScreenPos.X);
            const float SY = static_cast<float>(ScreenPos.Y);
            const int32 Segs = 14;
            for (int32 s = 0; s < Segs; ++s)
            {
                const float A0 = (2.0f * PI * s) / Segs;
                const float A1 = (2.0f * PI * (s + 1)) / Segs;
                DrawLine(SX + FMath::Cos(A0) * R, SY + FMath::Sin(A0) * R,
                         SX + FMath::Cos(A1) * R, SY + FMath::Sin(A1) * R, RingCol, 1.8f);
            }
            // Inner acoustic ping dot
            DrawRect(RingCol, SX - 3.0f, SY - 3.0f, 6.0f, 6.0f);
            const FString Tag = FString::Printf(TEXT("%s  ·  %.0fm"), *It->GetNpcDisplayName(), DistM);
            DrawShadowText(Tag, RingCol, SX - 46.0f * Scale, SY - R - 18.0f * Scale, SmallFont, 0.82f * Scale);
        }

        if (!It->IsDowned() && !It->GetAmbientWhisperText().IsEmpty())
        {
            Whispers.Add({ DistM, It->GetNpcDisplayName(), It->GetAmbientWhisperText() });
        }
    }

    // 2. Highlight tactical sandbox objects with staggered non-overlapping screen labels!
    TArray<FVector2D> PlacedLabelCoords;
    for (TActorIterator<AHydeInteractPortalActor> It(W); It; ++It)
    {
        if (It->bConsumed) continue;
        const bool bTactical = (It->PortalKind == EHydePortalKind::ElectrocuteTrap ||
                                It->PortalKind == EHydePortalKind::HideBodyDumpster ||
                                It->PortalKind == EHydePortalKind::PickupWeapon ||
                                It->PortalKind == EHydePortalKind::PoisonStation ||
                                It->PortalKind == EHydePortalKind::HarborBodyDump);
        if (!bTactical) continue;
        const float DistCm = FVector::Dist(MyLoc, It->GetActorLocation());
        if (DistCm > HearingRadius) continue;
        const FVector ScreenPos = Canvas->Project(It->GetActorLocation() + FVector(0.0, 0.0, 75.0));
        if (ScreenPos.Z <= 0.0 || ScreenPos.X < 20.0 || ScreenPos.X > Canvas->SizeX - 20.0 || ScreenPos.Y < 20.0 || ScreenPos.Y > Canvas->SizeY - 20.0) continue;

        const float SX = static_cast<float>(ScreenPos.X);
        float SY = static_cast<float>(ScreenPos.Y);
        for (const FVector2D& Prev : PlacedLabelCoords)
        {
            if (FMath::Abs(SX - Prev.X) < 150.0f * Scale && FMath::Abs(SY - Prev.Y) < 22.0f * Scale)
            {
                SY = Prev.Y + 24.0f * Scale;
            }
        }
        PlacedLabelCoords.Add(FVector2D(SX, SY));

        const FLinearColor Gold(0.95f, 0.78f, 0.28f, 0.94f);
        const float D = 9.0f * Scale;
        DrawLine(SX, SY - D, SX + D, SY, Gold, 1.8f);
        DrawLine(SX + D, SY, SX, SY + D, Gold, 1.8f);
        DrawLine(SX, SY + D, SX - D, SY, Gold, 1.8f);
        DrawLine(SX - D, SY, SX, SY - D, Gold, 1.8f);
        FString ShortTag = It->PromptLabel.Left(28);
        if (It->PortalKind == EHydePortalKind::PoisonStation) ShortTag = TEXT("POISON DINER COFFEE");
        else if (It->PortalKind == EHydePortalKind::PickupWeapon) ShortTag = TEXT("WEAPON PICKUP");
        else if (It->PortalKind == EHydePortalKind::ElectrocuteTrap) ShortTag = TEXT("HIGH-VOLTAGE TRAP");
        else if (It->PortalKind == EHydePortalKind::HideBodyDumpster) ShortTag = TEXT("BODY DUMPSTER");
        else if (It->PortalKind == EHydePortalKind::HarborBodyDump)   ShortTag = TEXT("PIER 14 HARBOR SEAWALL");
        DrawShadowText(FString::Printf(TEXT("%s (%.0fm)"), *ShortTag, DistCm / 100.0f),
                       Gold, SX + 14.0f * Scale, SY - 7.0f * Scale, SmallFont, 0.80f * Scale);
    }

    // Highlight Planted False Evidence Props in Magenta/Amber L-Deduction Sight!
    for (TActorIterator<AHydePhysicsPropActor> It(W); It; ++It)
    {
        if (!It->IsPlantedEvidence()) continue;
        const float DistCm = FVector::Dist(MyLoc, It->GetActorLocation());
        if (DistCm > HearingRadius) continue;
        const FVector ScreenPos = Canvas->Project(It->GetActorLocation() + FVector(0.0, 0.0, 32.0));
        if (ScreenPos.Z <= 0.0) continue;
        const FLinearColor Mag(0.95f, 0.36f, 0.78f, 0.96f);
        DrawShadowText(FString::Printf(TEXT("[PLANTED EVIDENCE · FRAMES %s]"), *It->GetFramedSuspectName().ToUpper()),
                       Mag, static_cast<float>(ScreenPos.X) - 70.0f * Scale, static_cast<float>(ScreenPos.Y) - 12.0f * Scale, SmallFont, 0.80f * Scale);
    }

    // 3. Overheard Whisper Transcript Panel with Animated 12-Bar Acoustic Waveform Equalizer!
    Whispers.Sort([](const FHeardWhisper& A, const FHeardWhisper& B) { return A.DistMeters < B.DistMeters; });
    const int32 ShowCount = FMath::Min(Whispers.Num(), 3);
    const float PanelX = 28.0f * Scale;
    const float PanelY = 128.0f * Scale;
    const float PanelW = 446.0f * Scale;
    const float PanelH = (48.0f + FMath::Max(1, ShowCount) * 46.0f) * Scale;
    DrawGlassCard(PanelX, PanelY, PanelW, PanelH, 9.0f * Scale,
                  FLinearColor(0.040f, 0.070f, 0.108f, 0.88f), FLinearColor(0.34f, 0.82f, 1.0f, 0.75f));
    DrawShadowText(FString::Printf(TEXT("ACTIVE LISTENING  ·  %.0fm ACOUSTIC GAIN"), HearingRadius / 100.0f),
                   FLinearColor(0.42f, 0.88f, 1.0f, 0.98f), PanelX + 14.0f * Scale, PanelY + 10.0f * Scale, SmallFont, 0.86f * Scale);
    // Live animated 12-bar cyan acoustic equalizer waveform right-aligned in header!
    for (int32 b = 0; b < 12; ++b)
    {
        const float WaveH = (4.0f + 11.0f * FMath::Abs(FMath::Sin(TimeSec * 6.4f + b * 0.65f))) * Scale;
        DrawRect(FLinearColor(0.36f, 0.86f, 1.0f, 0.92f),
                 PanelX + PanelW - (86.0f - b * 6.0f) * Scale, PanelY + 24.0f * Scale - WaveH, 3.5f * Scale, WaveH);
    }

    if (ShowCount == 0)
    {
        DrawShadowText(TEXT("Rain drumming on brick & wet asphalt — no voices within range."),
                       FLinearColor(0.76f, 0.82f, 0.88f, 0.92f), PanelX + 14.0f * Scale, PanelY + 38.0f * Scale, SmallFont, 0.84f * Scale);
    }
    for (int32 i = 0; i < ShowCount; ++i)
    {
        const float RowY = PanelY + (36.0f + i * 46.0f) * Scale;
        DrawShadowText(FString::Printf(TEXT("[OVERHEARD · %.0fm] %s"), Whispers[i].DistMeters, *Whispers[i].Speaker),
                       FLinearColor(0.95f, 0.80f, 0.42f, 0.98f), PanelX + 14.0f * Scale, RowY, SmallFont, 0.82f * Scale);
        DrawShadowText(FString::Printf(TEXT("\"%s\""), *Whispers[i].Line.Left(66)),
                       FLinearColor(0.92f, 0.95f, 0.98f, 0.95f), PanelX + 14.0f * Scale, RowY + 16.0f * Scale, SmallFont, 0.82f * Scale);
    }
}

void AHydeHUD::DrawForensicToolsOverlay(UHydeSimSubsystem* Sim, float Scale)
{
    APlayerController* PC = GetOwningPlayerController();
    AHydeCharacter* Char = PC ? Cast<AHydeCharacter>(PC->GetPawn()) : nullptr;
    UWorld* W = GetWorld();
    if (!Char || !W || !Canvas || !Char->IsDetectiveRoleActive()) return;

    UFont* SmallFont = GEngine->GetSmallFont();
    const float TimeSec = W->GetTimeSeconds();
    const float Pulse = 0.80f + 0.20f * FMath::Sin(TimeSec * 4.5f);
    const FLinearColor Cyan(0.28f, 0.88f, 1.0f, 0.92f);
    const FLinearColor LaserRed(1.0f, 0.24f, 0.22f, 0.94f * Pulse);
    const FLinearColor Gold(0.96f, 0.78f, 0.28f, 0.96f);

    // 1. 35MM FORENSIC SLR OPTICAL VIEWFINDER OVERLAY!
    if (Char->IsForensicCameraViewfinderActive())
    {
        const float PadX = Canvas->SizeX * 0.14f;
        const float PadY = Canvas->SizeY * 0.13f;
        const float VX = PadX, VY = PadY;
        const float VW = Canvas->SizeX - PadX * 2.0f;
        const float VH = Canvas->SizeY - PadY * 2.0f;
        const float BL = 28.0f * Scale;
        const FLinearColor CropCol(0.86f, 0.94f, 1.0f, 0.65f);

        // Crisp 4 optical corner framing brackets
        DrawLine(VX, VY, VX + BL, VY, CropCol, 2.0f);
        DrawLine(VX, VY, VX, VY + BL, CropCol, 2.0f);
        DrawLine(VX + VW, VY, VX + VW - BL, VY, CropCol, 2.0f);
        DrawLine(VX + VW, VY, VX + VW, VY + BL, CropCol, 2.0f);
        DrawLine(VX, VY + VH, VX + BL, VY + VH, CropCol, 2.0f);
        DrawLine(VX, VY + VH, VX, VY + VH - BL, CropCol, 2.0f);
        DrawLine(VX + VW, VY + VH, VX + VW - BL, VY + VH, CropCol, 2.0f);
        DrawLine(VX + VW, VY + VH, VX + VW, VY + VH - BL, CropCol, 2.0f);

        // Center optical split-prism focus reticle
        const float CX = Canvas->SizeX * 0.5f;
        const float CY = Canvas->SizeY * 0.5f;
        DrawCircleOutline(CX, CY, 22.0f * Scale, FLinearColor(0.28f, 0.88f, 1.0f, 0.58f), 1.4f, 36);
        DrawLine(CX - 34.0f * Scale, CY, CX - 10.0f * Scale, CY, FLinearColor(0.88f, 0.95f, 1.0f, 0.52f), 1.2f);
        DrawLine(CX + 10.0f * Scale, CY, CX + 34.0f * Scale, CY, FLinearColor(0.88f, 0.95f, 1.0f, 0.52f), 1.2f);
        DrawLine(CX, CY - 34.0f * Scale, CX, CY - 10.0f * Scale, FLinearColor(0.88f, 0.95f, 1.0f, 0.52f), 1.2f);
        DrawLine(CX, CY + 10.0f * Scale, CX, CY + 34.0f * Scale, FLinearColor(0.88f, 0.95f, 1.0f, 0.52f), 1.2f);

        // Sleek optical SLR telemetry strip along bottom of viewfinder
        const FString SlrMeta = FString::Printf(TEXT("35MM FORENSIC SLR  ·  f/2.0  ·  1/125s  ·  ISO 1600  ·  EXHIBITS TAGGED: %02d"), Char->GetTaggedEvidenceCount());
        float MW = 0.0f, MH = 0.0f;
        Canvas->TextSize(SmallFont, SlrMeta, MW, MH, 0.78f * Scale, 0.78f * Scale);
        DrawRoundedPill(CX - MW * 0.5f - 14.0f * Scale, VY + VH - 28.0f * Scale, MW + 28.0f * Scale, 22.0f * Scale, 11.0f * Scale,
                        FLinearColor(0.02f, 0.04f, 0.06f, 0.76f), FLinearColor(0.28f, 0.88f, 1.0f, 0.45f));
        DrawShadowText(SlrMeta, Cyan, CX - MW * 0.5f, VY + VH - 24.0f * Scale, SmallFont, 0.78f * Scale);

        // Brief realistic camera strobe flash decay
        const float FlashA = Char->GetCameraFlashAlpha();
        if (FlashA > 0.02f)
        {
            DrawRect(FLinearColor(0.95f, 0.98f, 1.0f, FlashA * 0.34f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
        }
    }

    // 2. 3D BALLISTIC & ARTERIAL CAST-OFF TRAJECTORY LASER RECONSTRUCTION!
    if (Char->GetActiveDetectiveTool() == EHydeDetectiveTool::TrajectoryLaser)
    {
        for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
        {
            if (!It->IsDowned() || It->IsHiddenInContainer()) continue;
            const FHydeForensicAutopsyRecord& Rec = It->GetForensicAutopsyRecord();
            if (!Rec.bValid) continue;

            const FVector ImpactW = Rec.ImpactPointWorld.IsNearlyZero() ? (It->GetActorLocation() + FVector(0.0, 0.0, 26.0)) : Rec.ImpactPointWorld;
            const FVector OriginW = Rec.BallisticOriginWorld.IsNearlyZero() ? (ImpactW + FVector(-340.0, -90.0, 138.0)) : Rec.BallisticOriginWorld;
            const FVector ProjA = Canvas->Project(OriginW);
            const FVector ProjB = Canvas->Project(ImpactW);
            if (ProjA.Z > 0.0 && ProjB.Z > 0.0)
            {
                // Multi-layer glowing crimson/cyan ballistic laser beam + origin shooter stance marker!
                DrawLine(ProjA.X, ProjA.Y, ProjB.X, ProjB.Y, FLinearColor(1.0f, 0.16f, 0.14f, 0.32f), 7.0f);
                DrawLine(ProjA.X, ProjA.Y, ProjB.X, ProjB.Y, LaserRed, 2.4f);
                DrawLine(ProjA.X, ProjA.Y, ProjB.X, ProjB.Y, FLinearColor(1.0f, 0.88f, 0.86f, 0.85f), 1.0f);

                // Vertical plumb line from shooter firing point straight to spent shell casing on wet pavement!
                const FVector GroundOriginW(OriginW.X, OriginW.Y, 4.0);
                const FVector ProjG = Canvas->Project(GroundOriginW);
                if (ProjG.Z > 0.0)
                {
                    DrawLine(ProjA.X, ProjA.Y, ProjG.X, ProjG.Y, FLinearColor(0.28f, 0.88f, 1.0f, 0.55f), 1.4f);
                    DrawCircleOutline(ProjG.X, ProjG.Y, 12.0f * Scale, Gold, 1.6f, 24);
                    DrawShadowText(TEXT("SPENT .380 BRASS CASING"), Gold, ProjG.X + 14.0f * Scale, ProjG.Y - 7.0f * Scale, SmallFont, 0.74f * Scale);
                }

                DrawCircleOutline(ProjA.X, ProjA.Y, 10.0f * Scale, LaserRed, 1.8f, 24);
                DrawCircleFilled(ProjA.X, ProjA.Y, 3.5f * Scale, FLinearColor(1.0f, 0.92f, 0.90f, 1.0f));
                const float DistM = FVector::Dist(OriginW, ImpactW) / 100.0f;
                const FString OrigTag = FString::Printf(TEXT("FIRING ORIGIN · %.1fm · H=%.2fm"), DistM, (Rec.CulpritMassKg >= 100.0f) ? 1.96f : 1.82f);
                DrawShadowText(OrigTag, LaserRed, ProjA.X - 68.0f * Scale, ProjA.Y - 24.0f * Scale, SmallFont, 0.76f * Scale);

                DrawCircleOutline(ProjB.X, ProjB.Y, 11.0f * Scale, Cyan, 1.8f, 24);
                DrawShadowText(TEXT("ENTRY TRAUMA LOCK"), Cyan, ProjB.X + 14.0f * Scale, ProjB.Y - 8.0f * Scale, SmallFont, 0.76f * Scale);
            }
        }
    }

    // 2B. 395NM UV & LUMINOL LUMINESCENT 3D BOOTPRINT ESCAPE TRAIL (Size 10 · 118 kg Apex Hyde Stride Reconstruction!)
    if (Char->GetActiveDetectiveTool() == EHydeDetectiveTool::UVTorch395nm || Char->GetActiveDetectiveTool() == EHydeDetectiveTool::LuminolSpray)
    {
        for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
        {
            if (!It->IsDowned() || It->IsHiddenInContainer()) continue;
            const FVector BodyPos = It->GetActorLocation();
            if (FVector::Dist2D(Char->GetActorLocation(), BodyPos) > 1200.0f) continue;

            const FLinearColor UvViolet(0.46f, 0.62f, 1.0f, 0.90f * Pulse);
            const FLinearColor UvCyan(0.28f, 0.94f, 1.0f, 0.92f * Pulse);
            const FVector StrideDir = FVector(0.94, 0.34, 0.0).GetSafeNormal();
            const FVector SideDir(-StrideDir.Y, StrideDir.X, 0.0);

            FVector2D PrevScreen(0.0f, 0.0f);
            bool bHasPrev = false;
            for (int32 s = 1; s <= 7; ++s)
            {
                const float SideSign = (s % 2 == 0) ? 16.0f : -16.0f;
                const FVector PrintW = BodyPos + StrideDir * (58.0f * s) + SideDir * SideSign + FVector(0.0, 0.0, 2.5);
                const FVector Proj = Canvas->Project(PrintW);
                if (Proj.Z <= 0.0) continue;

                const float PX = static_cast<float>(Proj.X);
                const float PY = static_cast<float>(Proj.Y);
                const float Fade = FMath::Clamp(1.0f - (s - 1) * 0.09f, 0.35f, 1.0f);
                const FLinearColor StepCol(UvCyan.R, UvCyan.G, UvCyan.B, UvCyan.A * Fade);
                const FLinearColor HaloCol(UvViolet.R, UvViolet.G, UvViolet.B, 0.38f * Fade);

                const FVector HeelW = PrintW - StrideDir * 15.0f;
                const FVector ToeW  = PrintW + StrideDir * 11.0f;
                const FVector ProjHeel = Canvas->Project(HeelW);
                const FVector ProjToe  = Canvas->Project(ToeW);

                // Luminescent 3D-projected UV bootprint (distinct heel pad + forefoot lug silhouette aligned along stride!)
                if (ProjToe.Z > 0.0)
                {
                    DrawCircleFilled(static_cast<float>(ProjToe.X), static_cast<float>(ProjToe.Y), 7.2f * Scale, HaloCol);
                    DrawCircleOutline(static_cast<float>(ProjToe.X), static_cast<float>(ProjToe.Y), 7.6f * Scale, StepCol, 1.5f, 16);
                    DrawCircleFilled(static_cast<float>(ProjToe.X), static_cast<float>(ProjToe.Y), 3.6f * Scale, StepCol);
                }
                if (ProjHeel.Z > 0.0)
                {
                    DrawCircleFilled(static_cast<float>(ProjHeel.X), static_cast<float>(ProjHeel.Y), 4.8f * Scale, HaloCol);
                    DrawCircleOutline(static_cast<float>(ProjHeel.X), static_cast<float>(ProjHeel.Y), 4.6f * Scale, StepCol, 1.3f, 12);
                }
                if (ProjHeel.Z > 0.0 && ProjToe.Z > 0.0)
                {
                    DrawLine(static_cast<float>(ProjHeel.X), static_cast<float>(ProjHeel.Y),
                             static_cast<float>(ProjToe.X), static_cast<float>(ProjToe.Y), StepCol, 2.2f);
                }

                if (bHasPrev)
                {
                    DrawLine(PrevScreen.X, PrevScreen.Y, PX, PY, FLinearColor(0.32f, 0.86f, 1.0f, 0.45f * Fade), 1.4f);
                }
                if (s == 3)
                {
                    DrawShadowText(TEXT("UV BOOTPRINT #03 · 118 KG HYDE STRIDE"), UvCyan, PX + 12.0f * Scale, PY - 10.0f * Scale, SmallFont, 0.72f * Scale);
                }
                else if (s == 7)
                {
                    DrawShadowText(TEXT("ESCAPE VECTOR -> VEHICLE LANE"), Gold, PX + 12.0f * Scale, PY - 10.0f * Scale, SmallFont, 0.72f * Scale);
                }
                PrevScreen = FVector2D(PX, PY);
                bHasPrev = true;
            }
            break;
        }
    }

    // 2C. PASS V41: 3D HOLOGRAPHIC EAST RIVER TIDAL DRIFT ARC & SONAR LOCK (PIER 14 -> DRIFTING WEIGHTED BUNDLE!)
    if (Char->IsHarborSonarScanActive() || (Char->HasHarborBodyDumped() && Char->IsDetectiveRoleActive()))
    {
        const FVector OriginW = Char->GetHarborDumpOriginWorld();
        const FVector TargetW = Char->GetHarborDriftBundleWorld();
        const FLinearColor SonarCyan(0.18f, 0.96f, 0.88f, 0.92f * Pulse);
        const FLinearColor SonarRing(0.24f, 0.82f, 1.0f, 0.62f * Pulse);

        FVector2D PrevPt(0.0f, 0.0f);
        bool bPrev = false;
        const int32 ArcSteps = 12;
        for (int32 i = 0; i <= ArcSteps; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(ArcSteps);
            const FVector CurW = FMath::Lerp(OriginW, TargetW, T)
                               + FVector(0.0, FMath::Sin(T * PI) * 85.0, FMath::Sin(T * PI) * 14.0);
            const FVector Proj = Canvas->Project(CurW);
            if (Proj.Z <= 0.0) { bPrev = false; continue; }
            const float SX = static_cast<float>(Proj.X);
            const float SY = static_cast<float>(Proj.Y);
            if (bPrev)
            {
                DrawLine(PrevPt.X, PrevPt.Y, SX, SY, SonarCyan, 2.2f);
            }
            if (i % 3 == 0 && i > 0 && i < ArcSteps)
            {
                DrawCircleFilled(SX, SY, 3.6f * Scale, SonarCyan);
            }
            PrevPt = FVector2D(SX, SY);
            bPrev = true;
        }

        const FVector ProjOrig = Canvas->Project(OriginW);
        if (ProjOrig.Z > 0.0)
        {
            DrawCircleOutline(static_cast<float>(ProjOrig.X), static_cast<float>(ProjOrig.Y), 14.0f * Scale, Gold, 1.8f, 20);
            DrawShadowText(TEXT("PIER 14 ENTRY SPLASH · 21:43"), Gold,
                           static_cast<float>(ProjOrig.X) + 16.0f * Scale, static_cast<float>(ProjOrig.Y) - 8.0f * Scale, SmallFont, 0.76f * Scale);
        }

        const FVector ProjTarget = Canvas->Project(TargetW + FVector(0.0, 0.0, 12.0));
        if (ProjTarget.Z > 0.0)
        {
            const float TX = static_cast<float>(ProjTarget.X);
            const float TY = static_cast<float>(ProjTarget.Y);
            const float NowTime = GetWorld() ? static_cast<float>(GetWorld()->GetTimeSeconds()) : 0.0f;
            const float PingR = (18.0f + FMath::Fmod(NowTime * 28.0f, 34.0f)) * Scale;
            DrawCircleOutline(TX, TY, 16.0f * Scale, SonarCyan, 2.0f, 24);
            DrawCircleOutline(TX, TY, PingR, SonarRing, 1.4f, 28);
            DrawCircleFilled(TX, TY, 4.2f * Scale, FLinearColor(1.0f, 0.34f, 0.28f, 0.98f));
            DrawShadowText(FString::Printf(TEXT("SONAR LOCK · %s · 4.8m DEPTH · 1.4 KTS EBB"), *Char->GetHarborDumpedVictimName().ToUpper()),
                           SonarCyan, TX + 20.0f * Scale, TY - 10.0f * Scale, SmallFont, 0.78f * Scale);
        }
    }

    // 3. DIEGETIC FORENSIC AUTOPSY & L-LOGIC TRACE ANALYSIS CARD!
    const FHydeForensicInspectionCard& Card = Char->GetActiveInspectionCard();
    if (Card.bVisible)
    {
        const FLinearColor Accent = Card.bAnomalyDetected ? FLinearColor(1.0f, 0.28f, 0.24f, 0.98f) : Cyan;
        const float CardW = 456.0f * Scale;
        const float CardH = (Card.bAnomalyDetected ? 142.0f : 120.0f) * Scale;
        const float CardX = 26.0f * Scale;
        const float CardY = 72.0f * Scale;

        // Crisp pointer line linking 3D evidence anchor cleanly from bottom-right edge of card (avoids crossing player's head!)
        const FVector ProjAnchor = Canvas->Project(Card.AnchorWorldPos);
        if (ProjAnchor.Z > 0.0 && ProjAnchor.X > 10.0 && ProjAnchor.X < Canvas->SizeX - 10.0 && ProjAnchor.Y > 10.0 && ProjAnchor.Y < Canvas->SizeY - 10.0)
        {
            const float LeadX = CardX + CardW * 0.88f;
            const float LeadY = CardY + CardH;
            const float ElbowY = FMath::Lerp(LeadY, static_cast<float>(ProjAnchor.Y), 0.32f);
            DrawLine(LeadX, LeadY, LeadX, ElbowY, FLinearColor(Accent.R, Accent.G, Accent.B, 0.45f), 1.3f);
            DrawLine(LeadX, ElbowY, ProjAnchor.X, ProjAnchor.Y, FLinearColor(Accent.R, Accent.G, Accent.B, 0.55f), 1.4f);
            DrawCircleOutline(ProjAnchor.X, ProjAnchor.Y, 10.0f * Scale, Accent, 1.6f, 24);
            DrawCircleFilled(ProjAnchor.X, ProjAnchor.Y, 3.0f * Scale, FLinearColor(0.98f, 0.99f, 1.0f, 1.0f));
        }

        DrawGlassCard(CardX, CardY, CardW, CardH, 10.0f * Scale, FLinearColor(0.025f, 0.048f, 0.078f, 0.88f), Accent);
        DrawCircleFilled(CardX + 14.0f * Scale, CardY + 17.0f * Scale, 3.5f * Scale, Accent);
        DrawShadowText(Card.HeaderTitle, Accent, CardX + 24.0f * Scale, CardY + 10.0f * Scale, SmallFont, 0.80f * Scale);
        DrawShadowText(Card.SubjectName, FLinearColor(0.96f, 0.98f, 1.0f, 0.98f), CardX + 14.0f * Scale, CardY + 32.0f * Scale, SmallFont, 0.82f * Scale);
        DrawShadowText(Card.TraumaSummary.Left(78), Gold, CardX + 14.0f * Scale, CardY + 52.0f * Scale, SmallFont, 0.74f * Scale);
        DrawShadowText(Card.TraceChemistry.Left(80), FLinearColor(0.76f, 0.88f, 0.98f, 0.94f), CardX + 14.0f * Scale, CardY + 72.0f * Scale, SmallFont, 0.73f * Scale);
        DrawShadowText(Card.SuspectBiomechanics.Left(80), FLinearColor(0.86f, 0.92f, 0.96f, 0.94f), CardX + 14.0f * Scale, CardY + 92.0f * Scale, SmallFont, 0.73f * Scale);
        if (Card.bAnomalyDetected && !Card.LogicAnomalyNote.IsEmpty())
        {
            DrawRoundedPill(CardX + 12.0f * Scale, CardY + 114.0f * Scale, CardW - 24.0f * Scale, 20.0f * Scale, 6.0f * Scale,
                            FLinearColor(0.46f, 0.06f, 0.07f, 0.92f), FLinearColor(1.0f, 0.30f, 0.26f, 0.86f));
            DrawShadowText(Card.LogicAnomalyNote, FLinearColor(1.0f, 0.94f, 0.92f, 1.0f), CardX + 20.0f * Scale, CardY + 117.0f * Scale, SmallFont, 0.72f * Scale);
        }
    }
}

void AHydeHUD::DrawMindsEyeOverlay(UHydeSimSubsystem* Sim, float Scale)
{
    APlayerController* PC = GetOwningPlayerController();
    AHydeCharacter* Char = PC ? Cast<AHydeCharacter>(PC->GetPawn()) : nullptr;
    if (!Char || !Char->IsMindsEyeActive() || !Canvas) return;

    UFont* Font = GEngine->GetMediumFont();
    UFont* SmallFont = GEngine->GetSmallFont();
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
    const float Pulse = 0.82f + 0.18f * FMath::Sin(TimeSec * 4.2f);

    // 4 Chronological 3D Forensic Causality DAG World Nodes anchored directly on Sal's Diner Alley evidence!
    struct FMindsEye3DPoint
    {
        FVector WorldPos;
        const TCHAR* Code;
        const TCHAR* Label;
        const TCHAR* Meta;
    };
    static const FMindsEye3DPoint AlleyNodes[4] = {
        { FVector(4075.0, -22690.0, 178.0), TEXT("01"), TEXT("BREAKER SABOTAGE"), TEXT("T-00:42 · CIRCUIT 1 CUT") },
        { FVector(3785.0, -22675.0,  72.0), TEXT("02"), TEXT("ARTERIAL CAST-OFF"), TEXT("118 KG APEX HYDE ARC") },
        { FVector(3745.0, -22355.0,  22.0), TEXT("03"), TEXT("WIPED LUMINOL POOL"), TEXT("OXIDATION 42s · #9E0B0F -> UV") },
        { FVector(4060.0, -22170.0,  28.0), TEXT("04"), TEXT("HEAVY BOOT EXIT"), TEXT("SIZE 10 · 118 KG STRIDE") }
    };

    TArray<FVector2D> ScreenPts;
    const FLinearColor HolCyan(0.28f, 0.88f, 1.0f, 0.94f * Pulse);
    const FLinearColor HolSilver(0.86f, 0.95f, 1.0f, 0.92f);
    const FLinearColor HolAmber(0.96f, 0.76f, 0.28f, 0.94f);

    for (int32 i = 0; i < 4; ++i)
    {
        const FVector Proj = Canvas->Project(AlleyNodes[i].WorldPos);
        if (Proj.Z > 0.0)
        {
            ScreenPts.Add(FVector2D(Proj.X, Proj.Y));
        }
    }

    // Draw smooth translucent silver-cyan Hermite trajectory arcs linking sequential nodes!
    for (int32 i = 0; i + 1 < ScreenPts.Num(); ++i)
    {
        const FVector2D A = ScreenPts[i];
        const FVector2D B = ScreenPts[i + 1];
        const FVector2D Mid = (A + B) * 0.5f + FVector2D(0.0f, -38.0f * Scale);
        const int32 Steps = 16;
        FVector2D Prev = A;
        for (int32 s = 1; s <= Steps; ++s)
        {
            const float u = static_cast<float>(s) / static_cast<float>(Steps);
            const float inv = 1.0f - u;
            const FVector2D Cur = A * (inv * inv) + Mid * (2.0f * inv * u) + B * (u * u);
            DrawLine(Prev.X, Prev.Y, Cur.X, Cur.Y, HolCyan, 2.4f);
            DrawLine(Prev.X, Prev.Y - 1.5f, Cur.X, Cur.Y - 1.5f, FLinearColor(0.85f, 0.96f, 1.0f, 0.32f), 1.0f);
            Prev = Cur;
        }
    }

    // Draw crisp vector diamonds & callout pins for each projected 3D forensic node!
    for (int32 i = 0; i < ScreenPts.Num() && i < 4; ++i)
    {
        const float SX = static_cast<float>(ScreenPts[i].X);
        const float SY = static_cast<float>(ScreenPts[i].Y);
        const float R = 13.0f * Scale;
        DrawLine(SX, SY - R, SX + R, SY, HolCyan, 2.2f);
        DrawLine(SX + R, SY, SX, SY + R, HolCyan, 2.2f);
        DrawLine(SX, SY + R, SX - R, SY, HolCyan, 2.2f);
        DrawLine(SX - R, SY, SX, SY - R, HolCyan, 2.2f);
        DrawRect(HolSilver, SX - 3.0f, SY - 3.0f, 6.0f, 6.0f);

        const float RawCardX = SX + (i % 2 == 0 ? 18.0f : -214.0f) * Scale;
        const float CardX = FMath::Clamp(RawCardX, 18.0f * Scale, Canvas->SizeX - 216.0f * Scale);
        const float CardY = FMath::Clamp(SY - 24.0f * Scale, 72.0f * Scale, Canvas->SizeY - 76.0f * Scale);
        DrawGlassCard(CardX, CardY, 198.0f * Scale, 42.0f * Scale, 6.0f * Scale,
                      FLinearColor(0.03f, 0.08f, 0.13f, 0.86f), HolCyan);
        DrawShadowText(FString::Printf(TEXT("[%s] %s"), AlleyNodes[i].Code, AlleyNodes[i].Label),
                       HolSilver, CardX + 10.0f * Scale, CardY + 6.0f * Scale, SmallFont, 0.78f * Scale);
        DrawShadowText(AlleyNodes[i].Meta, HolAmber, CardX + 10.0f * Scale, CardY + 22.0f * Scale, SmallFont, 0.74f * Scale);
    }

    // Top-Right Compact Mind's Eye Causality Telemetry Card
    const float BoxW = 368.0f * Scale;
    const float BoxH = 102.0f * Scale;
    const float BoxX = Canvas->SizeX - BoxW - 28.0f * Scale;
    const float BoxY = 24.0f * Scale;
    DrawGlassCard(BoxX, BoxY, BoxW, BoxH, 9.0f * Scale,
                  FLinearColor(0.032f, 0.072f, 0.118f, 0.88f), HolCyan);
    DrawShadowText(TEXT("MIND'S EYE  ·  3D CAUSALITY REPLAY"), HolCyan, BoxX + 14.0f * Scale, BoxY + 10.0f * Scale, Font, 0.86f * Scale);
    DrawShadowText(TEXT("DAG INTEGRITY: ACYCLIC · 4/4 NODES LINKED · ToD ±15s"),
                   HolSilver, BoxX + 14.0f * Scale, BoxY + 34.0f * Scale, SmallFont, 0.80f * Scale);
    DrawShadowText(TEXT("BLOOD OXIDATION: 42s FRESH SCARLET (#9E0B0F -> UV LUMINOL)"),
                   HolAmber, BoxX + 14.0f * Scale, BoxY + 54.0f * Scale, SmallFont, 0.78f * Scale);
    DrawShadowText(TEXT("CULPRIT BIOMECHANICS: 118 KG HYDE MASS · CHEM-06 UV SWEAT"),
                   FLinearColor(0.68f, 0.90f, 1.0f, 0.96f), BoxX + 14.0f * Scale, BoxY + 74.0f * Scale, SmallFont, 0.76f * Scale);
}

void AHydeHUD::DrawConversationPanel(float Scale)
{
    APlayerController* PC = GetOwningPlayerController();
    AHydeCharacter* Char = PC ? Cast<AHydeCharacter>(PC->GetPawn()) : nullptr;
    if (!Char || !Char->IsInConversation() || !Canvas) return;

    AHydeMetaHumanActor* Npc = Char->GetActiveChatNpc();
    if (!Npc) return;

    UFont* Font = GEngine->GetMediumFont();
    UFont* SmallFont = GEngine->GetSmallFont();

    const bool bDetInterrog = Char->IsDetectiveRoleActive();
    const float W = 744.0f * Scale;
    const float H = (bDetInterrog ? 196.0f : 152.0f) * Scale;
    const float X = (Canvas->SizeX - W) * 0.5f;
    const float Y = Canvas->SizeY - H - 24.0f * Scale;

    const FLinearColor CardAccent = bDetInterrog
        ? (Npc->HasFalseConfessionFlag() ? FLinearColor(0.96f, 0.22f, 0.22f, 0.95f) : FLinearColor(0.32f, 0.84f, 1.0f, 0.86f))
        : FLinearColor(0.94f, 0.76f, 0.36f, 0.78f);
    DrawGlassCard(X, Y, W, H, 11.0f * Scale,
                  FLinearColor(0.038f, 0.058f, 0.088f, 0.92f), CardAccent);

    // Stylized Monogram Speaker Avatar Badge (e.g. "PA" for Priya Anand!)
    FString Initials = Npc->GetNpcDisplayName().Left(1).ToUpper();
    int32 SpaceIdx = INDEX_NONE;
    if (Npc->GetNpcDisplayName().FindChar(' ', SpaceIdx) && SpaceIdx + 1 < Npc->GetNpcDisplayName().Len())
        Initials += Npc->GetNpcDisplayName().Mid(SpaceIdx + 1, 1).ToUpper();
    DrawRoundedPill(X + 16.0f * Scale, Y + 12.0f * Scale, 36.0f * Scale, 36.0f * Scale, 18.0f * Scale,
                    FLinearColor(0.18f, 0.14f, 0.08f, 0.96f), CardAccent);
    DrawShadowText(Initials, FLinearColor(0.98f, 0.92f, 0.76f, 1.0f), X + 24.0f * Scale, Y + 21.0f * Scale, SmallFont, 0.98f * Scale);

    const FString Header = FString::Printf(TEXT("%s  ·  %s"), *Npc->GetNpcDisplayName().ToUpper(), *Npc->GetNpcRoleLabel().ToUpper());
    DrawShadowText(Header, CardAccent, X + 62.0f * Scale, Y + 14.0f * Scale, Font, 0.96f * Scale);
    const FString SubHeader = bDetInterrog
        ? (Npc->HasAlibiContradiction() ? TEXT("ALIBI CONTRADICTION · [1] SHATTER COVER") : TEXT("INTERROGATION  ·  COMPLIANCE VS. PANIC"))
        : TEXT("NOIR DIALOGUE  ·  [D-PAD / 1-4] CHOOSE");
    const FLinearColor SubCol = (bDetInterrog && Npc->HasAlibiContradiction())
        ? FLinearColor(1.0f, 0.34f, 0.26f, 0.98f)
        : FLinearColor(0.64f, 0.74f, 0.84f, 0.92f);
    DrawShadowText(SubHeader, SubCol, X + W - 284.0f * Scale, Y + 18.0f * Scale, SmallFont, 0.80f * Scale);

    // Dual-Axis Compliance vs. Panic + Cardiac BPM + Precinct Morale Telemetry Bar (Detective Interrogation!)
    float QuoteOffsetY = 42.0f;
    if (bDetInterrog)
    {
        const float Comp = Npc->GetInterrogationCompliance();
        const float Panic = Npc->GetInterrogationPanic();
        const float Bpm = Npc->GetCardiacBpm();
        float Morale = 0.85f;
        if (UGameInstance* GI = GetGameInstance())
            if (UHydeSimSubsystem* SimSub = GI->GetSubsystem<UHydeSimSubsystem>())
                Morale = SimSub->GetPrecinctMorale();

        const float BarRowY = Y + 44.0f * Scale;
        const float BarW = 165.0f * Scale;
        DrawShadowText(FString::Printf(TEXT("COMPLIANCE %d%%"), FMath::RoundToInt(Comp * 100.0f)),
                       FLinearColor(0.36f, 0.86f, 1.0f, 0.98f), X + 62.0f * Scale, BarRowY - 2.0f * Scale, SmallFont, 0.76f * Scale);
        DrawRect(FLinearColor(0.10f, 0.14f, 0.20f, 0.95f), X + 62.0f * Scale, BarRowY + 14.0f * Scale, BarW, 7.0f * Scale);
        DrawRect(FLinearColor(0.32f, 0.84f, 1.0f, 0.98f), X + 62.0f * Scale, BarRowY + 14.0f * Scale, BarW * Comp, 7.0f * Scale);

        DrawShadowText(FString::Printf(TEXT("PANIC %d%%  ·  %.0f BPM"), FMath::RoundToInt(Panic * 100.0f), Bpm),
                       FLinearColor(0.98f, 0.30f, 0.26f, 0.98f), X + 244.0f * Scale, BarRowY - 2.0f * Scale, SmallFont, 0.76f * Scale);
        DrawRect(FLinearColor(0.10f, 0.14f, 0.20f, 0.95f), X + 244.0f * Scale, BarRowY + 14.0f * Scale, BarW, 7.0f * Scale);
        DrawRect(FLinearColor(0.96f, 0.24f, 0.22f, 0.98f), X + 244.0f * Scale, BarRowY + 14.0f * Scale, BarW * Panic, 7.0f * Scale);

        const FLinearColor MorCol = (Morale < 0.45f) ? FLinearColor(0.98f, 0.34f, 0.24f, 1.0f) : FLinearColor(0.94f, 0.78f, 0.34f, 0.96f);
        DrawShadowText(FString::Printf(TEXT("PRECINCT MORALE %d%%"), FMath::RoundToInt(Morale * 100.0f)),
                       MorCol, X + 428.0f * Scale, BarRowY - 2.0f * Scale, SmallFont, 0.76f * Scale);
        if (Npc->HasFalseConfessionFlag() || (Panic >= 0.75f && Comp < 0.60f))
        {
            DrawRoundedPill(X + 428.0f * Scale, BarRowY + 12.0f * Scale, 294.0f * Scale, 20.0f * Scale, 5.0f * Scale,
                            FLinearColor(0.48f, 0.06f, 0.08f, 0.95f), FLinearColor(1.0f, 0.28f, 0.26f, 0.98f));
            DrawShadowText(TEXT("! SYNTHETIC FALSE CONFESSION RISK !"),
                           FLinearColor(1.0f, 0.92f, 0.90f, 1.0f), X + 440.0f * Scale, BarRowY + 15.0f * Scale, SmallFont, 0.76f * Scale);
        }
        QuoteOffsetY = 82.0f;
    }

    // Clean 2-line wrap for NPC quote (avoid double-quoting if already formatted with speaker quotes!)
    FString RawLine = Char->GetLastChatNpcLine();
    int32 ColonIdx = INDEX_NONE;
    if (RawLine.FindChar(':', ColonIdx) && ColonIdx > 0 && ColonIdx < 28)
    {
        RawLine = RawLine.Mid(ColonIdx + 1).TrimStartAndEnd();
    }
    RawLine.TrimCharInline(TEXT('"'), nullptr);
    FString Line1 = RawLine;
    FString Line2;
    if (RawLine.Len() > 80)
    {
        int32 SplitIdx = 80;
        for (int32 k = 80; k >= 48; --k)
        {
            if (RawLine[k] == ' ') { SplitIdx = k; break; }
        }
        Line1 = RawLine.Left(SplitIdx);
        Line2 = RawLine.Mid(SplitIdx + 1).Left(84);
    }
    DrawShadowText(FString::Printf(TEXT("\"%s%s"), *Line1, Line2.IsEmpty() ? TEXT("\"") : TEXT("")),
                   FLinearColor(0.96f, 0.97f, 0.99f, 0.98f), X + 62.0f * Scale, Y + QuoteOffsetY * Scale, SmallFont, 0.92f * Scale);
    if (!Line2.IsEmpty())
    {
        DrawShadowText(FString::Printf(TEXT("%s\""), *Line2),
                       FLinearColor(0.96f, 0.97f, 0.99f, 0.98f), X + 62.0f * Scale, Y + (QuoteOffsetY + 19.0f) * Scale, SmallFont, 0.92f * Scale);
    }

    // 4 Tactile Choice Cards with glowing left accent bars (Controller D-Pad + Keyboard 1-4!)
    const float BtnY = Y + (bDetInterrog ? 142.0f : 98.0f) * Scale;
    const float BtnH = 38.0f * Scale;
    const TCHAR* ChoiceTexts[4] = {
        bDetInterrog ? TEXT("[1] Evidence (COMP+)") : TEXT("[1] Question (INTEL)"),
        bDetInterrog ? TEXT("[2] Immunity (SAFE)")  : TEXT("[2] Intimidate (PWR)"),
        bDetInterrog ? TEXT("[3] 30Hz Strobe (PANIC!)") : TEXT("[3] Threaten (RAGE)"),
        bDetInterrog ? TEXT("[4] End Session") : TEXT("[4] Walk Away")
    };
    const FLinearColor ChoiceAccents[4] = {
        FLinearColor(0.32f, 0.78f, 0.98f, 0.94f),
        FLinearColor(0.94f, 0.66f, 0.22f, 0.94f),
        FLinearColor(0.96f, 0.24f, 0.20f, 0.96f),
        FLinearColor(0.56f, 0.64f, 0.74f, 0.72f)
    };
    const float BtnW = 169.0f * Scale;
    const float Gap = 11.0f * Scale;
    for (int32 i = 0; i < 4; ++i)
    {
        const float BX = X + 18.0f * Scale + i * (BtnW + Gap);
        const FLinearColor Bg(ChoiceAccents[i].R * 0.16f, ChoiceAccents[i].G * 0.16f, ChoiceAccents[i].B * 0.16f, 0.90f);
        DrawRoundedPill(BX, BtnY, BtnW, BtnH, 7.0f * Scale, Bg, ChoiceAccents[i]);
        DrawRect(ChoiceAccents[i], BX + 2.0f, BtnY + 6.0f * Scale, 3.0f * Scale, BtnH - 12.0f * Scale);
        DrawShadowText(ChoiceTexts[i], FLinearColor(0.97f, 0.98f, 1.0f, 0.98f),
                       BX + 10.0f * Scale, BtnY + 11.0f * Scale, SmallFont, 0.80f * Scale);
    }
}

void AHydeHUD::DrawStatusPanel(UHydeSimSubsystem* Sim, float Scale)
{
    UFont* SmallFont = GEngine->GetSmallFont();
    const bool bDet = (Sim->GetCurrentRole() == EHydePlayerRole::Detective);

    // Determine live world position & dynamic Redhook neighborhood name!
    FVector RefLoc(160.0, -245.0, 94.0);
    bool bLocalBloodyNow = false;
    bool bLocalDrivingNow = false;
    bool bDraggingNow = false;
    EHydePersonaMode Mode = EHydePersonaMode::Intelligence;
    FString ExplicitLoc;
    if (APlayerController* PC = GetOwningPlayerController())
    {
        if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
        {
            RefLoc = Char->GetActorLocation();
            ExplicitLoc = Char->GetCurrentLocationLabel();
            bLocalBloodyNow = Char->IsLocallyBloody();
            bLocalDrivingNow = Char->IsDrivingLocalVehicle();
            bDraggingNow = Char->IsDraggingBody();
            Mode = Char->GetHydePersonaMode();
            if (bDet && Char->IsHidden() && PC->PlayerCameraManager)
            {
                RefLoc = PC->PlayerCameraManager->GetCameraLocation();
            }
        }
    }

    FString District = TEXT("CORLISS COLLEGE");
    const bool bInPrecinctRoom = (RefLoc.X >= 3420.0 && RefLoc.X <= 4780.0 && RefLoc.Y >= 6220.0 && RefLoc.Y <= 7400.0);
    const bool bInCorlissLab   = (RefLoc.X >= 820.0  && RefLoc.X <= 2080.0 && RefLoc.Y >= -6760.0 && RefLoc.Y <= -5640.0);
    const bool bInHicksBodega  = (RefLoc.X >= -4800.0 && RefLoc.X <= -3600.0 && RefLoc.Y >= -15100.0 && RefLoc.Y <= -13900.0);
    if (RefLoc.Z > 850.0)         District = (FVector2D::Distance(FVector2D(RefLoc.X, RefLoc.Y), FVector2D(3160.0, -1120.0)) < 550.0) ? TEXT("CORLISS BELFRY") : TEXT("CORLISS ROOFTOPS");
    else if (RefLoc.Y < -30000.0) District = TEXT("REDHOOK SUBWAY");
    else if (bInHicksBodega)      District = TEXT("24HR BODEGA INTERIOR");
    else if (RefLoc.Y < -10000.0) District = (RefLoc.X >= 4900.0 && RefLoc.X <= 5650.0 && (RefLoc.Y + 18000.0) >= -4920.0 && (RefLoc.Y + 18000.0) <= -4160.0) ? TEXT("SAL'S DINER INTERIOR") : TEXT("SAL'S DINER ALLEY");
    else if (bInCorlissLab)       District = TEXT("CORLISS ALCHEMY LAB");
    else if (bInPrecinctRoom)     District = TEXT("PRECINCT 76 INTERIOR");
    else if (RefLoc.Y >= 4750.0)  District = TEXT("VANGUARD STREET");
    else if (RefLoc.Y <= -4350.0) District = TEXT("MERCER STREET");
    else if (RefLoc.X <= -3300.0) District = TEXT("HICKS STREET");
    else if (RefLoc.X >= 9200.0)  District = TEXT("WATERFRONT PIERS");
    else if (RefLoc.X >= 3250.0 && RefLoc.X <= 5400.0 && RefLoc.Y < -650.0) District = TEXT("RAVENHILL PARK");
    else if (RefLoc.X >= 3250.0 && RefLoc.X <= 5400.0 && RefLoc.Y > 650.0)  District = TEXT("ASHGROVE PRECINCT");
    else if (RefLoc.X >= 3200.0 && RefLoc.X <= 4900.0)                      District = TEXT("ASHGROVE CROSSROADS");
    else if (ExplicitLoc.Contains(TEXT("Waterfront")))                      District = TEXT("WATERFRONT PIERS");
    else if (ExplicitLoc.Contains(TEXT("Ravenhill")))                       District = TEXT("RAVENHILL PARK");

    // Live GTA-paced Redhook clock & Dynamic Weather Phase (syncs cleanly with AHydeWorldDirector!)
    static int64 InitialSimSec = -1;
    const int64 SimSec = static_cast<int64>(Sim->GetRawWorld().Now());
    if (InitialSimSec < 0) InitialSimSec = SimSec;
    const int64 ElapsedSec = FMath::Max<int64>(0, SimSec - InitialSimSec) / 12;
    const int64 OffsetSec = (21 * 3600) + (40 * 60) + ElapsedSec;
    const int32 Hour = static_cast<int32>((OffsetSec / 3600) % 24);
    const int32 Min  = static_cast<int32>((OffsetSec / 60) % 60);
    FString ClockStr = FString::Printf(TEXT("%02d:%02d"), Hour, Min);
    FString WeatherStr = Sim->GetWeatherName().IsEmpty() ? TEXT("RAIN") : Sim->GetWeatherName().ToUpper();
    if (UWorld* W = GetWorld())
    {
        if (TActorIterator<AHydeWorldDirector> DIt(W); DIt)
        {
            if (DIt->IsDynamicWeatherOverrideActive())
            {
                ClockStr = DIt->GetWeatherClockOverride();
                WeatherStr = DIt->GetWeatherPhaseLabel();
            }
        }
    }

    const FString RoleWord = bDet ? TEXT("DETECTIVE") : ((Mode == EHydePersonaMode::Rage) ? TEXT("HYDE") : TEXT("JEKYLL"));
    const FLinearColor RoleCol = bDet
        ? FLinearColor(0.28f, 0.86f, 1.0f, 1.0f)
        : ((Mode == EHydePersonaMode::Rage)
            ? FLinearColor(0.98f, 0.24f, 0.22f, 1.0f)
            : ((Mode == EHydePersonaMode::Power)
                ? FLinearColor(0.95f, 0.70f, 0.26f, 1.0f)
                : FLinearColor(0.70f, 0.86f, 1.0f, 1.0f)));

    const FString MidText = FString::Printf(TEXT("%s  ·  %s  ·  %s"), *ClockStr, *WeatherStr, *District);
    const float FontS = 0.84f * Scale;
    float RoleW = 0.0f, RoleH = 0.0f, MidW = 0.0f, MidH = 0.0f;
    Canvas->TextSize(SmallFont, RoleWord, RoleW, RoleH, FontS, FontS);
    Canvas->TextSize(SmallFont, MidText,  MidW,  MidH,  FontS, FontS);

    const int32 Heat = bDet ? FMath::Max(2, Sim->GetHeatLevel()) : Sim->GetHeatLevel();
    const float PipAreaW = 54.0f * Scale;
    const float X = 26.0f * Scale;
    const float Y = 22.0f * Scale;
    const float PillH = 32.0f * Scale;
    const float PillW = 24.0f * Scale + RoleW + 14.0f * Scale + MidW + 16.0f * Scale + PipAreaW + 12.0f * Scale;

    // ONE ultra-sleek frosted obsidian top-left floating pill (replaces 3 stacked boxes!)
    DrawRoundedPill(X, Y, PillW, PillH, PillH * 0.48f,
                    FLinearColor(0.028f, 0.044f, 0.068f, 0.78f),
                    FLinearColor(RoleCol.R * 0.55f, RoleCol.G * 0.55f, RoleCol.B * 0.55f, 0.34f));
    DrawLine(X + PillH * 0.48f, Y + 1.0f, X + PillW - PillH * 0.48f, Y + 1.0f, FLinearColor(0.92f, 0.96f, 1.0f, 0.16f), 1.0f);

    // Glowing role dot
    DrawCircleFilled(X + 14.0f * Scale, Y + PillH * 0.5f, 3.8f * Scale, RoleCol);
    const float TextY = Y + (PillH - MidH) * 0.5f - 1.0f * Scale;
    DrawShadowText(RoleWord, RoleCol, X + 24.0f * Scale, TextY, SmallFont, FontS);
    DrawShadowText(TEXT("·"), FLinearColor(0.50f, 0.58f, 0.68f, 0.72f), X + 28.0f * Scale + RoleW, TextY, SmallFont, FontS);
    DrawShadowText(MidText, FLinearColor(0.92f, 0.95f, 0.98f, 0.96f), X + 38.0f * Scale + RoleW, TextY, SmallFont, FontS);

    // Inline minimalist 5-pip Heat indicator (quiet hairline when 0, warm crimson escalation when active!)
    const float PipStartX = X + PillW - PipAreaW - 10.0f * Scale;
    const float PipY = Y + PillH * 0.5f - 2.0f * Scale;
    for (int32 p = 0; p < 5; ++p)
    {
        const bool bLit = (p < Heat);
        const FLinearColor PipCol = bLit
            ? (bDet ? FLinearColor(0.28f, 0.86f, 1.0f, 0.96f) : FLinearColor(0.98f, 0.30f, 0.22f, 0.98f))
            : FLinearColor(0.46f, 0.54f, 0.64f, 0.24f);
        DrawRect(PipCol, PipStartX + p * 10.5f * Scale, PipY, 7.5f * Scale, 4.0f * Scale);
    }

    // Acute alert micro-pill ONLY when bloody, blackout, or dragging a body!
    const bool bAlert = !bDet && (Sim->IsPlayerBloody() || bLocalBloodyNow || bDraggingNow || Sim->IsDistrictBlackedOut(0));
    if (bAlert)
    {
        FString Chip;
        if (Sim->IsPlayerBloody() || bLocalBloodyNow) Chip += TEXT("BLOODY COAT");
        if (bDraggingNow) Chip += (Chip.IsEmpty() ? TEXT("DRAGGING BODY") : TEXT("  ·  DRAGGING"));
        if (Sim->IsDistrictBlackedOut(0)) Chip += (Chip.IsEmpty() ? TEXT("GRID BLACKOUT") : TEXT("  ·  BLACKOUT"));
        float CW = 0.0f, CH = 0.0f;
        Canvas->TextSize(SmallFont, Chip, CW, CH, 0.76f * Scale, 0.76f * Scale);
        const float AlertY = Y + PillH + 6.0f * Scale;
        DrawRoundedPill(X, AlertY, CW + 24.0f * Scale, 22.0f * Scale, 11.0f * Scale,
                        FLinearColor(0.42f, 0.06f, 0.07f, 0.84f), FLinearColor(0.96f, 0.28f, 0.24f, 0.62f));
        DrawShadowText(Chip, FLinearColor(0.98f, 0.93f, 0.90f, 1.0f), X + 12.0f * Scale, AlertY + 4.0f * Scale, SmallFont, 0.76f * Scale);
    }
}

void AHydeHUD::DrawMinimap(UHydeSimSubsystem* Sim, float Scale)
{
    // STUNNING MODERN ROTATING CIRCULAR TACTICAL RADAR (Works cleanly in BOTH Hyde & Detective Modes!)
    UWorld* W = GetWorld();
    APlayerController* PC = GetOwningPlayerController();
    AHydeCharacter* Char = PC ? Cast<AHydeCharacter>(PC->GetPawn()) : nullptr;
    const bool bDet = (Sim->GetCurrentRole() == EHydePlayerRole::Detective);

    FVector CenterWorld(160.0, -245.0, 94.0);
    float CamYawDeg = 2.5f;
    EHydePersonaMode Mode = EHydePersonaMode::Intelligence;
    if (Char)
    {
        CenterWorld = Char->GetActorLocation();
        Mode = Char->GetHydePersonaMode();
    }
    if (PC && PC->PlayerCameraManager)
    {
        CamYawDeg = PC->PlayerCameraManager->GetCameraRotation().Yaw;
        if (bDet && (!Char || Char->IsHidden()))
        {
            CenterWorld = PC->PlayerCameraManager->GetCameraLocation();
        }
    }

    const float R = 74.0f * Scale;
    const float CX = Canvas->SizeX - R - 26.0f * Scale;
    const float CY = R + 22.0f * Scale;
    const float InnerR = R - 2.5f * Scale;
    const bool bPrecinctInt = (CenterWorld.X >= 3420.0 && CenterWorld.X <= 4780.0 && CenterWorld.Y >= 6220.0 && CenterWorld.Y <= 7400.0);
    const bool bCorlissLab  = (CenterWorld.X >= 820.0  && CenterWorld.X <= 2080.0 && CenterWorld.Y >= -6760.0 && CenterWorld.Y <= -5640.0);
    const bool bBodegaInt   = (CenterWorld.X >= -4800.0 && CenterWorld.X <= -3600.0 && CenterWorld.Y >= -15100.0 && CenterWorld.Y <= -13900.0);
    const bool bSubwayInt   = (CenterWorld.Y < -30000.0);
    const bool bZone2Alley  = (CenterWorld.Y < -10000.0 && !bSubwayInt && !bBodegaInt);
    const float RadarRangeCm = (bPrecinctInt || bCorlissLab || bBodegaInt) ? 1400.0f : (bSubwayInt ? 2200.0f : (bZone2Alley ? 3600.0f : 6600.0f));
    const float WorldToPx = InnerR / RadarRangeCm;

    const FLinearColor RoleAccent = bDet
        ? FLinearColor(0.28f, 0.86f, 1.0f, 0.92f)
        : ((Mode == EHydePersonaMode::Rage)
            ? FLinearColor(0.96f, 0.24f, 0.22f, 0.94f)
            : ((Mode == EHydePersonaMode::Power)
                ? FLinearColor(0.94f, 0.68f, 0.24f, 0.92f)
                : FLinearColor(0.58f, 0.78f, 0.94f, 0.88f)));

    // 1. Soft dark obsidian shadow halo + circular glass disc base
    DrawCircleFilled(CX, CY, R + 3.5f * Scale, FLinearColor(0.012f, 0.018f, 0.028f, 0.52f));
    DrawCircleFilled(CX, CY, R, FLinearColor(0.025f, 0.042f, 0.065f, 0.88f));

    // 2. Live Camera-Yaw-Rotated Run-Length-Encoded Vector Cartography (2px crisp resolution!)
    const float YawRad = FMath::DegreesToRadians(CamYawDeg);
    const float FwdX = FMath::Cos(YawRad);
    const float FwdY = FMath::Sin(YawRad);
    const float RightX = -FwdY;
    const float RightY =  FwdX;

    auto ClassifyTerrain = [bZone2Alley, bPrecinctInt, bCorlissLab, bSubwayInt, bBodegaInt](float WX, float WY) -> uint8
    {
        if (bBodegaInt)
        {
            // South Redhook 24HR Bodega Interior Floorplan (X=-4700..-3700, Y=-14930..-14070)
            if (WX >= -3980.0f && WX <= -3720.0f && WY >= -14580.0f && WY <= -14180.0f) return 6; // Checkout counter & CRT VHS Deck!
            if (WX >= -4540.0f && WX <= -3960.0f && WY >= -14180.0f && WY <= -14070.0f) return 4; // Illuminated Cold Beverage Coolers!
            if (WX >= -4680.0f && WX <= -3720.0f && WY >= -14910.0f && WY <= -14080.0f) return 1; // Tiled customer floor
            if (WX >= -4760.0f && WX <= -3640.0f && WY >= -14990.0f && WY <= -14010.0f) return 2; // Exterior brick shell
            return 0;
        }
        if (bSubwayInt)
        {
            // Redhook Underground Subway Station Floorplan (Platform + Deep Track Trench + Express Train!)
            const float YRel = WY + 36000.0f;
            if (WX >= -400.0f && WX <= 3400.0f && YRel >= 260.0f && YRel <= 920.0f) return 4; // Recessed subway rail track trench
            if (WX >= -400.0f && WX <= 3400.0f && YRel >= -520.0f && YRel <= 260.0f) return 1; // Tiled passenger platform
            if (WX >= -520.0f && WX <= 3520.0f && YRel >= -600.0f && YRel <= 1040.0f) return 2; // Concrete tunnel walls
            return 0;
        }
        if (bPrecinctInt)
        {
            // Ashgrove Precinct 76th Interior Floorplan (X=3500..4700, Y=6250..7350)
            if (WX >= 4320.0f && WX <= 4680.0f && WY >= 6620.0f && WY <= 7280.0f) return 6; // East Evidence Vault Cage!
            if (WX >= 3520.0f && WX <= 3900.0f && WY >= 6680.0f && WY <= 7280.0f) return 3; // West Noir Interrogation Suite!
            if (WX >= 3520.0f && WX <= 4680.0f && WY >= 6280.0f && WY <= 7320.0f) return 1; // Precinct Main Lobby Hall
            if (WX >= 3440.0f && WX <= 4760.0f && WY >= 6200.0f && WY <= 7400.0f) return 2; // Exterior stone walls
            return 0;
        }
        if (bCorlissLab)
        {
            // Corliss College Hall & Jekyll-Hyde Alchemy Lab Floorplan (X=900..2000, Y=-6680..-5720)
            if (WX >= 1020.0f && WX <= 1380.0f && WY >= -6460.0f && WY <= -6020.0f) return 3; // Alchemy Distillation Bench Wing!
            if (WX >= 900.0f && WX <= 2000.0f && WY >= -6680.0f && WY <= -5720.0f) return 1; // Academic Foyer Hall
            if (WX >= 840.0f && WX <= 2060.0f && WY >= -6740.0f && WY <= -5660.0f) return 2; // Brick & Oak Perimeter Walls
            return 0;
        }
        if (bZone2Alley)
        {
            // Sal's Diner Alley & Ashgrove Cross-Street (Y shifted by -18000)
            const float YRel = WY + 18000.0f;
            if (WX >= 4900.0f && WX <= 5650.0f && YRel >= -4920.0f && YRel <= -4160.0f) return 6; // Sal's Diner landmark!
            if (WX >= 4620.0f && WX <= 7300.0f && YRel >= -6600.0f && YRel <= -1800.0f) return 1; // Ashgrove Cross-Street
            if (WX >= 2500.0f && WX <= 4700.0f && YRel >= -4720.0f && YRel <= -3760.0f) return 1; // Sal's Cobble Alley
            if (WX >= 2600.0f && WX <= 4620.0f && (YRel < -4720.0f || YRel > -3760.0f)) return 2; // Alley brick walls
            if (WX >= 7300.0f && WX <= 9600.0f) return 2; // East tenements
            return 0;
        }
        // Main Multi-District Open-World Redhook City!
        // East River Harbor Water & Finger Piers
        if (WX > 11750.0f)
        {
            if (WX <= 13600.0f && ((WY >= -1150.0f && WY <= -420.0f) || (WY >= 420.0f && WY <= 1150.0f))) return 5; // Timber Finger Piers!
            return 4; // Deep midnight East River water!
        }
        if (WX > 10550.0f && FMath::Abs(WY) > 6400.0f) return 4; // Outer harbor water beyond flanking coastal quays
        // Waterfront Cutter's Row Timber Apron & Extended Coastal Quays
        if (WX >= 10300.0f && WX <= 11750.0f && FMath::Abs(WY) <= 6400.0f) return 5;
        // Main Paved Avenues: Corliss Ave (Y=0), Vanguard St (Y=+5550), Mercer St (Y=-5080), Ashgrove Blvd (X=4100), Hicks St (X=-4100) & Waterfront Drive (X=9940)!
        if (FMath::Abs(WY) <= 620.0f && WX >= -3500.0f && WX <= 10400.0f) return 1;
        if (FMath::Abs(WY - 5550.0f) <= 520.0f && WX >= -4650.0f && WX <= 10400.0f) return 1;
        if (FMath::Abs(WY + 5080.0f) <= 500.0f && WX >= -4650.0f && WX <= 10400.0f) return 1;
        if (WX >= 3650.0f && WX <= 4550.0f && WY >= -5600.0f && WY <= 4100.0f) return 1;
        if (WX >= -4620.0f && WX <= -3580.0f && WY >= -5800.0f && WY <= 6200.0f) return 1;
        if (WX >= 9500.0f && WX <= 10380.0f && WY >= -6000.0f && WY <= 6400.0f) return 1;
        // Ravenhill Park & Gaslamp Promenade (Nocturnal Pine Green!)
        if (WX >= 4680.0f && WX <= 7900.0f && WY >= -3800.0f && WY <= -880.0f) return 3;
        if (WX >= 1500.0f && WX <= 3550.0f && WY >= -3500.0f && WY <= -1350.0f) return 3;
        // Ashgrove Precinct 76th Street Wing (Subtle Civic Cobalt!)
        if (WX >= 3350.0f && WX <= 4850.0f && WY >= 2850.0f && WY <= 4900.0f) return 6;
        // Multi-Block Brooklyn Architectural Footprints (Double-Deep Corliss, Vanguard, Mercer, Hicks & Harbor Warehouses!)
        if (WX >= -3400.0f && WX <= 3550.0f && WY >= -4450.0f && WY <= -840.0f) return 2;
        if (WX >= -3400.0f && WX <= 3550.0f && WY >= 840.0f  && WY <= 4900.0f) return 2;
        if (WX >= 4680.0f && WX <= 9400.0f && WY >= 840.0f  && WY <= 4900.0f) return 2;
        if (WX >= 7900.0f && WX <= 9400.0f && WY >= -4450.0f && WY <= -840.0f) return 2;
        if (WX >= -4600.0f && WX <= 9800.0f && WY >= 6200.0f && WY <= 7250.0f) return 2;
        if (WX >= -4600.0f && WX <= 9800.0f && WY <= -5700.0f && WY >= -6750.0f) return 2;
        if (WX >= -5750.0f && WX <= -4800.0f && WY >= -5600.0f && WY <= 5600.0f) return 2;
        return 0;
    };

    static const FLinearColor TerrainPalette[7] = {
        FLinearColor(0.025f, 0.042f, 0.065f, 0.00f), // 0: Void (uses disc base)
        FLinearColor(0.145f, 0.205f, 0.275f, 0.92f), // 1: Wet Asphalt Road / Cross-Avenue
        FLinearColor(0.068f, 0.102f, 0.145f, 0.94f), // 2: Brownstone / Brick City Block
        FLinearColor(0.048f, 0.132f, 0.108f, 0.90f), // 3: Ravenhill Park Nocturnal Pine
        FLinearColor(0.026f, 0.098f, 0.155f, 0.94f), // 4: East River Harbor Water
        FLinearColor(0.115f, 0.145f, 0.185f, 0.92f), // 5: Waterfront Timber Pier Apron
        FLinearColor(0.088f, 0.175f, 0.265f, 0.94f)  // 6: Civic Landmark (Precinct / Sal's Diner)
    };

    const float Step = FMath::Max(2.0f, 2.0f * Scale);
    const float InvWorldToPx = 1.0f / WorldToPx;
    for (float ry = -InnerR; ry <= InnerR; ry += Step)
    {
        const float HalfRowW = FMath::Sqrt(FMath::Max(0.0f, InnerR * InnerR - ry * ry));
        if (HalfRowW < 1.0f) continue;
        const float LocalFwd = -ry * InvWorldToPx;
        const float BaseWX = static_cast<float>(CenterWorld.X) + LocalFwd * FwdX;
        const float BaseWY = static_cast<float>(CenterWorld.Y) + LocalFwd * FwdY;

        uint8 CurId = 0;
        float RunStartX = -HalfRowW;
        for (float rx = -HalfRowW; rx <= HalfRowW; rx += Step)
        {
            const float LocalRight = rx * InvWorldToPx;
            const float WX = BaseWX + LocalRight * RightX;
            const float WY = BaseWY + LocalRight * RightY;
            const uint8 Id = ClassifyTerrain(WX, WY);
            if (Id != CurId)
            {
                if (CurId != 0 && rx > RunStartX)
                {
                    DrawRect(TerrainPalette[CurId], CX + RunStartX, CY + ry, (rx - RunStartX) + 0.5f, Step + 0.5f);
                }
                CurId = Id;
                RunStartX = rx;
            }
        }
        if (CurId != 0 && HalfRowW > RunStartX)
        {
            DrawRect(TerrainPalette[CurId], CX + RunStartX, CY + ry, (HalfRowW - RunStartX) + 0.5f, Step + 0.5f);
        }
    }

    auto ProjectWorldToRadar = [&](const FVector& WPos, FVector2D& OutPt) -> bool
    {
        const float dx = static_cast<float>(WPos.X - CenterWorld.X);
        const float dy = static_cast<float>(WPos.Y - CenterWorld.Y);
        const float lr = dx * RightX + dy * RightY;
        const float lf = dx * FwdX   + dy * FwdY;
        OutPt = FVector2D(CX + lr * WorldToPx, CY - lf * WorldToPx);
        return (FVector2D::DistSquared(OutPt, FVector2D(CX, CY)) <= (InnerR - 3.0f) * (InnerR - 3.0f));
    };

    // 3. Crisp Street Centerlines & Glowing East River Pier Edge
    if (!bZone2Alley && !bPrecinctInt && !bCorlissLab)
    {
        FVector2D A, B;
        ProjectWorldToRadar(FVector(-1000.0, 0.0, 0.0), A);
        ProjectWorldToRadar(FVector(10400.0, 0.0, 0.0), B);
        DrawClippedRadarSegment(CX, CY, InnerR - 1.0f, A, B, FLinearColor(0.86f, 0.72f, 0.34f, 0.28f), 1.0f);

        ProjectWorldToRadar(FVector(4100.0, -5200.0, 0.0), A);
        ProjectWorldToRadar(FVector(4100.0,  5200.0, 0.0), B);
        DrawClippedRadarSegment(CX, CY, InnerR - 1.0f, A, B, FLinearColor(0.70f, 0.82f, 0.94f, 0.24f), 1.0f);

        ProjectWorldToRadar(FVector(11750.0, -3000.0, 0.0), A);
        ProjectWorldToRadar(FVector(11750.0,  3000.0, 0.0), B);
        DrawClippedRadarSegment(CX, CY, InnerR - 1.0f, A, B, FLinearColor(0.32f, 0.78f, 0.96f, 0.42f), 1.4f);
    }

    // 4. Concentric Range Sonar Hairlines (25m & 50m)
    DrawCircleOutline(CX, CY, InnerR * 0.46f, FLinearColor(0.70f, 0.84f, 0.96f, 0.13f), 1.0f, 44);
    DrawCircleOutline(CX, CY, InnerR * 0.82f, FLinearColor(0.70f, 0.84f, 0.96f, 0.09f), 1.0f, 52);

    // 5. Feathered 21-Ray Smooth Player FOV Vision Cone pointing straight ahead (-90 deg)!
    const float ConeR = 38.0f * Scale;
    for (int32 r = -10; r <= 10; ++r)
    {
        const float Frac = 1.0f - (FMath::Abs(static_cast<float>(r)) / 11.0f);
        const float Rad = FMath::DegreesToRadians(-90.0f + r * 3.2f);
        const FLinearColor RayCol(RoleAccent.R, RoleAccent.G, RoleAccent.B, 0.18f * Frac * Frac);
        DrawLine(CX, CY, CX + FMath::Cos(Rad) * ConeR, CY + FMath::Sin(Rad) * ConeR, RayCol, 1.8f);
    }

    // 6. Live World Blips (Ashgrove PD Cruisers, NPCs/Witnesses, Forensic Evidence & Traps!)
    const float TimeSec = W ? W->GetTimeSeconds() : 0.0f;
    if (W)
    {
        for (TActorIterator<AHydeVehicleActor> It(W); It; ++It)
        {
            if (It->IsHidden()) continue;
            FVector2D Pt;
            if (!ProjectWorldToRadar(It->GetActorLocation(), Pt)) continue;
            if (It->IsPoliceVehicle())
            {
                const bool bPhase = (FMath::Sin(TimeSec * 9.0f) >= 0.0f);
                DrawRect(bPhase ? FLinearColor(1.0f, 0.22f, 0.20f, 0.96f) : FLinearColor(0.24f, 0.62f, 1.0f, 0.96f), Pt.X - 3.5f, Pt.Y - 2.0f, 3.5f, 4.0f);
                DrawRect(bPhase ? FLinearColor(0.24f, 0.62f, 1.0f, 0.96f) : FLinearColor(1.0f, 0.22f, 0.20f, 0.96f), Pt.X,        Pt.Y - 2.0f, 3.5f, 4.0f);
            }
            else
            {
                DrawRect(FLinearColor(0.76f, 0.72f, 0.56f, 0.68f), Pt.X - 1.5f, Pt.Y - 1.5f, 3.0f, 3.0f);
            }
        }
        for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
        {
            if (It->IsHidden() || It->IsHiddenInContainer() || It->bEnableForensicCrouchPose) continue;
            FVector2D Pt;
            if (!ProjectWorldToRadar(It->GetActorLocation(), Pt)) continue;
            const bool bAlarm = (It->GetAiState() == EHydeNpcAiState::CallingPolice || It->GetAiState() == EHydeNpcAiState::Fleeing);
            if (bAlarm)
            {
                const float PulseR = (4.5f + 2.5f * FMath::Abs(FMath::Sin(TimeSec * 8.0f))) * Scale;
                DrawCircleOutline(Pt.X, Pt.Y, PulseR, FLinearColor(1.0f, 0.22f, 0.20f, 0.95f), 1.4f, 16);
                DrawCircleFilled(Pt.X, Pt.Y, 2.5f * Scale, FLinearColor(1.0f, 0.92f, 0.90f, 1.0f));
            }
            else if (It->WardrobePreset == EHydeWardrobePreset::AshgrovePD)
            {
                DrawCircleFilled(Pt.X, Pt.Y, 2.5f * Scale, FLinearColor(0.32f, 0.72f, 1.0f, 0.92f));
            }
            else if (!It->IsDowned())
            {
                DrawCircleFilled(Pt.X, Pt.Y, 2.0f * Scale, FLinearColor(0.86f, 0.90f, 0.94f, 0.72f));
            }
        }
        // Forensic Luminol Clue Diamond in Detective Mode (Sal's Diner Alley!)
        if (bDet && bZone2Alley)
        {
            FVector2D CluePt;
            if (ProjectWorldToRadar(FVector(3745.0, -22355.0, 0.0), CluePt))
            {
                const float D = 4.5f * Scale;
                const FLinearColor Cyan(0.28f, 0.90f, 1.0f, 0.96f);
                DrawLine(CluePt.X, CluePt.Y - D, CluePt.X + D, CluePt.Y, Cyan, 1.6f);
                DrawLine(CluePt.X + D, CluePt.Y, CluePt.X, CluePt.Y + D, Cyan, 1.6f);
                DrawLine(CluePt.X, CluePt.Y + D, CluePt.X - D, CluePt.Y, Cyan, 1.6f);
                DrawLine(CluePt.X - D, CluePt.Y, CluePt.X, CluePt.Y - D, Cyan, 1.6f);
            }
        }
    }

    // 7. Crisp Luminous Outer Circular Bezel + Subtle Inner Rim Highlight
    DrawCircleOutline(CX, CY, R, RoleAccent, 1.8f, 72);
    DrawCircleOutline(CX, CY, R - 2.0f * Scale, FLinearColor(0.92f, 0.96f, 1.0f, 0.14f), 1.0f, 64);

    // 8. Orbiting Gold North ('N') Compass Pip riding the circular bezel accurately with live camera yaw!
    const float NorthAngleRad = FMath::DegreesToRadians(-90.0f - CamYawDeg);
    const float NX = CX + FMath::Cos(NorthAngleRad) * (R + 0.5f * Scale);
    const float NY = CY + FMath::Sin(NorthAngleRad) * (R + 0.5f * Scale);
    DrawCircleFilled(NX, NY, 7.5f * Scale, FLinearColor(0.03f, 0.045f, 0.07f, 0.96f));
    DrawCircleOutline(NX, NY, 7.5f * Scale, FLinearColor(0.95f, 0.78f, 0.34f, 0.88f), 1.2f, 20);
    UFont* SmallFont = GEngine->GetSmallFont();
    float NW = 0.0f, NH = 0.0f;
    Canvas->TextSize(SmallFont, TEXT("N"), NW, NH, 0.66f * Scale, 0.66f * Scale);
    DrawShadowText(TEXT("N"), FLinearColor(0.98f, 0.84f, 0.42f, 1.0f), NX - NW * 0.5f, NY - NH * 0.5f - 0.5f * Scale, SmallFont, 0.66f * Scale);

    // 9. Razor-Sharp White Player Directional Chevron in Center
    const float AH = 12.0f * Scale;
    const float AW = 8.5f * Scale;
    const FLinearColor White(0.98f, 0.99f, 1.0f, 1.0f);
    const FLinearColor Shadow(0.01f, 0.02f, 0.04f, 0.72f);
    for (float dy = 0.0f; dy <= AH; dy += 1.0f)
    {
        const float t = dy / AH;
        const float halfW = t * AW * 0.5f;
        if (t > 0.76f)
        {
            const float notch = (t - 0.76f) / 0.24f * (AW * 0.26f);
            DrawRect(Shadow, CX - halfW + 1.0f, CY - AH * 0.5f + dy + 1.0f, halfW - notch, 1.35f);
            DrawRect(Shadow, CX + notch + 1.0f, CY - AH * 0.5f + dy + 1.0f, halfW - notch, 1.35f);
            DrawRect(White,  CX - halfW,        CY - AH * 0.5f + dy,        halfW - notch, 1.35f);
            DrawRect(White,  CX + notch,        CY - AH * 0.5f + dy,        halfW - notch, 1.35f);
        }
        else
        {
            DrawRect(Shadow, CX - halfW + 1.0f, CY - AH * 0.5f + dy + 1.0f, halfW * 2.0f, 1.35f);
            DrawRect(White,  CX - halfW,        CY - AH * 0.5f + dy,        halfW * 2.0f, 1.35f);
        }
    }

    // 10. Whisper-Clean Micro-Label right beneath the Circular Radar (Always matches live district + tool/mass!)
    const TCHAR* RightTag = bDet
        ? (Char ? (Char->GetActiveDetectiveTool() == EHydeDetectiveTool::ForensicCamera35mm ? TEXT("35MM SLR")
                 : (Char->GetActiveDetectiveTool() == EHydeDetectiveTool::TrajectoryLaser ? TEXT("3D LASER")
                 : (Char->GetActiveDetectiveTool() == EHydeDetectiveTool::DNASwabKit ? TEXT("DNA LOUPE")
                 : (Char->GetActiveDetectiveTool() == EHydeDetectiveTool::LuminolSpray ? TEXT("LUMINOL") : TEXT("UV 395NM")))))
                : TEXT("UV 395NM"))
        : ((Mode == EHydePersonaMode::Rage) ? TEXT("118KG") : TEXT("72KG"));
    FString SubTag;
    if (CenterWorld.Z > 850.0)                                           SubTag = FString::Printf(TEXT("%s · %s"), (FVector2D::Distance(FVector2D(CenterWorld.X, CenterWorld.Y), FVector2D(3160.0, -1120.0)) < 550.0) ? TEXT("CORLISS BELFRY") : TEXT("CORLISS ROOFTOPS"), RightTag);
    else if (bPrecinctInt)                                               SubTag = FString::Printf(TEXT("PRECINCT 76 INT · %s"), RightTag);
    else if (bCorlissLab)                                                SubTag = FString::Printf(TEXT("ALCHEMY LAB · %s"), RightTag);
    else if (bBodegaInt)                                                 SubTag = FString::Printf(TEXT("24HR BODEGA · %s"), RightTag);
    else if (bSubwayInt)                                                 SubTag = FString::Printf(TEXT("REDHOOK SUBWAY · %s"), RightTag);
    else if (bZone2Alley)                                                SubTag = FString::Printf(TEXT("%s · %s"), (CenterWorld.X >= 4900.0 && CenterWorld.X <= 5650.0 && (CenterWorld.Y + 18000.0) >= -4920.0 && (CenterWorld.Y + 18000.0) <= -4160.0) ? TEXT("SAL'S DINER") : TEXT("SAL'S ALLEY"), RightTag);
    else if (CenterWorld.Y >= 4750.0)                                    SubTag = FString::Printf(TEXT("VANGUARD ST · %s"), RightTag);
    else if (CenterWorld.Y <= -4350.0)                                   SubTag = FString::Printf(TEXT("MERCER ST · %s"), RightTag);
    else if (CenterWorld.X <= -3300.0)                                   SubTag = FString::Printf(TEXT("HICKS ST · %s"), RightTag);
    else if (CenterWorld.X >= 9200.0)                                    SubTag = FString::Printf(TEXT("WATERFRONT · %s"), RightTag);
    else if (CenterWorld.X >= 3250.0 && CenterWorld.Y < -650.0)          SubTag = FString::Printf(TEXT("RAVENHILL PARK · %s"), RightTag);
    else if (CenterWorld.X >= 3250.0 && CenterWorld.Y > 650.0)           SubTag = FString::Printf(TEXT("PRECINCT 76 · %s"), RightTag);
    else if (CenterWorld.X >= 3200.0 && CenterWorld.X <= 4900.0)         SubTag = FString::Printf(TEXT("ASHGROVE BLVD · %s"), RightTag);
    else                                                                 SubTag = FString::Printf(TEXT("CORLISS AVE · %s"), RightTag);
    float SubW = 0.0f, SubH = 0.0f;
    Canvas->TextSize(SmallFont, SubTag, SubW, SubH, 0.72f * Scale, 0.72f * Scale);
    DrawShadowText(SubTag, FLinearColor(0.84f, 0.90f, 0.96f, 0.88f), CX - SubW * 0.5f, CY + R + 7.0f * Scale, SmallFont, 0.72f * Scale);
}

void AHydeHUD::DrawActionPrompts(UHydeSimSubsystem* Sim, float Scale)
{
    UFont* SmallFont = GEngine->GetSmallFont();
    const bool bDet = (Sim->GetCurrentRole() == EHydePlayerRole::Detective);

    const float ChipH = 26.0f * Scale;
    const float BottomY = Canvas->SizeY - 22.0f * Scale - ChipH;
    const float Gap = 8.0f * Scale;

    // Pre-measure right-aligned sleek keycap chips
    auto MeasureChip = [&](const FString& Key, const FString& Label) -> float
    {
        float KW = 0.0f, KH = 0.0f, AW = 0.0f, AH = 0.0f;
        Canvas->TextSize(SmallFont, Key,   KW, KH, 0.78f * Scale, 0.78f * Scale);
        Canvas->TextSize(SmallFont, Label, AW, AH, 0.86f * Scale, 0.86f * Scale);
        const float BadgeW = FMath::Max(ChipH - 8.0f * Scale, KW + 10.0f * Scale);
        return 6.0f * Scale + BadgeW + 8.0f * Scale + AW + 12.0f * Scale;
    };

    if (bDet)
    {
        const FLinearColor DetCyan(0.28f, 0.86f, 1.0f, 1.0f);
        const FLinearColor DetGold(0.95f, 0.76f, 0.30f, 1.0f);
        const float WRight = MeasureChip(TEXT("Y"),  TEXT("Corkboard"));
        const float WLeft  = MeasureChip(TEXT("RB"), TEXT("Luminol"));
        float DummyW = 0.0f;
        const float RX = Canvas->SizeX - 26.0f * Scale - WRight;
        DrawKeycapChip(RX, BottomY, ChipH, TEXT("Y"), TEXT("Corkboard"), DetGold, Scale, DummyW);
        DrawKeycapChip(RX - Gap - WLeft, BottomY, ChipH, TEXT("RB"), TEXT("Luminol"), DetCyan, Scale, DummyW);
        return;
    }

    const FLinearColor SilverCol(0.68f, 0.84f, 0.98f, 1.0f);
    const FLinearColor GreenCol(0.24f, 0.84f, 0.50f, 1.0f);
    const float WFocus = MeasureChip(TEXT("LT"), TEXT("Focus"));
    const float WTalk  = MeasureChip(TEXT("A"),  TEXT("Talk"));
    float DummyW = 0.0f;
    const float FX = Canvas->SizeX - 26.0f * Scale - WFocus;
    DrawKeycapChip(FX, BottomY, ChipH, TEXT("LT"), TEXT("Focus"), SilverCol, Scale, DummyW);
    DrawKeycapChip(FX - Gap - WTalk, BottomY, ChipH, TEXT("A"), TEXT("Talk"), GreenCol, Scale, DummyW);

    // Live contextual sandbox prompts (auto-measured, sleek frosted pills — zero empty padding!)
    if (APlayerController* PC = GetOwningPlayerController())
    {
        if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
        {
            if (Char->IsInConversation()) return;

            const FString P1 = Char->GetPrimaryContextPrompt();
            const FString P2 = Char->GetSecondaryContextPrompt();
            float NextY = BottomY - ChipH - 7.0f * Scale;

            auto DrawContextPill = [&](const FString& PromptText, bool bDanger)
            {
                float PW = 0.0f, PH = 0.0f;
                Canvas->TextSize(SmallFont, PromptText, PW, PH, 0.82f * Scale, 0.82f * Scale);
                const float TotalW = PW + 26.0f * Scale;
                const float PX = Canvas->SizeX - TotalW - 26.0f * Scale;
                const FLinearColor Fill = bDanger ? FLinearColor(0.38f, 0.06f, 0.07f, 0.84f) : FLinearColor(0.032f, 0.048f, 0.072f, 0.80f);
                const FLinearColor Bd   = bDanger ? FLinearColor(0.96f, 0.28f, 0.24f, 0.65f) : FLinearColor(0.68f, 0.80f, 0.92f, 0.26f);
                DrawRoundedPill(PX, NextY, TotalW, ChipH, ChipH * 0.48f, Fill, Bd);
                DrawShadowText(PromptText, FLinearColor(0.94f, 0.96f, 0.99f, 0.98f), PX + 13.0f * Scale, NextY + (ChipH - PH) * 0.5f - 1.0f * Scale, SmallFont, 0.82f * Scale);
                NextY -= (ChipH + 6.0f * Scale);
            };

            if (!P1.IsEmpty()) DrawContextPill(P1, false);
            if (!P2.IsEmpty()) DrawContextPill(P2, P2.Contains(TEXT("Takedown")) || P2.Contains(TEXT("Subdue")));
        }
    }
}

void AHydeHUD::DrawWorldSpeechCallouts(float Scale)
{
    UWorld* W = GetWorld();
    if (!W || !Canvas) return;
    UFont* SmallFont = GEngine->GetSmallFont();
    const double Now = W->GetTimeSeconds();

    for (TActorIterator<AHydeMetaHumanActor> It(W); It; ++It)
    {
        const FString Speech = It->GetActiveSpeechText(Now);
        if (Speech.IsEmpty()) continue;

        const FVector HeadPos = It->GetActorLocation() + FVector(0.0, 0.0, It->IsDowned() ? 65.0 : 205.0);
        const FVector ScreenPos = Canvas->Project(HeadPos);
        if (ScreenPos.Z <= 0.0) continue;
        if (ScreenPos.X < 20.0 || ScreenPos.X > Canvas->SizeX - 20.0 || ScreenPos.Y < 20.0 || ScreenPos.Y > Canvas->SizeY - 20.0) continue;

        const bool bAlarm = (It->GetAiState() == EHydeNpcAiState::CallingPolice || It->GetAiState() == EHydeNpcAiState::Fleeing);
        const FLinearColor Bg = bAlarm ? FLinearColor(0.45f, 0.07f, 0.07f, 0.86f) : FLinearColor(0.045f, 0.068f, 0.098f, 0.84f);
        const FLinearColor Bd = bAlarm ? FLinearColor(0.95f, 0.30f, 0.25f, 0.72f) : FLinearColor(0.55f, 0.65f, 0.76f, 0.42f);
        const float PillW = FMath::Clamp(26.0f + Speech.Len() * 6.8f, 180.0f, 460.0f) * Scale;
        const float PillH = 28.0f * Scale;
        const float PX = FMath::Clamp(static_cast<float>(ScreenPos.X) - PillW * 0.5f, 16.0f, Canvas->SizeX - PillW - 16.0f);
        const float PY = FMath::Clamp(static_cast<float>(ScreenPos.Y) - PillH, 76.0f * Scale, Canvas->SizeY - 120.0f * Scale);
        DrawRoundedPill(PX, PY, PillW, PillH, 7.0f * Scale, Bg, Bd);
        DrawShadowText(Speech.Left(66), FLinearColor(0.97f, 0.96f, 0.94f, 0.98f), PX + 12.0f * Scale, PY + 6.0f * Scale, SmallFont, 0.88f * Scale);
    }
    // Also render urban wildlife alerts (e.g. Stray/Guard Dog barking when smelling a bloody coat!)
    for (TActorIterator<AHydeAnimalActor> It(W); It; ++It)
    {
        const FString Call = It->GetActiveAlertCallout(Now);
        if (Call.IsEmpty()) continue;
        const FVector ScreenPos = Canvas->Project(It->GetActorLocation() + FVector(0.0, 0.0, 95.0));
        if (ScreenPos.Z <= 0.0) continue;
        const float PW = 260.0f * Scale;
        DrawRoundedPill(static_cast<float>(ScreenPos.X) - PW * 0.5f, static_cast<float>(ScreenPos.Y) - 26.0f * Scale,
                        PW, 24.0f * Scale, 6.0f * Scale, FLinearColor(0.46f, 0.16f, 0.05f, 0.88f), FLinearColor(0.96f, 0.62f, 0.18f, 0.75f));
        DrawShadowText(Call, FLinearColor(0.98f, 0.94f, 0.86f, 1.0f),
                       static_cast<float>(ScreenPos.X) - PW * 0.5f + 10.0f * Scale, static_cast<float>(ScreenPos.Y) - 22.0f * Scale, SmallFont, 0.80f * Scale);
    }
}

void AHydeHUD::DrawVehicleTelemetry(float Scale)
{
    APlayerController* PC = GetOwningPlayerController();
    AHydeCharacter* Char = PC ? Cast<AHydeCharacter>(PC->GetPawn()) : nullptr;
    AHydeVehicleActor* Veh = Char ? Char->GetDrivenVehicle() : nullptr;
    if (!Veh) return;

    // FIRST-PERSON RAINY WINDSHIELD COCKPIT FRAME & SWEEPING CHARCOAL WIPER BLADES (Zero HUD pill overlap!)
    if (Char && Char->IsCockpitCameraActive())
    {
        const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
        const float SW = Canvas->SizeX;
        const float SH = Canvas->SizeY;

        // Slim noir interior A-pillars hugging screen edges cleanly outside top-left pill & radar
        DrawLine(0.0f, SH, 14.0f * Scale, 0.0f, FLinearColor(0.015f, 0.020f, 0.028f, 0.84f), 14.0f * Scale);
        DrawLine(SW, SH, SW - 14.0f * Scale, 0.0f, FLinearColor(0.015f, 0.020f, 0.028f, 0.84f), 14.0f * Scale);
        // Subtle soft glass rain streaks on windshield
        for (int32 r = 0; r < 18; ++r)
        {
            const float Rx = FMath::Fmod((r * 97.3f) + TimeSec * 18.0f, SW - 160.0f) + 80.0f;
            const float Ry = FMath::Fmod((r * 61.7f) + TimeSec * 290.0f, SH * 0.58f) + 85.0f;
            DrawLine(Rx, Ry, Rx - 4.0f * Scale, Ry + 24.0f * Scale, FLinearColor(0.64f, 0.78f, 0.90f, 0.14f), 1.0f);
        }
        // Sleek dark matte rubber windshield wiper blades sweeping across lower cowl!
        const float WiperPhase = FMath::Sin(TimeSec * 3.6f);
        const float SweepAng = FMath::DegreesToRadians(-138.0f + (WiperPhase * 0.5f + 0.5f) * 92.0f);
        const float BladeLen = SH * 0.40f;
        for (int32 w = 0; w < 2; ++w)
        {
            const float BaseX = SW * (w == 0 ? 0.34f : 0.70f);
            const float BaseY = SH + 16.0f;
            const float TipX = BaseX + FMath::Cos(SweepAng) * BladeLen;
            const float TipY = BaseY + FMath::Sin(SweepAng) * BladeLen;
            DrawLine(BaseX, BaseY, TipX, TipY, FLinearColor(0.025f, 0.030f, 0.038f, 0.90f), 6.0f * Scale);
            DrawLine(BaseX, BaseY, TipX, TipY, FLinearColor(0.28f, 0.34f, 0.42f, 0.22f), 1.0f);
        }
    }

    UFont* Font = GEngine->GetMediumFont();
    UFont* SmallFont = GEngine->GetSmallFont();
    const float W = 310.0f * Scale;
    const float H = Veh->HasBodyInTrunk() ? 114.0f * Scale : 96.0f * Scale;
    const float X = 28.0f * Scale;
    const float Y = Canvas->SizeY - H - 24.0f * Scale;

    DrawGlassCard(X, Y, W, H, 10.0f * Scale, FLinearColor(0.038f, 0.060f, 0.090f, 0.88f), FLinearColor(0.42f, 0.80f, 0.98f, 0.72f));

    // Radial 180-degree speedometer arc on left side of telemetry dock!
    const float ACX = X + 52.0f * Scale;
    const float ACY = Y + 64.0f * Scale;
    const float AR = 34.0f * Scale;
    const float SpeedFrac = FMath::Clamp(Veh->GetSpeedMPH() / 55.0f, 0.0f, 1.0f);
    const int32 Segs = 18;
    for (int32 s = 0; s < Segs; ++s)
    {
        const float A0 = PI + (PI * s) / Segs;
        const float A1 = PI + (PI * (s + 1)) / Segs;
        const bool bLit = (static_cast<float>(s) / Segs) <= SpeedFrac;
        const FLinearColor Col = bLit
            ? (SpeedFrac > 0.78f ? FLinearColor(0.96f, 0.30f, 0.20f, 0.98f) : FLinearColor(0.36f, 0.86f, 1.0f, 0.96f))
            : FLinearColor(0.16f, 0.22f, 0.28f, 0.75f);
        DrawLine(ACX + FMath::Cos(A0) * AR, ACY + FMath::Sin(A0) * AR,
                 ACX + FMath::Cos(A1) * AR, ACY + FMath::Sin(A1) * AR, Col, 3.2f);
    }

    const int32 Mph = FMath::RoundToInt(Veh->GetSpeedMPH());
    const int32 Gear = Veh->GetCurrentGear();
    const FString GearStr = (Gear < 0) ? TEXT("R") : (Gear == 0 ? TEXT("N") : FString::FromInt(Gear));
    DrawShadowText(FString::Printf(TEXT("%02d"), Mph), FLinearColor(0.98f, 0.99f, 1.0f, 1.0f), ACX - 13.0f * Scale, ACY - 22.0f * Scale, Font, 1.18f * Scale);
    DrawShadowText(TEXT("MPH"), FLinearColor(0.68f, 0.76f, 0.84f, 0.90f), ACX - 11.0f * Scale, ACY - 2.0f * Scale, SmallFont, 0.72f * Scale);

    const FVector VehLoc = Veh->GetActorLocation();
    const TCHAR* StreetName = TEXT("CORLISS AVE");
    if (VehLoc.Y >= 4750.0)                                        StreetName = TEXT("VANGUARD ST");
    else if (VehLoc.Y <= -4350.0)                                  StreetName = TEXT("MERCER ST");
    else if (VehLoc.X <= -3300.0)                                  StreetName = TEXT("HICKS ST");
    else if (VehLoc.X >= 9200.0)                                   StreetName = TEXT("WATERFRONT DR");
    else if (VehLoc.X >= 3250.0 && VehLoc.X <= 4900.0)             StreetName = TEXT("ASHGROVE BLVD");

    bool bAnyPursuit = false;
    if (UWorld* Wld = GetWorld())
    {
        for (TActorIterator<AHydeVehicleActor> PIt(Wld); PIt; ++PIt)
        {
            if (PIt->IsPursuitActive()) { bAnyPursuit = true; break; }
        }
    }

    DrawShadowText(FString::Printf(TEXT("GEAR %s  ·  %s"), *GearStr, StreetName), FLinearColor(0.96f, 0.97f, 0.99f, 1.0f), X + 104.0f * Scale, Y + 14.0f * Scale, Font, 0.94f * Scale);
    DrawShadowText(Veh->GetDisplayName(), FLinearColor(0.76f, 0.84f, 0.92f, 0.94f), X + 104.0f * Scale, Y + 39.0f * Scale, SmallFont, 0.84f * Scale);
    if (Veh->IsPoliceVehicle())
    {
        const bool bOn = Veh->AreStrobesActive();
        DrawRect(bOn ? FLinearColor(0.95f, 0.16f, 0.14f, 0.95f) : FLinearColor(0.20f, 0.12f, 0.12f, 0.7f), X + 104.0f * Scale, Y + 66.0f * Scale, 32.0f * Scale, 7.0f * Scale);
        DrawRect(bOn ? FLinearColor(0.16f, 0.50f, 1.0f, 0.95f)  : FLinearColor(0.12f, 0.16f, 0.24f, 0.7f), X + 140.0f * Scale, Y + 66.0f * Scale, 32.0f * Scale, 7.0f * Scale);
        DrawShadowText(bOn ? TEXT("SIREN ON") : TEXT("[H] SIREN"), FLinearColor(0.84f, 0.90f, 0.96f, 0.92f), X + 180.0f * Scale, Y + 62.0f * Scale, SmallFont, 0.76f * Scale);
    }
    else
    {
        float BadgeX = X + 104.0f * Scale;
        if (Veh->IsDrifting())
        {
            DrawRoundedPill(BadgeX, Y + 61.0f * Scale, 54.0f * Scale, 18.0f * Scale, 5.0f * Scale,
                            FLinearColor(0.42f, 0.08f, 0.06f, 0.92f), FLinearColor(0.98f, 0.36f, 0.24f, 0.88f));
            DrawShadowText(TEXT("DRIFT"), FLinearColor(1.0f, 0.92f, 0.86f, 1.0f), BadgeX + 10.0f * Scale, Y + 63.0f * Scale, SmallFont, 0.70f * Scale);
            BadgeX += 60.0f * Scale;
        }
        if (bAnyPursuit)
        {
            const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
            const bool bRedPhase = (FMath::Fmod(T * 4.0f, 1.0f) < 0.5f);
            DrawRoundedPill(BadgeX, Y + 61.0f * Scale, 92.0f * Scale, 18.0f * Scale, 5.0f * Scale,
                            bRedPhase ? FLinearColor(0.46f, 0.06f, 0.08f, 0.94f) : FLinearColor(0.06f, 0.18f, 0.48f, 0.94f),
                            bRedPhase ? FLinearColor(1.0f, 0.24f, 0.22f, 0.92f) : FLinearColor(0.24f, 0.64f, 1.0f, 0.92f));
            DrawShadowText(TEXT("PD PURSUIT"), FLinearColor(0.98f, 0.99f, 1.0f, 1.0f), BadgeX + 11.0f * Scale, Y + 63.0f * Scale, SmallFont, 0.70f * Scale);
        }
        else if (!Veh->IsDrifting())
        {
            DrawShadowText(TEXT("[V] COCKPIT  ·  [SPACE] DRIFT"), FLinearColor(0.68f, 0.78f, 0.88f, 0.88f), BadgeX, Y + 63.0f * Scale, SmallFont, 0.72f * Scale);
        }
    }
    if (Veh->HasBodyInTrunk())
    {
        DrawRoundedPill(X + 12.0f * Scale, Y + 88.0f * Scale, W - 24.0f * Scale, 19.0f * Scale, 6.0f * Scale,
                        FLinearColor(0.44f, 0.07f, 0.07f, 0.88f), FLinearColor(0.98f, 0.30f, 0.24f, 0.78f));
        DrawShadowText(FString::Printf(TEXT("TRUNK CONCEALED: %s  ·  DUMP AT HARBOR"), *Veh->GetTrunkVictimName().ToUpper()),
                       FLinearColor(0.99f, 0.92f, 0.88f, 1.0f), X + 20.0f * Scale, Y + 90.0f * Scale, SmallFont, 0.68f * Scale);
    }
}

void AHydeHUD::DrawConsequenceBanner(UHydeSimSubsystem* Sim, float Scale)
{
    // Only draw centered consequence notification when an explicit active player toast is live!
    if (ActiveToast.IsEmpty())
    {
        return;
    }
    UWorld* W = GetWorld();
    if (!W || W->GetTimeSeconds() >= ToastExpireTime)
    {
        return;
    }

    UFont* SmallFont = GEngine->GetSmallFont();
    float TextW = 0.0f, TextH = 0.0f;
    const float FontS = 0.82f * Scale;
    Canvas->TextSize(SmallFont, ActiveToast, TextW, TextH, FontS, FontS);
    const float BannerW = FMath::Clamp(TextW + 42.0f * Scale, 280.0f * Scale, Canvas->SizeX * 0.56f);
    const float BannerH = 28.0f * Scale;
    const float X = (Canvas->SizeX - BannerW) * 0.5f;
    const float Y = 22.0f * Scale;
    const FLinearColor DotCol = ActiveToast.Contains(TEXT("WARNING")) || ActiveToast.Contains(TEXT("APEX"))
        ? FLinearColor(0.98f, 0.26f, 0.22f, 1.0f)
        : (ActiveToast.Contains(TEXT("MIND'S EYE")) ? FLinearColor(0.28f, 0.86f, 1.0f, 1.0f) : FLinearColor(0.95f, 0.74f, 0.28f, 1.0f));
    DrawRoundedPill(X, Y, BannerW, BannerH, BannerH * 0.48f,
                    FLinearColor(0.028f, 0.044f, 0.068f, 0.82f),
                    FLinearColor(DotCol.R * 0.65f, DotCol.G * 0.65f, DotCol.B * 0.65f, 0.45f));
    DrawCircleFilled(X + 14.0f * Scale, Y + BannerH * 0.5f, 3.2f * Scale, DotCol);
    DrawShadowText(ActiveToast, FLinearColor(0.94f, 0.96f, 0.98f, 0.98f), X + 24.0f * Scale, Y + (BannerH - TextH) * 0.5f - 1.0f * Scale, SmallFont, FontS);
}

void AHydeHUD::DrawCorkboardOverlay(UHydeSimSubsystem* Sim, float Scale)
{
    UFont* Font = GEngine->GetMediumFont();
    UFont* SmallFont = GEngine->GetSmallFont();
    const float W = 940.0f * Scale;
    const float H = 580.0f * Scale;
    const float X = (Canvas->SizeX - W) * 0.5f;
    const float Y = (Canvas->SizeY - H) * 0.5f;

    const FLinearColor Cyan(0.28f, 0.86f, 1.0f, 0.96f);
    const FLinearColor Gold(0.95f, 0.76f, 0.30f, 0.96f);
    const FLinearColor Crimson(0.96f, 0.26f, 0.24f, 0.96f);
    const FLinearColor Emerald(0.20f, 0.90f, 0.54f, 0.96f);

    AHydeCharacter* Char = nullptr;
    if (APlayerController* PC = GetOwningPlayerController())
    {
        Char = Cast<AHydeCharacter>(PC->GetPawn());
    }
    const bool bHasSonarLock   = (Char && Char->IsHarborSonarScanActive());
    const bool bHasAlibiBreak  = (Char && Char->IsAlibiContradictionExposed());
    const bool bHasMercerTrace = (Char && (Char->IsMercerSabotageInvestigated() || Char->IsMercerBlackoutTriggered()));
    const bool bHasVanguardExp = (Char && (Char->IsVanguardForgeryExposed() || Char->IsVanguardCustodyForged()));
    const bool bHasBodegaVHS   = (Char && (Char->IsBodegaVHSSeized() || Char->IsBodegaVHSWiped()));
    const float CertaintyPct = Char ? FMath::Clamp(Char->GetCaseCertainty() + (bHasSonarLock ? 24.0f : 0.0f), 0.0f, 98.0f) : 68.0f;

    // Sleek Modern Frosted-Obsidian L-Investigation Evidence Wall & Arrest Warrant Console!
    DrawRect(FLinearColor(0.008f, 0.012f, 0.022f, 0.68f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
    DrawGlassCard(X, Y, W, H, 14.0f * Scale, FLinearColor(0.026f, 0.042f, 0.068f, 0.95f), bWarrantIssued ? (bWarrantSolvedCorrectly ? Emerald : Crimson) : Cyan);
    DrawLine(X + 22.0f * Scale, Y + 54.0f * Scale, X + W - 22.0f * Scale, Y + 54.0f * Scale, FLinearColor(0.32f, 0.68f, 0.88f, 0.28f), 1.2f);

    DrawCircleFilled(X + 24.0f * Scale, Y + 27.0f * Scale, 4.5f * Scale, bWarrantIssued ? Emerald : Cyan);
    DrawShadowText(TEXT("ASHGROVE PRECINCT 76  ·  FORENSIC EVIDENCE WALL & WARRANT CONSOLE"),
                   FLinearColor(0.95f, 0.97f, 1.0f, 1.0f), X + 38.0f * Scale, Y + 17.0f * Scale, Font, 0.94f * Scale);
    DrawShadowText(TEXT("[LB / R] Next Suspect   ·   [A / Enter] Issue Warrant   ·   [Y / B] Close"),
                   FLinearColor(0.62f, 0.74f, 0.86f, 0.92f), X + W - 368.0f * Scale, Y + 21.0f * Scale, SmallFont, 0.78f * Scale);

    // Case Certainty Progress Strip directly below header
    const float MeterY = Y + 64.0f * Scale;
    const FString StrikeStr = Sim->GetStrikeAgainCountdownLabel();
    DrawShadowText(FString::Printf(TEXT("CASE CERTAINTY: %.0f%% (WARRANT 65%%)  ·  STRIKE CLOCK: %s"), CertaintyPct, *StrikeStr),
                   CertaintyPct >= 65.0f ? Emerald : Gold, X + 24.0f * Scale, MeterY, SmallFont, 0.78f * Scale);
    const float BarX = X + 520.0f * Scale;
    const float BarW = W - 546.0f * Scale;
    DrawRect(FLinearColor(0.08f, 0.12f, 0.18f, 0.95f), BarX, MeterY + 4.0f * Scale, BarW, 8.0f * Scale);
    DrawRect(CertaintyPct >= 65.0f ? Emerald : Cyan, BarX, MeterY + 4.0f * Scale, BarW * (CertaintyPct / 100.0f), 8.0f * Scale);
    DrawLine(BarX + BarW * 0.65f, MeterY + 1.0f * Scale, BarX + BarW * 0.65f, MeterY + 14.0f * Scale, Gold, 1.6f);

    // Left Column: Live Discovered Forensic Exhibits & Tidal/UV/Alibi Evidence!
    DrawShadowText(TEXT("VERIFIED FORENSIC EXHIBITS & CAUSAL NODES"), Cyan, X + 24.0f * Scale, Y + 90.0f * Scale, SmallFont, 0.82f * Scale);
    struct FBoardExhibit { FString Title; FString Sub; bool bCritical; };
    TArray<FBoardExhibit> Exhibits;
    if (bHasBodegaVHS)
    {
        Exhibits.Add({ TEXT("EXHIBIT #00 · HICKS BODEGA 21:44 SURVEILLANCE VHS"),
                       Char->IsBodegaVHSSeized()
                           ? TEXT("Corner Tape Captures Charcoal Coupe Fleeing Corliss Blackout @ 21:44")
                           : TEXT("Bodega VCR Tape Magnetically Wiped — Tamper Signature Logged"), true });
    }
    if (bHasVanguardExp)
    {
        Exhibits.Add({ TEXT("EXHIBIT #01 · VANGUARD ANNEX FORGED CUSTODY DROP"),
                       TEXT("Forged 22:08 Precinct Transfer Ink Matches Corliss Lab Reagent Pen"), true });
    }
    if (bHasMercerTrace)
    {
        Exhibits.Add({ TEXT("EXHIBIT #02 · MERCER GRID #2 WIRE-CUTTER & SILVER TRACE"),
                       TEXT("12-Gauge Cutter Striations + Silver Hair Fiber · Ravenhill Escape Route"), true });
    }
    if (bHasSonarLock)
    {
        Exhibits.Add({ TEXT("EXHIBIT #03 · PIER 14 EAST RIVER SONAR LOCK"),
                       TEXT("Weighted Bundle @ 4.8m · 1.4 kt Ebb Drift · Coupe Trunk Rubber Match"), true });
    }
    if (bHasAlibiBreak && !bHasVanguardExp)
    {
        Exhibits.Add({ TEXT("EXHIBIT #02 · ALIBI CONTRADICTION EXPOSED"),
                       TEXT("Pier 14 Sighting (21:43) Shatters 21:40 Corliss Boathouse Cover Story"), true });
    }
    Exhibits.Add({ TEXT("EXHIBIT #03 · 395NM UV BOOTPRINT STRIDE (118 KG)"),
                   TEXT("Corliss Ave · Apex Hyde Mass Shift · CHEM-06 UV Sweat & Silver Hair"), false });
    Exhibits.Add({ TEXT("EXHIBIT #04 · LUMINOL WIPE ARCS & .380 BRASS CASING"),
                   TEXT("Sal's Diner Alley · Fresh Scarlet #9E0B0F -> Subsonic Striation Match"), false });
    const TArray<FHydeEvidenceView> EvList = Sim->GetEvidenceSnapshots();
    for (int32 i = 0; i < EvList.Num() && Exhibits.Num() < 5; ++i)
    {
        Exhibits.Add({ FString::Printf(TEXT("LAB TRACE #%02d · UV %.0f%%"), EvList[i].EvidenceId, EvList[i].LuminolVisibility * 100.0f),
                       EvList[i].Summary.Left(62), false });
    }

    const int32 MaxEv = FMath::Min(Exhibits.Num(), 5);
    for (int32 k = 0; k < MaxEv; ++k)
    {
        const float CardY = Y + (116.0f + k * 72.0f) * Scale;
        const FLinearColor BorderCol = Exhibits[k].bCritical ? FLinearColor(0.98f, 0.34f, 0.26f, 0.65f) : FLinearColor(0.28f, 0.86f, 1.0f, 0.36f);
        DrawRoundedPill(X + 24.0f * Scale, CardY, 422.0f * Scale, 62.0f * Scale, 8.0f * Scale,
                        Exhibits[k].bCritical ? FLinearColor(0.11f, 0.055f, 0.068f, 0.94f) : FLinearColor(0.052f, 0.084f, 0.128f, 0.92f),
                        BorderCol);
        DrawCircleFilled(X + 434.0f * Scale, CardY + 31.0f * Scale, 4.0f * Scale, Exhibits[k].bCritical ? Crimson : Cyan);
        DrawShadowText(Exhibits[k].Title, Exhibits[k].bCritical ? FLinearColor(1.0f, 0.42f, 0.34f, 1.0f) : Gold, X + 36.0f * Scale, CardY + 11.0f * Scale, SmallFont, 0.78f * Scale);
        DrawShadowText(Exhibits[k].Sub, FLinearColor(0.88f, 0.93f, 0.98f, 0.94f), X + 36.0f * Scale, CardY + 33.0f * Scale, SmallFont, 0.75f * Scale);
    }

    // Right Column: Persons of Interest Dossiers + Match Probability + Glowing Causal Strings!
    const float Col2X = X + 492.0f * Scale;
    DrawShadowText(TEXT("PERSONS OF INTEREST  ·  LIKELIHOOD PROFILE"), Gold, Col2X, Y + 90.0f * Scale, SmallFont, 0.82f * Scale);
    const TArray<FHydeResidentView> Suspects = Sim->GetNamedSuspects();
    const int32 MaxSus = FMath::Min(Suspects.Num(), 5);
    const int32 HighlightIdx = (MaxSus > 0) ? (FMath::Abs(SelectedSuspectIndex) % MaxSus) : -1;
    for (int32 i = 0; i < MaxSus; ++i)
    {
        const FHydeResidentView& S = Suspects[i];
        const float CardY = Y + (116.0f + i * 72.0f) * Scale;
        const bool bSel = (i == HighlightIdx);
        const int32 MatchPct = (i == 0) ? FMath::RoundToInt(CertaintyPct) : FMath::Clamp(34 - i * 7, 8, 42);
        DrawRoundedPill(Col2X, CardY, 424.0f * Scale, 62.0f * Scale, 8.0f * Scale,
                        bSel ? FLinearColor(0.14f, 0.08f, 0.11f, 0.95f) : FLinearColor(0.045f, 0.070f, 0.105f, 0.88f),
                        bSel ? (bWarrantIssued ? Emerald : Crimson) : FLinearColor(0.45f, 0.58f, 0.72f, 0.24f));
        if (bSel)
        {
            for (int32 linkIdx = 0; linkIdx < FMath::Min(MaxEv, 3); ++linkIdx)
            {
                const float SrcY = Y + (147.0f + linkIdx * 72.0f) * Scale;
                DrawLine(X + 434.0f * Scale, SrcY, Col2X + 10.0f * Scale, CardY + 31.0f * Scale, (linkIdx < 2) ? Crimson : Cyan, (linkIdx == 0) ? 2.2f : 1.6f);
            }
            DrawCircleFilled(Col2X + 10.0f * Scale, CardY + 31.0f * Scale, 4.5f * Scale, bWarrantIssued ? Emerald : Crimson);
        }
        const FString StatusStr = (S.StateRaw == 2) ? TEXT("DECEASED")
                                : ((bSel && bWarrantIssued) ? TEXT("WARRANT ACTIVE")
                                : ((MatchPct >= 65) ? TEXT("PRIME SUSPECT") : TEXT("MONITORED")));
        DrawShadowText(FString::Printf(TEXT("%s  ·  %s"), *S.DisplayName.ToUpper(), *StatusStr),
                       bSel ? FLinearColor(0.99f, 0.94f, 0.86f, 1.0f) : FLinearColor(0.86f, 0.90f, 0.96f, 0.94f),
                       Col2X + 22.0f * Scale, CardY + 11.0f * Scale, SmallFont, 0.82f * Scale);
        DrawShadowText(FString::Printf(TEXT("%s   ·   FORENSIC MATCH %d%%"), *S.RoleTitle, MatchPct),
                       (MatchPct >= 65) ? Emerald : FLinearColor(0.60f, 0.72f, 0.84f, 0.92f),
                       Col2X + 22.0f * Scale, CardY + 33.0f * Scale, SmallFont, 0.76f * Scale);
    }

    // Footer Action / Active Warrant Verdict Banner!
    const float FootY = Y + H - 68.0f * Scale;
    const FLinearColor FootFill = bWarrantIssued
        ? (bWarrantSolvedCorrectly ? FLinearColor(0.045f, 0.24f, 0.14f, 0.94f) : FLinearColor(0.32f, 0.06f, 0.07f, 0.94f))
        : FLinearColor(0.055f, 0.095f, 0.145f, 0.92f);
    const FLinearColor FootBorder = bWarrantIssued ? (bWarrantSolvedCorrectly ? Emerald : Crimson) : Gold;
    DrawRoundedPill(X + 24.0f * Scale, FootY, W - 48.0f * Scale, 44.0f * Scale, 8.0f * Scale, FootFill, FootBorder);
    const FString FootText = bWarrantIssued
        ? FString::Printf(TEXT("ACTIVE DISPATCH: %s"), *WarrantVerdictHeadline.ToUpper())
        : TEXT("PRESS [A / ENTER] TO SIGN ASHGROVE PD ARREST WARRANT FOR SELECTED SUSPECT");
    DrawShadowText(FootText, FLinearColor(0.98f, 0.99f, 1.0f, 1.0f), X + 42.0f * Scale, FootY + 14.0f * Scale, SmallFont, 0.84f * Scale);
}

void AHydeHUD::DrawLedgerOverlay(UHydeSimSubsystem* Sim, float Scale)
{
    UFont* Font = GEngine->GetMediumFont();
    UFont* SmallFont = GEngine->GetSmallFont();
    const float W = 940.0f * Scale;
    const float H = 590.0f * Scale;
    const float X = (Canvas->SizeX - W) * 0.5f;
    const float Y = (Canvas->SizeY - H) * 0.5f;

    AHydeCharacter* Char = nullptr;
    if (APlayerController* PC = GetOwningPlayerController())
    {
        Char = Cast<AHydeCharacter>(PC->GetPawn());
    }
    FString WeatherStr = TEXT("STORM RAIN");
    FString ClockStr = TEXT("21:40");
    bool bRoadblockLive = false;
    bool bInCustody = false;
    FString WarrantTarget = TEXT("THE REDHOOK PHANTOM");
    if (UWorld* Wld = GetWorld())
    {
        if (TActorIterator<AHydeWorldDirector> DIt(Wld); DIt)
        {
            if (DIt->IsDynamicWeatherOverrideActive())
            {
                WeatherStr = DIt->GetWeatherPhaseLabel();
                ClockStr = DIt->GetWeatherClockOverride();
            }
            bRoadblockLive = DIt->IsWarrantRoadblockActive();
            bInCustody = DIt->IsSuspectInCustody();
            if (!DIt->GetWarrantSuspectName().IsEmpty())
            {
                WarrantTarget = DIt->GetWarrantSuspectName().ToUpper();
            }
        }
    }

    const bool bBlackout = Sim->IsDistrictBlackedOut(0);
    const bool bHarborSonar = (Char && (Char->IsHarborSonarScanActive() || Char->HasHarborBodyDumped()));
    const float CasePct = Char ? FMath::Clamp(Char->GetCaseCertainty(), 0.0f, 100.0f) : 52.0f;
    const float DeceptPct = Char ? FMath::Clamp(Char->GetDeceptionScore(), 0.0f, 100.0f) : 44.0f;
    const FString RumorQuote = (Char && !Char->GetActiveCityRumorHeadline().IsEmpty())
        ? Char->GetActiveCityRumorHeadline()
        : TEXT("Dockhands report heavy splashes off Pier 14 minutes after Circuit 1 went dark.");

    // Aged Warm Ivory Newsprint Broadsheet over moody dark backdrop!
    const FLinearColor Ink(0.08f, 0.08f, 0.09f, 1.0f);
    const FLinearColor InkSub(0.24f, 0.23f, 0.21f, 1.0f);
    const FLinearColor CrimsonInk(0.58f, 0.07f, 0.08f, 1.0f);
    const FLinearColor RuleCol(0.18f, 0.17f, 0.15f, 0.85f);
    const FLinearColor ThinRule(0.56f, 0.53f, 0.46f, 0.85f);

    DrawRect(FLinearColor(0.008f, 0.012f, 0.020f, 0.68f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
    DrawRect(FLinearColor(0.04f, 0.04f, 0.05f, 0.55f), X + 8.0f * Scale, Y + 8.0f * Scale, W, H);
    DrawRect(FLinearColor(0.91f, 0.88f, 0.81f, 0.98f), X, Y, W, H);
    DrawRect(FLinearColor(0.86f, 0.83f, 0.75f, 0.55f), X + 12.0f * Scale, Y + 12.0f * Scale, W - 24.0f * Scale, H - 24.0f * Scale);

    // Classic Metropolitan Masthead Banner
    DrawLine(X + 20.0f * Scale, Y + 18.0f * Scale, X + W - 20.0f * Scale, Y + 18.0f * Scale, RuleCol, 2.2f);
    DrawText(TEXT("EST. 1941  ·  BROOKLYN COASTAL EDITION"), InkSub, X + 24.0f * Scale, Y + 24.0f * Scale, SmallFont, 0.72f * Scale);
    DrawText(FString::Printf(TEXT("FINAL EDITION  ·  %s  ·  %s  ·  [N / VIEW] CLOSE"), *ClockStr, *WeatherStr),
             InkSub, X + W - 310.0f * Scale, Y + 24.0f * Scale, SmallFont, 0.72f * Scale);

    float MastW = 0.0f, MastH = 0.0f;
    Canvas->TextSize(Font, TEXT("THE REDHOOK LEDGER"), MastW, MastH, 1.72f * Scale, 1.72f * Scale);
    DrawText(TEXT("THE REDHOOK LEDGER"), Ink, X + (W - MastW) * 0.5f, Y + 40.0f * Scale, Font, 1.72f * Scale);
    DrawLine(X + 20.0f * Scale, Y + 78.0f * Scale, X + W - 20.0f * Scale, Y + 78.0f * Scale, RuleCol, 2.6f);
    DrawLine(X + 20.0f * Scale, Y + 83.0f * Scale, X + W - 20.0f * Scale, Y + 83.0f * Scale, RuleCol, 1.0f);

    // Dynamic Front-Page Breaking Banner Headline reacting to player's exact world consequences!
    FString LeadBanner = TEXT("STORM SWEEPS CORLISS COLLEGE; PRECINCT 76TH ON NIGHT WATCH");
    FString LeadDeck   = TEXT("Detectives comb rain-soaked alleys near Sal's Diner as harbor fog rolls in off the East River.");
    if (bInCustody)
    {
        LeadBanner = FString::Printf(TEXT("CASE CLOSED: %s ARRESTED IN CORLISS DRAGNET"), *WarrantTarget);
        LeadDeck   = TEXT("Ashgrove PD cruiser roadblock & Pier 14 sonar telemetry shatter 21:40 alibi; suspect held without bail.");
    }
    else if (bRoadblockLive || bWarrantIssued)
    {
        LeadBanner = FString::Printf(TEXT("ARREST WARRANT SIGNED: DRAGNET CLOSES ON %s"), *WarrantTarget);
        LeadDeck   = TEXT("Cruisers seal Corliss Avenue beneath sweeping aerial searchlights as Precinct 76th moves to apprehend.");
    }
    else if (Sim->GetPriorCaseTraceCount() > 0)
    {
        LeadBanner = FString::Printf(TEXT("COLD CASE MATCH (CASE #%d): PRIOR EVIDENCE SURFACES"), Sim->GetCaseNumber());
        const FString PriorSum = Sim->GetRawWorld().PriorCaseTraces().empty()
            ? TEXT("Unresolved physical traces")
            : FString(UTF8_TO_TCHAR(Sim->GetRawWorld().PriorCaseTraces().front().summary.c_str()));
        LeadDeck = FString::Printf(TEXT("Ledger archive links %d prior traces (%s)%s"),
            Sim->GetPriorCaseTraceCount(), *PriorSum.Left(32),
            Sim->IsWelfareCheckTriggered() ? TEXT(" · Corliss Dean orders welfare check!") : TEXT("."));
    }
    else if (Char && Char->IsBodegaVHSSeized())
    {
        LeadBanner = TEXT("HICKS STREET BODEGA VHS REEL IDENTIFIES 21:44 GETAWAY COUPE");
        LeadDeck   = TEXT("Detective L seizes corner surveillance tape from Redhook 24HR Deli linking dark coupe to Corliss blackout.");
    }
    else if (Char && Char->IsBodegaVHSWiped())
    {
        LeadBanner = TEXT("HICKS STREET SURVEILLANCE TAPE MYSTERIOUSLY ERASED AT BODEGA");
        LeadDeck   = TEXT("24HR Deli clerk Tomasz Zielinski reports midnight VCR sabotage as investigators seek fleeing coupe.");
    }
    else if (Char && (Char->IsVanguardForgeryExposed() || Char->IsVanguardCustodyForged()))
    {
        LeadBanner = TEXT("FORGED CUSTODY MANIFEST UNCOVERED BEHIND PRECINCT 76TH");
        LeadDeck   = TEXT("Vanguard Street rear annex drop tampered; Detective L links forged transfer ink to Corliss Chemistry Lab.");
    }
    else if (Char && (Char->IsMercerBlackoutTriggered() || Char->IsMercerSabotageInvestigated()))
    {
        LeadBanner = TEXT("MERCER GRID #2 SABOTAGE SHROUDS WEST REDHOOK IN DARKNESS");
        LeadDeck   = TEXT("High-voltage arc severs Mercer St & Ravenhill Park lamps; forensics recover wire-cutter marks & silver hair.");
    }
    else if (bHarborSonar)
    {
        LeadBanner = TEXT("WEIGHTED CANVAS BUNDLE LOCATED OFF PIER 14 SEAWALL");
        LeadDeck   = TEXT("Harbor sonar tracks 1.4-kt ebb tide drift; tire treads on Cutter's Row apron linked to late-model coupe.");
    }
    else if (bBlackout)
    {
        LeadBanner = TEXT("CIRCUIT 1 BLACKOUT PLUNGES CORLISS COLLEGE INTO DARKNESS");
        LeadDeck   = TEXT("Grid engineers report forced breaker tamper inside Corliss Hall; campus CCTV feeds wiped offline.");
    }

    DrawRect(CrimsonInk, X + 22.0f * Scale, Y + 94.0f * Scale, 134.0f * Scale, 20.0f * Scale);
    DrawText(TEXT("BREAKING SPECIAL"), FLinearColor(0.98f, 0.96f, 0.92f, 1.0f), X + 30.0f * Scale, Y + 96.0f * Scale, SmallFont, 0.74f * Scale);
    DrawText(LeadBanner.Left(62), Ink, X + 166.0f * Scale, Y + 92.0f * Scale, Font, 1.12f * Scale);
    DrawText(LeadDeck.Left(108), InkSub, X + 24.0f * Scale, Y + 122.0f * Scale, SmallFont, 0.84f * Scale);
    DrawLine(X + 20.0f * Scale, Y + 146.0f * Scale, X + W - 20.0f * Scale, Y + 146.0f * Scale, ThinRule, 1.4f);

    // Three Crisp Broadsheet Columns (Left: Lead Dispatch & Witness Quote | Center: Police Blotter | Right: Harbor Tides & Shadow Ledger)
    const float ColTop = Y + 158.0f * Scale;
    const float ColBot = Y + H - 24.0f * Scale;
    const float Col1X = X + 24.0f * Scale;
    const float Col2X = X + 344.0f * Scale;
    const float Col3X = X + 654.0f * Scale;
    DrawLine(Col2X - 14.0f * Scale, ColTop, Col2X - 14.0f * Scale, ColBot, ThinRule, 1.0f);
    DrawLine(Col3X - 14.0f * Scale, ColTop, Col3X - 14.0f * Scale, ColBot, ThinRule, 1.0f);

    // COLUMN 1 — LEAD DISPATCH & LIVE WITNESS QUOTE
    DrawText(TEXT("LEAD FIELD DISPATCH"), CrimsonInk, Col1X, ColTop, SmallFont, 0.82f * Scale);
    DrawLine(Col1X, ColTop + 18.0f * Scale, Col2X - 26.0f * Scale, ColTop + 18.0f * Scale, RuleCol, 1.2f);
    DrawText(TEXT("REDHOOK — Precinct 76th investigators"), Ink, Col1X, ColTop + 28.0f * Scale, SmallFont, 0.80f * Scale);
    DrawText(TEXT("confirmed multiple overlapping forensic"), Ink, Col1X, ColTop + 46.0f * Scale, SmallFont, 0.80f * Scale);
    DrawText(TEXT("traces spanning Corliss Hall, Sal's"), Ink, Col1X, ColTop + 64.0f * Scale, SmallFont, 0.80f * Scale);
    DrawText(TEXT("Diner Alley, and Pier 14 Seawall."), Ink, Col1X, ColTop + 82.0f * Scale, SmallFont, 0.80f * Scale);
    DrawText(bBlackout ? TEXT("Emergency crews restored Circuit 1") : TEXT("Streetlamps remain active along Corliss"),
             Ink, Col1X, ColTop + 110.0f * Scale, SmallFont, 0.80f * Scale);
    DrawText(bBlackout ? TEXT("after an intentional breaker sabotage") : TEXT("as patrol units sweep Ravenhill Park"),
             Ink, Col1X, ColTop + 128.0f * Scale, SmallFont, 0.80f * Scale);
    DrawText(bBlackout ? TEXT("blinded municipal cameras at 21:41.") : TEXT("and the Redhook underground subway."),
             Ink, Col1X, ColTop + 146.0f * Scale, SmallFont, 0.80f * Scale);

    // Framed Eyewitness Pull-Quote Box with clean word-boundary wrapping (zero mid-word cuts!)
    const float QY = ColTop + 184.0f * Scale;
    DrawRect(FLinearColor(0.84f, 0.80f, 0.72f, 0.96f), Col1X, QY, 294.0f * Scale, 124.0f * Scale);
    DrawLine(Col1X, QY, Col1X, QY + 124.0f * Scale, CrimsonInk, 3.2f);
    DrawText(TEXT("EYEWITNESS ACCOUNT"), CrimsonInk, Col1X + 12.0f * Scale, QY + 10.0f * Scale, SmallFont, 0.74f * Scale);
    auto SplitWordLine = [](const FString& Src, int32 MaxChars, FString& OutLine, FString& OutRest)
    {
        if (Src.Len() <= MaxChars) { OutLine = Src; OutRest.Reset(); return; }
        int32 Cut = MaxChars;
        for (int32 i = MaxChars; i >= MaxChars / 2; --i)
        {
            if (Src[i] == ' ') { Cut = i; break; }
        }
        OutLine = Src.Left(Cut).TrimEnd();
        OutRest = Src.Mid(Cut).TrimStart();
    };
    FString QL1, QL2, QL3, QRem1, QRem2;
    SplitWordLine(RumorQuote, 36, QL1, QRem1);
    SplitWordLine(QRem1,      36, QL2, QRem2);
    SplitWordLine(QRem2,      34, QL3, QRem1);
    DrawText(FString::Printf(TEXT("\"%s%s"), *QL1, QL2.IsEmpty() ? TEXT("\"") : TEXT("")), Ink, Col1X + 12.0f * Scale, QY + 30.0f * Scale, SmallFont, 0.78f * Scale);
    if (!QL2.IsEmpty())
        DrawText(FString::Printf(TEXT("%s%s"), *QL2, QL3.IsEmpty() ? TEXT("\"") : TEXT("")), Ink, Col1X + 12.0f * Scale, QY + 48.0f * Scale, SmallFont, 0.78f * Scale);
    if (!QL3.IsEmpty())
        DrawText(FString::Printf(TEXT("%s\""), *QL3), Ink, Col1X + 12.0f * Scale, QY + 66.0f * Scale, SmallFont, 0.78f * Scale);
    DrawText(TEXT("— Redhook Resident, Corliss Ave"), InkSub, Col1X + 12.0f * Scale, QY + 96.0f * Scale, SmallFont, 0.74f * Scale);

    // COLUMN 2 — PRECINCT 76TH CITY POLICE BLOTTER
    DrawText(TEXT("PRECINCT 76TH POLICE BLOTTER"), CrimsonInk, Col2X, ColTop, SmallFont, 0.82f * Scale);
    DrawLine(Col2X, ColTop + 18.0f * Scale, Col3X - 26.0f * Scale, ColTop + 18.0f * Scale, RuleCol, 1.2f);

    TArray<FString> Blotter;
    if (bInCustody)    Blotter.Add(TEXT("ARREST: Prime suspect booked at 76th"));
    if (bHarborSonar)  Blotter.Add(TEXT("PIER 14: Sonar lock at 4.8m depth"));
    if (bBlackout)     Blotter.Add(TEXT("21:41: Circuit 1 cut — CCTV blinded"));
    Blotter.Add(TEXT("21:44: Express subway swipe flagged"));
    Blotter.Add(TEXT("21:46: Sal's Alley luminol match"));
    Blotter.Add(TEXT("00:15: Coastal fog slows harbor sweep"));
    for (int32 b = 0; b < FMath::Min(Blotter.Num(), 6); ++b)
    {
        const float BY = ColTop + (28.0f + b * 52.0f) * Scale;
        DrawText(FString::Printf(TEXT("▪  %s"), *Blotter[b]), b == 0 ? CrimsonInk : Ink, Col2X, BY, SmallFont, 0.78f * Scale);
        DrawLine(Col2X, BY + 32.0f * Scale, Col3X - 26.0f * Scale, BY + 32.0f * Scale, ThinRule, 0.8f);
    }

    // COLUMN 3 — HARBOR TIDES, WEATHER & KIRA VS L SHADOW LEDGER
    DrawText(TEXT("EAST RIVER TIDE & WEATHER"), CrimsonInk, Col3X, ColTop, SmallFont, 0.82f * Scale);
    DrawLine(Col3X, ColTop + 18.0f * Scale, X + W - 24.0f * Scale, ColTop + 18.0f * Scale, RuleCol, 1.2f);
    DrawText(FString::Printf(TEXT("CONDITION:  %s"), *WeatherStr), Ink, Col3X, ColTop + 28.0f * Scale, SmallFont, 0.78f * Scale);
    DrawText(TEXT("HARBOR TIDE:  1.4 KTS SE EBB"), Ink, Col3X, ColTop + 48.0f * Scale, SmallFont, 0.78f * Scale);
    DrawText(TEXT("VISIBILITY:  LOW COASTAL MIST"), Ink, Col3X, ColTop + 68.0f * Scale, SmallFont, 0.78f * Scale);
    DrawText(FString::Printf(TEXT("PRECINCT MORALE:  %d%%  ·  CASE #%d"), FMath::RoundToInt(Sim->GetPrecinctMorale() * 100.0f), Sim->GetCaseNumber()),
             Ink, Col3X, ColTop + 88.0f * Scale, SmallFont, 0.76f * Scale);
    DrawText(FString::Printf(TEXT("JEKYLL FACADE ALIBI:  %d%%%s"), FMath::RoundToInt(Sim->GetFacadeAlibiQuality() * 100.0f),
             Sim->IsWelfareCheckTriggered() ? TEXT(" [CHECK!]") : TEXT("")),
             Sim->IsWelfareCheckTriggered() ? CrimsonInk : Ink, Col3X, ColTop + 108.0f * Scale, SmallFont, 0.76f * Scale);

    // Shadow Scoreboard Box (Detective L vs. Hyde Mastermind!)
    const float SY = ColTop + 132.0f * Scale;
    const float SW = X + W - 24.0f * Scale - Col3X;
    DrawRect(FLinearColor(0.11f, 0.12f, 0.14f, 0.96f), Col3X, SY, SW, 170.0f * Scale);
    DrawText(TEXT("SHADOW CASE LEDGER"), FLinearColor(0.95f, 0.78f, 0.34f, 1.0f), Col3X + 14.0f * Scale, SY + 14.0f * Scale, SmallFont, 0.82f * Scale);
    DrawLine(Col3X + 14.0f * Scale, SY + 36.0f * Scale, Col3X + SW - 14.0f * Scale, SY + 36.0f * Scale, FLinearColor(0.42f, 0.50f, 0.58f, 0.5f), 1.0f);

    DrawText(FString::Printf(TEXT("DETECTIVE CASE CERTAINTY:  %.0f%%"), CasePct), FLinearColor(0.32f, 0.86f, 1.0f, 1.0f), Col3X + 14.0f * Scale, SY + 48.0f * Scale, SmallFont, 0.76f * Scale);
    DrawRect(FLinearColor(0.20f, 0.24f, 0.30f, 1.0f), Col3X + 14.0f * Scale, SY + 68.0f * Scale, SW - 28.0f * Scale, 8.0f * Scale);
    DrawRect(FLinearColor(0.28f, 0.86f, 1.0f, 1.0f), Col3X + 14.0f * Scale, SY + 68.0f * Scale, (SW - 28.0f * Scale) * (CasePct / 100.0f), 8.0f * Scale);

    DrawText(FString::Printf(TEXT("HYDE DECEPTION RATING:  %.0f%%"), DeceptPct), FLinearColor(0.98f, 0.34f, 0.28f, 1.0f), Col3X + 14.0f * Scale, SY + 94.0f * Scale, SmallFont, 0.76f * Scale);
    DrawRect(FLinearColor(0.20f, 0.24f, 0.30f, 1.0f), Col3X + 14.0f * Scale, SY + 114.0f * Scale, SW - 28.0f * Scale, 8.0f * Scale);
    DrawRect(FLinearColor(0.96f, 0.26f, 0.24f, 1.0f), Col3X + 14.0f * Scale, SY + 114.0f * Scale, (SW - 28.0f * Scale) * (DeceptPct / 100.0f), 8.0f * Scale);

    const FString VerdictStr = bInCustody ? TEXT("VERDICT: DETECTIVE VICTORY") : (bRoadblockLive ? TEXT("STATUS: DRAGNET ACTIVE") : TEXT("STATUS: OPEN INVESTIGATION"));
    DrawText(VerdictStr, bInCustody ? FLinearColor(0.24f, 0.92f, 0.56f, 1.0f) : FLinearColor(0.95f, 0.78f, 0.34f, 1.0f),
             Col3X + 14.0f * Scale, SY + 140.0f * Scale, SmallFont, 0.78f * Scale);
}

void AHydeHUD::DrawBelfryReconOverlay(float Scale)
{
    if (OverlayMode != EHydeOverlayMode::None) return;
    APlayerController* PC = GetOwningPlayerController();
    AHydeCharacter* Char = PC ? Cast<AHydeCharacter>(PC->GetPawn()) : nullptr;
    UWorld* W = GetWorld();
    if (!Char || !W || Char->GetActorLocation().Z < 850.0) return;

    UFont* SmallFont = GEngine->GetSmallFont();
    const FLinearColor Cyan(0.28f, 0.88f, 1.0f, 0.88f);
    const FLinearColor Gold(0.96f, 0.78f, 0.32f, 0.92f);
    const FLinearColor Crimson(0.98f, 0.30f, 0.24f, 0.92f);
    const FVector MyLoc = Char->GetActorLocation();

    // Dynamic High-Altitude Belfry / Rooftop Parkour Telemetry Strip beneath top-left pill
    const float AltMeters = FMath::Max(8.5f, static_cast<float>((MyLoc.Z - 92.0) / 100.0));
    const bool bOnBelfry = (FVector2D::Distance(FVector2D(MyLoc.X, MyLoc.Y), FVector2D(3160.0, -1120.0)) < 550.0);
    const FString ReconBanner = bOnBelfry
        ? FString::Printf(TEXT("BELFRY RECON · ALT +%.1fM · OPTICS 3.5X"), AltMeters)
        : FString::Printf(TEXT("ROOFTOP PARKOUR · ALT +%.1fM · STEALTH VANTAGE"), AltMeters);
    DrawRoundedPill(26.0f * Scale, 62.0f * Scale, 316.0f * Scale, 24.0f * Scale, 6.0f * Scale,
                    FLinearColor(0.025f, 0.045f, 0.070f, 0.82f), FLinearColor(0.28f, 0.88f, 1.0f, 0.42f));
    DrawShadowText(ReconBanner, Cyan, 38.0f * Scale, 66.0f * Scale, SmallFont, 0.72f * Scale);

    // Project clean non-overlapping long-range tactical tags onto Ashgrove PD cruisers & street NPCs below!
    TArray<FVector2D> Placed;
    int32 TaggedCount = 0;
    for (TActorIterator<AHydeVehicleActor> VIt(W); VIt && TaggedCount < 4; ++VIt)
    {
        if (VIt->IsHidden()) continue;
        const float DistCm = FVector::Dist(MyLoc, VIt->GetActorLocation());
        if (DistCm < 900.0f || DistCm > 9500.0f) continue;
        const FVector Proj = Canvas->Project(VIt->GetActorLocation() + FVector(0.0, 0.0, 145.0));
        if (Proj.Z <= 0.0 || Proj.X < 60.0 || Proj.X > Canvas->SizeX - 180.0 || Proj.Y < 95.0 || Proj.Y > Canvas->SizeY - 120.0) continue;
        const float SX = static_cast<float>(Proj.X);
        const float SY = static_cast<float>(Proj.Y);
        bool bOverlap = false;
        for (const FVector2D& P : Placed) if (FMath::Abs(SX - P.X) < 150.0f * Scale && FMath::Abs(SY - P.Y) < 28.0f * Scale) bOverlap = true;
        if (bOverlap) continue;
        Placed.Add(FVector2D(SX, SY));
        ++TaggedCount;

        const FLinearColor Col = VIt->IsPoliceVehicle() ? Crimson : Gold;
        const float B = 7.0f * Scale;
        DrawLine(SX - B, SY - B, SX + B, SY - B, Col, 1.5f);
        DrawLine(SX - B, SY + B, SX + B, SY + B, Col, 1.5f);
        DrawLine(SX - B, SY - B, SX - B, SY + B, Col, 1.5f);
        DrawLine(SX + B, SY - B, SX + B, SY + B, Col, 1.5f);
        DrawShadowText(FString::Printf(TEXT("%s · %.0fm"), *VIt->GetDisplayName().ToUpper(), DistCm / 100.0f),
                       Col, SX + 12.0f * Scale, SY - 7.0f * Scale, SmallFont, 0.72f * Scale);
    }

    for (TActorIterator<AHydeMetaHumanActor> NIt(W); NIt && TaggedCount < 7; ++NIt)
    {
        if (NIt->IsHidden() || NIt->IsDowned() || NIt->IsHiddenInContainer()) continue;
        const float DistCm = FVector::Dist(MyLoc, NIt->GetActorLocation());
        if (DistCm < 900.0f || DistCm > 7500.0f) continue;
        const FVector Proj = Canvas->Project(NIt->GetActorLocation() + FVector(0.0, 0.0, 195.0));
        if (Proj.Z <= 0.0 || Proj.X < 60.0 || Proj.X > Canvas->SizeX - 180.0 || Proj.Y < 95.0 || Proj.Y > Canvas->SizeY - 120.0) continue;
        const float SX = static_cast<float>(Proj.X);
        const float SY = static_cast<float>(Proj.Y);
        bool bOverlap = false;
        for (const FVector2D& P : Placed) if (FMath::Abs(SX - P.X) < 150.0f * Scale && FMath::Abs(SY - P.Y) < 28.0f * Scale) bOverlap = true;
        if (bOverlap) continue;
        Placed.Add(FVector2D(SX, SY));
        ++TaggedCount;

        const FLinearColor Col = (NIt->WardrobePreset == EHydeWardrobePreset::AshgrovePD) ? Crimson : Cyan;
        DrawCircleOutline(SX, SY, 6.5f * Scale, Col, 1.4f, 16);
        DrawShadowText(FString::Printf(TEXT("%s · %.0fm"), *NIt->GetNpcDisplayName().ToUpper(), DistCm / 100.0f),
                       Col, SX + 11.0f * Scale, SY - 7.0f * Scale, SmallFont, 0.72f * Scale);
    }
}

void AHydeHUD::DrawCaseMenuOverlay(UHydeSimSubsystem* Sim, float Scale)
{
    UFont* Font = GEngine->GetMediumFont();
    UFont* SmallFont = GEngine->GetSmallFont();
    const float W = 880.0f * Scale;
    const float H = 530.0f * Scale;
    const float X = (Canvas->SizeX - W) * 0.5f;
    const float Y = (Canvas->SizeY - H) * 0.5f;

    const FLinearColor Cyan(0.28f, 0.86f, 1.0f, 0.96f);
    const FLinearColor Gold(0.95f, 0.76f, 0.30f, 0.96f);
    const FLinearColor Crimson(0.96f, 0.28f, 0.24f, 0.96f);
    const FLinearColor Emerald(0.22f, 0.92f, 0.56f, 0.96f);

    DrawRect(FLinearColor(0.008f, 0.012f, 0.022f, 0.70f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
    DrawGlassCard(X, Y, W, H, 14.0f * Scale, FLinearColor(0.026f, 0.042f, 0.068f, 0.95f), Cyan);
    DrawLine(X + 24.0f * Scale, Y + 56.0f * Scale, X + W - 24.0f * Scale, Y + 56.0f * Scale, FLinearColor(0.32f, 0.68f, 0.88f, 0.28f), 1.2f);

    DrawCircleFilled(X + 26.0f * Scale, Y + 28.0f * Scale, 4.5f * Scale, Gold);
    DrawShadowText(TEXT("HYDE: REDHOOK  ·  LIFE, ROLE & PROCEDURAL SEED CONSOLE"),
                   FLinearColor(0.96f, 0.98f, 1.0f, 1.0f), X + 40.0f * Scale, Y + 18.0f * Scale, Font, 0.98f * Scale);
    DrawShadowText(TEXT("[M] Close Console"), FLinearColor(0.64f, 0.76f, 0.88f, 0.92f), X + W - 134.0f * Scale, Y + 22.0f * Scale, SmallFont, 0.80f * Scale);

    // Top Seed & Simulation Identity Telemetry Card
    const FString SeedCode = Sim ? Sim->ExportSeedCode() : TEXT("RH-20261216");
    const EHydePlayerRole CurRole = Sim ? Sim->GetCurrentRole() : EHydePlayerRole::Killer;
    FString WeatherLabel = TEXT("21:40 · STORM RAIN");
    if (UWorld* Wld = GetWorld())
    {
        if (TActorIterator<AHydeWorldDirector> DIt(Wld); DIt && DIt->IsDynamicWeatherOverrideActive())
        {
            WeatherLabel = FString::Printf(TEXT("%s · %s"), *DIt->GetWeatherClockOverride(), *DIt->GetWeatherPhaseLabel());
        }
    }

    DrawRoundedPill(X + 24.0f * Scale, Y + 72.0f * Scale, W - 48.0f * Scale, 76.0f * Scale, 10.0f * Scale,
                    FLinearColor(0.048f, 0.078f, 0.120f, 0.94f), FLinearColor(0.95f, 0.76f, 0.30f, 0.45f));
    DrawShadowText(TEXT("ACTIVE DETERMINISTIC MYSTERY SEED"), Gold, X + 42.0f * Scale, Y + 84.0f * Scale, SmallFont, 0.76f * Scale);
    DrawShadowText(FString::Printf(TEXT("%s   ·   SEED #%lld   ·   200/200 BIT-EXACT SIMCORE"), *SeedCode, static_cast<long long>(CurrentSeedNumber)),
                   FLinearColor(0.98f, 0.99f, 1.0f, 1.0f), X + 42.0f * Scale, Y + 108.0f * Scale, Font, 0.92f * Scale);
    DrawShadowText(FString::Printf(TEXT("WEATHER: %s"), *WeatherLabel), Cyan, X + W - 270.0f * Scale, Y + 112.0f * Scale, SmallFont, 0.80f * Scale);

    // 3 Playable Role Cards (Killer Sandbox, Detective L, Free Life)
    DrawShadowText(TEXT("CHOOSE ROLE / PLAYSTYLE  (KEYBOARD [1 / 2 / 3]  OR  CONTROLLER D-PAD)"),
                   FLinearColor(0.70f, 0.82f, 0.94f, 0.94f), X + 26.0f * Scale, Y + 166.0f * Scale, SmallFont, 0.80f * Scale);
    struct FRoleCard { const TCHAR* Key; const TCHAR* Name; const TCHAR* Desc; EHydePlayerRole Role; FLinearColor Col; };
    const FRoleCard Roles[3] = {
        { TEXT("[1 / UP]"),    TEXT("KILLER SANDBOX"),  TEXT("Jekyll/Hyde Triad, 6 Hitman methods, alchemy, trunk & Pier 14 disposal."), EHydePlayerRole::Killer,    Crimson },
        { TEXT("[2 / RIGHT]"), TEXT("DETECTIVE L"),     TEXT("395nm UV footprints, 3D tidal sonar, interrogations & arrest warrants."),   EHydePlayerRole::Detective, Cyan },
        { TEXT("[3 / DOWN]"),  TEXT("FREE LIFE MODE"),  TEXT("Unbounded open-world Redhook life with living routines & weather."),        EHydePlayerRole::FreeLife,  Gold }
    };
    const float CardW = (W - 72.0f * Scale) / 3.0f;
    for (int32 r = 0; r < 3; ++r)
    {
        const float RX = X + 24.0f * Scale + r * (CardW + 12.0f * Scale);
        const float RY = Y + 192.0f * Scale;
        const bool bActive = (CurRole == Roles[r].Role);
        DrawRoundedPill(RX, RY, CardW, 134.0f * Scale, 10.0f * Scale,
                        bActive ? FLinearColor(0.11f, 0.14f, 0.20f, 0.96f) : FLinearColor(0.045f, 0.068f, 0.102f, 0.88f),
                        bActive ? Roles[r].Col : FLinearColor(0.42f, 0.54f, 0.68f, 0.28f));
        DrawShadowText(bActive ? FString::Printf(TEXT("%s  ·  ACTIVE"), Roles[r].Key) : FString(Roles[r].Key),
                       Roles[r].Col, RX + 14.0f * Scale, RY + 12.0f * Scale, SmallFont, 0.76f * Scale);
        DrawShadowText(Roles[r].Name, FLinearColor(0.98f, 0.99f, 1.0f, 1.0f), RX + 14.0f * Scale, RY + 36.0f * Scale, Font, 0.90f * Scale);
        // Clean 2-line wrap
        const FString DStr(Roles[r].Desc);
        int32 Split = 32;
        for (int32 k = FMath::Min(34, DStr.Len() - 1); k >= 18; --k) { if (DStr[k] == ' ') { Split = k; break; } }
        DrawShadowText(DStr.Left(Split), FLinearColor(0.76f, 0.84f, 0.92f, 0.92f), RX + 14.0f * Scale, RY + 68.0f * Scale, SmallFont, 0.74f * Scale);
        DrawShadowText(DStr.Mid(Split + 1), FLinearColor(0.76f, 0.84f, 0.92f, 0.92f), RX + 14.0f * Scale, RY + 86.0f * Scale, SmallFont, 0.74f * Scale);
    }

    // Bottom Interactive Seed Roll, SaveV2 Export & Weather Controls!
    const float ActY = Y + 348.0f * Scale;
    const float HalfW = (W - 60.0f * Scale) * 0.5f;
    DrawRoundedPill(X + 24.0f * Scale, ActY, HalfW, 74.0f * Scale, 10.0f * Scale,
                    FLinearColor(0.050f, 0.082f, 0.124f, 0.92f), FLinearColor(0.28f, 0.86f, 1.0f, 0.42f));
    DrawShadowText(TEXT("[R / LB]  ROLL NEW PROCEDURAL MYSTERY SEED"), Cyan, X + 40.0f * Scale, ActY + 14.0f * Scale, SmallFont, 0.82f * Scale);
    DrawShadowText(TEXT("Generates a fresh culprit, motives, schedules & alibi graph."), FLinearColor(0.76f, 0.84f, 0.92f, 0.90f), X + 40.0f * Scale, ActY + 38.0f * Scale, SmallFont, 0.76f * Scale);

    DrawRoundedPill(X + 36.0f * Scale + HalfW, ActY, HalfW, 74.0f * Scale, 10.0f * Scale,
                    FLinearColor(0.045f, 0.125f, 0.088f, 0.92f), FLinearColor(0.22f, 0.92f, 0.56f, 0.48f));
    DrawShadowText(TEXT("[E / A]  EXPORT SAVE V2 SNAPSHOT (JSON)"), Emerald, X + 52.0f * Scale + HalfW, ActY + 14.0f * Scale, SmallFont, 0.82f * Scale);
    DrawShadowText(LastSaveExportStatus, FLinearColor(0.86f, 0.96f, 0.90f, 0.94f), X + 52.0f * Scale + HalfW, ActY + 38.0f * Scale, SmallFont, 0.74f * Scale);

    // Quick Controls Footer Strip
    DrawRoundedPill(X + 24.0f * Scale, Y + H - 82.0f * Scale, W - 48.0f * Scale, 54.0f * Scale, 9.0f * Scale,
                    FLinearColor(0.036f, 0.056f, 0.088f, 0.92f), FLinearColor(0.48f, 0.60f, 0.74f, 0.30f));
    DrawShadowText(TEXT("[F8] Cycle Weather (Storm -> Coastal Fog -> Pre-Dawn)   ·   [B / Y] Forensic Wall   ·   [G / View] Borough Map   ·   [N] Ledger"),
                   FLinearColor(0.88f, 0.93f, 0.98f, 0.95f), X + 42.0f * Scale, Y + H - 64.0f * Scale, SmallFont, 0.78f * Scale);
}

void AHydeHUD::DrawWorldMapOverlay(UHydeSimSubsystem* Sim, float Scale)
{
    UFont* Font = GEngine->GetMediumFont();
    UFont* SmallFont = GEngine->GetSmallFont();
    const float W = 960.0f * Scale;
    const float H = 590.0f * Scale;
    const float X = (Canvas->SizeX - W) * 0.5f;
    const float Y = (Canvas->SizeY - H) * 0.5f;

    const FLinearColor Cyan(0.28f, 0.86f, 1.0f, 0.96f);
    const FLinearColor Gold(0.95f, 0.76f, 0.30f, 0.96f);
    const FLinearColor Crimson(0.96f, 0.28f, 0.24f, 0.96f);
    const FLinearColor Emerald(0.24f, 0.90f, 0.56f, 0.96f);

    // Dim world backdrop + Frosted obsidian borough map frame
    DrawRect(FLinearColor(0.006f, 0.010f, 0.018f, 0.72f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
    DrawGlassCard(X, Y, W, H, 14.0f * Scale, FLinearColor(0.024f, 0.038f, 0.062f, 0.96f), Cyan);
    DrawLine(X + 24.0f * Scale, Y + 54.0f * Scale, X + W - 24.0f * Scale, Y + 54.0f * Scale, FLinearColor(0.32f, 0.68f, 0.88f, 0.28f), 1.2f);

    DrawCircleFilled(X + 26.0f * Scale, Y + 27.0f * Scale, 4.5f * Scale, Cyan);
    DrawShadowText(TEXT("REDHOOK BOROUGH  ·  LIVE TACTICAL MAP & FAST-TRAVEL"),
                   FLinearColor(0.96f, 0.98f, 1.0f, 1.0f), X + 40.0f * Scale, Y + 17.0f * Scale, Font, 0.96f * Scale);
    DrawShadowText(TEXT("[G / View] Close Map"), FLinearColor(0.66f, 0.78f, 0.90f, 0.92f), X + W - 148.0f * Scale, Y + 21.0f * Scale, SmallFont, 0.80f * Scale);

    // Left Live Cartographic Map Canvas (X in [-5400..14200], Y in [-6200..6800], North = +Y Up, East = +X Right)
    const float MapX = X + 24.0f * Scale;
    const float MapY = Y + 68.0f * Scale;
    const float MapW = 602.0f * Scale;
    const float MapH = 456.0f * Scale;
    DrawRoundedPill(MapX, MapY, MapW, MapH, 10.0f * Scale,
                    FLinearColor(0.016f, 0.028f, 0.048f, 0.98f), FLinearColor(0.28f, 0.64f, 0.86f, 0.36f));

    auto WorldToMap = [MapX, MapY, MapW, MapH](double WX, double WY) -> FVector2D
    {
        const float U = static_cast<float>((WX - (-5400.0)) / (14200.0 - (-5400.0)));
        const float V = 1.0f - static_cast<float>((WY - (-6200.0)) / (6800.0 - (-6200.0)));
        return FVector2D(MapX + FMath::Clamp(U, 0.01f, 0.99f) * MapW,
                         MapY + FMath::Clamp(V, 0.02f, 0.98f) * MapH);
    };
    auto DrawWorldBox = [&](double X0, double Y0, double X1, double Y1, const FLinearColor& Fill)
    {
        const FVector2D TL = WorldToMap(X0, Y1);
        const FVector2D BR = WorldToMap(X1, Y0);
        DrawRect(Fill, TL.X, TL.Y, FMath::Max(2.0f, BR.X - TL.X), FMath::Max(2.0f, BR.Y - TL.Y));
    };

    // Subtle tactical grid lines
    for (int32 gx = 1; gx < 6; ++gx)
    {
        const float LX = MapX + (MapW / 6.0f) * gx;
        DrawLine(LX, MapY + 8.0f * Scale, LX, MapY + MapH - 8.0f * Scale, FLinearColor(0.22f, 0.36f, 0.52f, 0.14f), 1.0f);
    }
    for (int32 gy = 1; gy < 5; ++gy)
    {
        const float LY = MapY + (MapH / 5.0f) * gy;
        DrawLine(MapX + 8.0f * Scale, LY, MapX + MapW - 8.0f * Scale, LY, FLinearColor(0.22f, 0.36f, 0.52f, 0.14f), 1.0f);
    }

    // East River water, Pier 14 quay, Ravenhill Park green quad, Precinct 76 civic block & city blocks
    DrawWorldBox(11200.0, -6100.0, 14100.0, 6700.0, FLinearColor(0.028f, 0.095f, 0.165f, 0.92f)); // East River
    DrawWorldBox(11050.0,  -950.0, 13450.0,  650.0, FLinearColor(0.18f, 0.22f, 0.28f, 0.92f));   // Pier 14 Finger Quay
    DrawWorldBox(3550.0,  -4300.0,  6600.0, -1100.0, FLinearColor(0.055f, 0.19f, 0.11f, 0.78f)); // Ravenhill Park
    DrawWorldBox(3400.0,   2550.0,  4800.0,  4450.0, FLinearColor(0.08f, 0.16f, 0.30f, 0.84f));  // Precinct 76th HQ
    DrawWorldBox(-3400.0,   950.0,  3450.0,  4650.0, FLinearColor(0.055f, 0.075f, 0.105f, 0.85f));
    DrawWorldBox(-3400.0, -4300.0,  3450.0,  -950.0, FLinearColor(0.055f, 0.075f, 0.105f, 0.85f));
    DrawWorldBox(5100.0,    950.0,  9100.0,  4650.0, FLinearColor(0.055f, 0.075f, 0.105f, 0.85f));

    // All 6 Drivable Redhook Borough Avenues
    const FLinearColor RoadCol(0.24f, 0.31f, 0.40f, 0.94f);
    DrawWorldBox(-4400.0,  -480.0, 10200.0,   480.0, RoadCol); // Corliss Avenue (Main E-W)
    DrawWorldBox(-4400.0,  5150.0, 10200.0,  5950.0, RoadCol); // Vanguard Street (North E-W)
    DrawWorldBox(-4400.0, -5480.0, 10200.0, -4680.0, RoadCol); // Mercer Street (South E-W)
    DrawWorldBox( 3750.0, -5480.0,  4650.0,  5950.0, RoadCol); // Ashgrove Blvd (Central N-S)
    DrawWorldBox( 9400.0, -5480.0, 10300.0,  5950.0, RoadCol); // Waterfront Dr (Harbor N-S)
    DrawWorldBox(-4500.0, -5480.0, -3700.0,  5950.0, RoadCol); // Hicks Street (West N-S)

    // Pass V49 Highlighted +14.3m Ashgrove Rooftop Sky-Bridge
    const FVector2D CatA = WorldToMap(3500.0, 1220.0);
    const FVector2D CatB = WorldToMap(4800.0, 1220.0);
    DrawLine(CatA.X, CatA.Y, CatB.X, CatB.Y, Gold, 3.2f * Scale);

    // Street & Landmark Micro-Labels (Clean non-overlapping positions across all 6 avenues!)
    const FLinearColor StCol(0.68f, 0.80f, 0.92f, 0.86f);
    auto DrawMapLabel = [&](double WX, double WY, const TCHAR* Txt, const FLinearColor& Col)
    {
        const FVector2D P = WorldToMap(WX, WY);
        DrawShadowText(Txt, Col, P.X, P.Y, SmallFont, 0.66f * Scale);
    };
    DrawMapLabel(-3100.0,   780.0, TEXT("CORLISS AVE"),    StCol);
    DrawMapLabel(-1800.0,  6240.0, TEXT("VANGUARD ST"),    StCol);
    DrawMapLabel(-1800.0, -4900.0, TEXT("MERCER ST"),      StCol);
    DrawMapLabel(-4420.0,  2650.0, TEXT("HICKS ST"),       StCol);
    DrawMapLabel( 4780.0,  3450.0, TEXT("ASHGROVE BLVD"),  StCol);
    DrawMapLabel( 7350.0, -3550.0, TEXT("WATERFRONT DR"),  StCol);
    DrawMapLabel(11580.0,   120.0, TEXT("PIER 14"),        FLinearColor(0.92f, 0.95f, 1.0f, 0.88f));
    DrawMapLabel(11650.0,  4200.0, TEXT("EAST RIVER"),     FLinearColor(0.42f, 0.78f, 1.0f, 0.86f));
    DrawMapLabel( 3820.0, -1580.0, TEXT("RAVENHILL PARK"), Emerald);

    // LIVE Traffic & Patrol Vehicles across Redhook!
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
    const float Pulse = 0.70f + 0.30f * FMath::Sin(TimeSec * 5.0f);
    if (UWorld* Wld = GetWorld())
    {
        for (TActorIterator<AHydeVehicleActor> VIt(Wld); VIt; ++VIt)
        {
            if (VIt->IsHidden()) continue;
            const FVector VL = VIt->GetActorLocation();
            if (VL.Y < -8000.0) continue; // Skip isolated interior/alley zones
            const FVector2D VP = WorldToMap(VL.X, VL.Y);
            const FLinearColor VCol = VIt->IsPoliceVehicle()
                ? (FMath::Sin(TimeSec * 8.0f) > 0.0f ? Crimson : Cyan)
                : (VIt->VehicleStyle == EHydeVehicleStyle::BrooklynYellowCab ? Gold : FLinearColor(0.74f, 0.82f, 0.90f, 0.86f));
            DrawCircleFilled(VP.X, VP.Y, (VIt->IsPoliceVehicle() ? 4.4f : 3.2f) * Scale, VCol);
        }
    }

    // All 8 Fast-Travel Waypoints on the Map + Pulsing Ring on Selected Waypoint!
    const int32 SelIdx = FMath::Abs(SelectedMapWaypointIndex) % GRedhookWaypointCount;
    for (int32 i = 0; i < GRedhookWaypointCount; ++i)
    {
        const FHydeMapWaypoint& WP = GRedhookWaypoints[i];
        const FVector2D P = WorldToMap(WP.DestPos.X, WP.DestPos.Y);
        const bool bSel = (i == SelIdx);
        const FLinearColor PinCol = WP.bIsElevated ? Gold : (WP.bHasInterior ? Cyan : FLinearColor(0.78f, 0.86f, 0.94f, 0.92f));
        if (bSel)
        {
            DrawCircleOutline(P.X, P.Y, (11.5f + 2.5f * Pulse) * Scale, Cyan, 2.0f, 24);
            DrawCircleFilled(P.X, P.Y, 6.0f * Scale, Gold);
        }
        else
        {
            DrawCircleOutline(P.X, P.Y, 5.5f * Scale, PinCol, 1.4f, 16);
            DrawCircleFilled(P.X, P.Y, 2.8f * Scale, PinCol);
        }
        DrawShadowText(FString::Printf(TEXT("%d"), i + 1), FLinearColor(0.98f, 0.99f, 1.0f, 1.0f),
                       P.X + 7.5f * Scale, P.Y - 7.0f * Scale, SmallFont, 0.68f * Scale);
    }

    // LIVE Player Marker
    if (APlayerController* PC = GetOwningPlayerController())
    {
        if (AHydeCharacter* Char = Cast<AHydeCharacter>(PC->GetPawn()))
        {
            const FVector PL = Char->GetActorLocation();
            if (PL.Y > -8000.0)
            {
                const FVector2D PP = WorldToMap(PL.X, PL.Y);
                DrawCircleOutline(PP.X, PP.Y, 8.5f * Scale, Emerald, 1.8f, 20);
                DrawCircleFilled(PP.X, PP.Y, 4.2f * Scale, Emerald);
                DrawShadowText(TEXT("YOU"), Emerald, PP.X - 12.0f * Scale, PP.Y + 10.0f * Scale, SmallFont, 0.66f * Scale);
            }
        }
    }

    // Map Legend Bar along bottom of map canvas
    DrawRoundedPill(MapX + 10.0f * Scale, MapY + MapH - 30.0f * Scale, MapW - 20.0f * Scale, 22.0f * Scale, 6.0f * Scale,
                    FLinearColor(0.02f, 0.036f, 0.058f, 0.90f), FLinearColor(0.32f, 0.56f, 0.76f, 0.32f));
    DrawShadowText(TEXT("LIVE:  GREEN=YOU   RED/BLUE=PD CRUISERS   GOLD=CABS & SKY-BRIDGE   CYAN=ENTERABLE INTERIORS"),
                   FLinearColor(0.84f, 0.90f, 0.96f, 0.92f), MapX + 20.0f * Scale, MapY + MapH - 26.0f * Scale, SmallFont, 0.66f * Scale);

    // Right Directory Panel: 8 Fast-Travel Destinations + Active Borough Causality Flags
    const float DirX = MapX + MapW + 16.0f * Scale;
    const float DirW = W - (MapW + 64.0f * Scale);
    DrawShadowText(TEXT("FAST-TRAVEL DIRECTORY (8 ZONES)"), Cyan, DirX, MapY + 2.0f * Scale, SmallFont, 0.78f * Scale);
    for (int32 i = 0; i < GRedhookWaypointCount; ++i)
    {
        const FHydeMapWaypoint& WP = GRedhookWaypoints[i];
        const bool bSel = (i == SelIdx);
        const float RowY = MapY + 24.0f * Scale + i * 53.0f * Scale;
        DrawRoundedPill(DirX, RowY, DirW, 47.0f * Scale, 8.0f * Scale,
                        bSel ? FLinearColor(0.08f, 0.16f, 0.24f, 0.96f) : FLinearColor(0.035f, 0.055f, 0.085f, 0.88f),
                        bSel ? Gold : FLinearColor(0.34f, 0.48f, 0.64f, 0.24f));
        const FString Title = FString::Printf(TEXT("[%d] %s"), i + 1, WP.Name);
        DrawShadowText(Title, bSel ? Gold : FLinearColor(0.94f, 0.97f, 1.0f, 0.96f),
                       DirX + 12.0f * Scale, RowY + 7.0f * Scale, SmallFont, 0.78f * Scale);
        DrawShadowText(WP.IntelTag, bSel ? FLinearColor(0.86f, 0.96f, 1.0f, 0.98f) : FLinearColor(0.68f, 0.78f, 0.88f, 0.86f),
                       DirX + 12.0f * Scale, RowY + 25.0f * Scale, SmallFont, 0.69f * Scale);
    }

    // Bottom Controls Footer
    DrawRoundedPill(X + 24.0f * Scale, Y + H - 52.0f * Scale, W - 48.0f * Scale, 36.0f * Scale, 8.0f * Scale,
                    FLinearColor(0.036f, 0.056f, 0.088f, 0.94f), FLinearColor(0.28f, 0.86f, 1.0f, 0.36f));
    DrawShadowText(TEXT("[LB / R] Cycle Destination    ·    [A / Enter] Fast-Travel Now    ·    [G / View] Return to Street    ·    6 Avenues · 5 Interiors · Rooftops"),
                   FLinearColor(0.92f, 0.96f, 1.0f, 0.98f), X + 42.0f * Scale, Y + H - 41.0f * Scale, SmallFont, 0.78f * Scale);
}

void AHydeHUD::DrawWarrantFormOverlay(UHydeSimSubsystem* Sim, float Scale)
{
    UFont* Font = GEngine->GetMediumFont();
    UFont* SmallFont = GEngine->GetSmallFont();
    const float W = 980.0f * Scale;
    const float H = 600.0f * Scale;
    const float X = (Canvas->SizeX - W) * 0.5f;
    const float Y = (Canvas->SizeY - H) * 0.5f;

    const FLinearColor Cyan(0.28f, 0.86f, 1.0f, 0.96f);
    const FLinearColor Gold(0.95f, 0.76f, 0.30f, 0.96f);
    const FLinearColor Crimson(0.96f, 0.28f, 0.24f, 0.96f);
    const FLinearColor Emerald(0.24f, 0.92f, 0.58f, 0.96f);

    DrawRect(FLinearColor(0.006f, 0.010f, 0.018f, 0.74f), 0.0f, 0.0f, Canvas->SizeX, Canvas->SizeY);
    DrawGlassCard(X, Y, W, H, 14.0f * Scale, FLinearColor(0.024f, 0.038f, 0.062f, 0.96f), Gold);
    DrawLine(X + 24.0f * Scale, Y + 54.0f * Scale, X + W - 24.0f * Scale, Y + 54.0f * Scale, FLinearColor(0.95f, 0.76f, 0.30f, 0.30f), 1.2f);

    // Header Bar + Live Strike-Again Clock & Adaptive Noir Audio State
    DrawCircleFilled(X + 26.0f * Scale, Y + 27.0f * Scale, 4.5f * Scale, Gold);
    DrawShadowText(TEXT("PRECINCT 76TH  ·  GRADED WARRANT EXAM & WITNESS BELIEF INSPECTOR"),
                   FLinearColor(0.96f, 0.98f, 1.0f, 1.0f), X + 40.0f * Scale, Y + 17.0f * Scale, Font, 0.94f * Scale);

    FString AudioTag = TEXT("AUDIO: CALM · STREET RAIN");
    if (UWorld* Wld = GetWorld())
    {
        if (TActorIterator<AHydeWorldDirector> DIt(Wld); DIt)
        {
            AudioTag = FString::Printf(TEXT("AUDIO: %s · %s"), *DIt->GetAudioMoodLabel(), *DIt->GetRainSurfaceLabel());
        }
    }
    const FString StrikeStr = Sim->GetStrikeAgainCountdownLabel();
    const FString TopRightStatus = bGradedWarrantSolved
        ? FString::Printf(TEXT("CASE CLOSED · GRADE %s   ·   [P] Close"), *LastGradedWarrantGrade)
        : FString::Printf(TEXT("STRIKE CLOCK: %s   ·   [P] Close"), *StrikeStr);
    DrawShadowText(TopRightStatus, bGradedWarrantSolved ? Emerald : FLinearColor(0.96f, 0.78f, 0.34f, 0.94f),
                   X + W - 294.0f * Scale, Y + 21.0f * Scale, SmallFont, 0.76f * Scale);

    // LEFT COLUMN (456px): 4-Field Graded Warrant Accusation Form (100 Points Total)
    const float Col1X = X + 24.0f * Scale;
    const float ColW = 456.0f * Scale;
    const float TopY = Y + 68.0f * Scale;

    DrawShadowText(TEXT("MAGISTRATE 4-FIELD WARRANT FILING (100 PTS · SHADOWS OF DOUBT EXAM)"),
                   Gold, Col1X, TopY, SmallFont, 0.76f * Scale);

    const hyde::HydeWorld& Raw = Sim->GetRawWorld();
    const TArray<FHydeResidentView> Suspects = Sim->GetNamedSuspects();
    FString SuspectName = TEXT("No Named Suspects");
    FString SuspectRole = TEXT("—");
    if (Suspects.Num() > 0)
    {
        const FHydeResidentView& S = Suspects[FMath::Abs(SelectedSuspectIndex) % Suspects.Num()];
        SuspectName = S.DisplayName;
        SuspectRole = S.RoleTitle;
    }

    TArray<const hyde::EvidenceRecord*> CollectedEv;
    for (const auto& Ev : Raw.Evidence())
    {
        if (Ev.collectedByPlayer) CollectedEv.Add(&Ev);
    }
    FString ExhibitTitle = TEXT("NO COLLECTED EXHIBIT (WILL BE REJECTED!)");
    FString ExhibitSub = TEXT("Inspect scene clues with [F] UV/Luminol before filing warrant");
    if (CollectedEv.Num() > 0)
    {
        const hyde::EvidenceRecord* E = CollectedEv[FMath::Abs(WarrantExhibitIndex) % CollectedEv.Num()];
        ExhibitTitle = FString::Printf(TEXT("EXHIBIT #%d · %s"), E->id, *FString(UTF8_TO_TCHAR(E->summary.c_str())).Left(38));
        FString FullDetail = UTF8_TO_TCHAR(E->forensicDetail.c_str());
        if (FullDetail.Len() > 64)
        {
            int32 Cut = 64;
            for (int32 c = 64; c >= 40; --c) { if (FullDetail[c] == ' ') { Cut = c; break; } }
            FullDetail = FullDetail.Left(Cut) + TEXT("...");
        }
        ExhibitSub = FullDetail;
    }

    struct FFieldRow { const TCHAR* Key; const TCHAR* Pts; FString Val; FString Sub; FLinearColor Accent; };
    const FFieldRow Rows[4] = {
        { TEXT("[1] SUSPECT IDENTITY"),      TEXT("40 PTS"), SuspectName, SuspectRole, Crimson },
        { TEXT("[2] MURDER WEAPON / METHOD"),TEXT("20 PTS"), FString(GWarrantWeaponLabels[FMath::Abs(WarrantWeaponIndex) % 6]), TEXT("Forensic trauma & tool-mark match"), Gold },
        { TEXT("[3] CRIME / DISPOSAL ZONE"), TEXT("20 PTS"), FString(GWarrantZoneLabels[FMath::Abs(WarrantZoneIndex) % 6]), TEXT("Verified crime-scene or river-return sector"), Cyan },
        { TEXT("[4] CORROBORATING EXHIBIT"), TEXT("20 PTS"), ExhibitTitle, ExhibitSub, CollectedEv.Num() > 0 ? Emerald : Crimson }
    };

    for (int32 i = 0; i < 4; ++i)
    {
        const float RY = TopY + 24.0f * Scale + i * 74.0f * Scale;
        DrawRoundedPill(Col1X, RY, ColW, 66.0f * Scale, 9.0f * Scale,
                        FLinearColor(0.042f, 0.068f, 0.104f, 0.94f),
                        FLinearColor(Rows[i].Accent.R, Rows[i].Accent.G, Rows[i].Accent.B, 0.50f));
        DrawShadowText(Rows[i].Key, Rows[i].Accent, Col1X + 14.0f * Scale, RY + 8.0f * Scale, SmallFont, 0.74f * Scale);
        DrawShadowText(Rows[i].Pts, FLinearColor(0.70f, 0.80f, 0.90f, 0.88f), Col1X + ColW - 58.0f * Scale, RY + 8.0f * Scale, SmallFont, 0.72f * Scale);
        DrawShadowText(Rows[i].Val.Left(48), FLinearColor(0.98f, 0.99f, 1.0f, 1.0f), Col1X + 14.0f * Scale, RY + 26.0f * Scale, Font, 0.86f * Scale);
        DrawShadowText(Rows[i].Sub.Left(68), FLinearColor(0.76f, 0.85f, 0.93f, 0.90f), Col1X + 14.0f * Scale, RY + 46.0f * Scale, SmallFont, 0.70f * Scale);
    }

    // Magistrate Graded Verdict Stamp Card (Bottom Left)
    const float StampY = TopY + 324.0f * Scale;
    const FLinearColor StampCol = !bHasGradedWarrantVerdict ? Cyan
                                : (bGradedWarrantSolved ? Emerald : Crimson);
    DrawRoundedPill(Col1X, StampY, ColW, 134.0f * Scale, 10.0f * Scale,
                    !bHasGradedWarrantVerdict ? FLinearColor(0.036f, 0.062f, 0.098f, 0.94f)
                    : (bGradedWarrantSolved ? FLinearColor(0.035f, 0.125f, 0.088f, 0.95f) : FLinearColor(0.145f, 0.040f, 0.048f, 0.95f)),
                    StampCol);

    if (bHasGradedWarrantVerdict)
    {
        DrawShadowText(FString::Printf(TEXT("MAGISTRATE VERDICT  ·  GRADE %s  (%d / 100)"), *LastGradedWarrantGrade, LastGradedWarrantScore),
                       StampCol, Col1X + 16.0f * Scale, StampY + 14.0f * Scale, Font, 0.96f * Scale);
        FString CompactBreakdown = LastGradedWarrantBreakdown;
        int32 DotPos = INDEX_NONE;
        if (CompactBreakdown.FindChar(TEXT('·'), DotPos))
        {
            CompactBreakdown = CompactBreakdown.Mid(DotPos + 1).TrimStartAndEnd();
        }
        CompactBreakdown.ReplaceInline(TEXT(" | "), TEXT("  ·  "));
        DrawShadowText(CompactBreakdown, FLinearColor(0.95f, 0.97f, 1.0f, 0.98f),
                       Col1X + 16.0f * Scale, StampY + 42.0f * Scale, SmallFont, 0.72f * Scale);
        const FString StatusMsg = bGradedWarrantSolved
            ? TEXT("VERIFIED CONVICTION · Evidence traces held in Redhook Magistrate Court.")
            : (bGradedWarrantAccepted ? TEXT("WRONGFUL ARREST SCANDAL · Precinct Morale -22% · True Killer Free!")
                                      : TEXT("MAGISTRATE REJECTED · Attach a real collected physical exhibit."));
        DrawShadowText(StatusMsg, FLinearColor(0.90f, 0.94f, 0.98f, 0.94f),
                       Col1X + 16.0f * Scale, StampY + 66.0f * Scale, SmallFont, 0.74f * Scale);
    }
    else
    {
        DrawShadowText(TEXT("AWAITING MAGISTRATE FILING  ·  [ENTER / A] SUBMIT"),
                       Cyan, Col1X + 16.0f * Scale, StampY + 16.0f * Scale, Font, 0.92f * Scale);
        DrawShadowText(TEXT("Magistrate rejects bogus/uncollected exhibits. Wrongful arrest costs -22% Morale."),
                       FLinearColor(0.84f, 0.90f, 0.96f, 0.92f), Col1X + 16.0f * Scale, StampY + 46.0f * Scale, SmallFont, 0.74f * Scale);
    }
    DrawShadowText(FString::Printf(TEXT("PRECINCT MORALE: %d%%   ·   %s"),
                   FMath::RoundToInt(Sim->GetPrecinctMorale() * 100.0f), *AudioTag),
                   Gold, Col1X + 16.0f * Scale, StampY + 102.0f * Scale, SmallFont, 0.74f * Scale);

    // RIGHT COLUMN (456px): Live Fallible Witness Belief Inspector (InspectWitnessMemories!)
    const float Col2X = Col1X + ColW + 20.0f * Scale;
    DrawShadowText(TEXT("LIVE WITNESS BELIEF INSPECTOR (WALL-OCCLUDED & FALLIBLE MEMORY)"),
                   Cyan, Col2X, TopY, SmallFont, 0.76f * Scale);

    const std::vector<hyde::WitnessBeliefAudit> Audits = Raw.InspectWitnessMemories();
    if (Audits.empty())
    {
        DrawRoundedPill(Col2X, TopY + 24.0f * Scale, ColW, 120.0f * Scale, 10.0f * Scale,
                        FLinearColor(0.036f, 0.056f, 0.088f, 0.90f), FLinearColor(0.32f, 0.56f, 0.76f, 0.34f));
        DrawShadowText(TEXT("NO EYEWITNESS BELIEFS RECORDED YET"), FLinearColor(0.92f, 0.96f, 1.0f, 0.96f),
                       Col2X + 16.0f * Scale, TopY + 46.0f * Scale, Font, 0.88f * Scale);
        DrawShadowText(TEXT("Canvass Redhook streets after incidents. Building walls block visual IDs;"),
                       FLinearColor(0.76f, 0.84f, 0.92f, 0.90f), Col2X + 16.0f * Scale, TopY + 78.0f * Scale, SmallFont, 0.74f * Scale);
        DrawShadowText(TEXT("low-light or hooded sightings log coat-only fallible beliefs."),
                       FLinearColor(0.76f, 0.84f, 0.92f, 0.90f), Col2X + 16.0f * Scale, TopY + 98.0f * Scale, SmallFont, 0.74f * Scale);
    }
    else
    {
        const int32 ShowCount = FMath::Min<int32>(static_cast<int32>(Audits.size()), 5);
        for (int32 a = 0; a < ShowCount; ++a)
        {
            const hyde::WitnessBeliefAudit& M = Audits[a];
            const float MY = TopY + 24.0f * Scale + a * 87.0f * Scale;
            const FLinearColor RelCol = M.heardOnly ? FLinearColor(0.62f, 0.72f, 0.84f, 0.94f)
                                      : (M.distorted ? Crimson : (M.sawFace ? Emerald : Gold));
            const TCHAR* RelTag = M.heardOnly ? TEXT("WALL-OCCLUDED · AUDIO ONLY")
                                : (M.distorted ? TEXT("RUMOUR DISTORTED")
                                : (M.sawFace ? TEXT("CLEAR FACE ID") : TEXT("COAT ONLY · FACE OBSCURED")));

            DrawRoundedPill(Col2X, MY, ColW, 79.0f * Scale, 9.0f * Scale,
                            FLinearColor(0.038f, 0.060f, 0.094f, 0.94f),
                            FLinearColor(RelCol.R, RelCol.G, RelCol.B, 0.44f));

            const FString WName = UTF8_TO_TCHAR(M.witnessName.c_str());
            DrawShadowText(FString::Printf(TEXT("%s  ·  CONF %d%%"), *WName.ToUpper(), FMath::RoundToInt(M.confidence * 100.0f)),
                           FLinearColor(0.96f, 0.98f, 1.0f, 1.0f), Col2X + 14.0f * Scale, MY + 9.0f * Scale, SmallFont, 0.78f * Scale);
            DrawShadowText(RelTag, RelCol, Col2X + ColW - 196.0f * Scale, MY + 9.0f * Scale, SmallFont, 0.72f * Scale);

            // Confidence bar
            DrawRect(FLinearColor(0.08f, 0.12f, 0.18f, 0.95f), Col2X + 14.0f * Scale, MY + 30.0f * Scale, ColW - 28.0f * Scale, 5.0f * Scale);
            DrawRect(RelCol, Col2X + 14.0f * Scale, MY + 30.0f * Scale, (ColW - 28.0f * Scale) * FMath::Clamp(M.confidence, 0.05f, 1.0f), 5.0f * Scale);

            const FString MSum = UTF8_TO_TCHAR(M.summary.c_str());
            DrawShadowText(MSum.Left(76), FLinearColor(0.84f, 0.90f, 0.96f, 0.94f),
                           Col2X + 14.0f * Scale, MY + 44.0f * Scale, SmallFont, 0.70f * Scale);
        }
    }

    // Bottom Controls Footer
    DrawRoundedPill(X + 24.0f * Scale, Y + H - 52.0f * Scale, W - 48.0f * Scale, 36.0f * Scale, 8.0f * Scale,
                    FLinearColor(0.036f, 0.056f, 0.088f, 0.94f), FLinearColor(0.95f, 0.76f, 0.30f, 0.36f));
    DrawShadowText(TEXT("[1–4 / D-Pad] Cycle Suspect / Weapon / Zone / Exhibit   ·   [Enter / A] File Graded Warrant   ·   [P] Close   ·   0 Through-Wall Sightings"),
                   FLinearColor(0.92f, 0.96f, 1.0f, 0.98f), X + 40.0f * Scale, Y + H - 41.0f * Scale, SmallFont, 0.76f * Scale);
}
