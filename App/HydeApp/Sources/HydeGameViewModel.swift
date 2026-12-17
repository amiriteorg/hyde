import Foundation
import SceneKit
import SwiftUI
import Combine

enum HydeOverlayPanel: Equatable {
    case none
    case dialogue(Int)      // resident actorId
    case corkboard          // Detective Corkboard / Killer Journal
    case phone              // Redhook Ledger, Gossip, Map, System
    case disguiseWheel      // Quick Disguise & Inventory Wheel
}

enum HydeScreenState {
    case title
    case playing
}

final class HydeGameViewModel: ObservableObject {
    let engine = HydeEngineBridge()
    let input = HydeInputController()

    @Published var screen: HydeScreenState = .title
    @Published var activePanel: HydeOverlayPanel = .none

    // Title setup state
    @Published var selectedRole: Int = 0          // 0 Killer, 1 Detective, 2 Free Life
    @Published var selectedIdentity: Int = 0
    @Published var selectedScenario: Int = 0
    @Published var selectedGoreMode: Int = 2      // Full by default
    @Published var codeFlags: UInt32 = 0
    @Published var killerCunning: Float = 0.6
    @Published var killerAppetite: Float = 0.55
    @Published var customSeedInput: String = ""
    @Published var seedCodeInput: String = ""
    @Published var daySpeedMultiplier: Double = 1.0  // 1.0 = ~30 min/day, 0.5 slower, 2.0 faster

    // Live HUD state refreshed from HydeEngineBridge
    @Published var clockText: String = "Day 1 · 08:00"
    @Published var weatherName: String = "Rain"
    @Published var weatherRaw: Int = 2
    @Published var currentHour: Int = 8
    @Published var zoneName: String = "Corliss College Courtyard"
    @Published var districtName: String = "Corliss College"
    @Published var heatLevel: Int = 0
    @Published var heatName: String = "0 · Background"
    @Published var pressPressure: Float = 0
    @Published var politicalCapital: Float = 1
    @Published var dolanSuspicion: Float = 0
    @Published var dolanTailing: Bool = false

    @Published var playerPos: HydeVec3 = HydeVec3(x: -26, y: 0, z: -14)
    @Published var playerYaw: Float = 0
    @Published var sneaking: Bool = false
    @Published var hiddenInShadows: Bool = false
    @Published var drivingVehicleId: Int = -1
    @Published var flashlightOn: Bool = false
    @Published var focusMode: Bool = false
    @Published var luminolFlashRemaining: Double = 0
    @Published var shoulderRight: Bool = true
    @Published var showTouchStick: Bool = true
    @Published var bloodyClothing: Bool = false
    @Published var wearingGloves: Bool = false
    @Published var disguiseRaw: Int = 1
    @Published var disguiseName: String = "Corliss Blazer"
    @Published var draggingBodyId: Int = -1
    @Published var equippedPropId: Int = -1
    @Published var stress: Float = 0.1
    @Published var reputationCollege: Float = 0.72
    @Published var killsCommitted: Int = 0
    @Published var codeAdherences: Int = 0
    @Published var codeViolations: Int = 0
    @Published var obligationDone: Bool = false
    @Published var obligationZone: String = "college_lecture"
    @Published var cash: Int = 120
    @Published var goreMode: Int = 2

    @Published var endingRaw: Int = 0
    @Published var endingTitle: String = ""
    @Published var endingSummary: String = ""
    @Published var fairnessSummary: String = ""

    @Published var zones: [HydeZoneSnapshot] = []
    @Published var residents: [HydeResidentSnapshot] = []
    @Published var props: [HydePropSnapshot] = []
    @Published var evidence: [HydeEvidenceSnapshot] = []
    @Published var cameras: [HydeCameraSnapshot] = []
    @Published var vehicles: [HydeVehicleSnapshot] = []
    @Published var nearbyActions: [HydeContextActionSnapshot] = []
    @Published var inventoryProps: [HydePropSnapshot] = []
    @Published var unlockedDisguises: [Int] = []
    @Published var pins: [HydeCorkboardPinSnapshot] = []
    @Published var threads: [HydeCorkboardThreadSnapshot] = []
    @Published var pressFeed: [HydeNewsSnapshot] = []
    @Published var gossipFeed: [HydeGossipSnapshot] = []
    @Published var eventLog: [HydeFeedEventSnapshot] = []

    // Dialogue / Interrogation state
    @Published var activeDialogueReply: HydeDialogueReplySnapshot?
    @Published var toastMessage: String = ""
    @Published var innerVoiceMessage: String = ""
    @Published var selectedPinForLinking: Int? = nil
    @Published var hasSavedLife: Bool = false

    // Camera yaw/pitch updated by 3D scene & controller
    var cameraYaw: Float = 0.0
    var cameraPitch: Float = -0.15
    var cameraNeedsSnap: Bool = true
    var cinemaVistaCamera: SCNVector3? = nil
    var cinemaVistaLookAt: SCNVector3? = nil
    @Published var cinemaHudHidden: Bool = false

    private var simAccumulator: Double = 0
    private var uiRefreshCounter: Int = 0
    private let saveKey = "hyde_saved_life_v2"

    init() {
        hasSavedLife = UserDefaults.standard.string(forKey: saveKey) != nil
        wireControllerCallbacks()
        handleLaunchArgumentsIfPresent()
    }

    private func handleLaunchArgumentsIfPresent() {
        let args = ProcessInfo.processInfo.arguments
        if let idx = args.firstIndex(of: "-autoStart"), idx + 1 < args.count {
            let mode = args[idx + 1]
            if mode == "killer" {
                selectedRole = 0; selectedIdentity = 0
                startNewLife()
            } else if mode == "detective" {
                selectedRole = 1; selectedIdentity = 4
                startNewLife()
            }
            if let pIdx = args.firstIndex(of: "-openPanel"), pIdx + 1 < args.count {
                let p = args[pIdx + 1]
                if p == "corkboard" {
                    // Pre-pin a couple clues for rich corkboard inspection
                    if let ev = evidence.first { _ = engine.pinEvidence(ev.evidenceId) }
                    if let res = residents.first { _ = engine.pinPerson(res.actorId) }
                    refreshSnapshot()
                    activePanel = .corkboard
                } else if p == "phone" {
                    activePanel = .phone
                } else if p == "dialogue", let res = residents.first(where: { $0.isNamed && $0.state == 0 }) {
                    openDialogue(actorId: res.actorId)
                }
            }
            if args.contains("-controllerMode") {
                showTouchStick = false
            }
            if args.contains("-night") {
                // Advance cleanly into rainy Redhook night (~21:40)
                let curH = engine.currentHour()
                let deltaH = (21 - curH + 24) % 24
                if deltaH > 0 {
                    engine.stepSimSeconds(Int32(deltaH * 3600 + 2400))
                }
                refreshSnapshot()
            }
            if args.contains("-triggerLuminol") {
                _ = sprayLuminol()
            }
            if let gIdx = args.firstIndex(of: "-gameplayShot"), gIdx + 1 < args.count {
                applyLiveGameplayShot(args[gIdx + 1])
            }
            if let vIdx = args.firstIndex(of: "-vista"), vIdx + 1 < args.count {
                applyWorldVista(args[vIdx + 1], hideHud: args.contains("-cleanShot"))
            }
        }
    }

    /// Sets up authentic real-time over-the-shoulder / driving gameplay positions (with full live HUD!)
    func applyLiveGameplayShot(_ id: String) {
        cinemaHudHidden = false
        cinemaVistaCamera = nil
        cinemaVistaLookAt = nil
        switch id {
        case "killer_street":
            // Rainy night over-the-shoulder walk down Redhook Avenue past Corliss College, cruiser & suspension bridge!
            _ = engine.teleport(toZone: "college_courtyard")
            engine.setPlayerPositionX(-3.2, y: 0, z: -12.0, yawRad: 0.04)
            cameraYaw = Float.pi - 0.06
            cameraPitch = -0.10
            cameraNeedsSnap = true
        case "detective_luminol":
            // Detective mode Luminol crime scene right outside Sal's All-Night Diner / Cutter's Row!
            _ = engine.teleport(toZone: "cutters_row")
            if let target = engine.residents().first(where: { $0.state == 2 }) {
                let tx = target.pos.x, ty = target.pos.y, tz = target.pos.z
                let px = tx - 2.3, pz = tz - 2.4
                let yawToBody = atan2(tx - px, tz - pz)
                engine.setPlayerPositionX(px, y: ty, z: pz, yawRad: yawToBody)
                cameraYaw = yawToBody + Float.pi - 0.25
                cameraPitch = -0.22
                cameraNeedsSnap = true
                _ = sprayLuminol()
                luminolFlashRemaining = 12.0
            } else if let target = engine.residents().first(where: { $0.isNamed && !$0.isPolice && $0.state == 0 }) {
                let atk = HydeContextActionSnapshot()
                atk.kind = 2; atk.targetId = target.actorId; atk.label = "Strike"; atk.subtitle = ""; atk.isDangerous = true
                _ = engine.performContextAction(atk)
                let tx = target.pos.x, ty = target.pos.y, tz = target.pos.z
                let px = tx - 2.1, pz = tz + 2.5
                let yawToBody = atan2(tx - px, tz - pz)
                engine.setPlayerPositionX(px, y: ty, z: pz, yawRad: yawToBody)
                cameraYaw = yawToBody + Float.pi - 0.24
                cameraPitch = -0.24
                cameraNeedsSnap = true
                _ = sprayLuminol()
                luminolFlashRemaining = 12.0
            }
        case "driving_avenue":
            // Seated inside & driving a patrol cruiser / sedan straight down rain-slick Redhook Avenue!
            if let veh = engine.vehicles().first(where: { $0.isTrafficAI }) ?? engine.vehicles().first {
                engine.setPlayerPositionX(veh.pos.x, y: veh.pos.y, z: veh.pos.z, yawRad: veh.yawRad)
                _ = engine.enterVehicle(veh.vehicleId)
                engine.updateDrivingThrottle(1.0, steer: 0.0, dt: 0.35)
                cameraNeedsSnap = true
            }
        case "waterfront_ferry":
            // Rainy night over-the-shoulder walk down Timber Pier 1 toward MV Blackwater Ferry & Bridge
            _ = engine.teleport(toZone: "waterfront_piers")
            engine.setPlayerPositionX(-15.5, y: 0.35, z: 79.0, yawRad: 0.52)
            cameraYaw = Float.pi + 0.52
            cameraPitch = -0.10
            cameraNeedsSnap = true
        case "diner_street":
            // Rainy night over-the-shoulder outside Sal's All-Night Diner storefront (clear sightline!)
            _ = engine.teleport(toZone: "cutters_row")
            engine.setPlayerPositionX(-26.5, y: 0.18, z: 54.5, yawRad: -0.58)
            cameraYaw = Float.pi - 0.58
            cameraPitch = -0.09
            cameraNeedsSnap = true
        case "ravenhill_park":
            // Over-the-shoulder walk along Ravenhill Park flagstone path facing pond & stone footbridge
            _ = engine.teleport(toZone: "ravenhill_park")
            engine.setPlayerPositionX(26.0, y: 0.18, z: -22.5, yawRad: 2.52)
            cameraYaw = 2.52 - Float.pi
            cameraPitch = -0.12
            cameraNeedsSnap = true
        case "subway_station":
            // Over-the-shoulder on Ravenhill Park underground subway platform watching train pass
            _ = engine.teleport(toZone: "subway_ravenhill")
            engine.setPlayerPositionX(9.2, y: -5.0, z: -24.5, yawRad: -0.78)
            cameraYaw = Float.pi - 0.78
            cameraPitch = -0.08
            cameraNeedsSnap = true
        default:
            break
        }
        refreshSnapshot()
    }

    func applyWorldVista(_ id: String, hideHud: Bool = false) {
        cinemaHudHidden = hideHud
        switch id {
        case "corliss":
            _ = engine.teleport(toZone: "college_courtyard")
            engine.setPlayerPositionX(-29.0, y: 0, z: -13.0, yawRad: Float.pi)
            cinemaVistaCamera = SCNVector3(-29.0, 4.4, -4.5)
            cinemaVistaLookAt = SCNVector3(-29.0, 5.2, -30.0)
        case "rooftop":
            _ = engine.teleport(toZone: "college_roof")
            engine.setPlayerPositionX(-26.0, y: 7.2, z: -28.0, yawRad: 0.55)
            // Front-south roof overlook clear of the Clock Tower, framing skyline, park & construction crane!
            cinemaVistaCamera = SCNVector3(-32.0, 10.6, -26.5)
            cinemaVistaLookAt = SCNVector3(14.0, 5.0, 16.0)
        case "ashgrove":
            _ = engine.teleport(toZone: "ashgrove_street")
            engine.setPlayerPositionX(-25.0, y: 0, z: 22.0, yawRad: -1.1)
            cinemaVistaCamera = SCNVector3(-12.0, 5.2, 12.0)
            cinemaVistaLookAt = SCNVector3(-37.0, 5.6, 30.0)
        case "park":
            _ = engine.teleport(toZone: "ravenhill_park")
            engine.setPlayerPositionX(26.0, y: 0, z: -24.0, yawRad: 0.65)
            cinemaVistaCamera = SCNVector3(21.0, 5.2, -16.0)
            cinemaVistaLookAt = SCNVector3(38.0, 2.2, -37.0)
        case "precinct":
            _ = engine.teleport(toZone: "ashgrove_precinct")
            engine.setPlayerPositionX(22.0, y: 0, z: 30.0, yawRad: 0.25)
            cinemaVistaCamera = SCNVector3(14.5, 5.2, 20.0)
            cinemaVistaLookAt = SCNVector3(29.0, 5.8, 36.0)
        case "waterfront":
            _ = engine.teleport(toZone: "waterfront_piers")
            engine.setPlayerPositionX(-14.0, y: 0, z: 80.0, yawRad: 0.35)
            cinemaVistaCamera = SCNVector3(-24.0, 6.4, 70.0)
            cinemaVistaLookAt = SCNVector3(-1.0, 2.6, 97.0)
        case "diner":
            _ = engine.teleport(toZone: "cutters_row")
            engine.setPlayerPositionX(-26.0, y: 0, z: 57.5, yawRad: Float.pi)
            cinemaVistaCamera = SCNVector3(-18.0, 3.8, 49.0)
            cinemaVistaLookAt = SCNVector3(-33.0, 2.8, 64.0)
        case "subway":
            _ = engine.teleport(toZone: "subway_ravenhill")
            engine.setPlayerPositionX(11.0, y: -5.0, z: -26.0, yawRad: -1.2)
            cinemaVistaCamera = SCNVector3(14.5, -2.4, -36.0)
            cinemaVistaLookAt = SCNVector3(1.5, -3.5, -14.0)
        case "luminol_crime":
            _ = engine.teleport(toZone: "college_courtyard")
            if let target = engine.residents().first(where: { $0.isNamed && !$0.isPolice && $0.state == 0 }) {
                let atk = HydeContextActionSnapshot()
                atk.kind = 2; atk.targetId = target.actorId; atk.label = "Strike"; atk.subtitle = ""; atk.isDangerous = true
                _ = engine.performContextAction(atk)
                engine.setPlayerPositionX(target.pos.x - 3.6, y: target.pos.y, z: target.pos.z + 4.4, yawRad: 0.65)
                _ = sprayLuminol()
                cinemaVistaCamera = SCNVector3(target.pos.x - 4.6, target.pos.y + 3.2, target.pos.z + 5.0)
                cinemaVistaLookAt = SCNVector3(target.pos.x, target.pos.y + 0.3, target.pos.z)
            }
        default:
            cinemaVistaCamera = nil
            cinemaVistaLookAt = nil
        }
        refreshSnapshot()
    }

    private func wireControllerCallbacks() {
        input.onPrimaryInteract = { [weak self] in
            guard let self else { return }
            if self.activePanel == .none, let first = self.nearbyActions.first {
                self.executeAction(first)
            }
        }
        input.onSecondaryInteract = { [weak self] in
            guard let self else { return }
            if self.activePanel == .none, self.nearbyActions.count > 1 {
                self.executeAction(self.nearbyActions[1])
            } else if self.activePanel == .none, let first = self.nearbyActions.first {
                self.executeAction(first)
            }
        }
        input.onBackOrDrop = { [weak self] in
            guard let self else { return }
            if self.activePanel != .none {
                self.activePanel = .none
            } else if self.draggingBodyId != -1 {
                if let drop = self.nearbyActions.first(where: { $0.kind == 13 }) {
                    self.executeAction(drop)
                }
            }
        }
        input.onToggleBoard = { [weak self] in
            guard let self else { return }
            self.activePanel = (self.activePanel == .corkboard) ? .none : .corkboard
        }
        input.onToggleSneak = { [weak self] in self?.toggleSneak() }
        input.onSwapShoulder = { [weak self] in self?.shoulderRight.toggle() }
        input.onToggleTorch = { [weak self] in self?.toggleFlashlight() }
        input.onToggleFocus = { [weak self] in self?.toggleFocusMode() }
        input.onUseToolOrAttack = { [weak self] in
            guard let self, self.activePanel == .none else { return }
            if self.selectedRole == 1 {
                _ = self.sprayLuminol()
            } else if let atk = self.nearbyActions.first(where: { $0.kind == 2 || $0.kind == 3 }) {
                self.executeAction(atk)
            }
        }
        input.onEavesdropStalk = { [weak self] in
            guard let self, self.activePanel == .none else { return }
            if let stalk = self.nearbyActions.first(where: { $0.kind == 1 }) {
                self.executeAction(stalk)
            }
        }
        input.onTogglePhone = { [weak self] in
            guard let self else { return }
            self.activePanel = (self.activePanel == .phone) ? .none : .phone
        }
        input.onToggleDisguiseWheel = { [weak self] in
            guard let self else { return }
            self.activePanel = (self.activePanel == .disguiseWheel) ? .none : .disguiseWheel
        }
        input.onCycleItem = { [weak self] dir in self?.cycleEquippedItem(delta: dir) }
        input.onPause = { [weak self] in
            guard let self else { return }
            self.activePanel = (self.activePanel == .phone) ? .none : .phone
        }
    }

    func startNewLife() {
        let trimmedCode = seedCodeInput.trimmingCharacters(in: .whitespacesAndNewlines)
        if !trimmedCode.isEmpty {
            if engine.start(fromSeedCode: trimmedCode, goreMode: selectedGoreMode, playerName: "Alex Mercer") {
                selectedRole = engine.role()
                selectedIdentity = engine.identity()
                activePanel = .none
                screen = .playing
                refreshSnapshot()
                showToast("Loaded shared seed: \(trimmedCode)")
                return
            } else {
                showToast("Invalid seed code checksum — check spelling.")
                return
            }
        }

        let seedVal: UInt64
        if let parsed = UInt64(customSeedInput.trimmingCharacters(in: .whitespacesAndNewlines)), parsed > 0 {
            seedVal = parsed
        } else {
            seedVal = 20261215 + UInt64(selectedRole * 101 + selectedIdentity * 17 + selectedScenario * 7)
        }

        engine.startNewLife(withSeed: seedVal,
                            role: selectedRole,
                            identity: selectedIdentity,
                            scenario: selectedScenario,
                            killerCodeFlags: codeFlags,
                            killerCunning: killerCunning,
                            killerAppetite: killerAppetite,
                            goreMode: selectedGoreMode,
                            playerName: "Alex Mercer")
        cameraYaw = (selectedRole == 1) ? -0.68 : 0.15
        cameraPitch = -0.14
        cameraNeedsSnap = true
        activePanel = .none
        screen = .playing
        refreshSnapshot()
        // Face the player cleanly away from the over-the-shoulder camera (true GTA/Hitman framing)
        if selectedRole == 1, let victim = residents.first(where: { $0.state == 2 }) {
            let dx = playerPos.x - victim.pos.x
            let dz = playerPos.z - victim.pos.z
            cameraYaw = atan2(dx, dz)
            let faceVictimYaw = atan2(victim.pos.x - playerPos.x, victim.pos.z - playerPos.z)
            engine.setPlayerPositionX(playerPos.x, y: playerPos.y, z: playerPos.z, yawRad: faceVictimYaw)
            refreshSnapshot()
        } else {
            engine.setPlayerPositionX(playerPos.x, y: playerPos.y, z: playerPos.z, yawRad: Float.pi)
            refreshSnapshot()
        }
        saveLifeToDisk()
    }

    func resumeSavedLife() {
        guard let payload = UserDefaults.standard.string(forKey: saveKey) else { return }
        var err: NSString?
        if engine.deserializeSave(payload, error: &err) {
            selectedRole = engine.role()
            selectedIdentity = engine.identity()
            selectedGoreMode = engine.goreMode()
            activePanel = .none
            screen = .playing
            refreshSnapshot()
            showToast("Resumed Redhook life · \(engine.formattedClock())")
        } else {
            showToast("Save load failed: \(err ?? "unknown")")
        }
    }

    func saveLifeToDisk() {
        let payload = engine.serializeSaveV2()
        UserDefaults.standard.set(payload, forKey: saveKey)
        hasSavedLife = true
    }

    func updateFrame(dt: Double) {
        guard screen == .playing, endingRaw == 0 else { return }
        let clampedDt = min(dt, 0.05)

        if luminolFlashRemaining > 0 {
            luminolFlashRemaining = max(0, luminolFlashRemaining - clampedDt)
        }

        // Camera look update (even when paused? Only during active play)
        if activePanel == .none {
            let (ldx, ldy) = input.consumeLookDelta()
            cameraYaw -= ldx
            cameraPitch = max(-0.75, min(0.28, cameraPitch - ldy))

            // 3D character movement (or GTA vehicle driving!) with real building collision resolution
            let (mx, my) = input.combinedMove()
            if drivingVehicleId != -1 {
                engine.updateDrivingThrottle(my, steer: mx, dt: Float(clampedDt))
                if abs(mx) > 0.05 || abs(my) > 0.05 {
                    cinemaVistaCamera = nil; cinemaVistaLookAt = nil
                }
            } else if abs(mx) > 0.05 || abs(my) > 0.05 {
                cinemaVistaCamera = nil; cinemaVistaLookAt = nil
                let speed: Float = sneaking ? 3.2 : (draggingBodyId != -1 ? 2.4 : 6.4)
                let forwardX = -sin(cameraYaw)
                let forwardZ = -cos(cameraYaw)
                let rightX = cos(cameraYaw)
                let rightZ = -sin(cameraYaw)

                let vx = (forwardX * my + rightX * mx) * speed * Float(clampedDt)
                let vz = (forwardZ * my + rightZ * mx) * speed * Float(clampedDt)

                let cur = engine.playerPos()
                let resolved = engine.resolveCollisionX(cur.x + vx, y: cur.y, z: cur.z + vz, radius: 0.55)
                let newYaw = atan2(vx, vz)
                engine.setPlayerPositionX(resolved.x, y: cur.y, z: resolved.z, yawRad: newYaw)
            }
        }

        // Advance simulation clock (~48 sim-seconds per real second => 1 day ≈ 30 min real time!)
        simAccumulator += clampedDt * 48.0 * daySpeedMultiplier
        if simAccumulator >= 1.0 {
            let whole = Int32(simAccumulator)
            simAccumulator -= Double(whole)
            engine.stepSimSeconds(whole)
        }

        uiRefreshCounter += 1
        if uiRefreshCounter >= 6 {  // ~10 Hz HUD snapshot refresh
            uiRefreshCounter = 0
            refreshSnapshot()
        }
    }

    func refreshSnapshot() {
        clockText = engine.formattedClock()
        weatherName = engine.weatherName()
        weatherRaw = engine.weatherRaw()
        currentHour = engine.currentHour()
        zoneName = engine.playerZoneName()
        districtName = engine.playerDistrictName()
        heatLevel = engine.heatLevel()
        heatName = engine.heatName()
        pressPressure = engine.pressPressure()
        politicalCapital = engine.politicalCapital()
        dolanSuspicion = engine.dolanSuspicion()
        dolanTailing = engine.dolanTailing()

        playerPos = engine.playerPos()
        playerYaw = engine.playerYaw()
        sneaking = engine.playerSneaking()
        hiddenInShadows = engine.playerHiddenInShadows()
        drivingVehicleId = engine.playerDrivingVehicleId()
        flashlightOn = engine.playerFlashlight()
        focusMode = engine.playerFocus()
        bloodyClothing = engine.playerBloody()
        wearingGloves = engine.playerWearingGloves()
        disguiseRaw = engine.playerDisguise()
        disguiseName = engine.playerDisguiseName()
        draggingBodyId = engine.playerDraggingBodyId()
        equippedPropId = engine.playerEquippedPropId()
        stress = engine.playerStress()
        reputationCollege = engine.playerReputationCollege()
        killsCommitted = engine.playerKills()
        codeAdherences = engine.playerCodeAdherences()
        codeViolations = engine.playerCodeViolations()
        obligationDone = engine.playerObligationDone()
        obligationZone = engine.playerObligationZone()
        cash = engine.playerCash()
        goreMode = engine.goreMode()

        endingRaw = engine.endingRaw()
        endingTitle = engine.endingTitle()
        endingSummary = engine.endingSummary()
        fairnessSummary = engine.fairnessSummary()

        zones = engine.zones()
        residents = engine.residents()
        props = engine.props()
        evidence = engine.evidence()
        cameras = engine.cameras()
        vehicles = engine.vehicles()
        nearbyActions = engine.nearbyActions(4.8)
        inventoryProps = engine.inventoryProps()
        unlockedDisguises = engine.unlockedDisguises().map { $0.intValue }
        pins = engine.corkboardPins()
        threads = engine.corkboardThreads()
        pressFeed = engine.pressFeed()
        gossipFeed = engine.gossipFeed()
        eventLog = engine.eventLog()
    }

    func executeAction(_ action: HydeContextActionSnapshot) {
        // Talk (0) or Interrogate (27) opens the dedicated Dialogue/Interrogation overlay
        if action.kind == 0 || action.kind == 27 {
            openDialogue(actorId: action.targetId)
            return
        }
        let res = engine.performContextAction(action)
        refreshSnapshot()
        showToast(res.message)
        if !res.innerVoice.isEmpty {
            innerVoiceMessage = res.innerVoice
        }
        saveLifeToDisk()
    }

    func openDialogue(actorId: Int) {
        activeDialogueReply = engine.askResident(actorId, topic: 0, aboutActor: -1)
        activePanel = .dialogue(actorId)
        refreshSnapshot()
    }

    func askQuestion(actorId: Int, topic: Int, aboutActorId: Int = -1) {
        activeDialogueReply = engine.askResident(actorId, topic: topic, aboutActor: aboutActorId)
        refreshSnapshot()
    }

    func interrogate(actorId: Int, tactic: Int, evidenceId: Int = -1) {
        activeDialogueReply = engine.interrogateResident(actorId, tactic: tactic, evidenceId: evidenceId)
        refreshSnapshot()
    }

    func spreadRumour(listenerId: Int, aboutId: Int, claim: String) {
        let res = engine.spreadRumour(to: listenerId, about: aboutId, claim: claim)
        refreshSnapshot()
        showToast(res.message)
    }

    func toggleSneak() {
        engine.setPlayerSneaking(!engine.playerSneaking())
        refreshSnapshot()
    }

    func toggleFlashlight() {
        engine.setPlayerFlashlight(!engine.playerFlashlight())
        refreshSnapshot()
    }

    func toggleFocusMode() {
        engine.setPlayerFocusMode(!engine.playerFocus())
        refreshSnapshot()
    }

    @discardableResult
    func sprayLuminol() -> HydeActionResultSnapshot {
        luminolFlashRemaining = 5.5
        HydeSoundEngine.shared.playLuminolHiss()
        let res = engine.sprayLuminol()
        refreshSnapshot()
        showToast(res.message)
        return res
    }

    func toggleHideInShadows() {
        let res = engine.toggleHideInShadows()
        refreshSnapshot()
        showToast(res.message)
    }

    func throwCoinDistraction() {
        let tx = playerPos.x + sin(playerYaw) * 6.5
        let tz = playerPos.z + cos(playerYaw) * 6.5
        HydeSoundEngine.shared.playCoinClink()
        let res = engine.throwDistractionX(tx, y: playerPos.y, z: tz)
        refreshSnapshot()
        showToast(res.message)
    }

    func takePhoto() {
        HydeSoundEngine.shared.playShutterClick()
        let res = engine.photographNearby()
        refreshSnapshot()
        showToast(res.message)
    }

    func exitActiveVehicle() {
        let res = engine.exitVehicle()
        cameraNeedsSnap = true
        refreshSnapshot()
        showToast(res.message)
    }

    func scanUV() {
        luminolFlashRemaining = 3.0
        let res = engine.scanUV()
        refreshSnapshot()
        showToast(res.message)
    }

    func equipDisguise(_ raw: Int) {
        let res = engine.equipDisguise(raw)
        refreshSnapshot()
        showToast(res.message)
        activePanel = .none
    }

    func equipProp(_ propId: Int) {
        let res = engine.equipProp(propId)
        refreshSnapshot()
        showToast(res.message)
    }

    func cycleEquippedItem(delta: Int) {
        guard !inventoryProps.isEmpty else { return }
        let idx = inventoryProps.firstIndex(where: { $0.propId == equippedPropId }) ?? 0
        let next = (idx + delta + inventoryProps.count) % inventoryProps.count
        equipProp(inventoryProps[next].propId)
    }

    func submitToLab(evidenceId: Int, priority: Bool) {
        let res = engine.submitEvidence(toLab: evidenceId, priority: priority)
        refreshSnapshot()
        showToast(res.message)
    }

    func requestWarrant(actorId: Int) {
        let res = engine.requestWarrant(forActor: actorId)
        refreshSnapshot()
        showToast(res.message)
    }

    func accuseSuspect(actorId: Int) {
        let res = engine.accuseAndArrest(actorId)
        refreshSnapshot()
        showToast(res.message)
        if endingRaw != 0 {
            activePanel = .none
        }
    }

    func handlePinTap(_ pinId: Int) {
        if let prev = selectedPinForLinking {
            if prev == pinId {
                selectedPinForLinking = nil
            } else {
                let res = engine.linkPin(prev, withPin: pinId)
                selectedPinForLinking = nil
                refreshSnapshot()
                showToast(res.message)
            }
        } else {
            selectedPinForLinking = pinId
        }
    }

    func fastTravelToZone(_ zoneId: String) {
        if engine.teleport(toZone: zoneId) {
            engine.stepSimSeconds(300)  // 5-min walk
            cameraNeedsSnap = true
            refreshSnapshot()
            activePanel = .none
            showToast("Arrived at \(zoneName)")
        }
    }

    func advanceHours(_ hours: Int) {
        let res = engine.sleepHours(hours)
        refreshSnapshot()
        showToast(res.message)
    }

    func updateGoreMode(_ mode: Int) {
        selectedGoreMode = mode
        engine.setGoreMode(mode)
        refreshSnapshot()
    }

    func retireAsGhost() {
        let res = engine.stopKillingAndRetire()
        refreshSnapshot()
        showToast(res.message)
        if endingRaw != 0 { activePanel = .none }
    }

    func exportSeedCode() -> String {
        engine.exportSeedCode()
    }

    func showToast(_ msg: String) {
        guard !msg.isEmpty else { return }
        toastMessage = msg
    }
}
