#include "HydeWorld.h"

#include <chrono>
#include <cmath>
#include <iostream>
#include <string>

using namespace hyde;

namespace {

int gFailures = 0;

#define EXPECT_TRUE(cond, msg)                                                                 \
    do {                                                                                       \
        if (!(cond)) {                                                                         \
            std::cerr << "[FAIL] " << __func__ << ":" << __LINE__ << " — " << (msg) << "\n";  \
            ++gFailures;                                                                       \
        }                                                                                      \
    } while (0)

#define EXPECT_EQ(a, b, msg) EXPECT_TRUE((a) == (b), msg)

void TestAdultOnlyAndRedhookSetup() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 42;
    cfg.role = Role::Killer;
    w.Init(cfg);

    EXPECT_TRUE(w.Zones().size() >= 20, "Redhook should have 20+ zones across 6 districts");
    EXPECT_TRUE(w.Residents().size() >= 30, "Redhook should have 18 named + dynamic pedestrians");
    EXPECT_TRUE(w.Cameras().size() >= 10, "Redhook should have CCTV camera network");
    EXPECT_TRUE(w.Props().size() >= 20, "Redhook should have weapons, disguises, breakers, and disposal props");

    for (const auto& r : w.Residents()) {
        EXPECT_TRUE(r.age >= 18, "Hard content rule: every resident must be an adult (>= 18)");
    }
}

void TestDeterminismAcrossIdenticalRuns() {
    auto runScenario = [](uint64_t seed) -> uint64_t {
        HydeWorld w;
        WorldConfig cfg;
        cfg.seed = seed;
        cfg.role = Role::Killer;
        cfg.identity = Identity::CorlissStudent;
        cfg.killerCodeFlags = kCodeOnlyTheGuilty | kCodeNoWitnesses;
        w.Init(cfg);

        w.SetPlayerPose({-26.0f, 0.0f, -14.0f}, 1.2f);
        w.Step(3600);
        w.CutPowerCircuit(1);
        w.Step(1800);
        w.AttackResident(2, WeaponTag::Sharp);  // Marcus Reyes
        w.Step(7200);
        return w.ComputeStateHash();
    };

    uint64_t h1 = runScenario(987654321ULL);
    uint64_t h2 = runScenario(987654321ULL);
    uint64_t h3 = runScenario(123456789ULL);

    EXPECT_EQ(h1, h2, "Identical seed + identical actions MUST yield identical state hash");
    EXPECT_TRUE(h1 != h3, "Different seeds should produce distinct simulation states");
}

void TestGoreSettingRenderingInvariance() {
    auto runWithGore = [](GoreMode mode) -> uint64_t {
        HydeWorld w;
        WorldConfig cfg;
        cfg.seed = 555001ULL;
        cfg.role = Role::Killer;
        cfg.goreMode = mode;
        w.Init(cfg);

        // Pick up bleach from corner shop, kill, clean with bleach, step 2 hours
        PropId bleachId = kInvalidProp;
        for (const auto& p : w.Props()) {
            if (p.tags & kTagCleaning) { bleachId = p.id; break; }
        }
        w.PickUpProp(bleachId);
        w.AttackResident(3, WeaponTag::Sharp);

        EvidenceId poolId = kInvalidEvidence;
        for (const auto& ev : w.Evidence()) {
            if (ev.kind == EvidenceKind::BloodPool) { poolId = ev.id; break; }
        }
        w.CleanBloodEvidence(poolId, true);
        w.Step(7200);
        return w.ComputeStateHash();
    };

    uint64_t hFull = runWithGore(GoreMode::Full);
    uint64_t hStylised = runWithGore(GoreMode::Stylised);
    uint64_t hOff = runWithGore(GoreMode::Off);

    EXPECT_EQ(hFull, hStylised, "GoreMode::Stylised MUST NOT alter forensic/simulation truth");
    EXPECT_EQ(hFull, hOff, "GoreMode::Off MUST NOT alter forensic/simulation truth");
}

void TestForensicsBleachLuminolAndPowerCut() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 7777ULL;
    cfg.role = Role::Killer;
    w.Init(cfg);

    // Cut Corliss College power circuit -> blinds circuit 1 cameras
    auto cutRes = w.CutPowerCircuit(1);
    EXPECT_TRUE(cutRes.success, "Cutting circuit 1 should succeed");
    int blinded = 0;
    for (const auto& c : w.Cameras()) {
        if (c.powerCircuitId == 1 && !c.powered) blinded++;
    }
    EXPECT_TRUE(blinded >= 2, "Circuit 1 power cut should blind Corliss cameras");

    // Pick up bleach from Marta's Corner Store -> must log Receipt trace!
    PropId bleachId = kInvalidProp;
    for (const auto& p : w.Props()) {
        if (p.tags & kTagCleaning) { bleachId = p.id; break; }
    }
    EXPECT_TRUE(bleachId != kInvalidProp, "Bleach prop should exist");
    w.PickUpProp(bleachId);
    bool hasReceipt = false;
    for (const auto& ev : w.Evidence()) {
        if (ev.kind == EvidenceKind::Receipt && ev.zoneId == "corner_shop") hasReceipt = true;
    }
    EXPECT_TRUE(hasReceipt, "Taking bleach from Corner Store must log Marta's receipt trace");

    // Kill target -> generates BloodPool + BloodSpatter + Wound + Fingerprint
    w.AttackResident(2, WeaponTag::Sharp);
    EvidenceId poolId = kInvalidEvidence;
    Vec3 poolPos{};
    for (const auto& ev : w.Evidence()) {
        if (ev.kind == EvidenceKind::BloodPool) {
            poolId = ev.id;
            poolPos = ev.pos;
            break;
        }
    }
    EXPECT_TRUE(poolId != kInvalidEvidence, "Sharp attack must create BloodPool evidence");

    // Clean blood with bleach -> nakedEyeVisibility becomes 0, luminol wipe arc stays glowing!
    auto cleanRes = w.CleanBloodEvidence(poolId, true);
    EXPECT_TRUE(cleanRes.success, "Bleach cleanup should succeed");
    const EvidenceRecord* cleaned = w.FindEvidence(poolId);
    EXPECT_TRUE(cleaned != nullptr, "Cleaned evidence record persists");
    EXPECT_TRUE(cleaned->nakedEyeVisibility < 0.01f, "Bleach hides blood from naked eye");
    EXPECT_TRUE(cleaned->luminolVisibility > 0.90f, "Luminol still detects bleached blood wipe arcs");
    EXPECT_EQ(cleaned->spatter, SpatterPattern::LuminolWipeArc, "Bleach converts spatter pattern to LuminolWipeArc");

    // Move near cleaned stain and spray luminol -> discovers it!
    w.SetPlayerPose(poolPos, 0.0f);
    auto lumRes = w.SprayLuminolNearPlayer();
    EXPECT_TRUE(lumRes.success && w.FindEvidence(poolId)->discoveredByPlayer, "Luminol spray must reveal bleached wipe arcs");

    // Power restores after 2 hours
    w.Step(2 * kSecondsPerHour + 300);
    int restored = 0;
    for (const auto& c : w.Cameras()) {
        if (c.powerCircuitId == 1 && c.powered) restored++;
    }
    EXPECT_TRUE(restored >= 2, "District CCTV power should restore after 2 hours");
}

void TestNonLethalSabotageAndScapegoatFraming() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 202601ULL;
    cfg.role = Role::Killer;
    w.Init(cfg);

    // Non-lethal path: plant stolen exam papers on Marcus Reyes -> expelled!
    PropId examId = kInvalidProp;
    for (const auto& p : w.Props()) {
        if (p.name.find("Exam") != std::string::npos) { examId = p.id; break; }
    }
    EXPECT_TRUE(examId != kInvalidProp, "Stolen exam papers should exist");
    w.PickUpProp(examId);
    auto plantRes = w.PlantEvidenceOnResident(examId, 2);  // Marcus Reyes
    EXPECT_TRUE(plantRes.success, "Planting exam papers should succeed");
    EXPECT_EQ(w.FindResident(2)->state, ResidentState::Expelled, "Planting exam papers expels Corliss student");

    // Lethal path + framing: wear gloves, kill Theo Hart, plant murder knife on Hannah Cho (id 17)
    PropId glovesId = kInvalidProp;
    PropId wrenchId = kInvalidProp;
    for (const auto& p : w.Props()) {
        if (p.tags & kTagGloves) glovesId = p.id;
        if (p.tags & kTagBlunt) wrenchId = p.id;
    }
    w.PickUpProp(glovesId);
    w.PickUpProp(wrenchId);
    w.AttackResident(4, WeaponTag::Blunt);  // Theo Hart
    w.EquipDisguise(DisguiseType::CivilianCoat);  // Change out of bloody clothes so Dolan doesn't catch you red-handed!
    w.PlantEvidenceOnResident(wrenchId, 17);  // Hannah Cho
    // Also plant starter blade on Hannah so police score exceeds arrest threshold cleanly
    if (!w.Player().inventory.empty()) {
        w.PlantEvidenceOnResident(w.Player().inventory.front(), 17);
    }

    // Spread rumour against Hannah Cho too
    w.SpreadRumour(3, 17, "Saw Hannah near Cutter's Row with a bloody wrench");
    // Advance police 9-stage pipeline -> should arrest Hannah Cho as Scapegoat!
    w.Step(72 * kSecondsPerHour);
    EXPECT_TRUE(w.Police().primeSuspectId == 17 || w.Ending() == EndingType::KillerScapegoat,
                "Framing evidence should draw police suspicion onto scapegoat Hannah Cho");

    // Verify Dolan discrediting counterplay
    HydeWorld dolanWorld;
    dolanWorld.Init(cfg);
    dolanWorld.SpreadRumour(9, 7, "Frank Dolan was suspended twice for warrantless searches");
    EXPECT_TRUE(dolanWorld.Police().dolanDiscredited, "Spreading suspension rumour should discredit Det. Frank Dolan");
}

void TestDetectiveModeCorkboardFairnessAndCaseClosed() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 314159ULL;
    cfg.role = Role::Detective;
    cfg.identity = Identity::RookieDetective;
    w.Init(cfg);

    ActorId killerId = w.KillerAI().killerActorId;
    EXPECT_TRUE(killerId != kInvalidActor, "Detective mode must seed an Adaptive Killer");
    FairnessReport fair = w.VerifyCaseFairness();
    EXPECT_TRUE(fair.isFair && fair.totalIndependentChains == 3,
                "Fairness guard must guarantee Means + Motive + Opportunity chains from start");

    // Collect all clues pointing to the killer and link them on the Corkboard!
    PinId suspectPin = w.PinPersonToCorkboard(killerId);
    int32_t linked = 0;
    for (const auto& ev : w.Evidence()) {
        if (ev.sourceActorId == killerId) {
            w.InspectEvidence(ev.id);
            PinId evPin = w.PinEvidenceToCorkboard(ev.id);
            w.LinkCorkboardPins(suspectPin, evPin);
            linked++;
        }
    }
    EXPECT_TRUE(linked >= 3, "Detective should find >= 3 traces linking the killer");
    EXPECT_TRUE(w.HasGoldChainForSuspect(killerId), "Linking Means + Motive + Opportunity must turn corkboard chain GOLD");

    // Interrogate killer with evidence & accuse -> Case Closed!
    auto rep = w.InterrogateResident(killerId, InterrogationTactic::PresentEvidence, w.Evidence().front().id);
    EXPECT_TRUE(!rep.text.empty(), "Interrogation must return voiced dialogue");
    auto arrest = w.AccuseAndArrest(killerId);
    EXPECT_TRUE(arrest.success, "Arresting true killer with evidence should succeed");
    EXPECT_EQ(w.Ending(), EndingType::DetectiveCaseClosed, "Correct arrest must trigger Case Closed ending");
}

void TestSaveRoundTripMigrationAndSeedCodes() {
    HydeWorld orig;
    WorldConfig cfg;
    cfg.seed = 20261215ULL;
    cfg.role = Role::Killer;
    cfg.identity = Identity::NightPorter;
    cfg.killerCodeFlags = kCodeNeverInDaylight | kCodeLeaveCallingCard;
    orig.Init(cfg);

    orig.CutPowerCircuit(1);
    orig.AttackResident(2, WeaponTag::Sharp);
    orig.Step(4200);
    uint64_t expectedHash = orig.ComputeStateHash();

    std::string saveV2 = orig.SerializeSaveV2();
    HydeWorld loaded;
    std::string err;
    EXPECT_TRUE(loaded.DeserializeSave(saveV2, &err), "Valid V2 save must deserialize cleanly: " + err);
    EXPECT_EQ(loaded.ComputeStateHash(), expectedHash, "Loaded save state hash must match original");

    // Round-trip stability
    std::string reSaved = loaded.SerializeSaveV2();
    EXPECT_EQ(saveV2, reSaved, "Save/load/re-save round-trip must be byte-for-byte identical");

    // Golden V1 -> V2 Migration test (simulate a V1 save missing townMemoryCarryOver & dolanDiscredited)
    std::string v1Fake = saveV2;
    v1Fake.replace(0, 12, "HYDE_SAVE_V1");
    // Remove the added fields from CFG and POLICE lines to emulate true V1 layout
    auto stripNthField = [](std::string& payload, const std::string& prefix, int fieldIdx) {
        size_t pos = payload.find("\n" + prefix);
        if (pos == std::string::npos) return;
        size_t lineStart = pos + 1;
        size_t lineEnd = payload.find('\n', lineStart);
        std::string line = payload.substr(lineStart, lineEnd - lineStart);
        int cur = 0;
        size_t a = 0, b = 0;
        for (size_t i = 0; i <= line.size(); ++i) {
            if (i == line.size() || line[i] == '|') {
                if (cur == fieldIdx) { b = i; break; }
                cur++;
                a = i + 1;
            }
        }
        line.erase(a - 1, (b - a) + 1);
        payload.replace(lineStart, lineEnd - lineStart, line);
    };
    stripNthField(v1Fake, "CFG|", 9);
    stripNthField(v1Fake, "POLICE|", 11);

    HydeWorld migrated;
    EXPECT_TRUE(migrated.DeserializeSave(v1Fake, &err), "V1 save must auto-migrate to V2 cleanly: " + err);
    EXPECT_EQ(migrated.ComputeStateHash(), expectedHash, "Migrated V1 save must match original state hash");

    // Corrupt / truncated save rejection
    HydeWorld bad;
    EXPECT_TRUE(!bad.DeserializeSave("CORRUPT_HEADER\n", &err), "Corrupt save must fail gracefully");
    EXPECT_TRUE(!bad.DeserializeSave(saveV2.substr(0, 80), &err), "Truncated save must fail gracefully");

    // "Solve My Murder" Seed Code export/import
    std::string code = orig.ExportSeedCode();
    WorldConfig parsed{};
    EXPECT_TRUE(HydeWorld::ParseSeedCode(code, parsed), "Exported seed code must parse cleanly");
    EXPECT_EQ(parsed.seed, cfg.seed, "Parsed seed must match original");
    EXPECT_EQ(parsed.role, cfg.role, "Parsed role must match original");
    EXPECT_EQ(parsed.identity, cfg.identity, "Parsed identity must match original");

    std::string tampered = code;
    tampered.back() = (tampered.back() == '0') ? '1' : '0';
    EXPECT_TRUE(!HydeWorld::ParseSeedCode(tampered, parsed), "Tampered seed code checksum must be rejected");
}

void TestVehiclesDistractionStealthPhotoAndCollisions() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 808080ULL;
    cfg.role = Role::Killer;
    w.Init(cfg);

    // 1. Building collision prevents walking inside Corliss Lecture Hall solid block (-41,-38, 18x18)
    Vec3 blocked = w.ResolveCollision2D({-41.0f, 0.0f, -38.0f}, 0.55f);
    EXPECT_TRUE(blocked.Dist2D({-41.0f, 0.0f, -38.0f}) > 8.0f, "Solid street building collider must push player outside wall");
    // Rooftop at y=7.2 above building maxY=6.8 must pass freely
    Vec3 roof = w.ResolveCollision2D({-41.0f, 7.2f, -38.0f}, 0.55f);
    EXPECT_TRUE(roof.Dist2D({-41.0f, 7.2f, -38.0f}) < 0.01f, "Rooftop elevation must remain walkable above building collider");

    // 2. Live traffic cars exist and move along avenues on Step
    EXPECT_TRUE(w.Vehicles().size() >= 8, "Redhook must spawn parked + moving AI traffic vehicles");
    Vec3 trafficBefore = w.Vehicles().back().pos;
    w.Step(10);
    EXPECT_TRUE(w.Vehicles().back().pos.Dist2D(trafficBefore) > 0.5f, "Moving AI traffic must advance along avenues");

    // 3. Entering and driving a police cruiser triggers Task Force APB and moves vehicle
    VehicleId cruiserId = kInvalidVehicle;
    for (const auto& v : w.Vehicles()) if (v.isPolice && !v.isTrafficAI) { cruiserId = v.id; break; }
    EXPECT_TRUE(cruiserId != kInvalidVehicle, "Parked Ashgrove Patrol Cruiser should exist");
    auto enterRes = w.EnterVehicle(cruiserId);
    EXPECT_TRUE(enterRes.success && w.Player().drivingVehicleId == cruiserId, "EnterVehicle should seat player in cruiser");
    EXPECT_TRUE(w.Police().heat >= HeatLevel::TaskForce, "Stealing police cruiser must escalate Heat to Task Force");
    Vec3 carStart = w.Player().pos;
    w.UpdateDrivingVehicle(1.0f, 0.0f, 0.5f);
    EXPECT_TRUE(w.Player().pos.Dist2D(carStart) > 0.5f, "Throttle must drive vehicle forward");
    auto exitRes = w.ExitVehicle();
    EXPECT_TRUE(exitRes.success && w.Player().drivingVehicleId == kInvalidVehicle, "ExitVehicle must step player back onto street");

    // 4. Stealth shadow hiding + Hitman distraction lure + Photography
    auto hideRes = w.ToggleHideInShadows();
    EXPECT_TRUE(hideRes.success && w.Player().hiddenInShadows, "ToggleHideInShadows should enter stealth shadow state");
    const Resident* nearRes = w.FindResident(1);
    Vec3 lurePos = {nearRes->pos.x + 4.0f, nearRes->pos.y, nearRes->pos.z};
    auto distRes = w.ThrowDistraction(lurePos);
    EXPECT_TRUE(distRes.success, "ThrowDistraction should lure nearby resident");
    bool anyoneLured = false;
    for (const auto& r : w.Residents()) if (r.investigatingDistraction) { anyoneLured = true; break; }
    EXPECT_TRUE(anyoneLured, "At least one nearby resident should start investigating thrown coin");

    w.SetPlayerPose({nearRes->pos.x + 2.0f, nearRes->pos.y, nearRes->pos.z}, 0.0f);
    auto photoRes = w.PhotographNearby();
    EXPECT_TRUE(photoRes.success && w.Player().photosTaken == 1, "PhotographNearby should document resident/scene");
}

void Test100LifeSoakFairnessAndPerfBudget() {
    using clock = std::chrono::steady_clock;
    auto start = clock::now();

    int totalFair = 0;
    int totalSteps = 0;

    for (uint64_t life = 1; life <= 100; ++life) {
        HydeWorld w;
        WorldConfig cfg;
        cfg.seed = 100000ULL + life * 7919ULL;
        cfg.role = Role::Detective;
        cfg.identity = static_cast<Identity>(4 + (life % 3));
        cfg.killerCunning = 0.4f + static_cast<float>(life % 6) * 0.1f;
        cfg.killerAppetite = 0.4f + static_cast<float>((life * 3) % 6) * 0.1f;
        w.Init(cfg);

        // Simulate 4 full days of living town + adaptive killer + police + weather + rumours
        for (int hour = 0; hour < 96; ++hour) {
            w.Step(kSecondsPerHour);
            totalSteps++;
        }

        FairnessReport fair = w.VerifyCaseFairness();
        if (fair.isFair) {
            totalFair++;
        } else {
            std::cerr << "[FAIL] Life #" << life << " (seed " << cfg.seed << ") failed fairness: " << fair.summary << "\n";
        }
    }

    auto elapsedUs = std::chrono::duration_cast<std::chrono::microseconds>(clock::now() - start).count();
    double msPerStep = (static_cast<double>(elapsedUs) / 1000.0) / static_cast<double>(totalSteps);

    std::cout << "[SOAK] 100 generated Redhook lives x 96h simulated in "
              << (static_cast<double>(elapsedUs) / 1000.0) << " ms ("
              << msPerStep << " ms per 1h step; budget < 2.5 ms/frame). Fair cases: "
              << totalFair << "/100\n";

    EXPECT_EQ(totalFair, 100, "MVP Exit Gate: 100/100 generated lives MUST remain fair with zero dead ends");
    EXPECT_TRUE(msPerStep < 2.5, "Sim tick cost must remain well below 2.5 ms/frame M5 budget");
}

void TestUnboundedActionsAndWorldShapingConsequences() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 20261215ULL;
    cfg.role = Role::Killer;
    w.Init(cfg);

    // 1. Cut power -> district blackout flag active until restored
    EXPECT_TRUE(w.CutPowerCircuit(1).success, "Power cut should succeed");
    w.Step(60);
    EXPECT_TRUE(w.GetDistrictState(DistrictId::CorlissCollege).powerOutageActive,
                "Cutting circuit 1 must activate Corliss College blackout state");

    // 2. Kill resident, stash body in vehicle trunk, drive to Waterfront Piers, dump in river!
    w.AttackResident(2, WeaponTag::Sharp);
    EXPECT_TRUE(w.StartDraggingBody(2).success, "Dragging body should succeed");
    VehicleId vid = w.Vehicles().front().id;
    auto stashRes = w.StashBodyInVehicle(vid);
    EXPECT_TRUE(stashRes.success && stashRes.createdEvidenceId != kInvalidEvidence,
                "Stashing body in trunk must succeed and leave microscopic trunk fibre trace");
    EXPECT_TRUE(w.EnterVehicle(vid).success, "Entering car with body in trunk must succeed");
    // Move car to Waterfront Piers and dump trunk
    w.SetPlayerPose({-14.0f, 0.0f, 82.0f}, 0.0f);
    auto dumpRes = w.DumpVehicleTrunk(vid);
    EXPECT_TRUE(dumpRes.success, "Dumping trunk body must succeed");
    EXPECT_TRUE(w.ExitVehicle().success, "Exiting vehicle must succeed");

    // 3. Call fake 911 police tip -> diverts patrol units & leaves burner cell-tower ping!
    auto tipRes = w.CallFakePoliceTip("ravenhill_park");
    EXPECT_TRUE(tipRes.success && tipRes.createdEvidenceId != kInvalidEvidence,
                "Fake 911 tip must divert police and leave burner cell-tower ping evidence");

    // 4. Buy supplies at Corner Store -> leaves timestamped receipt & grants gloves
    w.SetPlayerPose({-18.0f, 0.0f, 36.0f}, 0.0f);
    auto buyRes = w.BuyLocalSupply("gloves");
    EXPECT_TRUE(buyRes.success && w.Player().wearingGloves && buyRes.createdEvidenceId != kInvalidEvidence,
                "Buying gloves must grant gloves and leave a cash receipt trace");

    // 5. Bribe attempt on Police Officer must backfire and raise Heat; intimidation raises district fear
    ActorId copId = kInvalidActor;
    for (const auto& r : w.Residents()) {
        if (r.isPolice && r.state == ResidentState::Alive) { copId = r.id; break; }
    }
    EXPECT_TRUE(copId != kInvalidActor, "At least one living police officer should exist");
    auto copBribe = w.BribeResident(copId);
    EXPECT_TRUE(!copBribe.success, "Bribing an Ashgrove Police Officer must fail and trigger consequence");

    // 6. Discovered murder spawns a persistent candlelight Memorial Shrine & survives Save/Load bit-exactly!
    w.AttackResident(3, WeaponTag::Blunt);
    w.Step(3600);
    EXPECT_TRUE(!w.Memorials().empty(), "Discovered murder must spawn a persistent sidewalk candlelight memorial");
    if (!w.Memorials().empty()) {
        auto resp = w.PayRespectsAtMemorial(w.Memorials().front().id);
        EXPECT_TRUE(resp.success, "Paying respects at a victim's memorial should succeed");
    }

    uint64_t hashBefore = w.ComputeStateHash();
    std::string save = w.SerializeSaveV2();
    HydeWorld restored;
    std::string err;
    EXPECT_TRUE(restored.DeserializeSave(save, &err), "Save v2 with memorials & vehicle trunk state must deserialize");
    EXPECT_EQ(restored.ComputeStateHash(), hashBefore, "Restored world hash must match bit-for-bit");
}

void TestMetabolismAlchemyAndIndustrialTraps() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 900101ULL;
    cfg.role = Role::Killer;
    w.Init(cfg);

    // 1. Jekyll <-> Hyde continuous metabolism curve (72kg -> 118kg Apex Hyde -> Metabolic Crash)
    EXPECT_EQ(w.Metabolism().phase, SerumPhase::StableJekyll, "Start in Stable Jekyll phase");
    EXPECT_TRUE(w.Metabolism().bodyMassKg < 80.0f, "Stable Jekyll mass should be ~72-78 kg");

    auto surge = w.AdjustSerumLevel(88.0f);
    EXPECT_TRUE(surge.success && w.Metabolism().phase == SerumPhase::ApexHyde, "Serum >= 85 must enter Apex Hyde");
    EXPECT_TRUE(w.Metabolism().bodyMassKg > 112.0f, "Apex Hyde boot tread mass must reach ~118 kg");
    EXPECT_TRUE(w.Metabolism().uvSweatActive && surge.createdEvidenceId != kInvalidEvidence,
                "Apex Hyde overdrive must leave UV-reactive mutagen sweat residue");

    // Step forward so Apex Hyde burns out into Metabolic Crash!
    w.Step(700);
    EXPECT_EQ(w.Metabolism().phase, SerumPhase::MetabolicCrash, "Sustained Apex Hyde must trigger Metabolic Crash reversion");
    w.Step(240);
    EXPECT_EQ(w.Metabolism().phase, SerumPhase::StableJekyll, "Crash cooldown must restore Stable Jekyll");

    // 2. 6-Recipe Alchemy crafting & deployment with distinct forensic signatures
    auto craftGhost = w.CraftAlchemyCompound(AlchemyCompound::CarbonAmmoniaWash);
    EXPECT_TRUE(craftGhost.success, "Should synthesize Cold-Ghost (Carbon-Ammonia Wash)");
    auto depGhost = w.DeployAlchemyCompound(AlchemyCompound::CarbonAmmoniaWash);
    EXPECT_TRUE(depGhost.success && w.IsPlayerScentMasked(), "Cold-Ghost must mask blood/mutagen scent for 180s");
    EXPECT_TRUE(w.FindEvidence(depGhost.createdEvidenceId)->chemicalSignature.find("CHEM-05") != std::string::npos,
                "Cold-Ghost must leave CHEM-05 carbonate signature");

    auto craftCurare = w.CraftAlchemyCompound(AlchemyCompound::CurareNightshade);
    EXPECT_TRUE(craftCurare.success, "Should synthesize Curare-Nightshade Paste");
    auto depCurare = w.DeployAlchemyCompound(AlchemyCompound::CurareNightshade, 2);
    EXPECT_TRUE(depCurare.success && w.FindResident(2)->paralyzed && w.FindResident(2)->tracheaSilenced,
                "Curare paste must silently paralyze target while leaving waxy puncture signature");

    auto craftAcid = w.CraftAlchemyCompound(AlchemyCompound::FluorosulfuricAcid);
    EXPECT_TRUE(craftAcid.success, "Should synthesize Slag-Wash (Fluorosulfuric Acid)");
    auto depAcid = w.DeployAlchemyCompound(AlchemyCompound::FluorosulfuricAcid);
    EXPECT_TRUE(depAcid.success &&
                w.FindEvidence(depAcid.createdEvidenceId)->chemicalSignature.find("CHEM-02") != std::string::npos,
                "Slag-Wash must leave CHEM-02 concrete pitting trace");

    // 3. 4-Layer Anatomical Trauma
    auto legHit = w.ApplyAnatomicalTrauma(3, AnatomicalZone::LegsTendons, 0.30f, WeaponTag::Sharp);
    EXPECT_TRUE(legHit.success && w.FindResident(3)->legImpaired, "Leg strike must inflict hamstring limp");
    auto wristHit = w.ApplyAnatomicalTrauma(3, AnatomicalZone::WristsHands, 0.25f, WeaponTag::Blunt);
    EXPECT_TRUE(wristHit.success && w.FindResident(3)->wristImpaired, "Wrist strike must disable held prop");

    // 4. 5 Systemic Industrial Traps (arm + trigger 480V Electrified Puddle)
    EXPECT_EQ(w.IndustrialTraps().size(), static_cast<size_t>(5), "Redhook must seed all 5 systemic industrial traps");
    auto arm480 = w.ArmIndustrialTrap(4);
    EXPECT_TRUE(arm480.success, "Arming Sal's Diner 480V puddle trap must succeed");
    auto trig480 = w.TriggerIndustrialTrap(4);
    EXPECT_TRUE(trig480.success && trig480.createdEvidenceId != kInvalidEvidence,
                "Triggering 480V trap must discharge and leave arc-burn forensic tell");
}

void TestForensicCausalityDagOxidationAndMindsEye() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 900202ULL;
    cfg.role = Role::Killer;
    w.Init(cfg);

    // Commit Apex Hyde kill to create linked Wound -> BloodPool -> BloodSpatter -> Contact DAG nodes
    w.AdjustSerumLevel(90.0f);
    w.AttackResident(2, WeaponTag::Sharp);
    const std::string crimeZone = w.FindResident(2)->currentZoneId;

    // Locate BloodPool and verify real-time Blood Oxidation Curve (0s -> 180s -> 900s)
    EvidenceId poolId = kInvalidEvidence;
    EvidenceId woundId = kInvalidEvidence;
    for (const auto& ev : w.Evidence()) {
        if (ev.kind == EvidenceKind::BloodPool) poolId = ev.id;
        if (ev.kind == EvidenceKind::Wound) woundId = ev.id;
    }
    EXPECT_TRUE(poolId != kInvalidEvidence && woundId != kInvalidEvidence, "Crime must emit Wound & BloodPool nodes");
    EXPECT_EQ(w.GetBloodOxidationStage(*w.FindEvidence(poolId)), BloodOxidationStage::FreshScarlet,
              "0s blood pool must be Fresh Scarlet (#9E0B0F)");

    // Cycle insertion MUST be rejected by Forensic Causality DAG!
    EXPECT_TRUE(!w.LinkEvidenceCausality(poolId, woundId), "DAG must reject reverse cycle edge (BloodPool -> Wound)");
    EXPECT_TRUE(!w.LinkEvidenceCausality(poolId, poolId), "DAG must reject self-loop");

    // Register shattered glass micro-debris & link into DAG
    auto deb = w.RegisterMicroDebrisNode(w.FindResident(2)->pos, "Shattered amber glass bottle", kPlayerId);
    EXPECT_TRUE(deb.success && w.LinkEvidenceCausality(woundId, deb.createdEvidenceId),
                "Valid DAG edge Wound -> Shattered Debris must succeed");

    w.Step(180);  // 3 minutes -> Coagulating Crimson
    EXPECT_EQ(w.GetBloodOxidationStage(*w.FindEvidence(poolId)), BloodOxidationStage::CoagulatingCrimson,
              "180s blood pool must transition to Coagulating Crimson (#5A0D0F)");

    w.Step(800);  // >15 minutes -> Desiccated Rust-Black crust
    EXPECT_EQ(w.GetBloodOxidationStage(*w.FindEvidence(poolId)), BloodOxidationStage::DesiccatedRust,
              "980s blood pool must transition to Desiccated Rust (#2B0707)");

    // Verify DAG integrity & Mind's Eye Spatial Replay!
    auto dag = w.ValidateCausalityDag();
    EXPECT_TRUE(dag.isAcyclic && !dag.hasDanglingParents && dag.totalEdges >= 4,
                "Causality DAG must be strictly acyclic with >= 4 causal edges and 0 dangling refs");

    auto replay = w.BuildMindsEyeReplay(crimeZone);
    EXPECT_TRUE(replay.valid && replay.chronologicalNodes.size() >= 3,
                "Mind's Eye spatial replay must lock with >= 3 crime-scene nodes");
    EXPECT_TRUE(replay.estimatedSuspectMassKg >= 110.0f,
                "Mind's Eye reconstruction must preserve Apex Hyde (~118kg) suspect mass forensic signature");

    // Verify V2 Save/Load bit-exact round-trip with DAG, oxidation & metabolism!
    uint64_t hashBefore = w.ComputeStateHash();
    std::string save = w.SerializeSaveV2();
    HydeWorld restored;
    std::string err;
    EXPECT_TRUE(restored.DeserializeSave(save, &err), "V2 save with DAG & metabolism must deserialize: " + err);
    EXPECT_EQ(restored.ComputeStateHash(), hashBefore, "V2 save hash with DAG/alchemy/traps must match bit-for-bit");
}

void TestDualAxisInterrogationFalseConfessionAndGoap() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 900303ULL;
    cfg.role = Role::Detective;
    cfg.identity = Identity::RookieDetective;
    w.Init(cfg);

    // Find an innocent (non-killer) living civilian resident
    ActorId innocentId = kInvalidActor;
    for (const auto& r : w.Residents()) {
        if (r.isNamed && !r.isPolice && !r.isKillerAI && r.state == ResidentState::Alive) {
            innocentId = r.id;
            break;
        }
    }
    EXPECT_TRUE(innocentId != kInvalidActor, "Must find an innocent named resident for interrogation test");

    // Safe immunity offer increases Compliance & drops Panic without morale loss
    auto safeRep = w.InterrogateResident(innocentId, InterrogationTactic::OfferImmunity);
    EXPECT_TRUE(!safeRep.moralePenaltyApplied && safeRep.speakerCompliance > 0.50f,
                "OfferImmunity must increase Compliance safely with zero morale penalty");

    // Enhanced Coercion (WallSlam + 30Hz Strobe + ElectroShock) spikes Panic -> Synthetic False Confession + IA Sanction!
    ActorId secondInnocent = kInvalidActor;
    for (const auto& r : w.Residents()) {
        if (r.isNamed && !r.isPolice && !r.isKillerAI && r.id != innocentId && r.state == ResidentState::Alive) {
            secondInnocent = r.id;
            break;
        }
    }
    w.InterrogateResident(secondInnocent, InterrogationTactic::WallSlam);
    w.InterrogateResident(secondInnocent, InterrogationTactic::XenonStrobe30Hz);
    auto shockRep = w.InterrogateResident(secondInnocent, InterrogationTactic::ElectroShock);

    EXPECT_TRUE(shockRep.falseConfession && shockRep.confessed,
                "Coercive Panic >= 0.75 with Compliance < 0.60 MUST trigger Synthetic False Confession");
    EXPECT_TRUE(shockRep.moralePenaltyApplied && w.Police().precinctMorale < 0.35f,
                "Repeated coercive abuse MUST degrade Precinct Morale below 35%");
    EXPECT_EQ(w.Police().goapPosture, PrecinctPosture::InternalAffairsSanction,
              "Precinct GOAP Director must enter InternalAffairsSanction when morale drops below 35%");
}

void Test200MatchDeterministicSoakAndDagIntegrity() {
    using clock = std::chrono::steady_clock;
    auto start = clock::now();

    int deterministicPairs = 0;
    int validDags = 0;
    int ringBufferClean = 0;

    for (uint64_t match = 1; match <= 200; ++match) {
        auto runMatch = [&](uint64_t seed) -> std::pair<uint64_t, bool> {
            HydeWorld w;
            WorldConfig cfg;
            cfg.seed = seed;
            cfg.role = (match % 2 == 0) ? Role::Detective : Role::Killer;
            cfg.identity = static_cast<Identity>(match % 7);
            w.Init(cfg);

            if (cfg.role == Role::Killer) {
                w.AdjustSerumLevel(static_cast<float>(20 + (match % 75)));
                w.CraftAlchemyCompound(static_cast<AlchemyCompound>(match % 6));
                w.DeployAlchemyCompound(static_cast<AlchemyCompound>(match % 6), 2);
                w.ArmIndustrialTrap(static_cast<int32_t>(1 + (match % 5)));
                w.AttackResident(static_cast<ActorId>(2 + (match % 4)),
                                 (match % 3 == 0) ? WeaponTag::Sharp : WeaponTag::Blunt);
                w.Step(1800);
            } else {
                w.Step(3600);
                ActorId target = static_cast<ActorId>(2 + (match % 6));
                w.InterrogateResident(target, static_cast<InterrogationTactic>(match % 10));
                w.Step(1800);
            }

            auto dag = w.ValidateCausalityDag();
            bool memOk = true;
            for (const auto& r : w.Residents()) {
                if (r.memories.size() > 8) { memOk = false; break; }
            }
            return {w.ComputeStateHash(), dag.isAcyclic && !dag.hasDanglingParents && memOk};
        };

        const uint64_t seed = 500000ULL + match * 104729ULL;
        auto [hA, okA] = runMatch(seed);
        auto [hB, okB] = runMatch(seed);
        if (hA == hB) deterministicPairs++;
        if (okA && okB) { validDags++; ringBufferClean++; }
    }

    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(clock::now() - start).count();
    std::cout << "[SOAK-200] 200 paired matches (400 simulations) completed in " << elapsedMs
              << " ms | Bit-exact determinism: " << deterministicPairs << "/200"
              << " | Acyclic DAG & 8-slot Memory: " << validDags << "/200\n";

    EXPECT_EQ(deterministicPairs, 200, "200/200 paired soak matches MUST be bit-for-bit deterministic");
    EXPECT_EQ(validDags, 200, "200/200 soak matches MUST maintain acyclic DAG with zero dangling refs");
    EXPECT_EQ(ringBufferClean, 200, "200/200 soak matches MUST enforce 8-slot episodic memory ring buffer");
}

void TestWallOcclusionAndFallibleWitnesses() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 2026121701ULL;
    cfg.role = Role::Killer;
    w.Init(cfg);

    EXPECT_TRUE(!w.BuildingColliders().empty(), "Redhook must expose solid building colliders for LOS checks");
    const auto& b = w.BuildingColliders().front();
    const float midZ = 0.5f * (b.minZ + b.maxZ);
    const Vec3 westSide{b.minX - 1.2f, 0.0f, midZ};
    const Vec3 eastSide{b.maxX + 1.2f, 0.0f, midZ};
    EXPECT_TRUE(!w.HasLineOfSight2D(westSide, eastSide), "Line of sight MUST be blocked across a solid brownstone collider");
    EXPECT_TRUE(w.HasLineOfSight2D(westSide, {westSide.x, 0.0f, westSide.z + 2.0f}), "Open sidewalk LOS must be unobstructed");

    // Rooftop elevation passes unobstructed over street-level colliders
    EXPECT_TRUE(w.HasLineOfSight2D({westSide.x, b.maxY + 1.0f, westSide.z}, {eastSide.x, b.maxY + 1.0f, eastSide.z}),
                "Rooftop vantage above collider maxY must have clear LOS");

    // Verify unobstructed hooded witness records fallible coat-only belief (never false face ID!)
    w.EquipDisguise(DisguiseType::HoodedRaincoat);
    const Resident* victim = nullptr;
    for (const auto& r : w.Residents()) {
        if (r.isNamed && !r.isPolice && r.state == ResidentState::Alive) {
            victim = &r;
            break;
        }
    }
    EXPECT_TRUE(victim != nullptr, "Need a live named resident for witness test");
    if (victim) {
        w.SetPlayerPose(victim->pos, 0.0f);
        w.AttackResident(victim->id, WeaponTag::Sharp);
        auto audits = w.InspectWitnessMemories();
        for (const auto& a : audits) {
            EXPECT_TRUE(!(a.occlusionBlocked && a.sawFace), "Invariant: occluded witness MUST NEVER see face through wall");
            if (a.observedDisguise == DisguiseType::HoodedRaincoat && !a.heardOnly) {
                EXPECT_TRUE(!a.sawFace && a.sawCoatOnly, "Hooded Raincoat witness must log coat-only fallible belief");
            }
        }
    }
}

void TestGradedWarrantAndStrikeAgainClock() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 2026121702ULL;
    cfg.role = Role::Detective;
    cfg.killerAppetite = 0.90f;
    w.Init(cfg);

    // 1. Strike-Again Clock ticks down and fires a fresh murder + Ledger headline if Detective stalls!
    const int32_t initialKills = w.KillerAI().killsCommitted;
    const int32_t remBefore = w.SecondsUntilNextStrike();
    EXPECT_TRUE(remBefore >= 0, "Detective mode must expose active Strike-Again countdown");
    w.Step(remBefore + 3600);
    EXPECT_TRUE(w.KillerAI().killsCommitted > initialKills, "Stalling past Strike-Again Clock MUST cause killer to strike again");

    // 2. Bogus / uncollected exhibit MUST be rejected by graded warrant form!
    const ActorId trueKiller = w.KillerAI().killerActorId;
    WarrantForm badForm;
    badForm.suspectId = trueKiller;
    badForm.murderWeapon = w.KillerAI().preferredMethod;
    badForm.crimeZoneId = "college_courtyard";
    badForm.corroboratingExhibitId = 999999;
    auto rejected = w.SubmitGradedWarrant(badForm);
    EXPECT_TRUE(!rejected.accepted && !rejected.exhibitValid, "Warrant citing nonexistent exhibit MUST be rejected");

    // 3. Collect a real killer-linked exhibit and submit a complete 4-field S-grade warrant!
    EvidenceId realEvId = kInvalidEvidence;
    std::string sceneZone;
    WeaponTag fatalWeapon = w.KillerAI().preferredMethod;
    for (const auto& ev : w.Evidence()) {
        if (ev.sourceActorId == trueKiller) {
            realEvId = ev.id;
            sceneZone = ev.zoneId;
            if (ev.weaponTag != WeaponTag::None) fatalWeapon = ev.weaponTag;
            break;
        }
    }
    EXPECT_TRUE(realEvId != kInvalidEvidence, "Strike-Again murder must generate a real killer-linked evidence record");
    w.InspectEvidence(realEvId);

    WarrantForm goodForm;
    goodForm.suspectId = trueKiller;
    goodForm.murderWeapon = fatalWeapon;
    goodForm.crimeZoneId = sceneZone;
    goodForm.corroboratingExhibitId = realEvId;
    auto verdict = w.SubmitGradedWarrant(goodForm);
    EXPECT_TRUE(verdict.accepted && verdict.solvedCorrectly, "Verified 4-field warrant on real killer must succeed");
    EXPECT_EQ(verdict.score, 100, "Complete 4-field forensic warrant must score 100/100");
    EXPECT_TRUE(verdict.grade == "S", "100/100 warrant must earn Grade S");
    EXPECT_EQ(static_cast<int>(w.Ending()), static_cast<int>(EndingType::DetectiveCaseClosed),
              "Solved graded warrant must close the case");
}

void TestCrossCaseLedgerPersistence() {
    // Case #1 (Killer leaves behind uncleaned physical traces)
    HydeWorld case1;
    WorldConfig c1;
    c1.seed = 2026121703ULL;
    c1.role = Role::Killer;
    c1.townMemoryCarryOver = true;
    case1.Init(c1);
    const Resident* target = case1.FindResident(2);
    EXPECT_TRUE(target != nullptr, "Case 1 target exists");
    if (target) {
        case1.SetPlayerPose(target->pos, 0.0f);
        case1.AttackResident(target->id, WeaponTag::Sharp);
    }
    auto carried = case1.ExtractCarryOverTraces();
    EXPECT_TRUE(!carried.empty(), "Uncleaned Case 1 traces must carry over to Case 2");

    // Case #2 imports Case #1 traces through the Redhook Ledger!
    HydeWorld case2;
    WorldConfig c2 = c1;
    c2.seed = 2026121704ULL;
    case2.Init(c2);
    const size_t pressBefore = case2.PressFeed().size();
    const float dolanBefore = case2.Police().dolanSuspicionOfPlayer;
    case2.ImportPriorCaseTraces(carried, 2);
    EXPECT_EQ(case2.CaseNumber(), 2, "Case number should advance to 2");
    EXPECT_TRUE(!case2.PriorCaseTraces().empty(), "Prior case traces stored in Case 2");
    EXPECT_TRUE(case2.PressFeed().size() > pressBefore, "Cross-case carry-over must publish a Redhook Ledger follow-up");
    EXPECT_TRUE(case2.Police().dolanSuspicionOfPlayer > dolanBefore, "Cross-case traces must raise baseline suspicion");

    // SaveV2 round-trip must preserve FACADE & CASEHIST bit-for-bit!
    const uint64_t hashBefore = case2.ComputeStateHash();
    const std::string saved = case2.SerializeSaveV2();
    HydeWorld loaded;
    std::string err;
    EXPECT_TRUE(loaded.DeserializeSave(saved, &err), "SaveV2 with FACADE & CASEHIST must deserialize cleanly");
    EXPECT_EQ(loaded.ComputeStateHash(), hashBefore, "SaveV2 round-trip must preserve bit-exact hash including CaseHistory & Facade");
    EXPECT_EQ(loaded.CaseNumber(), 2, "Deserialized case number must match");
    EXPECT_EQ(loaded.PriorCaseTraces().size(), case2.PriorCaseTraces().size(), "Deserialized prior traces count must match");
}

void TestJekyllFacadePressureLoop() {
    HydeWorld w;
    WorldConfig cfg;
    cfg.seed = 2026121705ULL;
    cfg.role = Role::Killer;
    w.Init(cfg);

    const float initialAlibi = w.Player().facade.alibiQuality;
    const float initialStanding = w.Player().facade.facultyStanding;

    // Push Apex Hyde & skip 3 consecutive daily obligations -> facade cracks & triggers welfare check!
    w.AdjustSerumLevel(85.0f);
    w.Step(78 * kSecondsPerHour);
    EXPECT_TRUE(w.Player().facade.alibiQuality < initialAlibi, "Late-night Hyde & missed shifts must erode alibi quality");
    EXPECT_TRUE(w.Player().facade.facultyStanding < initialStanding, "Missed obligations must erode faculty standing");
    EXPECT_TRUE(w.Player().facade.welfareCheckTriggered, "3 missed obligations + fatigue must trigger welfare check");

    // Repair Jekyll mask via sleep + attending obligations!
    const float riskPeak = w.Player().facade.welfareCheckRisk;
    w.SleepHours(8);
    w.AttendDailyObligation();
    w.AttendDailyObligation();
    EXPECT_TRUE(w.Player().facade.welfareCheckRisk < riskPeak, "Sleeping and attending obligations must lower welfare check risk");
}

void TestGoldenReplayAndBotInvariants() {
    auto runScriptedBot = [](uint64_t seed) -> std::pair<uint64_t, bool> {
        HydeWorld w;
        WorldConfig cfg;
        cfg.seed = seed;
        cfg.role = Role::Detective;
        cfg.killerAppetite = 0.85f;
        w.Init(cfg);

        // Advance past Strike-Again clock, collect evidence, audit witnesses, file graded warrant
        w.Step(w.SecondsUntilNextStrike() + 3600);
        const ActorId killerId = w.KillerAI().killerActorId;
        EvidenceId chosenEv = kInvalidEvidence;
        std::string chosenZone;
        for (const auto& ev : w.Evidence()) {
            if (ev.sourceActorId == killerId) {
                chosenEv = ev.id;
                chosenZone = ev.zoneId;
                w.InspectEvidence(ev.id);
                break;
            }
        }
        bool invariantsHold = (chosenEv != kInvalidEvidence);
        // Bot Invariant #1: ZERO witnesses visually identified a suspect through a solid building wall
        for (const auto& audit : w.InspectWitnessMemories()) {
            if (audit.occlusionBlocked && (audit.sawFace || audit.sawCoatOnly)) {
                invariantsHold = false;
            }
        }
        WarrantForm form;
        form.suspectId = killerId;
        form.murderWeapon = w.KillerAI().preferredMethod;
        form.crimeZoneId = chosenZone;
        form.corroboratingExhibitId = chosenEv;
        auto verdict = w.SubmitGradedWarrant(form);
        if (!verdict.accepted || !verdict.solvedCorrectly || !verdict.exhibitValid) {
            invariantsHold = false;
        }
        // Bot Invariant #2: Every filed warrant's cited exhibit traces to a real EvidenceRecord!
        for (const auto& wh : w.WarrantHistory()) {
            if (w.FindEvidence(wh.citedExhibitId) == nullptr) {
                invariantsHold = false;
            }
        }
        return {w.ComputeStateHash(), invariantsHold};
    };

    const uint64_t goldenSeed = 0x20261217CAFEULL;
    auto [h1, inv1] = runScriptedBot(goldenSeed);
    auto [h2, inv2] = runScriptedBot(goldenSeed);
    EXPECT_TRUE(inv1 && inv2, "Bot playthrough invariants (no wall sightings, warrant exhibit traceability, strike-again clock) MUST pass");
    EXPECT_EQ(h1, h2, "Golden-input bot replay MUST produce bit-identical state hashes across independent runs");
    std::cout << "[GOLDEN-REPLAY] Seed 0x20261217CAFE bit-exact hash=0x" << std::hex << h1 << std::dec << " | All bot invariants VERIFIED.\n";
}

}  // namespace

int main() {
    TestAdultOnlyAndRedhookSetup();
    TestDeterminismAcrossIdenticalRuns();
    TestGoreSettingRenderingInvariance();
    TestForensicsBleachLuminolAndPowerCut();
    TestNonLethalSabotageAndScapegoatFraming();
    TestDetectiveModeCorkboardFairnessAndCaseClosed();
    TestSaveRoundTripMigrationAndSeedCodes();
    TestVehiclesDistractionStealthPhotoAndCollisions();
    TestUnboundedActionsAndWorldShapingConsequences();
    TestMetabolismAlchemyAndIndustrialTraps();
    TestForensicCausalityDagOxidationAndMindsEye();
    TestDualAxisInterrogationFalseConfessionAndGoap();
    Test100LifeSoakFairnessAndPerfBudget();
    Test200MatchDeterministicSoakAndDagIntegrity();
    TestWallOcclusionAndFallibleWitnesses();
    TestGradedWarrantAndStrikeAgainClock();
    TestCrossCaseLedgerPersistence();
    TestJekyllFacadePressureLoop();
    TestGoldenReplayAndBotInvariants();

    if (gFailures == 0) {
        std::cout << "ALL HYDE SIMCORE TESTS PASSED (0 failures).\n";
        return 0;
    }
    std::cerr << "HYDE SIMCORE TESTS FAILED: " << gFailures << " failure(s).\n";
    return 1;
}
