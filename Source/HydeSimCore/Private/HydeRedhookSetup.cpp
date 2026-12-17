#include "HydeWorld.h"

#include <algorithm>
#include <cmath>

namespace hyde {

void HydeWorld::Init(const WorldConfig& config) {
    config_ = config;
    rng_.Seed(config.seed);
    simTick_ = 8 * kSecondsPerHour;  // Day 1, 08:00
    weather_ = WeatherType::Rain;
    nextWeatherChangeTick_ = simTick_ + 5 * kSecondsPerHour;
    riverTidePhase_ = 0.0f;
    ending_ = EndingType::None;
    endingSummary_.clear();

    player_ = PlayerState{};
    metabolism_ = MetabolismState{};
    police_ = PoliceState{};
    killerAI_ = KillerAIState{};

    zones_.clear();
    colliders_.clear();
    vehicles_.clear();
    cameras_.clear();
    props_.clear();
    residents_.clear();
    evidence_.clear();
    industrialTraps_.clear();
    pins_.clear();
    threads_.clear();
    pressFeed_.clear();
    gossipFeed_.clear();
    eventLog_.clear();
    actionLog_.clear();
    memorials_.clear();
    districtStates_.clear();
    circuitRestoreTick_.clear();
    activeTipDiversionZone_.clear();
    activeTipUntilTick_ = -1;
    fakeTipsCalled_ = 0;

    nextEvidenceId_ = 1;
    nextMemoryId_ = 1;
    nextPinId_ = 1;
    nextMemorialId_ = 1;
    lastRumourTickBucket_ = 0;
    lastPoliceTickBucket_ = 0;
    lastKillerTickBucket_ = 0;
    caseNumber_ = 1;
    priorCaseTraces_.clear();
    warrantHistory_.clear();

    BuildRedhookMap();
    BuildNamedResidents();
    BuildBackgroundPedestrians();
    BuildWorldProps();
    BuildCctvNetwork();
    BuildVehiclesAndColliders();
    BuildIndustrialTraps();
    ConfigurePlayerIdentity();
    ConfigureScenarioAndKillerAI();
    UpdateDistrictWorldStates();

    PublishLedgerArticle(
        "AUTUMN RAIN SETTLES OVER REDHOOK",
        "Commuters crowd Ravenhill Park Station as Corliss College opens autumn term. Police report quiet streets — for now.",
        0.0f);
    PostCampusGossip(
        "@redhook_whisper",
        "Term started at Corliss. Someone already slipped past Ruth at the dorm desk after midnight. Watch the roof.",
        false);
    PushFeedEvent("world", "Welcome to Redhook. " + std::string(RoleName(config_.role)) + " · " + IdentityName(config_.identity));
}

void HydeWorld::BuildIndustrialTraps() {
    auto addTrap = [&](int32_t id, IndustrialTrapKind kind, const std::string& name,
                       const std::string& zoneId, Vec3 pos, const std::string& tell) {
        IndustrialTrap t;
        t.id = id;
        t.kind = kind;
        t.name = name;
        t.zoneId = zoneId;
        t.pos = pos;
        t.armed = false;
        t.triggered = false;
        t.forensicTell = tell;
        industrialTraps_.push_back(std::move(t));
    };

    // 5 Systemic Industrial Traps across Redhook (Spec 03 §2)
    addTrap(1, IndustrialTrapKind::SuspendedCraneDeadfall,
            "Pier 2 Overhead Cargo Hoist", "waterfront_piers", {-8.0f, 0.0f, 78.0f},
            "Sheared steel cable strands with fresh bolt-cutter pinch marks.");
    addTrap(2, IndustrialTrapKind::SteamTurbineBlowout,
            "Cutter's Row Steam Manifold Valve", "cutters_row", {-14.0f, 0.0f, 54.0f},
            "Stripped brass pressure wheel & scald condensate wiping floor clues.");
    addTrap(3, IndustrialTrapKind::CombustibleDustBlast,
            "Tower Concrete Mill Silo Vent", "construction_tower", {32.0f, 0.0f, 22.0f},
            "Charred ignition arc origin & particulate soot plume.");
    addTrap(4, IndustrialTrapKind::ElectrifiedPuddle480V,
            "Sal's Diner Alley 480V Junction Box", "sals_diner", {-20.0f, 0.0f, 44.0f},
            "Severed high-voltage conduit in rainwater puddle; ozone & arc burns.");
    addTrap(5, IndustrialTrapKind::DieselFuelSlickFlare,
            "Ashgrove Freight Diesel Tank Valve", "ashgrove_street", {-10.0f, 0.0f, 20.0f},
            "Iridescent diesel hydrocarbon sheen & magnesium road flare slag.");
}

void HydeWorld::BuildRedhookMap() {
    auto addZone = [&](const std::string& id, const std::string& name, DistrictId dist,
                       Vec3 mn, Vec3 mx, Vec3 anchor,
                       bool indoor, bool rooftop, bool restricted, int32_t circuit, float light) {
        ZoneDef z;
        z.id = id;
        z.name = name;
        z.district = dist;
        z.minBounds = mn;
        z.maxBounds = mx;
        z.anchorPos = anchor;
        z.isIndoor = indoor;
        z.isRooftop = rooftop;
        z.isRestricted = restricted;
        z.powerCircuitId = circuit;
        z.baseLight = light;
        zones_.push_back(z);
    };

    // 1. Corliss College (NW quadrant: x -55..-5, z -55..-5)
    addZone("college_courtyard", "Corliss College Courtyard", DistrictId::CorlissCollege,
            {-55, -1, -26}, {-6, 4, -5}, {-26, 0, -16}, false, false, false, 1, 0.70f);
    addZone("college_lecture", "Corliss Lecture Hall & Library", DistrictId::CorlissCollege,
            {-52, -1, -48}, {-28, 4, -26}, {-38, 0, -25}, true, false, false, 1, 0.85f);
    addZone("college_dorm", "Corliss Dorm Floor & Lockers", DistrictId::CorlissCollege,
            {-28, -1, -48}, {-8, 4, -26}, {-17, 0, -25}, true, false, true, 1, 0.65f);
    addZone("college_roof", "Corliss College Rooftop", DistrictId::CorlissCollege,
            {-50, 5, -48}, {-10, 12, -24}, {-28, 7.2f, -34}, false, true, true, 1, 0.35f);

    // 2. Ravenhill Park (NE quadrant: x 5..55, z -55..-5)
    addZone("ravenhill_park", "Ravenhill Park Paths", DistrictId::RavenhillPark,
            {5, -1, -48}, {52, 4, -5}, {26, 0, -24}, false, false, false, 2, 0.45f);
    addZone("park_pond", "Ravenhill Pond & Stone Arch", DistrictId::RavenhillPark,
            {26, -1, -48}, {52, 4, -28}, {38, 0, -38}, false, false, false, 2, 0.30f);

    // 3. Ashgrove Heights (SW quadrant: x -55..-5, z 5..52)
    addZone("ashgrove_street", "Ashgrove Heights Brownstones", DistrictId::AshgroveHeights,
            {-55, -1, 5}, {-6, 4, 52}, {-26, 0, 22}, false, false, false, 3, 0.62f);
    addZone("player_flat", "Ashgrove Walk-Up Flat 2B", DistrictId::AshgroveHeights,
            {-48, -1, 14}, {-32, 4, 30}, {-33, 0, 22}, true, false, false, 3, 0.72f);
    addZone("corner_shop", "Ashgrove Corner Store", DistrictId::AshgroveHeights,
            {-26, -1, 30}, {-10, 4, 46}, {-18, 0, 32}, true, false, false, 3, 0.85f);
    addZone("ashgrove_roof", "Ashgrove Fire Escape Rooftop", DistrictId::AshgroveHeights,
            {-48, 5, 14}, {-12, 12, 42}, {-30, 7.2f, 26}, false, true, false, 3, 0.35f);

    // 4. Downtown Towers & Ashgrove Precinct (SE quadrant: x 5..55, z 5..52)
    addZone("ashcombe_plaza", "Ashcombe Building Lobby & Plaza", DistrictId::DowntownTowers,
            {5, -1, 5}, {30, 4, 30}, {16, 0, 24}, false, false, false, 4, 0.80f);
    addZone("construction_tower", "Unfinished Tower & Concrete Pour", DistrictId::DowntownTowers,
            {30, -1, 5}, {55, 14, 30}, {34, 0, 22}, false, false, true, 4, 0.45f);
    addZone("ashgrove_precinct", "Ashgrove Precinct (Homicide)", DistrictId::DowntownTowers,
            {5, -1, 29}, {50, 5, 52}, {22, 0, 31.5f}, true, false, false, 4, 0.90f);

    // 5. Waterfront & Cutter's Row (South edge: z 55..98)
    addZone("cutters_row", "Cutter's Row Waterfront", DistrictId::WaterfrontCuttersRow,
            {-55, -1, 55}, {55, 5, 76}, {0, 0, 58}, false, false, false, 5, 0.58f);
    addZone("sals_diner", "Sal's All-Night Diner", DistrictId::WaterfrontCuttersRow,
            {-46, -1, 57}, {-22, 4, 72}, {-34, 0, 58.5f}, true, false, false, 5, 0.88f);
    addZone("night_owl_bar", "The Night Owl Bar", DistrictId::WaterfrontCuttersRow,
            {-20, -1, 57}, {0, 4, 72}, {-10, 0, 58.5f}, true, false, false, 5, 0.55f);
    addZone("cold_store", "Pier 1 Cold Store", DistrictId::WaterfrontCuttersRow,
            {18, -1, 57}, {42, 4, 72}, {30, 0, 58.5f}, true, false, true, 5, 0.40f);
    addZone("waterfront_piers", "Redhook Piers & Blackwater Ferry Slip", DistrictId::WaterfrontCuttersRow,
            {-55, -1, 76}, {55, 4, 98}, {0, 0, 82}, false, false, false, 5, 0.42f);

    // 6. Subway Underground (y -7..-2)
    addZone("subway_ravenhill", "Ravenhill Park Subway Station", DistrictId::SubwayUnderground,
            {0, -7, -45}, {30, -2, -15}, {14, -5.0f, -28}, true, false, false, 6, 0.78f);
    addZone("subway_ghost", "Closed Ghost Station & Service Tunnel", DistrictId::SubwayUnderground,
            {-20, -7, 0}, {20, -2, 30}, {0, -5.0f, 15}, true, false, true, 6, 0.22f);
    addZone("subway_cutters", "Cutter's Row Subway Station", DistrictId::SubwayUnderground,
            {-20, -7, 50}, {20, -2, 75}, {0, -5.0f, 62}, true, false, false, 6, 0.78f);

    // Central Ave fallback zone (x -6..6 or z -6..6)
    addZone("redhook_avenue", "Redhook Central Avenue", DistrictId::AshgroveHeights,
            {-60, -1, -60}, {60, 15, 100}, {0, 0, 0}, false, false, false, 3, 0.65f);
}

void HydeWorld::BuildNamedResidents() {
    auto addRes = [&](const std::string& sid, const std::string& name, int32_t age,
                      const std::string& group, const std::string& role,
                      const std::string& personality, const std::string& voice,
                      const std::string& secret, bool isPolice, bool guilty,
                      DisguiseType outfit, float bravery, float gossip, float greed, float duty, float nerv,
                      float faceAcc, float timeAcc,
                      std::vector<ScheduleEntry> sched) {
        Resident r;
        r.id = static_cast<ActorId>(residents_.size() + 1);
        r.stringId = sid;
        r.name = name;
        r.age = std::max(18, age);  // Hard adult-only invariant
        r.group = group;
        r.roleTitle = role;
        r.personality = personality;
        r.voiceSample = voice;
        r.secretNote = secret;
        r.isNamed = true;
        r.isPolice = isPolice;
        r.isGuiltyOfPriorWrong = guilty;
        r.outfit = outfit;
        r.bravery = bravery;
        r.gossip = gossip;
        r.greed = greed;
        r.duty = duty;
        r.nervousness = nerv;
        r.faceAccuracy = faceAcc;
        r.timeAccuracy = timeAcc;
        r.schedule = std::move(sched);
        if (!secret.empty()) {
            r.secrets.push_back({sid + "_secret", secret, "Check their workplace or personal locker", false});
        }
        // Place at 08:00 schedule anchor with slight jitter
        const std::string startZone = r.schedule.empty() ? "college_courtyard" : r.schedule.front().zoneId;
        const ZoneDef* z = GetZone(startZone);
        Vec3 base = z ? z->anchorPos : Vec3{0, 0, 0};
        r.pos = {base.x + (rng_.NextFloat01() - 0.5f) * 6.0f, base.y, base.z + (rng_.NextFloat01() - 0.5f) * 6.0f};
        r.targetPos = r.pos;
        r.currentZoneId = startZone;
        r.currentActivity = r.schedule.empty() ? "Idle" : r.schedule.front().activity;
        r.visualColorHex = static_cast<float>(r.id % 8);
        residents_.push_back(std::move(r));
    };

    // 12 Canonical GDD Faces of Redhook
    addRes("dean_shaw", "Dean Evangeline Shaw", 61, "corliss_college", "Head of Corliss College",
           "Cold, donor-obsessed, buries scandals before the press hears.",
           "Corliss does not have scandals. It has misunderstandings.",
           "Hushed up a student injury on the roof last spring to protect a donor grant.",
           false, true, DisguiseType::CivilianCoat, 0.55f, 0.35f, 0.65f, 0.75f, 0.25f, 0.80f, 0.70f,
           {{7, "college_courtyard", "Morning inspection"}, {9, "college_lecture", "Dean's office hours"},
            {14, "ashcombe_plaza", "Donor lunch"}, {19, "college_dorm", "Dorm check"}, {22, "college_lecture", "Late paperwork"}});

    addRes("marcus_reyes", "Marcus Reyes", 20, "corliss_college", "Student, Rowing Captain",
           "Golden, careless, out by the river every dawn.",
           "Relax. Nothing bad ever happens to me.",
           "Paid off a witness after a reckless hit-and-run near Cutter's Row.",
           false, true, DisguiseType::CorlissUniform, 0.72f, 0.45f, 0.50f, 0.35f, 0.25f, 0.70f, 0.55f,
           {{5, "waterfront_piers", "Dawn rowing"}, {9, "college_lecture", "Lectures"},
            {15, "ravenhill_park", "Park run"}, {19, "sals_diner", "Dinner with squad"}, {22, "college_roof", "Late smoke on roof"}});

    addRes("priya_anand", "Priya Anand", 19, "corliss_college", "Student, Campus Gossip Feed",
           "Sharp, plugged-in, runs @redhook_whisper anonymously.",
           "If it isn't posted on the feed, it never happened.",
           "Runs the anonymous campus account and blackmails rival council students.",
           false, true, DisguiseType::CorlissUniform, 0.40f, 0.95f, 0.60f, 0.30f, 0.55f, 0.85f, 0.75f,
           {{8, "college_courtyard", "Watching the gates"}, {10, "college_lecture", "Media seminar"},
            {14, "sals_diner", "Editing posts"}, {18, "college_dorm", "Dorm gossip"}, {22, "college_dorm", "Late posting"}});

    addRes("theo_hart", "Theo Hart", 21, "corliss_college", "Student, Nightclub Promoter",
           "Flashy, lives in the night economy, owes dangerous money.",
           "Everyone in Redhook owes somebody. Don't pretend you don't.",
           "Steals lab sedatives from Corliss to pay off Night Owl debts.",
           false, true, DisguiseType::HoodedRaincoat, 0.50f, 0.65f, 0.85f, 0.20f, 0.60f, 0.68f, 0.50f,
           {{10, "college_dorm", "Sleeping late"}, {13, "ashgrove_street", "Coffee run"},
            {17, "night_owl_bar", "Night Owl setup"}, {21, "cutters_row", "Waterfront deals"}, {1, "subway_cutters", "Late train home"}});

    addRes("ruth_okonkwo", "Ruth Okonkwo", 47, "corliss_college", "Night Porter, Corliss College",
           "Unflappable, sells nothing, forgets nothing.",
           "I log every key and every pair of wet shoes that crosses my desk.",
           "Knows Dean Shaw ordered CCTV footage deleted last term.",
           false, false, DisguiseType::NightPorterJacket, 0.75f, 0.25f, 0.10f, 0.92f, 0.15f, 0.92f, 0.90f,
           {{6, "ashgrove_street", "Walking home"}, {14, "corner_shop", "Groceries"},
            {19, "college_courtyard", "Evening lockup"}, {21, "college_dorm", "Night porter desk"}, {2, "college_dorm", "Corridor rounds"}});

    addRes("ds_lena_marsh", "DS Lena Marsh", 44, "precinct", "Homicide Squad Lead",
           "Patient, unflashy, reads CCTV like other people read books.",
           "Walk me through your evening. Slowly. Twice.",
           "Her last major case collapsed when a leaked lab sample forced a mistrial.",
           true, false, DisguiseType::PrecinctUniform, 0.85f, 0.20f, 0.05f, 0.96f, 0.10f, 0.90f, 0.92f,
           {{7, "ashgrove_precinct", "Morning briefing"}, {10, "cutters_row", "Canvassing"},
            {13, "sals_diner", "Coffee with Dolan"}, {16, "ashgrove_precinct", "Case board"}, {21, "ashgrove_precinct", "Night shift review"}});

    addRes("det_frank_dolan", "Det. Frank Dolan", 52, "precinct", "Homicide Detective",
           "Instinct over procedure; once he decides it's you, he never lets go.",
           "I don't like you. I don't know why yet. I will.",
           "Suspended twice for warrantless searches; hides internal complaint files.",
           true, true, DisguiseType::PrecinctUniform, 0.92f, 0.30f, 0.15f, 0.85f, 0.12f, 0.88f, 0.75f,
           {{7, "sals_diner", "Black coffee"}, {9, "ashgrove_precinct", "Squad room"},
            {12, "college_courtyard", "Watching suspects"}, {17, "night_owl_bar", "Off-duty drink"}, {21, "ashgrove_street", "Late patrol"}});

    addRes("dr_isaac_brandt", "Dr. Isaac Brandt", 58, "precinct", "City Medical Examiner",
           "Overworked, dry humor, buried in forensic backlog.",
           "Blood tells the truth. People just mumble.",
           "Quietly rushes private toxicology files when pressured by City Hall.",
           true, false, DisguiseType::CivilianCoat, 0.45f, 0.25f, 0.25f, 0.85f, 0.30f, 0.82f, 0.88f,
           {{8, "ashgrove_precinct", "Autopsy backlog"}, {13, "sals_diner", "Quick lunch"},
            {15, "ashgrove_precinct", "Lab reports"}, {20, "ashgrove_street", "Walk home"}});

    addRes("gail_whitcombe", "Gail Whitcombe", 39, "city", "Crime Reporter, Redhook Ledger",
           "Relentless; turns every death into a front page and pressure.",
           "Off the record? Nothing in Redhook is off the record.",
           "Pays a clerk inside Ashgrove Precinct for leaked autopsy summaries.",
           false, true, DisguiseType::CivilianCoat, 0.68f, 0.92f, 0.65f, 0.55f, 0.22f, 0.85f, 0.80f,
           {{8, "ashcombe_plaza", "Press desk"}, {11, "ashgrove_precinct", "Chasing leads"},
            {15, "college_courtyard", "Campus interviews"}, {19, "night_owl_bar", "Meeting sources"}, {23, "sals_diner", "Filing deadline"}});

    addRes("sal_moretti", "Sal Moretti", 66, "waterfront", "Owner, Sal's All-Night Diner",
           "Warm, sharp memory, served coffee to every cop and killer in Redhook.",
           "I remember every tab and every lie told over a plate of eggs.",
           "Lets dock workers stash unlogged crates in his back freezer.",
           false, false, DisguiseType::CivilianCoat, 0.65f, 0.72f, 0.30f, 0.60f, 0.20f, 0.86f, 0.82f,
           {{6, "sals_diner", "Breakfast rush"}, {13, "sals_diner", "Lunch counter"},
            {18, "cutters_row", "Fresh fish pickup"}, {20, "sals_diner", "Night shift"}, {2, "sals_diner", "Graveyard shift"}});

    addRes("nadia_ferris", "Nadia Ferris", 33, "city", "Foreman, Construction Tower",
           "Direct, knows every pour schedule and who stepped on site.",
           "Concrete sets in four hours. Whatever's under it stays under it.",
           "Signed off on sub-grade steel bolts after taking a contractor kickback.",
           false, true, DisguiseType::HiVisConstruction, 0.82f, 0.35f, 0.45f, 0.72f, 0.18f, 0.80f, 0.85f,
           {{6, "construction_tower", "Site open & pour check"}, {12, "ashcombe_plaza", "Food cart lunch"},
            {14, "construction_tower", "Afternoon crane shift"}, {19, "night_owl_bar", "After-work pint"}, {22, "ashgrove_street", "Home"}});

    addRes("elias_grant", "Elias Grant", 71, "city", "Retired Doorman, Ashgrove Heights",
           "Sits on his stoop all day; razor memory for faces, shaky on dates.",
           "I don't gossip. I keep records.",
           "Keeps forty notebooks tracking every flatmate's midnight visitors.",
           false, false, DisguiseType::CivilianCoat, 0.50f, 0.78f, 0.15f, 0.70f, 0.30f, 0.95f, 0.42f,
           {{7, "ashgrove_street", "Stoop watch"}, {12, "corner_shop", "Newspaper"},
            {14, "ashgrove_street", "Stoop watch"}, {18, "ravenhill_park", "Evening bench"}, {21, "ashgrove_street", "Window watch"}});

    // 6 Expanded Vertical-Slice Redhook Residents (Adult College / City / Waterfront Cast)
    addRes("claire_bennett", "Claire Bennett", 20, "corliss_college", "Student, Detective Club President",
           "Methodical, stubborn, notices inconsistencies nobody else sees.",
           "People lie. Timetables and footprints don't.",
           "Secretly investigating last spring's Corliss rooftop cover-up.",
           false, false, DisguiseType::CorlissUniform, 0.75f, 0.55f, 0.10f, 0.88f, 0.25f, 0.90f, 0.88f,
           {{8, "college_lecture", "Morning library"}, {12, "college_courtyard", "Observing campus"},
            {16, "ravenhill_park", "Notebook walk"}, {20, "sals_diner", "Case notes"}, {23, "college_dorm", "Dorm curfew"}});

    addRes("victor_hale", "Prof. Victor Hale", 42, "corliss_college", "Chemistry Lecturer",
           "Vain, charming, keeps the Corliss lab keys on a brass chain.",
           "Everything is chemistry. Including alibis.",
           "Sells exam papers and restricted lab reagents to wealthy students.",
           false, true, DisguiseType::CivilianCoat, 0.48f, 0.40f, 0.85f, 0.42f, 0.35f, 0.78f, 0.75f,
           {{8, "college_lecture", "Chemistry prep"}, {13, "ashcombe_plaza", "Espresso"},
            {16, "college_lecture", "Lab inventory"}, {21, "college_roof", "Evening smoke"}, {23, "ashgrove_street", "Walk-up flat"}});

    addRes("marta_kowalski", "Marta Kowalski", 54, "city", "Owner, Ashgrove Corner Store",
           "Observant, remembers every bleach, rope, and glove purchase.",
           "Everyone buys bleach eventually. I just remember who buys it at midnight.",
           "Keeps a duplicate key rack for half the Ashgrove walk-ups.",
           false, false, DisguiseType::CivilianCoat, 0.55f, 0.80f, 0.55f, 0.62f, 0.35f, 0.88f, 0.84f,
           {{7, "corner_shop", "Opening counter"}, {13, "corner_shop", "Stocking shelves"},
            {18, "corner_shop", "Evening shift"}, {22, "ashgrove_street", "Locking shutters"}});

    addRes("devon_brooks", "Devon Brooks", 29, "waterfront", "Cold Store & Ferry Deckhand",
           "Quiet, superstitious about the river tide, works dawn shifts.",
           "Whatever goes off Pier 2 comes back on the third tide.",
           "Saw something dumped off Pier 1 last winter and took cash to stay silent.",
           false, true, DisguiseType::DeliveryJacket, 0.62f, 0.35f, 0.60f, 0.45f, 0.45f, 0.72f, 0.70f,
           {{5, "waterfront_piers", "Ferry prep"}, {10, "cold_store", "Loading ice"},
            {15, "cutters_row", "Dock repair"}, {20, "night_owl_bar", "Whisky"}, {23, "waterfront_piers", "Mooring check"}});

    addRes("hannah_cho", "Hannah Cho", 19, "corliss_college", "Student, Council Treasurer",
           "Ambitious, polished, collects dirt on rivals to win elections.",
           "I don't make enemies. I make leverage.",
           "Skimmed student council funds and framed a freshman.",
           false, true, DisguiseType::CorlissUniform, 0.45f, 0.82f, 0.78f, 0.55f, 0.40f, 0.80f, 0.76f,
           {{7, "ravenhill_park", "Morning jog"}, {9, "college_lecture", "Economics"},
            {15, "college_courtyard", "Council meeting"}, {19, "college_dorm", "Study hall"}, {22, "college_dorm", "Curfew"}});

    addRes("samir_patel", "Officer Samir Patel", 31, "precinct", "Beat Patrol, Ashgrove Precinct",
           "Eager, walks the park and subway stations on clockwork rounds.",
           "Keep moving, keep your hands visible, and stay out of the park after dusk.",
           "Occasionally skips the Ghost Station tunnel check because it spooks him.",
           true, false, DisguiseType::PrecinctUniform, 0.78f, 0.35f, 0.10f, 0.90f, 0.28f, 0.82f, 0.85f,
           {{7, "ashgrove_street", "Morning beat"}, {11, "ravenhill_park", "Park patrol"},
            {15, "subway_ravenhill", "Station patrol"}, {19, "cutters_row", "Waterfront beat"}, {23, "ashgrove_precinct", "Desk duty"}});

    // Seed meaningful relationships across the cast
    auto linkRel = [&](const std::string& aSid, const std::string& bSid, float val) {
        ActorId a = kInvalidActor, b = kInvalidActor;
        for (const auto& r : residents_) {
            if (r.stringId == aSid) a = r.id;
            if (r.stringId == bSid) b = r.id;
        }
        if (a != kInvalidActor && b != kInvalidActor) {
            FindResidentMutable(a)->relationships[b] = val;
            FindResidentMutable(b)->relationships[a] = val;
        }
    };
    linkRel("victor_hale", "marcus_reyes", 0.55f);
    linkRel("dean_shaw", "ruth_okonkwo", 0.35f);
    linkRel("hannah_cho", "priya_anand", 0.65f);
    linkRel("claire_bennett", "dean_shaw", -0.60f);
    linkRel("ds_lena_marsh", "det_frank_dolan", 0.40f);
    linkRel("sal_moretti", "det_frank_dolan", 0.60f);
    linkRel("gail_whitcombe", "priya_anand", 0.50f);
    linkRel("theo_hart", "devon_brooks", 0.45f);
    linkRel("elias_grant", "marta_kowalski", 0.75f);
}

void HydeWorld::BuildBackgroundPedestrians() {
    static const char* kFirstNames[] = {
        "Owen", "Nora", "Miles", "Tessa", "Caleb", "Maya", "Jonas", "Keiko",
        "Liam", "Sonia", "Darius", "Freya", "Gavin", "Zara", "Hector", "Amina",
        "Callum", "Elena", "Ronan", "Iris"
    };
    static const char* kLastNames[] = {
        "Vance", "Lin", "Boyle", "Sato", "Alvarez", "Kerr", "Osei", "Novak",
        "Brennan", "Cho", "Silva", "Dunn", "Khoury", "Mori", "Walsh", "Costa",
        "Foley", "Nolan", "Smyth", "Kwan"
    };
    static const char* kZones[] = {
        "college_courtyard", "ravenhill_park", "ashgrove_street",
        "ashcombe_plaza", "cutters_row", "subway_ravenhill", "subway_cutters"
    };

    for (int i = 0; i < 18; ++i) {
        Resident p;
        p.id = static_cast<ActorId>(residents_.size() + 1);
        p.stringId = "ped_" + std::to_string(i + 1);
        p.name = std::string(kFirstNames[i % 20]) + " " + kLastNames[(i * 7 + 3) % 20];
        p.age = 19 + rng_.RangeInt(0, 38);
        p.isNamed = false;
        p.group = (i % 3 == 0) ? "corliss_college" : "city";
        p.roleTitle = (i % 3 == 0) ? "Corliss Student" : "Redhook Commuter";
        p.personality = "Stranger passing through the rain.";
        p.voiceSample = "Sorry, I'm late for the train.";
        p.outfit = (i % 3 == 0) ? DisguiseType::CorlissUniform : DisguiseType::CivilianCoat;
        p.bravery = 0.25f + rng_.NextFloat01() * 0.45f;
        p.gossip = 0.35f + rng_.NextFloat01() * 0.50f;
        p.greed = 0.15f + rng_.NextFloat01() * 0.35f;
        p.duty = 0.30f + rng_.NextFloat01() * 0.45f;
        p.nervousness = 0.35f + rng_.NextFloat01() * 0.55f;
        p.faceAccuracy = 0.45f + rng_.NextFloat01() * 0.30f;
        p.timeAccuracy = 0.45f + rng_.NextFloat01() * 0.30f;

        std::string z1 = kZones[i % 7];
        std::string z2 = kZones[(i + 2) % 7];
        std::string z3 = kZones[(i + 4) % 7];
        p.schedule = {
            {7, z1, "Morning commute"},
            {12, z2, "Midday errand"},
            {18, z3, "Evening commute"},
            {23, z1, "Heading home"}
        };
        const ZoneDef* z = GetZone(z1);
        Vec3 base = z ? z->anchorPos : Vec3{0, 0, 0};
        p.pos = {base.x + (rng_.NextFloat01() - 0.5f) * 14.0f, base.y, base.z + (rng_.NextFloat01() - 0.5f) * 14.0f};
        p.targetPos = p.pos;
        p.currentZoneId = z1;
        p.currentActivity = "Commuting";
        p.visualColorHex = static_cast<float>((i + 2) % 8);
        residents_.push_back(std::move(p));
    }
}

void HydeWorld::BuildWorldProps() {
    auto addProp = [&](const std::string& name, const std::string& zoneId, Vec3 pos,
                       uint32_t tags, WeaponTag wtag, DisguiseType disg, bool locked,
                       int32_t circuit, const std::string& desc) -> PropId {
        WorldProp p;
        p.id = static_cast<PropId>(props_.size() + 1);
        p.name = name;
        p.zoneId = zoneId;
        p.pos = pos;
        p.tags = tags;
        p.weaponTag = wtag;
        p.disguiseGrant = disg;
        p.isLocked = locked;
        p.powerCircuitId = circuit;
        p.description = desc;
        props_.push_back(std::move(p));
        return props_.back().id;
    };

    // Weapons & Tools
    addProp("Filleting Knife", "cutters_row", {-8.0f, 0.0f, 68.0f}, kTagSharp, WeaponTag::Sharp, DisguiseType::CivilianCoat, false, -1,
            "Razor-sharp fishmonger blade from Cutter's Row stalls.");
    addProp("Kitchen Chef Knife", "sals_diner", {-36.0f, 0.0f, 66.0f}, kTagSharp, WeaponTag::Sharp, DisguiseType::CivilianCoat, false, -1,
            "Heavy steel knife behind Sal's counter.");
    addProp("Heavy Steel Wrench", "construction_tower", {40.0f, 0.0f, 16.0f}, kTagBlunt, WeaponTag::Blunt, DisguiseType::CivilianCoat, false, -1,
            "Construction spanner — blunt force or loosening railing bolts.");
    addProp("Piano Wire Garrotte", "college_dorm", {-20.0f, 0.0f, -31.0f}, kTagGarrotte, WeaponTag::Garrotte, DisguiseType::CivilianCoat, false, -1,
            "Silent braided wire; leaves ligature marks and fibres, minimal blood.");
    addProp("Latex Lab Gloves", "college_lecture", {-40.0f, 0.0f, -35.0f}, kTagGloves, WeaponTag::None, DisguiseType::CivilianCoat, false, -1,
            "Prevents bare fingerprints; leaves subtle fabric/latex trace.");
    addProp("Industrial Bleach Bottle", "corner_shop", {-16.0f, 0.0f, 38.0f}, kTagCleaning, WeaponTag::None, DisguiseType::CivilianCoat, false, -1,
            "Wipes visible blood clean; luminol still catches the wipe arcs. Marta logs buyers.");
    addProp("Chem Lab Potassium Vial", "college_lecture", {-36.0f, 0.0f, -32.0f}, kTagPoisonous, WeaponTag::Poison, DisguiseType::CivilianCoat, true, -1,
            "Locked in Hale's cabinet. Lethal when dosed into food or drink.");
    addProp("Redhook Calling Card", "player_flat", {-39.0f, 0.0f, 22.0f}, kTagCallingCard, WeaponTag::None, DisguiseType::CivilianCoat, false, -1,
            "A folded black paper crane stamped in red ink.");
    addProp("Stolen Exam Papers", "college_lecture", {-35.0f, 0.0f, -37.0f}, kTagDocument | kTagEvidenceCarrier, WeaponTag::None, DisguiseType::CivilianCoat, false, -1,
            "Hale's leaked exam sheet — plant in a rival's locker to trigger scandal.");

    // Disguises
    addProp("Night Porter Coat", "college_dorm", {-14.0f, 0.0f, -36.0f}, kTagDisguise, WeaponTag::None, DisguiseType::NightPorterJacket, false, -1,
            "Ruth's spare porter coat; lets you roam Corliss corridors at night.");
    addProp("Hi-Vis Construction Vest", "construction_tower", {36.0f, 0.0f, 20.0f}, kTagDisguise, WeaponTag::None, DisguiseType::HiVisConstruction, false, -1,
            "Blends right into the unfinished tower and downtown streets.");
    addProp("Courier Delivery Jacket", "ashgrove_street", {-24.0f, 0.0f, 26.0f}, kTagDisguise, WeaponTag::None, DisguiseType::DeliveryJacket, false, -1,
            "Invisible to strangers on busy streets.");
    addProp("Dark Hooded Raincoat", "player_flat", {-42.0f, 0.0f, 21.0f}, kTagDisguise, WeaponTag::None, DisguiseType::HoodedRaincoat, false, -1,
            "Hides your face from CCTV and distant witnesses in rain.");

    // Tamperable / Staged Accident Props
    addProp("Rusted Rooftop Railing", "college_roof", {-26.0f, 7.2f, -31.0f}, kTagHeightRail | kTagWeakened, WeaponTag::Fall, DisguiseType::CivilianCoat, false, -1,
            "Overlooks the courtyard. Loosen the bolts before Marcus's 22:00 smoke.");
    addProp("Diner Coffee Urn", "sals_diner", {-32.0f, 0.0f, 64.0f}, kTagFoodDrink, WeaponTag::Poison, DisguiseType::CivilianCoat, false, -1,
            "Constant stream of cops and students. Can be quietly dosed.");
    addProp("Exposed Wet Junction Box", "cutters_row", {6.0f, 0.0f, 66.0f}, kTagElectrical | kTagSlippery, WeaponTag::Electrical, DisguiseType::CivilianCoat, false, 5,
            "Puddle right beneath high-voltage conduit. Tamper for a fatal shock.");
    addProp("Solvent Drums", "construction_tower", {44.0f, 0.0f, 22.0f}, kTagFlammable, WeaponTag::Fire, DisguiseType::CivilianCoat, false, -1,
            "Volatile paint thinners; ignites a blaze that draws patrols away.");

    // Power Breakers (blind district CCTV!)
    addProp("Corliss Campus Power Box", "college_courtyard", {-46.0f, 0.0f, -20.0f}, kTagPowerBreaker | kTagElectrical, WeaponTag::None, DisguiseType::CivilianCoat, true, 1,
            "Kills lights and CCTV across Corliss College for 2 hours.");
    addProp("Waterfront Breaker Panel", "cutters_row", {-24.0f, 0.0f, 70.0f}, kTagPowerBreaker | kTagElectrical, WeaponTag::None, DisguiseType::CivilianCoat, false, 5,
            "Blacks out Cutter's Row cameras and streetlamps.");
    addProp("Downtown Substation Box", "ashcombe_plaza", {24.0f, 0.0f, 10.0f}, kTagPowerBreaker | kTagElectrical, WeaponTag::None, DisguiseType::CivilianCoat, true, 4,
            "Cuts Ashcombe Plaza CCTV and lobby power.");

    // Containers & Body Disposal Routes
    addProp("Corliss Basement Locker", "college_dorm", {-22.0f, 0.0f, -38.0f}, kTagContainer | kTagLockable, WeaponTag::None, DisguiseType::CivilianCoat, false, -1,
            "Can conceal a body or contraband temporarily (smell builds over days).");
    addProp("Ashgrove Alley Dumpster", "ashgrove_street", {-34.0f, 0.0f, 34.0f}, kTagContainer, WeaponTag::None, DisguiseType::CivilianCoat, false, -1,
            "Heavy steel dumpster behind the brownstones.");
    addProp("Open Concrete Pour Pit", "construction_tower", {45.0f, 0.0f, 14.0f}, kTagContainer | kTagConcretePour, WeaponTag::None, DisguiseType::CivilianCoat, false, -1,
            "Permanent disposal before Nadia's morning concrete pour.");
    addProp("Pier 2 Deep River Drop", "waterfront_piers", {12.0f, 0.0f, 92.0f}, kTagWaterRiver, WeaponTag::Drowning, DisguiseType::CivilianCoat, false, -1,
            "River current carries bodies away — unless the tide brings them back on Day 3.");
    addProp("Pier 1 Industrial Cold Store", "cold_store", {32.0f, 0.0f, 65.0f}, kTagContainer | kTagLockable, WeaponTag::None, DisguiseType::CivilianCoat, false, -1,
            "Freezes remains and slows decomposition / time-of-death.");
    addProp("Ghost Station Service Alcove", "subway_ghost", {4.0f, -5.0f, 18.0f}, kTagContainer, WeaponTag::None, DisguiseType::CivilianCoat, false, -1,
            "Forgotten tunnel between Ravenhill and Cutter's Row — nobody looks here.");
}

void HydeWorld::BuildCctvNetwork() {
    auto addCam = [&](const std::string& name, const std::string& zoneId, Vec3 pos,
                      float yaw, int32_t circuit, bool isFake) {
        CctvCamera c;
        c.id = static_cast<CameraId>(cameras_.size() + 1);
        c.name = name;
        c.zoneId = zoneId;
        c.pos = pos;
        c.yawRad = yaw;
        c.powerCircuitId = circuit;
        c.isFake = isFake;
        c.powered = true;
        cameras_.push_back(std::move(c));
    };

    addCam("Corliss Main Gate Cam", "college_courtyard", {-22.0f, 4.2f, -8.0f}, -1.57f, 1, false);
    addCam("Corliss Dorm Hall Cam", "college_dorm", {-16.0f, 3.6f, -26.0f}, 3.14f, 1, false);
    addCam("Corner Store Door Cam", "corner_shop", {-18.0f, 3.8f, 32.0f}, 0.0f, 3, false);
    addCam("Ashgrove Stoop Doorbell", "ashgrove_street", {-34.0f, 3.2f, 22.0f}, 1.57f, 3, rng_.Chance(0.25f));
    addCam("Ashcombe Lobby Cam", "ashcombe_plaza", {14.0f, 4.5f, 12.0f}, 0.8f, 4, false);
    addCam("Precinct Entrance Cam", "ashgrove_precinct", {22.0f, 4.2f, 32.0f}, -1.57f, 4, false);
    addCam("Cutter's Row Diner Cam", "cutters_row", {-28.0f, 4.0f, 60.0f}, 0.5f, 5, false);
    addCam("Ferry Slip Pier Cam", "waterfront_piers", {0.0f, 4.5f, 80.0f}, 1.57f, 5, false);
    addCam("Ravenhill Station Platform Cam", "subway_ravenhill", {14.0f, -1.8f, -24.0f}, 3.14f, 6, false);
    addCam("Cutter's Station Turnstile Cam", "subway_cutters", {0.0f, -1.8f, 58.0f}, 0.0f, 6, false);
}

void HydeWorld::BuildVehiclesAndColliders() {
    auto addBox = [&](const std::string& id, float cx, float cz, float w, float d, float h) {
        colliders_.push_back({id, cx - w * 0.5f, cx + w * 0.5f, cz - d * 0.5f, cz + d * 0.5f, h});
    };

    // Match Redhook architectural footprints exactly (rooftops above maxY & subway below y=-2 pass freely)
    addBox("corliss_lecture", -41.0f, -38.0f, 18.0f, 18.0f, 6.8f);
    addBox("corliss_dorm", -17.0f, -38.0f, 16.0f, 18.0f, 6.8f);
    addBox("flat_2b", -43.0f, 22.0f, 14.0f, 14.0f, 6.8f);
    addBox("walkup_south", -43.0f, 38.0f, 14.0f, 12.0f, 8.2f);
    addBox("corner_store", -18.0f, 40.0f, 13.0f, 12.0f, 5.2f);
    addBox("ashcombe_tower", 16.0f, 14.0f, 15.0f, 14.0f, 23.0f);
    addBox("construction_tower", 42.0f, 16.0f, 14.0f, 14.0f, 15.5f);
    addBox("ashgrove_precinct", 26.0f, 42.0f, 22.0f, 14.0f, 8.2f);
    addBox("sals_diner", -34.0f, 65.0f, 16.0f, 10.0f, 4.2f);
    addBox("night_owl_bar", -10.0f, 65.0f, 14.0f, 10.0f, 5.0f);
    addBox("cold_store", 30.0f, 65.0f, 18.0f, 11.0f, 5.6f);

    auto addCar = [&](const std::string& name, Vec3 pos, float yaw, uint32_t hex,
                      bool police, bool traffic, int32_t lane, float dir) {
        Vehicle v;
        v.id = static_cast<VehicleId>(vehicles_.size() + 1);
        v.name = name;
        v.pos = pos;
        v.yawRad = yaw;
        v.bodyColorHex = hex;
        v.isPolice = police;
        v.isTrafficAI = traffic;
        v.trafficLane = lane;
        v.laneDir = dir;
        v.speed = traffic ? 5.5f : 0.0f;
        vehicles_.push_back(std::move(v));
    };

    // Parked drivable vehicles across Redhook
    addCar("Ashgrove Patrol Cruiser #14", {14.5f, 0.0f, 32.0f}, 1.5708f, 0x182538, true, false, 0, 1.0f);
    addCar("Midnight Coupe", {-10.5f, 0.0f, -12.0f}, 0.0f, 0x262D33, false, false, 0, 1.0f);
    addCar("Ashgrove Brownstone Sedan", {-10.5f, 0.0f, 18.0f}, 3.14159f, 0x3D2E28, false, false, 0, 1.0f);
    addCar("Cutter's Row Delivery Van", {-22.0f, 0.0f, 54.0f}, 1.5708f, 0x2D3A34, false, false, 2, 1.0f);

    // Live moving traffic cars & roving patrol cars along Redhook's wet avenues!
    addCar("Redhook Checker Sedan", {2.4f, 0.0f, -32.0f}, 0.0f, 0x3A3F45, false, true, 0, 1.0f);
    addCar("Ashgrove Night Patrol #07", {-2.4f, 0.0f, 36.0f}, 3.14159f, 0x182538, true, true, 0, -1.0f);
    addCar("Midtown Commuter Sedan", {-36.0f, 0.0f, -2.0f}, 1.5708f, 0x2B333C, false, true, 1, 1.0f);
    addCar("Waterfront Harbour Patrol #22", {34.0f, 0.0f, 52.5f}, -1.5708f, 0x182538, true, true, 2, -1.0f);
}

void HydeWorld::ConfigurePlayerIdentity() {
    player_.unlockedDisguises = {DisguiseType::CivilianCoat, DisguiseType::HoodedRaincoat};
    switch (config_.identity) {
        case Identity::CorlissStudent:
            player_.pos = {-26.0f, 0.0f, -14.0f};
            player_.currentZoneId = "college_courtyard";
            player_.disguise = DisguiseType::CorlissUniform;
            player_.unlockedDisguises.push_back(DisguiseType::CorlissUniform);
            player_.obligationZoneId = "college_lecture";
            player_.obligationHourStart = 9;
            player_.obligationHourEnd = 12;
            break;
        case Identity::NightPorter:
            player_.pos = {-18.0f, 0.0f, -32.0f};
            player_.currentZoneId = "college_dorm";
            player_.disguise = DisguiseType::NightPorterJacket;
            player_.unlockedDisguises.push_back(DisguiseType::NightPorterJacket);
            player_.obligationZoneId = "college_dorm";
            player_.obligationHourStart = 20;
            player_.obligationHourEnd = 24;
            break;
        case Identity::DinerBarista:
            player_.pos = {-32.0f, 0.0f, 65.0f};
            player_.currentZoneId = "sals_diner";
            player_.disguise = DisguiseType::CivilianCoat;
            player_.obligationZoneId = "sals_diner";
            player_.obligationHourStart = 18;
            player_.obligationHourEnd = 22;
            break;
        case Identity::ConstructionWorker:
            player_.pos = {38.0f, 0.0f, 18.0f};
            player_.currentZoneId = "construction_tower";
            player_.disguise = DisguiseType::HiVisConstruction;
            player_.unlockedDisguises.push_back(DisguiseType::HiVisConstruction);
            player_.obligationZoneId = "construction_tower";
            player_.obligationHourStart = 8;
            player_.obligationHourEnd = 14;
            break;
        case Identity::RookieDetective:
            player_.pos = {22.0f, 0.0f, 31.5f};
            player_.currentZoneId = "ashgrove_precinct";
            player_.disguise = DisguiseType::PrecinctUniform;
            player_.unlockedDisguises.push_back(DisguiseType::PrecinctUniform);
            player_.obligationZoneId = "ashgrove_precinct";
            player_.obligationHourStart = 9;
            player_.obligationHourEnd = 13;
            player_.reputationPrecinct = 0.85f;
            break;
        case Identity::DetectiveClubStudent:
            player_.pos = {-26.0f, 0.0f, -14.0f};
            player_.currentZoneId = "college_courtyard";
            player_.disguise = DisguiseType::CorlissUniform;
            player_.unlockedDisguises.push_back(DisguiseType::CorlissUniform);
            player_.obligationZoneId = "college_lecture";
            player_.obligationHourStart = 9;
            player_.obligationHourEnd = 12;
            break;
        case Identity::LedgerReporter:
            player_.pos = {14.0f, 0.0f, 16.0f};
            player_.currentZoneId = "ashcombe_plaza";
            player_.disguise = DisguiseType::CivilianCoat;
            player_.obligationZoneId = "ashcombe_plaza";
            player_.obligationHourStart = 10;
            player_.obligationHourEnd = 14;
            break;
    }

    // Give killer a starter pocket blade & detective a clean forensics loadout note
    if (config_.role == Role::Killer) {
        WorldProp pocketKnife;
        pocketKnife.id = static_cast<PropId>(props_.size() + 1);
        pocketKnife.name = "Folding Stiletto Blade";
        pocketKnife.zoneId = player_.currentZoneId;
        pocketKnife.pos = player_.pos;
        pocketKnife.tags = kTagSharp;
        pocketKnife.weaponTag = WeaponTag::Sharp;
        pocketKnife.pickedUp = true;
        pocketKnife.description = "Slim folding blade carried in your coat lining.";
        props_.push_back(pocketKnife);
        player_.inventory.push_back(pocketKnife.id);
        player_.equippedPropId = pocketKnife.id;
    }
}

void HydeWorld::ConfigureScenarioAndKillerAI() {
    if (config_.scenario == ScenarioId::TaskForcePressure) {
        police_.heat = HeatLevel::TaskForce;
        police_.stage = PoliceStage::Canvass;
        police_.unsolvedHomicides = 2;
        police_.pressPressure = 0.65f;
        PublishLedgerArticle(
            "TASK FORCE FORMED AFTER TWO REDHOOK KILLINGS",
            "Ashgrove Homicide opens a dedicated task force room. DS Lena Marsh promises an arrest before the weekend.",
            0.25f);
    }

    if (config_.role == Role::Detective) {
        // Deterministically choose a named non-police adult resident as the hidden Adaptive Killer
        std::vector<ActorId> candidates;
        for (const auto& r : residents_) {
            if (r.isNamed && !r.isPolice && r.state == ResidentState::Alive) {
                candidates.push_back(r.id);
            }
        }
        if (!candidates.empty()) {
            const int32_t pick = rng_.RangeInt(0, static_cast<int32_t>(candidates.size()) - 1);
            ActorId killerId = candidates[pick];
            Resident* killer = FindResidentMutable(killerId);
            killer->isKillerAI = true;
            killerAI_.killerActorId = killerId;
            killerAI_.cunning = config_.killerCunning;
            killerAI_.appetite = config_.killerAppetite;
            const WeaponTag methods[] = {WeaponTag::Sharp, WeaponTag::Poison, WeaponTag::Garrotte, WeaponTag::Blunt};
            killerAI_.preferredMethod = methods[rng_.RangeInt(0, 3)];
            killerAI_.nextKillWindowTick = simTick_ + 18 * kSecondsPerHour;

            // Seed an initial crime scene right away so Detective Mode opens with a live murder to investigate!
            std::vector<ActorId> victims;
            for (const auto& r : residents_) {
                if (r.id != killerId && !r.isPolice && r.state == ResidentState::Alive) {
                    victims.push_back(r.id);
                }
            }
            if (!victims.empty()) {
                ActorId firstVictimId = victims[rng_.RangeInt(0, static_cast<int32_t>(victims.size()) - 1)];
                Resident* victim = FindResidentMutable(firstVictimId);
                // Place first victim at a dramatic public-adjacent scene (park pond, college courtyard, or waterfront)
                const char* crimeZones[] = {"college_courtyard", "ravenhill_park", "cutters_row", "ashgrove_street"};
                std::string czone = crimeZones[rng_.RangeInt(0, 3)];
                const ZoneDef* z = GetZone(czone);
                if (z) {
                    victim->pos = {z->anchorPos.x + 3.5f, z->anchorPos.y, z->anchorPos.z - 2.5f};
                    victim->currentZoneId = czone;
                }
                ExecuteResidentKill(killerId, firstVictimId, killerAI_.preferredMethod, false, killerAI_.cunning > 0.7f);
                victim->bodyDiscovered = true;
                EnsureFairnessForKillerMurder(killerId, firstVictimId, victim->currentZoneId);
                killerAI_.killsCommitted = 1;
                police_.heat = std::max(police_.heat, HeatLevel::Incident);
                police_.stage = PoliceStage::SceneSecured;
                police_.unsolvedHomicides = std::max(1, police_.unsolvedHomicides);
                // Place detective right outside the crime scene perimeter so investigation starts immediately!
                player_.pos = {victim->pos.x - 4.2f, victim->pos.y, victim->pos.z + 4.8f};
                player_.yawRad = 0.55f;
                player_.currentZoneId = FindZoneAt(player_.pos);
                PushFeedEvent("police", "DISPATCH: Body discovered at " + ZoneDisplayName(czone) + " — " + victim->name + ". Inspect traces, spray Luminol & build your corkboard.");
            }
        }
    }
}

}  // namespace hyde
