#pragma once

#include "HydeTypes.h"

#include <map>
#include <string>
#include <vector>

namespace hyde {

struct WorldConfig {
    uint64_t seed = 20261215ULL;
    Role role = Role::Killer;
    Identity identity = Identity::CorlissStudent;
    ScenarioId scenario = ScenarioId::RedhookSandbox;
    uint32_t killerCodeFlags = kCodeNone;
    float killerCunning = 0.6f;   // 0..1 (Detective mode adaptive killer dial)
    float killerAppetite = 0.55f; // 0..1 (Detective mode frequency dial)
    GoreMode goreMode = GoreMode::Full;
    bool townMemoryCarryOver = false;
    std::string playerName = "Alex Mercer";
};

struct BuildingCollider {
    std::string id;
    float minX = 0.0f;
    float maxX = 0.0f;
    float minZ = 0.0f;
    float maxZ = 0.0f;
    float maxY = 8.0f;  // Rooftops above maxY are walkable
};

struct Vehicle {
    VehicleId id = kInvalidVehicle;
    std::string name;
    Vec3 pos;
    float yawRad = 0.0f;
    float speed = 0.0f;
    uint32_t bodyColorHex = 0x262D33;
    bool isPolice = false;
    bool isTrafficAI = false;
    bool occupiedByPlayer = false;
    int32_t trafficLane = 0;  // 0 = N/S central ave, 1 = E/W midtown ave, 2 = Waterfront ave
    float laneDir = 1.0f;
    ActorId trunkBodyId = kInvalidActor;
    bool hasBloodyFender = false;
    bool apbFlagged = false;
};

struct MemorialShrine {
    int32_t id = 0;
    ActorId victimActorId = kInvalidActor;
    std::string victimName;
    std::string zoneId;
    Vec3 pos;
    SimTick createdTick = 0;
    int32_t candleCount = 5;
};

struct DistrictWorldState {
    DistrictId district = DistrictId::CorlissCollege;
    float avgFear = 0.0f;
    bool powerOutageActive = false;
    bool vigilantePatrolActive = false;
    bool businessesShuttered = false;
    int32_t memorialCount = 0;
};

struct ZoneDef {
    std::string id;
    std::string name;
    DistrictId district = DistrictId::CorlissCollege;
    Vec3 minBounds;
    Vec3 maxBounds;
    Vec3 anchorPos;
    bool isIndoor = false;
    bool isRooftop = false;
    bool isRestricted = false;
    int32_t powerCircuitId = 0;
    float baseLight = 0.65f;
    float fearLevel = 0.0f;
};

struct CctvCamera {
    CameraId id = 0;
    std::string name;
    std::string zoneId;
    Vec3 pos;
    float yawRad = 0.0f;
    float fovRad = 1.15f;
    float range = 22.0f;
    int32_t powerCircuitId = 0;
    ActorId ownerActorId = kInvalidActor;
    bool isFake = false;
    bool powered = true;
    bool tapesDestroyed = false;
    int32_t overwriteSeconds = 72 * kSecondsPerHour;
};

struct WorldProp {
    PropId id = kInvalidProp;
    std::string name;
    std::string zoneId;
    Vec3 pos;
    uint32_t tags = kTagNone;
    WeaponTag weaponTag = WeaponTag::None;
    DisguiseType disguiseGrant = DisguiseType::CivilianCoat;
    ActorId ownerActorId = kInvalidActor;
    bool pickedUp = false;
    bool isLocked = false;
    bool isTampered = false;
    bool isPoisoned = false;
    bool isBurning = false;
    ActorId tamperedBy = kInvalidActor;
    ActorId poisonedBy = kInvalidActor;
    ActorId hiddenBodyId = kInvalidActor;
    int32_t powerCircuitId = -1;
    std::string description;
};

struct ScheduleEntry {
    int32_t startHour = 0;
    std::string zoneId;
    std::string activity;
};

struct MemoryEpisode {
    int32_t id = 0;
    ActorId subjectActorId = kInvalidActor;
    std::string zoneId;
    SimTick whenTick = 0;
    DisguiseType observedDisguise = DisguiseType::CivilianCoat;
    std::string eventKind;  // "sighting", "crime", "bloody", "trespass", "carrying_body", "tamper", "rumour", "heard_disturbance"
    std::string summary;
    float confidence = 0.5f;  // 0..1
    bool distorted = false;
    int32_t rumourHops = 0;
    bool sawFace = false;          // True only with unobstructed LOS + high lighting/proximity
    bool sawCoatOnly = false;      // Fallible witness saw disguise/silhouette but NOT face
    bool heardOnly = false;        // Wall-occluded loud disturbance — audio only, zero visual ID
    bool occlusionBlocked = false; // Recorded if line-of-sight was blocked by building collider
};

struct WitnessBeliefAudit {
    ActorId witnessId = kInvalidActor;
    std::string witnessName;
    int32_t memoryId = 0;
    ActorId believedSubjectId = kInvalidActor;
    DisguiseType observedDisguise = DisguiseType::CivilianCoat;
    std::string zoneId;
    std::string eventKind;
    std::string summary;
    float confidence = 0.0f;
    bool sawFace = false;
    bool sawCoatOnly = false;
    bool heardOnly = false;
    bool occlusionBlocked = false;
    bool distorted = false;
};

struct FacadeState {
    float alibiQuality = 0.85f;      // 0..1 — eroded by late-night Hyde runs & missing witnesses
    float facultyStanding = 0.80f;   // 0..1 — Corliss College / day-job cover credibility
    float sleepDebt = 0.10f;         // 0..1 — rises past 01:00; triggers erratic tells
    float welfareCheckRisk = 0.0f;   // 0..1 — >= 0.75 triggers Precinct/Dean welfare check!
    int32_t consecutiveMissedObligations = 0;
    bool welfareCheckTriggered = false;
};

struct WarrantForm {
    ActorId suspectId = kInvalidActor;
    WeaponTag murderWeapon = WeaponTag::None;
    std::string crimeZoneId;
    EvidenceId corroboratingExhibitId = kInvalidEvidence;
};

struct WarrantGradeResult {
    bool accepted = false;
    bool solvedCorrectly = false;
    int32_t score = 0;          // 0..100
    std::string grade = "F";    // S (95+), A (80+), B (65+), C (50+), F (<50)
    bool suspectMatch = false;
    bool weaponMatch = false;
    bool zoneMatch = false;
    bool exhibitValid = false;
    EvidenceId citedExhibitId = kInvalidEvidence;
    std::string breakdown;
    std::string verdictSummary;
};

struct PersistentCaseTrace {
    int32_t caseNumber = 1;
    std::string traceKind;     // "dropped_weapon", "bodega_vhs", "bloody_sighting", "pier14_sonar", "uncleaned_blood"
    std::string zoneId;
    std::string summary;
    WeaponTag weaponTag = WeaponTag::None;
    float suspicionDelta = 0.12f;
};

struct SecretDef {
    std::string id;
    std::string summary;
    std::string evidenceHint;
    bool exposed = false;
};

struct Resident {
    ActorId id = kInvalidActor;
    std::string stringId;
    std::string name;
    int32_t age = 21;  // Adult-only invariant (>= 18)
    std::string group;  // "corliss_college", "precinct", "city", "waterfront", "pedestrian"
    std::string roleTitle;
    std::string personality;
    std::string voiceSample;
    std::string secretNote;
    bool isNamed = true;
    bool isPolice = false;
    bool isKillerAI = false;
    bool isGuiltyOfPriorWrong = false;  // Used by "Only the guilty" Killer's Code

    // Spatial & runtime state
    Vec3 pos;
    Vec3 targetPos;
    float yawRad = 0.0f;
    std::string currentZoneId;
    std::string currentActivity;
    ResidentState state = ResidentState::Alive;
    DisguiseType outfit = DisguiseType::CivilianCoat;
    float visualColorHex = 0.0f;  // Palette accent index for 3D rendering

    // Needs (0..1)
    float needHunger = 0.2f;
    float needSleep = 0.15f;
    float needSocial = 0.3f;
    float needFear = 0.0f;
    float needSafety = 0.85f;

    // Traits (0..1)
    float bravery = 0.5f;
    float gossip = 0.5f;
    float greed = 0.3f;
    float duty = 0.5f;
    float nervousness = 0.4f;
    float faceAccuracy = 0.75f;
    float timeAccuracy = 0.65f;

    // Social & investigation meters
    float suspicionOfPlayer = 0.0f;  // 0..1
    float composure = 1.0f;          // 0..1 (for interrogation)
    float compliance = 0.25f;        // 0..1 (Dual-axis Interrogation Compliance)
    float panic = 0.05f;             // 0..1 (Dual-axis Interrogation Panic — >=0.75 risks false confession)
    float physicalIntegrity = 1.0f;  // 0..1 (Anatomical trauma / coercion wear)
    float grudgeAgainstPlayer = 0.0f;
    // 4-Layer Anatomical Trauma & Biomechanical Disruption
    bool legImpaired = false;
    bool wristImpaired = false;
    bool tracheaSilenced = false;
    bool paralyzed = false;
    SimTick paralyzedUntilTick = -1;
    bool hallucinating = false;
    SimTick hallucinatingUntilTick = -1;
    float cardiacBpm = 72.0f;
    bool alibiChecked = false;
    bool interviewedByPlayer = false;
    bool scheduleLearnedByPlayer = false;
    bool hasWarrant = false;
    bool clothingBloody = false;
    WitnessReaction lastReaction = WitnessReaction::None;
    SimTick lastReactionTick = -1;

    // Distraction / investigation lure state
    bool investigatingDistraction = false;
    Vec3 distractionTarget;
    SimTick distractionEndTick = -1;

    // Death / forensic metadata
    SimTick deathTick = -1;
    ActorId killedBy = kInvalidActor;
    WeaponTag fatalWeapon = WeaponTag::None;
    bool ruledAccident = false;
    bool bodyDiscovered = false;
    bool disposedInRiver = false;
    SimTick riverReturnTick = -1;
    PropId hiddenInPropId = kInvalidProp;

    std::vector<ScheduleEntry> schedule;
    std::vector<SecretDef> secrets;
    std::vector<MemoryEpisode> memories;
    std::map<ActorId, float> relationships;  // -1..+1 trust/affection
};

struct EvidenceRecord {
    EvidenceId id = kInvalidEvidence;
    EvidenceKind kind = EvidenceKind::BloodSpatter;
    ChainRole chainRole = ChainRole::Corroborating;
    SpatterPattern spatter = SpatterPattern::None;
    WeaponTag weaponTag = WeaponTag::None;
    std::string zoneId;
    Vec3 pos;
    Vec3 normal = {0.0f, 1.0f, 0.0f};
    Vec3 impactDir = {0.0f, 0.0f, 1.0f};
    bool isIndoor = false;

    ActorId sourceActorId = kInvalidActor;   // True owner / culprit / victim
    ActorId victimActorId = kInvalidActor;
    ActorId plantedOnActorId = kInvalidActor;  // Framing target if planted

    SimTick createdTick = 0;
    SimTick overwriteTick = -1;  // CCTV clips expire here
    float nakedEyeVisibility = 1.0f;  // Drops to 0 when bleached or rain-washed
    float luminolVisibility = 0.0f;   // Stays high indoors after bleach (wipe arcs!)
    bool uvVisible = false;
    bool cleanedWithBleach = false;
    bool discoveredByPlayer = false;
    bool collectedByPlayer = false;
    bool collectedByPolice = false;
    bool spatterAnalyzed = false;
    bool todAnalyzed = false;

    // Lab pipeline & Forensic Causality DAG (Spec 03 & 04)
    bool submittedToLab = false;
    SimTick labReadyTick = -1;
    bool labAnalyzed = false;
    bool labContaminated = false;
    float bloodOxidation = 0.0f;      // 0=Fresh Scarlet (0..90s), 0.5=Coagulating (90s..6m), 1.0=Desiccated Crust (15m+)
    float rainContamination = 0.0f;   // 0..1 rain wash-off & trace degradation
    float bootWeightKg = 72.0f;       // 72kg Stable Jekyll vs 118kg Apex Hyde forensic imprint!
    std::string chemicalSignature;    // Alchemy / Trap forensic residue tell
    std::vector<EvidenceId> parentNodeIds; // Directed Acyclic Graph causality links
    std::string summary;
    std::string forensicDetail;
};

struct IndustrialTrap {
    int32_t id = 0;
    IndustrialTrapKind kind = IndustrialTrapKind::ElectrifiedPuddle480V;
    std::string name;
    std::string zoneId;
    Vec3 pos;
    bool armed = false;
    bool triggered = false;
    ActorId armedBy = kInvalidActor;
    SimTick triggeredTick = -1;
    std::string forensicTell;
};

struct MindsEyeNode {
    EvidenceId evidenceId = kInvalidEvidence;
    SimTick timestamp = 0;
    Vec3 worldPos;
    Vec3 trajectoryDir;
    float oxidation = 0.0f;
    float estimatedSuspectMassKg = 72.0f;
    std::string label;
};

struct MindsEyeSequence {
    bool valid = false;
    std::string zoneId;
    int32_t estimatedTimeOfDeathMarginSec = 15;
    float estimatedSuspectMassKg = 72.0f;
    std::string reconstructionSummary;
    std::vector<MindsEyeNode> chronologicalNodes;
};

struct DagValidationReport {
    bool isAcyclic = true;
    bool hasDanglingParents = false;
    int32_t totalNodes = 0;
    int32_t totalEdges = 0;
    std::string diagnostic;
};

struct MetabolismState {
    float serumLevel = 12.0f;        // 0..100 continuous Jekyll <-> Hyde curve
    SerumPhase phase = SerumPhase::StableJekyll;
    float bodyMassKg = 72.0f;        // 72 kg Jekyll -> 118 kg Apex Hyde
    float skeletalScale = 1.0f;      // 1.00x -> 1.14x subtle dorsal hunch/mass shift
    float heartbeatBpm = 72.0f;      // 72 BPM -> 215 BPM on Crimson Surge
    SimTick crashUntilTick = -1;
    SimTick scentMaskedUntilTick = -1; // Cold-Ghost carbon-ammonia wash
    bool uvSweatActive = false;
    int32_t precursorAlkaloids = 2;
    int32_t precursorSolvents = 2;
    int32_t precursorReagents = 2;
    std::map<AlchemyCompound, int32_t> compoundStock;
};

struct CorkboardPin {
    PinId id = 0;
    std::string category;  // "person", "place", "evidence", "statement"
    std::string label;
    std::string detail;
    ActorId refActorId = kInvalidActor;
    EvidenceId refEvidenceId = kInvalidEvidence;
    ChainRole chainRole = ChainRole::Corroborating;
    float boardX = 0.5f;  // Normalized 0..1 UI coordinates
    float boardY = 0.5f;
};

struct CorkboardThread {
    PinId fromPin = 0;
    PinId toPin = 0;
    bool isContradiction = false;  // Pulses arterial red
    bool isGoldChain = false;      // Part of verified Means+Motive+Opportunity chain
    std::string note;
};

struct NewsArticle {
    SimTick publishedTick = 0;
    std::string headline;
    std::string body;
    float pressPressureDelta = 0.0f;
};

struct GossipPost {
    SimTick postedTick = 0;
    std::string authorHandle;
    std::string text;
    bool isViralVideo = false;
};

struct FeedEvent {
    SimTick tick = 0;
    std::string category;  // "world", "witness", "police", "inner_voice", "forensics", "press", "code"
    std::string text;
};

struct ActionLogEntry {
    SimTick tick = 0;
    std::string action;
    int32_t argA = -1;
    int32_t argB = -1;
    std::string textArg;
};

struct PoliceState {
    HeatLevel heat = HeatLevel::Background;
    PoliceStage stage = PoliceStage::Idle;
    float pressPressure = 0.0f;      // 0..1 driven by Redhook Ledger & viral videos
    float politicalCapital = 1.0f;   // Detective player resource for lab priority / warrants
    int32_t unsolvedHomicides = 0;
    int32_t viralVideos = 0;
    SimTick lastCrimeDiscoveryTick = -1;
    SimTick lastStageAdvanceTick = 0;

    // Detective Frank Dolan's personal obsessive hunch & Precinct GOAP Director
    float dolanSuspicionOfPlayer = 0.0f;
    bool dolanTailingPlayer = false;
    bool dolanDiscredited = false;
    float precinctMorale = 0.85f;    // 0..1 (Degraded by coercive interrogation torture / wrongful arrests)
    PrecinctPosture goapPosture = PrecinctPosture::RoutineBeats;
    int32_t coerciveIncidents = 0;
    int32_t falseConfessionsLogged = 0;

    std::map<ActorId, float> suspectScores;  // Scored on Means + Motive + Opportunity
    ActorId primeSuspectId = kInvalidActor;
    ActorId arrestedActorId = kInvalidActor;
};

struct KillerAIState {
    ActorId killerActorId = kInvalidActor;
    WeaponTag preferredMethod = WeaponTag::Sharp;
    float cunning = 0.6f;
    float appetite = 0.55f;
    float awarenessOfDetective = 0.0f;  // Rises when detective asks about them / collects evidence
    SimTick nextKillWindowTick = 0;
    int32_t killsCommitted = 0;
    bool lyingLow = false;
    bool targetingPlayer = false;
    ActorId currentTargetId = kInvalidActor;
};

struct PlayerState {
    Vec3 pos = {-26.0f, 0.0f, -12.0f};
    float yawRad = 0.0f;
    std::string currentZoneId = "college_courtyard";
    bool sneaking = false;
    bool hiddenInShadows = false;
    bool flashlightOn = false;
    bool focusMode = false;
    bool wearingGloves = false;
    bool bloodyClothing = false;
    int32_t bloodyShoeStepsRemaining = 0;
    VehicleId drivingVehicleId = kInvalidVehicle;
    int32_t photosTaken = 0;

    DisguiseType disguise = DisguiseType::CorlissUniform;
    std::vector<DisguiseType> unlockedDisguises;
    std::vector<PropId> inventory;
    PropId equippedPropId = kInvalidProp;
    ActorId draggingBodyId = kInvalidActor;

    // Meters (0..1)
    float stress = 0.1f;
    float reputationCollege = 0.72f;
    float reputationCity = 0.60f;
    float reputationPrecinct = 0.65f;
    int32_t codeViolations = 0;
    int32_t codeAdherences = 0;
    int32_t killsCommitted = 0;
    int32_t routineBreaks = 0;
    int32_t cash = 120;

    // Daily obligation & Jekyll double-life facade pressure (Papers, Please / Dexter pillar)
    std::string obligationZoneId = "college_lecture";
    int32_t obligationHourStart = 9;
    int32_t obligationHourEnd = 12;
    bool obligationCompletedToday = false;
    int32_t lastObligationDay = 1;
    FacadeState facade;
};

struct ContextAction {
    ContextActionKind kind = ContextActionKind::Talk;
    int32_t targetId = -1;     // ActorId, PropId, EvidenceId, or CameraId
    int32_t secondaryId = -1;  // Optional helper (e.g., item to plant or prop to dispose in)
    std::string label;
    std::string subtitle;
    float distance = 0.0f;
    bool isDangerous = false;
};

struct DialogueReply {
    ActorId speakerId = kInvalidActor;
    std::string speakerName;
    std::string roleTitle;
    std::string text;
    std::string tellHint;  // Stress tell during interrogation
    float speakerSuspicion = 0.0f;
    float speakerComposure = 1.0f;
    float speakerCompliance = 0.25f;
    float speakerPanic = 0.05f;
    float precinctMoraleAfter = 0.85f;
    bool confessed = false;
    bool falseConfession = false;
    bool moralePenaltyApplied = false;
    EvidenceId revealedEvidenceId = kInvalidEvidence;
};

struct FairnessReport {
    bool isFair = true;
    int32_t meansChains = 0;
    int32_t motiveChains = 0;
    int32_t opportunityChains = 0;
    int32_t totalIndependentChains = 0;
    std::string summary;
};

struct ActionResult {
    bool success = false;
    std::string message;
    std::string innerVoice;
    EvidenceId createdEvidenceId = kInvalidEvidence;
    int32_t witnessesAlerted = 0;
};

}  // namespace hyde
