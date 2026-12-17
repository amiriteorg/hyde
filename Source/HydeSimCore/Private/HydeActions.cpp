#include "HydeWorld.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace hyde {

Vec3 HydeWorld::ResolveCollision2D(const Vec3& desiredPos, float radius) const {
    Vec3 p = desiredPos;
    p.x = std::clamp(p.x, -54.0f, 54.0f);
    p.z = std::clamp(p.z, -52.0f, 95.0f);
    // Underground subway and rooftops pass freely above/below street-level building envelopes
    if (p.y < -1.5f) return p;

    for (const auto& c : colliders_) {
        if (p.y >= c.maxY) continue;
        float minX = c.minX - radius;
        float maxX = c.maxX + radius;
        float minZ = c.minZ - radius;
        float maxZ = c.maxZ + radius;
        if (p.x > minX && p.x < maxX && p.z > minZ && p.z < maxZ) {
            float dLeft = p.x - minX;
            float dRight = maxX - p.x;
            float dTop = p.z - minZ;
            float dBot = maxZ - p.z;
            float m = std::min({dLeft, dRight, dTop, dBot});
            if (m == dLeft) p.x = minX;
            else if (m == dRight) p.x = maxX;
            else if (m == dTop) p.z = minZ;
            else p.z = maxZ;
        }
    }
    return p;
}

bool HydeWorld::HasLineOfSight2D(const Vec3& fromPos, const Vec3& toPos) const {
    // Underground subway and rooftops pass above/below street-level solid masonry envelopes
    if (fromPos.y < -1.5f && toPos.y < -1.5f) return true;
    const float dx = toPos.x - fromPos.x;
    const float dz = toPos.z - fromPos.z;
    if (dx * dx + dz * dz < 1e-4f) return true;

    const float minY = std::min(fromPos.y, toPos.y);
    for (const auto& c : colliders_) {
        if (minY >= c.maxY) continue;
        // Shrink AABB slightly so a person standing flush on a curb against a wall isn't self-occluded
        const float bMinX = c.minX + 0.08f;
        const float bMaxX = c.maxX - 0.08f;
        const float bMinZ = c.minZ + 0.08f;
        const float bMaxZ = c.maxZ - 0.08f;
        if (bMinX >= bMaxX || bMinZ >= bMaxZ) continue;

        float tMin = 0.0f;
        float tMax = 1.0f;

        auto clipAxis = [&](float origin, float delta, float lo, float hi) -> bool {
            if (std::abs(delta) < 1e-6f) {
                return (origin >= lo && origin <= hi);
            }
            float t1 = (lo - origin) / delta;
            float t2 = (hi - origin) / delta;
            if (t1 > t2) std::swap(t1, t2);
            tMin = std::max(tMin, t1);
            tMax = std::min(tMax, t2);
            return tMin <= tMax;
        };

        if (clipAxis(fromPos.x, dx, bMinX, bMaxX) && clipAxis(fromPos.z, dz, bMinZ, bMaxZ)) {
            if (tMax > 0.01f && tMin < 0.99f) {
                return false;  // Solid building collider blocks visual line-of-sight!
            }
        }
    }
    return true;
}

void HydeWorld::SetPlayerPose(const Vec3& pos, float yawRad) {
    Vec3 prev = player_.pos;
    player_.pos = pos;
    player_.yawRad = yawRad;
    player_.currentZoneId = FindZoneAt(pos);
    if (prev.Dist2D(pos) > 0.3f && player_.hiddenInShadows) {
        player_.hiddenInShadows = false;
    }

    // Dragged body follows player
    if (player_.draggingBodyId != kInvalidActor) {
        if (Resident* body = FindResidentMutable(player_.draggingBodyId)) {
            body->pos = {pos.x - std::sin(yawRad) * 1.1f, pos.y, pos.z - std::cos(yawRad) * 1.1f};
            body->currentZoneId = player_.currentZoneId;
        }
    }

    // Stepping in blood stamps decaying shoe footprints!
    if (player_.bloodyShoeStepsRemaining > 0 && prev.Dist2D(pos) >= 1.8f) {
        player_.bloodyShoeStepsRemaining--;
        EvidenceRecord fp;
        fp.kind = EvidenceKind::Footprint;
        fp.chainRole = ChainRole::Opportunity;
        fp.spatter = SpatterPattern::BloodFootprint;
        fp.zoneId = player_.currentZoneId;
        fp.pos = pos;
        const ZoneDef* z = GetZone(player_.currentZoneId);
        fp.isIndoor = z ? z->isIndoor : false;
        fp.sourceActorId = kPlayerId;
        fp.createdTick = simTick_;
        fp.nakedEyeVisibility = 0.85f;
        fp.luminolVisibility = 0.95f;
        fp.bootWeightKg = metabolism_.bodyMassKg;
        fp.summary = "Bloody shoe footprint";
        fp.forensicDetail = (metabolism_.bodyMassKg >= 100.0f)
            ? "Deep heavy boot impression (~118 kg mass shift — abnormal predatory stride)."
            : "Tread pattern matches size 10 boot (~72 kg normal gait) stepping away from crime scene.";
        AddEvidence(fp);
    }
}

void HydeWorld::SetPlayerSneaking(bool sneaking) { player_.sneaking = sneaking; }
void HydeWorld::SetPlayerFlashlight(bool on) { player_.flashlightOn = on; }
void HydeWorld::SetPlayerFocusMode(bool on) { player_.focusMode = on; }

ActionResult HydeWorld::ToggleHideInShadows() {
    if (player_.drivingVehicleId != kInvalidVehicle) {
        return {false, "Exit the vehicle before hiding.", "", kInvalidEvidence, 0};
    }
    player_.hiddenInShadows = !player_.hiddenInShadows;
    if (player_.hiddenInShadows) {
        player_.sneaking = true;
        player_.flashlightOn = false;
        RecordAction("hide_shadows", 1);
        return {true, "Slipped into deep shadow. Witnesses and patrols can't spot you beyond 3 m.", "", kInvalidEvidence, 0};
    }
    RecordAction("hide_shadows", 0);
    return {true, "Stepped back out into the open.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::ThrowDistraction(const Vec3& targetPos) {
    Resident* closest = nullptr;
    float bestDist = 18.0f;
    for (auto& r : residents_) {
        if (r.state != ResidentState::Alive) continue;
        if (std::abs(r.pos.y - targetPos.y) > 2.5f) continue;
        float d = r.pos.Dist2D(targetPos);
        if (d < bestDist) {
            bestDist = d;
            closest = &r;
        }
    }
    RecordAction("distract", closest ? closest->id : -1);
    if (!closest) {
        return {true, "Coin clattered on wet asphalt — nobody close enough to hear.", "", kInvalidEvidence, 0};
    }
    closest->investigatingDistraction = true;
    closest->distractionTarget = targetPos;
    closest->distractionEndTick = simTick_ + 900;  // 15 sim-minutes investigating
    PushFeedEvent("world", closest->name + " heard a metallic clink and walked over to investigate.");
    return {true, "Distracted " + closest->name + " — lured toward the clink!", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::PhotographNearby() {
    player_.photosTaken++;
    // Photograph nearest uncollected evidence OR nearest named resident (logging routine / scene photo!)
    for (auto& ev : evidence_) {
        if (ev.pos.Dist3D(player_.pos) < 8.5f && (ev.nakedEyeVisibility > 0.1f || ev.discoveredByPlayer)) {
            ev.discoveredByPlayer = true;
            ev.collectedByPlayer = true;
            PinEvidenceToCorkboard(ev.id);
            RecordAction("photo_evidence", ev.id);
            return {true, "Photographed & pinned to board: " + ev.summary, "", ev.id, 0};
        }
    }
    for (auto& r : residents_) {
        if (r.state == ResidentState::Alive && r.isNamed && r.pos.Dist2D(player_.pos) < 12.0f) {
            r.scheduleLearnedByPlayer = true;
            PinPersonToCorkboard(r.id);
            RecordAction("photo_resident", r.id);
            return {true, "Photographed " + r.name + " (" + r.currentActivity + ") — logged to Journal/Board.", "", kInvalidEvidence, 0};
        }
    }
    RecordAction("photo_vista");
    return {true, "Captured Redhook photograph (" + ZoneDisplayName(player_.currentZoneId) + ").", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::EnterVehicle(VehicleId vehicleId) {
    if (player_.drivingVehicleId != kInvalidVehicle) {
        return {false, "Already inside a vehicle.", "", kInvalidEvidence, 0};
    }
    for (auto& v : vehicles_) {
        if (v.id == vehicleId) {
            v.occupiedByPlayer = true;
            v.isTrafficAI = false;
            player_.drivingVehicleId = v.id;
            player_.hiddenInShadows = false;
            player_.draggingBodyId = kInvalidActor;
            SetPlayerPose(v.pos, v.yawRad);
            RecordAction("enter_vehicle", vehicleId);
            if (v.isPolice && config_.role == Role::Killer) {
                v.apbFlagged = true;
                police_.heat = std::max(police_.heat, HeatLevel::TaskForce);
                PushFeedEvent("police", "APB: Someone just hijacked " + v.name + "!");
            }
            return {true, "Driving " + v.name + ". Use stick to steer, A/Exit to step out.", "", kInvalidEvidence, 0};
        }
    }
    return {false, "Vehicle not found.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::ExitVehicle() {
    if (player_.drivingVehicleId == kInvalidVehicle) {
        return {false, "Not in a vehicle.", "", kInvalidEvidence, 0};
    }
    VehicleId vid = player_.drivingVehicleId;
    for (auto& v : vehicles_) {
        if (v.id == vid) {
            v.occupiedByPlayer = false;
            v.speed = 0.0f;
            Vec3 exitPos = ResolveCollision2D({v.pos.x + 2.2f, v.pos.y, v.pos.z}, 0.55f);
            player_.drivingVehicleId = kInvalidVehicle;
            SetPlayerPose(exitPos, v.yawRad);
            RecordAction("exit_vehicle", vid);
            return {true, "Stepped out of " + v.name + ".", "", kInvalidEvidence, 0};
        }
    }
    player_.drivingVehicleId = kInvalidVehicle;
    return {true, "Exited vehicle.", "", kInvalidEvidence, 0};
}

void HydeWorld::UpdateDrivingVehicle(float throttle, float steer, float dtSeconds) {
    if (player_.drivingVehicleId == kInvalidVehicle) return;
    for (auto& v : vehicles_) {
        if (v.id != player_.drivingVehicleId) continue;
        // Arcade-grounded GTA handling
        float accel = throttle * 16.0f;
        if (std::abs(throttle) < 0.05f) {
            v.speed *= std::max(0.0f, 1.0f - dtSeconds * 3.8f);
        } else {
            v.speed = std::clamp(v.speed + accel * dtSeconds, -8.0f, 19.0f);
        }
        if (std::abs(v.speed) > 0.35f) {
            float dirSign = (v.speed >= 0.0f) ? 1.0f : -1.0f;
            v.yawRad -= steer * 2.1f * dtSeconds * dirSign;
        }
        Vec3 desired = {
            v.pos.x + std::sin(v.yawRad) * v.speed * dtSeconds,
            0.0f,
            v.pos.z + std::cos(v.yawRad) * v.speed * dtSeconds
        };
        Vec3 resolved = ResolveCollision2D(desired, 1.45f);
        // Damp speed on wall bump
        if (resolved.Dist2D(desired) > 0.05f) v.speed *= 0.25f;
        v.pos = resolved;
        player_.pos = v.pos;
        player_.yawRad = v.yawRad;
        player_.currentZoneId = FindZoneAt(v.pos);

        // If carrying a body in the trunk, keep its coordinates synced to the vehicle!
        if (v.trunkBodyId != kInvalidActor) {
            if (Resident* tb = FindResidentMutable(v.trunkBodyId)) {
                tb->pos = v.pos;
                tb->currentZoneId = player_.currentZoneId;
            }
        }

        // Systemic GTA Hit-and-Run Physics: driving fast into a pedestrian has real forensic & legal consequences!
        if (std::abs(v.speed) > 4.8f) {
            for (auto& r : residents_) {
                if (r.state != ResidentState::Alive || std::abs(r.pos.y - v.pos.y) > 2.0f) continue;
                if (r.pos.Dist2D(v.pos) < 1.95f) {
                    v.hasBloodyFender = true;
                    v.apbFlagged = true;
                    v.speed *= 0.35f;
                    ExecuteResidentKill(kPlayerId, r.id, WeaponTag::Blunt, false, true);
                    EvidenceRecord chip;
                    chip.kind = EvidenceKind::DroppedItem;
                    chip.chainRole = ChainRole::Means;
                    chip.weaponTag = WeaponTag::Blunt;
                    chip.zoneId = player_.currentZoneId;
                    chip.pos = r.pos;
                    chip.sourceActorId = kPlayerId;
                    chip.victimActorId = r.id;
                    chip.createdTick = simTick_;
                    chip.summary = "Bumper paint chips & headlight shards (" + v.name + ")";
                    chip.forensicDetail = "High-speed vehicular strike; cracked headlamp glass matches " + v.name + ".";
                    AddEvidence(chip);
                    NotifyWitnessesOfEvent(r.pos, player_.currentZoneId, kPlayerId, player_.disguise,
                                           "crime", "Hit-and-run by " + v.name + " striking " + r.name, 26.0f, 0.95f);
                    police_.heat = std::max(police_.heat, HeatLevel::TaskForce);
                    PublishLedgerArticle(
                        "HIT-AND-RUN ON " + ZoneDisplayName(player_.currentZoneId),
                        "Witnesses saw " + v.name + " strike " + r.name + " and speed away. Ashgrove PD issued a city-wide APB.",
                        0.28f);
                    RecordAction("hit_and_run", v.id, r.id);
                    break;
                }
            }
        }
        break;
    }
}

ActionResult HydeWorld::StashBodyInVehicle(VehicleId vehicleId) {
    if (player_.draggingBodyId == kInvalidActor) {
        return {false, "Drag a body first to stash it in a trunk.", "", kInvalidEvidence, 0};
    }
    for (auto& v : vehicles_) {
        if (v.id != vehicleId) continue;
        if (v.trunkBodyId != kInvalidActor) {
            return {false, v.name + "'s trunk is already full.", "", kInvalidEvidence, 0};
        }
        Resident* body = FindResidentMutable(player_.draggingBodyId);
        if (!body) return {false, "Body not found.", "", kInvalidEvidence, 0};
        v.trunkBodyId = body->id;
        body->state = ResidentState::HiddenInContainer;
        body->pos = v.pos;
        player_.draggingBodyId = kInvalidActor;

        // Trunk liner absorbs microscopic blood fibres (forensic consequence!)
        EvidenceRecord fib;
        fib.kind = EvidenceKind::Fibre;
        fib.chainRole = ChainRole::Means;
        fib.zoneId = player_.currentZoneId;
        fib.pos = v.pos;
        fib.sourceActorId = kPlayerId;
        fib.victimActorId = body->id;
        fib.createdTick = simTick_;
        fib.nakedEyeVisibility = 0.15f;
        fib.luminolVisibility = 0.96f;
        fib.uvVisible = true;
        fib.summary = "Trunk carpet blood fibres (" + v.name + ")";
        fib.forensicDetail = "Transfer blood & wool carpet fibres from hauling " + body->name + " in " + v.name + ".";
        EvidenceId evId = AddEvidence(fib);

        NotifyWitnessesOfEvent(v.pos, player_.currentZoneId, kPlayerId, player_.disguise,
                               "carrying_body", "Loaded a body into the trunk of " + v.name, 14.0f, 0.85f);
        RecordAction("stash_trunk", v.id, body->id);
        PushFeedEvent("world", "Stashed " + body->name + " in " + v.name + "'s trunk. Drive to piers or pour pit to dispose.");
        return {true, "Loaded " + body->name + " into " + v.name + "'s trunk.", "Drive carefully. One broken taillight and you're done.", evId, 0};
    }
    return {false, "Vehicle not found.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::DumpVehicleTrunk(VehicleId vehicleId) {
    for (auto& v : vehicles_) {
        if (v.id != vehicleId) continue;
        if (v.trunkBodyId == kInvalidActor) {
            return {false, v.name + "'s trunk is empty.", "", kInvalidEvidence, 0};
        }
        Resident* body = FindResidentMutable(v.trunkBodyId);
        v.trunkBodyId = kInvalidActor;
        if (!body) return {false, "Trunk body missing.", "", kInvalidEvidence, 0};

        const std::string zone = FindZoneAt(v.pos);
        const bool atWater = (zone == "waterfront_piers" || v.pos.z > 70.0f);
        const bool atPour = (zone == "construction_tower");
        if (atWater) {
            body->state = ResidentState::Disposed;
            body->disposedInRiver = true;
            body->riverReturnTick = simTick_ + 72 * kSecondsPerHour;
            RecordAction("dump_trunk_river", v.id, body->id);
            PushFeedEvent("world", "Rolled " + body->name + " from " + v.name + " into the dark Redhook River.");
            return {true, "Dumped " + body->name + " into Redhook River from " + v.name + ".", "The tide remembers.", kInvalidEvidence, 0};
        }
        if (atPour) {
            body->state = ResidentState::Disposed;
            body->disposedInRiver = false;
            RecordAction("dump_trunk_concrete", v.id, body->id);
            PushFeedEvent("world", "Dumped " + body->name + " into the wet concrete pour pit.");
            return {true, "Sealed " + body->name + " in wet concrete.", "Gone until they demolish the tower.", kInvalidEvidence, 0};
        }
        // Dumped on regular street -> body is exposed!
        body->state = ResidentState::Dead;
        body->pos = ResolveCollision2D({v.pos.x - 2.0f, v.pos.y, v.pos.z}, 0.5f);
        body->currentZoneId = zone;
        RecordAction("dump_trunk_street", v.id, body->id);
        return {true, "Dumped " + body->name + " out of " + v.name + " onto " + ZoneDisplayName(zone) + ".", "", kInvalidEvidence, 0};
    }
    return {false, "Vehicle not found.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::BribeResident(ActorId residentId) {
    Resident* r = FindResidentMutable(residentId);
    if (!r || r->state != ResidentState::Alive) {
        return {false, "No living resident to bribe.", "", kInvalidEvidence, 0};
    }
    const int32_t cost = 40;
    if (player_.cash < cost) {
        return {false, "Need $40 cash to offer a bribe (you have $" + std::to_string(player_.cash) + ").", "", kInvalidEvidence, 0};
    }
    if (r->isPolice || r->greed < 0.35f) {
        r->suspicionOfPlayer = std::min(1.0f, r->suspicionOfPlayer + 0.45f);
        police_.heat = std::max(police_.heat, HeatLevel::Investigation);
        RecordAction("bribe_failed", residentId);
        PushFeedEvent("witness", r->name + " rejected your $40 bribe and alerted Ashgrove Precinct!");
        return {false, r->name + " refused your bribe and called it in!", "Wrong person to buy.", kInvalidEvidence, 1};
    }
    player_.cash -= cost;
    r->suspicionOfPlayer = 0.0f;
    r->memories.clear();
    r->grudgeAgainstPlayer = std::max(0.0f, r->grudgeAgainstPlayer - 0.3f);
    RecordAction("bribe_success", residentId, cost);
    PushFeedEvent("world", "Paid " + r->name + " $40 to forget what they saw.");
    return {true, r->name + " pocketed $40 and looked the other way. Witness memories cleared.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::IntimidateResident(ActorId residentId) {
    Resident* r = FindResidentMutable(residentId);
    if (!r || r->state != ResidentState::Alive) {
        return {false, "No living resident to intimidate.", "", kInvalidEvidence, 0};
    }
    if (r->isPolice || r->bravery >= 0.65f) {
        r->suspicionOfPlayer = std::min(1.0f, r->suspicionOfPlayer + 0.50f);
        police_.heat = std::max(police_.heat, HeatLevel::Incident);
        RecordAction("intimidate_backfired", residentId);
        PushFeedEvent("witness", r->name + " didn't flinch — reported your threat to police!");
        return {false, r->name + " stood their ground and called Ashgrove PD!", "", kInvalidEvidence, 1};
    }
    r->needFear = std::min(1.0f, r->needFear + 0.75f);
    r->grudgeAgainstPlayer = std::min(1.0f, r->grudgeAgainstPlayer + 0.55f);
    r->suspicionOfPlayer = std::max(0.0f, r->suspicionOfPlayer - 0.35f);
    r->composure = std::max(0.15f, r->composure - 0.45f);
    r->lastReaction = WitnessReaction::FreezeAndForget;
    if (auto* z = const_cast<ZoneDef*>(GetZone(r->currentZoneId))) {
        z->fearLevel = std::min(1.0f, z->fearLevel + 0.25f);
    }
    RecordAction("intimidate_success", residentId);
    PushFeedEvent("world", "Intimidated " + r->name + " into silence — fear rises across " + ZoneDisplayName(r->currentZoneId) + ".");
    return {true, r->name + " backed down in terror and swore to stay silent. (District fear rose.)", "Fear keeps tongues quiet — until Dolan leans harder than you did.", kInvalidEvidence, 0};
}

ActionResult HydeWorld::CallFakePoliceTip(const std::string& diversionZoneId) {
    const ZoneDef* z = GetZone(diversionZoneId);
    if (!z) return {false, "Unknown Redhook district for diversion.", "", kInvalidEvidence, 0};
    activeTipDiversionZone_ = diversionZoneId;
    activeTipUntilTick_ = simTick_ + 1800;  // 30 sim-minutes police diversion
    fakeTipsCalled_++;

    // Immediately redirect non-Dolan police officers toward the diversion zone!
    int32_t diverted = 0;
    for (auto& r : residents_) {
        if (r.state == ResidentState::Alive && r.isPolice && r.stringId != "det_frank_dolan") {
            r.investigatingDistraction = true;
            r.distractionTarget = z->anchorPos;
            r.distractionEndTick = activeTipUntilTick_;
            diverted++;
        }
    }
    // Consequence: burner cell-tower ping trace & Dolan notices repeated hoaxes!
    EvidenceRecord ping;
    ping.kind = EvidenceKind::Document;
    ping.chainRole = ChainRole::Opportunity;
    ping.zoneId = player_.currentZoneId;
    ping.pos = player_.pos;
    ping.sourceActorId = kPlayerId;
    ping.createdTick = simTick_;
    ping.nakedEyeVisibility = 0.0f;
    ping.summary = "Burner 911 cell-tower ping (" + ZoneDisplayName(player_.currentZoneId) + ")";
    ping.forensicDetail = "Anonymous disturbance call diverting patrols to " + z->name + " originated from this sector.";
    EvidenceId evId = AddEvidence(ping);

    if (fakeTipsCalled_ >= 2) {
        police_.dolanSuspicionOfPlayer = std::min(1.0f, police_.dolanSuspicionOfPlayer + 0.18f);
    }
    RecordAction("fake_tip", diverted, fakeTipsCalled_, diversionZoneId);
    PushFeedEvent("police", "Dispatch diverted " + std::to_string(diverted) + " patrol officers toward " + z->name + " on an anonymous call.");
    return {true, "Diverted " + std::to_string(diverted) + " patrol units to " + z->name + " for 30 min.", "Watch the cell-tower ping if you pull this twice.", evId, 0};
}

ActionResult HydeWorld::BuyLocalSupply(const std::string& itemKind) {
    const auto st = GetDistrictState(GetZone(player_.currentZoneId) ? GetZone(player_.currentZoneId)->district : DistrictId::WaterfrontCuttersRow);
    if (st.businessesShuttered) {
        return {false, "Shuttered early — fear is too high in this district tonight.", "", kInvalidEvidence, 0};
    }
    if (itemKind == "coffee") {
        if (player_.cash < 5) return {false, "Need $5 for coffee at Sal's Diner.", "", kInvalidEvidence, 0};
        player_.cash -= 5;
        player_.stress = std::max(0.0f, player_.stress - 0.25f);
        RecordAction("buy_coffee", 5);
        PushFeedEvent("world", "Bought hot black coffee at Sal's Diner (-$5). Nerves steadied.");
        return {true, "Hot coffee at Sal's Diner (-$5). Stress lowered and you blended with night regulars.", "", kInvalidEvidence, 0};
    }
    if (player_.cash < 15) return {false, "Need $15 cash for supplies at Kowalski's Corner Store.", "", kInvalidEvidence, 0};
    player_.cash -= 15;
    if (itemKind == "gloves") {
        player_.wearingGloves = true;
    }
    // Consequence: buying murder-adjacent supplies creates a real Receipt evidence trace!
    EvidenceRecord rcpt;
    rcpt.kind = EvidenceKind::Receipt;
    rcpt.chainRole = ChainRole::Means;
    rcpt.zoneId = player_.currentZoneId;
    rcpt.pos = player_.pos;
    rcpt.sourceActorId = kPlayerId;
    rcpt.createdTick = simTick_;
    rcpt.summary = "Cash register receipt: " + itemKind + " ($15)";
    rcpt.forensicDetail = "Timestamped cash purchase of " + itemKind + " at " + ZoneDisplayName(player_.currentZoneId) + ".";
    EvidenceId evId = AddEvidence(rcpt);
    RecordAction("buy_supply", 15, evId, itemKind);
    PushFeedEvent("world", "Bought " + itemKind + " for $15. Clerk printed a timestamped receipt.");
    return {true, "Purchased " + itemKind + " (-$15). Careful — the clerk & receipt log remain.", "", evId, 0};
}

ActionResult HydeWorld::PayRespectsAtMemorial(int32_t memorialId) {
    for (auto& m : memorials_) {
        if (m.id != memorialId) continue;
        m.candleCount++;
        player_.stress = std::max(0.0f, player_.stress - 0.12f);
        // Consequence: killers lingering at their own victim's memorial draw Dolan's obsessive hunch!
        if (const Resident* v = FindResident(m.victimActorId)) {
            if (v->killedBy == kPlayerId && police_.dolanSuspicionOfPlayer > 0.15f) {
                police_.dolanSuspicionOfPlayer = std::min(1.0f, police_.dolanSuspicionOfPlayer + 0.16f);
                PushFeedEvent("police", "Det. Frank Dolan noticed you lingering at " + m.victimName + "'s memorial.");
            }
        }
        RecordAction("pay_respects", memorialId);
        return {true, "Lit a candle at " + m.victimName + "'s sidewalk memorial.", "Everyone mourns differently. Don't stay too long.", kInvalidEvidence, 0};
    }
    return {false, "Memorial not found.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::ForceLockLoud(PropId propId) {
    WorldProp* p = FindPropMutable(propId);
    if (!p || !p->isLocked) return {false, "Nothing locked here to force.", "", kInvalidEvidence, 0};
    p->isLocked = false;
    EvidenceRecord tm;
    tm.kind = EvidenceKind::ToolMark;
    tm.chainRole = ChainRole::Means;
    tm.zoneId = p->zoneId;
    tm.pos = p->pos;
    tm.sourceActorId = kPlayerId;
    tm.createdTick = simTick_;
    tm.summary = "Smashed lock & pry marks (" + p->name + ")";
    tm.forensicDetail = "Violent forced entry; bent latch plate visible to naked eye.";
    EvidenceId evId = AddEvidence(tm);
    NotifyWitnessesOfEvent(p->pos, p->zoneId, kPlayerId, player_.disguise,
                           "trespass", "Loud metallic snap forcing " + p->name, 19.0f, 0.72f);
    RecordAction("force_lock", propId);
    return {true, "Forced " + p->name + " open! (Loud — nearby witnesses heard the snap.)", "", evId, 0};
}

EvidenceId HydeWorld::AddEvidence(const EvidenceRecord& rec) {
    EvidenceRecord copy = rec;
    copy.id = nextEvidenceId_++;
    evidence_.push_back(std::move(copy));
    return evidence_.back().id;
}

void HydeWorld::PushFeedEvent(const std::string& category, const std::string& text) {
    eventLog_.push_back({simTick_, category, text});
    if (eventLog_.size() > 250) {
        eventLog_.erase(eventLog_.begin());
    }
}

void HydeWorld::RecordAction(const std::string& action, int32_t argA, int32_t argB, const std::string& textArg) {
    actionLog_.push_back({simTick_, action, argA, argB, textArg});
}

void HydeWorld::PublishLedgerArticle(const std::string& headline, const std::string& body, float pressureDelta) {
    pressFeed_.push_back({simTick_, headline, body, pressureDelta});
    police_.pressPressure = std::clamp(police_.pressPressure + pressureDelta, 0.0f, 1.0f);
    PushFeedEvent("press", "THE REDHOOK LEDGER: " + headline);
}

void HydeWorld::PostCampusGossip(const std::string& author, const std::string& text, bool viralVideo) {
    gossipFeed_.push_back({simTick_, author, text, viralVideo});
}

bool HydeWorld::CheckKillerCodeViolation(ActorId victimId, const std::string& zoneId, int32_t witnessesAlerted) {
    if (config_.role != Role::Killer || config_.killerCodeFlags == kCodeNone) return false;
    bool violated = false;
    const Resident* victim = FindResident(victimId);
    const int32_t hour = HourOf(simTick_);
    const ZoneDef* z = GetZone(zoneId);

    if ((config_.killerCodeFlags & kCodeOnlyTheGuilty) && victim && !victim->isGuiltyOfPriorWrong) violated = true;
    if ((config_.killerCodeFlags & kCodeNeverInDaylight) && (hour >= 7 && hour < 19)) violated = true;
    if ((config_.killerCodeFlags & kCodeNoWitnesses) && witnessesAlerted > 0) violated = true;
    if ((config_.killerCodeFlags & kCodeNeverOnCampus) && z && z->district == DistrictId::CorlissCollege) violated = true;

    if (violated) {
        player_.codeViolations++;
        player_.stress = std::min(1.0f, player_.stress + 0.22f);
        PushFeedEvent("inner_voice", "“You liked that. Don't pretend you didn't.” — Code broken.");
    } else {
        player_.codeAdherences++;
        player_.stress = std::max(0.0f, player_.stress - 0.10f);
        PushFeedEvent("code", "Code upheld. Hands steady.");
    }
    return violated;
}

void HydeWorld::EmitCrimeTraces(ActorId culpritId, ActorId victimId, const Vec3& pos,
                                const std::string& zoneId, WeaponTag weapon, bool culpritGloved) {
    const ZoneDef* z = GetZone(zoneId);
    const bool indoor = z ? z->isIndoor : false;

    // 1. Wound examination trace on the body (Means)
    EvidenceRecord wound;
    wound.kind = EvidenceKind::Wound;
    wound.chainRole = ChainRole::Means;
    wound.weaponTag = weapon;
    wound.zoneId = zoneId;
    wound.pos = pos;
    wound.isIndoor = indoor;
    wound.sourceActorId = culpritId;
    wound.victimActorId = victimId;
    wound.createdTick = simTick_;
    wound.summary = "Fatal wound pattern";
    switch (weapon) {
        case WeaponTag::Sharp: wound.forensicDetail = "Deep incised blade wounds; right-handed downward angle."; break;
        case WeaponTag::Blunt: wound.forensicDetail = "High-energy cranial fracture consistent with heavy steel tool."; break;
        case WeaponTag::Garrotte: wound.forensicDetail = "Thin wire ligature furrow around neck; minimal external bleed."; break;
        case WeaponTag::Poison: wound.forensicDetail = "No external trauma; toxicology points to potassium/lab reagent."; break;
        case WeaponTag::Fall: wound.forensicDetail = "Impact trauma from height; check rooftop railing for fresh tool marks."; break;
        case WeaponTag::Electrical: wound.forensicDetail = "Arc burns on palm and sole; high-voltage discharge."; break;
        case WeaponTag::Fire: wound.forensicDetail = "Smoke inhalation and thermal burns with accelerant odour."; break;
        case WeaponTag::Drowning: wound.forensicDetail = "River water in lungs; bruising on wrists."; break;
        case WeaponTag::None: wound.forensicDetail = "Unexplained fatal trauma."; break;
    }
    const EvidenceId woundId = AddEvidence(wound);

    // 2. Blood spatter & pooling (Sharp / Blunt / Fall create real spatter decals!)
    if (weapon == WeaponTag::Sharp || weapon == WeaponTag::Blunt || weapon == WeaponTag::Fall) {
        EvidenceRecord pool;
        pool.kind = EvidenceKind::BloodPool;
        pool.chainRole = ChainRole::Means;
        pool.spatter = SpatterPattern::Pool;
        pool.weaponTag = weapon;
        pool.zoneId = zoneId;
        pool.pos = pos;
        pool.isIndoor = indoor;
        pool.sourceActorId = victimId;
        pool.victimActorId = victimId;
        pool.createdTick = simTick_;
        pool.nakedEyeVisibility = 1.0f;
        pool.luminolVisibility = 1.0f;
        pool.uvVisible = true;
        pool.bootWeightKg = (culpritId == kPlayerId) ? metabolism_.bodyMassKg : 74.0f;
        pool.parentNodeIds.push_back(woundId);
        pool.summary = "Blood pool around victim";
        pool.forensicDetail = "Pooling arterial blood; fresh scarlet (#9E0B0F, 0-90s oxidation curve active).";
        const EvidenceId poolId = AddEvidence(pool);

        EvidenceRecord spatter;
        spatter.kind = EvidenceKind::BloodSpatter;
        spatter.chainRole = ChainRole::Means;
        spatter.spatter = (weapon == WeaponTag::Sharp) ? SpatterPattern::ArterialSpurt : SpatterPattern::CastOffArc;
        spatter.weaponTag = weapon;
        spatter.zoneId = zoneId;
        spatter.pos = {pos.x + 0.7f, pos.y + 0.05f, pos.z + 0.4f};
        spatter.impactDir = {0.8f, -0.35f, 0.48f};
        spatter.isIndoor = indoor;
        spatter.sourceActorId = culpritId;
        spatter.victimActorId = victimId;
        spatter.createdTick = simTick_;
        spatter.nakedEyeVisibility = 0.95f;
        spatter.luminolVisibility = 1.0f;
        spatter.uvVisible = true;
        spatter.bootWeightKg = (culpritId == kPlayerId) ? metabolism_.bodyMassKg : 74.0f;
        spatter.parentNodeIds.push_back(woundId);
        spatter.parentNodeIds.push_back(poolId);
        spatter.summary = (weapon == WeaponTag::Sharp) ? "Arterial spatter arc" : "Cast-off blunt spatter";
        spatter.forensicDetail = "Angle strings reconstruct attacker height (~1.75 m), right-handed swing.";
        AddEvidence(spatter);

        if (culpritId == kPlayerId) {
            player_.bloodyClothing = true;
            player_.bloodyShoeStepsRemaining = 5;
        } else if (Resident* c = FindResidentMutable(culpritId)) {
            c->clothingBloody = true;
        }
    }

    // 3. Fingerprints OR glove fibres (Opportunity / Identity)
    EvidenceRecord contact;
    contact.kind = culpritGloved ? EvidenceKind::Fibre : EvidenceKind::Fingerprint;
    contact.chainRole = ChainRole::Opportunity;
    contact.weaponTag = weapon;
    contact.zoneId = zoneId;
    contact.pos = {pos.x - 0.5f, pos.y + 0.1f, pos.z + 0.5f};
    contact.isIndoor = indoor;
    contact.sourceActorId = culpritId;
    contact.victimActorId = victimId;
    contact.createdTick = simTick_;
    contact.nakedEyeVisibility = 0.35f;
    contact.uvVisible = true;
    contact.bootWeightKg = (culpritId == kPlayerId) ? metabolism_.bodyMassKg : 74.0f;
    contact.parentNodeIds.push_back(woundId);
    contact.summary = culpritGloved ? "Torn fabric/glove fibre" : "Latent fingerprint at scene";
    contact.forensicDetail = culpritGloved
                                 ? "Microscopic fibre caught during struggle; submit to lab for textile match."
                                 : "Clear bare ridge print left on nearby surface; lab can match directly.";
    AddEvidence(contact);
}

void HydeWorld::ExecuteResidentKill(ActorId culpritId, ActorId victimId, WeaponTag weapon,
                                    bool stagedAccident, bool culpritGloved) {
    Resident* victim = FindResidentMutable(victimId);
    if (!victim || victim->state != ResidentState::Alive) return;

    victim->state = ResidentState::Dead;
    victim->deathTick = simTick_;
    victim->killedBy = culpritId;
    victim->fatalWeapon = weapon;
    victim->ruledAccident = stagedAccident;
    victim->bodyDiscovered = false;

    EmitCrimeTraces(culpritId, victimId, victim->pos, victim->currentZoneId, weapon, culpritGloved);

    // Killing an officer leaps immediately to Heat 5 Manhunt!
    if (victim->isPolice && culpritId == kPlayerId) {
        police_.heat = HeatLevel::Manhunt;
        police_.stage = PoliceStage::Arrest;
        police_.primeSuspectId = kPlayerId;
        PublishLedgerArticle(
            "OFFICER DOWN IN REDHOOK — CITYWIDE MANHUNT",
            "Tactical teams lock down piers, ferry slip, and subway stations after the killing of " + victim->name + ".",
            0.50f);
    }
}

ActionResult HydeWorld::PickUpProp(PropId propId) {
    WorldProp* prop = FindPropMutable(propId);
    if (!prop || prop->pickedUp) return {false, "Item unavailable.", "", kInvalidEvidence, 0};
    if (prop->isLocked) return {false, prop->name + " is locked. Pick the lock first.", "", kInvalidEvidence, 0};

    prop->pickedUp = true;
    player_.inventory.push_back(prop->id);
    if (prop->weaponTag != WeaponTag::None) {
        player_.equippedPropId = prop->id;
    }
    if (prop->tags & kTagGloves) {
        player_.wearingGloves = true;
    }
    if (prop->tags & kTagDisguise) {
        if (std::find(player_.unlockedDisguises.begin(), player_.unlockedDisguises.end(), prop->disguiseGrant) ==
            player_.unlockedDisguises.end()) {
            player_.unlockedDisguises.push_back(prop->disguiseGrant);
        }
        player_.disguise = prop->disguiseGrant;
    }

    // Buying/taking bleach at Marta's Corner Store logs a receipt trace!
    if ((prop->tags & kTagCleaning) && prop->zoneId == "corner_shop") {
        EvidenceRecord rcpt;
        rcpt.kind = EvidenceKind::Receipt;
        rcpt.chainRole = ChainRole::Means;
        rcpt.zoneId = "corner_shop";
        rcpt.pos = prop->pos;
        rcpt.isIndoor = true;
        rcpt.sourceActorId = kPlayerId;
        rcpt.createdTick = simTick_;
        rcpt.summary = "Corner Store bleach purchase receipt";
        rcpt.forensicDetail = "Marta Kowalski remembers selling industrial bleach at " + FormatSimClock(simTick_) + ".";
        AddEvidence(rcpt);
        PushFeedEvent("world", "Marta watched you take the bleach. She remembers buyers.");
    }

    RecordAction("pickup", propId);
    return {true, "Picked up " + prop->name + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::DropEquippedProp() {
    if (player_.equippedPropId == kInvalidProp) return {false, "Nothing equipped.", "", kInvalidEvidence, 0};
    WorldProp* prop = FindPropMutable(player_.equippedPropId);
    if (!prop) return {false, "Item missing.", "", kInvalidEvidence, 0};
    prop->pickedUp = false;
    prop->pos = player_.pos;
    prop->zoneId = player_.currentZoneId;
    player_.inventory.erase(std::remove(player_.inventory.begin(), player_.inventory.end(), prop->id), player_.inventory.end());
    player_.equippedPropId = player_.inventory.empty() ? kInvalidProp : player_.inventory.front();
    RecordAction("drop", prop->id);
    return {true, "Dropped " + prop->name + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::EquipProp(PropId propId) {
    if (std::find(player_.inventory.begin(), player_.inventory.end(), propId) == player_.inventory.end()) {
        return {false, "You don't have that item.", "", kInvalidEvidence, 0};
    }
    player_.equippedPropId = propId;
    const WorldProp* p = FindProp(propId);
    return {true, "Equipped " + (p ? p->name : "item") + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::EquipDisguise(DisguiseType disguise) {
    if (std::find(player_.unlockedDisguises.begin(), player_.unlockedDisguises.end(), disguise) ==
        player_.unlockedDisguises.end()) {
        return {false, "Disguise not unlocked yet.", "", kInvalidEvidence, 0};
    }
    player_.disguise = disguise;
    player_.bloodyClothing = false;  // Fresh clothes hide blood stains!
    RecordAction("disguise", static_cast<int32_t>(disguise));
    return {true, std::string("Changed into ") + DisguiseName(disguise) + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::PickLock(PropId propId) {
    WorldProp* prop = FindPropMutable(propId);
    if (!prop || !prop->isLocked) return {false, "Not locked.", "", kInvalidEvidence, 0};
    prop->isLocked = false;

    EvidenceRecord tm;
    tm.kind = EvidenceKind::ToolMark;
    tm.chainRole = ChainRole::Opportunity;
    tm.zoneId = prop->zoneId;
    tm.pos = prop->pos;
    tm.sourceActorId = kPlayerId;
    tm.createdTick = simTick_;
    tm.summary = "Fresh pick marks on " + prop->name;
    tm.forensicDetail = "Scratches inside cylinder show forced entry.";
    EvidenceId evId = AddEvidence(tm);
    RecordAction("pick_lock", propId);
    return {true, "Unlocked " + prop->name + " (left faint tool marks).", "", evId, 0};
}

ActionResult HydeWorld::TamperProp(PropId propId) {
    WorldProp* prop = FindPropMutable(propId);
    if (!prop) return {false, "Nothing to tamper with.", "", kInvalidEvidence, 0};
    prop->isTampered = true;
    prop->tamperedBy = kPlayerId;

    EvidenceRecord tm;
    tm.kind = EvidenceKind::ToolMark;
    tm.chainRole = ChainRole::Means;
    tm.weaponTag = prop->weaponTag;
    tm.zoneId = prop->zoneId;
    tm.pos = prop->pos;
    tm.sourceActorId = kPlayerId;
    tm.createdTick = simTick_;
    tm.summary = "Fresh tool marks on " + prop->name;
    tm.forensicDetail = "Bolts/conduit deliberately tampered to stage an accident.";
    EvidenceId evId = AddEvidence(tm);

    NotifyWitnessesOfEvent(prop->pos, prop->zoneId, kPlayerId, player_.disguise,
                           "tamper", "Tampering with " + prop->name, 10.0f, 0.45f);
    RecordAction("tamper", propId);
    return {true, "Tampered with " + prop->name + ". Waiting for someone to walk into it.", "", evId, 0};
}

ActionResult HydeWorld::PoisonProp(PropId propId) {
    WorldProp* prop = FindPropMutable(propId);
    if (!prop || !(prop->tags & kTagFoodDrink)) return {false, "Cannot dose that.", "", kInvalidEvidence, 0};
    bool hasPoison = false;
    for (PropId id : player_.inventory) {
        const WorldProp* p = FindProp(id);
        if (p && (p->tags & kTagPoisonous)) {
            hasPoison = true;
            break;
        }
    }
    if (!hasPoison) return {false, "You need a poison vial (check Corliss chem lab).", "", kInvalidEvidence, 0};

    prop->isPoisoned = true;
    prop->poisonedBy = kPlayerId;
    NotifyWitnessesOfEvent(prop->pos, prop->zoneId, kPlayerId, player_.disguise,
                           "tamper", "Slipping something into " + prop->name, 9.0f, 0.55f);
    RecordAction("poison", propId);
    return {true, "Quietly dosed " + prop->name + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::SetPropOnFire(PropId propId) {
    WorldProp* prop = FindPropMutable(propId);
    if (!prop || !(prop->tags & kTagFlammable)) return {false, "Not flammable.", "", kInvalidEvidence, 0};
    prop->isBurning = true;
    prop->tamperedBy = kPlayerId;
    NotifyWitnessesOfEvent(prop->pos, prop->zoneId, kPlayerId, player_.disguise,
                           "crime", "Igniting " + prop->name, 22.0f, 0.70f);
    PushFeedEvent("world", "Flames erupt at " + prop->name + "! Crowds scatter.");
    RecordAction("fire", propId);
    return {true, "Ignited " + prop->name + ". Chaos covers your next move.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::CutPowerCircuit(int32_t circuitId) {
    int32_t affected = 0;
    for (auto& cam : cameras_) {
        if (cam.powerCircuitId == circuitId && cam.powered) {
            cam.powered = false;
            affected++;
        }
    }
    circuitRestoreTick_[circuitId] = simTick_ + 2 * kSecondsPerHour;
    RecordAction("cut_power", circuitId);
    PushFeedEvent("world", "Block power cut (circuit " + std::to_string(circuitId) + "): " +
                               std::to_string(affected) + " CCTV cameras went dark for 2 hours.");
    return {true, "Cut power circuit — " + std::to_string(affected) + " CCTV cameras blind for 2 hours.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::AttackResident(ActorId targetId, WeaponTag weaponOverride) {
    Resident* target = FindResidentMutable(targetId);
    if (!target || target->state != ResidentState::Alive) {
        return {false, "Target is not alive.", "", kInvalidEvidence, 0};
    }

    WeaponTag weapon = weaponOverride;
    if (weapon == WeaponTag::None) {
        if (const WorldProp* eq = FindProp(player_.equippedPropId)) {
            weapon = eq->weaponTag;
        }
    }
    if (weapon == WeaponTag::None) weapon = WeaponTag::Blunt;

    float loudness = (weapon == WeaponTag::Garrotte) ? 8.0f : (weapon == WeaponTag::Sharp ? 15.0f : 19.0f);
    size_t prevEvents = eventLog_.size();
    ExecuteResidentKill(kPlayerId, targetId, weapon, false, player_.wearingGloves);
    player_.killsCommitted++;
    player_.stress = std::min(1.0f, player_.stress + 0.16f);

    // Optional calling card drop
    if (config_.killerCodeFlags & kCodeLeaveCallingCard) {
        EvidenceRecord card;
        card.kind = EvidenceKind::CallingCard;
        card.chainRole = ChainRole::Motive;
        card.zoneId = target->currentZoneId;
        card.pos = target->pos;
        card.sourceActorId = kPlayerId;
        card.victimActorId = targetId;
        card.createdTick = simTick_;
        card.summary = "Redhook black crane calling card";
        card.forensicDetail = "Signature calling card left beside the victim.";
        AddEvidence(card);
    }

    NotifyWitnessesOfEvent(target->pos, target->currentZoneId, kPlayerId, player_.disguise,
                           "crime", "Attacking " + target->name, loudness, 1.0f);

    int32_t alerted = static_cast<int32_t>(eventLog_.size() > prevEvents ? (eventLog_.size() - prevEvents) : 0);
    bool codeBroken = CheckKillerCodeViolation(targetId, target->currentZoneId, alerted);

    RecordAction("attack", targetId, static_cast<int32_t>(weapon));
    std::string inner = codeBroken ? "“You liked that. Don't pretend you didn't.”" : "";
    return {true, "Killed " + target->name + ". Deal with the body and traces.", inner, kInvalidEvidence, alerted};
}

ActionResult HydeWorld::PushResidentFromHeight(ActorId targetId) {
    Resident* target = FindResidentMutable(targetId);
    if (!target || target->state != ResidentState::Alive) return {false, "No live target.", "", kInvalidEvidence, 0};
    const ZoneDef* z = GetZone(target->currentZoneId);
    if (!z || !z->isRooftop) return {false, "Target is not near a rooftop drop.", "", kInvalidEvidence, 0};

    ExecuteResidentKill(kPlayerId, targetId, WeaponTag::Fall, true, player_.wearingGloves);
    target->pos.y = 0.0f;
    target->currentZoneId = "college_courtyard";
    player_.killsCommitted++;
    NotifyWitnessesOfEvent(player_.pos, z->id, kPlayerId, player_.disguise,
                           "crime", "Pushing " + target->name + " from rooftop", 12.0f, 0.95f);
    RecordAction("push_height", targetId);
    return {true, "Pushed " + target->name + " over the ledge. Looks like a fall unless traces give you away.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::StartDraggingBody(ActorId bodyId) {
    Resident* body = FindResidentMutable(bodyId);
    if (!body || body->state != ResidentState::Dead) return {false, "No body to drag.", "", kInvalidEvidence, 0};
    player_.draggingBodyId = bodyId;
    RecordAction("drag_body", bodyId);
    return {true, "Dragging " + body->name + "'s body. Stay out of sightlines and CCTV.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::DropDraggedBody() {
    if (player_.draggingBodyId == kInvalidActor) return {false, "Not carrying a body.", "", kInvalidEvidence, 0};
    ActorId bid = player_.draggingBodyId;
    player_.draggingBodyId = kInvalidActor;
    RecordAction("drop_body", bid);
    return {true, "Set the body down.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::HideBodyInProp(PropId containerPropId) {
    if (player_.draggingBodyId == kInvalidActor) return {false, "Drag a body here first.", "", kInvalidEvidence, 0};
    WorldProp* prop = FindPropMutable(containerPropId);
    Resident* body = FindResidentMutable(player_.draggingBodyId);
    if (!prop || !body || !(prop->tags & kTagContainer)) return {false, "Cannot hide body here.", "", kInvalidEvidence, 0};
    if (prop->hiddenBodyId != kInvalidActor) return {false, prop->name + " is already occupied.", "", kInvalidEvidence, 0};

    prop->hiddenBodyId = body->id;
    body->state = ResidentState::HiddenInContainer;
    body->hiddenInPropId = prop->id;
    body->pos = prop->pos;
    player_.draggingBodyId = kInvalidActor;
    RecordAction("hide_body", body->id, containerPropId);
    return {true, "Hid " + body->name + " inside " + prop->name + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::DisposeBody(PropId disposalPropId) {
    if (player_.draggingBodyId == kInvalidActor) return {false, "Drag a body here first.", "", kInvalidEvidence, 0};
    WorldProp* prop = FindPropMutable(disposalPropId);
    Resident* body = FindResidentMutable(player_.draggingBodyId);
    if (!prop || !body) return {false, "Invalid disposal target.", "", kInvalidEvidence, 0};

    if (prop->tags & kTagConcretePour) {
        body->state = ResidentState::Disposed;
        body->disposedInRiver = false;
        player_.draggingBodyId = kInvalidActor;
        RecordAction("dispose_concrete", body->id, disposalPropId);
        return {true, "Sank " + body->name + " into the open concrete pour before Nadia's crew sets it.", "", kInvalidEvidence, 0};
    }
    if (prop->tags & kTagWaterRiver) {
        body->state = ResidentState::Disposed;
        body->disposedInRiver = true;
        // Tide returns the body on Day 3 ~55% of the time!
        body->riverReturnTick = rng_.Chance(0.55f) ? (simTick_ + 52 * kSecondsPerHour) : -1;
        player_.draggingBodyId = kInvalidActor;
        RecordAction("dispose_river", body->id, disposalPropId);
        return {true, "Dropped " + body->name + " off the pier into the dark river current.", "", kInvalidEvidence, 0};
    }
    return HideBodyInProp(disposalPropId);
}

ActionResult HydeWorld::CleanBloodEvidence(EvidenceId evidenceId, bool useBleach) {
    EvidenceRecord* ev = FindEvidenceMutable(evidenceId);
    if (!ev) return {false, "No stain found.", "", kInvalidEvidence, 0};
    if (ev->kind != EvidenceKind::BloodPool && ev->kind != EvidenceKind::BloodSpatter && ev->kind != EvidenceKind::Footprint) {
        return {false, "Cannot wipe that trace.", "", kInvalidEvidence, 0};
    }

    if (useBleach) {
        bool hasBleach = false;
        for (PropId id : player_.inventory) {
            const WorldProp* p = FindProp(id);
            if (p && (p->tags & kTagCleaning)) {
                hasBleach = true;
                break;
            }
        }
        if (!hasBleach) return {false, "You need bleach (check Ashgrove Corner Store).", "", kInvalidEvidence, 0};
        ev->nakedEyeVisibility = 0.0f;
        ev->cleanedWithBleach = true;
        ev->spatter = SpatterPattern::LuminolWipeArc;
        ev->luminolVisibility = 0.98f;  // GDD rule: looks clean to the eye, glows under luminol!
        ev->forensicDetail = "Bleach wipe arcs hidden from naked eye — blazing under luminol.";
        RecordAction("clean_bleach", evidenceId);
        return {true, "Bleached clean to the naked eye. Luminol will still see the wipe arcs.", "", evidenceId, 0};
    }

    ev->nakedEyeVisibility = std::max(0.0f, ev->nakedEyeVisibility - 0.65f);
    ev->luminolVisibility = std::max(ev->luminolVisibility, 0.90f);
    RecordAction("clean_mop", evidenceId);
    return {true, "Smudged most of the blood away, though faint traces remain.", "", evidenceId, 0};
}

ActionResult HydeWorld::PlantEvidenceOnResident(PropId propId, ActorId frameTargetId) {
    Resident* target = FindResidentMutable(frameTargetId);
    if (!target) return {false, "Invalid frame target.", "", kInvalidEvidence, 0};
    auto it = std::find(player_.inventory.begin(), player_.inventory.end(), propId);
    if (it == player_.inventory.end()) return {false, "You don't carry that item.", "", kInvalidEvidence, 0};
    WorldProp* prop = FindPropMutable(propId);
    if (!prop) return {false, "Item missing.", "", kInvalidEvidence, 0};

    player_.inventory.erase(it);
    if (player_.equippedPropId == propId) {
        player_.equippedPropId = player_.inventory.empty() ? kInvalidProp : player_.inventory.front();
    }
    prop->pickedUp = false;
    prop->pos = target->pos;
    prop->zoneId = target->currentZoneId;

    EvidenceRecord planted;
    planted.kind = EvidenceKind::DroppedItem;
    planted.chainRole = ChainRole::Means;
    planted.weaponTag = prop->weaponTag;
    planted.zoneId = target->currentZoneId;
    planted.pos = target->pos;
    planted.sourceActorId = kPlayerId;
    planted.plantedOnActorId = frameTargetId;
    planted.createdTick = simTick_;
    planted.summary = prop->name + " found with " + target->name;
    planted.forensicDetail = "Incriminating item discovered in " + target->name + "'s possession.";
    EvidenceId evId = AddEvidence(planted);

    police_.suspectScores[frameTargetId] += 1.35f;

    // Non-lethal sabotage path: planting stolen exam papers expels a student!
    if (prop->name.find("Exam") != std::string::npos && target->group == "corliss_college") {
        target->state = ResidentState::Expelled;
        PostCampusGossip("@redhook_whisper", "BREAKING: " + target->name + " caught with Hale's stolen exam papers — expelled by Dean Shaw!", false);
        PushFeedEvent("world", target->name + " was expelled from Corliss College! Sometimes ruining a life is the cleaner kill.");
    }

    RecordAction("plant", propId, frameTargetId);
    return {true, "Planted " + prop->name + " on " + target->name + ".", "", evId, 0};
}

ActionResult HydeWorld::DestroyCctvTapes(CameraId cameraId) {
    CctvCamera* cam = FindCameraMutable(cameraId);
    if (!cam) return {false, "Camera not found.", "", kInvalidEvidence, 0};
    cam->tapesDestroyed = true;
    cam->powered = false;
    for (auto& ev : evidence_) {
        if (ev.kind == EvidenceKind::CctvClip && ev.zoneId == cam->zoneId && !ev.collectedByPolice) {
            ev.nakedEyeVisibility = 0.0f;
            ev.forensicDetail = "CCTV storage smashed / erased.";
        }
    }
    RecordAction("destroy_cctv", cameraId);
    return {true, "Wiped and disabled " + cam->name + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::StalkResident(ActorId targetId) {
    Resident* r = FindResidentMutable(targetId);
    if (!r) return {false, "Resident not found.", "", kInvalidEvidence, 0};
    r->scheduleLearnedByPlayer = true;
    RecordAction("stalk", targetId);
    std::ostringstream oss;
    oss << "Logged " << r->name << "'s routine: ";
    for (size_t i = 0; i < r->schedule.size(); ++i) {
        if (i > 0) oss << " · ";
        oss << r->schedule[i].startHour << ":00 " << r->schedule[i].zoneId;
    }
    PushFeedEvent("world", oss.str());
    return {true, oss.str(), "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::SpreadRumour(ActorId listenerId, ActorId aboutId, const std::string& claim) {
    Resident* listener = FindResidentMutable(listenerId);
    Resident* about = FindResident(aboutId) ? FindResidentMutable(aboutId) : nullptr;
    if (!listener || !about) return {false, "Invalid rumour targets.", "", kInvalidEvidence, 0};

    MemoryEpisode mem;
    mem.id = nextMemoryId_++;
    mem.subjectActorId = aboutId;
    mem.zoneId = listener->currentZoneId;
    mem.whenTick = simTick_;
    mem.eventKind = "rumour";
    mem.summary = claim;
    mem.confidence = 0.65f;
    mem.distorted = true;
    listener->memories.push_back(mem);

    // Special counterplay: discrediting Det. Frank Dolan slows his tailing!
    if (about->stringId == "det_frank_dolan") {
        police_.dolanDiscredited = true;
        police_.dolanTailingPlayer = false;
        PushFeedEvent("press", "Rumours of Frank Dolan's prior suspensions reached DS Marsh. He's pulled off tailing you — for now.");
    } else {
        police_.suspectScores[aboutId] += 0.35f;
        PostCampusGossip("@redhook_whisper", "Rumour sweeping Redhook about " + about->name + ": " + claim, false);
    }

    RecordAction("rumour", listenerId, aboutId, claim);
    return {true, "Planted rumour with " + listener->name + " about " + about->name + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::RideSubway(const std::string& destinationZoneId) {
    const ZoneDef* z = GetZone(destinationZoneId);
    if (!z || z->district != DistrictId::SubwayUnderground) {
        return {false, "Not a valid subway station.", "", kInvalidEvidence, 0};
    }
    SetPlayerPose(z->anchorPos, 0.0f);
    Step(180);  // 3-minute ride
    // Transit card leaves a routine/receipt log unless paying cash
    if (player_.cash >= 3) {
        player_.cash -= 3;
    } else {
        EvidenceRecord log;
        log.kind = EvidenceKind::Receipt;
        log.chainRole = ChainRole::Opportunity;
        log.zoneId = destinationZoneId;
        log.pos = z->anchorPos;
        log.sourceActorId = kPlayerId;
        log.createdTick = simTick_;
        log.summary = "Subway transit card swipe at " + z->name;
        log.forensicDetail = "Metro card logged entry at " + FormatSimClock(simTick_) + ".";
        AddEvidence(log);
    }
    RecordAction("subway", -1, -1, destinationZoneId);
    return {true, "Rode Redhook Line to " + z->name + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::ClimbVerticalRoute(const std::string& destinationZoneId) {
    const ZoneDef* z = GetZone(destinationZoneId);
    if (!z) return {false, "Route unavailable.", "", kInvalidEvidence, 0};
    SetPlayerPose(z->anchorPos, player_.yawRad);
    RecordAction("climb", -1, -1, destinationZoneId);
    return {true, "Climbed to " + z->name + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::AttendDailyObligation() {
    player_.obligationCompletedToday = true;
    player_.stress = std::max(0.0f, player_.stress - 0.18f);
    player_.reputationCollege = std::min(1.0f, player_.reputationCollege + 0.06f);
    player_.facade.consecutiveMissedObligations = 0;
    player_.facade.alibiQuality = std::min(1.0f, player_.facade.alibiQuality + 0.18f);
    player_.facade.facultyStanding = std::min(1.0f, player_.facade.facultyStanding + 0.10f);
    player_.facade.welfareCheckRisk = std::max(0.0f, player_.facade.welfareCheckRisk - 0.25f);
    if (player_.facade.welfareCheckRisk < 0.40f) {
        player_.facade.welfareCheckTriggered = false;
    }
    Step(2 * kSecondsPerHour);
    RecordAction("attend_obligation");
    return {true, "Completed your shift/class. Jekyll facade fortified, alibi logged, and stress eased.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::SleepHours(int32_t hours) {
    hours = std::clamp(hours, 1, 10);
    player_.stress = std::max(0.0f, player_.stress - 0.07f * static_cast<float>(hours));
    player_.facade.sleepDebt = std::max(0.0f, player_.facade.sleepDebt - 0.12f * static_cast<float>(hours));
    player_.facade.alibiQuality = std::min(1.0f, player_.facade.alibiQuality + 0.03f * static_cast<float>(hours));
    player_.facade.welfareCheckRisk = std::max(0.0f, player_.facade.welfareCheckRisk - 0.04f * static_cast<float>(hours));
    Step(hours * kSecondsPerHour);
    RecordAction("sleep", hours);
    return {true, "Slept " + std::to_string(hours) + " hours. Sleep debt eased; now " + FormatSimClock(simTick_) + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::BoardFerryToLeave() {
    if (config_.role == Role::Killer) {
        if (police_.heat == HeatLevel::Manhunt) {
            TriggerEnding(EndingType::KillerCaught,
                          "Tactical units were waiting at the Blackwater ferry slip. You didn't make it past the gangplank.");
            return {false, endingSummary_, "", kInvalidEvidence, 0};
        }
        TriggerEnding(EndingType::KillerFerryEscape,
                      "You boarded the dusk ferry out of Redhook toward Blackwater Cove before Ashgrove Homicide closed the net.");
        return {true, endingSummary_, "", kInvalidEvidence, 0};
    }
    return {false, "The Blackwater Cove ferry sails in the island chapter.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::StopKillingAndRetire() {
    if (config_.role != Role::Killer) return {false, "Only applies to Killer mode.", "", kInvalidEvidence, 0};
    if (player_.killsCommitted == 0) return {false, "You haven't committed any killings yet.", "", kInvalidEvidence, 0};
    if (police_.heat >= HeatLevel::Lockdown || police_.primeSuspectId == kPlayerId) {
        return {false, "Too much heat — police are still closing in. Cool down heat or frame someone first.", "", kInvalidEvidence, 0};
    }
    TriggerEnding(EndingType::KillerGhost,
                  "You stopped. The rain washed the streets, the files went cold, and nobody in Redhook ever knew it was you.");
    return {true, endingSummary_, "", kInvalidEvidence, 0};
}

// =============================================================================
// Detective & Forensics Tools
// =============================================================================

ActionResult HydeWorld::InspectEvidence(EvidenceId evidenceId) {
    EvidenceRecord* ev = FindEvidenceMutable(evidenceId);
    if (!ev) return {false, "Evidence not found.", "", kInvalidEvidence, 0};
    ev->discoveredByPlayer = true;
    ev->collectedByPlayer = true;
    PinEvidenceToCorkboard(evidenceId);

    // Adaptive Killer notices you collecting their traces!
    if (config_.role == Role::Detective && ev->sourceActorId == killerAI_.killerActorId) {
        killerAI_.awarenessOfDetective = std::min(1.0f, killerAI_.awarenessOfDetective + 0.14f);
    }

    RecordAction("inspect", evidenceId);
    return {true, "Bagged & pinned: " + ev->summary + " — " + ev->forensicDetail, "", evidenceId, 0};
}

ActionResult HydeWorld::SprayLuminolNearPlayer() {
    int32_t revealed = 0;
    for (auto& ev : evidence_) {
        if (ev.luminolVisibility > 0.25f && ev.pos.Dist3D(player_.pos) < 10.0f) {
            ev.discoveredByPlayer = true;
            revealed++;
            PinEvidenceToCorkboard(ev.id);
        }
    }
    RecordAction("luminol");
    if (revealed > 0) {
        return {true, "Luminol glowed blue on " + std::to_string(revealed) + " blood/wipe-arc trace(s)!", "", kInvalidEvidence, 0};
    }
    return {true, "Luminol mist settled dark — no hidden blood traces within 10 m.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::ScanUvNearPlayer() {
    int32_t revealed = 0;
    for (auto& ev : evidence_) {
        if (ev.uvVisible && ev.pos.Dist3D(player_.pos) < 10.0f) {
            ev.discoveredByPlayer = true;
            revealed++;
        }
    }
    RecordAction("uv_scan");
    return {true, "UV torch highlighted " + std::to_string(revealed) + " trace(s) nearby.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::DustFingerprints(EvidenceId evidenceId) {
    EvidenceRecord* ev = FindEvidenceMutable(evidenceId);
    if (!ev || ev->kind != EvidenceKind::Fingerprint) return {false, "No fingerprint surface here.", "", kInvalidEvidence, 0};
    ev->discoveredByPlayer = true;
    ev->collectedByPlayer = true;
    ev->nakedEyeVisibility = 1.0f;
    PinEvidenceToCorkboard(evidenceId);
    RecordAction("dust_prints", evidenceId);
    return {true, "Lifted clear print onto tape. Submit to City Lab for match.", "", evidenceId, 0};
}

ActionResult HydeWorld::AnalyzeBloodSpatter(EvidenceId evidenceId) {
    EvidenceRecord* ev = FindEvidenceMutable(evidenceId);
    if (!ev || (ev->kind != EvidenceKind::BloodSpatter && ev->kind != EvidenceKind::BloodPool)) {
        return {false, "No blood spatter to reconstruct.", "", kInvalidEvidence, 0};
    }
    ev->discoveredByPlayer = true;
    ev->spatterAnalyzed = true;
    ev->forensicDetail += " [SPATTER RECONSTRUCTED: Angle confirms deliberate close-range assault.]";
    PinEvidenceToCorkboard(evidenceId);
    RecordAction("spatter_analysis", evidenceId);
    return {true, "Reconstructed spatter geometry: " + ev->forensicDetail, "", evidenceId, 0};
}

ActionResult HydeWorld::ExamineTimeOfDeath(ActorId deadResidentId) {
    Resident* r = FindResidentMutable(deadResidentId);
    if (!r || r->state != ResidentState::Dead) return {false, "No body to examine.", "", kInvalidEvidence, 0};
    int32_t hoursAgo = static_cast<int32_t>(std::max<SimTick>(0, simTick_ - r->deathTick) / kSecondsPerHour);
    std::string tod = "Estimated time of death: " + FormatSimClock(r->deathTick) +
                      " (~" + std::to_string(hoursAgo) + "h ago; rigor & lividity checked).";
    for (auto& ev : evidence_) {
        if (ev.victimActorId == deadResidentId && ev.kind == EvidenceKind::Wound) {
            ev.todAnalyzed = true;
            ev.discoveredByPlayer = true;
            ev.forensicDetail += " " + tod;
            PinEvidenceToCorkboard(ev.id);
        }
    }
    RecordAction("examine_tod", deadResidentId);
    return {true, tod, "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::PullCctvFootage(CameraId cameraId) {
    const CctvCamera* cam = FindCamera(cameraId);
    if (!cam) return {false, "Camera not found.", "", kInvalidEvidence, 0};
    if (cam->isFake) return {false, cam->name + " is a dummy housing — no footage.", "", kInvalidEvidence, 0};
    if (cam->tapesDestroyed) return {false, cam->name + " storage has been smashed.", "", kInvalidEvidence, 0};

    int32_t pulled = 0;
    for (auto& ev : evidence_) {
        if (ev.kind == EvidenceKind::CctvClip && ev.zoneId == cam->zoneId && ev.nakedEyeVisibility > 0.0f) {
            ev.discoveredByPlayer = true;
            ev.collectedByPlayer = true;
            PinEvidenceToCorkboard(ev.id);
            pulled++;
        }
    }
    RecordAction("pull_cctv", cameraId);
    if (pulled == 0) return {true, "Pulled " + cam->name + ": routine traffic, nothing flagged yet.", "", kInvalidEvidence, 0};
    return {true, "Pulled " + std::to_string(pulled) + " flagged clip(s) from " + cam->name + "!", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::SubmitEvidenceToLab(EvidenceId evidenceId, bool priority) {
    EvidenceRecord* ev = FindEvidenceMutable(evidenceId);
    if (!ev || !ev->collectedByPlayer) return {false, "Collect the evidence before submitting to the City Lab.", "", kInvalidEvidence, 0};
    if (ev->submittedToLab) return {false, "Already in City Lab queue.", "", evidenceId, 0};

    int32_t delayHours = 12;
    if (priority && police_.politicalCapital >= 0.25f) {
        police_.politicalCapital -= 0.25f;
        delayHours = 3;
    }
    ev->submittedToLab = true;
    ev->labReadyTick = simTick_ + delayHours * kSecondsPerHour;
    RecordAction("submit_lab", evidenceId, priority ? 1 : 0);
    return {true, "Submitted to Dr. Brandt's City Lab (" + std::to_string(delayHours) + "h turnaround).", "", evidenceId, 0};
}

ActionResult HydeWorld::RequestWarrant(ActorId suspectId) {
    Resident* r = FindResidentMutable(suspectId);
    if (!r) return {false, "Suspect not found.", "", kInvalidEvidence, 0};
    if (r->hasWarrant) return {true, "Warrant already granted for " + r->name + ".", "", kInvalidEvidence, 0};

    int32_t supportingEvidence = 0;
    for (const auto& ev : evidence_) {
        if (ev.collectedByPlayer && (ev.sourceActorId == suspectId || ev.plantedOnActorId == suspectId)) {
            supportingEvidence++;
        }
    }
    if (supportingEvidence < 1 && police_.politicalCapital < 0.4f) {
        return {false, "Lieutenant refused the warrant — bring at least one hard trace pointing at " + r->name + ".", "", kInvalidEvidence, 0};
    }
    r->hasWarrant = true;
    police_.politicalCapital = std::max(0.0f, police_.politicalCapital - 0.20f);
    RecordAction("warrant", suspectId);
    return {true, "Search & phone warrant signed for " + r->name + ".", "", kInvalidEvidence, 0};
}

DialogueReply HydeWorld::AskResident(ActorId residentId, QuestionTopic topic, ActorId aboutActorId) {
    DialogueReply rep;
    Resident* r = FindResidentMutable(residentId);
    if (!r || r->state != ResidentState::Alive) {
        rep.text = "They can't answer.";
        return rep;
    }
    r->interviewedByPlayer = true;
    PinPersonToCorkboard(residentId);

    rep.speakerId = r->id;
    rep.speakerName = r->name;
    rep.roleTitle = r->roleTitle;
    rep.speakerSuspicion = r->suspicionOfPlayer;
    rep.speakerComposure = r->composure;

    // Adaptive killer notices you asking around about them!
    if (config_.role == Role::Detective &&
        (residentId == killerAI_.killerActorId || aboutActorId == killerAI_.killerActorId)) {
        killerAI_.awarenessOfDetective = std::min(1.0f, killerAI_.awarenessOfDetective + 0.16f);
    }

    switch (topic) {
        case QuestionTopic::Whereabouts: {
            r->alibiChecked = true;
            if (r->isKillerAI) {
                // Killer fabricates a plausible public alibi!
                std::string loc = r->schedule.empty() ? "Ashgrove Heights" : ZoneDisplayName(r->schedule.front().zoneId);
                rep.text = "“" + r->voiceSample + "” I was where I always am — " + loc + ". Ask anyone.";
                rep.tellHint = "Eyes darted away when mentioning the timestamp.";
            } else {
                rep.text = "“" + r->voiceSample + "” Right now I'm busy with " + r->currentActivity +
                           " at " + ZoneDisplayName(r->currentZoneId) + ".";
            }
            break;
        }
        case QuestionTopic::Person: {
            const Resident* about = FindResident(aboutActorId);
            std::string aboutName = about ? about->name : "that person";
            // Search resident's actual memories!
            for (auto it = r->memories.rbegin(); it != r->memories.rend(); ++it) {
                if (it->subjectActorId == aboutActorId) {
                    rep.text = "I remember " + aboutName + " near " + ZoneDisplayName(it->zoneId) + " around " +
                               FormatSimClock(it->whenTick) + " (" + it->summary + ").";
                    if (it->distorted) rep.tellHint = "Sounds like second-hand gossip.";
                    return rep;
                }
            }
            if (about && r->relationships.count(about->id)) {
                float rel = r->relationships[about->id];
                rep.text = (rel < 0.0f)
                               ? "I don't trust " + aboutName + ". Keep digging into them."
                               : aboutName + "? We're close. I don't think they'd hurt anyone.";
            } else {
                rep.text = "Haven't seen " + aboutName + " do anything out of the ordinary lately.";
            }
            break;
        }
        case QuestionTopic::Place: {
            for (auto it = r->memories.rbegin(); it != r->memories.rend(); ++it) {
                if (it->eventKind == "crime" || it->eventKind == "carrying_body" || it->eventKind == "bloody") {
                    rep.text = "At " + ZoneDisplayName(it->zoneId) + " (" + FormatSimClock(it->whenTick) + "): " + it->summary;
                    return rep;
                }
            }
            rep.text = "Redhook's been jumpy since the rain started. Check the cameras if you want the truth.";
            break;
        }
        case QuestionTopic::Secret: {
            if (!r->secrets.empty() && (r->hasWarrant || r->composure < 0.55f || r->suspicionOfPlayer < 0.35f)) {
                r->secrets[0].exposed = true;
                rep.text = "Keep your voice down... " + r->secrets[0].summary;
                rep.tellHint = "Nervous swallow — they're hiding more.";
            } else {
                rep.text = "Everyone in Redhook has things they keep quiet. That's not your business.";
            }
            break;
        }
        case QuestionTopic::Rumours: {
            if (!r->memories.empty()) {
                const auto& m = r->memories.back();
                rep.text = "People are talking about " + ZoneDisplayName(m.zoneId) + ": " + m.summary;
            } else if (!gossipFeed_.empty()) {
                rep.text = "Did you see the campus feed? " + gossipFeed_.back().text;
            } else {
                rep.text = "Quiet night so far. Give it an hour.";
            }
            break;
        }
    }
    return rep;
}

DialogueReply HydeWorld::InterrogateResident(ActorId residentId, InterrogationTactic tactic, EvidenceId presentedEvidence) {
    DialogueReply rep;
    Resident* r = FindResidentMutable(residentId);
    if (!r || r->state != ResidentState::Alive) {
        rep.text = "Subject unavailable for interrogation.";
        return rep;
    }

    rep.speakerId = r->id;
    rep.speakerName = r->name;
    rep.roleTitle = r->roleTitle;

    float pressure = 0.0f;
    float complianceDelta = 0.0f;
    float panicDelta = 0.0f;
    float moralePenalty = 0.0f;
    bool isCoercive = false;

    switch (tactic) {
        case InterrogationTactic::Press:
            pressure = 0.22f;
            complianceDelta = 0.08f;
            panicDelta = 0.20f;
            rep.text = "I already told you everything I know — stop leaning on me!";
            break;
        case InterrogationTactic::PresentEvidence: {
            const EvidenceRecord* ev = FindEvidence(presentedEvidence);
            if (ev && (ev->sourceActorId == residentId || ev->plantedOnActorId == residentId)) {
                pressure = 0.45f;
                complianceDelta = 0.38f;
                panicDelta = 0.12f;
                rep.text = "Where did you get " + ev->summary + "?! That doesn't prove what you think!";
                rep.tellHint = "Hands trembling — direct forensic hit on their alibi.";
            } else {
                pressure = 0.08f;
                complianceDelta = -0.04f;
                panicDelta = 0.05f;
                rep.text = "That has nothing to do with me. You're grasping.";
            }
            break;
        }
        case InterrogationTactic::Bluff:
            pressure = (r->nervousness > 0.45f) ? 0.28f : 0.05f;
            complianceDelta = (pressure > 0.2f) ? 0.22f : -0.06f;
            panicDelta = (pressure > 0.2f) ? 0.18f : 0.04f;
            rep.text = (pressure > 0.2f) ? "Wait... who told you they saw me there?!" : "Nice try. Show me a warrant or let me walk.";
            break;
        case InterrogationTactic::Empathize:
            pressure = 0.16f;
            complianceDelta = 0.20f;
            panicDelta = -0.14f;
            rep.text = "You're right... this city chews people up. Maybe I saw something I shouldn't have.";
            break;
        case InterrogationTactic::Silence:
            pressure = 0.18f;
            complianceDelta = 0.14f;
            panicDelta = 0.10f;
            rep.text = "...Why are you just staring at me? Say something!";
            rep.tellHint = "Silence cracked their rhythm.";
            break;
        case InterrogationTactic::OfferImmunity:
            pressure = 0.26f;
            complianceDelta = 0.34f;
            panicDelta = -0.18f;
            police_.politicalCapital = std::max(0.0f, police_.politicalCapital - 0.10f);
            rep.text = "You get that deal signed by the DA and I'll tell you every name I heard at Cutter's Row.";
            rep.tellHint = "Safe compliance gain — high truthfulness probability.";
            break;
        case InterrogationTactic::WallSlam:
            pressure = 0.34f;
            complianceDelta = 0.08f;
            panicDelta = 0.36f;
            moralePenalty = 0.14f;
            isCoercive = true;
            r->physicalIntegrity = std::max(0.1f, r->physicalIntegrity - 0.18f);
            rep.text = "Stop! You broke my shoulder—I'll sign whatever you want, just stop!";
            rep.tellHint = "COERCION WARNING: Panic spiking sharply; testimony reliability collapsing!";
            break;
        case InterrogationTactic::XenonStrobe30Hz:
            pressure = 0.38f;
            complianceDelta = 0.06f;
            panicDelta = 0.42f;
            moralePenalty = 0.18f;
            isCoercive = true;
            r->physicalIntegrity = std::max(0.1f, r->physicalIntegrity - 0.12f);
            rep.text = "Turn that strobe OFF! I can't see—my head is splitting open!";
            rep.tellHint = "30Hz disorientation — extreme synthetic false confession risk!";
            break;
        case InterrogationTactic::ElectroShock:
            pressure = 0.48f;
            complianceDelta = 0.04f;
            panicDelta = 0.55f;
            moralePenalty = 0.26f;
            isCoercive = true;
            r->physicalIntegrity = std::max(0.05f, r->physicalIntegrity - 0.32f);
            rep.text = "AAARGH! YES! WHATEVER YOU SAY—I WAS AT THE PIER—JUST STOP THE VOLTAGE!";
            rep.tellHint = "CRITICAL: Severe abuse logged; Precinct Morale dropping & IA watching.";
            break;
        case InterrogationTactic::SodiumThiopental:
            pressure = 0.42f;
            complianceDelta = 0.26f;
            panicDelta = 0.32f;
            moralePenalty = 0.22f;
            isCoercive = true;
            r->hallucinating = true;
            r->hallucinatingUntilTick = simTick_ + 1800;
            rep.text = "Silver hair... cold rain... neon buzzing by Sal's... wait, did I do that or did I dream it?";
            rep.tellHint = "Chemical interrogation — blends true details with dream hallucinations.";
            break;
    }

    r->composure = std::max(0.0f, r->composure - pressure);
    r->compliance = std::clamp(r->compliance + complianceDelta, 0.0f, 1.0f);
    r->panic = std::clamp(r->panic + panicDelta, 0.0f, 1.0f);
    r->cardiacBpm = std::clamp(72.0f + r->panic * 115.0f, 62.0f, 198.0f);

    if (isCoercive) {
        police_.coerciveIncidents++;
        police_.precinctMorale = std::max(0.0f, police_.precinctMorale - moralePenalty);
        rep.moralePenaltyApplied = true;
        UpdatePrecinctGoapDirector();
        PushFeedEvent("police", "IA ALERT: Coercive interrogation logged against " + r->name +
                                " (Precinct Morale: " + std::to_string(static_cast<int>(police_.precinctMorale * 100.0f)) + "%).");
    }

    rep.speakerComposure = r->composure;
    rep.speakerCompliance = r->compliance;
    rep.speakerPanic = r->panic;
    rep.speakerSuspicion = r->suspicionOfPlayer;
    rep.precinctMoraleAfter = police_.precinctMorale;

    // Dual-Axis Compliance vs. Panic Resolution (Spec 03 §4):
    // 1) Panic >= 0.75 && Compliance < 0.60 on non-killer -> SYNTHETIC FALSE CONFESSION!
    // 2) Compliance >= 0.72 or (composure <= 0.08 on killer) -> Objective Truth / Real Confession!
    if (!r->isKillerAI && ((r->panic >= 0.75f && r->compliance < 0.60f) ||
                           (r->composure <= 0.08f && r->nervousness > 0.55f && (tactic == InterrogationTactic::Press || isCoercive)))) {
        rep.confessed = true;
        rep.falseConfession = true;
        police_.falseConfessionsLogged++;
        rep.text = "Okay, okay, I did it—I killed them by the diner alley—just stop hurting me!";
        rep.tellHint = "SYNTHETIC FALSE CONFESSION: Panic (" + std::to_string(static_cast<int>(r->panic * 100)) +
                       "%) overwhelmed Compliance (" + std::to_string(static_cast<int>(r->compliance * 100)) +
                       "%). Verify physical forensics before arresting!";
    } else if (r->composure <= 0.08f || r->compliance >= 0.72f) {
        if (r->isKillerAI) {
            rep.confessed = true;
            rep.text = "Fine! Yes, it was me! They thought nobody was watching — now you know!";
        } else if (!r->secrets.empty()) {
            r->secrets[0].exposed = true;
            rep.text = "I didn't kill anyone! I swear — here's the truth I was hiding: " + r->secrets[0].summary;
        }
    }

    RecordAction("interrogate", residentId, static_cast<int32_t>(tactic));
    return rep;
}

ActionResult HydeWorld::AccuseAndArrest(ActorId suspectId) {
    if (config_.role != Role::Detective) {
        return {false, "Only Detective mode files formal arrests.", "", kInvalidEvidence, 0};
    }
    Resident* suspect = FindResidentMutable(suspectId);
    if (!suspect || suspect->state != ResidentState::Alive) {
        return {false, "Suspect cannot be arrested.", "", kInvalidEvidence, 0};
    }

    // Require at least 2 collected traces or a confession/gold chain so arrests have weight
    int32_t hardClues = 0;
    for (const auto& ev : evidence_) {
        if (ev.collectedByPlayer && (ev.sourceActorId == suspectId || ev.plantedOnActorId == suspectId)) {
            hardClues++;
        }
    }
    if (hardClues < 1 && suspect->composure > 0.10f && !HasGoldChainForSuspect(suspectId)) {
        return {false, "Not enough evidence to convince DS Marsh to sign the arrest. Gather clues or link your corkboard.", "", kInvalidEvidence, 0};
    }

    suspect->state = ResidentState::Arrested;
    police_.arrestedActorId = suspectId;

    if (suspectId == killerAI_.killerActorId) {
        TriggerEnding(EndingType::DetectiveCaseClosed,
                      "Case closed. " + suspect->name + " was arrested on evidence that held in court. Redhook sleeps easier tonight.");
        return {true, endingSummary_, "", kInvalidEvidence, 0};
    } else {
        TriggerEnding(EndingType::DetectiveWrongMan,
                      "Wrong man. " + suspect->name + " took the fall while the real killer watched the precinct steps from across the street.");
        return {false, endingSummary_, "", kInvalidEvidence, 0};
    }
}

// =============================================================================
// Pass V50: Graded Arrest Warrant Form, Strike-Again Clock, Witness Audits & Cross-Case Ledger
// =============================================================================

WarrantGradeResult HydeWorld::SubmitGradedWarrant(const WarrantForm& form) {
    WarrantGradeResult res;
    res.citedExhibitId = form.corroboratingExhibitId;

    if (config_.role != Role::Detective) {
        res.verdictSummary = "Only Detective mode files formal graded arrest warrants.";
        return res;
    }
    Resident* suspect = FindResidentMutable(form.suspectId);
    if (!suspect || suspect->state != ResidentState::Alive) {
        res.verdictSummary = "Invalid or unavailable suspect on warrant form.";
        return res;
    }

    // Invariant: corroborating exhibit MUST trace to a real collected evidence record!
    const EvidenceRecord* citedEv = FindEvidence(form.corroboratingExhibitId);
    if (!citedEv || !citedEv->collectedByPlayer) {
        res.accepted = false;
        res.exhibitValid = false;
        res.grade = "F";
        res.breakdown = "REJECTED: Cited Exhibit #" + std::to_string(form.corroboratingExhibitId) + " is not a collected evidence record.";
        res.verdictSummary = "DS Marsh rejected the warrant — attach a real collected physical exhibit.";
        return res;
    }

    // Score Field 1: Suspect Identity (40 pts)
    res.suspectMatch = (form.suspectId == killerAI_.killerActorId);
    if (res.suspectMatch) res.score += 40;

    // Score Field 2: Murder Weapon / Method (20 pts)
    bool matchedWeapon = (form.murderWeapon != WeaponTag::None && form.murderWeapon == killerAI_.preferredMethod);
    if (!matchedWeapon && form.murderWeapon != WeaponTag::None) {
        for (const auto& r : residents_) {
            if (r.killedBy == killerAI_.killerActorId && r.fatalWeapon == form.murderWeapon) {
                matchedWeapon = true;
                break;
            }
        }
    }
    res.weaponMatch = matchedWeapon;
    if (res.weaponMatch) res.score += 20;

    // Score Field 3: Crime / Disposal Zone (20 pts)
    bool matchedZone = false;
    if (!form.crimeZoneId.empty()) {
        for (const auto& r : residents_) {
            if (r.killedBy == killerAI_.killerActorId && r.currentZoneId == form.crimeZoneId) {
                matchedZone = true;
                break;
            }
        }
        if (!matchedZone) {
            for (const auto& ev : evidence_) {
                if (ev.sourceActorId == killerAI_.killerActorId && ev.zoneId == form.crimeZoneId) {
                    matchedZone = true;
                    break;
                }
            }
        }
    }
    res.zoneMatch = matchedZone;
    if (res.zoneMatch) res.score += 20;

    // Score Field 4: Real Corroborating Exhibit Links Directly to Accused Suspect or Victim (20 pts)
    bool linksToSuspect = (citedEv->sourceActorId == form.suspectId || citedEv->plantedOnActorId == form.suspectId);
    if (!linksToSuspect && citedEv->victimActorId != kInvalidActor) {
        if (const Resident* v = FindResident(citedEv->victimActorId)) {
            if (v->killedBy == form.suspectId) linksToSuspect = true;
        }
    }
    res.exhibitValid = true;
    res.score += linksToSuspect ? 20 : 5;

    if (res.score >= 95) res.grade = "S";
    else if (res.score >= 80) res.grade = "A";
    else if (res.score >= 65) res.grade = "B";
    else if (res.score >= 50) res.grade = "C";
    else res.grade = "F";

    std::ostringstream bd;
    bd << "SCORE " << res.score << "/100 (GRADE " << res.grade << ") · "
       << "Suspect:" << (res.suspectMatch ? "MATCH" : "MISS")
       << " | Weapon:" << (res.weaponMatch ? "MATCH" : "MISS")
       << " | Scene:" << (res.zoneMatch ? "MATCH" : "MISS")
       << " | Exhibit #" << citedEv->id << ":" << (linksToSuspect ? "VERIFIED" : "WEAK");
    res.breakdown = bd.str();

    // Judge refuses weak paperwork (<40 pts & no direct link) so Detective must actually deduce!
    if (res.score < 40 && !linksToSuspect && !HasGoldChainForSuspect(form.suspectId)) {
        res.accepted = false;
        res.verdictSummary = "Warrant denied by magistrate (" + res.breakdown + "). Gather stronger corroboration.";
        warrantHistory_.push_back(res);
        RecordAction("submit_warrant_denied", form.suspectId, form.corroboratingExhibitId, res.grade);
        return res;
    }

    res.accepted = true;
    suspect->state = ResidentState::Arrested;
    police_.arrestedActorId = form.suspectId;
    warrantHistory_.push_back(res);
    RecordAction("submit_warrant", form.suspectId, form.corroboratingExhibitId, res.grade);

    if (res.suspectMatch) {
        res.solvedCorrectly = true;
        res.verdictSummary = "WARRANT EXECUTED [GRADE " + res.grade + " · " + std::to_string(res.score) + "/100] — " +
                             suspect->name + " convicted on verified physical evidence (" + citedEv->summary + ").";
        PublishLedgerArticle("REDHOOK KILLER CONVICTED — GRADE " + res.grade + " CASE CLOSED",
                             res.verdictSummary, -0.35f);
        TriggerEnding(EndingType::DetectiveCaseClosed, res.verdictSummary);
    } else {
        res.solvedCorrectly = false;
        police_.precinctMorale = std::max(0.0f, police_.precinctMorale - 0.22f);
        res.verdictSummary = "WRONGFUL ARREST [GRADE " + res.grade + " · " + std::to_string(res.score) + "/100] — " +
                             suspect->name + " was framed or misidentified. Precinct Morale plunged!";
        PublishLedgerArticle("PRECINCT SCANDAL: WRONG SUSPECT BOOKED IN REDHOOK KILLINGS",
                             res.verdictSummary, 0.32f);
        TriggerEnding(EndingType::DetectiveWrongMan, res.verdictSummary);
    }
    return res;
}

int32_t HydeWorld::SecondsUntilNextStrike() const {
    if (config_.role != Role::Detective || killerAI_.killsCommitted >= 4) return -1;
    const Resident* killer = FindResident(killerAI_.killerActorId);
    if (!killer || killer->state != ResidentState::Alive) return -1;
    return std::max(0, static_cast<int32_t>(killerAI_.nextKillWindowTick - simTick_));
}

bool HydeWorld::IsStrikeImminent() const {
    const int32_t rem = SecondsUntilNextStrike();
    return rem >= 0 && rem <= 4 * kSecondsPerHour;
}

std::vector<WitnessBeliefAudit> HydeWorld::InspectWitnessMemories(ActorId residentId) const {
    std::vector<WitnessBeliefAudit> out;
    for (const auto& r : residents_) {
        if (residentId != kInvalidActor && r.id != residentId) continue;
        for (const auto& m : r.memories) {
            WitnessBeliefAudit a;
            a.witnessId = r.id;
            a.witnessName = r.name;
            a.memoryId = m.id;
            a.believedSubjectId = m.subjectActorId;
            a.observedDisguise = m.observedDisguise;
            a.zoneId = m.zoneId;
            a.eventKind = m.eventKind;
            a.summary = m.summary;
            a.confidence = m.confidence;
            a.sawFace = m.sawFace;
            a.sawCoatOnly = m.sawCoatOnly;
            a.heardOnly = m.heardOnly;
            a.occlusionBlocked = m.occlusionBlocked;
            a.distorted = m.distorted;
            out.push_back(std::move(a));
        }
    }
    return out;
}

std::vector<PersistentCaseTrace> HydeWorld::ExtractCarryOverTraces() const {
    std::vector<PersistentCaseTrace> carried;
    // Preserve prior traces up to 3 cases back (Case N -> N+3 Blood Money horizon!)
    for (const auto& prev : priorCaseTraces_) {
        if ((caseNumber_ + 1) - prev.caseNumber <= 3) {
            carried.push_back(prev);
        }
    }
    for (const auto& ev : evidence_) {
        if (carried.size() >= 6) break;
        if (ev.cleanedWithBleach && ev.luminolVisibility < 0.4f) continue;
        if (ev.kind == EvidenceKind::DroppedItem || ev.kind == EvidenceKind::CctvClip ||
            ev.kind == EvidenceKind::PhoneVideo || ev.kind == EvidenceKind::BloodSpatter ||
            ev.kind == EvidenceKind::Fingerprint) {
            PersistentCaseTrace tr;
            tr.caseNumber = caseNumber_;
            tr.traceKind = (ev.kind == EvidenceKind::DroppedItem) ? "dropped_weapon"
                         : (ev.kind == EvidenceKind::CctvClip)    ? "bodega_vhs"
                         : (ev.kind == EvidenceKind::PhoneVideo)  ? "viral_clip"
                         : "uncleaned_trace";
            tr.zoneId = ev.zoneId;
            tr.summary = "Case #" + std::to_string(caseNumber_) + ": " + ev.summary;
            tr.weaponTag = ev.weaponTag;
            tr.suspicionDelta = (ev.kind == EvidenceKind::PhoneVideo || ev.kind == EvidenceKind::CctvClip) ? 0.16f : 0.10f;
            carried.push_back(std::move(tr));
        }
    }
    return carried;
}

void HydeWorld::ImportPriorCaseTraces(const std::vector<PersistentCaseTrace>& traces, int32_t nextCaseNumber) {
    caseNumber_ = std::max(1, nextCaseNumber);
    priorCaseTraces_.clear();
    float totalSuspicion = 0.0f;
    for (const auto& tr : traces) {
        if (caseNumber_ - tr.caseNumber > 3) continue;  // Expire traces older than 3 cases
        priorCaseTraces_.push_back(tr);
        totalSuspicion += tr.suspicionDelta;

        // Materialize each carried-over trace as a real cold-case Document clue in the current case!
        EvidenceRecord cold;
        cold.kind = EvidenceKind::Document;
        cold.chainRole = ChainRole::Corroborating;
        cold.weaponTag = tr.weaponTag;
        cold.zoneId = tr.zoneId.empty() ? "precinct_lobby" : tr.zoneId;
        cold.pos = {0.0f, 0.0f, 0.0f};
        cold.sourceActorId = (config_.role == Role::Detective) ? killerAI_.killerActorId : kPlayerId;
        cold.createdTick = simTick_;
        cold.discoveredByPlayer = true;
        cold.collectedByPlayer = (config_.role == Role::Detective);
        cold.summary = "Prior Ledger Match — " + tr.summary;
        cold.forensicDetail = "Cross-case evidence persisted from Case #" + std::to_string(tr.caseNumber) +
                              " (" + tr.traceKind + ") via Redhook Ledger archive.";
        AddEvidence(cold);
    }

    if (!priorCaseTraces_.empty()) {
        police_.pressPressure = std::min(1.0f, police_.pressPressure + std::min(0.40f, totalSuspicion));
        if (config_.role == Role::Killer) {
            police_.dolanSuspicionOfPlayer = std::min(0.85f, police_.dolanSuspicionOfPlayer + std::min(0.35f, totalSuspicion));
        }
        PublishLedgerArticle(
            "COLD CASE MATCH (CASE #" + std::to_string(caseNumber_) + "): PRIOR EVIDENCE SURFACES",
            "Redhook Ledger archive linked " + std::to_string(priorCaseTraces_.size()) +
                " unresolved trace(s) from prior cases (" + priorCaseTraces_.front().summary + ").",
            0.18f);
    }
}

// =============================================================================
// Corkboard (Pins, Red Contradictions, Gold 3-Link Chains)
// =============================================================================

PinId HydeWorld::PinPersonToCorkboard(ActorId actorId) {
    for (const auto& p : pins_) {
        if (p.category == "person" && p.refActorId == actorId) return p.id;
    }
    const Resident* r = FindResident(actorId);
    if (!r) return 0;
    CorkboardPin pin;
    pin.id = nextPinId_++;
    pin.category = "person";
    pin.label = r->name;
    pin.detail = r->roleTitle + (r->alibiChecked ? " · Alibi logged" : "");
    pin.refActorId = actorId;
    pin.boardX = 0.14f + static_cast<float>((pin.id * 17) % 72) / 100.0f;
    pin.boardY = 0.18f + static_cast<float>((pin.id * 29) % 24) / 100.0f;
    pins_.push_back(pin);
    return pin.id;
}

PinId HydeWorld::PinEvidenceToCorkboard(EvidenceId evidenceId) {
    for (const auto& p : pins_) {
        if (p.category == "evidence" && p.refEvidenceId == evidenceId) return p.id;
    }
    const EvidenceRecord* ev = FindEvidence(evidenceId);
    if (!ev) return 0;
    CorkboardPin pin;
    pin.id = nextPinId_++;
    pin.category = "evidence";
    pin.label = ev->summary;
    pin.detail = ev->forensicDetail;
    pin.refEvidenceId = evidenceId;
    pin.refActorId = (ev->plantedOnActorId != kInvalidActor) ? ev->plantedOnActorId : ev->sourceActorId;
    pin.chainRole = ev->chainRole;
    pin.boardX = 0.12f + static_cast<float>((pin.id * 23) % 76) / 100.0f;
    pin.boardY = 0.48f + static_cast<float>((pin.id * 31) % 40) / 100.0f;
    pins_.push_back(pin);
    return pin.id;
}

ActionResult HydeWorld::LinkCorkboardPins(PinId a, PinId b) {
    if (a == b) return {false, "Select two different cards.", "", kInvalidEvidence, 0};
    const CorkboardPin* pa = nullptr;
    const CorkboardPin* pb = nullptr;
    for (const auto& p : pins_) {
        if (p.id == a) pa = &p;
        if (p.id == b) pb = &p;
    }
    if (!pa || !pb) return {false, "Pin not found.", "", kInvalidEvidence, 0};

    CorkboardThread th;
    th.fromPin = a;
    th.toPin = b;

    // Detect contradiction (linking two pins pointing to conflicting suspects) vs corroboration
    if (pa->refActorId != kInvalidActor && pb->refActorId != kInvalidActor && pa->refActorId != pb->refActorId) {
        th.isContradiction = true;
        th.note = "Contradiction — stories conflict!";
    } else {
        th.note = "Linked thread";
    }
    threads_.push_back(th);

    // Check if any suspect now has a verified 3-fact chain (Means + Motive + Opportunity) → turn threads GOLD!
    ActorId subject = (pa->category == "person") ? pa->refActorId : pb->refActorId;
    if (subject != kInvalidActor && HasGoldChainForSuspect(subject)) {
        for (auto& t : threads_) {
            const CorkboardPin* t1 = nullptr;
            const CorkboardPin* t2 = nullptr;
            for (const auto& p : pins_) {
                if (p.id == t.fromPin) t1 = &p;
                if (p.id == t.toPin) t2 = &p;
            }
            if (t1 && t2 && !t.isContradiction &&
                (t1->refActorId == subject || t2->refActorId == subject)) {
                t.isGoldChain = true;
            }
        }
        return {true, "GOLD CHAIN LOCKED: Means, Motive & Opportunity connected!", "", kInvalidEvidence, 0};
    }

    return {true, th.isContradiction ? "Contradiction flagged in arterial red!" : "Thread pinned.", "", kInvalidEvidence, 0};
}

bool HydeWorld::HasGoldChainForSuspect(ActorId suspectId) const {
    bool hasMeans = false, hasMotive = false, hasOpp = false;
    int32_t linkedCount = 0;
    for (const auto& t : threads_) {
        if (t.isContradiction) continue;
        const CorkboardPin* p1 = nullptr;
        const CorkboardPin* p2 = nullptr;
        for (const auto& p : pins_) {
            if (p.id == t.fromPin) p1 = &p;
            if (p.id == t.toPin) p2 = &p;
        }
        if (!p1 || !p2) continue;
        const CorkboardPin* evPin = nullptr;
        if (p1->refActorId == suspectId && p2->category == "evidence" && p2->refActorId == suspectId) evPin = p2;
        else if (p2->refActorId == suspectId && p1->category == "evidence" && p1->refActorId == suspectId) evPin = p1;
        if (evPin) {
            linkedCount++;
            if (evPin->chainRole == ChainRole::Means) hasMeans = true;
            if (evPin->chainRole == ChainRole::Motive) hasMotive = true;
            if (evPin->chainRole == ChainRole::Opportunity) hasOpp = true;
        }
    }
    return (hasMeans && hasMotive && hasOpp) || linkedCount >= 3;
}

// =============================================================================
// Contextual Nearby Action Discovery (Drives Hitman-style 3D Prompts)
// =============================================================================

std::vector<ContextAction> HydeWorld::GetAvailableActionsNearPlayer(float maxRange) const {
    std::vector<ContextAction> out;
    auto push = [&](ContextActionKind kind, int32_t tid, int32_t sid,
                    const std::string& label, const std::string& sub, float d, bool danger) {
        out.push_back({kind, tid, sid, label, sub, d, danger});
    };

    // 1. If driving a vehicle, offer Exit Vehicle + Dump Trunk if carrying a body!
    if (player_.drivingVehicleId != kInvalidVehicle) {
        push(ContextActionKind::ExitVehicle, player_.drivingVehicleId, -1, "Exit Vehicle", "Step out onto the street", 0.0f, false);
        for (const auto& v : vehicles_) {
            if (v.id == player_.drivingVehicleId && v.trunkBodyId != kInvalidActor) {
                push(ContextActionKind::DumpVehicleTrunk, v.id, v.trunkBodyId, "Dump Trunk Body", "Dispose at piers, pour pit, or street", 0.2f, true);
            }
        }
        return out;
    }

    // 1b. If currently dragging a body, always offer Drop Body
    if (player_.draggingBodyId != kInvalidActor) {
        push(ContextActionKind::DropBody, player_.draggingBodyId, -1, "Drop Body", "Release dragged body", 0.0f, false);
    }

    // 1c. Nearby Drivable Vehicles (GTA freedom + Trunk Body Stashing!)
    for (const auto& v : vehicles_) {
        if (v.occupiedByPlayer || std::abs(v.pos.y - player_.pos.y) > 2.0f) continue;
        float d = v.pos.Dist2D(player_.pos);
        if (d <= maxRange + 0.8f) {
            push(ContextActionKind::EnterVehicle, v.id, -1, "Drive · " + v.name,
                 v.isPolice ? "Stealing cruiser triggers Task Force APB" : "Drive across Redhook avenues", d, v.isPolice);
            if (player_.draggingBodyId != kInvalidActor && v.trunkBodyId == kInvalidActor) {
                push(ContextActionKind::StashBodyInTrunk, v.id, player_.draggingBodyId, "Stash Body in Trunk · " + v.name,
                     "Hide & transport corpse (leaves fibres)", d, true);
            } else if (v.trunkBodyId != kInvalidActor) {
                push(ContextActionKind::DumpVehicleTrunk, v.id, v.trunkBodyId, "Dump Trunk · " + v.name,
                     "Unload concealed body", d, true);
            }
        }
    }

    // 2. Nearby Residents (Alive or Dead)
    for (const auto& r : residents_) {
        if (std::abs(r.pos.y - player_.pos.y) > 2.6f) continue;
        float d = r.pos.Dist2D(player_.pos);
        if (d > maxRange) continue;

        if (r.state == ResidentState::Alive) {
            push(ContextActionKind::Talk, r.id, -1, "Talk · " + r.name, r.roleTitle, d, false);
            if (!r.scheduleLearnedByPlayer) {
                push(ContextActionKind::Stalk, r.id, -1, "Log Routine · " + r.name, "Observe schedule into journal", d, false);
            }
            if (config_.role == Role::Detective) {
                push(ContextActionKind::Interrogate, r.id, -1, "Interrogate · " + r.name, "Press / Evidence / Bluff", d, false);
            }
            if (config_.role == Role::Killer || config_.role == Role::FreeLife) {
                const WorldProp* eq = FindProp(player_.equippedPropId);
                std::string wName = (eq && eq->weaponTag != WeaponTag::None) ? eq->name : "Blunt Strike";
                push(ContextActionKind::Attack, r.id, -1, "Strike (" + wName + ") · " + r.name, "Lethal — leaves wounds & spatter", d, true);
                const ZoneDef* z = GetZone(r.currentZoneId);
                if (z && z->isRooftop) {
                    push(ContextActionKind::PushFromHeight, r.id, -1, "Push Off Roof · " + r.name, "Stage fatal fall", d, true);
                }
                if (player_.equippedPropId != kInvalidProp) {
                    push(ContextActionKind::PlantEvidence, player_.equippedPropId, r.id,
                         "Plant Item on " + r.name, "Frame suspect / sabotage", d, true);
                }
                if (!r.isPolice && (r.suspicionOfPlayer > 0.15f || !r.memories.empty())) {
                    push(ContextActionKind::BribeResident, r.id, -1, "Bribe ($40) · " + r.name, "Buy silence & clear witness memory", d, true);
                    push(ContextActionKind::IntimidateResident, r.id, -1, "Intimidate · " + r.name, "Silence witness (raises district fear)", d, true);
                }
            }
        } else if (r.state == ResidentState::Dead) {
            if (player_.draggingBodyId == kInvalidActor) {
                push(ContextActionKind::DragBody, r.id, -1, "Drag Body · " + r.name, "Move out of sight", d, true);
            }
            if (config_.role == Role::Detective) {
                push(ContextActionKind::ExamineTod, r.id, -1, "Examine Time of Death · " + r.name, "Temp, rigor & lividity", d, false);
            }
        }
    }

    // 3. Nearby Props (Weapons, Disguises, Locks, Hazards, Disposal Containers, Breakers)
    for (const auto& p : props_) {
        if (p.pickedUp || std::abs(p.pos.y - player_.pos.y) > 2.6f) continue;
        float d = p.pos.Dist2D(player_.pos);
        if (d > maxRange + 1.0f) continue;

        if (p.isLocked) {
            push(ContextActionKind::PickLock, p.id, -1, "Pick Lock · " + p.name, "Quiet — leaves micro tool marks", d, true);
            push(ContextActionKind::ForceLockLoud, p.id, -1, "Force Open · " + p.name, "Instant — loud noise alerts witnesses", d, true);
        } else if ((p.tags & (kTagSharp | kTagBlunt | kTagGarrotte | kTagPoisonous | kTagCleaning | kTagGloves | kTagDocument | kTagCallingCard))) {
            push(ContextActionKind::PickUp, p.id, -1, "Take · " + p.name, p.description, d, false);
        } else if (p.tags & kTagDisguise) {
            push(ContextActionKind::EquipDisguise, p.id, -1, "Wear · " + p.name, DisguiseName(p.disguiseGrant), d, false);
        }

        if ((p.tags & kTagPowerBreaker) && !p.isLocked) {
            push(ContextActionKind::CutPower, p.powerCircuitId, p.id, "Cut Power · " + p.name, "Blinds district CCTV (2h)", d, true);
        }
        if ((p.tags & (kTagHeightRail | kTagElectrical)) && !p.isTampered) {
            push(ContextActionKind::Tamper, p.id, -1, "Tamper · " + p.name, "Stage lethal accident", d, true);
        }
        if ((p.tags & kTagFoodDrink) && !p.isPoisoned) {
            push(ContextActionKind::Poison, p.id, -1, "Dose · " + p.name, "Slip poison into drink", d, true);
        }
        if ((p.tags & kTagFlammable) && !p.isBurning) {
            push(ContextActionKind::SetFire, p.id, -1, "Ignite · " + p.name, "Create fire & evacuation", d, true);
        }
        if (player_.draggingBodyId != kInvalidActor) {
            if (p.tags & (kTagConcretePour | kTagWaterRiver)) {
                push(ContextActionKind::DisposeBody, p.id, -1, "Dispose Body · " + p.name, p.description, d, true);
            } else if (p.tags & kTagContainer && p.hiddenBodyId == kInvalidActor) {
                push(ContextActionKind::HideBody, p.id, -1, "Hide Body · " + p.name, p.description, d, true);
            }
        }
    }

    // 4. Nearby Evidence (Clean for Killer, Inspect/Forensics for Detective)
    for (const auto& ev : evidence_) {
        if (std::abs(ev.pos.y - player_.pos.y) > 2.6f) continue;
        float d = ev.pos.Dist2D(player_.pos);
        if (d > maxRange) continue;
        if (ev.nakedEyeVisibility <= 0.05f && !ev.discoveredByPlayer) continue;

        if ((ev.kind == EvidenceKind::BloodPool || ev.kind == EvidenceKind::BloodSpatter || ev.kind == EvidenceKind::Footprint) &&
            ev.nakedEyeVisibility > 0.1f && config_.role != Role::Detective) {
            push(ContextActionKind::CleanBlood, ev.id, -1, "Clean Blood · " + ev.summary, "Bleach hides from eye (not luminol)", d, false);
        }
        if (!ev.collectedByPlayer && config_.role == Role::Detective) {
            push(ContextActionKind::InspectEvidence, ev.id, -1, "Bag & Tag · " + ev.summary, ev.forensicDetail, d, false);
        }
        if (config_.role == Role::Detective && (ev.kind == EvidenceKind::BloodSpatter || ev.kind == EvidenceKind::BloodPool) && !ev.spatterAnalyzed) {
            push(ContextActionKind::AnalyzeSpatter, ev.id, -1, "Analyze Spatter · " + ev.summary, "Reconstruct angle & weapon", d, false);
        }
        if (config_.role == Role::Detective && ev.kind == EvidenceKind::Fingerprint && !ev.collectedByPlayer) {
            push(ContextActionKind::DustPrints, ev.id, -1, "Dust Prints · " + ev.summary, "Lift latent ridges", d, false);
        }
    }

    // 5. Nearby CCTV Cameras
    for (const auto& cam : cameras_) {
        float d = cam.pos.Dist2D(player_.pos);
        if (d > maxRange + 2.5f) continue;
        if (config_.role == Role::Detective) {
            push(ContextActionKind::PullCctv, cam.id, -1, "Pull CCTV · " + cam.name, "Check clips before 72h overwrite", d, false);
        } else if (!cam.tapesDestroyed) {
            push(ContextActionKind::DestroyCctv, cam.id, -1, "Disable CCTV · " + cam.name, "Erase footage & blind cam", d, true);
        }
    }

    // 6. Vertical Routes, Subway, Ferry, Sleep, Daily Obligation
    if (player_.currentZoneId == "college_courtyard" || player_.currentZoneId == "college_dorm") {
        push(ContextActionKind::ClimbRoute, 1, -1, "Climb to Corliss Rooftop", "Service stair / fire escape", 1.0f, false);
    } else if (player_.currentZoneId == "college_roof") {
        push(ContextActionKind::ClimbRoute, 2, -1, "Descend to Corliss Courtyard", "Back stair down", 1.0f, false);
    }
    if (player_.currentZoneId == "ashgrove_street" || player_.currentZoneId == "player_flat") {
        push(ContextActionKind::ClimbRoute, 3, -1, "Climb Ashgrove Fire Escape", "Reach brownstone roofs", 1.0f, false);
    } else if (player_.currentZoneId == "ashgrove_roof") {
        push(ContextActionKind::ClimbRoute, 4, -1, "Descend to Ashgrove Street", "Fire escape down", 1.0f, false);
    }
    if (player_.currentZoneId == "ravenhill_park") {
        push(ContextActionKind::RideSubway, 1, -1, "Enter Ravenhill Subway", "Descend to platform", 1.5f, false);
    } else if (player_.currentZoneId == "cutters_row") {
        push(ContextActionKind::RideSubway, 2, -1, "Enter Cutter's Row Subway", "Descend to platform", 1.5f, false);
    } else if (player_.currentZoneId == "subway_ravenhill") {
        push(ContextActionKind::RideSubway, 3, -1, "Train → Cutter's Row Station", "2 stops ($3 cash)", 1.0f, false);
        push(ContextActionKind::RideSubway, 4, -1, "Tunnel → Closed Ghost Station", "Walk service tracks", 1.0f, false);
        push(ContextActionKind::ClimbRoute, 5, -1, "Exit to Ravenhill Park", "Street stairs", 1.0f, false);
    } else if (player_.currentZoneId == "subway_cutters") {
        push(ContextActionKind::RideSubway, 5, -1, "Train → Ravenhill Park Station", "2 stops ($3 cash)", 1.0f, false);
        push(ContextActionKind::RideSubway, 4, -1, "Tunnel → Closed Ghost Station", "Walk service tracks", 1.0f, false);
        push(ContextActionKind::ClimbRoute, 6, -1, "Exit to Cutter's Row", "Street stairs", 1.0f, false);
    } else if (player_.currentZoneId == "subway_ghost") {
        push(ContextActionKind::RideSubway, 3, -1, "Walk Tunnel → Cutter's Row Station", "Service track", 1.0f, false);
        push(ContextActionKind::RideSubway, 5, -1, "Walk Tunnel → Ravenhill Station", "Service track", 1.0f, false);
    }

    if (player_.currentZoneId == "player_flat" || player_.currentZoneId == "college_dorm") {
        push(ContextActionKind::SleepAtHome, 6, -1, "Sleep (6 Hours)", "Rest & lower stress", 1.2f, false);
    }
    if (player_.currentZoneId == player_.obligationZoneId && !player_.obligationCompletedToday) {
        push(ContextActionKind::AttendObligation, 0, -1, "Attend Shift / Class", "Maintain your double life", 1.0f, false);
    }
    if (player_.currentZoneId == "waterfront_piers" && config_.role == Role::Killer) {
        push(ContextActionKind::BoardFerry, 0, -1, "Board Blackwater Ferry", "Escape Redhook (ends life)", 2.0f, false);
    }
    // 7. Civic Life, Local Stores, Fake Police Tip Diversion & Candlelight Memorial Shrines
    if (player_.currentZoneId == "sals_diner") {
        push(ContextActionKind::BuySupply, 1, -1, "Buy Black Coffee ($5)", "Lower stress & blend with regulars", 1.2f, false);
    }
    if (player_.currentZoneId == "corner_shop") {
        push(ContextActionKind::BuySupply, 2, -1, "Buy Latex Gloves ($15)", "Prevent prints (leaves store receipt)", 1.2f, false);
    }
    if (config_.role == Role::Killer || config_.role == Role::FreeLife) {
        push(ContextActionKind::CallFakeTip, 0, -1, "Call Fake 911 Tip", "Divert patrols to Ravenhill (cell ping)", 3.5f, true);
    }
    for (const auto& m : memorials_) {
        float d = m.pos.Dist2D(player_.pos);
        if (d <= maxRange + 1.0f && std::abs(m.pos.y - player_.pos.y) < 2.5f) {
            push(ContextActionKind::PayRespects, m.id, -1, "Light Candle · " + m.victimName + "'s Memorial",
                 "Mourn with bystanders (watch Dolan)", d, false);
        }
    }

    std::sort(out.begin(), out.end(), [](const ContextAction& a, const ContextAction& b) {
        return a.distance < b.distance;
    });
    if (out.size() > 8) out.resize(8);
    return out;
}

ActionResult HydeWorld::PerformContextAction(const ContextAction& action) {
    switch (action.kind) {
        case ContextActionKind::PickUp: return PickUpProp(action.targetId);
        case ContextActionKind::EquipDisguise: return PickUpProp(action.targetId);
        case ContextActionKind::PickLock: return PickLock(action.targetId);
        case ContextActionKind::Tamper: return TamperProp(action.targetId);
        case ContextActionKind::Poison: return PoisonProp(action.targetId);
        case ContextActionKind::SetFire: return SetPropOnFire(action.targetId);
        case ContextActionKind::CutPower: return CutPowerCircuit(action.targetId);
        case ContextActionKind::Attack: return AttackResident(action.targetId);
        case ContextActionKind::PushFromHeight: return PushResidentFromHeight(action.targetId);
        case ContextActionKind::DragBody: return StartDraggingBody(action.targetId);
        case ContextActionKind::DropBody: return DropDraggedBody();
        case ContextActionKind::HideBody: return HideBodyInProp(action.targetId);
        case ContextActionKind::DisposeBody: return DisposeBody(action.targetId);
        case ContextActionKind::CleanBlood: {
            bool hasBleach = false;
            for (PropId id : player_.inventory) {
                const WorldProp* p = FindProp(id);
                if (p && (p->tags & kTagCleaning)) { hasBleach = true; break; }
            }
            return CleanBloodEvidence(action.targetId, hasBleach);
        }
        case ContextActionKind::PlantEvidence: return PlantEvidenceOnResident(action.targetId, action.secondaryId);
        case ContextActionKind::InspectEvidence: return InspectEvidence(action.targetId);
        case ContextActionKind::LuminolSpray: return SprayLuminolNearPlayer();
        case ContextActionKind::UvInspect: return ScanUvNearPlayer();
        case ContextActionKind::DustPrints: return DustFingerprints(action.targetId);
        case ContextActionKind::AnalyzeSpatter: return AnalyzeBloodSpatter(action.targetId);
        case ContextActionKind::ExamineTod: return ExamineTimeOfDeath(action.targetId);
        case ContextActionKind::PullCctv: return PullCctvFootage(action.targetId);
        case ContextActionKind::DestroyCctv: return DestroyCctvTapes(action.targetId);
        case ContextActionKind::Stalk: return StalkResident(action.targetId);
        case ContextActionKind::SleepAtHome: return SleepHours(action.targetId > 0 ? action.targetId : 6);
        case ContextActionKind::AttendObligation: return AttendDailyObligation();
        case ContextActionKind::BoardFerry: return BoardFerryToLeave();
        case ContextActionKind::ClimbRoute:
            if (action.targetId == 1) return ClimbVerticalRoute("college_roof");
            if (action.targetId == 2) return ClimbVerticalRoute("college_courtyard");
            if (action.targetId == 3) return ClimbVerticalRoute("ashgrove_roof");
            if (action.targetId == 4) return ClimbVerticalRoute("ashgrove_street");
            if (action.targetId == 5) return ClimbVerticalRoute("ravenhill_park");
            return ClimbVerticalRoute("cutters_row");
        case ContextActionKind::RideSubway:
            if (action.targetId == 1 || action.targetId == 5) return RideSubway("subway_ravenhill");
            if (action.targetId == 2 || action.targetId == 3) return RideSubway("subway_cutters");
            return RideSubway("subway_ghost");
        case ContextActionKind::EnterVehicle:
            return EnterVehicle(action.targetId);
        case ContextActionKind::ExitVehicle:
            return ExitVehicle();
        case ContextActionKind::HideInShadows:
            return ToggleHideInShadows();
        case ContextActionKind::PhotographScene:
            return PhotographNearby();
        case ContextActionKind::ThrowDistraction:
            return ThrowDistraction({player_.pos.x + std::sin(player_.yawRad) * 6.0f,
                                     player_.pos.y,
                                     player_.pos.z + std::cos(player_.yawRad) * 6.0f});
        case ContextActionKind::StashBodyInTrunk:
            return StashBodyInVehicle(action.targetId);
        case ContextActionKind::DumpVehicleTrunk:
            return DumpVehicleTrunk(action.targetId);
        case ContextActionKind::BribeResident:
            return BribeResident(action.targetId);
        case ContextActionKind::IntimidateResident:
            return IntimidateResident(action.targetId);
        case ContextActionKind::CallFakeTip:
            return CallFakePoliceTip(player_.currentZoneId == "ravenhill_park" ? "waterfront_piers" : "ravenhill_park");
        case ContextActionKind::BuySupply:
            return BuyLocalSupply(action.targetId == 1 ? "coffee" : "gloves");
        case ContextActionKind::PayRespects:
            return PayRespectsAtMemorial(action.targetId);
        case ContextActionKind::ForceLockLoud:
            return ForceLockLoud(action.targetId);
        default:
            return {false, "Open the dialogue/interrogation UI for this action.", "", kInvalidEvidence, 0};
    }
}

// Lookup helpers
std::string HydeWorld::FindZoneAt(const Vec3& pos) const {
    // Select the smallest-volume matching zone so nested interiors (Sal's Diner, Flat 2B, Corner Store)
    // take precedence over enclosing street zones (Cutter's Row, Ashgrove Heights).
    std::string bestId = zones_.empty() ? "redhook_avenue" : zones_.back().id;
    float bestVol = 1e18f;
    for (const auto& z : zones_) {
        if (pos.x >= z.minBounds.x && pos.x <= z.maxBounds.x &&
            pos.y >= z.minBounds.y && pos.y <= z.maxBounds.y &&
            pos.z >= z.minBounds.z && pos.z <= z.maxBounds.z) {
            float vol = (z.maxBounds.x - z.minBounds.x) *
                        (z.maxBounds.y - z.minBounds.y) *
                        (z.maxBounds.z - z.minBounds.z);
            if (vol < bestVol) {
                bestVol = vol;
                bestId = z.id;
            }
        }
    }
    return bestId;
}

std::string HydeWorld::ZoneDisplayName(const std::string& zoneId) const {
    const ZoneDef* z = GetZone(zoneId);
    return z ? z->name : zoneId;
}

const ZoneDef* HydeWorld::GetZone(const std::string& zoneId) const {
    for (const auto& z : zones_) if (z.id == zoneId) return &z;
    return nullptr;
}

const Resident* HydeWorld::FindResident(ActorId id) const {
    for (const auto& r : residents_) if (r.id == id) return &r;
    return nullptr;
}

Resident* HydeWorld::FindResidentMutable(ActorId id) {
    for (auto& r : residents_) if (r.id == id) return &r;
    return nullptr;
}

const WorldProp* HydeWorld::FindProp(PropId id) const {
    for (const auto& p : props_) if (p.id == id) return &p;
    return nullptr;
}

WorldProp* HydeWorld::FindPropMutable(PropId id) {
    for (auto& p : props_) if (p.id == id) return &p;
    return nullptr;
}

const EvidenceRecord* HydeWorld::FindEvidence(EvidenceId id) const {
    for (const auto& e : evidence_) if (e.id == id) return &e;
    return nullptr;
}

EvidenceRecord* HydeWorld::FindEvidenceMutable(EvidenceId id) {
    for (auto& e : evidence_) if (e.id == id) return &e;
    return nullptr;
}

const CctvCamera* HydeWorld::FindCamera(CameraId id) const {
    for (const auto& c : cameras_) if (c.id == id) return &c;
    return nullptr;
}

CctvCamera* HydeWorld::FindCameraMutable(CameraId id) {
    for (auto& c : cameras_) if (c.id == id) return &c;
    return nullptr;
}

// =============================================================================
// Master Spec Systems: Jekyll <-> Hyde Metabolism, 6-Recipe Alchemy,
// 5 Industrial Traps, 4-Layer Anatomical Trauma & Forensic Causality DAG
// =============================================================================

bool HydeWorld::IsPlayerScentMasked() const {
    return metabolism_.scentMaskedUntilTick > 0 && simTick_ < metabolism_.scentMaskedUntilTick;
}

ActionResult HydeWorld::AdjustSerumLevel(float deltaSerum) {
    if (metabolism_.phase == SerumPhase::MetabolicCrash && deltaSerum > 0.0f) {
        return {false, "Metabolic Crash active — cannot surge back into Hyde until tremors subside.", "", kInvalidEvidence, 0};
    }
    metabolism_.serumLevel = std::clamp(metabolism_.serumLevel + deltaSerum, 0.0f, 100.0f);
    if (metabolism_.serumLevel >= 85.0f) metabolism_.phase = SerumPhase::ApexHyde;
    else if (metabolism_.serumLevel >= 60.0f) metabolism_.phase = SerumPhase::NascentHyde;
    else if (metabolism_.serumLevel >= 30.0f) metabolism_.phase = SerumPhase::VolatileJekyll;
    else metabolism_.phase = SerumPhase::StableJekyll;

    const float t = metabolism_.serumLevel / 100.0f;
    metabolism_.bodyMassKg = 72.0f + 46.0f * t;
    metabolism_.skeletalScale = 1.0f + 0.14f * t;
    metabolism_.heartbeatBpm = 70.0f + 145.0f * t;
    metabolism_.uvSweatActive = (metabolism_.phase == SerumPhase::ApexHyde);

    EvidenceId created = kInvalidEvidence;
    if (metabolism_.uvSweatActive) {
        EvidenceRecord sw;
        sw.kind = EvidenceKind::Residue;
        sw.chainRole = ChainRole::Opportunity;
        sw.zoneId = player_.currentZoneId;
        sw.pos = player_.pos;
        const ZoneDef* z = GetZone(player_.currentZoneId);
        sw.isIndoor = z ? z->isIndoor : false;
        sw.sourceActorId = kPlayerId;
        sw.createdTick = simTick_;
        sw.nakedEyeVisibility = 0.08f;
        sw.luminolVisibility = 0.85f;
        sw.uvVisible = true;
        sw.bootWeightKg = metabolism_.bodyMassKg;
        sw.chemicalSignature = "CHEM-06 UV-Reactive Hyper-Adrenal Sweat";
        sw.summary = "Fluorescent mutagen sweat residue";
        sw.forensicDetail = "395nm UV reveals elevated catecholamine sweat & 118kg stride pressure.";
        created = AddEvidence(sw);
    }

    RecordAction("serum_adjust", static_cast<int32_t>(metabolism_.serumLevel));
    return {true, std::string("Metabolic phase: ") + SerumPhaseName(metabolism_.phase) +
                  " (" + std::to_string(static_cast<int>(metabolism_.serumLevel)) + "% serum, " +
                  std::to_string(static_cast<int>(metabolism_.heartbeatBpm)) + " BPM)",
            metabolism_.phase == SerumPhase::ApexHyde ? "“Bones popping. Heart at 210. Let them hear it.”" : "",
            created, 0};
}

ActionResult HydeWorld::CraftAlchemyCompound(AlchemyCompound compound) {
    // Each recipe consumes specific scavenged precursors deterministically
    int32_t needAlk = 0, needSolv = 0, needReag = 0;
    switch (compound) {
        case AlchemyCompound::NeuroLaudanum:     needAlk = 1; needReag = 1; break;
        case AlchemyCompound::FluorosulfuricAcid:needSolv = 1; needReag = 1; break;
        case AlchemyCompound::WhitePhosphorusGel:needSolv = 1; needAlk = 1; break;
        case AlchemyCompound::CurareNightshade:  needAlk = 1; break;
        case AlchemyCompound::CarbonAmmoniaWash: needSolv = 1; break;
        case AlchemyCompound::CrimsonSurge:      needReag = 1; needAlk = 1; break;
    }
    if (metabolism_.precursorAlkaloids < needAlk ||
        metabolism_.precursorSolvents < needSolv ||
        metabolism_.precursorReagents < needReag) {
        return {false, "Insufficient chemical precursors to synthesize " + std::string(AlchemyCompoundName(compound)) + ".", "", kInvalidEvidence, 0};
    }
    metabolism_.precursorAlkaloids -= needAlk;
    metabolism_.precursorSolvents -= needSolv;
    metabolism_.precursorReagents -= needReag;
    metabolism_.compoundStock[compound] += 1;

    RecordAction("craft_alchemy", static_cast<int32_t>(compound));
    PushFeedEvent("world", std::string("Synthesized ") + AlchemyCompoundName(compound) + " at workbench.");
    return {true, std::string("Synthesized ") + AlchemyCompoundName(compound) + ".", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::DeployAlchemyCompound(AlchemyCompound compound, ActorId targetId) {
    auto it = metabolism_.compoundStock.find(compound);
    if (it == metabolism_.compoundStock.end() || it->second <= 0) {
        return {false, std::string("No dose of ") + AlchemyCompoundName(compound) + " in kit.", "", kInvalidEvidence, 0};
    }
    it->second--;

    const ZoneDef* z = GetZone(player_.currentZoneId);
    const bool indoor = z ? z->isIndoor : false;
    EvidenceRecord trace;
    trace.kind = EvidenceKind::Residue;
    trace.chainRole = ChainRole::Means;
    trace.zoneId = player_.currentZoneId;
    trace.pos = player_.pos;
    trace.isIndoor = indoor;
    trace.sourceActorId = kPlayerId;
    trace.victimActorId = targetId;
    trace.createdTick = simTick_;
    trace.uvVisible = true;
    trace.bootWeightKg = metabolism_.bodyMassKg;

    std::string outcome;
    switch (compound) {
        case AlchemyCompound::NeuroLaudanum: {
            trace.chemicalSignature = "CHEM-01 Violet Alkaloid Residue";
            trace.summary = "Violet neuro-laudanum residue";
            trace.forensicDetail = "Hallucinogenic aerosol disrupted nearby witness testimony & timestamps.";
            for (auto& r : residents_) {
                if (r.state == ResidentState::Alive && r.pos.Dist2D(player_.pos) < 8.5f) {
                    r.hallucinating = true;
                    r.hallucinatingUntilTick = simTick_ + 1200;
                    for (auto& m : r.memories) {
                        m.distorted = true;
                        m.confidence *= 0.45f;
                    }
                }
            }
            outcome = "Deployed Babel Compound — nearby witnesses disoriented and memories blurred.";
            break;
        }
        case AlchemyCompound::FluorosulfuricAcid: {
            trace.chemicalSignature = "CHEM-02 Fluoride Concrete Etching";
            trace.summary = "Fluorosulfuric acid pitting";
            trace.forensicDetail = "Super-acid dissolved nearby lock/traces; leaves unmistakable pitted stone & fluoride vapor.";
            for (auto& p : props_) {
                if (p.isLocked && p.pos.Dist2D(player_.pos) < 5.0f) p.isLocked = false;
            }
            for (auto& ev : evidence_) {
                if (ev.pos.Dist2D(player_.pos) < 5.0f &&
                    (ev.kind == EvidenceKind::BloodPool || ev.kind == EvidenceKind::Fingerprint || ev.kind == EvidenceKind::Fibre)) {
                    ev.nakedEyeVisibility = 0.0f;
                    ev.luminolVisibility = 0.0f;
                }
            }
            outcome = "Poured Slag-Wash — padlocks & biological traces dissolved in acrid steam.";
            break;
        }
        case AlchemyCompound::WhitePhosphorusGel: {
            trace.chemicalSignature = "CHEM-03 UV Phosphorus Slag & Garlic Odor";
            trace.weaponTag = WeaponTag::Fire;
            trace.summary = "White phosphorus thermal slag";
            trace.forensicDetail = "Self-igniting incendiary gel; glows harsh amber-green under UV and smells of garlic.";
            if (auto* zm = const_cast<ZoneDef*>(z)) zm->fearLevel = std::min(1.0f, zm->fearLevel + 0.35f);
            NotifyWitnessesOfEvent(player_.pos, player_.currentZoneId, kPlayerId, player_.disguise,
                                   "crime", "Blinding phosphorus flare burst", 20.0f, 0.70f);
            outcome = "Ignited Neon Foxfire gel — blinding thermal smoke covers your escape.";
            break;
        }
        case AlchemyCompound::CurareNightshade: {
            trace.chemicalSignature = "CHEM-04 Waxy Green Alkaloid Puncture";
            trace.weaponTag = WeaponTag::Poison;
            trace.summary = "Curare-nightshade injection trace";
            trace.forensicDetail = "Micro-puncture with green waxy alkaloid; induced 4s silent motor paralysis.";
            if (Resident* t = FindResidentMutable(targetId)) {
                if (t->state == ResidentState::Alive) {
                    t->paralyzed = true;
                    t->paralyzedUntilTick = simTick_ + 240;
                    t->tracheaSilenced = true;
                    t->needFear = 1.0f;
                    t->cardiacBpm = 178.0f;
                }
            }
            outcome = "Injected Styptic Paralytic — target silently immobilized while fully conscious.";
            break;
        }
        case AlchemyCompound::CarbonAmmoniaWash: {
            trace.chemicalSignature = "CHEM-05 White Carbonate Bloom";
            trace.summary = "Carbon-ammonia scent-mask bloom";
            trace.forensicDetail = "Alkaline neutralizing mist stripped blood odor; faint carbonate dust on asphalt.";
            metabolism_.scentMaskedUntilTick = simTick_ + 180;
            player_.bloodyClothing = false;
            outcome = "Applied Cold-Ghost wash — blood & mutagen scent masked from guard dogs for 180s.";
            break;
        }
        case AlchemyCompound::CrimsonSurge: {
            trace.chemicalSignature = "CHEM-06 Hyper-Hyde Catecholamine Spike";
            trace.summary = "Discarded Crimson Surge ampoule";
            trace.forensicDetail = "Adrenal-mutagen cocktail pushing heart rate past 210 BPM and 118kg stride mass.";
            AdjustSerumLevel(100.0f);
            outcome = "CRIMSON SURGE — Instant Apex Hyde overdrive (100% serum, 215 BPM)!";
            break;
        }
    }

    EvidenceId evId = AddEvidence(trace);
    RecordAction("deploy_alchemy", static_cast<int32_t>(compound), targetId);
    PushFeedEvent("forensics", outcome);
    return {true, outcome, "", evId, 0};
}

ActionResult HydeWorld::ArmIndustrialTrap(int32_t trapId) {
    for (auto& trap : industrialTraps_) {
        if (trap.id != trapId) continue;
        if (trap.triggered) return {false, trap.name + " has already been sprung.", "", kInvalidEvidence, 0};
        trap.armed = true;
        trap.armedBy = kPlayerId;

        EvidenceRecord tm;
        tm.kind = EvidenceKind::ToolMark;
        tm.chainRole = ChainRole::Means;
        tm.zoneId = trap.zoneId;
        tm.pos = trap.pos;
        tm.sourceActorId = kPlayerId;
        tm.createdTick = simTick_;
        tm.bootWeightKg = metabolism_.bodyMassKg;
        tm.chemicalSignature = std::string("TRAP-") + std::to_string(trap.id) + " Rigging";
        tm.summary = "Sabotaged industrial rig: " + trap.name;
        tm.forensicDetail = trap.forensicTell;
        EvidenceId evId = AddEvidence(tm);
        RecordAction("arm_trap", trapId);
        PushFeedEvent("world", "Armed industrial hazard: " + trap.name + ".");
        return {true, "Armed " + trap.name + " (" + IndustrialTrapName(trap.kind) + ").", "", evId, 0};
    }
    return {false, "Industrial trap not found.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::TriggerIndustrialTrap(int32_t trapId) {
    for (auto& trap : industrialTraps_) {
        if (trap.id != trapId) continue;
        if (trap.triggered) return {false, trap.name + " already triggered.", "", kInvalidEvidence, 0};
        trap.triggered = true;
        trap.armed = false;
        trap.triggeredTick = simTick_;

        WeaponTag w = WeaponTag::Blunt;
        if (trap.kind == IndustrialTrapKind::ElectrifiedPuddle480V) w = WeaponTag::Electrical;
        else if (trap.kind == IndustrialTrapKind::DieselFuelSlickFlare || trap.kind == IndustrialTrapKind::CombustibleDustBlast) w = WeaponTag::Fire;
        else if (trap.kind == IndustrialTrapKind::SteamTurbineBlowout) w = WeaponTag::Fire;

        int32_t affected = 0;
        for (auto& r : residents_) {
            if (r.state != ResidentState::Alive || r.id == trap.armedBy) continue;
            if (r.pos.Dist2D(trap.pos) <= 6.0f) {
                ExecuteResidentKill(trap.armedBy != kInvalidActor ? trap.armedBy : kPlayerId, r.id, w, true, true);
                affected++;
            }
        }

        // Steam blowout scrubs loose forensic traces within 6m!
        if (trap.kind == IndustrialTrapKind::SteamTurbineBlowout) {
            for (auto& ev : evidence_) {
                if (ev.pos.Dist2D(trap.pos) <= 6.0f &&
                    (ev.kind == EvidenceKind::BloodPool || ev.kind == EvidenceKind::Footprint)) {
                    ev.nakedEyeVisibility = 0.0f;
                    ev.rainContamination = 1.0f;
                }
            }
        }

        EvidenceRecord sig;
        sig.kind = EvidenceKind::Residue;
        sig.chainRole = ChainRole::Means;
        sig.weaponTag = w;
        sig.zoneId = trap.zoneId;
        sig.pos = trap.pos;
        sig.sourceActorId = trap.armedBy != kInvalidActor ? trap.armedBy : kPlayerId;
        sig.createdTick = simTick_;
        sig.chemicalSignature = std::string("TRAP-") + std::to_string(trap.id) + " Trigger";
        sig.summary = "Industrial trap discharge: " + trap.name;
        sig.forensicDetail = trap.forensicTell;
        EvidenceId evId = AddEvidence(sig);

        NotifyWitnessesOfEvent(trap.pos, trap.zoneId, sig.sourceActorId, player_.disguise,
                               "crime", trap.name + " ruptured violently!", 22.0f, 0.85f);
        RecordAction("trigger_trap", trapId, affected);
        PushFeedEvent("world", trap.name + " triggered! Casualties: " + std::to_string(affected));
        return {true, trap.name + " discharged (" + std::to_string(affected) + " caught in hazard).", "", evId, affected};
    }
    return {false, "Industrial trap not found.", "", kInvalidEvidence, 0};
}

ActionResult HydeWorld::ApplyAnatomicalTrauma(ActorId targetId, AnatomicalZone zone, float severity, WeaponTag weapon) {
    Resident* r = FindResidentMutable(targetId);
    if (!r || r->state != ResidentState::Alive) {
        return {false, "No living subject for anatomical strike.", "", kInvalidEvidence, 0};
    }
    r->physicalIntegrity = std::max(0.0f, r->physicalIntegrity - std::clamp(severity, 0.05f, 1.0f));
    r->needFear = std::min(1.0f, r->needFear + severity * 0.6f);

    std::string effect;
    switch (zone) {
        case AnatomicalZone::LegsTendons:
            r->legImpaired = true;
            effect = "Hamstring/leg trauma — subject limping; sprint disabled.";
            break;
        case AnatomicalZone::WristsHands:
            r->wristImpaired = true;
            effect = "Wrist trauma — subject dropped held object/phone.";
            break;
        case AnatomicalZone::Trachea:
            r->tracheaSilenced = true;
            effect = "Tracheal compression — scream alerts suppressed.";
            break;
        case AnatomicalZone::Head:
        case AnatomicalZone::Torso:
            effect = "Severe vital trauma inflicted.";
            break;
    }

    if (r->physicalIntegrity <= 0.05f || zone == AnatomicalZone::Head) {
        ExecuteResidentKill(kPlayerId, targetId, weapon == WeaponTag::None ? WeaponTag::Sharp : weapon, false, player_.wearingGloves);
        return {true, r->name + " killed via anatomical strike (" + effect + ")", "", kInvalidEvidence, 0};
    }

    EvidenceRecord sp;
    sp.kind = EvidenceKind::BloodSpatter;
    sp.chainRole = ChainRole::Means;
    sp.spatter = SpatterPattern::Drop;
    sp.weaponTag = weapon;
    sp.zoneId = r->currentZoneId;
    sp.pos = r->pos;
    sp.sourceActorId = kPlayerId;
    sp.victimActorId = targetId;
    sp.createdTick = simTick_;
    sp.nakedEyeVisibility = 0.85f;
    sp.luminolVisibility = 1.0f;
    sp.summary = "Targeted trauma blood drops (" + r->name + ")";
    sp.forensicDetail = effect;
    EvidenceId evId = AddEvidence(sp);

    RecordAction("anatomical_trauma", targetId, static_cast<int32_t>(zone));
    return {true, effect, "", evId, 0};
}

bool HydeWorld::LinkEvidenceCausality(EvidenceId parentId, EvidenceId childId) {
    if (parentId == childId) return false;
    const EvidenceRecord* parent = FindEvidence(parentId);
    EvidenceRecord* child = FindEvidenceMutable(childId);
    if (!parent || !child) return false;
    for (EvidenceId existing : child->parentNodeIds) {
        if (existing == parentId) return true;
    }

    // Prevent cycles via DFS from parentId upward to see if childId is an ancestor of parentId!
    std::vector<EvidenceId> stack = {parentId};
    std::vector<EvidenceId> visited;
    while (!stack.empty()) {
        EvidenceId cur = stack.back();
        stack.pop_back();
        if (cur == childId) return false;  // Would create a cycle!
        if (std::find(visited.begin(), visited.end(), cur) != visited.end()) continue;
        visited.push_back(cur);
        if (const EvidenceRecord* node = FindEvidence(cur)) {
            for (EvidenceId anc : node->parentNodeIds) stack.push_back(anc);
        }
    }

    child->parentNodeIds.push_back(parentId);
    return true;
}

DagValidationReport HydeWorld::ValidateCausalityDag() const {
    DagValidationReport rep;
    rep.totalNodes = static_cast<int32_t>(evidence_.size());

    std::map<EvidenceId, int> color;  // 0=unvisited, 1=visiting, 2=done
    for (const auto& ev : evidence_) {
        color[ev.id] = 0;
        rep.totalEdges += static_cast<int32_t>(ev.parentNodeIds.size());
        for (EvidenceId pid : ev.parentNodeIds) {
            if (!FindEvidence(pid)) {
                rep.hasDanglingParents = true;
            }
        }
    }

    auto dfs = [&](auto&& self, EvidenceId id) -> bool {
        color[id] = 1;
        if (const EvidenceRecord* ev = FindEvidence(id)) {
            for (EvidenceId pid : ev->parentNodeIds) {
                if (color.count(pid)) {
                    if (color[pid] == 1) return false;  // Cycle detected!
                    if (color[pid] == 0 && !self(self, pid)) return false;
                }
            }
        }
        color[id] = 2;
        return true;
    };

    for (const auto& ev : evidence_) {
        if (color[ev.id] == 0) {
            if (!dfs(dfs, ev.id)) {
                rep.isAcyclic = false;
                break;
            }
        }
    }

    rep.diagnostic = (rep.isAcyclic && !rep.hasDanglingParents)
                         ? "Forensic Causality DAG verified acyclic with zero dangling references."
                         : "Forensic DAG integrity violation detected!";
    return rep;
}

BloodOxidationStage HydeWorld::GetBloodOxidationStage(const EvidenceRecord& ev) const {
    if (ev.bloodOxidation < 0.10f) return BloodOxidationStage::FreshScarlet;
    if (ev.bloodOxidation < 0.40f) return BloodOxidationStage::CoagulatingCrimson;
    return BloodOxidationStage::DesiccatedRust;
}

MindsEyeSequence HydeWorld::BuildMindsEyeReplay(const std::string& zoneId) const {
    MindsEyeSequence seq;
    seq.zoneId = zoneId;
    float maxMass = 72.0f;

    for (const auto& ev : evidence_) {
        if (!zoneId.empty() && ev.zoneId != zoneId) continue;
        if (!ev.discoveredByPlayer && ev.nakedEyeVisibility < 0.25f) continue;

        MindsEyeNode node;
        node.evidenceId = ev.id;
        node.timestamp = ev.createdTick;
        node.worldPos = ev.pos;
        node.trajectoryDir = ev.impactDir.Normalized();
        node.oxidation = ev.bloodOxidation;
        node.estimatedSuspectMassKg = ev.bootWeightKg;
        node.label = ev.summary;
        maxMass = std::max(maxMass, ev.bootWeightKg);
        seq.chronologicalNodes.push_back(std::move(node));
    }

    std::sort(seq.chronologicalNodes.begin(), seq.chronologicalNodes.end(),
              [](const MindsEyeNode& a, const MindsEyeNode& b) {
                  if (a.timestamp != b.timestamp) return a.timestamp < b.timestamp;
                  return a.evidenceId < b.evidenceId;
              });

    seq.estimatedSuspectMassKg = maxMass;
    seq.valid = (seq.chronologicalNodes.size() >= 3);
    if (seq.valid) {
        seq.reconstructionSummary = "MIND'S EYE LOCKED (" + std::to_string(seq.chronologicalNodes.size()) +
                                    " causal nodes · ToD ±15s · Est. culprit mass " +
                                    std::to_string(static_cast<int>(maxMass)) + " kg)";
    } else {
        seq.reconstructionSummary = "Need at least 3 linked crime-scene traces to project Mind's Eye replay.";
    }
    return seq;
}

ActionResult HydeWorld::RegisterMicroDebrisNode(const Vec3& pos, const std::string& debrisKind, ActorId sourceId) {
    const std::string zone = FindZoneAt(pos);
    const ZoneDef* z = GetZone(zone);
    EvidenceRecord deb;
    deb.kind = EvidenceKind::DroppedItem;
    deb.chainRole = ChainRole::Opportunity;
    deb.zoneId = zone;
    deb.pos = pos;
    deb.isIndoor = z ? z->isIndoor : false;
    deb.sourceActorId = sourceId;
    deb.createdTick = simTick_;
    deb.nakedEyeVisibility = 0.78f;
    deb.uvVisible = true;
    deb.bootWeightKg = (sourceId == kPlayerId) ? metabolism_.bodyMassKg : 74.0f;
    deb.summary = "Shattered micro-debris: " + debrisKind;
    deb.forensicDetail = "Fractured shards embed in boot treads & crunch acoustically when stepped on.";
    EvidenceId evId = AddEvidence(deb);
    return {true, "Logged micro-debris evidence (" + debrisKind + ").", "", evId, 0};
}

}  // namespace hyde
