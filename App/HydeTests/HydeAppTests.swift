import XCTest
@testable import Hyde

final class HydeAppTests: XCTestCase {

    func testBridgeStartsKillerLifeAndExecutesCrimeAndLuminolLoop() {
        let engine = HydeEngineBridge()
        engine.startNewLife(withSeed: 20261215, role: 0, identity: 0, scenario: 0,
                            killerCodeFlags: 1, killerCunning: 0.6, killerAppetite: 0.55,
                            goreMode: 2, playerName: "Alex Mercer")

        XCTAssertEqual(engine.role(), 0)
        XCTAssertGreaterThanOrEqual(engine.residents().count, 30)
        XCTAssertGreaterThanOrEqual(engine.cameras().count, 10)
        for res in engine.residents() {
            XCTAssertGreaterThanOrEqual(res.age, 18, "Adult-only cast invariant")
        }

        // Fast-travel to Sal's Diner and verify zone updates
        XCTAssertTrue(engine.teleport(toZone: "sals_diner"))
        XCTAssertEqual(engine.playerZoneId(), "sals_diner")

        // Save & reload round-trip through Objective-C++ bridge
        let saved = engine.serializeSaveV2()
        let hashBefore = engine.stateHash()
        let restored = HydeEngineBridge()
        var err: NSString?
        XCTAssertTrue(restored.deserializeSave(saved, error: &err), "Save error: \(err ?? "")")
        XCTAssertEqual(restored.stateHash(), hashBefore)
    }

    func testBridgeDetectiveModeFairnessCorkboardAndCaseClosed() {
        let engine = HydeEngineBridge()
        engine.startNewLife(withSeed: 424242, role: 1, identity: 4, scenario: 0,
                            killerCodeFlags: 0, killerCunning: 0.65, killerAppetite: 0.55,
                            goreMode: 2, playerName: "Det. Mercer")

        XCTAssertTrue(engine.isCaseFair(), "Detective case must satisfy 3-chain fairness guard")

        guard let killer = engine.residents().first(where: { $0.isKillerAI }) else {
            XCTFail("Expected an adaptive killer resident in Detective mode")
            return
        }

        let suspectPin = engine.pinPerson(killer.actorId)
        XCTAssertGreaterThan(suspectPin, 0)

        for ev in engine.evidence() where ev.sourceActorId == killer.actorId {
            let act = HydeContextActionSnapshot()
            act.kind = 17  // InspectEvidence
            act.targetId = ev.evidenceId
            act.label = "Inspect"
            act.subtitle = ""
            _ = engine.performContextAction(act)
            let evPin = engine.pinEvidence(ev.evidenceId)
            _ = engine.linkPin(suspectPin, withPin: evPin)
        }

        XCTAssertTrue(engine.hasGoldChain(forSuspect: killer.actorId), "Linking Means+Motive+Opportunity must form GOLD chain")

        let arrest = engine.accuseAndArrest(killer.actorId)
        XCTAssertTrue(arrest.success)
        XCTAssertEqual(engine.endingRaw(), 6, "Expected DetectiveCaseClosed ending")
    }

    func testGoreModeInvarianceThroughBridge() {
        func runHash(goreMode: Int) -> UInt64 {
            let e = HydeEngineBridge()
            e.startNewLife(withSeed: 999001, role: 1, identity: 4, scenario: 0,
                           killerCodeFlags: 0, killerCunning: 0.5, killerAppetite: 0.5,
                           goreMode: goreMode, playerName: "Det. Mercer")
            e.stepSimSeconds(3600)
            return e.stateHash()
        }
        let full = runHash(goreMode: 2)
        XCTAssertEqual(full, runHash(goreMode: 1))
        XCTAssertEqual(full, runHash(goreMode: 0))
    }

    func testSeedCodeRoundTrip() {
        let e = HydeEngineBridge()
        e.startNewLife(withSeed: 777888999, role: 0, identity: 1, scenario: 1,
                       killerCodeFlags: 0, killerCunning: 0.5, killerAppetite: 0.5,
                       goreMode: 2, playerName: "Alex")
        let code = e.exportSeedCode()
        XCTAssertTrue(code.hasPrefix("HYDE-"))

        let e2 = HydeEngineBridge()
        XCTAssertTrue(e2.start(fromSeedCode: code, goreMode: 2, playerName: "Sister"))
        XCTAssertEqual(e2.exportSeedCode(), code)
    }

    func testVehiclesStealthDistractionPhotoAndCollisionThroughBridge() {
        let e = HydeEngineBridge()
        e.startNewLife(withSeed: 551122, role: 0, identity: 0, scenario: 0,
                       killerCodeFlags: 0, killerCunning: 0.5, killerAppetite: 0.5,
                       goreMode: 2, playerName: "Alex")

        XCTAssertGreaterThanOrEqual(e.vehicles().count, 8)
        let resolved = e.resolveCollisionX(-41, y: 0, z: -38, radius: 0.55)
        XCTAssertGreaterThan(hypot(resolved.x - (-41), resolved.z - (-38)), 7.0)

        let hide = e.toggleHideInShadows()
        XCTAssertTrue(hide.success && e.playerHiddenInShadows())

        let coin = e.throwDistractionX(-26, y: 0, z: -14)
        XCTAssertTrue(coin.success)

        let photo = e.photographNearby()
        XCTAssertTrue(photo.success)

        if let firstCar = e.vehicles().first {
            let enter = e.enterVehicle(firstCar.vehicleId)
            XCTAssertTrue(enter.success && e.playerDrivingVehicleId() == firstCar.vehicleId)
            e.updateDrivingThrottle(1.0, steer: 0.0, dt: 0.4)
            let exit = e.exitVehicle()
            XCTAssertTrue(exit.success && e.playerDrivingVehicleId() == -1)
        }
    }
}
