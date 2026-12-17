#include "HydeWorld.h"

#include <algorithm>
#include <set>

namespace hyde {

void HydeWorld::UpdatePolicePipeline(int32_t dt) {
    (void)dt;

    // Count discovered unsolved homicides
    int32_t discoveredHomicides = 0;
    for (const auto& r : residents_) {
        if (r.state == ResidentState::Dead && r.bodyDiscovered && !r.ruledAccident) {
            discoveredHomicides++;
        }
    }
    police_.unsolvedHomicides = std::max(police_.unsolvedHomicides, discoveredHomicides);

    // Heat escalation ladder (Redhook city ladder)
    if (police_.heat < HeatLevel::Manhunt) {
        if (police_.unsolvedHomicides >= 3 || (police_.unsolvedHomicides >= 2 && police_.viralVideos >= 1)) {
            police_.heat = std::max(police_.heat, HeatLevel::Lockdown);
        } else if (police_.unsolvedHomicides >= 2 || police_.viralVideos >= 1) {
            police_.heat = std::max(police_.heat, HeatLevel::TaskForce);
        } else if (police_.unsolvedHomicides >= 1) {
            police_.heat = std::max(police_.heat, HeatLevel::Investigation);
        }
    }

    // Quiet-week heat cooldown if no recent crime for >72h
    if (police_.lastCrimeDiscoveryTick > 0 &&
        (simTick_ - police_.lastCrimeDiscoveryTick) > 72 * kSecondsPerHour &&
        police_.heat > HeatLevel::Background && police_.heat < HeatLevel::Manhunt) {
        police_.heat = static_cast<HeatLevel>(static_cast<uint8_t>(police_.heat) - 1);
        police_.lastCrimeDiscoveryTick = simTick_;
        PushFeedEvent("police", std::string("Quiet stretch cooled city Heat down to ") + HeatName(police_.heat) + ".");
    }

    if (police_.heat == HeatLevel::Background || config_.role != Role::Killer) {
        return;
    }

    // Police AI executes the real 9-stage pipeline on real simulation evidence!
    const int32_t stagePaceSeconds = (police_.pressPressure > 0.5f) ? (4 * kSecondsPerHour) : (7 * kSecondsPerHour);
    if ((simTick_ - police_.lastStageAdvanceTick) < stagePaceSeconds) {
        return;
    }
    police_.lastStageAdvanceTick = simTick_;

    switch (police_.stage) {
        case PoliceStage::Idle:
            police_.stage = PoliceStage::Discovery;
            break;
        case PoliceStage::Discovery:
            police_.stage = PoliceStage::SceneSecured;
            PushFeedEvent("police", "Ashgrove Patrol secured the crime scene; DS Lena Marsh called in.");
            break;
        case PoliceStage::SceneSecured:
            // Police collect uncleaned visible evidence + luminol at TaskForce+
            for (auto& ev : evidence_) {
                if (ev.collectedByPolice) continue;
                bool visibleToCops = (ev.nakedEyeVisibility > 0.35f) ||
                                     (police_.heat >= HeatLevel::TaskForce && ev.luminolVisibility > 0.5f);
                if (visibleToCops) {
                    ev.collectedByPolice = true;
                    ev.submittedToLab = true;
                    ev.labReadyTick = simTick_ + 10 * kSecondsPerHour;
                }
            }
            police_.stage = PoliceStage::ForensicsLab;
            PushFeedEvent("police", "Scene swept. Dr. Isaac Brandt queued evidence at the City Forensics Lab.");
            break;
        case PoliceStage::ForensicsLab:
            police_.stage = PoliceStage::Timeline;
            PushFeedEvent("police", "City Lab returned initial wound and timeline findings to Ashgrove Homicide.");
            break;
        case PoliceStage::Timeline:
            police_.stage = PoliceStage::Canvass;
            // Police canvass witnesses & un-overwritten CCTV!
            for (const auto& r : residents_) {
                if (r.state != ResidentState::Alive) continue;
                for (const auto& m : r.memories) {
                    if (m.subjectActorId != kInvalidActor && m.confidence > 0.38f &&
                        (m.eventKind == "crime" || m.eventKind == "carrying_body" || m.eventKind == "bloody" || m.eventKind == "rumour")) {
                        float repShield = (m.subjectActorId == kPlayerId) ? (1.0f - player_.reputationCollege * 0.35f) : 1.0f;
                        police_.suspectScores[m.subjectActorId] += 0.40f * m.confidence * repShield;
                    }
                }
            }
            for (const auto& ev : evidence_) {
                if (ev.collectedByPolice || ev.kind == EvidenceKind::CctvClip || ev.kind == EvidenceKind::PhoneVideo ||
                    ev.kind == EvidenceKind::Receipt || ev.kind == EvidenceKind::RoutineBreak) {
                    if (ev.nakedEyeVisibility <= 0.05f && !ev.cleanedWithBleach) continue;
                    ActorId pointed = (ev.plantedOnActorId != kInvalidActor) ? ev.plantedOnActorId : ev.sourceActorId;
                    if (pointed != kInvalidActor && !ev.labContaminated) {
                        float weight = (ev.kind == EvidenceKind::PhoneVideo || ev.kind == EvidenceKind::Fingerprint) ? 0.85f : 0.45f;
                        if (ev.cleanedWithBleach && police_.heat < HeatLevel::TaskForce) weight = 0.0f;
                        police_.suspectScores[pointed] += weight;
                    }
                }
            }
            PushFeedEvent("police", "DS Marsh canvassed CCTV, receipts, and witnesses across Redhook.");
            break;
        case PoliceStage::Canvass:
            police_.stage = PoliceStage::SuspectScoring;
            break;
        case PoliceStage::SuspectScoring: {
            ActorId topId = kInvalidActor;
            float topScore = 0.0f;
            for (const auto& kv : police_.suspectScores) {
                if (kv.second > topScore) {
                    topScore = kv.second;
                    topId = kv.first;
                }
            }
            police_.primeSuspectId = topId;
            if (topScore >= 1.6f) {
                police_.stage = PoliceStage::Warrants;
                if (topId == kPlayerId) {
                    PushFeedEvent("police", "WARNING: Ashgrove Homicide named you prime suspect and petitioned for warrants!");
                } else if (const Resident* s = FindResident(topId)) {
                    PushFeedEvent("police", "Homicide squad narrowed their prime suspect list to " + s->name + ".");
                }
            } else {
                // Not enough to warrant yet → loop back to Canvass (per GDD pipeline branch!)
                police_.stage = PoliceStage::Canvass;
            }
            break;
        }
        case PoliceStage::Warrants:
            police_.stage = PoliceStage::Interrogation;
            PushFeedEvent("police", "Search warrants signed. Suspect brought in for lineup & interrogation.");
            break;
        case PoliceStage::Interrogation: {
            ActorId prime = police_.primeSuspectId;
            float score = (prime != kInvalidActor) ? police_.suspectScores[prime] : 0.0f;
            if (score >= 2.2f) {
                police_.stage = PoliceStage::Arrest;
            } else {
                // Branch back to Canvass when threshold isn't met
                police_.stage = PoliceStage::Canvass;
                PushFeedEvent("police", "Interrogation lacked conclusive proof — squad returned to canvassing.");
            }
            break;
        }
        case PoliceStage::Arrest: {
            ActorId prime = police_.primeSuspectId;
            if (prime == kPlayerId) {
                TriggerEnding(EndingType::KillerCaught,
                              "Ashgrove Homicide closed the file. DS Lena Marsh laid every print, receipt, and witness statement across the metal table. Arrested.");
            } else if (Resident* scapegoat = FindResidentMutable(prime)) {
                scapegoat->state = ResidentState::Arrested;
                police_.arrestedActorId = prime;
                police_.heat = HeatLevel::Background;
                police_.stage = PoliceStage::Idle;
                police_.suspectScores.clear();
                PublishLedgerArticle(
                    "ARREST MADE: " + scapegoat->name + " CHARGED IN REDHOOK KILLINGS",
                    "Under intense press pressure, Ashgrove Precinct booked " + scapegoat->name + " overnight.",
                    -0.30f);
                if (player_.killsCommitted > 0) {
                    TriggerEnding(EndingType::KillerScapegoat,
                                  scapegoat->name + " was convicted for your crimes while you walked free through the Redhook rain.");
                }
            }
            break;
        }
    }
}

void HydeWorld::UpdateDolanHunch(int32_t dt) {
    (void)dt;
    if (config_.role != Role::Killer || police_.dolanDiscredited) return;

    const Resident* dolan = nullptr;
    for (const auto& r : residents_) {
        if (r.stringId == "det_frank_dolan") { dolan = &r; break; }
    }
    if (!dolan || dolan->state != ResidentState::Alive) return;

    // Dolan's hunch grows realistically: only when heat is up and he has reason to suspect you
    // (or personally sees you bloody/suspicious nearby — never omniscient across the city!).
    if (police_.heat >= HeatLevel::Investigation) {
        const bool dolanSeesPlayer = (std::abs(dolan->pos.y - player_.pos.y) < 2.5f &&
                                      dolan->pos.Dist2D(player_.pos) < 16.0f);
        float gain = 0.005f * static_cast<float>(player_.routineBreaks);
        if (dolanSeesPlayer && (player_.bloodyClothing || player_.draggingBodyId != kInvalidActor)) {
            gain += 0.28f;
        } else if (dolanSeesPlayer && player_.stress > 0.75f) {
            gain += 0.04f;
        }
        police_.dolanSuspicionOfPlayer = std::min(1.0f, police_.dolanSuspicionOfPlayer + gain);
    }

    if (!police_.dolanTailingPlayer && police_.dolanSuspicionOfPlayer >= 0.45f) {
        police_.dolanTailingPlayer = true;
        PushFeedEvent("police", "Det. Frank Dolan locked onto a hunch about you. He's tailing you off-duty.");
    }

    // If Dolan's hunch maxes out and he catches you red-handed / alone!
    if (police_.dolanSuspicionOfPlayer >= 0.96f && dolan->pos.Dist2D(player_.pos) < 8.0f &&
        (player_.bloodyClothing || player_.draggingBodyId != kInvalidActor)) {
        TriggerEnding(EndingType::KillerDolanFirst,
                      "Det. Frank Dolan didn't wait for Marsh's warrant. He caught you in the alley with blood on your hands. He was right, and he got there first.");
    }
}

void HydeWorld::UpdateAdaptiveKillerAI(int32_t dt) {
    (void)dt;
    Resident* killer = FindResidentMutable(killerAI_.killerActorId);
    if (!killer || killer->state != ResidentState::Alive) return;

    // 1. Adaptive reactions to the Detective's pressure!
    if (killerAI_.awarenessOfDetective > 0.35f) {
        // Destroy or bleach one of their own uncollected visible stains
        for (auto& ev : evidence_) {
            if (ev.sourceActorId == killer->id && !ev.collectedByPlayer &&
                (ev.kind == EvidenceKind::BloodPool || ev.kind == EvidenceKind::BloodSpatter) &&
                ev.nakedEyeVisibility > 0.3f && rng_.Chance(killerAI_.cunning * 0.45f)) {
                ev.nakedEyeVisibility = 0.0f;
                ev.cleanedWithBleach = true;
                ev.luminolVisibility = 0.96f;
                ev.spatter = SpatterPattern::LuminolWipeArc;
                ev.forensicDetail = "Someone returned and bleached this scene — luminol exposes the wipe arcs!";
                PushFeedEvent("forensics", "Intel: someone tampered with an unguarded crime scene in " + ev.zoneId + ".");
                break;
            }
        }
    }

    if (killerAI_.awarenessOfDetective > 0.55f && rng_.Chance(killerAI_.cunning * 0.30f)) {
        // Plant misleading frame item on an innocent suspect!
        for (const auto& r : residents_) {
            if (r.isNamed && !r.isPolice && r.id != killer->id && r.state == ResidentState::Alive) {
                EvidenceRecord frame;
                frame.kind = EvidenceKind::DroppedItem;
                frame.chainRole = ChainRole::Corroborating;
                frame.zoneId = r.currentZoneId;
                frame.pos = r.pos;
                frame.sourceActorId = killer->id;
                frame.plantedOnActorId = r.id;
                frame.createdTick = simTick_;
                frame.summary = "Suspicious planted blade near " + r.name;
                frame.forensicDetail = "Looks hastily planted to draw heat onto " + r.name + " (check prints in lab!).";
                AddEvidence(frame);
                killerAI_.lyingLow = true;
                break;
            }
        }
    }

    // If detective gets very close and killer has high cunning/appetite, killer comes for the detective!
    if (killerAI_.awarenessOfDetective > 0.85f && killerAI_.killsCommitted >= 2) {
        killerAI_.targetingPlayer = true;
        if (killer->pos.Dist2D(player_.pos) < 3.0f && (HourOf(simTick_) >= 22 || HourOf(simTick_) < 5)) {
            TriggerEnding(EndingType::DetectiveNextOnList,
                          "You got too close without arresting " + killer->name + ". They met you in the dark before morning.");
            return;
        }
    }

    // 2. Periodic new murders according to Appetite dial (keeps detective pressure alive!)
    if (simTick_ >= killerAI_.nextKillWindowTick && killerAI_.killsCommitted < 4) {
        std::vector<ActorId> potentialVictims;
        for (const auto& r : residents_) {
            if (r.id != killer->id && !r.isPolice && r.state == ResidentState::Alive) {
                potentialVictims.push_back(r.id);
            }
        }
        if (!potentialVictims.empty()) {
            ActorId victimId = potentialVictims[rng_.RangeInt(0, static_cast<int32_t>(potentialVictims.size()) - 1)];
            Resident* victim = FindResidentMutable(victimId);
            // Switch method if lying low / adapting!
            WeaponTag method = killerAI_.preferredMethod;
            if (killerAI_.lyingLow) {
                const WeaponTag alt[] = {WeaponTag::Poison, WeaponTag::Garrotte, WeaponTag::Blunt, WeaponTag::Sharp};
                method = alt[rng_.RangeInt(0, 3)];
            }
            ExecuteResidentKill(killer->id, victimId, method, false, killerAI_.cunning > 0.65f);
            victim->bodyDiscovered = true;
            EnsureFairnessForKillerMurder(killer->id, victimId, victim->currentZoneId);
            killerAI_.killsCommitted++;
            police_.unsolvedHomicides++;
            police_.heat = std::max(police_.heat, HeatLevel::TaskForce);

            int32_t cooldownHours = static_cast<int32_t>(36.0f - killerAI_.appetite * 18.0f);
            killerAI_.nextKillWindowTick = simTick_ + std::max(12, cooldownHours) * kSecondsPerHour;
            PublishLedgerArticle(
                "REDHOOK KILLER STRIKES AGAIN: " + victim->name + " DEAD",
                "Another body turned up in " + victim->currentZoneId + ". City residents demand answers.",
                0.24f);
        }
    }
}

void HydeWorld::EnsureFairnessForKillerMurder(ActorId killerId, ActorId victimId, const std::string& zoneId) {
    const Resident* killer = FindResident(killerId);
    const Resident* victim = FindResident(victimId);
    if (!killer || !victim) return;

    // Guarantee at least 3 independent discoverable chains: Means, Motive, Opportunity
    // (None of them single-point missable!)
    FairnessReport rep = VerifyCaseFairness();
    const ZoneDef* z = GetZone(zoneId);
    Vec3 base = victim->pos;

    if (rep.meansChains < 1) {
        EvidenceRecord means;
        means.kind = EvidenceKind::ToolMark;
        means.chainRole = ChainRole::Means;
        means.weaponTag = killerAI_.preferredMethod;
        means.zoneId = zoneId;
        means.pos = {base.x + 1.1f, base.y, base.z - 0.6f};
        means.isIndoor = z ? z->isIndoor : false;
        means.sourceActorId = killerId;
        means.victimActorId = victimId;
        means.createdTick = simTick_;
        means.summary = "Distinctive weapon trace (" + killer->roleTitle + " access)";
        means.forensicDetail = "Tool/chemical signature traces directly to " + killer->name + "'s access kit.";
        AddEvidence(means);
    }

    if (rep.motiveChains < 1) {
        EvidenceRecord motive;
        motive.kind = EvidenceKind::Document;
        motive.chainRole = ChainRole::Motive;
        motive.zoneId = zoneId;
        motive.pos = {base.x - 1.0f, base.y, base.z - 0.9f};
        motive.isIndoor = z ? z->isIndoor : false;
        motive.sourceActorId = killerId;
        motive.victimActorId = victimId;
        motive.createdTick = simTick_;
        motive.summary = "Torn note / debt ledger linking killer to " + victim->name;
        motive.forensicDetail = "Handwritten threat referencing " + killer->name + "'s secret: " + killer->secretNote;
        AddEvidence(motive);
    }

    if (rep.opportunityChains < 1) {
        EvidenceRecord opp;
        opp.kind = EvidenceKind::RoutineBreak;
        opp.chainRole = ChainRole::Opportunity;
        opp.zoneId = zoneId;
        opp.pos = {base.x + 0.4f, base.y, base.z + 1.2f};
        opp.isIndoor = z ? z->isIndoor : false;
        opp.sourceActorId = killerId;
        opp.victimActorId = victimId;
        opp.createdTick = simTick_;
        opp.summary = "Unexplained schedule gap & transit log (" + killer->name + ")";
        opp.forensicDetail = killer->name + " vanished from their routine right before " + FormatSimClock(victim->deathTick) + ".";
        AddEvidence(opp);
    }
}

FairnessReport HydeWorld::VerifyCaseFairness() const {
    FairnessReport rep;
    if (config_.role != Role::Detective || killerAI_.killerActorId == kInvalidActor) {
        rep.isFair = true;
        rep.summary = "Fairness guard active in Detective mode.";
        return rep;
    }

    ActorId kid = killerAI_.killerActorId;
    for (const auto& ev : evidence_) {
        if (ev.sourceActorId != kid) continue;
        // Must remain discoverable via naked eye, luminol, UV, or document/lab
        const bool discoverable = (ev.nakedEyeVisibility > 0.05f) ||
                                  (ev.luminolVisibility > 0.25f) ||
                                  ev.uvVisible ||
                                  ev.collectedByPlayer ||
                                  (ev.kind == EvidenceKind::Document || ev.kind == EvidenceKind::RoutineBreak ||
                                   ev.kind == EvidenceKind::Wound || ev.kind == EvidenceKind::ToolMark);
        if (!discoverable) continue;
        if (ev.chainRole == ChainRole::Means) rep.meansChains++;
        else if (ev.chainRole == ChainRole::Motive) rep.motiveChains++;
        else if (ev.chainRole == ChainRole::Opportunity) rep.opportunityChains++;
    }

    rep.totalIndependentChains =
        (rep.meansChains > 0 ? 1 : 0) + (rep.motiveChains > 0 ? 1 : 0) + (rep.opportunityChains > 0 ? 1 : 0);
    rep.isFair = (rep.meansChains >= 1 && rep.motiveChains >= 1 && rep.opportunityChains >= 1);
    rep.summary = "Means=" + std::to_string(rep.meansChains) +
                  " Motive=" + std::to_string(rep.motiveChains) +
                  " Opportunity=" + std::to_string(rep.opportunityChains);
    return rep;
}

void HydeWorld::CheckEndingConditions() {
    // Endings are triggered explicitly by police arrest, Dolan intercept, ferry escape, retirement, or detective arrest/ambush.
}

void HydeWorld::TriggerEnding(EndingType type, const std::string& summary) {
    if (ending_ != EndingType::None) return;
    ending_ = type;
    endingSummary_ = summary;
    PushFeedEvent("world", std::string("ENDING REACHED — ") + EndingTitle(type) + ": " + summary);
}

}  // namespace hyde
