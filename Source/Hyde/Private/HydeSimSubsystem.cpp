#include "HydeSimSubsystem.h"
#include "HydeDualSenseBridge.h"

void UHydeSimSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    StartNewLife(20261215, EHydePlayerRole::Killer, 0, 2);
}

void UHydeSimSubsystem::Deinitialize()
{
    bInitializedLife = false;
    Super::Deinitialize();
}

FVector UHydeSimSubsystem::HydeMetersToUE(const hyde::Vec3& Pos)
{
    // 1 m = 100 UU; map Hyde +Z (south avenue) -> UE +X, Hyde +X (east) -> UE +Y, Hyde +Y (up) -> UE +Z.
    return FVector(static_cast<double>(Pos.z) * 100.0,
                   static_cast<double>(Pos.x) * 100.0,
                   static_cast<double>(Pos.y) * 100.0);
}

hyde::Vec3 UHydeSimSubsystem::UEToHydeMeters(const FVector& LocUE)
{
    return hyde::Vec3{
        static_cast<float>(LocUE.Y * 0.01),
        static_cast<float>(LocUE.Z * 0.01),
        static_cast<float>(LocUE.X * 0.01)
    };
}

void UHydeSimSubsystem::StartNewLife(int64 Seed, EHydePlayerRole Role, int32 IdentityRaw, int32 GoreModeRaw)
{
    hyde::WorldConfig Cfg;
    Cfg.seed = static_cast<uint64_t>(Seed > 0 ? Seed : 20261215);
    Cfg.role = static_cast<hyde::Role>(static_cast<uint8_t>(Role));
    Cfg.identity = static_cast<hyde::Identity>(FMath::Clamp(IdentityRaw, 0, 6));
    Cfg.goreMode = static_cast<hyde::GoreMode>(FMath::Clamp(GoreModeRaw, 0, 2));
    Cfg.playerName = "Alex Mercer";

    WorldSim.Init(Cfg);
    bInitializedLife = true;
    SyncDualSenseHardware();
}

EHydePlayerRole UHydeSimSubsystem::GetCurrentRole() const
{
    return static_cast<EHydePlayerRole>(static_cast<uint8>(WorldSim.Config().role));
}

EHydePlayerRole UHydeSimSubsystem::TogglePlayerRole()
{
    const EHydePlayerRole Next = (GetCurrentRole() == EHydePlayerRole::Killer)
        ? EHydePlayerRole::Detective
        : EHydePlayerRole::Killer;
    const int64 Seed = (Next == EHydePlayerRole::Detective) ? 20261216 : 20261215;
    StartNewLife(Seed, Next, 0, 2);
    return Next;
}

FString UHydeSimSubsystem::AccuseSuspectById(int32 SuspectActorId)
{
    const hyde::ActionResult Res = WorldSim.AccuseAndArrest(SuspectActorId);
    SyncDualSenseHardware();
    return UTF8_TO_TCHAR(Res.message.c_str());
}

FString UHydeSimSubsystem::TriggerCorlissBlackout()
{
    const hyde::ActionResult Res = WorldSim.CutPowerCircuit(1);
    SyncDualSenseHardware();
    return UTF8_TO_TCHAR(Res.message.c_str());
}

TArray<FString> UHydeSimSubsystem::GetRecentFeedHeadlines(int32 MaxCount) const
{
    TArray<FString> Out;
    const auto& Log = WorldSim.EventLog();
    const int32 Total = static_cast<int32>(Log.size());
    for (int32 i = Total - 1; i >= 0 && Out.Num() < MaxCount; --i)
    {
        Out.Add(UTF8_TO_TCHAR(Log[i].text.c_str()));
    }
    return Out;
}


TArray<FHydeResidentView> UHydeSimSubsystem::GetNamedSuspects() const
{
    TArray<FHydeResidentView> Out;
    for (const hyde::Resident& R : WorldSim.Residents())
    {
        if (!R.isNamed || R.isPolice)
        {
            continue;
        }
        FHydeResidentView V;
        V.ActorId = R.id;
        V.DisplayName = UTF8_TO_TCHAR(R.name.c_str());
        V.RoleTitle = UTF8_TO_TCHAR(R.roleTitle.c_str());
        V.LocationUE = HydeMetersToUE(R.pos);
        V.YawDegreesUE = FMath::RadiansToDegrees(R.yawRad);
        V.StateRaw = static_cast<int32>(R.state);
        V.OutfitRaw = static_cast<int32>(R.outfit);
        V.bIsPolice = R.isPolice;
        V.bIsNamed = R.isNamed;
        V.SuspicionOfPlayer = WorldSim.HasGoldChainForSuspect(R.id) ? 1.0f : R.suspicionOfPlayer;
        Out.Add(MoveTemp(V));
    }
    return Out;
}


void UHydeSimSubsystem::StepSimSeconds(int32 DeltaSimSeconds)
{
    if (!bInitializedLife || DeltaSimSeconds <= 0)
    {
        return;
    }
    WorldSim.Step(DeltaSimSeconds);
    SyncDualSenseHardware();
}

void UHydeSimSubsystem::SetPlayerPoseUE(const FVector& LocationUE, float YawDegreesUE)
{
    if (!bInitializedLife)
    {
        return;
    }
    const hyde::Vec3 Desired = UEToHydeMeters(LocationUE);
    const hyde::Vec3 Resolved = WorldSim.ResolveCollision2D(Desired, 0.55f);
    WorldSim.SetPlayerPose(Resolved, FMath::DegreesToRadians(YawDegreesUE));
}

FString UHydeSimSubsystem::SprayLuminolNearPlayer()
{
    const hyde::ActionResult Res = WorldSim.SprayLuminolNearPlayer();
    return UTF8_TO_TCHAR(Res.message.c_str());
}

FString UHydeSimSubsystem::ScanUVNearPlayer()
{
    const hyde::ActionResult Res = WorldSim.ScanUvNearPlayer();
    return UTF8_TO_TCHAR(Res.message.c_str());
}

FString UHydeSimSubsystem::PerformPrimaryNearbyAction(float MaxRangeMeters)
{
    return PerformNearbyActionIndex(0, MaxRangeMeters);
}

FString UHydeSimSubsystem::PerformNearbyActionIndex(int32 ActionIndex, float MaxRangeMeters)
{
    const std::vector<hyde::ContextAction> Actions = WorldSim.GetAvailableActionsNearPlayer(MaxRangeMeters);
    if (ActionIndex < 0 || ActionIndex >= static_cast<int32>(Actions.size()))
    {
        return TEXT("");
    }
    const hyde::ActionResult Res = WorldSim.PerformContextAction(Actions[ActionIndex]);
    if (Actions[ActionIndex].isDangerous && Res.success)
    {
        hyde::controller::PlayImpactJolt(0.85f);
    }
    SyncDualSenseHardware();
    return UTF8_TO_TCHAR(Res.message.c_str());
}

FString UHydeSimSubsystem::CallFakePoliceTip(const FString& DiversionZoneId)
{
    const hyde::ActionResult Res = WorldSim.CallFakePoliceTip(TCHAR_TO_UTF8(*DiversionZoneId));
    SyncDualSenseHardware();
    return UTF8_TO_TCHAR(Res.message.c_str());
}

void UHydeSimSubsystem::DriveVehicleInput(float Throttle, float Steer, float DeltaSeconds)
{
    if (!bInitializedLife) return;
    WorldSim.UpdateDrivingVehicle(Throttle, Steer, DeltaSeconds);
}

FString UHydeSimSubsystem::ExitCurrentVehicle()
{
    const hyde::ActionResult Res = WorldSim.ExitVehicle();
    return UTF8_TO_TCHAR(Res.message.c_str());
}

bool UHydeSimSubsystem::IsDrivingVehicle() const
{
    return WorldSim.Player().drivingVehicleId != hyde::kInvalidVehicle;
}

FString UHydeSimSubsystem::GetWeatherName() const
{
    return UTF8_TO_TCHAR(hyde::WeatherName(WorldSim.Weather()));
}

FString UHydeSimSubsystem::GetDistrictName() const
{
    const hyde::ZoneDef* Z = WorldSim.GetZone(WorldSim.Player().currentZoneId);
    return UTF8_TO_TCHAR(hyde::DistrictName(Z ? Z->district : hyde::DistrictId::CorlissCollege));
}

FString UHydeSimSubsystem::GetDisguiseName() const
{
    return UTF8_TO_TCHAR(hyde::DisguiseName(WorldSim.Player().disguise));
}

int32 UHydeSimSubsystem::GetPlayerCash() const
{
    return WorldSim.Player().cash;
}

bool UHydeSimSubsystem::IsPlayerBloody() const
{
    return WorldSim.Player().bloodyClothing;
}

bool UHydeSimSubsystem::IsDolanTailing() const
{
    return WorldSim.Police().dolanTailingPlayer;
}

bool UHydeSimSubsystem::IsDistrictBlackedOut(int32 DistrictRaw) const
{
    const auto D = static_cast<hyde::DistrictId>(FMath::Clamp(DistrictRaw, 0, 5));
    return WorldSim.GetDistrictState(D).powerOutageActive;
}

FString UHydeSimSubsystem::GetLatestFeedHeadline() const
{
    if (!WorldSim.EventLog().empty())
    {
        return UTF8_TO_TCHAR(WorldSim.EventLog().back().text.c_str());
    }
    return TEXT("");
}

TArray<FVector> UHydeSimSubsystem::GetMemorialLocationsUE() const
{
    TArray<FVector> Out;
    for (const hyde::MemorialShrine& M : WorldSim.Memorials())
    {
        Out.Add(HydeMetersToUE(M.pos));
    }
    return Out;
}


FString UHydeSimSubsystem::ExportSeedCode() const
{
    return UTF8_TO_TCHAR(WorldSim.ExportSeedCode().c_str());
}

FString UHydeSimSubsystem::SerializeSaveV2() const
{
    return UTF8_TO_TCHAR(WorldSim.SerializeSaveV2().c_str());
}

void UHydeSimSubsystem::SyncDualSenseHardware() const
{
    const int32 Heat = static_cast<int32>(WorldSim.Police().heat);
    const bool bDolanTailing = WorldSim.Police().dolanTailingPlayer;
    if (Heat >= 4)
    {
        hyde::controller::SetHeatLightbar(hyde::controller::LightbarMood::ReportRed);
        hyde::controller::PlayHeartbeatPulse(0.75f);
    }
    else if (Heat >= 2 || bDolanTailing)
    {
        hyde::controller::SetHeatLightbar(hyde::controller::LightbarMood::WatchedAmber);
    }
    else
    {
        hyde::controller::SetHeatLightbar(hyde::controller::LightbarMood::CalmBlue);
    }
}

FString UHydeSimSubsystem::GetFormattedClock() const
{
    const std::string Clock = hyde::FormatSimClock(WorldSim.Now());
    return UTF8_TO_TCHAR(Clock.c_str());
}

int32 UHydeSimSubsystem::GetHeatLevel() const
{
    return static_cast<int32>(WorldSim.Police().heat);
}

FString UHydeSimSubsystem::GetPlayerZoneName() const
{
    const std::string Zone = WorldSim.ZoneDisplayName(WorldSim.Player().currentZoneId);
    return UTF8_TO_TCHAR(Zone.c_str());
}

FVector UHydeSimSubsystem::GetPlayerLocationUE() const
{
    return HydeMetersToUE(WorldSim.Player().pos);
}

TArray<FHydeResidentView> UHydeSimSubsystem::GetResidentSnapshots() const
{
    TArray<FHydeResidentView> Out;
    Out.Reserve(static_cast<int32>(WorldSim.Residents().size()));
    for (const hyde::Resident& R : WorldSim.Residents())
    {
        FHydeResidentView V;
        V.ActorId = R.id;
        V.DisplayName = UTF8_TO_TCHAR(R.name.c_str());
        V.RoleTitle = UTF8_TO_TCHAR(R.roleTitle.c_str());
        V.LocationUE = HydeMetersToUE(R.pos);
        V.YawDegreesUE = FMath::RadiansToDegrees(R.yawRad);
        V.StateRaw = static_cast<int32>(R.state);
        V.OutfitRaw = static_cast<int32>(R.outfit);
        V.bIsPolice = R.isPolice;
        V.bIsNamed = R.isNamed;
        V.SuspicionOfPlayer = R.suspicionOfPlayer;
        Out.Add(MoveTemp(V));
    }
    return Out;
}


TArray<FHydeVehicleView> UHydeSimSubsystem::GetVehicleSnapshots() const
{
    TArray<FHydeVehicleView> Out;
    Out.Reserve(static_cast<int32>(WorldSim.Vehicles().size()));
    for (const hyde::Vehicle& Veh : WorldSim.Vehicles())
    {
        FHydeVehicleView V;
        V.VehicleId = Veh.id;
        V.Name = UTF8_TO_TCHAR(Veh.name.c_str());
        V.LocationUE = HydeMetersToUE(Veh.pos);
        V.YawDegreesUE = FMath::RadiansToDegrees(Veh.yawRad);
        V.bIsPolice = Veh.isPolice;
        V.bOccupiedByPlayer = Veh.occupiedByPlayer;
        Out.Add(MoveTemp(V));
    }
    return Out;
}


TArray<FHydeEvidenceView> UHydeSimSubsystem::GetEvidenceSnapshots() const
{
    TArray<FHydeEvidenceView> Out;
    Out.Reserve(static_cast<int32>(WorldSim.Evidence().size()));
    for (const hyde::EvidenceRecord& Ev : WorldSim.Evidence())
    {
        FHydeEvidenceView V;
        V.EvidenceId = Ev.id;
        V.KindRaw = static_cast<int32>(Ev.kind);
        V.LocationUE = HydeMetersToUE(Ev.pos);
        V.NakedEyeVisibility = Ev.nakedEyeVisibility;
        V.LuminolVisibility = Ev.luminolVisibility;
        V.Summary = UTF8_TO_TCHAR(Ev.summary.c_str());
        Out.Add(MoveTemp(V));
    }
    return Out;
}


TArray<FHydeContextActionView> UHydeSimSubsystem::GetNearbyActions(float MaxRangeMeters) const
{
    TArray<FHydeContextActionView> Out;
    const std::vector<hyde::ContextAction> Actions = WorldSim.GetAvailableActionsNearPlayer(MaxRangeMeters);
    Out.Reserve(static_cast<int32>(Actions.size()));
    for (const hyde::ContextAction& Act : Actions)
    {
        FHydeContextActionView V;
        V.KindRaw = static_cast<int32>(Act.kind);
        V.TargetId = Act.targetId;
        V.SecondaryId = Act.secondaryId;
        V.Label = UTF8_TO_TCHAR(Act.label.c_str());
        V.Subtitle = UTF8_TO_TCHAR(Act.subtitle.c_str());
        V.bIsDangerous = Act.isDangerous;
        Out.Add(MoveTemp(V));
    }
    return Out;
}

float UHydeSimSubsystem::GetSerumLevel() const
{
    return WorldSim.Metabolism().serumLevel;
}

FString UHydeSimSubsystem::GetSerumPhaseLabel() const
{
    return UTF8_TO_TCHAR(hyde::SerumPhaseName(WorldSim.Metabolism().phase));
}

float UHydeSimSubsystem::GetBodyMassKg() const
{
    return WorldSim.Metabolism().bodyMassKg;
}

float UHydeSimSubsystem::GetHeartbeatBpm() const
{
    return WorldSim.Metabolism().heartbeatBpm;
}

bool UHydeSimSubsystem::IsPlayerScentMasked() const
{
    return WorldSim.IsPlayerScentMasked();
}

FString UHydeSimSubsystem::AdjustSerum(float DeltaSerum)
{
    const hyde::ActionResult Res = WorldSim.AdjustSerumLevel(DeltaSerum);
    SyncDualSenseHardware();
    return UTF8_TO_TCHAR(Res.message.c_str());
}

FString UHydeSimSubsystem::CraftAndDeployAlchemy(int32 CompoundRaw, int32 TargetActorId)
{
    const auto Compound = static_cast<hyde::AlchemyCompound>(FMath::Clamp(CompoundRaw, 0, 5));
    WorldSim.CraftAlchemyCompound(Compound);
    const hyde::ActionResult Res = WorldSim.DeployAlchemyCompound(Compound, TargetActorId);
    SyncDualSenseHardware();
    return UTF8_TO_TCHAR(Res.message.c_str());
}

FString UHydeSimSubsystem::ArmOrTriggerIndustrialTrap(int32 TrapId, bool bTriggerNow)
{
    const hyde::ActionResult Res = bTriggerNow
        ? WorldSim.TriggerIndustrialTrap(TrapId)
        : WorldSim.ArmIndustrialTrap(TrapId);
    if (Res.success && bTriggerNow)
    {
        hyde::controller::PlayImpactJolt(0.95f);
    }
    SyncDualSenseHardware();
    return UTF8_TO_TCHAR(Res.message.c_str());
}

FString UHydeSimSubsystem::RegisterShatteredDebrisUE(const FVector& WorldPosUE, const FString& DebrisKind)
{
    const hyde::ActionResult Res = WorldSim.RegisterMicroDebrisNode(
        UEToHydeMeters(WorldPosUE), TCHAR_TO_UTF8(*DebrisKind), hyde::kPlayerId);
    return UTF8_TO_TCHAR(Res.message.c_str());
}

float UHydeSimSubsystem::GetPrecinctMorale() const
{
    return WorldSim.Police().precinctMorale;
}

FString UHydeSimSubsystem::GetPrecinctPostureLabel() const
{
    return UTF8_TO_TCHAR(hyde::PrecinctPostureName(WorldSim.Police().goapPosture));
}

FString UHydeSimSubsystem::GetMindsEyeSummary(const FString& ZoneId) const
{
    const hyde::MindsEyeSequence Seq = WorldSim.BuildMindsEyeReplay(TCHAR_TO_UTF8(*ZoneId));
    return UTF8_TO_TCHAR(Seq.reconstructionSummary.c_str());
}

FString UHydeSimSubsystem::GetStrikeAgainCountdownLabel() const
{
    const int32 RemSec = WorldSim.SecondsUntilNextStrike();
    if (RemSec < 0)
    {
        return TEXT("INACTIVE");
    }
    const int32 Hrs = RemSec / 3600;
    const int32 Mins = (RemSec % 3600) / 60;
    return FString::Printf(TEXT("%02dh %02dm%s"), Hrs, Mins, WorldSim.IsStrikeImminent() ? TEXT(" [IMMINENT]") : TEXT(""));
}

float UHydeSimSubsystem::GetFacadeAlibiQuality() const
{
    return WorldSim.Player().facade.alibiQuality;
}

bool UHydeSimSubsystem::IsWelfareCheckTriggered() const
{
    return WorldSim.Player().facade.welfareCheckTriggered;
}

int32 UHydeSimSubsystem::GetCaseNumber() const
{
    return WorldSim.CaseNumber();
}

int32 UHydeSimSubsystem::GetPriorCaseTraceCount() const
{
    return static_cast<int32>(WorldSim.PriorCaseTraces().size());
}

FString UHydeSimSubsystem::SubmitGradedWarrantForm(int32 SuspectActorId, int32 WeaponTagRaw, const FString& CrimeZoneId, int32 ExhibitId)
{
    hyde::WarrantForm Form;
    Form.suspectId = SuspectActorId;
    Form.murderWeapon = static_cast<hyde::WeaponTag>(FMath::Clamp(WeaponTagRaw, 0, 8));
    Form.crimeZoneId = TCHAR_TO_UTF8(*CrimeZoneId);
    Form.corroboratingExhibitId = ExhibitId;
    const hyde::WarrantGradeResult Res = WorldSim.SubmitGradedWarrant(Form);
    SyncDualSenseHardware();
    return FString::Printf(TEXT("%s (%s)"), UTF8_TO_TCHAR(Res.verdictSummary.c_str()), UTF8_TO_TCHAR(Res.breakdown.c_str()));
}
