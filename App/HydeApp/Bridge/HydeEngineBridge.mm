#import "HydeEngineBridge.h"

#include "HydeWorld.h"
#include "HydeDualSenseBridge.h"

static NSString *ToNS(const std::string &s) {
    return [NSString stringWithUTF8String:s.c_str()] ?: @"";
}

@implementation HydeVec3
+ (instancetype)vecWithX:(float)x y:(float)y z:(float)z {
    HydeVec3 *v = [HydeVec3 new];
    v.x = x; v.y = y; v.z = z;
    return v;
}
@end

@implementation HydeZoneSnapshot @end
@implementation HydeResidentSnapshot @end
@implementation HydePropSnapshot @end
@implementation HydeEvidenceSnapshot @end
@implementation HydeCameraSnapshot @end
@implementation HydeVehicleSnapshot @end
@implementation HydeContextActionSnapshot @end
@implementation HydeCorkboardPinSnapshot @end
@implementation HydeCorkboardThreadSnapshot @end
@implementation HydeDialogueReplySnapshot @end
@implementation HydeActionResultSnapshot @end
@implementation HydeNewsSnapshot @end
@implementation HydeGossipSnapshot @end
@implementation HydeFeedEventSnapshot @end

@implementation HydeEngineBridge {
    hyde::HydeWorld _world;
}

- (instancetype)init {
    self = [super init];
    if (self) {
        hyde::WorldConfig cfg;
        _world.Init(cfg);
    }
    return self;
}

- (void)startNewLifeWithSeed:(uint64_t)seed
                        role:(NSInteger)role
                    identity:(NSInteger)identity
                    scenario:(NSInteger)scenario
             killerCodeFlags:(uint32_t)codeFlags
               killerCunning:(float)cunning
              killerAppetite:(float)appetite
                    goreMode:(NSInteger)goreMode
                  playerName:(NSString *)playerName {
    hyde::WorldConfig cfg;
    cfg.seed = seed;
    cfg.role = static_cast<hyde::Role>(role);
    cfg.identity = static_cast<hyde::Identity>(identity);
    cfg.scenario = static_cast<hyde::ScenarioId>(scenario);
    cfg.killerCodeFlags = codeFlags;
    cfg.killerCunning = cunning;
    cfg.killerAppetite = appetite;
    cfg.goreMode = static_cast<hyde::GoreMode>(goreMode);
    cfg.playerName = playerName.UTF8String ?: "Alex Mercer";
    _world.Init(cfg);
    [self syncDualSenseFeedback];
}

- (void)stepSimSeconds:(int32_t)deltaSeconds {
    _world.Step(deltaSeconds);
    [self syncDualSenseFeedback];
}

- (void)setPlayerPositionX:(float)x y:(float)y z:(float)z yawRad:(float)yaw {
    _world.SetPlayerPose({x, y, z}, yaw);
}

- (HydeVec3 *)resolveCollisionX:(float)x y:(float)y z:(float)z radius:(float)radius {
    hyde::Vec3 r = _world.ResolveCollision2D({x, y, z}, radius);
    return [HydeVec3 vecWithX:r.x y:r.y z:r.z];
}

- (void)setPlayerSneaking:(BOOL)sneaking { _world.SetPlayerSneaking(sneaking); }
- (void)setPlayerFlashlight:(BOOL)on { _world.SetPlayerFlashlight(on); }
- (void)setPlayerFocusMode:(BOOL)on { _world.SetPlayerFocusMode(on); }
- (void)setGoreMode:(NSInteger)goreMode { _world.SetGoreMode(static_cast<hyde::GoreMode>(goreMode)); }

- (HydeActionResultSnapshot *)toggleHideInShadows {
    return [self wrapResult:_world.ToggleHideInShadows()];
}

- (HydeActionResultSnapshot *)throwDistractionX:(float)x y:(float)y z:(float)z {
    return [self wrapResult:_world.ThrowDistraction({x, y, z})];
}

- (HydeActionResultSnapshot *)photographNearby {
    return [self wrapResult:_world.PhotographNearby()];
}

- (HydeActionResultSnapshot *)enterVehicle:(NSInteger)vehicleId {
    return [self wrapResult:_world.EnterVehicle(static_cast<hyde::VehicleId>(vehicleId))];
}

- (HydeActionResultSnapshot *)exitVehicle {
    return [self wrapResult:_world.ExitVehicle()];
}

- (void)updateDrivingThrottle:(float)throttle steer:(float)steer dt:(float)dt {
    _world.UpdateDrivingVehicle(throttle, steer, dt);
}

- (BOOL)teleportToZone:(NSString *)zoneId {
    const hyde::ZoneDef *z = _world.GetZone(zoneId.UTF8String ?: "");
    if (!z) return NO;
    _world.SetPlayerPose(z->anchorPos, _world.Player().yawRad);
    return YES;
}

- (HydeActionResultSnapshot *)wrapResult:(const hyde::ActionResult &)r {
    HydeActionResultSnapshot *snap = [HydeActionResultSnapshot new];
    snap.success = r.success;
    snap.message = ToNS(r.message);
    snap.innerVoice = ToNS(r.innerVoice);
    snap.witnessesAlerted = r.witnessesAlerted;
    return snap;
}

- (HydeActionResultSnapshot *)performContextAction:(HydeContextActionSnapshot *)action {
    hyde::ContextAction ca;
    ca.kind = static_cast<hyde::ContextActionKind>(action.kind);
    ca.targetId = static_cast<int32_t>(action.targetId);
    ca.secondaryId = static_cast<int32_t>(action.secondaryId);
    ca.label = action.label.UTF8String ?: "";
    ca.subtitle = action.subtitle.UTF8String ?: "";
    ca.distance = action.distance;
    ca.isDangerous = action.isDangerous;
    hyde::ActionResult r = _world.PerformContextAction(ca);
    if (r.success && action.isDangerous) {
        hyde::controller::PlayImpactJolt(0.85f);
    }
    [self syncDualSenseFeedback];
    return [self wrapResult:r];
}

- (HydeActionResultSnapshot *)equipProp:(NSInteger)propId {
    return [self wrapResult:_world.EquipProp(static_cast<hyde::PropId>(propId))];
}

- (HydeActionResultSnapshot *)equipDisguise:(NSInteger)disguiseRaw {
    return [self wrapResult:_world.EquipDisguise(static_cast<hyde::DisguiseType>(disguiseRaw))];
}

- (HydeActionResultSnapshot *)sprayLuminol {
    return [self wrapResult:_world.SprayLuminolNearPlayer()];
}

- (HydeActionResultSnapshot *)scanUV {
    return [self wrapResult:_world.ScanUvNearPlayer()];
}

- (HydeActionResultSnapshot *)submitEvidenceToLab:(NSInteger)evidenceId priority:(BOOL)priority {
    return [self wrapResult:_world.SubmitEvidenceToLab(static_cast<hyde::EvidenceId>(evidenceId), priority)];
}

- (HydeActionResultSnapshot *)requestWarrantForActor:(NSInteger)actorId {
    return [self wrapResult:_world.RequestWarrant(static_cast<hyde::ActorId>(actorId))];
}

- (HydeActionResultSnapshot *)accuseAndArrest:(NSInteger)actorId {
    return [self wrapResult:_world.AccuseAndArrest(static_cast<hyde::ActorId>(actorId))];
}

- (HydeActionResultSnapshot *)spreadRumourTo:(NSInteger)listenerId about:(NSInteger)aboutId claim:(NSString *)claim {
    return [self wrapResult:_world.SpreadRumour(static_cast<hyde::ActorId>(listenerId),
                                                static_cast<hyde::ActorId>(aboutId),
                                                claim.UTF8String ?: "")];
}

- (HydeActionResultSnapshot *)stopKillingAndRetire {
    return [self wrapResult:_world.StopKillingAndRetire()];
}

- (HydeActionResultSnapshot *)sleepHours:(NSInteger)hours {
    return [self wrapResult:_world.SleepHours(static_cast<int32_t>(hours))];
}

- (HydeDialogueReplySnapshot *)wrapReply:(const hyde::DialogueReply &)r {
    HydeDialogueReplySnapshot *s = [HydeDialogueReplySnapshot new];
    s.speakerId = r.speakerId;
    s.speakerName = ToNS(r.speakerName);
    s.roleTitle = ToNS(r.roleTitle);
    s.text = ToNS(r.text);
    s.tellHint = ToNS(r.tellHint);
    s.suspicion = r.speakerSuspicion;
    s.composure = r.speakerComposure;
    s.confessed = r.confessed;
    s.falseConfession = r.falseConfession;
    return s;
}

- (HydeDialogueReplySnapshot *)askResident:(NSInteger)actorId topic:(NSInteger)topic aboutActor:(NSInteger)aboutActorId {
    return [self wrapReply:_world.AskResident(static_cast<hyde::ActorId>(actorId),
                                              static_cast<hyde::QuestionTopic>(topic),
                                              static_cast<hyde::ActorId>(aboutActorId))];
}

- (HydeDialogueReplySnapshot *)interrogateResident:(NSInteger)actorId tactic:(NSInteger)tactic evidenceId:(NSInteger)evidenceId {
    return [self wrapReply:_world.InterrogateResident(static_cast<hyde::ActorId>(actorId),
                                                      static_cast<hyde::InterrogationTactic>(tactic),
                                                      static_cast<hyde::EvidenceId>(evidenceId))];
}

- (NSInteger)pinPerson:(NSInteger)actorId { return _world.PinPersonToCorkboard(static_cast<hyde::ActorId>(actorId)); }
- (NSInteger)pinEvidence:(NSInteger)evidenceId { return _world.PinEvidenceToCorkboard(static_cast<hyde::EvidenceId>(evidenceId)); }
- (HydeActionResultSnapshot *)linkPin:(NSInteger)pinA withPin:(NSInteger)pinB {
    return [self wrapResult:_world.LinkCorkboardPins(static_cast<hyde::PinId>(pinA), static_cast<hyde::PinId>(pinB))];
}
- (BOOL)hasGoldChainForSuspect:(NSInteger)actorId {
    return _world.HasGoldChainForSuspect(static_cast<hyde::ActorId>(actorId));
}

- (NSString *)formattedClock { return ToNS(hyde::FormatSimClock(_world.Now())); }
- (int64_t)simTick { return _world.Now(); }
- (NSInteger)currentHour { return hyde::HourOf(_world.Now()); }
- (NSInteger)role { return static_cast<NSInteger>(_world.Config().role); }
- (NSInteger)identity { return static_cast<NSInteger>(_world.Config().identity); }
- (NSInteger)goreMode { return static_cast<NSInteger>(_world.Config().goreMode); }
- (NSInteger)weatherRaw { return static_cast<NSInteger>(_world.Weather()); }
- (NSString *)weatherName { return [NSString stringWithUTF8String:hyde::WeatherName(_world.Weather())]; }
- (NSInteger)heatLevel { return static_cast<NSInteger>(_world.Police().heat); }
- (NSString *)heatName { return [NSString stringWithUTF8String:hyde::HeatName(_world.Police().heat)]; }
- (NSInteger)policeStage { return static_cast<NSInteger>(_world.Police().stage); }
- (float)pressPressure { return _world.Police().pressPressure; }
- (float)politicalCapital { return _world.Police().politicalCapital; }
- (float)dolanSuspicion { return _world.Police().dolanSuspicionOfPlayer; }
- (BOOL)dolanTailing { return _world.Police().dolanTailingPlayer; }
- (NSInteger)endingRaw { return static_cast<NSInteger>(_world.Ending()); }
- (NSString *)endingTitle { return [NSString stringWithUTF8String:hyde::EndingTitle(_world.Ending())]; }
- (NSString *)endingSummary { return ToNS(_world.EndingSummary()); }
- (NSString *)fairnessSummary { return ToNS(_world.VerifyCaseFairness().summary); }
- (BOOL)isCaseFair { return _world.VerifyCaseFairness().isFair; }
- (uint64_t)stateHash { return _world.ComputeStateHash(); }

- (HydeVec3 *)playerPos {
    const auto &p = _world.Player().pos;
    return [HydeVec3 vecWithX:p.x y:p.y z:p.z];
}
- (float)playerYaw { return _world.Player().yawRad; }
- (NSString *)playerZoneId { return ToNS(_world.Player().currentZoneId); }
- (NSString *)playerZoneName {
    const hyde::ZoneDef *z = _world.GetZone(_world.Player().currentZoneId);
    return z ? ToNS(z->name) : @"Redhook";
}
- (NSString *)playerDistrictName {
    const hyde::ZoneDef *z = _world.GetZone(_world.Player().currentZoneId);
    return z ? [NSString stringWithUTF8String:hyde::DistrictName(z->district)] : @"Redhook";
}
- (BOOL)playerSneaking { return _world.Player().sneaking; }
- (BOOL)playerHiddenInShadows { return _world.Player().hiddenInShadows; }
- (NSInteger)playerDrivingVehicleId { return _world.Player().drivingVehicleId; }
- (BOOL)playerFlashlight { return _world.Player().flashlightOn; }
- (BOOL)playerFocus { return _world.Player().focusMode; }
- (BOOL)playerBloody { return _world.Player().bloodyClothing; }
- (BOOL)playerWearingGloves { return _world.Player().wearingGloves; }
- (NSInteger)playerDisguise { return static_cast<NSInteger>(_world.Player().disguise); }
- (NSString *)playerDisguiseName { return [NSString stringWithUTF8String:hyde::DisguiseName(_world.Player().disguise)]; }
- (NSInteger)playerEquippedPropId { return _world.Player().equippedPropId; }
- (NSInteger)playerDraggingBodyId { return _world.Player().draggingBodyId; }
- (float)playerStress { return _world.Player().stress; }
- (float)playerReputationCollege { return _world.Player().reputationCollege; }
- (NSInteger)playerKills { return _world.Player().killsCommitted; }
- (NSInteger)playerCodeAdherences { return _world.Player().codeAdherences; }
- (NSInteger)playerCodeViolations { return _world.Player().codeViolations; }
- (BOOL)playerObligationDone { return _world.Player().obligationCompletedToday; }
- (NSString *)playerObligationZone { return ToNS(_world.Player().obligationZoneId); }
- (NSInteger)playerCash { return _world.Player().cash; }

- (NSArray<NSNumber *> *)unlockedDisguises {
    NSMutableArray<NSNumber *> *arr = [NSMutableArray array];
    for (auto d : _world.Player().unlockedDisguises) {
        [arr addObject:@(static_cast<NSInteger>(d))];
    }
    return arr;
}

- (HydePropSnapshot *)wrapProp:(const hyde::WorldProp &)p {
    HydePropSnapshot *s = [HydePropSnapshot new];
    s.propId = p.id;
    s.name = ToNS(p.name);
    s.zoneId = ToNS(p.zoneId);
    s.desc = ToNS(p.description);
    s.pos = [HydeVec3 vecWithX:p.pos.x y:p.pos.y z:p.pos.z];
    s.tags = p.tags;
    s.weaponTag = static_cast<NSInteger>(p.weaponTag);
    s.disguiseGrant = static_cast<NSInteger>(p.disguiseGrant);
    s.pickedUp = p.pickedUp;
    s.isLocked = p.isLocked;
    s.isTampered = p.isTampered;
    s.isPoisoned = p.isPoisoned;
    s.isBurning = p.isBurning;
    s.hasHiddenBody = (p.hiddenBodyId != hyde::kInvalidActor);
    return s;
}

- (NSArray<HydePropSnapshot *> *)inventoryProps {
    NSMutableArray<HydePropSnapshot *> *arr = [NSMutableArray array];
    for (auto pid : _world.Player().inventory) {
        if (const hyde::WorldProp *p = _world.FindProp(pid)) {
            [arr addObject:[self wrapProp:*p]];
        }
    }
    return arr;
}

- (NSArray<HydeZoneSnapshot *> *)zones {
    NSMutableArray<HydeZoneSnapshot *> *arr = [NSMutableArray array];
    for (const auto &z : _world.Zones()) {
        HydeZoneSnapshot *s = [HydeZoneSnapshot new];
        s.zoneId = ToNS(z.id);
        s.name = ToNS(z.name);
        s.districtId = static_cast<NSInteger>(z.district);
        s.anchor = [HydeVec3 vecWithX:z.anchorPos.x y:z.anchorPos.y z:z.anchorPos.z];
        s.isIndoor = z.isIndoor;
        s.isRooftop = z.isRooftop;
        s.fearLevel = z.fearLevel;
        [arr addObject:s];
    }
    return arr;
}

- (NSArray<HydeResidentSnapshot *> *)residents {
    NSMutableArray<HydeResidentSnapshot *> *arr = [NSMutableArray array];
    for (const auto &r : _world.Residents()) {
        HydeResidentSnapshot *s = [HydeResidentSnapshot new];
        s.actorId = r.id;
        s.stringId = ToNS(r.stringId);
        s.name = ToNS(r.name);
        s.age = r.age;
        s.group = ToNS(r.group);
        s.roleTitle = ToNS(r.roleTitle);
        s.voiceSample = ToNS(r.voiceSample);
        s.activity = ToNS(r.currentActivity);
        s.zoneId = ToNS(r.currentZoneId);
        s.pos = [HydeVec3 vecWithX:r.pos.x y:r.pos.y z:r.pos.z];
        s.yawRad = r.yawRad;
        s.state = static_cast<NSInteger>(r.state);
        s.outfit = static_cast<NSInteger>(r.outfit);
        s.isNamed = r.isNamed;
        s.isPolice = r.isPolice;
        s.isKillerAI = r.isKillerAI;
        s.clothingBloody = r.clothingBloody;
        s.scheduleLearned = r.scheduleLearnedByPlayer;
        s.hasWarrant = r.hasWarrant;
        s.suspicionOfPlayer = r.suspicionOfPlayer;
        s.composure = r.composure;
        s.lastReaction = static_cast<NSInteger>(r.lastReaction);
        [arr addObject:s];
    }
    return arr;
}

- (NSArray<HydePropSnapshot *> *)props {
    NSMutableArray<HydePropSnapshot *> *arr = [NSMutableArray array];
    for (const auto &p : _world.Props()) {
        [arr addObject:[self wrapProp:p]];
    }
    return arr;
}

- (NSArray<HydeEvidenceSnapshot *> *)evidence {
    NSMutableArray<HydeEvidenceSnapshot *> *arr = [NSMutableArray array];
    for (const auto &ev : _world.Evidence()) {
        HydeEvidenceSnapshot *s = [HydeEvidenceSnapshot new];
        s.evidenceId = ev.id;
        s.kind = static_cast<NSInteger>(ev.kind);
        s.chainRole = static_cast<NSInteger>(ev.chainRole);
        s.spatterPattern = static_cast<NSInteger>(ev.spatter);
        s.zoneId = ToNS(ev.zoneId);
        s.pos = [HydeVec3 vecWithX:ev.pos.x y:ev.pos.y z:ev.pos.z];
        s.nakedEyeVisibility = ev.nakedEyeVisibility;
        s.luminolVisibility = ev.luminolVisibility;
        s.uvVisible = ev.uvVisible;
        s.cleanedWithBleach = ev.cleanedWithBleach;
        s.discoveredByPlayer = ev.discoveredByPlayer;
        s.collectedByPlayer = ev.collectedByPlayer;
        s.submittedToLab = ev.submittedToLab;
        s.labAnalyzed = ev.labAnalyzed;
        s.sourceActorId = (ev.plantedOnActorId != hyde::kInvalidActor) ? ev.plantedOnActorId : ev.sourceActorId;
        s.summary = ToNS(ev.summary);
        s.forensicDetail = ToNS(ev.forensicDetail);
        [arr addObject:s];
    }
    return arr;
}

- (NSArray<HydeCameraSnapshot *> *)cameras {
    NSMutableArray<HydeCameraSnapshot *> *arr = [NSMutableArray array];
    for (const auto &c : _world.Cameras()) {
        HydeCameraSnapshot *s = [HydeCameraSnapshot new];
        s.cameraId = c.id;
        s.name = ToNS(c.name);
        s.zoneId = ToNS(c.zoneId);
        s.pos = [HydeVec3 vecWithX:c.pos.x y:c.pos.y z:c.pos.z];
        s.yawRad = c.yawRad;
        s.range = c.range;
        s.powered = c.powered;
        s.isFake = c.isFake;
        s.tapesDestroyed = c.tapesDestroyed;
        [arr addObject:s];
    }
    return arr;
}

- (NSArray<HydeVehicleSnapshot *> *)vehicles {
    NSMutableArray<HydeVehicleSnapshot *> *arr = [NSMutableArray array];
    for (const auto &v : _world.Vehicles()) {
        HydeVehicleSnapshot *s = [HydeVehicleSnapshot new];
        s.vehicleId = v.id;
        s.name = ToNS(v.name);
        s.pos = [HydeVec3 vecWithX:v.pos.x y:v.pos.y z:v.pos.z];
        s.yawRad = v.yawRad;
        s.speed = v.speed;
        s.bodyColorHex = v.bodyColorHex;
        s.isPolice = v.isPolice;
        s.isTrafficAI = v.isTrafficAI;
        s.occupiedByPlayer = v.occupiedByPlayer;
        [arr addObject:s];
    }
    return arr;
}

- (NSArray<HydeContextActionSnapshot *> *)nearbyActions:(float)maxRange {
    NSMutableArray<HydeContextActionSnapshot *> *arr = [NSMutableArray array];
    for (const auto &a : _world.GetAvailableActionsNearPlayer(maxRange)) {
        HydeContextActionSnapshot *s = [HydeContextActionSnapshot new];
        s.kind = static_cast<NSInteger>(a.kind);
        s.targetId = a.targetId;
        s.secondaryId = a.secondaryId;
        s.label = ToNS(a.label);
        s.subtitle = ToNS(a.subtitle);
        s.distance = a.distance;
        s.isDangerous = a.isDangerous;
        [arr addObject:s];
    }
    return arr;
}

- (NSArray<HydeCorkboardPinSnapshot *> *)corkboardPins {
    NSMutableArray<HydeCorkboardPinSnapshot *> *arr = [NSMutableArray array];
    for (const auto &p : _world.CorkboardPins()) {
        HydeCorkboardPinSnapshot *s = [HydeCorkboardPinSnapshot new];
        s.pinId = p.id;
        s.category = ToNS(p.category);
        s.label = ToNS(p.label);
        s.detail = ToNS(p.detail);
        s.refActorId = p.refActorId;
        s.refEvidenceId = p.refEvidenceId;
        s.chainRole = static_cast<NSInteger>(p.chainRole);
        s.boardX = p.boardX;
        s.boardY = p.boardY;
        [arr addObject:s];
    }
    return arr;
}

- (NSArray<HydeCorkboardThreadSnapshot *> *)corkboardThreads {
    NSMutableArray<HydeCorkboardThreadSnapshot *> *arr = [NSMutableArray array];
    for (const auto &t : _world.CorkboardThreads()) {
        HydeCorkboardThreadSnapshot *s = [HydeCorkboardThreadSnapshot new];
        s.fromPin = t.fromPin;
        s.toPin = t.toPin;
        s.isContradiction = t.isContradiction;
        s.isGoldChain = t.isGoldChain;
        s.note = ToNS(t.note);
        [arr addObject:s];
    }
    return arr;
}

- (NSArray<HydeNewsSnapshot *> *)pressFeed {
    NSMutableArray<HydeNewsSnapshot *> *arr = [NSMutableArray array];
    for (auto it = _world.PressFeed().rbegin(); it != _world.PressFeed().rend(); ++it) {
        HydeNewsSnapshot *s = [HydeNewsSnapshot new];
        s.timestamp = ToNS(hyde::FormatSimClock(it->publishedTick));
        s.headline = ToNS(it->headline);
        s.body = ToNS(it->body);
        [arr addObject:s];
    }
    return arr;
}

- (NSArray<HydeGossipSnapshot *> *)gossipFeed {
    NSMutableArray<HydeGossipSnapshot *> *arr = [NSMutableArray array];
    for (auto it = _world.GossipFeed().rbegin(); it != _world.GossipFeed().rend(); ++it) {
        HydeGossipSnapshot *s = [HydeGossipSnapshot new];
        s.timestamp = ToNS(hyde::FormatSimClock(it->postedTick));
        s.author = ToNS(it->authorHandle);
        s.text = ToNS(it->text);
        s.isViralVideo = it->isViralVideo;
        [arr addObject:s];
    }
    return arr;
}

- (NSArray<HydeFeedEventSnapshot *> *)eventLog {
    NSMutableArray<HydeFeedEventSnapshot *> *arr = [NSMutableArray array];
    for (auto it = _world.EventLog().rbegin(); it != _world.EventLog().rend(); ++it) {
        HydeFeedEventSnapshot *s = [HydeFeedEventSnapshot new];
        s.timestamp = ToNS(hyde::FormatSimClock(it->tick));
        s.category = ToNS(it->category);
        s.text = ToNS(it->text);
        [arr addObject:s];
        if (arr.count >= 40) break;
    }
    return arr;
}

- (NSString *)serializeSaveV2 { return ToNS(_world.SerializeSaveV2()); }

- (BOOL)deserializeSave:(NSString *)payload error:(NSString * _Nullable * _Nullable)errorOut {
    std::string err;
    bool ok = _world.DeserializeSave(payload.UTF8String ?: "", &err);
    if (!ok && errorOut) *errorOut = ToNS(err);
    if (ok) [self syncDualSenseFeedback];
    return ok;
}

- (NSString *)exportSeedCode { return ToNS(_world.ExportSeedCode()); }

- (BOOL)startFromSeedCode:(NSString *)code goreMode:(NSInteger)goreMode playerName:(NSString *)playerName {
    hyde::WorldConfig cfg;
    if (!hyde::HydeWorld::ParseSeedCode(code.UTF8String ?: "", cfg)) return NO;
    cfg.goreMode = static_cast<hyde::GoreMode>(goreMode);
    cfg.playerName = playerName.UTF8String ?: "Alex Mercer";
    _world.Init(cfg);
    [self syncDualSenseFeedback];
    return YES;
}

- (void)syncDualSenseFeedback {
    auto heat = _world.Police().heat;
    if (heat >= hyde::HeatLevel::Lockdown) {
        hyde::controller::SetHeatLightbar(hyde::controller::LightbarMood::ReportRed);
    } else if (heat >= hyde::HeatLevel::Investigation || _world.Police().dolanTailingPlayer || _world.Player().bloodyClothing) {
        hyde::controller::SetHeatLightbar(hyde::controller::LightbarMood::WatchedAmber);
    } else {
        hyde::controller::SetHeatLightbar(hyde::controller::LightbarMood::CalmBlue);
    }

    if (_world.Config().role == hyde::Role::Killer && _world.Player().equippedPropId != hyde::kInvalidProp) {
        hyde::controller::SetRightTriggerResistance(hyde::controller::TriggerResistanceMode::DeliberateStrike, 0.7f);
    } else {
        hyde::controller::SetRightTriggerResistance(hyde::controller::TriggerResistanceMode::Off, 0.0f);
    }
}

- (void)triggerImpactHaptic:(float)strength {
    hyde::controller::PlayImpactJolt(strength);
}

@end
