#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

@interface HydeVec3 : NSObject
@property (nonatomic, assign) float x;
@property (nonatomic, assign) float y;
@property (nonatomic, assign) float z;
+ (instancetype)vecWithX:(float)x y:(float)y z:(float)z;
@end

@interface HydeZoneSnapshot : NSObject
@property (nonatomic, copy) NSString *zoneId;
@property (nonatomic, copy) NSString *name;
@property (nonatomic, assign) NSInteger districtId;
@property (nonatomic, strong) HydeVec3 *anchor;
@property (nonatomic, assign) BOOL isIndoor;
@property (nonatomic, assign) BOOL isRooftop;
@property (nonatomic, assign) float fearLevel;
@end

@interface HydeResidentSnapshot : NSObject
@property (nonatomic, assign) NSInteger actorId;
@property (nonatomic, copy) NSString *stringId;
@property (nonatomic, copy) NSString *name;
@property (nonatomic, assign) NSInteger age;
@property (nonatomic, copy) NSString *group;
@property (nonatomic, copy) NSString *roleTitle;
@property (nonatomic, copy) NSString *voiceSample;
@property (nonatomic, copy) NSString *activity;
@property (nonatomic, copy) NSString *zoneId;
@property (nonatomic, strong) HydeVec3 *pos;
@property (nonatomic, assign) float yawRad;
@property (nonatomic, assign) NSInteger state;       // ResidentState raw value
@property (nonatomic, assign) NSInteger outfit;      // DisguiseType raw value
@property (nonatomic, assign) BOOL isNamed;
@property (nonatomic, assign) BOOL isPolice;
@property (nonatomic, assign) BOOL isKillerAI;
@property (nonatomic, assign) BOOL clothingBloody;
@property (nonatomic, assign) BOOL scheduleLearned;
@property (nonatomic, assign) BOOL hasWarrant;
@property (nonatomic, assign) float suspicionOfPlayer;
@property (nonatomic, assign) float composure;
@property (nonatomic, assign) NSInteger lastReaction;
@end

@interface HydePropSnapshot : NSObject
@property (nonatomic, assign) NSInteger propId;
@property (nonatomic, copy) NSString *name;
@property (nonatomic, copy) NSString *zoneId;
@property (nonatomic, copy) NSString *desc;
@property (nonatomic, strong) HydeVec3 *pos;
@property (nonatomic, assign) NSUInteger tags;
@property (nonatomic, assign) NSInteger weaponTag;
@property (nonatomic, assign) NSInteger disguiseGrant;
@property (nonatomic, assign) BOOL pickedUp;
@property (nonatomic, assign) BOOL isLocked;
@property (nonatomic, assign) BOOL isTampered;
@property (nonatomic, assign) BOOL isPoisoned;
@property (nonatomic, assign) BOOL isBurning;
@property (nonatomic, assign) BOOL hasHiddenBody;
@end

@interface HydeEvidenceSnapshot : NSObject
@property (nonatomic, assign) NSInteger evidenceId;
@property (nonatomic, assign) NSInteger kind;
@property (nonatomic, assign) NSInteger chainRole;
@property (nonatomic, assign) NSInteger spatterPattern;
@property (nonatomic, copy) NSString *zoneId;
@property (nonatomic, strong) HydeVec3 *pos;
@property (nonatomic, assign) float nakedEyeVisibility;
@property (nonatomic, assign) float luminolVisibility;
@property (nonatomic, assign) BOOL uvVisible;
@property (nonatomic, assign) BOOL cleanedWithBleach;
@property (nonatomic, assign) BOOL discoveredByPlayer;
@property (nonatomic, assign) BOOL collectedByPlayer;
@property (nonatomic, assign) BOOL submittedToLab;
@property (nonatomic, assign) BOOL labAnalyzed;
@property (nonatomic, assign) NSInteger sourceActorId;
@property (nonatomic, copy) NSString *summary;
@property (nonatomic, copy) NSString *forensicDetail;
@end

@interface HydeCameraSnapshot : NSObject
@property (nonatomic, assign) NSInteger cameraId;
@property (nonatomic, copy) NSString *name;
@property (nonatomic, copy) NSString *zoneId;
@property (nonatomic, strong) HydeVec3 *pos;
@property (nonatomic, assign) float yawRad;
@property (nonatomic, assign) float range;
@property (nonatomic, assign) BOOL powered;
@property (nonatomic, assign) BOOL isFake;
@property (nonatomic, assign) BOOL tapesDestroyed;
@end

@interface HydeVehicleSnapshot : NSObject
@property (nonatomic, assign) NSInteger vehicleId;
@property (nonatomic, copy) NSString *name;
@property (nonatomic, strong) HydeVec3 *pos;
@property (nonatomic, assign) float yawRad;
@property (nonatomic, assign) float speed;
@property (nonatomic, assign) uint32_t bodyColorHex;
@property (nonatomic, assign) BOOL isPolice;
@property (nonatomic, assign) BOOL isTrafficAI;
@property (nonatomic, assign) BOOL occupiedByPlayer;
@end

@interface HydeContextActionSnapshot : NSObject
@property (nonatomic, assign) NSInteger kind;
@property (nonatomic, assign) NSInteger targetId;
@property (nonatomic, assign) NSInteger secondaryId;
@property (nonatomic, copy) NSString *label;
@property (nonatomic, copy) NSString *subtitle;
@property (nonatomic, assign) float distance;
@property (nonatomic, assign) BOOL isDangerous;
@end

@interface HydeCorkboardPinSnapshot : NSObject
@property (nonatomic, assign) NSInteger pinId;
@property (nonatomic, copy) NSString *category;
@property (nonatomic, copy) NSString *label;
@property (nonatomic, copy) NSString *detail;
@property (nonatomic, assign) NSInteger refActorId;
@property (nonatomic, assign) NSInteger refEvidenceId;
@property (nonatomic, assign) NSInteger chainRole;
@property (nonatomic, assign) float boardX;
@property (nonatomic, assign) float boardY;
@end

@interface HydeCorkboardThreadSnapshot : NSObject
@property (nonatomic, assign) NSInteger fromPin;
@property (nonatomic, assign) NSInteger toPin;
@property (nonatomic, assign) BOOL isContradiction;
@property (nonatomic, assign) BOOL isGoldChain;
@property (nonatomic, copy) NSString *note;
@end

@interface HydeDialogueReplySnapshot : NSObject
@property (nonatomic, assign) NSInteger speakerId;
@property (nonatomic, copy) NSString *speakerName;
@property (nonatomic, copy) NSString *roleTitle;
@property (nonatomic, copy) NSString *text;
@property (nonatomic, copy) NSString *tellHint;
@property (nonatomic, assign) float suspicion;
@property (nonatomic, assign) float composure;
@property (nonatomic, assign) BOOL confessed;
@property (nonatomic, assign) BOOL falseConfession;
@end

@interface HydeActionResultSnapshot : NSObject
@property (nonatomic, assign) BOOL success;
@property (nonatomic, copy) NSString *message;
@property (nonatomic, copy) NSString *innerVoice;
@property (nonatomic, assign) NSInteger witnessesAlerted;
@end

@interface HydeNewsSnapshot : NSObject
@property (nonatomic, copy) NSString *timestamp;
@property (nonatomic, copy) NSString *headline;
@property (nonatomic, copy) NSString *body;
@end

@interface HydeGossipSnapshot : NSObject
@property (nonatomic, copy) NSString *timestamp;
@property (nonatomic, copy) NSString *author;
@property (nonatomic, copy) NSString *text;
@property (nonatomic, assign) BOOL isViralVideo;
@end

@interface HydeFeedEventSnapshot : NSObject
@property (nonatomic, copy) NSString *timestamp;
@property (nonatomic, copy) NSString *category;
@property (nonatomic, copy) NSString *text;
@end

@interface HydeEngineBridge : NSObject

- (void)startNewLifeWithSeed:(uint64_t)seed
                        role:(NSInteger)role
                    identity:(NSInteger)identity
                    scenario:(NSInteger)scenario
             killerCodeFlags:(uint32_t)codeFlags
               killerCunning:(float)cunning
              killerAppetite:(float)appetite
                    goreMode:(NSInteger)goreMode
                  playerName:(NSString *)playerName;

- (void)stepSimSeconds:(int32_t)deltaSeconds;

// Player controls
- (void)setPlayerPositionX:(float)x y:(float)y z:(float)z yawRad:(float)yaw;
- (HydeVec3 *)resolveCollisionX:(float)x y:(float)y z:(float)z radius:(float)radius;
- (void)setPlayerSneaking:(BOOL)sneaking;
- (void)setPlayerFlashlight:(BOOL)on;
- (void)setPlayerFocusMode:(BOOL)on;
- (void)setGoreMode:(NSInteger)goreMode;
- (BOOL)teleportToZone:(NSString *)zoneId;
- (HydeActionResultSnapshot *)toggleHideInShadows;
- (HydeActionResultSnapshot *)throwDistractionX:(float)x y:(float)y z:(float)z;
- (HydeActionResultSnapshot *)photographNearby;
- (HydeActionResultSnapshot *)enterVehicle:(NSInteger)vehicleId;
- (HydeActionResultSnapshot *)exitVehicle;
- (void)updateDrivingThrottle:(float)throttle steer:(float)steer dt:(float)dt;

// Actions
- (HydeActionResultSnapshot *)performContextAction:(HydeContextActionSnapshot *)action;
- (HydeActionResultSnapshot *)equipProp:(NSInteger)propId;
- (HydeActionResultSnapshot *)equipDisguise:(NSInteger)disguiseRaw;
- (HydeActionResultSnapshot *)sprayLuminol;
- (HydeActionResultSnapshot *)scanUV;
- (HydeActionResultSnapshot *)submitEvidenceToLab:(NSInteger)evidenceId priority:(BOOL)priority;
- (HydeActionResultSnapshot *)requestWarrantForActor:(NSInteger)actorId;
- (HydeActionResultSnapshot *)accuseAndArrest:(NSInteger)actorId;
- (HydeActionResultSnapshot *)spreadRumourTo:(NSInteger)listenerId about:(NSInteger)aboutId claim:(NSString *)claim;
- (HydeActionResultSnapshot *)stopKillingAndRetire;
- (HydeActionResultSnapshot *)sleepHours:(NSInteger)hours;
- (HydeDialogueReplySnapshot *)askResident:(NSInteger)actorId topic:(NSInteger)topic aboutActor:(NSInteger)aboutActorId;
- (HydeDialogueReplySnapshot *)interrogateResident:(NSInteger)actorId tactic:(NSInteger)tactic evidenceId:(NSInteger)evidenceId;

// Corkboard
- (NSInteger)pinPerson:(NSInteger)actorId;
- (NSInteger)pinEvidence:(NSInteger)evidenceId;
- (HydeActionResultSnapshot *)linkPin:(NSInteger)pinA withPin:(NSInteger)pinB;
- (BOOL)hasGoldChainForSuspect:(NSInteger)actorId;

// State queries
- (NSString *)formattedClock;
- (int64_t)simTick;
- (NSInteger)currentHour;
- (NSInteger)role;
- (NSInteger)identity;
- (NSInteger)goreMode;
- (NSInteger)weatherRaw;
- (NSString *)weatherName;
- (NSInteger)heatLevel;
- (NSString *)heatName;
- (NSInteger)policeStage;
- (float)pressPressure;
- (float)politicalCapital;
- (float)dolanSuspicion;
- (BOOL)dolanTailing;
- (NSInteger)endingRaw;
- (NSString *)endingTitle;
- (NSString *)endingSummary;
- (NSString *)fairnessSummary;
- (BOOL)isCaseFair;
- (uint64_t)stateHash;

// Player queries
- (HydeVec3 *)playerPos;
- (float)playerYaw;
- (NSString *)playerZoneId;
- (NSString *)playerZoneName;
- (NSString *)playerDistrictName;
- (BOOL)playerSneaking;
- (BOOL)playerHiddenInShadows;
- (NSInteger)playerDrivingVehicleId;
- (BOOL)playerFlashlight;
- (BOOL)playerFocus;
- (BOOL)playerBloody;
- (BOOL)playerWearingGloves;
- (NSInteger)playerDisguise;
- (NSString *)playerDisguiseName;
- (NSInteger)playerEquippedPropId;
- (NSInteger)playerDraggingBodyId;
- (float)playerStress;
- (float)playerReputationCollege;
- (NSInteger)playerKills;
- (NSInteger)playerCodeAdherences;
- (NSInteger)playerCodeViolations;
- (BOOL)playerObligationDone;
- (NSString *)playerObligationZone;
- (NSInteger)playerCash;
- (NSArray<NSNumber *> *)unlockedDisguises;
- (NSArray<HydePropSnapshot *> *)inventoryProps;

// World snapshots
- (NSArray<HydeZoneSnapshot *> *)zones;
- (NSArray<HydeResidentSnapshot *> *)residents;
- (NSArray<HydePropSnapshot *> *)props;
- (NSArray<HydeEvidenceSnapshot *> *)evidence;
- (NSArray<HydeCameraSnapshot *> *)cameras;
- (NSArray<HydeVehicleSnapshot *> *)vehicles;
- (NSArray<HydeContextActionSnapshot *> *)nearbyActions:(float)maxRange;
- (NSArray<HydeCorkboardPinSnapshot *> *)corkboardPins;
- (NSArray<HydeCorkboardThreadSnapshot *> *)corkboardThreads;
- (NSArray<HydeNewsSnapshot *> *)pressFeed;
- (NSArray<HydeGossipSnapshot *> *)gossipFeed;
- (NSArray<HydeFeedEventSnapshot *> *)eventLog;

// Save / Load / Seed Codes
- (NSString *)serializeSaveV2;
- (BOOL)deserializeSave:(NSString *)payload error:(NSString * _Nullable * _Nullable)errorOut;
- (NSString *)exportSeedCode;
- (BOOL)startFromSeedCode:(NSString *)code goreMode:(NSInteger)goreMode playerName:(NSString *)playerName;

// Hardware DualSense Feedback Trigger
- (void)syncDualSenseFeedback;
- (void)triggerImpactHaptic:(float)strength;

@end

NS_ASSUME_NONNULL_END
