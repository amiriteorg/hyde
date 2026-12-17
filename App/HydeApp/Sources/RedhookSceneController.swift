import Foundation
import SceneKit
import SwiftUI
import UIKit

/// Live 3D Redhook SceneKit / Metal renderer powered by RedhookMaterials,
/// RedhookWorldBuilder & HydeGameViewModel (IBL PBR reflections, SSAO, HDR bloom,
/// volumetric UV/sodium lights, animated NPCs with umbrellas, and authentic forensics).
final class RedhookSceneController: NSObject, SCNSceneRendererDelegate {
    let scene = SCNScene()
    private weak var viewModel: HydeGameViewModel?

    private let cameraRigNode = SCNNode()
    private let cameraNode = SCNNode()
    private let playerNode = SCNNode()
    private var playerRig: RedhookWorldBuilder.CharacterRigHandles?
    private let playerFlashlightNode = SCNNode()
    private let rainEmitterNode = SCNNode()

    private let ambientLightNode = SCNNode()
    private let moonSunLightNode = SCNNode()
    private var worldHandles: RedhookWorldBuilder.DynamicWorldHandles?

    private var residentNodes: [Int: SCNNode] = [:]
    private var residentRigs: [Int: RedhookWorldBuilder.CharacterRigHandles] = [:]
    private var residentLastPos: [Int: SCNVector3] = [:]
    private var residentWalkPhase: [Int: Float] = [:]
    private var vehicleNodes: [Int: SCNNode] = [:]
    private var propNodes: [Int: SCNNode] = [:]
    private var evidenceNodes: [Int: SCNNode] = [:]
    private var cameraConeNodes: [Int: SCNNode] = [:]
    private var crimeTapeNodes: [Int: SCNNode] = [:]

    private lazy var bloodFullImage = RedhookMaterials.forensicDecalTexture(isLuminol: false, stylised: false)
    private lazy var bloodStylisedImage = RedhookMaterials.forensicDecalTexture(isLuminol: false, stylised: true)
    private lazy var luminolArcImage = RedhookMaterials.forensicDecalTexture(isLuminol: true, stylised: false)

    private var lastFrameTime: TimeInterval = 0
    private var walkCycle: Float = 0
    private var lastPlayerPos = SCNVector3Zero
    private var lastLightingNightState: Bool? = nil

    init(viewModel: HydeGameViewModel) {
        self.viewModel = viewModel
        super.init()
        buildAtmosphereAndLights()
        worldHandles = RedhookWorldBuilder.buildCity(into: scene.rootNode)
        buildPlayerAvatar()
        buildRainSystem()
    }

    private func buildAtmosphereAndLights() {
        // Real equirectangular PBR IBL environment + coastal sky gradient!
        scene.lightingEnvironment.contents = RedhookMaterials.nightIBL
        scene.lightingEnvironment.intensity = 1.18
        scene.background.contents = RedhookMaterials.nightSkyGradient

        scene.fogColor = HydeTheme.uiColor(0x13202A)
        scene.fogStartDistance = 24
        scene.fogEndDistance = 138
        scene.fogDensityExponent = 1.15

        let amb = SCNLight()
        amb.type = .ambient
        amb.color = HydeTheme.uiColor(0x4E6474)
        amb.intensity = 340
        ambientLightNode.light = amb
        scene.rootNode.addChildNode(ambientLightNode)

        let dir = SCNLight()
        dir.type = .directional
        dir.color = HydeTheme.uiColor(0x95ACC0)
        dir.intensity = 520
        dir.castsShadow = true
        dir.shadowRadius = 4.5
        dir.shadowSampleCount = 6
        dir.shadowMapSize = CGSize(width: 2048, height: 2048)
        dir.shadowColor = UIColor(white: 0.0, alpha: 0.56)
        moonSunLightNode.light = dir
        moonSunLightNode.eulerAngles = SCNVector3(-Float.pi / 3.0, Float.pi / 4.8, 0)
        scene.rootNode.addChildNode(moonSunLightNode)

        // Cinematic HDR + SSAO + Filmic Bloom + subtle rain-noir vignette
        let cam = SCNCamera()
        cam.fieldOfView = 56
        cam.zNear = 0.22
        cam.zFar = 245
        cam.wantsHDR = true
        cam.wantsExposureAdaptation = false
        cam.exposureOffset = 0.06
        cam.whitePoint = 1.05
        cam.contrast = 0.08
        cam.saturation = 0.94
        cam.bloomIntensity = 0.34
        cam.bloomThreshold = 0.78
        cam.bloomBlurRadius = 6.5
        cam.vignettingIntensity = 0.46
        cam.vignettingPower = 1.45
        cam.screenSpaceAmbientOcclusionIntensity = 1.15
        cam.screenSpaceAmbientOcclusionRadius = 1.45
        cam.screenSpaceAmbientOcclusionBias = 0.045
        cam.screenSpaceAmbientOcclusionDepthThreshold = 0.25
        cam.screenSpaceAmbientOcclusionNormalThreshold = 0.35

        cameraNode.camera = cam
        cameraRigNode.addChildNode(cameraNode)
        scene.rootNode.addChildNode(cameraRigNode)
    }

    private func buildPlayerAvatar() {
        let rig = RedhookWorldBuilder.buildCharacterRig(
            into: playerNode,
            coatColor: HydeTheme.outfitUIColor(1),
            outfitRaw: 1,
            isPolice: false,
            isPlayer: true
        )
        playerRig = rig

        let spot = SCNLight()
        spot.type = .spot
        spot.color = HydeTheme.uiColor(0xEFE8D8)
        spot.intensity = 0
        spot.spotInnerAngle = 16
        spot.spotOuterAngle = 44
        spot.attenuationStartDistance = 1.5
        spot.attenuationEndDistance = 32
        playerFlashlightNode.light = spot
        playerFlashlightNode.position = SCNVector3(0.24, 1.25, 0.28)
        playerFlashlightNode.eulerAngles = SCNVector3(-0.35, Float.pi, 0)
        playerNode.addChildNode(playerFlashlightNode)

        scene.rootNode.addChildNode(playerNode)
    }

    private func buildRainSystem() {
        let rain = SCNParticleSystem()
        rain.birthRate = 620
        rain.particleLifeSpan = 0.85
        rain.particleVelocity = 29
        rain.particleVelocityVariation = 5
        rain.emittingDirection = SCNVector3(0.06, -1.0, 0.04)
        rain.emitterShape = SCNBox(width: 44, height: 0.5, length: 44, chamferRadius: 0)
        rain.particleImage = RedhookMaterials.rainStreak
        rain.particleSize = 0.016
        rain.stretchFactor = 0.026
        rain.particleColor = HydeTheme.uiColor(0xB6CAD8, alpha: 0.24)
        rain.blendMode = .alpha
        rainEmitterNode.addParticleSystem(rain)
        rainEmitterNode.position = SCNVector3(0, 18, 0)
        scene.rootNode.addChildNode(rainEmitterNode)
    }

    private func createResidentNode(for res: HydeResidentSnapshot) -> SCNNode {
        let root = SCNNode()
        let rig = RedhookWorldBuilder.buildCharacterRig(
            into: root,
            coatColor: HydeTheme.outfitUIColor(res.outfit),
            outfitRaw: res.outfit,
            isPolice: res.isPolice,
            isPlayer: false
        )
        residentRigs[res.actorId] = rig

        let ring = SCNTorus(ringRadius: 0.46, pipeRadius: 0.032)
        ring.firstMaterial?.emission.contents = res.isPolice ? HydeTheme.uiColor(0x4580C8) : HydeTheme.uiColor(0xD98E2B)
        let ringNode = SCNNode(geometry: ring)
        ringNode.name = "focusRing"
        ringNode.position = SCNVector3(0, 0.06, 0)
        ringNode.isHidden = true
        root.addChildNode(ringNode)

        return root
    }

    func renderer(_ renderer: SCNSceneRenderer, updateAtTime time: TimeInterval) {
        let dt = (lastFrameTime == 0) ? (1.0 / 60.0) : min(0.05, time - lastFrameTime)
        lastFrameTime = time

        guard let vm = viewModel else { return }
        DispatchQueue.main.async {
            vm.updateFrame(dt: dt)
        }

        let pPos = vm.playerPos
        let targetPlayerPos = SCNVector3(pPos.x, pPos.y, pPos.z)
        let moveDist = hypot(targetPlayerPos.x - lastPlayerPos.x, targetPlayerPos.z - lastPlayerPos.z)
        lastPlayerPos = targetPlayerPos

        // Hide player body cleanly inside cabin when driving a vehicle!
        let isDriving = (vm.drivingVehicleId != -1)
        let isInspectingLuminol = (vm.luminolFlashRemaining > 0 && !isDriving)
        let isCrouching = vm.sneaking || vm.hiddenInShadows || (isInspectingLuminol && vm.selectedRole == 1)

        playerNode.isHidden = isDriving
        playerNode.position = SCNVector3(targetPlayerPos.x, targetPlayerPos.y - (isCrouching ? 0.30 : 0.0), targetPlayerPos.z)
        playerNode.eulerAngles = SCNVector3(0, vm.playerYaw, 0)
        playerNode.opacity = vm.hiddenInShadows ? 0.56 : 1.0

        if let rig = playerRig {
            let coatCol = vm.bloodyClothing ? HydeTheme.uiColor(0x6E1418) : HydeTheme.outfitUIColor(vm.disguiseRaw)
            rig.torso.geometry?.firstMaterial?.diffuse.contents = coatCol
            rig.torso.eulerAngles.x = isCrouching ? 0.24 : 0.0
            rig.weapon.isHidden = (vm.equippedPropId == -1) || isInspectingLuminol

            let torchActive = isInspectingLuminol || (vm.flashlightOn && !isDriving)
            rig.uvTorch.isHidden = !torchActive
            rig.uvCone.isHidden = !isInspectingLuminol

            if !isDriving && moveDist > 0.005 {
                walkCycle += Float(dt) * (vm.sneaking ? 6.0 : 10.0)
                let swing = sin(walkCycle) * 0.42
                rig.lLeg.eulerAngles.x = swing
                rig.rLeg.eulerAngles.x = -swing
                rig.lArm.eulerAngles.x = -swing * 0.72
                rig.rArm.eulerAngles.x = torchActive ? -0.92 : (swing * 0.72)
            } else {
                rig.lLeg.eulerAngles.x = isCrouching ? -0.52 : rig.lLeg.eulerAngles.x * 0.85
                rig.rLeg.eulerAngles.x = isCrouching ?  0.48 : rig.rLeg.eulerAngles.x * 0.85
                rig.lArm.eulerAngles.x = isInspectingLuminol ? -0.68 : rig.lArm.eulerAngles.x * 0.85
                rig.rArm.eulerAngles.x = torchActive ? -0.92 : rig.rArm.eulerAngles.x * 0.85
            }
        }

        // Dynamic UV Forensic Spotlight vs. Standard Torch Spotlight
        if isInspectingLuminol {
            playerFlashlightNode.light?.color = HydeTheme.uiColor(0x7DA8FF)
            playerFlashlightNode.light?.intensity = 3100
            playerFlashlightNode.eulerAngles = SCNVector3(-0.56, Float.pi, 0)
        } else if vm.flashlightOn && !isDriving {
            playerFlashlightNode.light?.color = HydeTheme.uiColor(0xF5EBD6)
            playerFlashlightNode.light?.intensity = 2400
            playerFlashlightNode.eulerAngles = SCNVector3(-0.18, Float.pi, 0)
        } else {
            playerFlashlightNode.light?.intensity = 0
        }

        // Rain only falls above ground (never inside underground subway!)
        let isUnderground = (pPos.y < -1.5)
        rainEmitterNode.position = SCNVector3(pPos.x, pPos.y + 16, pPos.z)
        let isRaining = !isUnderground && (vm.weatherRaw == 2 || vm.weatherRaw == 4)
        rainEmitterNode.particleSystems?.first?.birthRate = isRaining ? (vm.weatherRaw == 4 ? 1050 : 680) : 0

        // Animate Subway Train smoothly along underground track (z: -42..74)
        if let handles = worldHandles {
            let cycle = Float(time.truncatingRemainder(dividingBy: 24.0)) / 24.0
            let trainZ = -34.0 + cycle * 102.0
            handles.subwayTrainNode.position = SCNVector3(0.0, -4.9, trainZ)

            if vm.heatLevel >= 4 {
                handles.helicopterSpotNode.light?.intensity = 4200
                let ang = Float(time) * 0.45
                handles.helicopterSpotNode.position = SCNVector3(pPos.x + cos(ang) * 18.0, 34.0, pPos.z + sin(ang) * 18.0)
                handles.helicopterSpotNode.look(at: SCNVector3(pPos.x + sin(ang * 1.4) * 8.0, 0, pPos.z + cos(ang * 1.4) * 8.0))
            } else {
                handles.helicopterSpotNode.light?.intensity = 0
            }
        }

        // Dynamic Time-of-Day IBL Environment, Sky Gradient & Atmosphere Lighting
        let hour = vm.currentHour
        let isNight = (hour >= 19 || hour < 6)
        if lastLightingNightState != isNight {
            lastLightingNightState = isNight
            scene.lightingEnvironment.contents = isNight ? RedhookMaterials.nightIBL : RedhookMaterials.dayIBL
            scene.background.contents = isNight ? RedhookMaterials.nightSkyGradient : RedhookMaterials.daySkyGradient
        }

        if isUnderground {
            scene.lightingEnvironment.intensity = 0.55
            scene.fogColor = HydeTheme.uiColor(0x141E20)
            ambientLightNode.light?.intensity = 480
            moonSunLightNode.light?.intensity = 180
        } else if vm.luminolFlashRemaining > 0 {
            scene.lightingEnvironment.intensity = 0.82
            scene.fogColor = HydeTheme.uiColor(0x0B1926)
            ambientLightNode.light?.intensity = 220
            moonSunLightNode.light?.intensity = 260
        } else if vm.focusMode {
            scene.lightingEnvironment.intensity = 0.85
            scene.fogColor = HydeTheme.uiColor(0x101820)
            ambientLightNode.light?.intensity = 280
            moonSunLightNode.light?.intensity = 340
        } else if isNight {
            scene.lightingEnvironment.intensity = 1.18
            scene.fogColor = HydeTheme.uiColor(0x121E28)
            ambientLightNode.light?.intensity = 270
            moonSunLightNode.light?.intensity = 380
        } else {
            scene.lightingEnvironment.intensity = 1.32
            scene.fogColor = HydeTheme.uiColor(vm.weatherRaw == 3 ? 0x3D4C56 : 0x263541)
            ambientLightNode.light?.intensity = 420
            moonSunLightNode.light?.intensity = 680
        }

        // Camera positioning: Cinema Vista override OR Live Over-The-Shoulder / Driving Camera
        if let vistaCam = vm.cinemaVistaCamera, let vistaLook = vm.cinemaVistaLookAt {
            cameraNode.position = vistaCam
            cameraNode.look(at: vistaLook)
        } else {
            let camDist: Float = isDriving ? 7.6 : (vm.focusMode ? 3.2 : (isInspectingLuminol ? 3.6 : 4.8))
            let shoulderOffset: Float = isDriving ? 0.0 : (vm.shoulderRight ? 0.78 : -0.78)
            let camHeight: Float = isDriving ? 2.75 : (isCrouching ? 1.48 : 2.02)
            let cy = isDriving ? (vm.playerYaw + Float.pi) : vm.cameraYaw
            let cp = isDriving ? -0.14 : vm.cameraPitch

            let backX = sin(cy) * cos(cp) * camDist
            let backZ = cos(cy) * cos(cp) * camDist
            let sideX = cos(cy) * shoulderOffset
            let sideZ = -sin(cy) * shoulderOffset

            let desiredCam = SCNVector3(
                pPos.x + backX + sideX,
                max(pPos.y + 0.9, pPos.y + camHeight - sin(cp) * camDist * 0.58),
                pPos.z + backZ + sideZ
            )
            let lookTarget = SCNVector3(pPos.x + sideX * 0.25, pPos.y + (isDriving ? 1.25 : (isCrouching ? 1.0 : 1.46)), pPos.z + sideZ * 0.25)
            if vm.cameraNeedsSnap {
                cameraNode.position = desiredCam
                vm.cameraNeedsSnap = false
            } else {
                cameraNode.position = SCNVector3(
                    cameraNode.position.x + (desiredCam.x - cameraNode.position.x) * 0.24,
                    cameraNode.position.y + (desiredCam.y - cameraNode.position.y) * 0.24,
                    cameraNode.position.z + (desiredCam.z - cameraNode.position.z) * 0.24
                )
            }
            cameraNode.look(at: lookTarget)
        }

        // Sync Live Vehicles + Flashing Ashgrove PD Lightbar & Dynamic Red/Blue Bounce Omni!
        let flashPhase = Int(time * 5.0) % 2 == 0
        for veh in vm.vehicles {
            let node: SCNNode
            if let existing = vehicleNodes[veh.vehicleId] {
                node = existing
            } else {
                node = RedhookWorldBuilder.createVehicleNode(colorHex: veh.bodyColorHex, isPolice: veh.isPolice)
                vehicleNodes[veh.vehicleId] = node
                scene.rootNode.addChildNode(node)
            }
            node.position = SCNVector3(veh.pos.x, veh.pos.y, veh.pos.z)
            node.eulerAngles = SCNVector3(0, veh.yawRad, 0)
            if veh.isPolice {
                let activeSiren = (vm.heatLevel >= 1 || veh.isTrafficAI || veh.occupiedByPlayer || vm.luminolFlashRemaining > 0)
                node.childNode(withName: "lightRed", recursively: false)?.geometry?.firstMaterial?.emission.contents =
                    HydeTheme.uiColor(activeSiren && flashPhase ? 0xFF2828 : 0x3D1010)
                node.childNode(withName: "lightBlue", recursively: false)?.geometry?.firstMaterial?.emission.contents =
                    HydeTheme.uiColor(activeSiren && !flashPhase ? 0x3690FF : 0x0E1E3B)
                if let sirenOmni = node.childNode(withName: "sirenOmni", recursively: false)?.light {
                    sirenOmni.intensity = activeSiren ? 980 : 0
                    sirenOmni.color = HydeTheme.uiColor(flashPhase ? 0xFF3333 : 0x3892FF)
                }
            }
        }

        // Sync Residents, Articulated Walk Cycles, Rain Umbrellas & Grounded Crime-Scene Perimeters
        for res in vm.residents {
            let node: SCNNode
            if let existing = residentNodes[res.actorId] {
                node = existing
            } else {
                node = createResidentNode(for: res)
                residentNodes[res.actorId] = node
                scene.rootNode.addChildNode(node)
            }

            if res.state == 3 || res.state == 4 || res.state == 5 || res.state == 6 {
                node.isHidden = true
                crimeTapeNodes[res.actorId]?.isHidden = true
                continue
            }
            node.isHidden = false
            let newPos = SCNVector3(res.pos.x, res.pos.y, res.pos.z)
            let prevPos = residentLastPos[res.actorId] ?? newPos
            let rDist = hypot(newPos.x - prevPos.x, newPos.z - prevPos.z)
            residentLastPos[res.actorId] = newPos

            node.position = newPos
            if res.state == 2 {
                node.eulerAngles = SCNVector3(Float.pi * 0.5, res.yawRad, 0)
                node.position.y = res.pos.y + 0.24
                if let rig = residentRigs[res.actorId] { rig.umbrella.isHidden = true }
                if crimeTapeNodes[res.actorId] == nil {
                    let perimeter = RedhookWorldBuilder.createCrimeScenePerimeter(center: SCNVector3(res.pos.x, res.pos.y, res.pos.z))
                    crimeTapeNodes[res.actorId] = perimeter
                    scene.rootNode.addChildNode(perimeter)
                }
                crimeTapeNodes[res.actorId]?.isHidden = false
            } else {
                node.eulerAngles = SCNVector3(0, res.yawRad, 0)
                crimeTapeNodes[res.actorId]?.isHidden = true

                // Animate NPC walk cycles & rain umbrellas!
                if let rig = residentRigs[res.actorId] {
                    let carriesUmbrella = isRaining && !res.isPolice && (res.pos.y > -1.0) && (res.actorId % 3 != 0)
                    rig.umbrella.isHidden = !carriesUmbrella
                    if rDist > 0.002 {
                        let phase = (residentWalkPhase[res.actorId] ?? 0) + Float(dt) * 8.5
                        residentWalkPhase[res.actorId] = phase
                        let sw = sin(phase) * 0.36
                        rig.lLeg.eulerAngles.x = sw
                        rig.rLeg.eulerAngles.x = -sw
                        rig.lArm.eulerAngles.x = carriesUmbrella ? -0.78 : (-sw * 0.65)
                        rig.rArm.eulerAngles.x = sw * 0.65
                    } else {
                        rig.lLeg.eulerAngles.x *= 0.85
                        rig.rLeg.eulerAngles.x *= 0.85
                        rig.lArm.eulerAngles.x = carriesUmbrella ? -0.78 : (rig.lArm.eulerAngles.x * 0.85)
                        rig.rArm.eulerAngles.x *= 0.85
                    }
                }
            }

            if let ring = node.childNode(withName: "focusRing", recursively: false) {
                let showRing = vm.focusMode || res.suspicionOfPlayer > 0.45 || (res.stringId == "det_frank_dolan" && vm.dolanTailing)
                ring.isHidden = !showRing
                if res.stringId == "det_frank_dolan" && vm.dolanTailing {
                    ring.geometry?.firstMaterial?.emission.contents = HydeTheme.uiColor(0x9E1B1B)
                } else if res.suspicionOfPlayer > 0.45 {
                    ring.geometry?.firstMaterial?.emission.contents = HydeTheme.uiColor(0xD98E2B)
                } else if res.isPolice {
                    ring.geometry?.firstMaterial?.emission.contents = HydeTheme.uiColor(0x4580C8)
                } else {
                    ring.geometry?.firstMaterial?.emission.contents = HydeTheme.uiColor(0xD9D2C3)
                }
            }
        }

        // Sync CCTV Cameras & Sweeping View Cones
        for cam in vm.cameras {
            let cone: SCNNode
            if let existing = cameraConeNodes[cam.cameraId] {
                cone = existing
            } else {
                let root = SCNNode()
                let housing = SCNBox(width: 0.32, height: 0.24, length: 0.48, chamferRadius: 0.04)
                housing.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x181F24)
                root.addChildNode(SCNNode(geometry: housing))

                let geom = SCNCone(topRadius: 0.08, bottomRadius: 3.8, height: 10.0)
                geom.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x9E1B1B, alpha: 0.12)
                geom.firstMaterial?.emission.contents = HydeTheme.uiColor(0x9E1B1B, alpha: 0.18)
                geom.firstMaterial?.isDoubleSided = true
                let coneMesh = SCNNode(geometry: geom)
                coneMesh.name = "cone"
                coneMesh.position = SCNVector3(0, -3.5, 4.0)
                coneMesh.eulerAngles = SCNVector3(Float.pi * 0.34, 0, 0)
                root.addChildNode(coneMesh)

                root.position = SCNVector3(cam.pos.x, cam.pos.y, cam.pos.z)
                root.eulerAngles = SCNVector3(0, cam.yawRad, 0)
                cameraConeNodes[cam.cameraId] = root
                scene.rootNode.addChildNode(root)
                cone = root
            }

            if let mesh = cone.childNode(withName: "cone", recursively: false) {
                mesh.isHidden = !cam.powered || cam.tapesDestroyed
                cone.eulerAngles.y = cam.yawRad + sin(Float(time) * 0.65 + Float(cam.cameraId)) * 0.35
                mesh.opacity = vm.focusMode ? 0.90 : 0.24
            }
        }

        // Sync Interactive Props
        for p in vm.props {
            let node: SCNNode
            if let existing = propNodes[p.propId] {
                node = existing
            } else {
                let isBig = (p.tags & (1 << 7)) != 0 || (p.tags & (1 << 15)) != 0
                let geom: SCNGeometry = isBig
                    ? SCNBox(width: 1.6, height: 1.1, length: 1.1, chamferRadius: 0.08)
                    : SCNBox(width: 0.40, height: 0.22, length: 0.34, chamferRadius: 0.04)
                geom.firstMaterial?.lightingModel = .physicallyBased
                geom.firstMaterial?.diffuse.contents = isBig ? HydeTheme.uiColor(0x28333D) : HydeTheme.uiColor(0x454D54)
                geom.firstMaterial?.roughness.contents = 0.55
                node = SCNNode(geometry: geom)
                propNodes[p.propId] = node
                scene.rootNode.addChildNode(node)
            }
            node.isHidden = p.pickedUp
            node.position = SCNVector3(p.pos.x, p.pos.y + 0.35, p.pos.z)
            if p.isBurning {
                node.geometry?.firstMaterial?.emission.contents = HydeTheme.uiColor(0xE86A1A)
            } else if vm.focusMode {
                node.geometry?.firstMaterial?.emission.contents = HydeTheme.uiColor(0xD98E2B, alpha: 0.65)
            } else {
                node.geometry?.firstMaterial?.emission.contents = UIColor.black
            }
        }

        // Sync 3D Blood / Spatter / Feathery Luminol Wipe Arc Decals (strictly honors GoreMode visually!)
        for ev in vm.evidence {
            let isBloodTrace = (ev.kind == 0 || ev.kind == 1 || ev.kind == 2)
            let showLuminol = (vm.luminolFlashRemaining > 0 && ev.luminolVisibility > 0.25)
            let showNaked = (ev.nakedEyeVisibility > 0.12)
            let showFocusClue = (vm.focusMode && !ev.collectedByPlayer && (showNaked || ev.discoveredByPlayer))

            let node: SCNNode
            if let existing = evidenceNodes[ev.evidenceId] {
                node = existing
            } else {
                let plane = SCNPlane(width: isBloodTrace ? 2.2 : 0.62, height: isBloodTrace ? 2.2 : 0.62)
                let mat = SCNMaterial()
                mat.lightingModel = .physicallyBased
                mat.roughness.contents = 0.08
                mat.isDoubleSided = true
                mat.writesToDepthBuffer = false
                plane.materials = [mat]
                node = SCNNode(geometry: plane)
                node.eulerAngles = SCNVector3(-Float.pi * 0.5, Float(ev.evidenceId) * 0.7, 0)
                evidenceNodes[ev.evidenceId] = node
                scene.rootNode.addChildNode(node)
            }

            let decalLift: Float = (ev.pos.y < -1.0 || ev.pos.y > 5.0) ? 0.06 : 0.21
            node.position = SCNVector3(ev.pos.x, ev.pos.y + decalLift, ev.pos.z)

            if isBloodTrace {
                if showLuminol {
                    node.isHidden = false
                    node.geometry?.firstMaterial?.diffuse.contents = luminolArcImage
                    node.geometry?.firstMaterial?.emission.contents = luminolArcImage
                    node.geometry?.firstMaterial?.emission.intensity = 1.45
                    node.geometry?.firstMaterial?.blendMode = .add
                } else if showNaked {
                    node.isHidden = false
                    node.geometry?.firstMaterial?.blendMode = .alpha
                    if vm.goreMode == 0 {
                        node.geometry?.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0xD98E2B, alpha: 0.55)
                        node.geometry?.firstMaterial?.emission.contents = HydeTheme.uiColor(0xD98E2B, alpha: 0.35)
                    } else {
                        node.geometry?.firstMaterial?.diffuse.contents = (vm.goreMode == 1) ? bloodStylisedImage : bloodFullImage
                        node.geometry?.firstMaterial?.emission.contents = UIColor.black
                    }
                } else {
                    node.isHidden = true
                }
            } else {
                node.isHidden = !showFocusClue
                node.geometry?.firstMaterial?.blendMode = .alpha
                node.geometry?.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0xE8A33D, alpha: 0.88)
                node.geometry?.firstMaterial?.emission.contents = HydeTheme.uiColor(0xE8A33D, alpha: 0.65)
            }
        }
    }
}

/// SwiftUI bridge hosting the live 3D SceneKit viewport + 4X MSAA + drag-to-orbit camera gesture.
struct RedhookSceneViewRepresentable: UIViewRepresentable {
    @ObservedObject var viewModel: HydeGameViewModel

    func makeCoordinator() -> Coordinator {
        Coordinator(viewModel: viewModel)
    }

    func makeUIView(context: Context) -> SCNView {
        let scnView = SCNView(frame: .zero)
        scnView.scene = context.coordinator.controller.scene
        scnView.delegate = context.coordinator.controller
        scnView.isPlaying = true
        scnView.rendersContinuously = true
        scnView.preferredFramesPerSecond = 60
        scnView.antialiasingMode = .multisampling4X
        scnView.backgroundColor = HydeTheme.uiColor(0x0D1821)

        let pan = UIPanGestureRecognizer(target: context.coordinator, action: #selector(Coordinator.handlePan(_:)))
        pan.maximumNumberOfTouches = 1
        scnView.addGestureRecognizer(pan)
        return scnView
    }

    func updateUIView(_ uiView: SCNView, context: Context) {}

    final class Coordinator: NSObject {
        let viewModel: HydeGameViewModel
        let controller: RedhookSceneController
        private var lastPan: CGPoint = .zero

        init(viewModel: HydeGameViewModel) {
            self.viewModel = viewModel
            self.controller = RedhookSceneController(viewModel: viewModel)
        }

        @objc func handlePan(_ gr: UIPanGestureRecognizer) {
            let pt = gr.translation(in: gr.view)
            if gr.state == .began {
                lastPan = pt
                return
            }
            let dx = Float(pt.x - lastPan.x) * 0.0075
            let dy = Float(pt.y - lastPan.y) * 0.0055
            lastPan = pt
            viewModel.cinemaVistaCamera = nil
            viewModel.cinemaVistaLookAt = nil
            viewModel.input.touchLookDeltaX += dx
            viewModel.input.touchLookDeltaY += dy
        }
    }
}
