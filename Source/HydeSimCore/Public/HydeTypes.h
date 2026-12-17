#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

namespace hyde {

constexpr uint32_t kCurrentSaveFormatVersion = 2;
constexpr int32_t kSecondsPerMinute = 60;
constexpr int32_t kSecondsPerHour = 3600;
constexpr int32_t kSecondsPerDay = 86400;

using SimTick = int64_t;  // Integer simulation seconds since Day 1 00:00
using ActorId = int32_t;  // 0 = Player, 1..N = Residents/Pedestrians
using PropId = int32_t;
using EvidenceId = int32_t;
using CameraId = int32_t;
using PinId = int32_t;
using VehicleId = int32_t;

constexpr ActorId kPlayerId = 0;
constexpr ActorId kInvalidActor = -1;
constexpr PropId kInvalidProp = -1;
constexpr EvidenceId kInvalidEvidence = -1;
constexpr VehicleId kInvalidVehicle = -1;

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float s) const { return {x * s, y * s, z * s}; }

    float LengthSq() const { return x * x + y * y + z * z; }
    float Length() const { return std::sqrt(LengthSq()); }
    float Dist2D(const Vec3& o) const {
        const float dx = x - o.x;
        const float dz = z - o.z;
        return std::sqrt(dx * dx + dz * dz);
    }
    float Dist3D(const Vec3& o) const { return (*this - o).Length(); }
    Vec3 Normalized() const {
        const float len = Length();
        if (len < 1e-5f) return {0.0f, 0.0f, 1.0f};
        return {x / len, y / len, z / len};
    }
};

// Deterministic xoshiro256** seeded via SplitMix64 (zero platform variance).
struct SimRng {
    uint64_t s[4] = {0, 0, 0, 0};

    explicit SimRng(uint64_t seed = 0x517cc1b727220a95ULL) { Seed(seed); }

    void Seed(uint64_t seed) {
        auto splitmix = [&seed]() -> uint64_t {
            uint64_t z = (seed += 0x9e3779b97f4a7c15ULL);
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            return z ^ (z >> 31);
        };
        for (int i = 0; i < 4; ++i) {
            s[i] = splitmix();
        }
    }

    static uint64_t RotL(uint64_t x, int k) { return (x << k) | (x >> (64 - k)); }

    uint64_t NextU64() {
        const uint64_t result = RotL(s[1] * 5, 7) * 9;
        const uint64_t t = s[1] << 17;
        s[2] ^= s[0];
        s[3] ^= s[1];
        s[1] ^= s[2];
        s[0] ^= s[3];
        s[2] ^= t;
        s[3] = RotL(s[3], 45);
        return result;
    }

    int32_t RangeInt(int32_t lo, int32_t hiInclusive) {
        if (hiInclusive <= lo) return lo;
        const uint64_t span = static_cast<uint64_t>(hiInclusive - lo) + 1ULL;
        return lo + static_cast<int32_t>(NextU64() % span);
    }

    float NextFloat01() {
        // 24 bits of precision for deterministic float in [0, 1)
        return static_cast<float>((NextU64() >> 40) & 0xFFFFFFULL) / 16777216.0f;
    }

    bool Chance(float p) { return NextFloat01() < p; }
};

inline int32_t DayOf(SimTick tick) { return static_cast<int32_t>(tick / kSecondsPerDay) + 1; }
inline int32_t HourOf(SimTick tick) { return static_cast<int32_t>((tick % kSecondsPerDay) / kSecondsPerHour); }
inline int32_t MinuteOf(SimTick tick) { return static_cast<int32_t>((tick % kSecondsPerHour) / kSecondsPerMinute); }

inline std::string FormatSimClock(SimTick tick) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "Day %d · %02d:%02d", DayOf(tick), HourOf(tick), MinuteOf(tick));
    return std::string(buf);
}

enum class Role : uint8_t {
    Killer = 0,
    Detective = 1,
    FreeLife = 2
};

enum class Identity : uint8_t {
    CorlissStudent = 0,
    NightPorter = 1,
    DinerBarista = 2,
    ConstructionWorker = 3,
    RookieDetective = 4,
    DetectiveClubStudent = 5,
    LedgerReporter = 6
};

enum class ScenarioId : uint8_t {
    RedhookSandbox = 0,
    TaskForcePressure = 1,  // Start at Heat 3 with unsolved cases
    CampusRival = 2,        // Intense Corliss College rivalry thread
    MidnightWaterfront = 3  // Rainy waterfront & ghost station murder seed
};

// Optional Killer's Code bitmask (GDD: "The code")
enum KillerCodeFlags : uint32_t {
    kCodeNone = 0,
    kCodeOnlyTheGuilty = 1u << 0,
    kCodeNeverInDaylight = 1u << 1,
    kCodeNoWitnesses = 1u << 2,
    kCodeLeaveCallingCard = 1u << 3,
    kCodeNeverOnCampus = 1u << 4
};

// Pure presentation setting — MUST NEVER alter forensic/simulation truth.
enum class GoreMode : uint8_t {
    Off = 0,
    Stylised = 1,
    Full = 2
};

enum class WeatherType : uint8_t {
    Clear = 0,
    Overcast = 1,
    Rain = 2,
    HeavyFog = 3,
    Storm = 4
};

enum class DistrictId : uint8_t {
    CorlissCollege = 0,
    AshgroveHeights = 1,
    RavenhillPark = 2,
    DowntownTowers = 3,
    WaterfrontCuttersRow = 4,
    SubwayUnderground = 5
};

enum class DisguiseType : uint8_t {
    CivilianCoat = 0,
    CorlissUniform = 1,
    NightPorterJacket = 2,
    HiVisConstruction = 3,
    DeliveryJacket = 4,
    PrecinctUniform = 5,
    HoodedRaincoat = 6
};

// Object tags bitmask (GDD: ~40 tags powering Verbs x Objects)
enum ObjectTag : uint32_t {
    kTagNone = 0,
    kTagSharp = 1u << 0,
    kTagBlunt = 1u << 1,
    kTagFlammable = 1u << 2,
    kTagSlippery = 1u << 3,
    kTagPoisonous = 1u << 4,
    kTagWeakened = 1u << 5,
    kTagElectrical = 1u << 6,
    kTagContainer = 1u << 7,
    kTagWaterRiver = 1u << 8,
    kTagLoud = 1u << 9,
    kTagCleaning = 1u << 10,
    kTagDisguise = 1u << 11,
    kTagDocument = 1u << 12,
    kTagLockable = 1u << 13,
    kTagHeightRail = 1u << 14,
    kTagConcretePour = 1u << 15,
    kTagFoodDrink = 1u << 16,
    kTagGarrotte = 1u << 17,
    kTagGloves = 1u << 18,
    kTagCallingCard = 1u << 19,
    kTagCctvTerminal = 1u << 20,
    kTagPowerBreaker = 1u << 21,
    kTagEvidenceCarrier = 1u << 22
};

enum class WeaponTag : uint8_t {
    None = 0,
    Sharp = 1,
    Blunt = 2,
    Garrotte = 3,
    Poison = 4,
    Fall = 5,
    Electrical = 6,
    Fire = 7,
    Drowning = 8
};

enum class SpatterPattern : uint8_t {
    None = 0,
    Drop = 1,
    CastOffArc = 2,
    ArterialSpurt = 3,
    TransferSmear = 4,
    Pool = 5,
    VoidShadow = 6,
    BloodFootprint = 7,
    LuminolWipeArc = 8
};

enum class EvidenceKind : uint8_t {
    BloodSpatter = 0,
    BloodPool = 1,
    Footprint = 2,
    Fingerprint = 3,
    Fibre = 4,
    ToolMark = 5,
    Wound = 6,
    Residue = 7,
    DroppedItem = 8,
    CctvClip = 9,
    PhoneVideo = 10,
    Receipt = 11,
    RoutineBreak = 12,
    Body = 13,
    Document = 14,
    CallingCard = 15
};

enum class ChainRole : uint8_t {
    Corroborating = 0,
    Means = 1,
    Motive = 2,
    Opportunity = 3
};

enum class WitnessReaction : uint8_t {
    None = 0,
    Scream = 1,
    Flee = 2,
    Report = 3,
    Confront = 4,
    Gossip = 5,
    Blackmail = 6,
    FreezeAndForget = 7,
    FilmIt = 8
};

enum class ResidentState : uint8_t {
    Alive = 0,
    Unconscious = 1,
    Dead = 2,
    HiddenInContainer = 3,
    Disposed = 4,
    Arrested = 5,
    Expelled = 6
};

enum class HeatLevel : uint8_t {
    Background = 0,
    Incident = 1,
    Investigation = 2,
    TaskForce = 3,
    Lockdown = 4,
    Manhunt = 5
};

enum class PoliceStage : uint8_t {
    Idle = 0,
    Discovery = 1,
    SceneSecured = 2,
    ForensicsLab = 3,
    Timeline = 4,
    Canvass = 5,
    SuspectScoring = 6,
    Warrants = 7,
    Interrogation = 8,
    Arrest = 9
};

enum class InterrogationTactic : uint8_t {
    Press = 0,
    PresentEvidence = 1,
    Bluff = 2,
    Empathize = 3,
    Silence = 4,
    OfferImmunity = 5,
    WallSlam = 6,
    XenonStrobe30Hz = 7,
    ElectroShock = 8,
    SodiumThiopental = 9
};

enum class SerumPhase : uint8_t {
    StableJekyll = 0,
    VolatileJekyll = 1,
    NascentHyde = 2,
    ApexHyde = 3,
    MetabolicCrash = 4
};

enum class AlchemyCompound : uint8_t {
    NeuroLaudanum = 0,     // CHEM-01: Hallucinogenic witness disruption ("Babel Compound")
    FluorosulfuricAcid = 1,// CHEM-02: Melts padlocks & dissolves clues ("Slag-Wash")
    WhitePhosphorusGel = 2,// CHEM-03: Incendiary tripwire / flare ("Neon Foxfire")
    CurareNightshade = 3,  // CHEM-04: Silent 4s motor paralysis ("Styptic Paralytic")
    CarbonAmmoniaWash = 4, // CHEM-05: Masks scent from guard dogs for 180s ("Cold-Ghost")
    CrimsonSurge = 5       // CHEM-06: Instant 100% Apex Hyde serum boost + UV sweat trail
};

enum class IndustrialTrapKind : uint8_t {
    SuspendedCraneDeadfall = 0, // TRAP-01
    SteamTurbineBlowout = 1,    // TRAP-02
    CombustibleDustBlast = 2,   // TRAP-03
    ElectrifiedPuddle480V = 3,  // TRAP-04
    DieselFuelSlickFlare = 4    // TRAP-05
};

enum class BloodOxidationStage : uint8_t {
    FreshScarlet = 0,      // 0..90s   (#9E0B0F, gloss 0.04)
    CoagulatingCrimson = 1,// 90s..6m  (#5A0D0F, roughness 0.35)
    DesiccatedRust = 2     // 6m..15m+ (#2B0707, matte crust 0.88)
};

enum class PrecinctPosture : uint8_t {
    RoutineBeats = 0,
    InvestigateSector = 1,
    ProtectWitness = 2,
    ContainSector = 3,
    InternalAffairsSanction = 4
};

enum class AnatomicalZone : uint8_t {
    Torso = 0,
    Head = 1,
    LegsTendons = 2,
    WristsHands = 3,
    Trachea = 4
};

enum class QuestionTopic : uint8_t {
    Whereabouts = 0,
    Person = 1,
    Place = 2,
    Secret = 3,
    Rumours = 4
};

enum class EndingType : uint8_t {
    None = 0,
    KillerGhost = 1,
    KillerScapegoat = 2,
    KillerFerryEscape = 3,
    KillerCaught = 4,
    KillerDolanFirst = 5,
    DetectiveCaseClosed = 6,
    DetectiveWrongMan = 7,
    DetectiveNextOnList = 8
};

enum class ContextActionKind : uint8_t {
    Talk = 0,
    Stalk = 1,
    Attack = 2,
    PushFromHeight = 3,
    PickUp = 4,
    EquipDisguise = 5,
    Tamper = 6,
    Poison = 7,
    SetFire = 8,
    CutPower = 9,
    PickLock = 10,
    CleanBlood = 11,
    DragBody = 12,
    DropBody = 13,
    HideBody = 14,
    DisposeBody = 15,
    PlantEvidence = 16,
    InspectEvidence = 17,
    LuminolSpray = 18,
    UvInspect = 19,
    DustPrints = 20,
    AnalyzeSpatter = 21,
    ExamineTod = 22,
    PullCctv = 23,
    DestroyCctv = 24,
    SubmitLab = 25,
    RequestWarrant = 26,
    Interrogate = 27,
    RideSubway = 28,
    ClimbRoute = 29,
    BoardFerry = 30,
    SleepAtHome = 31,
    AttendObligation = 32,
    SpreadRumour = 33,
    EnterVehicle = 34,
    ExitVehicle = 35,
    ThrowDistraction = 36,
    HideInShadows = 37,
    PhotographScene = 38,
    StashBodyInTrunk = 39,
    DumpVehicleTrunk = 40,
    BribeResident = 41,
    IntimidateResident = 42,
    CallFakeTip = 43,
    BuySupply = 44,
    PayRespects = 45,
    ForceLockLoud = 46
};

// Display helpers
inline const char* DistrictName(DistrictId d) {
    switch (d) {
        case DistrictId::CorlissCollege: return "Corliss College";
        case DistrictId::AshgroveHeights: return "Ashgrove Heights";
        case DistrictId::RavenhillPark: return "Ravenhill Park";
        case DistrictId::DowntownTowers: return "Downtown Towers";
        case DistrictId::WaterfrontCuttersRow: return "Waterfront & Cutter's Row";
        case DistrictId::SubwayUnderground: return "Redhook Subway";
    }
    return "Redhook";
}

inline const char* HeatName(HeatLevel h) {
    switch (h) {
        case HeatLevel::Background: return "0 · Background";
        case HeatLevel::Incident: return "1 · Incident";
        case HeatLevel::Investigation: return "2 · Investigation";
        case HeatLevel::TaskForce: return "3 · Task Force";
        case HeatLevel::Lockdown: return "4 · Lockdown";
        case HeatLevel::Manhunt: return "5 · Manhunt";
    }
    return "0 · Background";
}

inline const char* WeatherName(WeatherType w) {
    switch (w) {
        case WeatherType::Clear: return "Clear Night/Day";
        case WeatherType::Overcast: return "Overcast";
        case WeatherType::Rain: return "Rain";
        case WeatherType::HeavyFog: return "River Fog";
        case WeatherType::Storm: return "Autumn Storm";
    }
    return "Rain";
}

inline const char* DisguiseName(DisguiseType d) {
    switch (d) {
        case DisguiseType::CivilianCoat: return "Civilian Trench";
        case DisguiseType::CorlissUniform: return "Corliss Blazer";
        case DisguiseType::NightPorterJacket: return "Night Porter Coat";
        case DisguiseType::HiVisConstruction: return "Hi-Vis Construction Vest";
        case DisguiseType::DeliveryJacket: return "Courier Jacket";
        case DisguiseType::PrecinctUniform: return "Ashgrove Patrol Uniform";
        case DisguiseType::HoodedRaincoat: return "Dark Rain Hood";
    }
    return "Civilian Trench";
}

inline const char* RoleName(Role r) {
    switch (r) {
        case Role::Killer: return "Killer";
        case Role::Detective: return "Detective";
        case Role::FreeLife: return "Free Life";
    }
    return "Killer";
}

inline const char* IdentityName(Identity id) {
    switch (id) {
        case Identity::CorlissStudent: return "Corliss College Student";
        case Identity::NightPorter: return "College Night Porter";
        case Identity::DinerBarista: return "Sal's Diner Night Barista";
        case Identity::ConstructionWorker: return "Tower Construction Hand";
        case Identity::RookieDetective: return "Ashgrove Homicide Rookie";
        case Identity::DetectiveClubStudent: return "Corliss Detective Club";
        case Identity::LedgerReporter: return "Redhook Ledger Reporter";
    }
    return "Corliss College Student";
}

inline const char* SerumPhaseName(SerumPhase p) {
    switch (p) {
        case SerumPhase::StableJekyll: return "Stable Jekyll (72 kg)";
        case SerumPhase::VolatileJekyll: return "Volatile Jekyll";
        case SerumPhase::NascentHyde: return "Nascent Hyde";
        case SerumPhase::ApexHyde: return "Apex Hyde (118 kg)";
        case SerumPhase::MetabolicCrash: return "Metabolic Crash";
    }
    return "Stable Jekyll";
}

inline const char* AlchemyCompoundName(AlchemyCompound c) {
    switch (c) {
        case AlchemyCompound::NeuroLaudanum: return "Babel Compound (Neuro-Laudanum)";
        case AlchemyCompound::FluorosulfuricAcid: return "Slag-Wash (Fluorosulfuric Acid)";
        case AlchemyCompound::WhitePhosphorusGel: return "Neon Foxfire (White Phosphorus)";
        case AlchemyCompound::CurareNightshade: return "Styptic Paralytic (Curare Paste)";
        case AlchemyCompound::CarbonAmmoniaWash: return "Cold-Ghost (Carbon-Ammonia Wash)";
        case AlchemyCompound::CrimsonSurge: return "Crimson Surge (Hyper-Hyde Serum)";
    }
    return "Unknown Compound";
}

inline const char* IndustrialTrapName(IndustrialTrapKind t) {
    switch (t) {
        case IndustrialTrapKind::SuspendedCraneDeadfall: return "Suspended Crane Deadfall";
        case IndustrialTrapKind::SteamTurbineBlowout: return "High-Pressure Steam Blowout";
        case IndustrialTrapKind::CombustibleDustBlast: return "Gas / Dust Deflagration";
        case IndustrialTrapKind::ElectrifiedPuddle480V: return "480V Electrified Rain Puddle";
        case IndustrialTrapKind::DieselFuelSlickFlare: return "Diesel Slick & Road Flare";
    }
    return "Industrial Hazard";
}

inline const char* PrecinctPostureName(PrecinctPosture p) {
    switch (p) {
        case PrecinctPosture::RoutineBeats: return "Routine Beats";
        case PrecinctPosture::InvestigateSector: return "Investigate Sector";
        case PrecinctPosture::ProtectWitness: return "Protect Witness";
        case PrecinctPosture::ContainSector: return "Contain Sector (Barricades)";
        case PrecinctPosture::InternalAffairsSanction: return "IA Ethics Sanction";
    }
    return "Routine Beats";
}

inline const char* EndingTitle(EndingType e) {
    switch (e) {
        case EndingType::None: return "Active Life";
        case EndingType::KillerGhost: return "The Ghost";
        case EndingType::KillerScapegoat: return "Scapegoat";
        case EndingType::KillerFerryEscape: return "The Ferry";
        case EndingType::KillerCaught: return "Caught";
        case EndingType::KillerDolanFirst: return "Dolan Got There First";
        case EndingType::DetectiveCaseClosed: return "Case Closed";
        case EndingType::DetectiveWrongMan: return "Wrong Man";
        case EndingType::DetectiveNextOnList: return "Next on the List";
    }
    return "Active Life";
}

}  // namespace hyde
