#pragma once

#include "HydeWorldData.h"

#include <string>
#include <vector>

#if defined(__GNUC__) || defined(__clang__)
#define HYDE_SIM_EXPORT __attribute__((visibility("default")))
#elif defined(_WIN32)
#define HYDE_SIM_EXPORT __declspec(dllexport)
#else
#define HYDE_SIM_EXPORT
#endif

namespace hyde {

class HYDE_SIM_EXPORT HydeWorld {
public:
    HydeWorld() = default;

    // Initialize or re-seed a complete Redhook life.
    void Init(const WorldConfig& config);

    // Advance deterministic simulation by deltaSimSeconds (>= 0).
    void Step(int32_t deltaSimSeconds);

    // -------------------------------------------------------------------------
    // Player Movement, Stealth & Vehicle Controls
    // -------------------------------------------------------------------------
    void SetPlayerPose(const Vec3& pos, float yawRad);
    Vec3 ResolveCollision2D(const Vec3& desiredPos, float radius = 0.55f) const;
    bool HasLineOfSight2D(const Vec3& fromPos, const Vec3& toPos) const;
    void SetPlayerSneaking(bool sneaking);
    void SetPlayerFlashlight(bool on);
    void SetPlayerFocusMode(bool on);
    void SetGoreMode(GoreMode mode) { config_.goreMode = mode; }
    ActionResult ToggleHideInShadows();
    ActionResult ThrowDistraction(const Vec3& targetPos);
    ActionResult PhotographNearby();
    ActionResult EnterVehicle(VehicleId vehicleId);
    ActionResult ExitVehicle();
    void UpdateDrivingVehicle(float throttle, float steer, float dtSeconds);
    ActionResult StashBodyInVehicle(VehicleId vehicleId);
    ActionResult DumpVehicleTrunk(VehicleId vehicleId);
    ActionResult BribeResident(ActorId residentId);
    ActionResult IntimidateResident(ActorId residentId);
    ActionResult CallFakePoliceTip(const std::string& diversionZoneId);
    ActionResult BuyLocalSupply(const std::string& itemKind);
    ActionResult PayRespectsAtMemorial(int32_t memorialId);
    ActionResult ForceLockLoud(PropId propId);

    // -------------------------------------------------------------------------
    // Jekyll <-> Hyde Metabolism, 6-Recipe Alchemy & 5 Industrial Traps (Spec 03 & 04)
    // -------------------------------------------------------------------------
    ActionResult AdjustSerumLevel(float deltaSerum);
    ActionResult CraftAlchemyCompound(AlchemyCompound compound);
    ActionResult DeployAlchemyCompound(AlchemyCompound compound, ActorId targetId = kInvalidActor);
    ActionResult ArmIndustrialTrap(int32_t trapId);
    ActionResult TriggerIndustrialTrap(int32_t trapId);
    ActionResult ApplyAnatomicalTrauma(ActorId targetId, AnatomicalZone zone, float severity, WeaponTag weapon);
    bool IsPlayerScentMasked() const;

    // -------------------------------------------------------------------------
    // Forensic Causality DAG, Blood Oxidation & Mind's Eye Replay (Spec 03 & 04)
    // -------------------------------------------------------------------------
    bool LinkEvidenceCausality(EvidenceId parentId, EvidenceId childId);
    DagValidationReport ValidateCausalityDag() const;
    BloodOxidationStage GetBloodOxidationStage(const EvidenceRecord& ev) const;
    MindsEyeSequence BuildMindsEyeReplay(const std::string& zoneId) const;
    ActionResult RegisterMicroDebrisNode(const Vec3& pos, const std::string& debrisKind, ActorId sourceId);

    // -------------------------------------------------------------------------
    // Core Sandbox Verbs (Killer, Detective, Free Life)
    // -------------------------------------------------------------------------
    ActionResult PerformContextAction(const ContextAction& action);
    ActionResult PickUpProp(PropId propId);
    ActionResult DropEquippedProp();
    ActionResult EquipProp(PropId propId);
    ActionResult EquipDisguise(DisguiseType disguise);
    ActionResult PickLock(PropId propId);
    ActionResult TamperProp(PropId propId);
    ActionResult PoisonProp(PropId propId);
    ActionResult SetPropOnFire(PropId propId);
    ActionResult CutPowerCircuit(int32_t circuitId);
    ActionResult AttackResident(ActorId targetId, WeaponTag weaponOverride = WeaponTag::None);
    ActionResult PushResidentFromHeight(ActorId targetId);
    ActionResult StartDraggingBody(ActorId bodyId);
    ActionResult DropDraggedBody();
    ActionResult HideBodyInProp(PropId containerPropId);
    ActionResult DisposeBody(PropId disposalPropId);
    ActionResult CleanBloodEvidence(EvidenceId evidenceId, bool useBleach);
    ActionResult PlantEvidenceOnResident(PropId propId, ActorId frameTargetId);
    ActionResult DestroyCctvTapes(CameraId cameraId);
    ActionResult StalkResident(ActorId targetId);
    ActionResult SpreadRumour(ActorId listenerId, ActorId aboutId, const std::string& claim);
    ActionResult RideSubway(const std::string& destinationZoneId);
    ActionResult ClimbVerticalRoute(const std::string& destinationZoneId);
    ActionResult AttendDailyObligation();
    ActionResult SleepHours(int32_t hours);
    ActionResult BoardFerryToLeave();
    ActionResult StopKillingAndRetire();  // Triggers "The Ghost" if undetected after killing

    // -------------------------------------------------------------------------
    // Detective & Forensics Tools
    // -------------------------------------------------------------------------
    ActionResult InspectEvidence(EvidenceId evidenceId);
    ActionResult SprayLuminolNearPlayer();
    ActionResult ScanUvNearPlayer();
    ActionResult DustFingerprints(EvidenceId evidenceId);
    ActionResult AnalyzeBloodSpatter(EvidenceId evidenceId);
    ActionResult ExamineTimeOfDeath(ActorId deadResidentId);
    ActionResult PullCctvFootage(CameraId cameraId);
    ActionResult SubmitEvidenceToLab(EvidenceId evidenceId, bool priority);
    ActionResult RequestWarrant(ActorId suspectId);
    DialogueReply AskResident(ActorId residentId, QuestionTopic topic, ActorId aboutActorId = kInvalidActor);
    DialogueReply InterrogateResident(ActorId residentId, InterrogationTactic tactic, EvidenceId presentedEvidence = kInvalidEvidence);
    ActionResult AccuseAndArrest(ActorId suspectId);
    WarrantGradeResult SubmitGradedWarrant(const WarrantForm& form);
    int32_t SecondsUntilNextStrike() const;
    bool IsStrikeImminent() const;
    std::vector<WitnessBeliefAudit> InspectWitnessMemories(ActorId residentId = kInvalidActor) const;

    // Cross-Case Evidence Persistence through the Redhook Ledger (Hitman: Blood Money)
    std::vector<PersistentCaseTrace> ExtractCarryOverTraces() const;
    void ImportPriorCaseTraces(const std::vector<PersistentCaseTrace>& traces, int32_t nextCaseNumber);

    // -------------------------------------------------------------------------
    // Detective Corkboard & Killer Journal
    // -------------------------------------------------------------------------
    PinId PinPersonToCorkboard(ActorId actorId);
    PinId PinEvidenceToCorkboard(EvidenceId evidenceId);
    ActionResult LinkCorkboardPins(PinId a, PinId b);
    bool HasGoldChainForSuspect(ActorId suspectId) const;

    // -------------------------------------------------------------------------
    // Contextual Queries (for 3D HUD & Controller prompts)
    // -------------------------------------------------------------------------
    std::vector<ContextAction> GetAvailableActionsNearPlayer(float maxRange = 4.2f) const;
    std::string FindZoneAt(const Vec3& pos) const;
    std::string ZoneDisplayName(const std::string& zoneId) const;
    const ZoneDef* GetZone(const std::string& zoneId) const;
    const Resident* FindResident(ActorId id) const;
    Resident* FindResidentMutable(ActorId id);
    const WorldProp* FindProp(PropId id) const;
    WorldProp* FindPropMutable(PropId id);
    const EvidenceRecord* FindEvidence(EvidenceId id) const;
    EvidenceRecord* FindEvidenceMutable(EvidenceId id);
    const CctvCamera* FindCamera(CameraId id) const;
    CctvCamera* FindCameraMutable(CameraId id);

    // Fairness guard & diagnostics
    FairnessReport VerifyCaseFairness() const;
    uint64_t ComputeStateHash() const;

    // Save / Load / Migration / "Solve My Murder" Seed Codes
    std::string SerializeSaveV2() const;
    bool DeserializeSave(const std::string& payload, std::string* errorOut = nullptr);
    static std::string MigrateSaveV1ToV2(const std::string& v1Payload);
    std::string ExportSeedCode() const;
    static bool ParseSeedCode(const std::string& code, WorldConfig& outConfig);

    // Read-only state accessors
    const WorldConfig& Config() const { return config_; }
    SimTick Now() const { return simTick_; }
    WeatherType Weather() const { return weather_; }
    float RiverTidePhase() const { return riverTidePhase_; }
    EndingType Ending() const { return ending_; }
    const std::string& EndingSummary() const { return endingSummary_; }
    const PlayerState& Player() const { return player_; }
    const PoliceState& Police() const { return police_; }
    const KillerAIState& KillerAI() const { return killerAI_; }
    const std::vector<ZoneDef>& Zones() const { return zones_; }
    const std::vector<BuildingCollider>& BuildingColliders() const { return colliders_; }
    const std::vector<Vehicle>& Vehicles() const { return vehicles_; }
    const std::vector<CctvCamera>& Cameras() const { return cameras_; }
    const std::vector<WorldProp>& Props() const { return props_; }
    const std::vector<Resident>& Residents() const { return residents_; }
    const std::vector<EvidenceRecord>& Evidence() const { return evidence_; }
    const std::vector<CorkboardPin>& CorkboardPins() const { return pins_; }
    const std::vector<CorkboardThread>& CorkboardThreads() const { return threads_; }
    const std::vector<NewsArticle>& PressFeed() const { return pressFeed_; }
    const std::vector<GossipPost>& GossipFeed() const { return gossipFeed_; }
    const std::vector<FeedEvent>& EventLog() const { return eventLog_; }
    const std::vector<ActionLogEntry>& ActionLog() const { return actionLog_; }
    const std::vector<MemorialShrine>& Memorials() const { return memorials_; }
    const std::vector<IndustrialTrap>& IndustrialTraps() const { return industrialTraps_; }
    const MetabolismState& Metabolism() const { return metabolism_; }
    int32_t CaseNumber() const { return caseNumber_; }
    const std::vector<PersistentCaseTrace>& PriorCaseTraces() const { return priorCaseTraces_; }
    const std::vector<WarrantGradeResult>& WarrantHistory() const { return warrantHistory_; }
    DistrictWorldState GetDistrictState(DistrictId district) const;
    bool IsCircuitBlackedOut(int32_t circuitId) const;

private:
    // Setup helpers (HydeRedhookSetup.cpp)
    void BuildRedhookMap();
    void BuildNamedResidents();
    void BuildBackgroundPedestrians();
    void BuildWorldProps();
    void BuildCctvNetwork();
    void BuildVehiclesAndColliders();
    void BuildIndustrialTraps();
    void ConfigurePlayerIdentity();
    void ConfigureScenarioAndKillerAI();

    // Simulation helpers (HydeSimulation.cpp)
    void UpdateWeatherAndTide(int32_t dt);
    void UpdateTrafficVehicles(int32_t dt);
    void UpdateDistrictWorldStates();
    void SpawnMemorialForVictim(const Resident& victim);
    void UpdateResidents(int32_t dt);
    void UpdateEvidenceDecayAndLab(int32_t dt);
    void UpdateCctvSystem();
    void UpdatePlayerObligationAndMeters(int32_t dt);
    void UpdateMetabolismAndTraps(int32_t dt);
    void UpdatePrecinctGoapDirector();
    void UpdateFiresAndTamperedHazards(int32_t dt);
    void NotifyWitnessesOfEvent(const Vec3& eventPos,
                                const std::string& zoneId,
                                ActorId actorId,
                                DisguiseType disguise,
                                const std::string& eventKind,
                                const std::string& summary,
                                float loudnessRadius,
                                float severity);
    void PropagateRumours(int32_t dt);

    // Forensics & crime helpers (HydeActions.cpp)
    EvidenceId AddEvidence(const EvidenceRecord& rec);
    void EmitCrimeTraces(ActorId culpritId, ActorId victimId, const Vec3& pos, const std::string& zoneId, WeaponTag weapon, bool culpritGloved);
    void ExecuteResidentKill(ActorId culpritId, ActorId victimId, WeaponTag weapon, bool stagedAccident, bool culpritGloved);
    void PushFeedEvent(const std::string& category, const std::string& text);
    void RecordAction(const std::string& action, int32_t argA = -1, int32_t argB = -1, const std::string& textArg = "");
    void PublishLedgerArticle(const std::string& headline, const std::string& body, float pressureDelta);
    void PostCampusGossip(const std::string& author, const std::string& text, bool viralVideo = false);
    bool CheckKillerCodeViolation(ActorId victimId, const std::string& zoneId, int32_t witnessesAlerted);

    // Police & Adaptive Killer AI (HydeAI.cpp)
    void UpdatePolicePipeline(int32_t dt);
    void UpdateDolanHunch(int32_t dt);
    void UpdateAdaptiveKillerAI(int32_t dt);
    void EnsureFairnessForKillerMurder(ActorId killerId, ActorId victimId, const std::string& zoneId);
    void CheckEndingConditions();
    void TriggerEnding(EndingType type, const std::string& summary);

    WorldConfig config_;
    SimRng rng_;
    SimTick simTick_ = 8 * kSecondsPerHour;  // Start Day 1 at 08:00
    WeatherType weather_ = WeatherType::Rain;
    SimTick nextWeatherChangeTick_ = 14 * kSecondsPerHour;
    float riverTidePhase_ = 0.0f;
    EndingType ending_ = EndingType::None;
    std::string endingSummary_;

    PlayerState player_;
    MetabolismState metabolism_;
    PoliceState police_;
    KillerAIState killerAI_;

    std::vector<ZoneDef> zones_;
    std::vector<BuildingCollider> colliders_;
    std::vector<Vehicle> vehicles_;
    std::vector<CctvCamera> cameras_;
    std::vector<WorldProp> props_;
    std::vector<Resident> residents_;
    std::vector<EvidenceRecord> evidence_;
    std::vector<IndustrialTrap> industrialTraps_;
    std::vector<CorkboardPin> pins_;
    std::vector<CorkboardThread> threads_;
    std::vector<NewsArticle> pressFeed_;
    std::vector<GossipPost> gossipFeed_;
    std::vector<FeedEvent> eventLog_;
    std::vector<ActionLogEntry> actionLog_;
    std::vector<MemorialShrine> memorials_;
    std::vector<DistrictWorldState> districtStates_;
    std::string activeTipDiversionZone_;
    SimTick activeTipUntilTick_ = -1;
    int32_t fakeTipsCalled_ = 0;

    int32_t nextEvidenceId_ = 1;
    int32_t nextMemoryId_ = 1;
    int32_t nextPinId_ = 1;
    int32_t nextMemorialId_ = 1;
    int32_t lastRumourTickBucket_ = 0;
    int32_t lastPoliceTickBucket_ = 0;
    int32_t lastKillerTickBucket_ = 0;
    int32_t nextPowerRestoreTick_ = -1;
    std::map<int32_t, SimTick> circuitRestoreTick_;
    int32_t caseNumber_ = 1;
    std::vector<PersistentCaseTrace> priorCaseTraces_;
    std::vector<WarrantGradeResult> warrantHistory_;
};

}  // namespace hyde
