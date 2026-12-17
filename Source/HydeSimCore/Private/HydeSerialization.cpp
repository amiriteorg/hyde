#include "HydeWorld.h"

#include <iomanip>
#include <sstream>

namespace hyde {

namespace {

uint64_t Fnv1aMix(uint64_t h, uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        h ^= (v >> (i * 8)) & 0xFFULL;
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t Fnv1aStr(uint64_t h, const std::string& s) {
    for (unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t FloatBits(float f) {
    // Quantize to 1e-3 so tiny platform rounding can't jitter hash
    return static_cast<uint64_t>(static_cast<int64_t>(std::llround(f * 1000.0f)));
}

std::string EscapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (char c : s) {
        if (c == '|' || c == '\n' || c == '\r' || c == '\\') {
            out.push_back('\\');
            if (c == '\n') out.push_back('n');
            else if (c == '\r') out.push_back('r');
            else out.push_back(c);
        } else {
            out.push_back(c);
        }
    }
    return out;
}

std::string UnescapeField(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char n = s[++i];
            if (n == 'n') out.push_back('\n');
            else if (n == 'r') out.push_back('\r');
            else out.push_back(n);
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

std::vector<std::string> SplitEscaped(const std::string& line) {
    std::vector<std::string> parts;
    std::string cur;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '\\' && i + 1 < line.size()) {
            cur.push_back(line[i]);
            cur.push_back(line[++i]);
        } else if (line[i] == '|') {
            parts.push_back(UnescapeField(cur));
            cur.clear();
        } else {
            cur.push_back(line[i]);
        }
    }
    parts.push_back(UnescapeField(cur));
    return parts;
}

}  // namespace

uint64_t HydeWorld::ComputeStateHash() const {
    uint64_t h = 14695981039346656037ULL;
    h = Fnv1aMix(h, config_.seed);
    h = Fnv1aMix(h, static_cast<uint64_t>(simTick_));
    h = Fnv1aMix(h, static_cast<uint64_t>(weather_));
    h = Fnv1aMix(h, static_cast<uint64_t>(ending_));
    for (int i = 0; i < 4; ++i) h = Fnv1aMix(h, rng_.s[i]);

    // Player state
    h = Fnv1aMix(h, FloatBits(player_.pos.x));
    h = Fnv1aMix(h, FloatBits(player_.pos.y));
    h = Fnv1aMix(h, FloatBits(player_.pos.z));
    h = Fnv1aMix(h, static_cast<uint64_t>(player_.disguise));
    h = Fnv1aMix(h, FloatBits(player_.stress));
    h = Fnv1aMix(h, static_cast<uint64_t>(player_.killsCommitted));
    h = Fnv1aMix(h, static_cast<uint64_t>(player_.draggingBodyId));
    h = Fnv1aMix(h, static_cast<uint64_t>(player_.inventory.size()));
    h = Fnv1aMix(h, FloatBits(player_.facade.alibiQuality));
    h = Fnv1aMix(h, FloatBits(player_.facade.facultyStanding));
    h = Fnv1aMix(h, FloatBits(player_.facade.sleepDebt));
    h = Fnv1aMix(h, FloatBits(player_.facade.welfareCheckRisk));
    h = Fnv1aMix(h, static_cast<uint64_t>(caseNumber_));
    h = Fnv1aMix(h, static_cast<uint64_t>(priorCaseTraces_.size()));

    // Police, Precinct GOAP & Killer AI
    h = Fnv1aMix(h, static_cast<uint64_t>(police_.heat));
    h = Fnv1aMix(h, static_cast<uint64_t>(police_.stage));
    h = Fnv1aMix(h, static_cast<uint64_t>(police_.unsolvedHomicides));
    h = Fnv1aMix(h, FloatBits(police_.precinctMorale));
    h = Fnv1aMix(h, static_cast<uint64_t>(police_.goapPosture));
    h = Fnv1aMix(h, static_cast<uint64_t>(police_.coerciveIncidents));
    h = Fnv1aMix(h, static_cast<uint64_t>(killerAI_.killerActorId));
    h = Fnv1aMix(h, static_cast<uint64_t>(killerAI_.killsCommitted));

    // Jekyll <-> Hyde Metabolism & Alchemy Stock
    h = Fnv1aMix(h, FloatBits(metabolism_.serumLevel));
    h = Fnv1aMix(h, static_cast<uint64_t>(metabolism_.phase));
    h = Fnv1aMix(h, static_cast<uint64_t>(metabolism_.precursorAlkaloids));
    h = Fnv1aMix(h, static_cast<uint64_t>(metabolism_.precursorSolvents));
    h = Fnv1aMix(h, static_cast<uint64_t>(metabolism_.precursorReagents));
    for (const auto& kv : metabolism_.compoundStock) {
        h = Fnv1aMix(h, static_cast<uint64_t>(kv.first));
        h = Fnv1aMix(h, static_cast<uint64_t>(kv.second));
    }
    for (const auto& trap : industrialTraps_) {
        h = Fnv1aMix(h, static_cast<uint64_t>(trap.id));
        h = Fnv1aMix(h, trap.armed ? 1ULL : 0ULL);
        h = Fnv1aMix(h, trap.triggered ? 1ULL : 0ULL);
    }

    // Residents
    h = Fnv1aMix(h, residents_.size());
    for (const auto& r : residents_) {
        h = Fnv1aMix(h, static_cast<uint64_t>(r.id));
        h = Fnv1aMix(h, static_cast<uint64_t>(r.state));
        h = Fnv1aMix(h, FloatBits(r.pos.x));
        h = Fnv1aMix(h, FloatBits(r.pos.y));
        h = Fnv1aMix(h, FloatBits(r.pos.z));
        h = Fnv1aMix(h, FloatBits(r.suspicionOfPlayer));
        h = Fnv1aMix(h, FloatBits(r.composure));
        h = Fnv1aMix(h, static_cast<uint64_t>(r.memories.size()));
    }

    // Evidence (note: intentionally independent of GoreMode!)
    h = Fnv1aMix(h, evidence_.size());
    for (const auto& ev : evidence_) {
        h = Fnv1aMix(h, static_cast<uint64_t>(ev.id));
        h = Fnv1aMix(h, static_cast<uint64_t>(ev.kind));
        h = Fnv1aMix(h, static_cast<uint64_t>(ev.spatter));
        h = Fnv1aMix(h, static_cast<uint64_t>(ev.sourceActorId));
        h = Fnv1aMix(h, static_cast<uint64_t>(ev.plantedOnActorId));
        h = Fnv1aMix(h, FloatBits(ev.nakedEyeVisibility));
        h = Fnv1aMix(h, FloatBits(ev.luminolVisibility));
        h = Fnv1aMix(h, ev.cleanedWithBleach ? 1ULL : 0ULL);
        h = Fnv1aMix(h, ev.collectedByPlayer ? 1ULL : 0ULL);
        h = Fnv1aMix(h, ev.labAnalyzed ? 1ULL : 0ULL);
        h = Fnv1aMix(h, FloatBits(ev.bloodOxidation));
        h = Fnv1aMix(h, FloatBits(ev.rainContamination));
        h = Fnv1aMix(h, FloatBits(ev.bootWeightKg));
        h = Fnv1aMix(h, ev.parentNodeIds.size());
        for (EvidenceId pid : ev.parentNodeIds) h = Fnv1aMix(h, static_cast<uint64_t>(pid));
        h = Fnv1aStr(h, ev.chemicalSignature);
        h = Fnv1aStr(h, ev.zoneId);
    }

    // Persistent Memorial Shrines & Vehicle Trunk/Forensic State
    h = Fnv1aMix(h, memorials_.size());
    for (const auto& m : memorials_) {
        h = Fnv1aMix(h, static_cast<uint64_t>(m.id));
        h = Fnv1aMix(h, static_cast<uint64_t>(m.victimActorId));
        h = Fnv1aMix(h, static_cast<uint64_t>(m.candleCount));
    }
    for (const auto& v : vehicles_) {
        h = Fnv1aMix(h, static_cast<uint64_t>(v.trunkBodyId));
        h = Fnv1aMix(h, v.hasBloodyFender ? 1ULL : 0ULL);
        h = Fnv1aMix(h, v.apbFlagged ? 1ULL : 0ULL);
    }

    return h;
}

std::string HydeWorld::SerializeSaveV2() const {
    std::ostringstream out;
    out << std::fixed << std::setprecision(9);
    out << "HYDE_SAVE_V2\n";
    out << "CFG|" << config_.seed << "|" << static_cast<int>(config_.role) << "|"
        << static_cast<int>(config_.identity) << "|" << static_cast<int>(config_.scenario) << "|"
        << config_.killerCodeFlags << "|" << config_.killerCunning << "|" << config_.killerAppetite << "|"
        << static_cast<int>(config_.goreMode) << "|" << (config_.townMemoryCarryOver ? 1 : 0) << "|"
        << EscapeField(config_.playerName) << "\n";

    out << "CLOCK|" << simTick_ << "|" << static_cast<int>(weather_) << "|" << nextWeatherChangeTick_ << "|"
        << riverTidePhase_ << "|" << static_cast<int>(ending_) << "|" << EscapeField(endingSummary_) << "|"
        << rng_.s[0] << "|" << rng_.s[1] << "|" << rng_.s[2] << "|" << rng_.s[3] << "|"
        << nextEvidenceId_ << "|" << nextMemoryId_ << "|" << nextPinId_ << "|"
        << lastRumourTickBucket_ << "|" << lastPoliceTickBucket_ << "|" << lastKillerTickBucket_ << "\n";

    out << "PLAYER|" << player_.pos.x << "|" << player_.pos.y << "|" << player_.pos.z << "|" << player_.yawRad << "|"
        << EscapeField(player_.currentZoneId) << "|" << (player_.sneaking ? 1 : 0) << "|"
        << (player_.flashlightOn ? 1 : 0) << "|" << (player_.wearingGloves ? 1 : 0) << "|"
        << (player_.bloodyClothing ? 1 : 0) << "|" << player_.bloodyShoeStepsRemaining << "|"
        << static_cast<int>(player_.disguise) << "|" << player_.equippedPropId << "|" << player_.draggingBodyId << "|"
        << player_.stress << "|" << player_.reputationCollege << "|" << player_.reputationCity << "|"
        << player_.reputationPrecinct << "|" << player_.codeViolations << "|" << player_.codeAdherences << "|"
        << player_.killsCommitted << "|" << player_.routineBreaks << "|" << player_.cash << "|"
        << (player_.obligationCompletedToday ? 1 : 0) << "|" << player_.lastObligationDay << "\n";

    for (PropId pid : player_.inventory) {
        out << "INV|" << pid << "\n";
    }
    for (DisguiseType d : player_.unlockedDisguises) {
        out << "DISG|" << static_cast<int>(d) << "\n";
    }

    out << "POLICE|" << static_cast<int>(police_.heat) << "|" << static_cast<int>(police_.stage) << "|"
        << police_.pressPressure << "|" << police_.politicalCapital << "|" << police_.unsolvedHomicides << "|"
        << police_.viralVideos << "|" << police_.lastCrimeDiscoveryTick << "|" << police_.lastStageAdvanceTick << "|"
        << police_.dolanSuspicionOfPlayer << "|" << (police_.dolanTailingPlayer ? 1 : 0) << "|"
        << (police_.dolanDiscredited ? 1 : 0) << "|" << police_.primeSuspectId << "|" << police_.arrestedActorId << "\n";

    for (const auto& kv : police_.suspectScores) {
        out << "PSCORE|" << kv.first << "|" << kv.second << "\n";
    }

    out << "KILLERAI|" << killerAI_.killerActorId << "|" << static_cast<int>(killerAI_.preferredMethod) << "|"
        << killerAI_.cunning << "|" << killerAI_.appetite << "|" << killerAI_.awarenessOfDetective << "|"
        << killerAI_.nextKillWindowTick << "|" << killerAI_.killsCommitted << "|"
        << (killerAI_.lyingLow ? 1 : 0) << "|" << (killerAI_.targetingPlayer ? 1 : 0) << "\n";

    for (const auto& r : residents_) {
        out << "RES|" << r.id << "|" << static_cast<int>(r.state) << "|" << r.pos.x << "|" << r.pos.y << "|" << r.pos.z
            << "|" << r.yawRad << "|" << EscapeField(r.currentZoneId) << "|" << r.suspicionOfPlayer << "|"
            << r.composure << "|" << r.needFear << "|" << (r.isKillerAI ? 1 : 0) << "|"
            << (r.scheduleLearnedByPlayer ? 1 : 0) << "|" << (r.hasWarrant ? 1 : 0) << "|"
            << (r.clothingBloody ? 1 : 0) << "|" << r.deathTick << "|" << r.killedBy << "|"
            << static_cast<int>(r.fatalWeapon) << "|" << (r.ruledAccident ? 1 : 0) << "|"
            << (r.bodyDiscovered ? 1 : 0) << "|" << (r.disposedInRiver ? 1 : 0) << "|" << r.riverReturnTick << "|"
            << r.hiddenInPropId << "\n";
        for (const auto& m : r.memories) {
            out << "MEM|" << r.id << "|" << m.id << "|" << m.subjectActorId << "|" << EscapeField(m.zoneId) << "|"
                << m.whenTick << "|" << static_cast<int>(m.observedDisguise) << "|" << EscapeField(m.eventKind) << "|"
                << EscapeField(m.summary) << "|" << m.confidence << "|" << (m.distorted ? 1 : 0) << "|"
                << m.rumourHops << "|" << (m.sawFace ? 1 : 0) << "|" << (m.sawCoatOnly ? 1 : 0) << "|"
                << (m.heardOnly ? 1 : 0) << "|" << (m.occlusionBlocked ? 1 : 0) << "\n";
        }
    }

    for (const auto& p : props_) {
        out << "PROP|" << p.id << "|" << p.pos.x << "|" << p.pos.y << "|" << p.pos.z << "|"
            << EscapeField(p.zoneId) << "|" << (p.pickedUp ? 1 : 0) << "|" << (p.isLocked ? 1 : 0) << "|"
            << (p.isTampered ? 1 : 0) << "|" << (p.isPoisoned ? 1 : 0) << "|" << (p.isBurning ? 1 : 0) << "|"
            << p.tamperedBy << "|" << p.poisonedBy << "|" << p.hiddenBodyId << "\n";
    }

    for (const auto& c : cameras_) {
        out << "CAM|" << c.id << "|" << (c.powered ? 1 : 0) << "|" << (c.tapesDestroyed ? 1 : 0) << "\n";
    }
    for (const auto& kv : circuitRestoreTick_) {
        out << "CIRCUIT|" << kv.first << "|" << kv.second << "\n";
    }

    for (const auto& ev : evidence_) {
        out << "EV|" << ev.id << "|" << static_cast<int>(ev.kind) << "|" << static_cast<int>(ev.chainRole) << "|"
            << static_cast<int>(ev.spatter) << "|" << static_cast<int>(ev.weaponTag) << "|" << EscapeField(ev.zoneId)
            << "|" << ev.pos.x << "|" << ev.pos.y << "|" << ev.pos.z << "|" << (ev.isIndoor ? 1 : 0) << "|"
            << ev.sourceActorId << "|" << ev.victimActorId << "|" << ev.plantedOnActorId << "|"
            << ev.createdTick << "|" << ev.overwriteTick << "|" << ev.nakedEyeVisibility << "|"
            << ev.luminolVisibility << "|" << (ev.uvVisible ? 1 : 0) << "|" << (ev.cleanedWithBleach ? 1 : 0) << "|"
            << (ev.discoveredByPlayer ? 1 : 0) << "|" << (ev.collectedByPlayer ? 1 : 0) << "|"
            << (ev.collectedByPolice ? 1 : 0) << "|" << (ev.spatterAnalyzed ? 1 : 0) << "|"
            << (ev.todAnalyzed ? 1 : 0) << "|" << (ev.submittedToLab ? 1 : 0) << "|" << ev.labReadyTick << "|"
            << (ev.labAnalyzed ? 1 : 0) << "|" << (ev.labContaminated ? 1 : 0) << "|"
            << EscapeField(ev.summary) << "|" << EscapeField(ev.forensicDetail) << "\n";
    }

    for (const auto& m : memorials_) {
        out << "MEMORIAL|" << m.id << "|" << m.victimActorId << "|" << EscapeField(m.victimName) << "|"
            << EscapeField(m.zoneId) << "|" << m.pos.x << "|" << m.pos.y << "|" << m.pos.z << "|"
            << m.createdTick << "|" << m.candleCount << "\n";
    }
    for (const auto& v : vehicles_) {
        out << "VEH|" << v.id << "|" << v.pos.x << "|" << v.pos.y << "|" << v.pos.z << "|" << v.yawRad << "|"
            << v.trunkBodyId << "|" << (v.hasBloodyFender ? 1 : 0) << "|" << (v.apbFlagged ? 1 : 0) << "\n";
    }

    for (const auto& a : actionLog_) {
        out << "ACT|" << a.tick << "|" << EscapeField(a.action) << "|" << a.argA << "|" << a.argB << "|"
            << EscapeField(a.textArg) << "\n";
    }

    // Master Spec V2 Extension Records (backward-compatible with V1->V2 migration!)
    out << "METAB|" << metabolism_.serumLevel << "|" << static_cast<int>(metabolism_.phase) << "|"
        << metabolism_.bodyMassKg << "|" << metabolism_.skeletalScale << "|" << metabolism_.heartbeatBpm << "|"
        << metabolism_.crashUntilTick << "|" << metabolism_.scentMaskedUntilTick << "|"
        << (metabolism_.uvSweatActive ? 1 : 0) << "|" << metabolism_.precursorAlkaloids << "|"
        << metabolism_.precursorSolvents << "|" << metabolism_.precursorReagents << "\n";
    for (const auto& kv : metabolism_.compoundStock) {
        out << "CHEM|" << static_cast<int>(kv.first) << "|" << kv.second << "\n";
    }
    out << "MORALE|" << police_.precinctMorale << "|" << static_cast<int>(police_.goapPosture) << "|"
        << police_.coerciveIncidents << "|" << police_.falseConfessionsLogged << "\n";
    for (const auto& trap : industrialTraps_) {
        out << "ITRAP|" << trap.id << "|" << (trap.armed ? 1 : 0) << "|" << (trap.triggered ? 1 : 0) << "|"
            << trap.armedBy << "|" << trap.triggeredTick << "\n";
    }
    for (const auto& ev : evidence_) {
        out << "EVEXT|" << ev.id << "|" << ev.bloodOxidation << "|" << ev.rainContamination << "|"
            << ev.bootWeightKg << "|" << EscapeField(ev.chemicalSignature) << "\n";
        for (EvidenceId pid : ev.parentNodeIds) {
            out << "DAG|" << ev.id << "|" << pid << "\n";
        }
    }
    out << "FACADE|" << player_.facade.alibiQuality << "|" << player_.facade.facultyStanding << "|"
        << player_.facade.sleepDebt << "|" << player_.facade.welfareCheckRisk << "|"
        << player_.facade.consecutiveMissedObligations << "|" << (player_.facade.welfareCheckTriggered ? 1 : 0)
        << "|" << caseNumber_ << "\n";
    for (const auto& ct : priorCaseTraces_) {
        out << "CASEHIST|" << ct.caseNumber << "|" << EscapeField(ct.traceKind) << "|" << EscapeField(ct.zoneId)
            << "|" << EscapeField(ct.summary) << "|" << static_cast<int>(ct.weaponTag) << "|" << ct.suspicionDelta << "\n";
    }

    out << "END|" << ComputeStateHash() << "\n";
    return out.str();
}

std::string HydeWorld::MigrateSaveV1ToV2(const std::string& v1Payload) {
    // V1 saves lacked townMemoryCarryOver in CFG and dolanDiscredited in POLICE.
    std::istringstream in(v1Payload);
    std::ostringstream out;
    std::string line;
    while (std::getline(in, line)) {
        if (line == "HYDE_SAVE_V1") {
            out << "HYDE_SAVE_V2\n";
        } else if (line.rfind("CFG|", 0) == 0) {
            auto parts = SplitEscaped(line);
            if (parts.size() == 10) {
                // Insert townMemoryCarryOver=0 before playerName
                out << parts[0] << "|" << parts[1] << "|" << parts[2] << "|" << parts[3] << "|"
                    << parts[4] << "|" << parts[5] << "|" << parts[6] << "|" << parts[7] << "|"
                    << parts[8] << "|0|" << EscapeField(parts[9]) << "\n";
            } else {
                out << line << "\n";
            }
        } else if (line.rfind("POLICE|", 0) == 0) {
            auto parts = SplitEscaped(line);
            if (parts.size() == 13) {
                // Insert dolanDiscredited=0 before primeSuspectId
                out << parts[0] << "|" << parts[1] << "|" << parts[2] << "|" << parts[3] << "|"
                    << parts[4] << "|" << parts[5] << "|" << parts[6] << "|" << parts[7] << "|"
                    << parts[8] << "|" << parts[9] << "|" << parts[10] << "|0|"
                    << parts[11] << "|" << parts[12] << "\n";
            } else {
                out << line << "\n";
            }
        } else {
            out << line << "\n";
        }
    }
    return out.str();
}

bool HydeWorld::DeserializeSave(const std::string& rawPayload, std::string* errorOut) {
    std::string payload = rawPayload;
    if (payload.rfind("HYDE_SAVE_V1\n", 0) == 0) {
        payload = MigrateSaveV1ToV2(payload);
    }
    if (payload.rfind("HYDE_SAVE_V2\n", 0) != 0) {
        if (errorOut) *errorOut = "Invalid or unsupported save header.";
        return false;
    }

    std::istringstream in(payload);
    std::string line;
    std::getline(in, line);  // Consume header

    bool initialized = false;
    bool sawEnd = false;

    try {
        while (std::getline(in, line)) {
            if (line.empty()) continue;
            auto f = SplitEscaped(line);
            const std::string& tag = f[0];

            if (tag == "CFG" && f.size() >= 11) {
                WorldConfig cfg;
                cfg.seed = std::stoull(f[1]);
                cfg.role = static_cast<Role>(std::stoi(f[2]));
                cfg.identity = static_cast<Identity>(std::stoi(f[3]));
                cfg.scenario = static_cast<ScenarioId>(std::stoi(f[4]));
                cfg.killerCodeFlags = static_cast<uint32_t>(std::stoul(f[5]));
                cfg.killerCunning = std::stof(f[6]);
                cfg.killerAppetite = std::stof(f[7]);
                cfg.goreMode = static_cast<GoreMode>(std::stoi(f[8]));
                cfg.townMemoryCarryOver = (std::stoi(f[9]) != 0);
                cfg.playerName = f[10];
                Init(cfg);
                // Clear dynamic collections before loading snapshot
                player_.inventory.clear();
                player_.unlockedDisguises.clear();
                police_.suspectScores.clear();
                evidence_.clear();
                actionLog_.clear();
                for (auto& r : residents_) r.memories.clear();
                initialized = true;
            } else if (!initialized) {
                if (errorOut) *errorOut = "Save missing CFG record.";
                return false;
            } else if (tag == "CLOCK" && f.size() >= 17) {
                simTick_ = std::stoll(f[1]);
                weather_ = static_cast<WeatherType>(std::stoi(f[2]));
                nextWeatherChangeTick_ = std::stoll(f[3]);
                riverTidePhase_ = std::stof(f[4]);
                ending_ = static_cast<EndingType>(std::stoi(f[5]));
                endingSummary_ = f[6];
                rng_.s[0] = std::stoull(f[7]);
                rng_.s[1] = std::stoull(f[8]);
                rng_.s[2] = std::stoull(f[9]);
                rng_.s[3] = std::stoull(f[10]);
                nextEvidenceId_ = std::stoi(f[11]);
                nextMemoryId_ = std::stoi(f[12]);
                nextPinId_ = std::stoi(f[13]);
                lastRumourTickBucket_ = std::stoi(f[14]);
                lastPoliceTickBucket_ = std::stoi(f[15]);
                lastKillerTickBucket_ = std::stoi(f[16]);
            } else if (tag == "PLAYER" && f.size() >= 25) {
                player_.pos = {std::stof(f[1]), std::stof(f[2]), std::stof(f[3])};
                player_.yawRad = std::stof(f[4]);
                player_.currentZoneId = f[5];
                player_.sneaking = (std::stoi(f[6]) != 0);
                player_.flashlightOn = (std::stoi(f[7]) != 0);
                player_.wearingGloves = (std::stoi(f[8]) != 0);
                player_.bloodyClothing = (std::stoi(f[9]) != 0);
                player_.bloodyShoeStepsRemaining = std::stoi(f[10]);
                player_.disguise = static_cast<DisguiseType>(std::stoi(f[11]));
                player_.equippedPropId = std::stoi(f[12]);
                player_.draggingBodyId = std::stoi(f[13]);
                player_.stress = std::stof(f[14]);
                player_.reputationCollege = std::stof(f[15]);
                player_.reputationCity = std::stof(f[16]);
                player_.reputationPrecinct = std::stof(f[17]);
                player_.codeViolations = std::stoi(f[18]);
                player_.codeAdherences = std::stoi(f[19]);
                player_.killsCommitted = std::stoi(f[20]);
                player_.routineBreaks = std::stoi(f[21]);
                player_.cash = std::stoi(f[22]);
                player_.obligationCompletedToday = (std::stoi(f[23]) != 0);
                player_.lastObligationDay = std::stoi(f[24]);
            } else if (tag == "INV" && f.size() >= 2) {
                player_.inventory.push_back(std::stoi(f[1]));
            } else if (tag == "DISG" && f.size() >= 2) {
                player_.unlockedDisguises.push_back(static_cast<DisguiseType>(std::stoi(f[1])));
            } else if (tag == "POLICE" && f.size() >= 14) {
                police_.heat = static_cast<HeatLevel>(std::stoi(f[1]));
                police_.stage = static_cast<PoliceStage>(std::stoi(f[2]));
                police_.pressPressure = std::stof(f[3]);
                police_.politicalCapital = std::stof(f[4]);
                police_.unsolvedHomicides = std::stoi(f[5]);
                police_.viralVideos = std::stoi(f[6]);
                police_.lastCrimeDiscoveryTick = std::stoll(f[7]);
                police_.lastStageAdvanceTick = std::stoll(f[8]);
                police_.dolanSuspicionOfPlayer = std::stof(f[9]);
                police_.dolanTailingPlayer = (std::stoi(f[10]) != 0);
                police_.dolanDiscredited = (std::stoi(f[11]) != 0);
                police_.primeSuspectId = std::stoi(f[12]);
                police_.arrestedActorId = std::stoi(f[13]);
            } else if (tag == "PSCORE" && f.size() >= 3) {
                police_.suspectScores[std::stoi(f[1])] = std::stof(f[2]);
            } else if (tag == "KILLERAI" && f.size() >= 10) {
                killerAI_.killerActorId = std::stoi(f[1]);
                killerAI_.preferredMethod = static_cast<WeaponTag>(std::stoi(f[2]));
                killerAI_.cunning = std::stof(f[3]);
                killerAI_.appetite = std::stof(f[4]);
                killerAI_.awarenessOfDetective = std::stof(f[5]);
                killerAI_.nextKillWindowTick = std::stoll(f[6]);
                killerAI_.killsCommitted = std::stoi(f[7]);
                killerAI_.lyingLow = (std::stoi(f[8]) != 0);
                killerAI_.targetingPlayer = (std::stoi(f[9]) != 0);
            } else if (tag == "RES" && f.size() >= 23) {
                if (Resident* r = FindResidentMutable(std::stoi(f[1]))) {
                    r->state = static_cast<ResidentState>(std::stoi(f[2]));
                    r->pos = {std::stof(f[3]), std::stof(f[4]), std::stof(f[5])};
                    r->yawRad = std::stof(f[6]);
                    r->currentZoneId = f[7];
                    r->suspicionOfPlayer = std::stof(f[8]);
                    r->composure = std::stof(f[9]);
                    r->needFear = std::stof(f[10]);
                    r->isKillerAI = (std::stoi(f[11]) != 0);
                    r->scheduleLearnedByPlayer = (std::stoi(f[12]) != 0);
                    r->hasWarrant = (std::stoi(f[13]) != 0);
                    r->clothingBloody = (std::stoi(f[14]) != 0);
                    r->deathTick = std::stoll(f[15]);
                    r->killedBy = std::stoi(f[16]);
                    r->fatalWeapon = static_cast<WeaponTag>(std::stoi(f[17]));
                    r->ruledAccident = (std::stoi(f[18]) != 0);
                    r->bodyDiscovered = (std::stoi(f[19]) != 0);
                    r->disposedInRiver = (std::stoi(f[20]) != 0);
                    r->riverReturnTick = std::stoll(f[21]);
                    r->hiddenInPropId = std::stoi(f[22]);
                }
            } else if (tag == "MEM" && f.size() >= 12) {
                if (Resident* r = FindResidentMutable(std::stoi(f[1]))) {
                    MemoryEpisode m;
                    m.id = std::stoi(f[2]);
                    m.subjectActorId = std::stoi(f[3]);
                    m.zoneId = f[4];
                    m.whenTick = std::stoll(f[5]);
                    m.observedDisguise = static_cast<DisguiseType>(std::stoi(f[6]));
                    m.eventKind = f[7];
                    m.summary = f[8];
                    m.confidence = std::stof(f[9]);
                    m.distorted = (std::stoi(f[10]) != 0);
                    m.rumourHops = std::stoi(f[11]);
                    if (f.size() >= 16) {
                        m.sawFace = (std::stoi(f[12]) != 0);
                        m.sawCoatOnly = (std::stoi(f[13]) != 0);
                        m.heardOnly = (std::stoi(f[14]) != 0);
                        m.occlusionBlocked = (std::stoi(f[15]) != 0);
                    }
                    r->memories.push_back(std::move(m));
                }
            } else if (tag == "PROP" && f.size() >= 14) {
                if (WorldProp* p = FindPropMutable(std::stoi(f[1]))) {
                    p->pos = {std::stof(f[2]), std::stof(f[3]), std::stof(f[4])};
                    p->zoneId = f[5];
                    p->pickedUp = (std::stoi(f[6]) != 0);
                    p->isLocked = (std::stoi(f[7]) != 0);
                    p->isTampered = (std::stoi(f[8]) != 0);
                    p->isPoisoned = (std::stoi(f[9]) != 0);
                    p->isBurning = (std::stoi(f[10]) != 0);
                    p->tamperedBy = std::stoi(f[11]);
                    p->poisonedBy = std::stoi(f[12]);
                    p->hiddenBodyId = std::stoi(f[13]);
                }
            } else if (tag == "CAM" && f.size() >= 4) {
                if (CctvCamera* c = FindCameraMutable(std::stoi(f[1]))) {
                    c->powered = (std::stoi(f[2]) != 0);
                    c->tapesDestroyed = (std::stoi(f[3]) != 0);
                }
            } else if (tag == "CIRCUIT" && f.size() >= 3) {
                circuitRestoreTick_[std::stoi(f[1])] = std::stoll(f[2]);
            } else if (tag == "EV" && f.size() >= 31) {
                EvidenceRecord ev;
                ev.id = std::stoi(f[1]);
                ev.kind = static_cast<EvidenceKind>(std::stoi(f[2]));
                ev.chainRole = static_cast<ChainRole>(std::stoi(f[3]));
                ev.spatter = static_cast<SpatterPattern>(std::stoi(f[4]));
                ev.weaponTag = static_cast<WeaponTag>(std::stoi(f[5]));
                ev.zoneId = f[6];
                ev.pos = {std::stof(f[7]), std::stof(f[8]), std::stof(f[9])};
                ev.isIndoor = (std::stoi(f[10]) != 0);
                ev.sourceActorId = std::stoi(f[11]);
                ev.victimActorId = std::stoi(f[12]);
                ev.plantedOnActorId = std::stoi(f[13]);
                ev.createdTick = std::stoll(f[14]);
                ev.overwriteTick = std::stoll(f[15]);
                ev.nakedEyeVisibility = std::stof(f[16]);
                ev.luminolVisibility = std::stof(f[17]);
                ev.uvVisible = (std::stoi(f[18]) != 0);
                ev.cleanedWithBleach = (std::stoi(f[19]) != 0);
                ev.discoveredByPlayer = (std::stoi(f[20]) != 0);
                ev.collectedByPlayer = (std::stoi(f[21]) != 0);
                ev.collectedByPolice = (std::stoi(f[22]) != 0);
                ev.spatterAnalyzed = (std::stoi(f[23]) != 0);
                ev.todAnalyzed = (std::stoi(f[24]) != 0);
                ev.submittedToLab = (std::stoi(f[25]) != 0);
                ev.labReadyTick = std::stoll(f[26]);
                ev.labAnalyzed = (std::stoi(f[27]) != 0);
                ev.labContaminated = (std::stoi(f[28]) != 0);
                ev.summary = f[29];
                ev.forensicDetail = f[30];
                evidence_.push_back(std::move(ev));
            } else if (tag == "MEMORIAL" && f.size() >= 10) {
                MemorialShrine m;
                m.id = std::stoi(f[1]);
                m.victimActorId = std::stoi(f[2]);
                m.victimName = f[3];
                m.zoneId = f[4];
                m.pos = {std::stof(f[5]), std::stof(f[6]), std::stof(f[7])};
                m.createdTick = std::stoll(f[8]);
                m.candleCount = std::stoi(f[9]);
                memorials_.push_back(std::move(m));
                if (m.id >= nextMemorialId_) nextMemorialId_ = m.id + 1;
            } else if (tag == "VEH" && f.size() >= 9) {
                int32_t vid = std::stoi(f[1]);
                for (auto& v : vehicles_) {
                    if (v.id == vid) {
                        v.pos = {std::stof(f[2]), std::stof(f[3]), std::stof(f[4])};
                        v.yawRad = std::stof(f[5]);
                        v.trunkBodyId = std::stoi(f[6]);
                        v.hasBloodyFender = (std::stoi(f[7]) != 0);
                        v.apbFlagged = (std::stoi(f[8]) != 0);
                        break;
                    }
                }
            } else if (tag == "ACT" && f.size() >= 6) {
                actionLog_.push_back({std::stoll(f[1]), f[2], std::stoi(f[3]), std::stoi(f[4]), f[5]});
            } else if (tag == "METAB" && f.size() >= 12) {
                metabolism_.serumLevel = std::stof(f[1]);
                metabolism_.phase = static_cast<SerumPhase>(std::stoi(f[2]));
                metabolism_.bodyMassKg = std::stof(f[3]);
                metabolism_.skeletalScale = std::stof(f[4]);
                metabolism_.heartbeatBpm = std::stof(f[5]);
                metabolism_.crashUntilTick = std::stoll(f[6]);
                metabolism_.scentMaskedUntilTick = std::stoll(f[7]);
                metabolism_.uvSweatActive = (std::stoi(f[8]) != 0);
                metabolism_.precursorAlkaloids = std::stoi(f[9]);
                metabolism_.precursorSolvents = std::stoi(f[10]);
                metabolism_.precursorReagents = std::stoi(f[11]);
                metabolism_.compoundStock.clear();
            } else if (tag == "CHEM" && f.size() >= 3) {
                metabolism_.compoundStock[static_cast<AlchemyCompound>(std::stoi(f[1]))] = std::stoi(f[2]);
            } else if (tag == "MORALE" && f.size() >= 5) {
                police_.precinctMorale = std::stof(f[1]);
                police_.goapPosture = static_cast<PrecinctPosture>(std::stoi(f[2]));
                police_.coerciveIncidents = std::stoi(f[3]);
                police_.falseConfessionsLogged = std::stoi(f[4]);
            } else if (tag == "ITRAP" && f.size() >= 6) {
                int32_t tid = std::stoi(f[1]);
                for (auto& trap : industrialTraps_) {
                    if (trap.id == tid) {
                        trap.armed = (std::stoi(f[2]) != 0);
                        trap.triggered = (std::stoi(f[3]) != 0);
                        trap.armedBy = std::stoi(f[4]);
                        trap.triggeredTick = std::stoll(f[5]);
                        break;
                    }
                }
            } else if (tag == "EVEXT" && f.size() >= 6) {
                if (EvidenceRecord* ev = FindEvidenceMutable(std::stoi(f[1]))) {
                    ev->bloodOxidation = std::stof(f[2]);
                    ev->rainContamination = std::stof(f[3]);
                    ev->bootWeightKg = std::stof(f[4]);
                    ev->chemicalSignature = f[5];
                }
            } else if (tag == "DAG" && f.size() >= 3) {
                if (EvidenceRecord* ev = FindEvidenceMutable(std::stoi(f[1]))) {
                    ev->parentNodeIds.push_back(std::stoi(f[2]));
                }
            } else if (tag == "FACADE" && f.size() >= 8) {
                player_.facade.alibiQuality = std::stof(f[1]);
                player_.facade.facultyStanding = std::stof(f[2]);
                player_.facade.sleepDebt = std::stof(f[3]);
                player_.facade.welfareCheckRisk = std::stof(f[4]);
                player_.facade.consecutiveMissedObligations = std::stoi(f[5]);
                player_.facade.welfareCheckTriggered = (std::stoi(f[6]) != 0);
                caseNumber_ = std::stoi(f[7]);
            } else if (tag == "CASEHIST" && f.size() >= 7) {
                PersistentCaseTrace ct;
                ct.caseNumber = std::stoi(f[1]);
                ct.traceKind = f[2];
                ct.zoneId = f[3];
                ct.summary = f[4];
                ct.weaponTag = static_cast<WeaponTag>(std::stoi(f[5]));
                ct.suspicionDelta = std::stof(f[6]);
                priorCaseTraces_.push_back(std::move(ct));
            } else if (tag == "END" && f.size() >= 2) {
                sawEnd = true;
            }
        }
    } catch (const std::exception& ex) {
        if (errorOut) *errorOut = std::string("Save parse error: ") + ex.what();
        return false;
    }

    if (!initialized || !sawEnd) {
        if (errorOut) *errorOut = "Truncated save payload.";
        return false;
    }
    return true;
}

std::string HydeWorld::ExportSeedCode() const {
    // Format: HYDE-<16HEX_SEED>-<R><I><S>-<4HEX_CHECK>
    uint64_t chk = Fnv1aMix(14695981039346656037ULL, config_.seed);
    chk = Fnv1aMix(chk, static_cast<uint64_t>(config_.role));
    chk = Fnv1aMix(chk, static_cast<uint64_t>(config_.identity));
    chk = Fnv1aMix(chk, static_cast<uint64_t>(config_.scenario));
    char buf[64];
    std::snprintf(buf, sizeof(buf), "HYDE-%016llX-%u%u%u-%04X",
                  static_cast<unsigned long long>(config_.seed),
                  static_cast<unsigned>(config_.role),
                  static_cast<unsigned>(config_.identity),
                  static_cast<unsigned>(config_.scenario),
                  static_cast<unsigned>(chk & 0xFFFFu));
    return std::string(buf);
}

bool HydeWorld::ParseSeedCode(const std::string& code, WorldConfig& outConfig) {
    unsigned long long seed = 0;
    unsigned r = 0, i = 0, s = 0, chk = 0;
    if (std::sscanf(code.c_str(), "HYDE-%16llX-%1u%1u%1u-%4X", &seed, &r, &i, &s, &chk) != 5) {
        return false;
    }
    if (r > 2 || i > 6 || s > 3) return false;
    uint64_t expected = Fnv1aMix(14695981039346656037ULL, static_cast<uint64_t>(seed));
    expected = Fnv1aMix(expected, r);
    expected = Fnv1aMix(expected, i);
    expected = Fnv1aMix(expected, s);
    if ((expected & 0xFFFFu) != chk) return false;

    outConfig.seed = static_cast<uint64_t>(seed);
    outConfig.role = static_cast<Role>(r);
    outConfig.identity = static_cast<Identity>(i);
    outConfig.scenario = static_cast<ScenarioId>(s);
    return true;
}

}  // namespace hyde
