#include "HydeWorld.h"

#include <algorithm>
#include <cmath>

namespace hyde {

void HydeWorld::Step(int32_t deltaSimSeconds) {
    if (deltaSimSeconds <= 0 || ending_ != EndingType::None) {
        return;
    }

    // Sub-step large jumps (e.g. sleep/fast-forward) so schedules and decays behave deterministically.
    int32_t remaining = deltaSimSeconds;
    while (remaining > 0 && ending_ == EndingType::None) {
        const int32_t step = std::min(remaining, 300);  // Max 5 sim-minutes per substep
        simTick_ += step;
        remaining -= step;

        UpdateWeatherAndTide(step);
        UpdateTrafficVehicles(step);
        UpdateCctvSystem();
        UpdateFiresAndTamperedHazards(step);
        UpdateResidents(step);
        UpdateEvidenceDecayAndLab(step);
        UpdatePlayerObligationAndMeters(step);
        UpdateMetabolismAndTraps(step);
        UpdateDistrictWorldStates();

        // Periodic systems (every 15 sim-minutes)
        const int32_t rumourBucket = static_cast<int32_t>(simTick_ / 900);
        if (rumourBucket > lastRumourTickBucket_) {
            lastRumourTickBucket_ = rumourBucket;
            PropagateRumours(900);
        }

        const int32_t policeBucket = static_cast<int32_t>(simTick_ / 600);
        if (policeBucket > lastPoliceTickBucket_) {
            lastPoliceTickBucket_ = policeBucket;
            UpdatePolicePipeline(600);
            UpdateDolanHunch(600);
            UpdatePrecinctGoapDirector();
        }

        if (config_.role == Role::Detective) {
            const int32_t killerBucket = static_cast<int32_t>(simTick_ / 1800);
            if (killerBucket > lastKillerTickBucket_) {
                lastKillerTickBucket_ = killerBucket;
                UpdateAdaptiveKillerAI(1800);
            }
        }

        CheckEndingConditions();
    }
}

void HydeWorld::UpdateWeatherAndTide(int32_t dt) {
    // 12.4-hour tidal cycle
    riverTidePhase_ = std::fmod(riverTidePhase_ + static_cast<float>(dt) / 44640.0f, 1.0f);

    if (simTick_ >= nextWeatherChangeTick_) {
        const float r = rng_.NextFloat01();
        if (r < 0.35f) weather_ = WeatherType::Rain;
        else if (r < 0.58f) weather_ = WeatherType::Overcast;
        else if (r < 0.78f) weather_ = WeatherType::HeavyFog;
        else if (r < 0.90f) weather_ = WeatherType::Clear;
        else weather_ = WeatherType::Storm;
        nextWeatherChangeTick_ = simTick_ + (4 + rng_.RangeInt(0, 6)) * kSecondsPerHour;
        PushFeedEvent("world", std::string("Weather shifted: ") + WeatherName(weather_) + " over Redhook.");
    }

    // Check river-disposed bodies returning with the tide on Day 3+
    for (auto& res : residents_) {
        if (res.state == ResidentState::Disposed && res.disposedInRiver &&
            res.riverReturnTick > 0 && simTick_ >= res.riverReturnTick) {
            res.disposedInRiver = false;
            res.state = ResidentState::Dead;
            res.pos = {10.0f, 0.0f, 88.0f};
            res.currentZoneId = "waterfront_piers";
            res.bodyDiscovered = true;
            PushFeedEvent("police", "The river tide washed " + res.name + "'s body back against Pier 2.");
            PublishLedgerArticle(
                "BODY WASHES ASHORE AT REDHOOK PIER 2",
                "Morning dock workers found the remains of " + res.name + " below the ferry slip.",
                0.20f);
            police_.heat = std::max(police_.heat, HeatLevel::Incident);
            police_.stage = std::max(police_.stage, PoliceStage::Discovery);
            police_.lastCrimeDiscoveryTick = simTick_;
        }
    }
}

void HydeWorld::UpdateTrafficVehicles(int32_t dt) {
    // Advance AI traffic smoothly along Redhook's three main wet avenues (clamped per substep for visual smoothness)
    const float moveStep = static_cast<float>(std::min(dt, 4)) * 1.15f;
    for (auto& v : vehicles_) {
        if (!v.isTrafficAI || v.occupiedByPlayer) continue;

        // Yield smoothly if player is right ahead on foot
        if (player_.drivingVehicleId == kInvalidVehicle && v.pos.Dist2D(player_.pos) < 5.2f) {
            v.speed = 0.0f;
            continue;
        }
        v.speed = 5.5f;

        if (v.trafficLane == 0) {
            // North-South Central Avenue (x = +/-2.4, z in -52..50)
            v.pos.z += v.laneDir * moveStep;
            v.yawRad = (v.laneDir > 0.0f) ? 0.0f : 3.14159f;
            if (v.pos.z > 50.0f) { v.pos.z = -50.0f; }
            if (v.pos.z < -50.0f) { v.pos.z = 50.0f; }
        } else if (v.trafficLane == 1) {
            // East-West Midtown Avenue (z = -2.0, x in -52..52)
            v.pos.x += v.laneDir * moveStep;
            v.yawRad = (v.laneDir > 0.0f) ? 1.5708f : -1.5708f;
            if (v.pos.x > 52.0f) { v.pos.x = -52.0f; }
            if (v.pos.x < -52.0f) { v.pos.x = 52.0f; }
        } else {
            // Waterfront Avenue along Cutter's Row (z = 52.5, x in -52..52)
            v.pos.x += v.laneDir * moveStep;
            v.yawRad = (v.laneDir > 0.0f) ? 1.5708f : -1.5708f;
            if (v.pos.x > 52.0f) { v.pos.x = -52.0f; }
            if (v.pos.x < -52.0f) { v.pos.x = 52.0f; }
        }
    }
}

void HydeWorld::UpdateCctvSystem() {
    for (auto& kv : circuitRestoreTick_) {
        if (kv.second > 0 && simTick_ >= kv.second) {
            kv.second = -1;
            for (auto& cam : cameras_) {
                if (cam.powerCircuitId == kv.first && !cam.tapesDestroyed) {
                    cam.powered = true;
                }
            }
            PushFeedEvent("world", "Utility crew restored power to circuit " + std::to_string(kv.first) + ".");
        }
    }

    // Record player if visibly carrying a body or bloody in active CCTV cone
    if (player_.draggingBodyId != kInvalidActor || player_.bloodyClothing) {
        for (const auto& cam : cameras_) {
            if (!cam.powered || cam.isFake || cam.tapesDestroyed) continue;
            if (cam.pos.Dist2D(player_.pos) > cam.range) continue;
            // Only record one clip per camera per 15 minutes
            bool recent = false;
            for (const auto& ev : evidence_) {
                if (ev.kind == EvidenceKind::CctvClip && ev.zoneId == cam.zoneId &&
                    (simTick_ - ev.createdTick) < 900) {
                    recent = true;
                    break;
                }
            }
            if (!recent) {
                EvidenceRecord clip;
                clip.kind = EvidenceKind::CctvClip;
                clip.chainRole = ChainRole::Opportunity;
                clip.zoneId = cam.zoneId;
                clip.pos = cam.pos;
                clip.isIndoor = false;
                clip.sourceActorId = kPlayerId;
                clip.createdTick = simTick_;
                clip.overwriteTick = simTick_ + cam.overwriteSeconds;
                clip.summary = cam.name + " footage (" + DisguiseName(player_.disguise) + ")";
                clip.forensicDetail = (player_.disguise == DisguiseType::HoodedRaincoat)
                                          ? "Figure in dark hood caught on camera; face obscured."
                                          : "Clear CCTV capture of suspect in " + std::string(DisguiseName(player_.disguise)) + ".";
                AddEvidence(clip);
                PushFeedEvent("witness", cam.name + " recorded suspicious movement.");
            }
        }
    }
}

void HydeWorld::UpdateFiresAndTamperedHazards(int32_t dt) {
    (void)dt;
    for (auto& prop : props_) {
        if (prop.isBurning) {
            // Fire creates local panic and draws police
            if (auto* z = const_cast<ZoneDef*>(GetZone(prop.zoneId))) {
                z->fearLevel = std::min(1.0f, z->fearLevel + 0.05f);
            }
            prop.isBurning = false;  // Burn completes after creating panic & residue
            EvidenceRecord res;
            res.kind = EvidenceKind::Residue;
            res.chainRole = ChainRole::Means;
            res.weaponTag = WeaponTag::Fire;
            res.zoneId = prop.zoneId;
            res.pos = prop.pos;
            res.sourceActorId = prop.tamperedBy;
            res.createdTick = simTick_;
            res.summary = "Accelerant residue at " + prop.name;
            res.forensicDetail = "Scorched solvent drums indicate deliberate ignition.";
            AddEvidence(res);
        }

        // Trigger tampered hazards when a resident arrives near them!
        if (prop.isTampered && (prop.tags & kTagHeightRail)) {
            for (auto& r : residents_) {
                if (r.state == ResidentState::Alive && r.currentZoneId == prop.zoneId &&
                    r.pos.Dist2D(prop.pos) < 5.5f && r.id != prop.tamperedBy) {
                    prop.isTampered = false;
                    ExecuteResidentKill(prop.tamperedBy, r.id, WeaponTag::Fall, true, true);
                    r.pos.y = 0.0f;
                    r.currentZoneId = "college_courtyard";
                    PushFeedEvent("world", r.name + " leaned on the weakened rooftop railing and fell!");
                    break;
                }
            }
        }
        if (prop.isTampered && (prop.tags & kTagElectrical)) {
            for (auto& r : residents_) {
                if (r.state == ResidentState::Alive && r.currentZoneId == prop.zoneId &&
                    r.pos.Dist2D(prop.pos) < 4.5f && r.id != prop.tamperedBy) {
                    prop.isTampered = false;
                    ExecuteResidentKill(prop.tamperedBy, r.id, WeaponTag::Electrical, true, true);
                    PushFeedEvent("world", r.name + " stepped into the live puddle by " + prop.name + "!");
                    break;
                }
            }
        }
        if (prop.isPoisoned && (prop.tags & kTagFoodDrink)) {
            for (auto& r : residents_) {
                if (r.state == ResidentState::Alive && r.currentZoneId == prop.zoneId &&
                    r.pos.Dist2D(prop.pos) < 5.0f && r.id != prop.poisonedBy) {
                    prop.isPoisoned = false;
                    ExecuteResidentKill(prop.poisonedBy, r.id, WeaponTag::Poison, true, true);
                    PushFeedEvent("world", r.name + " collapsed after drinking from " + prop.name + "!");
                    break;
                }
            }
        }
    }
}

void HydeWorld::UpdateResidents(int32_t dt) {
    const int32_t hour = HourOf(simTick_);
    const float moveSpeed = 1.6f;  // metres per sim-second (clamped per substep)

    for (auto& r : residents_) {
        if (r.state != ResidentState::Alive) {
            // Check if a corpse hidden in a container starts smelling after 48 hours
            if (r.state == ResidentState::HiddenInContainer && r.deathTick > 0 &&
                (simTick_ - r.deathTick) > 48 * kSecondsPerHour && !r.bodyDiscovered) {
                r.bodyDiscovered = true;
                PushFeedEvent("police", "A foul odour led someone to discover " + r.name + "'s body!");
                police_.heat = std::max(police_.heat, HeatLevel::Incident);
                police_.stage = std::max(police_.stage, PoliceStage::Discovery);
                police_.lastCrimeDiscoveryTick = simTick_;
            }
            continue;
        }

        // Needs evolution
        r.needHunger = std::min(1.0f, r.needHunger + static_cast<float>(dt) / (18.0f * kSecondsPerHour));
        r.needSleep = std::min(1.0f, r.needSleep + static_cast<float>(dt) / (24.0f * kSecondsPerHour));
        r.needFear = std::max(0.0f, r.needFear - static_cast<float>(dt) / (36.0f * kSecondsPerHour));
        r.composure = std::min(1.0f, r.composure + static_cast<float>(dt) / (12.0f * kSecondsPerHour));

        // Select current schedule entry
        std::string desiredZone = r.currentZoneId;
        std::string desiredActivity = r.currentActivity;
        if (!r.schedule.empty()) {
            const ScheduleEntry* active = &r.schedule.back();
            for (const auto& entry : r.schedule) {
                if (entry.startHour <= hour) {
                    active = &entry;
                }
            }
            desiredZone = active->zoneId;
            desiredActivity = active->activity;
        }

        // High-fear override: residents avoid dangerous zones or stay inside at night
        if (const ZoneDef* dz = GetZone(desiredZone)) {
            if (dz->fearLevel > 0.65f && !r.isPolice && r.bravery < 0.6f) {
                desiredZone = (r.group == "corliss_college") ? "college_dorm" : "sals_diner";
                desiredActivity = "Avoiding crime scene";
            }
        }

        // Distraction lure override (Hitman-style thrown coin/bottle pulls resident to investigate!)
        if (r.investigatingDistraction) {
            if (simTick_ >= r.distractionEndTick) {
                r.investigatingDistraction = false;
            } else {
                desiredActivity = "Investigating noise";
                r.targetPos = r.distractionTarget;
            }
        }
        // Detective Frank Dolan obsessive tailing override
        else if (r.stringId == "det_frank_dolan" && police_.dolanTailingPlayer && !police_.dolanDiscredited &&
            config_.role == Role::Killer) {
            desiredZone = player_.currentZoneId;
            desiredActivity = "Tailing you on a hunch";
            // Stay ~7m behind player
            Vec3 offset = player_.pos - r.pos;
            float dist = offset.Length();
            if (dist > 7.5f) {
                r.targetPos = player_.pos - offset.Normalized() * 6.5f;
            }
        } else if (const ZoneDef* z = GetZone(desiredZone)) {
            // Deterministic personal offset inside target zone
            float angle = static_cast<float>(r.id * 137 % 360) * 0.0174533f;
            float rad = 2.0f + static_cast<float>(r.id % 4) * 1.4f;
            r.targetPos = {z->anchorPos.x + std::cos(angle) * rad, z->anchorPos.y, z->anchorPos.z + std::sin(angle) * rad};
        }

        r.currentActivity = desiredActivity;

        // Smooth 3D navigation toward targetPos
        Vec3 delta = r.targetPos - r.pos;
        float dist = delta.Length();
        if (dist > 0.35f) {
            float stepDist = std::min(dist, moveSpeed * static_cast<float>(std::min(dt, 6)));
            Vec3 dir = delta.Normalized();
            r.pos = r.pos + dir * stepDist;
            r.yawRad = std::atan2(dir.x, dir.z);
            // Snap elevation cleanly when entering/leaving rooftops or subway
            if (dist < 4.0f) {
                r.pos.y = r.targetPos.y;
            }
        } else {
            r.pos.y = r.targetPos.y;
        }
        r.currentZoneId = FindZoneAt(r.pos);

        // Check if resident discovers an undiscovered dead body nearby!
        for (auto& other : residents_) {
            if (other.id == r.id || other.state != ResidentState::Dead || other.bodyDiscovered) continue;
            if (std::abs(other.pos.y - r.pos.y) > 2.5f) continue;
            float sightRange = (weather_ == WeatherType::HeavyFog) ? 10.0f : 16.0f;
            if (r.pos.Dist2D(other.pos) <= sightRange) {
                other.bodyDiscovered = true;
                r.needFear = std::min(1.0f, r.needFear + 0.65f);
                if (auto* z = const_cast<ZoneDef*>(GetZone(other.currentZoneId))) {
                    z->fearLevel = std::min(1.0f, z->fearLevel + 0.5f);
                }
                if (other.ruledAccident) {
                    PushFeedEvent("world", r.name + " found " + other.name + ". Initially looks like a tragic accident.");
                    police_.heat = std::max(police_.heat, HeatLevel::Incident);
                } else {
                    PushFeedEvent("police", r.name + " discovered " + other.name + "'s body at " + other.currentZoneId + "!");
                    police_.heat = std::max(police_.heat, HeatLevel::Incident);
                    police_.stage = std::max(police_.stage, PoliceStage::Discovery);
                    police_.unsolvedHomicides++;
                    police_.lastCrimeDiscoveryTick = simTick_;
                    PublishLedgerArticle(
                        "HOMICIDE IN REDHOOK: " + other.name + " FOUND DEAD",
                        r.name + " raised the alarm near " + other.currentZoneId + ". Ashgrove detectives have sealed the scene.",
                        0.22f);
                    SpawnMemorialForVictim(other);
                }
            }
        }

        // Passive witness spotting of bloody player or player dragging a body
        if (config_.role == Role::Killer && !player_.hiddenInShadows && (player_.draggingBodyId != kInvalidActor || player_.bloodyClothing)) {
            if (std::abs(player_.pos.y - r.pos.y) < 2.5f) {
                float d = r.pos.Dist2D(player_.pos);
                float visRange = (weather_ == WeatherType::HeavyFog || weather_ == WeatherType::Storm) ? 9.0f : 15.0f;
                if (player_.sneaking) visRange *= 0.72f;
                if (d < visRange && (simTick_ - r.lastReactionTick) > 600) {
                    NotifyWitnessesOfEvent(
                        player_.pos, player_.currentZoneId, kPlayerId, player_.disguise,
                        player_.draggingBodyId != kInvalidActor ? "carrying_body" : "bloody",
                        player_.draggingBodyId != kInvalidActor ? "Saw someone dragging a body!" : "Saw someone soaked in blood!",
                        visRange, player_.draggingBodyId != kInvalidActor ? 0.95f : 0.65f);
                }
            }
        }

        // Memory confidence decay over time & trauma/status timers
        if (r.paralyzed && r.paralyzedUntilTick > 0 && simTick_ >= r.paralyzedUntilTick) {
            r.paralyzed = false;
            r.paralyzedUntilTick = -1;
        }
        if (r.hallucinating && r.hallucinatingUntilTick > 0 && simTick_ >= r.hallucinatingUntilTick) {
            r.hallucinating = false;
            r.hallucinatingUntilTick = -1;
        }
        r.cardiacBpm = std::clamp(68.0f + r.needFear * 82.0f + r.panic * 48.0f, 58.0f, 196.0f);

        for (auto& m : r.memories) {
            float decay = static_cast<float>(dt) / (96.0f * kSecondsPerHour);
            m.confidence = std::max(0.08f, m.confidence - decay);
        }
    }
}

void HydeWorld::UpdateEvidenceDecayAndLab(int32_t dt) {
    const bool raining = (weather_ == WeatherType::Rain || weather_ == WeatherType::Storm);
    const float rainRate = (weather_ == WeatherType::Storm) ? 1.45f : (weather_ == WeatherType::Rain ? 1.0f : 0.0f);

    for (auto& ev : evidence_) {
        // Real-Time Blood Oxidation Curve (Spec 04: 0..90s Fresh Scarlet, 90s..6m Coagulating, 6m..15m+ Desiccated)
        if (ev.kind == EvidenceKind::BloodPool || ev.kind == EvidenceKind::BloodSpatter) {
            const int64_t ageSec = std::max<int64_t>(0, simTick_ - ev.createdTick);
            ev.bloodOxidation = std::clamp(static_cast<float>(ageSec) / 900.0f, 0.0f, 1.0f);
        }

        // Rain washes outdoor blood & footprints per GDD forensics physics + tracks rainContamination [0..1]
        if (!ev.isIndoor && raining) {
            ev.rainContamination = std::min(1.0f, ev.rainContamination + (static_cast<float>(dt) * rainRate) / (4.0f * kSecondsPerHour));
            if (ev.kind == EvidenceKind::Footprint) {
                // Outdoor footprints wash away in 1-3 hours of rain
                ev.nakedEyeVisibility = std::max(0.0f, ev.nakedEyeVisibility - static_cast<float>(dt) / (2.0f * kSecondsPerHour));
            } else if (ev.kind == EvidenceKind::BloodSpatter || ev.kind == EvidenceKind::BloodPool) {
                // Outdoor blood washes away in ~4 hours of rain (luminol trace lingers slightly longer)
                ev.nakedEyeVisibility = std::max(0.0f, ev.nakedEyeVisibility - static_cast<float>(dt) / (4.0f * kSecondsPerHour));
                ev.luminolVisibility = std::max(0.0f, ev.luminolVisibility - static_cast<float>(dt) / (12.0f * kSecondsPerHour));
            }
        }

        // CCTV tape overwrite expiry (72h)
        if (ev.kind == EvidenceKind::CctvClip && ev.overwriteTick > 0 &&
            simTick_ >= ev.overwriteTick && !ev.collectedByPlayer && !ev.collectedByPolice) {
            ev.nakedEyeVisibility = 0.0f;
            ev.forensicDetail = "Overwritten by 72-hour CCTV loop.";
        }

        // City Forensics Lab turnaround
        if (ev.submittedToLab && !ev.labAnalyzed && ev.labReadyTick > 0 && simTick_ >= ev.labReadyTick) {
            ev.labAnalyzed = true;
            // Rushing lab under extreme press pressure has a small contamination risk
            if (police_.pressPressure > 0.75f && rng_.Chance(0.12f)) {
                ev.labContaminated = true;
                ev.forensicDetail += " [LAB NOTE: Rushed sample partially degraded.]";
            } else {
                const Resident* src = (ev.plantedOnActorId != kInvalidActor)
                                          ? FindResident(ev.plantedOnActorId)
                                          : FindResident(ev.sourceActorId);
                std::string matchName = (ev.sourceActorId == kPlayerId && ev.plantedOnActorId == kInvalidActor)
                                            ? config_.playerName
                                            : (src ? src->name : "Unknown profile");
                ev.forensicDetail += " [LAB MATCH: " + matchName + "]";
            }
            PushFeedEvent("forensics", "City Lab returned results for: " + ev.summary);
        }
    }
}

void HydeWorld::UpdatePlayerObligationAndMeters(int32_t dt) {
    const int32_t day = DayOf(simTick_);
    const int32_t hour = HourOf(simTick_);

    if (day > player_.lastObligationDay) {
        if (!player_.obligationCompletedToday && config_.role == Role::Killer) {
            // Missed yesterday's class/shift → Routine Break + Jekyll Facade crack!
            player_.routineBreaks++;
            player_.reputationCollege = std::max(0.0f, player_.reputationCollege - 0.08f);
            player_.stress = std::min(1.0f, player_.stress + 0.06f);
            player_.facade.consecutiveMissedObligations++;
            player_.facade.facultyStanding = std::max(0.0f, player_.facade.facultyStanding - 0.14f);
            player_.facade.alibiQuality = std::max(0.0f, player_.facade.alibiQuality - 0.12f);
            player_.facade.welfareCheckRisk = std::min(1.0f, player_.facade.welfareCheckRisk + 0.28f);
            EvidenceRecord rb;
            rb.kind = EvidenceKind::RoutineBreak;
            rb.chainRole = ChainRole::Opportunity;
            rb.zoneId = player_.obligationZoneId;
            rb.pos = player_.pos;
            rb.sourceActorId = kPlayerId;
            rb.createdTick = simTick_;
            rb.summary = "Missed scheduled shift/class (Day " + std::to_string(player_.lastObligationDay) + ")";
            rb.forensicDetail = "Attendance log shows unexplained absence during daily obligation.";
            AddEvidence(rb);
            PushFeedEvent("world", "Routine break logged: you missed your shift/class yesterday.");
        }
        player_.obligationCompletedToday = false;
        player_.lastObligationDay = day;
    }

    // Automatically mark obligation complete if player is present during window
    if (!player_.obligationCompletedToday &&
        player_.currentZoneId == player_.obligationZoneId &&
        hour >= player_.obligationHourStart && hour <= player_.obligationHourEnd) {
        player_.obligationCompletedToday = true;
        player_.stress = std::max(0.0f, player_.stress - 0.12f);
        player_.reputationCollege = std::min(1.0f, player_.reputationCollege + 0.04f);
        player_.facade.consecutiveMissedObligations = 0;
        player_.facade.facultyStanding = std::min(1.0f, player_.facade.facultyStanding + 0.08f);
        player_.facade.alibiQuality = std::min(1.0f, player_.facade.alibiQuality + 0.12f);
        player_.facade.welfareCheckRisk = std::max(0.0f, player_.facade.welfareCheckRisk - 0.22f);
        if (player_.facade.welfareCheckRisk < 0.40f) {
            player_.facade.welfareCheckTriggered = false;
        }
        PushFeedEvent("world", "Double life maintained: attended your scheduled obligation.");
    }

    // Late-night fatigue & Hyde metabolism pressure on Jekyll double-life facade (Papers, Please / Dexter loop)
    if (hour >= 1 && hour < 5) {
        player_.stress = std::min(1.0f, player_.stress + static_cast<float>(dt) / (18.0f * kSecondsPerHour));
        player_.facade.sleepDebt = std::min(1.0f, player_.facade.sleepDebt + static_cast<float>(dt) / (10.0f * kSecondsPerHour));
        player_.facade.alibiQuality = std::max(0.0f, player_.facade.alibiQuality - static_cast<float>(dt) / (28.0f * kSecondsPerHour));
    }
    if (config_.role == Role::Killer && (metabolism_.phase == SerumPhase::NascentHyde || metabolism_.phase == SerumPhase::ApexHyde)) {
        const float rate = (metabolism_.phase == SerumPhase::ApexHyde) ? 0.00020f : 0.00008f;
        player_.facade.alibiQuality = std::max(0.0f, player_.facade.alibiQuality - rate * static_cast<float>(dt));
        player_.facade.welfareCheckRisk = std::min(1.0f, player_.facade.welfareCheckRisk + rate * 0.65f * static_cast<float>(dt));
    }
    if (config_.role == Role::Killer && player_.facade.sleepDebt > 0.72f) {
        player_.facade.welfareCheckRisk = std::min(1.0f, player_.facade.welfareCheckRisk + static_cast<float>(dt) / (24.0f * kSecondsPerHour));
    }
    if (config_.role == Role::Killer && player_.facade.welfareCheckRisk >= 0.75f && !player_.facade.welfareCheckTriggered) {
        player_.facade.welfareCheckTriggered = true;
        police_.dolanSuspicionOfPlayer = std::min(1.0f, police_.dolanSuspicionOfPlayer + 0.18f);
        PushFeedEvent("police", "FACADE CRACK: Corliss faculty & Ashgrove Precinct opened a welfare check on your unexcused absences!");
    }
}

void HydeWorld::UpdateMetabolismAndTraps(int32_t dt) {
    // 1. Continuous Jekyll <-> Hyde Serum Metabolism Curve (Spec 03 §1)
    if (metabolism_.phase == SerumPhase::MetabolicCrash && metabolism_.crashUntilTick > 0) {
        if (simTick_ >= metabolism_.crashUntilTick) {
            metabolism_.crashUntilTick = -1;
            metabolism_.phase = SerumPhase::StableJekyll;
            metabolism_.serumLevel = 15.0f;
            PushFeedEvent("inner_voice", "Tremors subsided. Jekyll composure restored.");
        }
    } else if (metabolism_.serumLevel > 14.0f) {
        // Natural metabolic bleed-down over time (faster at Apex Hyde overdrive!)
        const float decayPerSec = (metabolism_.phase == SerumPhase::ApexHyde) ? 0.08f : 0.015f;
        const float nextSerum = std::max(12.0f, metabolism_.serumLevel - decayPerSec * static_cast<float>(dt));
        if (metabolism_.phase == SerumPhase::ApexHyde && nextSerum < 55.0f) {
            metabolism_.serumLevel = 8.0f;
            metabolism_.phase = SerumPhase::MetabolicCrash;
            metabolism_.crashUntilTick = simTick_ + 180; // 3-minute crash spasm
            metabolism_.uvSweatActive = false;
            player_.stress = std::min(1.0f, player_.stress + 0.14f);
            PushFeedEvent("inner_voice", "METABOLIC CRASH — Hyde adrenaline burned out; spasms revert you to Jekyll.");
        } else {
            metabolism_.serumLevel = nextSerum;
        }
    }

    if (metabolism_.phase != SerumPhase::MetabolicCrash) {
        if (metabolism_.serumLevel >= 85.0f || (metabolism_.phase == SerumPhase::ApexHyde && metabolism_.serumLevel >= 55.0f)) {
            metabolism_.phase = SerumPhase::ApexHyde;
        } else if (metabolism_.serumLevel >= 60.0f) {
            metabolism_.phase = SerumPhase::NascentHyde;
        } else if (metabolism_.serumLevel >= 30.0f) {
            metabolism_.phase = SerumPhase::VolatileJekyll;
        } else {
            metabolism_.phase = SerumPhase::StableJekyll;
        }
    }

    const float t = std::clamp(metabolism_.serumLevel / 100.0f, 0.0f, 1.0f);
    metabolism_.bodyMassKg = 72.0f + 46.0f * t;       // 72kg Jekyll -> 118kg Apex Hyde
    metabolism_.skeletalScale = 1.0f + 0.14f * t;     // 1.00x -> 1.14x skeletal expansion
    metabolism_.heartbeatBpm = 70.0f + 145.0f * t;    // 70 BPM -> 215 BPM Crimson Surge
    metabolism_.uvSweatActive = (metabolism_.phase == SerumPhase::ApexHyde);

    // 2. Armed Industrial Traps auto-trigger when a resident steps into hazard zone!
    for (auto& trap : industrialTraps_) {
        if (!trap.armed || trap.triggered) continue;
        for (auto& r : residents_) {
            if (r.state != ResidentState::Alive || r.id == trap.armedBy) continue;
            if (r.pos.Dist2D(trap.pos) < 4.5f) {
                TriggerIndustrialTrap(trap.id);
                break;
            }
        }
    }
}

void HydeWorld::UpdatePrecinctGoapDirector() {
    // Precinct GOAP Posture reacts to Heat, unsolved homicides & Precinct Morale (Spec 03 §5)
    if (police_.precinctMorale < 0.35f) {
        police_.goapPosture = PrecinctPosture::InternalAffairsSanction;
    } else if (police_.heat >= HeatLevel::Lockdown) {
        police_.goapPosture = PrecinctPosture::ContainSector;
    } else if (police_.viralVideos >= 1 || police_.pressPressure > 0.65f) {
        police_.goapPosture = PrecinctPosture::ProtectWitness;
    } else if (police_.heat >= HeatLevel::Incident || police_.unsolvedHomicides >= 1) {
        police_.goapPosture = PrecinctPosture::InvestigateSector;
    } else {
        police_.goapPosture = PrecinctPosture::RoutineBeats;
    }
}

void HydeWorld::NotifyWitnessesOfEvent(const Vec3& eventPos,
                                       const std::string& zoneId,
                                       ActorId actorId,
                                       DisguiseType disguise,
                                       const std::string& eventKind,
                                       const std::string& summary,
                                       float loudnessRadius,
                                       float severity) {
    const ZoneDef* z = GetZone(zoneId);
    float lightFactor = z ? z->baseLight : 0.6f;
    const int32_t hour = HourOf(simTick_);
    if (hour >= 21 || hour < 6) lightFactor *= 0.65f;
    if (weather_ == WeatherType::HeavyFog || weather_ == WeatherType::Storm) lightFactor *= 0.65f;

    for (auto& r : residents_) {
        if (r.state != ResidentState::Alive || r.id == actorId) continue;
        if (std::abs(r.pos.y - eventPos.y) > 3.5f) continue;

        float dist = r.pos.Dist2D(eventPos);
        if (actorId == kPlayerId && player_.hiddenInShadows && dist > 3.0f) continue;
        if (dist > loudnessRadius) continue;

        // Pass V50 Wall-Occlusion Line-of-Sight Invariant: witnesses NEVER visually identify anyone through solid building walls!
        const bool hasLOS = HasLineOfSight2D(r.pos, eventPos);
        if (!hasLOS) {
            if (loudnessRadius <= 12.0f) {
                continue;  // Quiet action behind solid masonry — completely unseen & unheard!
            }
            MemoryEpisode heard;
            heard.id = nextMemoryId_++;
            heard.subjectActorId = kInvalidActor;  // Cannot identify face or culprit through brick wall
            heard.zoneId = zoneId;
            heard.whenTick = simTick_;
            heard.observedDisguise = DisguiseType::CivilianCoat;
            heard.eventKind = "heard_disturbance";
            heard.summary = "Heard loud commotion from behind wall near " + zoneId + " (no visual)";
            heard.confidence = std::clamp(0.32f * std::max(0.2f, 1.0f - (dist / (loudnessRadius + 1.0f))), 0.10f, 0.35f);
            heard.sawFace = false;
            heard.sawCoatOnly = false;
            heard.heardOnly = true;
            heard.occlusionBlocked = true;
            r.memories.push_back(heard);
            if (r.memories.size() > 8) {
                r.memories.erase(r.memories.begin());
            }
            r.needFear = std::min(1.0f, r.needFear + severity * 0.25f);
            continue;
        }

        // Disguise recognition: strangers are fooled more easily; acquaintances/coworkers recognize closer
        float disguisePenalty = 1.0f;
        if (disguise == DisguiseType::HoodedRaincoat) disguisePenalty = 0.50f;
        else if (disguise == DisguiseType::DeliveryJacket || disguise == DisguiseType::HiVisConstruction) {
            disguisePenalty = r.isNamed ? 0.72f : 0.45f;
        } else if (disguise == DisguiseType::NightPorterJacket && r.stringId == "ruth_okonkwo") {
            disguisePenalty = 1.25f;  // Ruth knows her own spare coat is missing!
        }

        float distFactor = std::max(0.15f, 1.0f - (dist / (loudnessRadius + 1.0f)));
        float confidence = std::clamp(distFactor * lightFactor * r.faceAccuracy * disguisePenalty, 0.12f, 0.98f);
        const bool sawFace = (confidence >= 0.62f && disguise != DisguiseType::HoodedRaincoat);

        // Promote background pedestrian to active witness memory (explicitly fallible: coat-only vs face!)
        MemoryEpisode mem;
        mem.id = nextMemoryId_++;
        mem.subjectActorId = sawFace ? actorId : (confidence > 0.42f ? actorId : kInvalidActor);
        mem.zoneId = zoneId;
        mem.whenTick = simTick_;
        mem.observedDisguise = disguise;
        mem.eventKind = eventKind;
        mem.summary = sawFace
                          ? (summary + " (" + DisguiseName(disguise) + " · clear face ID)")
                          : (summary + " (saw " + DisguiseName(disguise) + " — face obscured)");
        mem.confidence = confidence;
        mem.sawFace = sawFace;
        mem.sawCoatOnly = !sawFace;
        mem.heardOnly = false;
        mem.occlusionBlocked = false;
        r.memories.push_back(mem);
        // 8-Slot Episodic Memory Ring Buffer (Spec 03 §5)
        if (r.memories.size() > 8) {
            r.memories.erase(r.memories.begin());
        }

        if (actorId == kPlayerId) {
            r.suspicionOfPlayer = std::clamp(r.suspicionOfPlayer + severity * confidence, 0.0f, 1.0f);
        }
        r.needFear = std::min(1.0f, r.needFear + severity * 0.55f);
        r.lastReactionTick = simTick_;

        // Pick one of the 8 canonical GDD Witness Reactions based on traits
        WitnessReaction react = WitnessReaction::Flee;
        if (r.isPolice || r.duty > 0.78f) {
            react = WitnessReaction::Report;
        } else if (r.stringId == "gail_whitcombe" || r.stringId == "priya_anand" || (r.group == "corliss_college" && rng_.Chance(0.28f))) {
            react = WitnessReaction::FilmIt;
        } else if (r.greed > 0.72f && severity >= 0.7f) {
            react = WitnessReaction::Blackmail;
        } else if (r.bravery > 0.75f && dist < 8.0f) {
            react = WitnessReaction::Confront;
        } else if (r.gossip > 0.72f) {
            react = WitnessReaction::Gossip;
        } else if (r.nervousness > 0.65f) {
            react = WitnessReaction::Scream;
        } else if (confidence < 0.30f) {
            react = WitnessReaction::FreezeAndForget;
        }
        r.lastReaction = react;

        // Execute reaction consequences
        switch (react) {
            case WitnessReaction::Scream:
                PushFeedEvent("witness", r.name + " SCREAMED! Nearby eyes turned toward " + zoneId + ".");
                break;
            case WitnessReaction::Flee:
                PushFeedEvent("witness", r.name + " fled the scene in panic.");
                break;
            case WitnessReaction::Report:
                PushFeedEvent("police", r.name + " reported what they saw to Ashgrove Precinct!");
                police_.heat = std::max(police_.heat, HeatLevel::Investigation);
                if (actorId == kPlayerId && confidence > 0.55f) {
                    police_.suspectScores[kPlayerId] += 0.45f * confidence;
                    police_.dolanSuspicionOfPlayer = std::min(1.0f, police_.dolanSuspicionOfPlayer + 0.35f * confidence);
                }
                break;
            case WitnessReaction::Confront:
                PushFeedEvent("witness", r.name + " confronted the culprit directly!");
                if (actorId == kPlayerId) {
                    player_.stress = std::min(1.0f, player_.stress + 0.15f);
                }
                break;
            case WitnessReaction::Gossip:
                PostCampusGossip("@redhook_whisper", "Word from " + zoneId + ": " + r.name + " swears they saw " + summary, false);
                break;
            case WitnessReaction::Blackmail:
                PushFeedEvent("witness", r.name + " saw everything — and quietly texted a blackmail demand.");
                break;
            case WitnessReaction::FreezeAndForget:
                PushFeedEvent("witness", r.name + " froze in shock; their memory is already muddled.");
                break;
            case WitnessReaction::FilmIt: {
                EvidenceRecord vid;
                vid.kind = EvidenceKind::PhoneVideo;
                vid.chainRole = ChainRole::Opportunity;
                vid.zoneId = zoneId;
                vid.pos = r.pos;
                vid.sourceActorId = actorId;
                vid.createdTick = simTick_;
                vid.summary = "Viral phone clip filmed by " + r.name;
                vid.forensicDetail = "Handheld footage from " + zoneId + " showing " + DisguiseName(disguise) + ".";
                AddEvidence(vid);
                police_.viralVideos++;
                police_.pressPressure = std::min(1.0f, police_.pressPressure + 0.30f);
                if (severity >= 0.8f) {
                    police_.heat = std::max(police_.heat, HeatLevel::TaskForce);
                }
                PostCampusGossip(r.name, "[VIDEO] Caught on camera in " + zoneId + "! #Redhook", true);
                PushFeedEvent("press", r.name + " filmed it on their phone! Clip is going viral.");
                break;
            }
            case WitnessReaction::None:
                break;
        }
    }
}

void HydeWorld::PropagateRumours(int32_t dt) {
    (void)dt;
    // Residents with memories in the same zone spread distorted rumours across social edges
    for (auto& speaker : residents_) {
        if (speaker.state != ResidentState::Alive || speaker.memories.empty()) continue;
        if (speaker.gossip < 0.45f) continue;

        const MemoryEpisode& srcMem = speaker.memories.back();
        if (srcMem.rumourHops >= 3) continue;

        for (auto& listener : residents_) {
            if (listener.id == speaker.id || listener.state != ResidentState::Alive) continue;
            if (listener.currentZoneId != speaker.currentZoneId) continue;
            if (speaker.pos.Dist2D(listener.pos) > 10.0f) continue;
            if (!rng_.Chance(speaker.gossip * 0.35f)) continue;

            // Avoid duplicating exact same memory
            bool alreadyHas = false;
            for (const auto& lm : listener.memories) {
                if (lm.eventKind == srcMem.eventKind && lm.zoneId == srcMem.zoneId &&
                    std::abs(lm.whenTick - srcMem.whenTick) < 1800) {
                    alreadyHas = true;
                    break;
                }
            }
            if (alreadyHas) continue;

            MemoryEpisode hop = srcMem;
            hop.id = nextMemoryId_++;
            hop.rumourHops = srcMem.rumourHops + 1;
            hop.confidence = std::max(0.15f, srcMem.confidence * 0.72f);
            hop.distorted = true;
            hop.summary = "Heard from " + speaker.name + ": " + srcMem.summary + " (details exaggerated)";
            listener.memories.push_back(hop);
            if (hop.subjectActorId == kPlayerId) {
                listener.suspicionOfPlayer = std::min(1.0f, listener.suspicionOfPlayer + 0.10f * hop.confidence);
            }
            break;  // One hop per resident per 15-min bucket
        }
    }
}

bool HydeWorld::IsCircuitBlackedOut(int32_t circuitId) const {
    auto it = circuitRestoreTick_.find(circuitId);
    return it != circuitRestoreTick_.end() && it->second > 0 && simTick_ < it->second;
}

DistrictWorldState HydeWorld::GetDistrictState(DistrictId district) const {
    for (const auto& ds : districtStates_) {
        if (ds.district == district) return ds;
    }
    DistrictWorldState fallback;
    fallback.district = district;
    return fallback;
}

void HydeWorld::SpawnMemorialForVictim(const Resident& victim) {
    for (const auto& existing : memorials_) {
        if (existing.victimActorId == victim.id) return;
    }
    MemorialShrine m;
    m.id = nextMemorialId_++;
    m.victimActorId = victim.id;
    m.victimName = victim.name;
    m.zoneId = victim.currentZoneId;
    m.pos = victim.pos;
    m.createdTick = simTick_;
    m.candleCount = 5;
    memorials_.push_back(std::move(m));
    PushFeedEvent("world", "Bystanders left flowers and candles at a sidewalk memorial for " + victim.name + ".");
}

void HydeWorld::UpdateDistrictWorldStates() {
    districtStates_.clear();
    const DistrictId allDistricts[6] = {
        DistrictId::CorlissCollege,
        DistrictId::AshgroveHeights,
        DistrictId::RavenhillPark,
        DistrictId::DowntownTowers,
        DistrictId::WaterfrontCuttersRow,
        DistrictId::SubwayUnderground
    };
    for (DistrictId d : allDistricts) {
        DistrictWorldState st;
        st.district = d;
        float fearSum = 0.0f;
        int32_t zCount = 0;
        for (const auto& z : zones_) {
            if (z.district != d) continue;
            fearSum += z.fearLevel;
            zCount++;
            if (z.powerCircuitId > 0 && IsCircuitBlackedOut(z.powerCircuitId)) {
                st.powerOutageActive = true;
            }
        }
        st.avgFear = (zCount > 0) ? (fearSum / static_cast<float>(zCount)) : 0.0f;
        for (const auto& m : memorials_) {
            if (const ZoneDef* mz = GetZone(m.zoneId)) {
                if (mz->district == d) st.memorialCount++;
            }
        }
        st.businessesShuttered = (st.avgFear > 0.65f);
        st.vigilantePatrolActive = (police_.unsolvedHomicides >= 2 && static_cast<int>(police_.heat) <= 2 && st.avgFear > 0.30f);
        districtStates_.push_back(st);
    }
}

}  // namespace hyde
