import Foundation
import SceneKit
import UIKit

/// Legacy texture helper facade kept clean for mullioned foyer, painted signs, and clock face.
enum RedhookTextures {
    static func mullionedFoyerGlass() -> UIImage {
        let size = CGSize(width: 256, height: 256)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            let grad = CGGradient(
                colorsSpace: CGColorSpaceCreateDeviceRGB(),
                colors: [HydeTheme.uiColor(0x3D2B19).cgColor, HydeTheme.uiColor(0xD49238).cgColor, HydeTheme.uiColor(0x472E17).cgColor] as CFArray,
                locations: [0.0, 0.55, 1.0]
            )!
            cg.drawLinearGradient(grad, start: CGPoint(x: 128, y: 0), end: CGPoint(x: 128, y: 256), options: [])

            HydeTheme.uiColor(0x141B21).setFill()
            cg.fill(CGRect(x: 0, y: 0, width: 256, height: 14))
            cg.fill(CGRect(x: 0, y: 242, width: 256, height: 14))
            cg.fill(CGRect(x: 0, y: 0, width: 14, height: 256))
            cg.fill(CGRect(x: 242, y: 0, width: 14, height: 256))
            cg.fill(CGRect(x: 122, y: 0, width: 12, height: 256))
            cg.fill(CGRect(x: 0, y: 74, width: 256, height: 10))
            cg.fill(CGRect(x: 0, y: 170, width: 256, height: 86))
            for x in [64, 192] { cg.fill(CGRect(x: x - 2, y: 14, width: 4, height: 156)) }
            cg.fill(CGRect(x: 14, y: 124, width: 228, height: 4))

            HydeTheme.uiColor(0xC99B42).setFill()
            cg.fill(CGRect(x: 108, y: 152, width: 5, height: 26))
            cg.fill(CGRect(x: 143, y: 152, width: 5, height: 26))
        }
    }

    static func paintedSignage(text: String, bgHex: UInt32, fgHex: UInt32, borderHex: UInt32) -> UIImage {
        let size = CGSize(width: 512, height: 96)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(bgHex).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            // Subtle rain weathering on painted board
            let grad = CGGradient(colorsSpace: CGColorSpaceCreateDeviceRGB(),
                                  colors: [UIColor(white: 0, alpha: 0.22).cgColor, UIColor.clear.cgColor] as CFArray,
                                  locations: [0.0, 1.0])!
            cg.drawLinearGradient(grad, start: .zero, end: CGPoint(x: 0, y: 36), options: [])
            HydeTheme.uiColor(borderHex).setStroke()
            cg.setLineWidth(6)
            cg.stroke(CGRect(x: 5, y: 5, width: 502, height: 86))

            let style = NSMutableParagraphStyle()
            style.alignment = .center
            let attrs: [NSAttributedString.Key: Any] = [
                .font: UIFont.systemFont(ofSize: 30, weight: .black),
                .foregroundColor: HydeTheme.uiColor(fgHex),
                .paragraphStyle: style,
                .kern: 4.0
            ]
            NSString(string: text).draw(in: CGRect(x: 16, y: 28, width: 480, height: 48), withAttributes: attrs)
        }
    }

    static func clockFaceTexture() -> UIImage {
        let size = CGSize(width: 256, height: 256)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(0x161E26).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            HydeTheme.uiColor(0xE8DEC8).setFill()
            cg.fillEllipse(in: CGRect(x: 14, y: 14, width: 228, height: 228))
            HydeTheme.uiColor(0x161E26).setStroke()
            cg.setLineWidth(8)
            cg.strokeEllipse(in: CGRect(x: 18, y: 18, width: 220, height: 220))
            for i in 0..<12 {
                let a = CGFloat(i) * (.pi / 6.0)
                let p1 = CGPoint(x: 128 + cos(a) * 86, y: 128 + sin(a) * 86)
                let p2 = CGPoint(x: 128 + cos(a) * 102, y: 128 + sin(a) * 102)
                cg.setLineWidth(i % 3 == 0 ? 6 : 3)
                cg.move(to: p1); cg.addLine(to: p2); cg.strokePath()
            }
            cg.setLineWidth(7)
            cg.move(to: CGPoint(x: 128, y: 128)); cg.addLine(to: CGPoint(x: 78, y: 158)); cg.strokePath()
            cg.setLineWidth(5)
            cg.move(to: CGPoint(x: 128, y: 128)); cg.addLine(to: CGPoint(x: 158, y: 56)); cg.strokePath()
        }
    }

    static func bloodSpatterTexture(isLuminol: Bool, stylised: Bool) -> UIImage {
        RedhookMaterials.forensicDecalTexture(isLuminol: isLuminol, stylised: stylised)
    }
}

/// Builds the full 6-district PBR 3D open world of Redhook, street props, vehicles,
/// grounded crime-scene forensics, articulated NPCs, moving subway train, and harbour bridge.
enum RedhookWorldBuilder {

    struct DynamicWorldHandles {
        var subwayTrainNode: SCNNode
        var helicopterSpotNode: SCNNode
        var streetLampLights: [SCNNode]
    }

    struct CharacterRigHandles {
        var torso: SCNNode
        var lArm: SCNNode
        var rArm: SCNNode
        var lLeg: SCNNode
        var rLeg: SCNNode
        var weapon: SCNNode
        var umbrella: SCNNode
        var uvTorch: SCNNode
        var uvCone: SCNNode
    }

    static func buildCity(into root: SCNNode) -> DynamicWorldHandles {
        let brownstoneMat = RedhookMaterials.material(from: RedhookMaterials.brownstoneMain, metalness: 0.06, emissionIntensity: 0.95)
        let brownstoneAlt = RedhookMaterials.material(from: RedhookMaterials.brownstoneDark, metalness: 0.06, emissionIntensity: 0.85)
        let collegeMat    = RedhookMaterials.material(from: RedhookMaterials.collegeStone, metalness: 0.08, emissionIntensity: 0.95)
        let towerMat      = RedhookMaterials.material(from: RedhookMaterials.officeTower, metalness: 0.24, emissionIntensity: 0.80)
        let precinctMat   = RedhookMaterials.material(from: RedhookMaterials.precinctBrick, metalness: 0.08, emissionIntensity: 0.88)
        let dinerMat      = RedhookMaterials.material(from: RedhookMaterials.dinerFacade, metalness: 0.28, emissionIntensity: 1.05)
        let subwayWallMat = RedhookMaterials.material(from: RedhookMaterials.subwayTile, repeatX: 14, repeatY: 1, metalness: 0.12)
        let foyerGlass    = RedhookTextures.mullionedFoyerGlass()

        // MARK: - Geometry Helpers

        @discardableResult
        func addPBRBox(x: Float, y: Float, z: Float, w: Float, h: Float, d: Float,
                       material: SCNMaterial, chamfer: CGFloat = 0.04) -> SCNNode {
            let box = SCNBox(width: CGFloat(w), height: CGFloat(h), length: CGFloat(d), chamferRadius: chamfer)
            box.materials = [material]
            let n = SCNNode(geometry: box)
            n.position = SCNVector3(x, y + h * 0.5, z)
            root.addChildNode(n)
            return n
        }

        @discardableResult
        func addBox(x: Float, y: Float, z: Float, w: Float, h: Float, d: Float,
                    tex: UIImage? = nil, colorHex: UInt32 = 0x2B3640,
                    roughness: CGFloat = 0.72, metalness: CGFloat = 0.08,
                    emissiveHex: UInt32? = nil, chamfer: CGFloat = 0.04) -> SCNNode {
            let box = SCNBox(width: CGFloat(w), height: CGFloat(h), length: CGFloat(d), chamferRadius: chamfer)
            let mat = SCNMaterial()
            mat.lightingModel = .physicallyBased
            mat.diffuse.contents = tex ?? HydeTheme.uiColor(colorHex)
            mat.roughness.contents = roughness
            mat.metalness.contents = metalness
            if let eh = emissiveHex {
                mat.emission.contents = HydeTheme.uiColor(eh)
            }
            box.materials = [mat]
            let n = SCNNode(geometry: box)
            n.position = SCNVector3(x, y + h * 0.5, z)
            root.addChildNode(n)
            return n
        }

        func addSign(text: String, x: Float, y: Float, z: Float, w: Float, h: Float,
                     yaw: Float = 0, bg: UInt32 = 0x162028, fg: UInt32 = 0xD9D2C3, border: UInt32 = 0x5F6D73) {
            let board = SCNBox(width: CGFloat(w), height: CGFloat(h), length: 0.16, chamferRadius: 0.02)
            let img = RedhookTextures.paintedSignage(text: text, bgHex: bg, fgHex: fg, borderHex: border)
            let mat = SCNMaterial()
            mat.lightingModel = .physicallyBased
            mat.diffuse.contents = img
            mat.roughness.contents = 0.58
            mat.emission.contents = img
            mat.emission.intensity = 0.28
            board.materials = [mat]
            let n = SCNNode(geometry: board)
            n.position = SCNVector3(x, y, z)
            n.eulerAngles = SCNVector3(0, yaw, 0)
            root.addChildNode(n)
        }

        func addSidewalk(x: Float, z: Float, w: Float, d: Float) {
            let slab = SCNBox(width: CGFloat(w), height: 0.18, length: CGFloat(d), chamferRadius: 0.03)
            let mat = RedhookMaterials.material(from: RedhookMaterials.wetSidewalk,
                                                repeatX: max(1, w / 5.5), repeatY: max(1, d / 5.5),
                                                metalness: 0.08, normalIntensity: 0.85)
            slab.materials = [mat]
            let n = SCNNode(geometry: slab)
            n.position = SCNVector3(x, 0.09, z)
            root.addChildNode(n)
        }

        func addCobbleAlley(x: Float, z: Float, w: Float, d: Float) {
            let slab = SCNBox(width: CGFloat(w), height: 0.12, length: CGFloat(d), chamferRadius: 0.0)
            let mat = RedhookMaterials.material(from: RedhookMaterials.wetCobblestone,
                                                repeatX: max(1, w / 3.5), repeatY: max(1, d / 3.5),
                                                metalness: 0.16, normalIntensity: 1.25)
            mat.shaderModifiers = RedhookMaterials.wetRoadShaderModifiers
            slab.materials = [mat]
            let n = SCNNode(geometry: slab)
            n.position = SCNVector3(x, 0.07, z)
            root.addChildNode(n)
        }

        /// Soft billboard halo sprite for warm sodium bulbs & precinct globes (never flat neon).
        func addGlowHalo(x: Float, y: Float, z: Float, size: CGFloat, hex: UInt32, opacity: CGFloat = 0.58) {
            let plane = SCNPlane(width: size, height: size)
            let mat = SCNMaterial()
            mat.lightingModel = .constant
            mat.diffuse.contents = RedhookMaterials.softGlowHalo
            mat.multiply.contents = HydeTheme.uiColor(hex)
            mat.blendMode = .add
            mat.writesToDepthBuffer = false
            mat.isDoubleSided = true
            plane.materials = [mat]
            let n = SCNNode(geometry: plane)
            n.position = SCNVector3(x, y, z)
            n.opacity = opacity
            let bb = SCNBillboardConstraint(); bb.freeAxes = .all
            n.constraints = [bb]
            root.addChildNode(n)
        }

        /// Realistic wrought-iron picket fence (vertical bars + top/bottom rail, transparent sightlines!).
        func addWroughtIronFence(startX: Float, endX: Float, z: Float, height: Float = 1.65) {
            let span = abs(endX - startX)
            let midX = (startX + endX) * 0.5
            let ironHex: UInt32 = 0x161D22
            addBox(x: midX, y: 0.25, z: z, w: span, h: 0.07, d: 0.07, colorHex: ironHex, roughness: 0.42, metalness: 0.78, chamfer: 0)
            addBox(x: midX, y: height, z: z, w: span, h: 0.07, d: 0.07, colorHex: ironHex, roughness: 0.42, metalness: 0.78, chamfer: 0)
            let step: Float = 0.48
            var cx = min(startX, endX) + 0.24
            while cx < max(startX, endX) - 0.1 {
                addBox(x: cx, y: 0.20, z: z, w: 0.045, h: height, d: 0.045, colorHex: ironHex, roughness: 0.42, metalness: 0.78, chamfer: 0)
                cx += step
            }
        }

        /// Cast-iron red fire hydrant, dark alley dumpster, trash bin & Redhook Ledger newsbox.
        func addFireHydrant(x: Float, z: Float) {
            let body = SCNCylinder(radius: 0.14, height: 0.68)
            body.firstMaterial?.lightingModel = .physicallyBased
            body.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x7A1E1E)
            body.firstMaterial?.roughness.contents = 0.42
            body.firstMaterial?.metalness.contents = 0.55
            let bn = SCNNode(geometry: body); bn.position = SCNVector3(x, 0.52, z); root.addChildNode(bn)
            let cap = SCNSphere(radius: 0.15)
            cap.firstMaterial = body.firstMaterial
            let cn = SCNNode(geometry: cap); cn.position = SCNVector3(x, 0.86, z); root.addChildNode(cn)
            addBox(x: x, y: 0.62, z: z, w: 0.36, h: 0.10, d: 0.10, colorHex: 0x5E1717, roughness: 0.45, metalness: 0.6)
        }

        func addAlleyDumpster(x: Float, z: Float, yaw: Float = 0) {
            let g = SCNNode()
            let tub = SCNBox(width: 2.0, height: 1.25, length: 1.25, chamferRadius: 0.05)
            tub.firstMaterial?.lightingModel = .physicallyBased
            tub.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x1E332A)
            tub.firstMaterial?.roughness.contents = 0.58
            tub.firstMaterial?.metalness.contents = 0.48
            let tn = SCNNode(geometry: tub); tn.position = SCNVector3(0, 0.65, 0); g.addChildNode(tn)
            let lid = SCNBox(width: 2.06, height: 0.12, length: 1.32, chamferRadius: 0.03)
            lid.firstMaterial?.lightingModel = .physicallyBased
            lid.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x151A1E)
            lid.firstMaterial?.roughness.contents = 0.50
            let ln = SCNNode(geometry: lid); ln.position = SCNVector3(0, 1.30, -0.05); ln.eulerAngles.x = 0.12; g.addChildNode(ln)
            // Wet black refuse bags beside dumpster
            for (bx, bz) in [(-1.25 as Float, 0.2 as Float), (-1.10, -0.25)] {
                let bag = SCNSphere(radius: 0.30)
                bag.firstMaterial?.lightingModel = .physicallyBased
                bag.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x12161A)
                bag.firstMaterial?.roughness.contents = 0.22
                let bgn = SCNNode(geometry: bag); bgn.position = SCNVector3(bx, 0.28, bz); bgn.scale = SCNVector3(1.1, 0.82, 0.95)
                g.addChildNode(bgn)
            }
            g.position = SCNVector3(x, 0.16, z); g.eulerAngles = SCNVector3(0, yaw, 0)
            root.addChildNode(g)
        }

        func addStreetTrashCan(x: Float, z: Float) {
            let can = SCNCylinder(radius: 0.26, height: 0.88)
            can.firstMaterial?.lightingModel = .physicallyBased
            can.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x20272C)
            can.firstMaterial?.roughness.contents = 0.48
            can.firstMaterial?.metalness.contents = 0.65
            let cn = SCNNode(geometry: can); cn.position = SCNVector3(x, 0.62, z); root.addChildNode(cn)
        }

        func addNewsBox(x: Float, z: Float, yaw: Float = 0) {
            let n = SCNNode()
            let box = SCNBox(width: 0.52, height: 1.08, length: 0.46, chamferRadius: 0.04)
            box.firstMaterial?.lightingModel = .physicallyBased
            box.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x1E2F42)
            box.firstMaterial?.roughness.contents = 0.38
            box.firstMaterial?.metalness.contents = 0.45
            let bn = SCNNode(geometry: box); bn.position = SCNVector3(0, 0.54, 0); n.addChildNode(bn)
            let win = SCNBox(width: 0.38, height: 0.32, length: 0.04, chamferRadius: 0.01)
            win.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0xD9D2C3)
            let wn = SCNNode(geometry: win); wn.position = SCNVector3(0, 0.72, 0.22); n.addChildNode(wn)
            n.position = SCNVector3(x, 0.18, z); n.eulerAngles = SCNVector3(0, yaw, 0)
            root.addChildNode(n)
        }

        func addTrafficSignal(x: Float, z: Float, yaw: Float = 0, greenOn: Bool = true) {
            let g = SCNNode()
            let pole = SCNCylinder(radius: 0.11, height: 5.4)
            pole.firstMaterial?.lightingModel = .physicallyBased
            pole.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x1F272D)
            pole.firstMaterial?.metalness.contents = 0.72
            let pn = SCNNode(geometry: pole); pn.position = SCNVector3(0, 2.7, 0); g.addChildNode(pn)
            let arm = SCNBox(width: 3.4, height: 0.12, length: 0.12, chamferRadius: 0.02)
            arm.firstMaterial = pole.firstMaterial
            let an = SCNNode(geometry: arm); an.position = SCNVector3(1.6, 5.1, 0); g.addChildNode(an)
            let head = SCNBox(width: 0.36, height: 1.02, length: 0.30, chamferRadius: 0.03)
            head.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x282E26)
            let hn = SCNNode(geometry: head); hn.position = SCNVector3(2.8, 4.75, 0); g.addChildNode(hn)
            // Muted realistic traffic signal lenses (no neon!)
            let lensCols: [(Float, UInt32)] = [
                (0.28, greenOn ? 0x2B1111 : 0xC92822),
                (0.00, 0x332712),
                (-0.28, greenOn ? 0x2D8E58 : 0x10291B)
            ]
            for (ly, hex) in lensCols {
                let l = SCNSphere(radius: 0.095)
                l.firstMaterial?.diffuse.contents = HydeTheme.uiColor(hex)
                l.firstMaterial?.emission.contents = HydeTheme.uiColor(hex)
                let ln = SCNNode(geometry: l); ln.position = SCNVector3(2.8, 4.75 + ly, 0.15); g.addChildNode(ln)
            }
            g.position = SCNVector3(x, 0.18, z); g.eulerAngles = SCNVector3(0, yaw, 0)
            root.addChildNode(g)
        }

        // =========================================================================
        // 0. WET RAIN-SLICK PBR ASPHALT STREET DECK + GRANITE BULKHEAD + COBBLESTONES
        // =========================================================================
        let roadMat = RedhookMaterials.material(from: RedhookMaterials.wetAsphalt,
                                                repeatX: 14, repeatY: 14,
                                                metalness: 0.22, normalIntensity: 1.05)
        roadMat.shaderModifiers = RedhookMaterials.wetRoadShaderModifiers
        let ground = SCNBox(width: 150, height: 0.4, length: 146, chamferRadius: 0)
        ground.materials = [roadMat]
        let groundNode = SCNNode(geometry: ground)
        groundNode.position = SCNVector3(0, -0.2, 1)
        root.addChildNode(groundNode)

        // Wet cobblestone back-alleys (Ashgrove Alley + Sal's Diner side alley!)
        addCobbleAlley(x: -29, z: 29, w: 12, d: 28)
        addCobbleAlley(x: -22, z: 64, w: 10, d: 18)

        // Concrete harbour seawall bulkhead edge along z = 74
        addBox(x: 0, y: -1.4, z: 74.2, w: 150, h: 1.6, d: 1.2, colorHex: 0x38424A, roughness: 0.72)

        // Pedestrian zebra crosswalks at Central Avenue intersections
        for cz in [-6.0 as Float, 4.5 as Float, 49.5 as Float] {
            for stripe in stride(from: -4.2 as Float, through: 4.2, by: 1.2) {
                addBox(x: stripe, y: 0.008, z: cz, w: 0.55, h: 0.016, d: 2.6, colorHex: 0x8F989C, roughness: 0.42, chamfer: 0)
            }
        }

        // =========================================================================
        // 1. CORLISS COLLEGE (NW Quadrant)
        // =========================================================================
        addSidewalk(x: -30, z: -28, w: 46, d: 44)
        addPBRBox(x: -41, y: 0, z: -38, w: 18, h: 7.2, d: 18, material: collegeMat)
        addPBRBox(x: -17, y: 0, z: -38, w: 16, h: 7.2, d: 18, material: collegeMat)
        // Slate roof cornice trim & walkable rooftop deck (y = 7.2)
        addBox(x: -29, y: 6.9, z: -35, w: 40, h: 0.35, d: 18, colorHex: 0x222B32, roughness: 0.42)
        addBox(x: -29, y: 7.25, z: -26.1, w: 40, h: 0.85, d: 0.28, colorHex: 0x46525C, roughness: 0.62)
        addBox(x: -38, y: 7.25, z: -35, w: 3.4, h: 1.5, d: 2.6, colorHex: 0x455159, roughness: 0.45, metalness: 0.52)
        addBox(x: -18, y: 7.25, z: -36, w: 5.5, h: 0.6, d: 3.6, colorHex: 0x7A92A0, roughness: 0.12, metalness: 0.42)
        addBox(x: -26, y: 7.25, z: -31.0, w: 6.5, h: 1.05, d: 0.12, colorHex: 0x6E3B26, roughness: 0.72, metalness: 0.55)

        // Central Gothic-Academic Clock Tower with stone corner quoins & spire
        addPBRBox(x: -29, y: 7.2, z: -36, w: 6.4, h: 9.5, d: 6.4, material: collegeMat)
        addBox(x: -29, y: 16.7, z: -36, w: 7.2, h: 0.9, d: 7.2, colorHex: 0x1F2A4A, roughness: 0.48)
        let spire = SCNPyramid(width: 6.2, height: 5.4, length: 6.2)
        spire.firstMaterial?.lightingModel = .physicallyBased
        spire.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x1B263B)
        spire.firstMaterial?.roughness.contents = 0.38
        spire.firstMaterial?.metalness.contents = 0.25
        let spireNode = SCNNode(geometry: spire)
        spireNode.position = SCNVector3(-29, 17.6, -36)
        root.addChildNode(spireNode)

        let clockTex = RedhookTextures.clockFaceTexture()
        for (cx, cz, cyaw) in [(-29.0 as Float, -32.72 as Float, 0.0 as Float), (-25.72, -36.0, Float.pi * 0.5)] {
            let dial = SCNPlane(width: 3.0, height: 3.0)
            let dm = SCNMaterial()
            dm.diffuse.contents = clockTex
            dm.emission.contents = clockTex
            dm.emission.intensity = 0.58
            dial.materials = [dm]
            let dn = SCNNode(geometry: dial)
            dn.position = SCNVector3(cx, 13.6, cz)
            dn.eulerAngles = SCNVector3(0, cyaw, 0)
            root.addChildNode(dn)
        }

        // Classical Pillared Portico + Mullioned Warm Glass Foyer + Painted Frieze
        for px in [-32.8 as Float, -30.6, -27.4, -25.2] {
            let col = SCNCylinder(radius: 0.28, height: 4.5)
            col.firstMaterial?.lightingModel = .physicallyBased
            col.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x5A666E)
            col.firstMaterial?.roughness.contents = 0.62
            let cn = SCNNode(geometry: col)
            cn.position = SCNVector3(px, 2.25, -26.2)
            root.addChildNode(cn)
        }
        addBox(x: -29, y: 4.45, z: -26.3, w: 9.6, h: 0.95, d: 2.3, colorHex: 0x1F2A4A, roughness: 0.50)
        addSign(text: "CORLISS COLLEGE · 1912", x: -29, y: 4.92, z: -25.10, w: 8.6, h: 0.78, bg: 0x1A243C, fg: 0xD9D2C3, border: 0x9C8A62)
        // Warm illuminated recessed foyer glass doors
        let foyerBox = SCNBox(width: 5.2, height: 4.0, length: 0.35, chamferRadius: 0.02)
        let foyerMat = SCNMaterial()
        foyerMat.lightingModel = .physicallyBased
        foyerMat.diffuse.contents = foyerGlass
        foyerMat.emission.contents = foyerGlass
        foyerMat.emission.intensity = 0.45
        foyerMat.roughness.contents = 0.14
        foyerBox.materials = [foyerMat]
        let foyerNode = SCNNode(geometry: foyerBox); foyerNode.position = SCNVector3(-29, 2.18, -27.5); root.addChildNode(foyerNode)
        addBox(x: -29, y: 0.0, z: -25.0, w: 8.8, h: 0.32, d: 1.6, colorHex: 0x525D66, roughness: 0.65)

        // Courtyard Stone Fountain + Brick Gate Piers + Real Wrought-Iron Picket Fence
        let basin = SCNCylinder(radius: 2.1, height: 0.65)
        basin.firstMaterial?.lightingModel = .physicallyBased
        basin.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x4C575F)
        basin.firstMaterial?.roughness.contents = 0.62
        let bn = SCNNode(geometry: basin); bn.position = SCNVector3(-29, 0.35, -18.5); root.addChildNode(bn)
        let fWater = SCNCylinder(radius: 1.85, height: 0.12)
        fWater.firstMaterial?.lightingModel = .physicallyBased
        fWater.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x162C36)
        fWater.firstMaterial?.roughness.contents = 0.04
        fWater.firstMaterial?.metalness.contents = 0.48
        let fwn = SCNNode(geometry: fWater); fwn.position = SCNVector3(-29, 0.65, -18.5); root.addChildNode(fwn)

        for gx in [-34.0 as Float, -24.0 as Float] {
            addBox(x: gx, y: 0, z: -6.4, w: 0.92, h: 2.8, d: 0.92, colorHex: 0x4E5860, roughness: 0.68)
            let globe = SCNSphere(radius: 0.24)
            globe.firstMaterial?.emission.contents = HydeTheme.uiColor(0xF0AF48)
            let gn = SCNNode(geometry: globe); gn.position = SCNVector3(gx, 3.05, -6.4); root.addChildNode(gn)
            addGlowHalo(x: gx, y: 3.05, z: -6.4, size: 1.6, hex: 0xE8A33D, opacity: 0.42)
        }
        addWroughtIronFence(startX: -52, endX: -34.6, z: -6.4)
        addWroughtIronFence(startX: -23.4, endX: -7.5, z: -6.4)

        // =========================================================================
        // 2. RAVENHILL PARK (NE Quadrant)
        // =========================================================================
        let grassMat = SCNMaterial()
        grassMat.lightingModel = .physicallyBased
        grassMat.diffuse.contents = HydeTheme.uiColor(0x212E22)
        grassMat.roughness.contents = 0.85
        let parkGround = SCNBox(width: 46, height: 0.16, length: 44, chamferRadius: 0)
        parkGround.materials = [grassMat]
        let parkNode = SCNNode(geometry: parkGround); parkNode.position = SCNVector3(29, 0.08, -27); root.addChildNode(parkNode)

        let pathMat = RedhookMaterials.material(from: RedhookMaterials.wetSidewalk, repeatX: 2, repeatY: 8, metalness: 0.10)
        addPBRBox(x: 26, y: 0.12, z: -24, w: 3.6, h: 0.08, d: 38, material: pathMat, chamfer: 0)
        let pathMat2 = RedhookMaterials.material(from: RedhookMaterials.wetSidewalk, repeatX: 8, repeatY: 2, metalness: 0.10)
        addPBRBox(x: 29, y: 0.12, z: -24, w: 38, h: 0.08, d: 3.4, material: pathMat2, chamfer: 0)

        // Reflective Park Pond + Stone Arch Footbridge
        let pondMat = SCNMaterial()
        pondMat.lightingModel = .physicallyBased
        pondMat.diffuse.contents = HydeTheme.uiColor(0x10202A)
        pondMat.normal.contents = RedhookMaterials.waterNormal
        pondMat.normal.intensity = 0.42
        pondMat.normal.wrapS = .repeat; pondMat.normal.wrapT = .repeat
        pondMat.normal.contentsTransform = SCNMatrix4MakeScale(4, 4, 1)
        pondMat.roughness.contents = 0.04
        pondMat.metalness.contents = 0.54
        let pond = SCNCylinder(radius: 8.2, height: 0.20)
        pond.materials = [pondMat]
        let pondNode = SCNNode(geometry: pond); pondNode.position = SCNVector3(38, 0.10, -37); root.addChildNode(pondNode)

        addBox(x: 38, y: 0.95, z: -37, w: 12.5, h: 0.45, d: 2.8, colorHex: 0x525B62, roughness: 0.68)
        addBox(x: 38, y: 1.40, z: -35.65, w: 12.5, h: 0.85, d: 0.26, colorHex: 0x424B52, roughness: 0.72)
        addBox(x: 38, y: 1.40, z: -38.35, w: 12.5, h: 0.85, d: 0.26, colorHex: 0x424B52, roughness: 0.72)
        addBox(x: 32.0, y: 0.15, z: -37, w: 2.2, h: 0.95, d: 2.8, colorHex: 0x4C555C, roughness: 0.72)
        addBox(x: 44.0, y: 0.15, z: -37, w: 2.2, h: 0.95, d: 2.8, colorHex: 0x4C555C, roughness: 0.72)

        // Multi-cluster Autumn Rust & Amber Trees + fallen leaf scatter
        let treeSpecs: [(Float, Float, Float)] = [
            (13, -12, 1.15), (20, -15, 0.95), (33, -11, 1.25), (46, -15, 1.1),
            (14, -34, 1.2),  (22, -43, 1.05), (47, -43, 1.15), (30, -29, 0.9),
            (46, -29, 1.0),  (16, -21, 0.95), (35, -46, 1.15), (-37, -14, 0.90)
        ]
        let leafHexes: [UInt32] = [0x9C4A1A, 0x7A3714, 0xB56422, 0x693418]
        for (idx, (tx, tz, sc)) in treeSpecs.enumerated() {
            let trunk = SCNCylinder(radius: CGFloat(0.24 * sc), height: CGFloat(3.8 * sc))
            trunk.firstMaterial?.lightingModel = .physicallyBased
            trunk.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x2E2018)
            trunk.firstMaterial?.roughness.contents = 0.88
            let tn = SCNNode(geometry: trunk); tn.position = SCNVector3(tx, 1.9 * sc, tz); root.addChildNode(tn)

            let clusters: [(Float, Float, Float, Float)] = [
                (0, 4.1, 0, 2.0), (-1.1, 3.6, 0.6, 1.45), (1.1, 3.7, -0.5, 1.5), (0.3, 4.8, 0.4, 1.35)
            ]
            for (ci, (ox, oy, oz, rad)) in clusters.enumerated() {
                let sp = SCNSphere(radius: CGFloat(rad * sc))
                sp.firstMaterial?.lightingModel = .physicallyBased
                sp.firstMaterial?.diffuse.contents = HydeTheme.uiColor(leafHexes[(idx + ci) % leafHexes.count])
                sp.firstMaterial?.roughness.contents = 0.88
                let cn = SCNNode(geometry: sp)
                cn.position = SCNVector3(tx + ox * sc, oy * sc, tz + oz * sc)
                cn.scale = SCNVector3(1.08, 0.78, 1.08)
                root.addChildNode(cn)
            }
            let leafPatch = SCNCylinder(radius: CGFloat(2.4 * sc), height: 0.025)
            leafPatch.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x7D3B17, alpha: 0.58)
            let lp = SCNNode(geometry: leafPatch); lp.position = SCNVector3(tx, 0.17, tz); root.addChildNode(lp)
        }

        // Park benches + vintage glowing globe lamps with halos
        for (bx, bz) in [(23.0 as Float, -18.0 as Float), (29.0, -20.0), (31.0, -33.0)] {
            addBox(x: bx, y: 0.45, z: bz, w: 1.9, h: 0.12, d: 0.55, colorHex: 0x4A3426, roughness: 0.76)
            addBox(x: bx, y: 0.75, z: bz - 0.24, w: 1.9, h: 0.45, d: 0.08, colorHex: 0x4A3426, roughness: 0.76)
        }
        for (px, pz) in [(24.0 as Float, -14.0 as Float), (28.0, -27.0), (33.0, -35.0), (43.0, -35.0)] {
            let pPole = SCNCylinder(radius: 0.07, height: 3.8)
            pPole.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x182024)
            let pn = SCNNode(geometry: pPole); pn.position = SCNVector3(px, 1.9, pz); root.addChildNode(pn)
            let pGlobe = SCNSphere(radius: 0.24)
            pGlobe.firstMaterial?.emission.contents = HydeTheme.uiColor(0xF0AF48)
            let gn = SCNNode(geometry: pGlobe); gn.position = SCNVector3(px, 3.9, pz); root.addChildNode(gn)
            addGlowHalo(x: px, y: 3.9, z: pz, size: 1.9, hex: 0xE8A33D, opacity: 0.50)
        }

        // =========================================================================
        // 3. ASHGROVE HEIGHTS BROWNSTONES (SW Quadrant)
        // =========================================================================
        addSidewalk(x: -30, z: 28, w: 46, d: 44)
        addPBRBox(x: -43, y: 0, z: 22, w: 14, h: 7.2, d: 14, material: brownstoneMat)
        addBox(x: -43, y: 7.2, z: 22, w: 14.8, h: 0.65, d: 14.8, colorHex: 0x3D2A22, roughness: 0.72)
        addBox(x: -46, y: 7.85, z: 25, w: 1.4, h: 1.9, d: 1.4, colorHex: 0x4A3229, roughness: 0.78) // Chimney stack

        addPBRBox(x: -43, y: 0, z: 38, w: 14, h: 8.6, d: 12, material: brownstoneAlt)
        addBox(x: -43, y: 8.6, z: 38, w: 14.8, h: 0.65, d: 12.8, colorHex: 0x33221C, roughness: 0.72)

        // Brownstone projecting stoops + wrought-iron stair railings
        for sz in [22.0 as Float, 38.0 as Float] {
            addBox(x: -34.8, y: 0, z: sz, w: 2.6, h: 0.95, d: 3.4, colorHex: 0x52392E, roughness: 0.72)
            addBox(x: -33.2, y: 0, z: sz, w: 1.2, h: 0.50, d: 3.4, colorHex: 0x4D362C, roughness: 0.72)
            addBox(x: -34.2, y: 0.95, z: sz - 1.62, w: 3.6, h: 0.82, d: 0.06, colorHex: 0x151B1F, roughness: 0.4, metalness: 0.75)
            addBox(x: -34.2, y: 0.95, z: sz + 1.62, w: 3.6, h: 0.82, d: 0.06, colorHex: 0x151B1F, roughness: 0.4, metalness: 0.75)
        }

        // Black iron zig-zag fire escape balconies & diagonal ladders
        for fy in [2.6 as Float, 5.1 as Float] {
            addBox(x: -35.6, y: fy, z: 18.5, w: 1.1, h: 0.14, d: 3.8, colorHex: 0x151B1F, roughness: 0.38, metalness: 0.78)
            addBox(x: -35.1, y: fy + 0.45, z: 18.5, w: 0.08, h: 0.85, d: 3.8, colorHex: 0x151B1F, roughness: 0.38, metalness: 0.78)
        }
        let ladder = SCNBox(width: 0.08, height: 3.2, length: 0.55, chamferRadius: 0.01)
        ladder.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x151B1F)
        ladder.firstMaterial?.metalness.contents = 0.78
        let ladN = SCNNode(geometry: ladder); ladN.position = SCNVector3(-35.4, 3.9, 18.5); ladN.eulerAngles.x = 0.55
        root.addChildNode(ladN)

        // Iconic NYC Wooden Rooftop Water Tower
        for (lx, lz) in [(-44.6 as Float, 36.4 as Float), (-41.4, 36.4), (-44.6, 39.6), (-41.4, 39.6)] {
            addBox(x: lx, y: 9.2, z: lz, w: 0.22, h: 2.2, d: 0.22, colorHex: 0x1E252B, metalness: 0.65)
        }
        let tank = SCNCylinder(radius: 1.85, height: 2.8)
        tank.firstMaterial?.lightingModel = .physicallyBased
        tank.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x523E2F)
        tank.firstMaterial?.roughness.contents = 0.84
        let tNode = SCNNode(geometry: tank); tNode.position = SCNVector3(-43, 12.6, 38); root.addChildNode(tNode)
        let coneRoof = SCNCone(topRadius: 0.05, bottomRadius: 2.05, height: 1.2)
        coneRoof.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x282E33)
        let crNode = SCNNode(geometry: coneRoof); crNode.position = SCNVector3(-43, 14.5, 38); root.addChildNode(crNode)

        // Kowalski's Corner Store
        addPBRBox(x: -18, y: 0, z: 40, w: 13, h: 5.5, d: 12, material: brownstoneMat)
        addBox(x: -18, y: 3.1, z: 33.4, w: 11.6, h: 0.55, d: 1.6, colorHex: 0x223B31, roughness: 0.78)
        addSign(text: "KOWALSKI'S CORNER STORE", x: -18, y: 3.85, z: 33.92, w: 10.4, h: 0.75, bg: 0x1B3027, fg: 0xD9D2C3, border: 0x9C8A62)

        // =========================================================================
        // 4. DOWNTOWN TOWERS & ASHGROVE PRECINCT (SE Quadrant)
        // =========================================================================
        addSidewalk(x: 30, z: 28, w: 46, d: 44)
        addPBRBox(x: 16, y: 0, z: 14, w: 15, h: 18.0, d: 14, material: towerMat)
        addPBRBox(x: 16, y: 18.0, z: 14, w: 11, h: 9.0, d: 10, material: towerMat)
        addBox(x: 16, y: 27.0, z: 14, w: 4.5, h: 3.0, d: 4.5, colorHex: 0x2B3640, roughness: 0.42, metalness: 0.45)
        let mast = SCNCylinder(radius: 0.14, height: 6.0)
        mast.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x5F6D73)
        let mn = SCNNode(geometry: mast); mn.position = SCNVector3(16, 33.0, 14); root.addChildNode(mn)
        let beacon = SCNSphere(radius: 0.22); beacon.firstMaterial?.emission.contents = HydeTheme.uiColor(0xC82424)
        let bcn = SCNNode(geometry: beacon); bcn.position = SCNVector3(16, 36.1, 14); root.addChildNode(bcn)
        addGlowHalo(x: 16, y: 36.1, z: 14, size: 2.2, hex: 0xC82424, opacity: 0.65)

        // Unfinished Construction Tower + Crane + Concrete Pour Pit
        addBox(x: 42, y: 0, z: 16, w: 13.5, h: 10.0, d: 13.5, colorHex: 0x424B52, roughness: 0.82)
        for sx in [35.6 as Float, 42.0, 48.4] {
            for sz in [9.6 as Float, 16.0, 22.4] {
                addBox(x: sx, y: 10.0, z: sz, w: 0.45, h: 7.5, d: 0.45, colorHex: 0x5E3122, roughness: 0.52, metalness: 0.68)
            }
        }
        addBox(x: 42, y: 13.5, z: 16, w: 13.4, h: 0.35, d: 13.4, colorHex: 0x4E575E, roughness: 0.78)
        addBox(x: 42, y: 17.2, z: 16, w: 13.4, h: 0.35, d: 13.4, colorHex: 0x4E575E, roughness: 0.78)
        addBox(x: 42, y: 17.5, z: 16, w: 1.4, h: 9.0, d: 1.4, colorHex: 0xC27D1E, roughness: 0.48, metalness: 0.45)
        addBox(x: 35, y: 25.4, z: 16, w: 22.0, h: 1.0, d: 1.0, colorHex: 0xC27D1E, roughness: 0.48, metalness: 0.45)
        addBox(x: 47, y: 24.8, z: 16, w: 3.2, h: 1.6, d: 1.6, colorHex: 0x4A5258, roughness: 0.8)
        addBox(x: 45, y: 0.08, z: 14, w: 5.0, h: 0.45, d: 5.0, colorHex: 0x523E2D, roughness: 0.85)
        addBox(x: 45, y: 0.42, z: 14, w: 4.3, h: 0.16, d: 4.3, colorHex: 0x737D82, roughness: 0.14, metalness: 0.12)

        // Ashgrove Precinct (Homicide) + Twin Blue Globes & Soft Blue Entrance Spill
        addPBRBox(x: 26, y: 0, z: 42, w: 22, h: 8.5, d: 14, material: precinctMat)
        addBox(x: 26, y: 8.5, z: 42, w: 22.8, h: 0.75, d: 14.8, colorHex: 0x2B3640, roughness: 0.62)
        addBox(x: 22.5, y: 0.0, z: 34.4, w: 6.5, h: 0.5, d: 1.6, colorHex: 0x58646C, roughness: 0.68)
        addSign(text: "ASHGROVE PRECINCT · HOMICIDE", x: 22.5, y: 4.8, z: 34.92, w: 11.2, h: 0.82, bg: 0x17243A, fg: 0xD9D2C3, border: 0x4580C8)
        for gx in [19.4 as Float, 25.6 as Float] {
            let ped = SCNCylinder(radius: 0.16, height: 2.6)
            ped.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x1E262E)
            let pn = SCNNode(geometry: ped); pn.position = SCNVector3(gx, 1.3, 34.4); root.addChildNode(pn)
            let globe = SCNSphere(radius: 0.34)
            globe.firstMaterial?.emission.contents = HydeTheme.uiColor(0x3D82D6)
            let gn = SCNNode(geometry: globe); gn.position = SCNVector3(gx, 2.8, 34.4); root.addChildNode(gn)
            addGlowHalo(x: gx, y: 2.8, z: 34.4, size: 2.1, hex: 0x4580C8, opacity: 0.55)
        }
        let precLight = SCNLight(); precLight.type = .omni; precLight.color = HydeTheme.uiColor(0x528AD4)
        precLight.intensity = 650; precLight.attenuationStartDistance = 2; precLight.attenuationEndDistance = 16
        let plnNode = SCNNode(); plnNode.light = precLight; plnNode.position = SCNVector3(22.5, 3.2, 33.4); root.addChildNode(plnNode)

        // =========================================================================
        // 5. WATERFRONT & CUTTER'S ROW + SAL'S DINER + BLACKWATER FERRY
        // =========================================================================
        addSidewalk(x: 0, z: 65, w: 108, d: 18)

        // Sal's All-Night Diner (Illuminated Warm-Fluorescent Plate Glass Bays + Stainless Trim!)
        addPBRBox(x: -34, y: 0, z: 65, w: 16, h: 4.5, d: 10, material: dinerMat)
        addBox(x: -34, y: 4.5, z: 65, w: 16.5, h: 0.50, d: 10.5, colorHex: 0x6D7A80, roughness: 0.28, metalness: 0.72)
        addBox(x: -34, y: 3.1, z: 59.3, w: 15.6, h: 0.45, d: 1.6, colorHex: 0x5E1919, roughness: 0.72)
        addSign(text: "SAL'S ALL-NIGHT DINER", x: -34, y: 4.08, z: 59.88, w: 11.8, h: 0.85, bg: 0x1E262B, fg: 0xD9D2C3, border: 0x8F2424)
        // Warm fluorescent interior spill light onto wet pavement outside Sal's Diner!
        let dinerSpill = SCNLight(); dinerSpill.type = .omni; dinerSpill.color = HydeTheme.uiColor(0xD8D0B4)
        dinerSpill.intensity = 900; dinerSpill.attenuationStartDistance = 3; dinerSpill.attenuationEndDistance = 22
        let dsn = SCNNode(); dsn.light = dinerSpill; dsn.position = SCNVector3(-33, 3.2, 57.6); root.addChildNode(dsn)

        // The Night Owl Bar
        addPBRBox(x: -10, y: 0, z: 65, w: 14, h: 5.4, d: 10, material: brownstoneAlt)
        addSign(text: "THE NIGHT OWL BAR", x: -10, y: 3.9, z: 59.88, w: 9.2, h: 0.78, bg: 0x261B15, fg: 0xE8A33D, border: 0x5A3B2E)

        // Pier 1 Cold Store + Harbour Crates
        addBox(x: 30, y: 0, z: 65, w: 18, h: 5.8, d: 11, colorHex: 0x35424B, roughness: 0.58, metalness: 0.38)
        addSign(text: "PIER 1 COLD STORE", x: 30, y: 4.5, z: 59.4, w: 10.4, h: 0.85, bg: 0x222C33, fg: 0xD9D2C3, border: 0x5F6D73)
        for (cx, cz) in [(17.5 as Float, 63.0 as Float), (19.0, 65.0), (17.5, 67.0)] {
            addBox(x: cx, y: 0, z: cz, w: 1.4, h: 1.3, d: 1.4, colorHex: 0x5C4634, roughness: 0.82)
        }

        // Reflective Dark Redhook River Water with normal-mapped harbour ripples!
        let riverMat = SCNMaterial()
        riverMat.lightingModel = .physicallyBased
        riverMat.diffuse.contents = HydeTheme.uiColor(0x0A1822)
        riverMat.normal.contents = RedhookMaterials.waterNormal
        riverMat.normal.intensity = 0.65
        riverMat.normal.wrapS = .repeat; riverMat.normal.wrapT = .repeat
        riverMat.normal.contentsTransform = SCNMatrix4MakeScale(24, 14, 1)
        riverMat.roughness.contents = 0.05
        riverMat.metalness.contents = 0.56
        let river = SCNBox(width: 280, height: 0.8, length: 140, chamferRadius: 0)
        river.materials = [riverMat]
        let riverNode = SCNNode(geometry: river); riverNode.position = SCNVector3(0, -0.85, 144); root.addChildNode(riverNode)

        // Weathered Normal-Mapped Timber Piers 1 & 2 on pilings + iron dock bollards
        let pierMat = RedhookMaterials.material(from: RedhookMaterials.pierPlanks, repeatX: 2, repeatY: 6, metalness: 0.08, normalIntensity: 1.15)
        for px in [-16.0 as Float, 12.0 as Float] {
            addPBRBox(x: px, y: -0.25, z: 86, w: 8.4, h: 0.65, d: 24, material: pierMat)
            for pz in stride(from: 76.0 as Float, through: 96.0, by: 5.0) {
                for side in [-4.0 as Float, 4.0 as Float] {
                    let piling = SCNCylinder(radius: 0.24, height: 2.2)
                    piling.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x2B211A)
                    let pn = SCNNode(geometry: piling); pn.position = SCNVector3(px + side, -0.1, pz); root.addChildNode(pn)
                    // Iron dock bollard on top of pier edge
                    let bol = SCNCylinder(radius: 0.14, height: 0.42)
                    bol.firstMaterial?.lightingModel = .physicallyBased
                    bol.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x181E23)
                    bol.firstMaterial?.metalness.contents = 0.72
                    let bln = SCNNode(geometry: bol); bln.position = SCNVector3(px + side * 0.86, 0.58, pz); root.addChildNode(bln)
                }
            }
        }

        // Moored MV Blackwater Ferry (hull, lit passenger deck, wheelhouse, red smokestack, nav beacons)
        addBox(x: -1, y: -0.2, z: 97, w: 19, h: 3.2, d: 6.8, colorHex: 0x1D2933, roughness: 0.36, metalness: 0.42, chamfer: 0.35)
        addPBRBox(x: -1, y: 3.0, z: 97, w: 13.5, h: 2.3, d: 5.2, material: dinerMat)
        addPBRBox(x: -1, y: 5.3, z: 96.5, w: 6.2, h: 1.8, d: 3.8, material: dinerMat)
        let funnel = SCNCylinder(radius: 0.65, height: 2.6)
        funnel.firstMaterial?.lightingModel = .physicallyBased
        funnel.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x6E1B1B)
        funnel.firstMaterial?.roughness.contents = 0.48
        let fn = SCNNode(geometry: funnel); fn.position = SCNVector3(2.8, 6.2, 97.2); root.addChildNode(fn)
        addSign(text: "MV BLACKWATER FERRY", x: -1, y: 1.9, z: 93.52, w: 9.8, h: 0.68, bg: 0x17222B, fg: 0xD9D2C3, border: 0xD98E2B)
        let portL = SCNSphere(radius: 0.18); portL.firstMaterial?.emission.contents = HydeTheme.uiColor(0xD62424)
        let pln = SCNNode(geometry: portL); pln.position = SCNVector3(-8.5, 4.2, 93.8); root.addChildNode(pln)
        addGlowHalo(x: -8.5, y: 4.2, z: 93.8, size: 1.4, hex: 0xD62424, opacity: 0.55)
        let stbdL = SCNSphere(radius: 0.18); stbdL.firstMaterial?.emission.contents = HydeTheme.uiColor(0x2EA65C)
        let sln = SCNNode(geometry: stbdL); sln.position = SCNVector3(6.5, 4.2, 93.8); root.addChildNode(sln)
        addGlowHalo(x: 6.5, y: 4.2, z: 93.8, size: 1.4, hex: 0x2EA65C, opacity: 0.55)

        // =========================================================================
        // 6. SUBWAY UNDERGROUND (y = -5) + ENCLOSED VAULTED CEILING + LIVE TRAIN
        // =========================================================================
        let subFloorMat = RedhookMaterials.material(from: RedhookMaterials.wetSidewalk, repeatX: 10, repeatY: 20, metalness: 0.14)
        addPBRBox(x: 5, y: -5.4, z: 16, w: 65, h: 0.4, d: 132, material: subFloorMat, chamfer: 0)
        // Concrete dark tunnel ceiling & overhead cross-girders (completely seals underground!)
        addBox(x: 6, y: -1.05, z: 16, w: 32, h: 0.35, d: 124, colorHex: 0x1A2126, roughness: 0.85, chamfer: 0)
        addPBRBox(x: -9, y: -5.0, z: 16, w: 0.8, h: 4.2, d: 120, material: subwayWallMat)
        addPBRBox(x: 21, y: -5.0, z: 16, w: 0.8, h: 4.2, d: 120, material: subwayWallMat)
        addBox(x: 4.0, y: -4.98, z: 16, w: 0.45, h: 0.04, d: 118, colorHex: 0xD9A326, roughness: 0.55)
        for sz in stride(from: -34.0 as Float, through: 66.0, by: 10.0) {
            addBox(x: 7.5, y: -5.0, z: sz, w: 0.42, h: 4.0, d: 0.42, colorHex: 0x243630, metalness: 0.68)
            addBox(x: 6.0, y: -1.25, z: sz, w: 30.0, h: 0.24, d: 0.45, colorHex: 0x1D252A, metalness: 0.65)
            let isGhost = (sz > 0 && sz < 32)
            addBox(x: 6.0, y: -1.45, z: sz, w: 5.5, h: 0.14, d: 0.28,
                   colorHex: 0xC9D3CF, emissiveHex: isGhost ? 0x2C3836 : 0xC9D3CF)
        }
        addSign(text: "RAVENHILL PARK STA.", x: 20.5, y: -2.4, z: -28, w: 7.6, h: 0.72, yaw: -Float.pi * 0.5, bg: 0x1A332B, fg: 0xD9D2C3, border: 0xC9D3CF)
        addSign(text: "CUTTER'S ROW STA.", x: -8.5, y: -2.4, z: 62, w: 7.6, h: 0.72, yaw: Float.pi * 0.5, bg: 0x1A332B, fg: 0xD9D2C3, border: 0xC9D3CF)
        for railX in [-1.5 as Float, 0.0, 1.5] {
            addBox(x: railX, y: -4.96, z: 16, w: 0.16, h: 0.14, d: 122, colorHex: 0x627078, metalness: 0.85)
        }

        let trainRoot = SCNNode()
        for carIdx in 0..<3 {
            let cz = Float(carIdx) * 11.2
            let body = SCNBox(width: 2.8, height: 2.7, length: 10.4, chamferRadius: 0.18)
            body.firstMaterial?.lightingModel = .physicallyBased
            body.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x737F86)
            body.firstMaterial?.metalness.contents = 0.72
            body.firstMaterial?.roughness.contents = 0.28
            let bn = SCNNode(geometry: body); bn.position = SCNVector3(0, 1.55, cz); trainRoot.addChildNode(bn)
            let win = SCNBox(width: 2.86, height: 0.85, length: 8.8, chamferRadius: 0.04)
            win.firstMaterial?.emission.contents = HydeTheme.uiColor(0xE0D4B4)
            let wn = SCNNode(geometry: win); wn.position = SCNVector3(0, 1.95, cz); trainRoot.addChildNode(wn)
        }
        let hl = SCNBox(width: 1.6, height: 0.35, length: 0.1, chamferRadius: 0.04)
        hl.firstMaterial?.emission.contents = HydeTheme.uiColor(0xF5EED8)
        let hln = SCNNode(geometry: hl); hln.position = SCNVector3(0, 1.2, -5.25); trainRoot.addChildNode(hln)
        trainRoot.position = SCNVector3(0.0, -4.9, -15.0)
        root.addChildNode(trainRoot)

        for (sx, sz, title) in [(14.0 as Float, -22.0 as Float, "SUBWAY · RAVENHILL"), (0.0, 58.0, "SUBWAY · CUTTER'S ROW")] {
            addBox(x: sx, y: 0, z: sz, w: 4.4, h: 2.3, d: 5.2, colorHex: 0x1E332B, roughness: 0.58)
            addSign(text: title, x: sx, y: 2.6, z: sz + 2.62, w: 4.4, h: 0.55, bg: 0x152720, fg: 0xD9D2C3, border: 0xC9D3CF)
        }

        // =========================================================================
        // 7. OUTER HARBOUR SKYLINE & ICONIC SUSPENSION BRIDGE WITH CATENARY CABLES
        // =========================================================================
        let skylineSpecs: [(Float, Float, Float, Float, Float)] = [
            (-82, -72, 20, 42, 18), (-52, -78, 22, 58, 18), (-18, -82, 20, 50, 18),
            (18, -80, 24, 66, 18),  (54, -76, 22, 52, 18),  (80, -56, 18, 44, 20),
            (84, -18, 22, 60, 22),  (86, 24, 24, 72, 22),   (80, 58, 18, 38, 18),
            (-80, -24, 18, 40, 20), (-84, 18, 22, 48, 22),  (-78, 56, 18, 34, 18)
        ]
        for (sx, sz, sw, sh, sd) in skylineSpecs {
            addPBRBox(x: sx, y: 0, z: sz, w: sw, h: sh, d: sd, material: towerMat)
        }

        // Iconic Suspension Bridge across the river mist (z = 162, visible from Redhook Ave & Piers!)
        let bridgeZ: Float = 162
        addBox(x: 0, y: 12.0, z: bridgeZ, w: 250, h: 1.8, d: 4.8, colorHex: 0x253038, roughness: 0.65)
        for bx in [-48.0 as Float, 48.0 as Float] {
            // Dual gothic bridge legs + cross-beams
            addBox(x: bx - 2.2, y: -1.0, z: bridgeZ, w: 1.6, h: 42.0, d: 2.8, colorHex: 0x2F3B44, roughness: 0.68)
            addBox(x: bx + 2.2, y: -1.0, z: bridgeZ, w: 1.6, h: 42.0, d: 2.8, colorHex: 0x2F3B44, roughness: 0.68)
            addBox(x: bx, y: 24.0, z: bridgeZ, w: 6.2, h: 2.4, d: 2.8, colorHex: 0x2B3640, roughness: 0.68)
            addBox(x: bx, y: 38.0, z: bridgeZ, w: 6.4, h: 2.8, d: 2.8, colorHex: 0x2B3640, roughness: 0.68)
            let bLight = SCNSphere(radius: 0.55); bLight.firstMaterial?.emission.contents = HydeTheme.uiColor(0xD62424)
            let bln = SCNNode(geometry: bLight); bln.position = SCNVector3(bx, 41.8, bridgeZ); root.addChildNode(bln)
            addGlowHalo(x: bx, y: 41.8, z: bridgeZ, size: 3.4, hex: 0xD62424, opacity: 0.60)
        }
        // Catenary suspension cables & vertical hanger ropes + warm bridge roadway lights!
        for seg in stride(from: -46.0 as Float, through: 46.0, by: 6.0) {
            let t = seg / 48.0
            let cableY = 17.5 + (t * t) * 21.5
            // Vertical steel suspender cable down to deck
            let hangerH = cableY - 13.5
            addBox(x: seg, y: 13.5, z: bridgeZ, w: 0.14, h: hangerH, d: 0.14, colorHex: 0x3D4952, metalness: 0.6)
            // Illuminated bridge deck sodium lights
            if Int(abs(seg)) % 12 == 0 {
                let dLamp = SCNSphere(radius: 0.35); dLamp.firstMaterial?.emission.contents = HydeTheme.uiColor(0xF0AE42)
                let dn = SCNNode(geometry: dLamp); dn.position = SCNVector3(seg, 14.2, bridgeZ - 2.2); root.addChildNode(dn)
                addGlowHalo(x: seg, y: 14.2, z: bridgeZ - 2.2, size: 2.8, hex: 0xE8A33D, opacity: 0.45)
            }
        }
        // Main curving cable segments between towers
        for i in 0..<16 {
            let x0 = -48.0 + Float(i) * 6.0
            let x1 = x0 + 6.0
            let y0 = 17.5 + pow(x0 / 48.0, 2) * 21.5
            let y1 = 17.5 + pow(x1 / 48.0, 2) * 21.5
            let dx = x1 - x0, dy = y1 - y0
            let segLen = hypot(dx, dy)
            let cNode = SCNNode(geometry: SCNBox(width: CGFloat(segLen), height: 0.36, length: 0.36, chamferRadius: 0.05))
            cNode.geometry?.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x3D4A54)
            cNode.position = SCNVector3((x0 + x1) * 0.5, (y0 + y1) * 0.5, bridgeZ)
            cNode.eulerAngles.z = atan2(dy, dx)
            root.addChildNode(cNode)
        }

        // =========================================================================
        // 8. GROUNDED STREET FURNITURE (HYDRANTS, DUMPSTERS, TRAFFIC SIGNALS, BINS)
        // =========================================================================
        addTrafficSignal(x: -7.5, z: -6.0, yaw: 0, greenOn: true)
        addTrafficSignal(x: 7.5, z: 4.5, yaw: Float.pi, greenOn: false)
        addTrafficSignal(x: -7.5, z: 49.5, yaw: 0, greenOn: true)

        for (hx, hz) in [(-8.2 as Float, -11.5 as Float), (-8.2, 16.0), (8.2, 26.0), (-23.0, 56.8), (8.2, -16.0)] {
            addFireHydrant(x: hx, z: hz)
        }
        for (dx, dz, dyaw) in [(-33.5 as Float, 12.0 as Float, 0.0 as Float), (-23.5, 68.0, Float.pi * 0.5),
                               (11.5, 44.0, Float.pi * 0.5), (-49.0, -25.0, 0.0)] {
            addAlleyDumpster(x: dx, z: dz, yaw: dyaw)
        }
        for (tx, tz) in [(-8.6 as Float, -8.5 as Float), (-22.0, -7.2), (-8.6, 20.0), (-26.5, 57.5), (15.0, 34.0)] {
            addStreetTrashCan(x: tx, z: tz)
        }
        addNewsBox(x: -9.0, z: -15.5, yaw: Float.pi * 0.5)
        addNewsBox(x: -24.5, z: 57.2, yaw: Float.pi)
        addNewsBox(x: 9.0, z: 32.0, yaw: -Float.pi * 0.5)

        // =========================================================================
        // 9. WARM SODIUM STREETLAMPS + VOLUMETRIC HALOS + STEAM VENTS + HELI RIG
        // =========================================================================
        var lampLightNodes: [SCNNode] = []
        let lampCoords: [(Float, Float, Bool)] = [
            (-18, -10, true), (-8.2, -24, true), (-8.2, 8, true), (-20, 20, true),
            (8.2, 22, true), (-26, 56, true), (-8.2, 54, true), (22, -20, true),
            (0, 74, true), (-36, -12, false), (12, 86, false), (-16, 86, false),
            (-34, 32, false), (8.2, -12, false), (-8.2, 34, false)
        ]
        let coneMat = SCNMaterial()
        coneMat.lightingModel = .constant
        coneMat.diffuse.contents = RedhookMaterials.lightBeamGradient
        coneMat.multiply.contents = HydeTheme.uiColor(0xE8A33D)
        coneMat.blendMode = .add
        coneMat.writesToDepthBuffer = false
        coneMat.isDoubleSided = true

        let poolMat = SCNMaterial()
        poolMat.lightingModel = .constant
        poolMat.diffuse.contents = RedhookMaterials.softGlowHalo
        poolMat.multiply.contents = HydeTheme.uiColor(0xD98E2B)
        poolMat.blendMode = .add
        poolMat.writesToDepthBuffer = false

        for (lx, lz, hasPointLight) in lampCoords {
            let pole = SCNCylinder(radius: 0.085, height: 6.0)
            pole.firstMaterial?.lightingModel = .physicallyBased
            pole.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x192025)
            pole.firstMaterial?.metalness.contents = 0.72
            let pn = SCNNode(geometry: pole); pn.position = SCNVector3(lx, 3.0, lz); root.addChildNode(pn)

            // Decorative cast-iron base collar + gooseneck arm
            let base = SCNCylinder(radius: 0.16, height: 0.65)
            base.firstMaterial = pole.firstMaterial
            let bsn = SCNNode(geometry: base); bsn.position = SCNVector3(lx, 0.35, lz); root.addChildNode(bsn)
            addBox(x: lx + 0.55, y: 5.9, z: lz, w: 1.2, h: 0.08, d: 0.08, colorHex: 0x192025, metalness: 0.7)
            addBox(x: lx + 1.05, y: 5.75, z: lz, w: 0.48, h: 0.16, d: 0.28, colorHex: 0xF2B854, emissiveHex: 0xF2B854)

            // Soft volumetric radial halo around sodium fixture
            addGlowHalo(x: lx + 1.05, y: 5.68, z: lz, size: 2.9, hex: 0xE8A33D, opacity: 0.52)

            // Subtle feathered downward mist glow (soft gradient, never hard geometric edge!)
            let vCone = SCNCone(topRadius: 0.16, bottomRadius: 2.8, height: 4.8)
            vCone.materials = [coneMat]
            let vcn = SCNNode(geometry: vCone)
            vcn.position = SCNVector3(lx + 1.05, 3.3, lz)
            vcn.opacity = 0.14
            root.addChildNode(vcn)

            // Subtle warm wet-asphalt reflection pool directly beneath streetlamp!
            let pool = SCNPlane(width: 7.4, height: 7.4)
            pool.materials = [poolMat]
            let pln = SCNNode(geometry: pool)
            pln.position = SCNVector3(lx + 1.05, 0.04, lz)
            pln.eulerAngles = SCNVector3(-Float.pi * 0.5, 0, 0)
            pln.opacity = 0.22
            root.addChildNode(pln)

            if hasPointLight {
                let pt = SCNLight()
                pt.type = .omni
                pt.color = HydeTheme.uiColor(0xE89B32)
                pt.intensity = 920
                pt.attenuationStartDistance = 3
                pt.attenuationEndDistance = 28
                let ln = SCNNode(); ln.light = pt; ln.position = SCNVector3(lx + 1.05, 5.4, lz)
                root.addChildNode(ln)
                lampLightNodes.append(ln)
            }
        }

        // Soft textured rising street steam plumes (never harsh squares!)
        for (vx, vz) in [(-4.2 as Float, -14.0 as Float), (-4.2, 18.0), (-16.0, 56.0), (5.5, 32.0), (-26.5, 59.0)] {
            let steam = SCNParticleSystem()
            steam.birthRate = 12
            steam.particleLifeSpan = 2.6
            steam.particleVelocity = 0.78
            steam.particleVelocityVariation = 0.25
            steam.emittingDirection = SCNVector3(0.14, 1.0, 0.08)
            steam.spreadingAngle = 22
            steam.particleImage = RedhookMaterials.steamPuff
            steam.particleSize = 0.95
            steam.particleSizeVariation = 0.45
            steam.particleColor = HydeTheme.uiColor(0x9CB2BE, alpha: 0.22)
            steam.blendMode = .alpha
            let vn = SCNNode(); vn.addParticleSystem(steam); vn.position = SCNVector3(vx, 0.08, vz)
            root.addChildNode(vn)
        }

        // Police Helicopter Searchlight (activates automatically at Heat 4-5)
        let heliNode = SCNNode()
        let heliSpot = SCNLight()
        heliSpot.type = .spot
        heliSpot.color = HydeTheme.uiColor(0xD9E6F2)
        heliSpot.intensity = 0
        heliSpot.spotInnerAngle = 10
        heliSpot.spotOuterAngle = 24
        heliSpot.attenuationStartDistance = 12
        heliSpot.attenuationEndDistance = 85
        heliNode.light = heliSpot
        heliNode.position = SCNVector3(24, 36, -18)
        heliNode.eulerAngles = SCNVector3(-Float.pi * 0.44, 0, 0)
        root.addChildNode(heliNode)

        return DynamicWorldHandles(subwayTrainNode: trainRoot, helicopterSpotNode: heliNode, streetLampLights: lampLightNodes)
    }

    // MARK: - Grounded Crime-Scene Perimeter & Numbered Evidence Tent Markers (ZERO arcade halos!)

    static func createCrimeScenePerimeter(center: SCNVector3) -> SCNNode {
        let root = SCNNode()
        root.position = center

        let postRadius: Float = 2.35
        let corners: [SCNVector3] = [
            SCNVector3(-postRadius, 0, -postRadius),
            SCNVector3( postRadius, 0, -postRadius),
            SCNVector3( postRadius, 0,  postRadius),
            SCNVector3(-postRadius, 0,  postRadius)
        ]

        // 4 weighted police stanchion posts
        for c in corners {
            let base = SCNCylinder(radius: 0.16, height: 0.06)
            base.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x181D21)
            let bn = SCNNode(geometry: base); bn.position = SCNVector3(c.x, 0.20, c.z); root.addChildNode(bn)
            let post = SCNCylinder(radius: 0.032, height: 0.96)
            post.firstMaterial?.lightingModel = .physicallyBased
            post.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x283036)
            post.firstMaterial?.metalness.contents = 0.65
            let pn = SCNNode(geometry: post); pn.position = SCNVector3(c.x, 0.68, c.z); root.addChildNode(pn)
        }

        // 4 stretched yellow "CRIME SCENE DO NOT CROSS" flat ribbon banners between posts!
        let tapeMat = SCNMaterial()
        tapeMat.lightingModel = .physicallyBased
        tapeMat.diffuse.contents = RedhookMaterials.crimeTapeBanner
        tapeMat.roughness.contents = 0.35
        tapeMat.isDoubleSided = true
        for i in 0..<4 {
            let a = corners[i]
            let b = corners[(i + 1) % 4]
            let dx = b.x - a.x, dz = b.z - a.z
            let len = hypot(dx, dz)
            let ribbon = SCNPlane(width: CGFloat(len), height: 0.11)
            ribbon.materials = [tapeMat]
            let rn = SCNNode(geometry: ribbon)
            rn.position = SCNVector3((a.x + b.x) * 0.5, 1.02, (a.z + b.z) * 0.5)
            rn.eulerAngles = SCNVector3(0, -atan2(dz, dx), 0)
            root.addChildNode(rn)
        }

        // Yellow folded A-frame forensic evidence markers "01", "02", "03" on wet pavement!
        let markerOffsets: [(Float, Float, String, Float)] = [
            (0.95, 0.65, "01", 0.35),
            (1.35, 0.20, "02", -0.20),
            (-0.85, 0.95, "03", 0.50)
        ]
        for (mx, mz, num, yaw) in markerOffsets {
            let tent = SCNNode()
            let img = RedhookMaterials.evidenceMarkerTexture(number: num)
            let mMat = SCNMaterial()
            mMat.lightingModel = .physicallyBased
            mMat.diffuse.contents = img
            mMat.emission.contents = img
            mMat.emission.intensity = 0.18
            mMat.roughness.contents = 0.42
            mMat.isDoubleSided = true

            for side in [-1.0 as Float, 1.0 as Float] {
                let face = SCNPlane(width: 0.17, height: 0.19)
                face.materials = [mMat]
                let fn = SCNNode(geometry: face)
                fn.position = SCNVector3(0, 0.085, side * 0.042)
                fn.eulerAngles = SCNVector3(side * -0.34, side < 0 ? Float.pi : 0, 0)
                tent.addChildNode(fn)
            }
            tent.position = SCNVector3(mx, 0.19, mz)
            tent.eulerAngles = SCNVector3(0, yaw, 0)
            root.addChildNode(tent)
        }

        return root
    }

    // MARK: - Detailed Contoured 3D Vehicles (Crown-Vic Cruiser + Grounded Sedans + Headlight Cones!)

    static func createVehicleNode(colorHex: UInt32, isPolice: Bool) -> SCNNode {
        let car = SCNNode()

        // Lower chassis body with glossy rain-wet automotive clearcoat
        let bodyMat = SCNMaterial()
        bodyMat.lightingModel = .physicallyBased
        bodyMat.diffuse.contents = HydeTheme.uiColor(isPolice ? 0x162236 : colorHex)
        bodyMat.roughness.contents = 0.14
        bodyMat.metalness.contents = 0.62

        let lower = SCNBox(width: 1.94, height: 0.62, length: 4.48, chamferRadius: 0.14)
        lower.materials = [bodyMat]
        let ln = SCNNode(geometry: lower); ln.position = SCNVector3(0, 0.58, 0); car.addChildNode(ln)

        // Chrome front & rear bumpers + radiator grille + police pushbar
        let chromeMat = SCNMaterial()
        chromeMat.lightingModel = .physicallyBased
        chromeMat.diffuse.contents = HydeTheme.uiColor(0x9BA6AD)
        chromeMat.metalness.contents = 0.88
        chromeMat.roughness.contents = 0.18

        let fBumper = SCNBox(width: 1.98, height: 0.18, length: 0.18, chamferRadius: 0.04); fBumper.materials = [chromeMat]
        let fbn = SCNNode(geometry: fBumper); fbn.position = SCNVector3(0, 0.36, 2.26); car.addChildNode(fbn)
        let rBumper = SCNBox(width: 1.98, height: 0.18, length: 0.16, chamferRadius: 0.04); rBumper.materials = [chromeMat]
        let rbn = SCNNode(geometry: rBumper); rbn.position = SCNVector3(0, 0.36, -2.26); car.addChildNode(rbn)

        let grille = SCNBox(width: 0.88, height: 0.24, length: 0.08, chamferRadius: 0.02)
        grille.firstMaterial?.lightingModel = .physicallyBased
        grille.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x111518)
        grille.firstMaterial?.metalness.contents = 0.72
        let grn = SCNNode(geometry: grille); grn.position = SCNVector3(0, 0.62, 2.24); car.addChildNode(grn)

        if isPolice {
            // Heavy black steel front pushbar + painted white/navy ASHGROVE PD side doors
            let pushMat = SCNMaterial(); pushMat.lightingModel = .physicallyBased
            pushMat.diffuse.contents = HydeTheme.uiColor(0x14181C); pushMat.metalness.contents = 0.78
            for px in [-0.34 as Float, 0.34 as Float] {
                let upright = SCNBox(width: 0.08, height: 0.56, length: 0.14, chamferRadius: 0.02); upright.materials = [pushMat]
                let un = SCNNode(geometry: upright); un.position = SCNVector3(px, 0.58, 2.34); car.addChildNode(un)
            }
            let cross = SCNBox(width: 0.78, height: 0.08, length: 0.10, chamferRadius: 0.02); cross.materials = [pushMat]
            let crn = SCNNode(geometry: cross); crn.position = SCNVector3(0, 0.66, 2.36); car.addChildNode(crn)

            let doorMat = SCNMaterial(); doorMat.lightingModel = .physicallyBased
            doorMat.diffuse.contents = RedhookMaterials.policeSideDecal; doorMat.roughness.contents = 0.20
            for sx in [-0.985 as Float, 0.985 as Float] {
                let panel = SCNPlane(width: 1.75, height: 0.48)
                panel.materials = [doorMat]
                let pn = SCNNode(geometry: panel)
                pn.position = SCNVector3(sx, 0.58, -0.05)
                pn.eulerAngles = SCNVector3(0, sx < 0 ? -Float.pi * 0.5 : Float.pi * 0.5, 0)
                car.addChildNode(pn)
            }
        }

        // Contoured Cabin Greenhouse + glossy dark tinted glass + side mirrors
        let cabinRoof = SCNBox(width: 1.62, height: 0.12, length: 2.02, chamferRadius: 0.05)
        cabinRoof.firstMaterial?.lightingModel = .physicallyBased
        cabinRoof.firstMaterial?.diffuse.contents = HydeTheme.uiColor(isPolice ? 0xD8D4C8 : colorHex)
        cabinRoof.firstMaterial?.roughness.contents = 0.16
        cabinRoof.firstMaterial?.metalness.contents = 0.52
        let crfn = SCNNode(geometry: cabinRoof); crfn.position = SCNVector3(0, 1.40, -0.22); car.addChildNode(crfn)

        let glassMat = SCNMaterial()
        glassMat.lightingModel = .physicallyBased
        glassMat.diffuse.contents = HydeTheme.uiColor(0x0E161E)
        glassMat.roughness.contents = 0.04
        glassMat.metalness.contents = 0.55

        let glassCore = SCNBox(width: 1.60, height: 0.48, length: 2.18, chamferRadius: 0.08)
        glassCore.materials = [glassMat]
        let gcn = SCNNode(geometry: glassCore); gcn.position = SCNVector3(0, 1.12, -0.20); car.addChildNode(gcn)

        // Sloped front windshield + rear window panes (fitted flush inside cabin contour!)
        let fWind = SCNBox(width: 1.50, height: 0.04, length: 0.54, chamferRadius: 0.01); fWind.materials = [glassMat]
        let fwn = SCNNode(geometry: fWind); fwn.position = SCNVector3(0, 1.14, 0.94); fwn.eulerAngles.x = 0.76; car.addChildNode(fwn)
        let rWind = SCNBox(width: 1.50, height: 0.04, length: 0.52, chamferRadius: 0.01); rWind.materials = [glassMat]
        let rwn = SCNNode(geometry: rWind); rwn.position = SCNVector3(0, 1.14, -1.34); rwn.eulerAngles.x = -0.72; car.addChildNode(rwn)

        // 4 rubber tires + recessed silver alloy hubcaps
        let tireGeom = SCNCylinder(radius: 0.35, height: 0.26)
        tireGeom.firstMaterial?.lightingModel = .physicallyBased
        tireGeom.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x111417)
        tireGeom.firstMaterial?.roughness.contents = 0.85
        let rimGeom = SCNCylinder(radius: 0.20, height: 0.275)
        rimGeom.materials = [chromeMat]
        for (wx, wz) in [(-0.92 as Float, 1.36 as Float), (0.92, 1.36), (-0.92, -1.36), (0.92, -1.36)] {
            let wn = SCNNode(geometry: tireGeom)
            wn.position = SCNVector3(wx, 0.35, wz)
            wn.eulerAngles = SCNVector3(0, 0, Float.pi * 0.5)
            let rmn = SCNNode(geometry: rimGeom)
            wn.addChildNode(rmn)
            car.addChildNode(wn)
        }

        // Warm headlights + soft ground headlight glow pool + arterial red brake lights!
        let hlPoolMat = SCNMaterial()
        hlPoolMat.lightingModel = .constant
        hlPoolMat.diffuse.contents = RedhookMaterials.softGlowHalo
        hlPoolMat.multiply.contents = HydeTheme.uiColor(0xF5E7C4)
        hlPoolMat.blendMode = .add
        hlPoolMat.writesToDepthBuffer = false

        let hlPool = SCNPlane(width: 3.4, height: 7.2)
        hlPool.materials = [hlPoolMat]
        let hlpn = SCNNode(geometry: hlPool)
        hlpn.position = SCNVector3(0, 0.05, 5.8)
        hlpn.eulerAngles = SCNVector3(-Float.pi * 0.5, 0, 0)
        hlpn.opacity = 0.34
        car.addChildNode(hlpn)

        for hx in [-0.66 as Float, 0.66 as Float] {
            let hl = SCNBox(width: 0.34, height: 0.15, length: 0.08, chamferRadius: 0.02)
            hl.firstMaterial?.emission.contents = HydeTheme.uiColor(0xF7EAD0)
            let hln = SCNNode(geometry: hl); hln.position = SCNVector3(hx, 0.64, 2.25); car.addChildNode(hln)

            let tl = SCNBox(width: 0.36, height: 0.14, length: 0.08, chamferRadius: 0.02)
            tl.firstMaterial?.emission.contents = HydeTheme.uiColor(0xC81E1E)
            let tln = SCNNode(geometry: tl); tln.position = SCNVector3(hx, 0.64, -2.25); car.addChildNode(tln)
        }

        if isPolice {
            let barBase = SCNBox(width: 1.24, height: 0.06, length: 0.28, chamferRadius: 0.02)
            barBase.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x161A1E)
            let bbn = SCNNode(geometry: barBase); bbn.position = SCNVector3(0, 1.48, -0.10); car.addChildNode(bbn)

            let barRed = SCNBox(width: 0.56, height: 0.15, length: 0.24, chamferRadius: 0.03)
            barRed.firstMaterial?.emission.contents = HydeTheme.uiColor(0xE82424)
            let br = SCNNode(geometry: barRed); br.name = "lightRed"; br.position = SCNVector3(-0.31, 1.56, -0.10)

            let barBlue = SCNBox(width: 0.56, height: 0.15, length: 0.24, chamferRadius: 0.03)
            barBlue.firstMaterial?.emission.contents = HydeTheme.uiColor(0x3688FF)
            let bb = SCNNode(geometry: barBlue); bb.name = "lightBlue"; bb.position = SCNVector3(0.31, 1.56, -0.10)
            car.addChildNode(br); car.addChildNode(bb)

            // Real flashing police beacon omni light casting red/blue bounce onto wet asphalt!
            let sirenLight = SCNLight()
            sirenLight.type = .omni
            sirenLight.color = HydeTheme.uiColor(0x3688FF)
            sirenLight.intensity = 0
            sirenLight.attenuationStartDistance = 1
            sirenLight.attenuationEndDistance = 14
            let sln = SCNNode(); sln.name = "sirenOmni"; sln.light = sirenLight
            sln.position = SCNVector3(0, 2.0, -0.10)
            car.addChildNode(sln)
        }

        return car
    }

    // MARK: - Tailored Articulated Humanoid Characters + Rain Umbrellas + UV Forensic Torch

    static func buildCharacterRig(into root: SCNNode, coatColor: UIColor, outfitRaw: Int, isPolice: Bool, isPlayer: Bool)
        -> CharacterRigHandles
    {
        let coatMat = SCNMaterial()
        coatMat.lightingModel = .physicallyBased
        coatMat.diffuse.contents = coatColor
        coatMat.normal.contents = RedhookMaterials.fabricNormal
        coatMat.normal.intensity = 0.24
        coatMat.normal.wrapS = .repeat; coatMat.normal.wrapT = .repeat
        coatMat.normal.contentsTransform = SCNMatrix4MakeScale(3, 3, 1)
        // Subtle rain-damp leather/wool sheen
        coatMat.roughness.contents = isPlayer ? 0.42 : 0.62
        coatMat.metalness.contents = 0.06

        // Tailored upper torso + smoothly blended shoulders
        let torso = SCNBox(width: 0.45, height: 0.66, length: 0.23, chamferRadius: 0.09)
        torso.materials = [coatMat]
        let torsoNode = SCNNode(geometry: torso)
        torsoNode.name = "torso"
        torsoNode.position = SCNVector3(0, 1.18, 0)
        root.addChildNode(torsoNode)

        let shoulders = SCNCapsule(capRadius: 0.102, height: 0.48)
        shoulders.materials = [coatMat]
        let shNode = SCNNode(geometry: shoulders)
        shNode.position = SCNVector3(0, 0.24, 0)
        shNode.eulerAngles.z = Float.pi * 0.5
        torsoNode.addChildNode(shNode)

        // Upturned wet trench coat collar + flared hem + leather belt
        let coatCollar = SCNCylinder(radius: 0.135, height: 0.11)
        coatCollar.materials = [coatMat]
        let ccNode = SCNNode(geometry: coatCollar); ccNode.position = SCNVector3(0, 0.34, -0.02)
        torsoNode.addChildNode(ccNode)

        let skirt = SCNBox(width: 0.47, height: 0.40, length: 0.26, chamferRadius: 0.06)
        skirt.materials = [coatMat]
        let skirtNode = SCNNode(geometry: skirt); skirtNode.position = SCNVector3(0, -0.36, 0)
        torsoNode.addChildNode(skirtNode)

        let belt = SCNBox(width: 0.48, height: 0.06, length: 0.27, chamferRadius: 0.01)
        belt.firstMaterial?.lightingModel = .physicallyBased
        belt.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x13161A)
        belt.firstMaterial?.roughness.contents = 0.35
        let beltNode = SCNNode(geometry: belt); beltNode.position = SCNVector3(0, -0.17, 0)
        torsoNode.addChildNode(beltNode)

        // Front-only shirt & tie (strictly on +Z chest face so back never bleeds through!)
        let collar = SCNBox(width: 0.12, height: 0.20, length: 0.025, chamferRadius: 0.01)
        collar.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0xD9D2C3)
        let collarNode = SCNNode(geometry: collar); collarNode.position = SCNVector3(0, 0.22, 0.116)
        torsoNode.addChildNode(collarNode)

        let tie = SCNBox(width: 0.04, height: 0.24, length: 0.02, chamferRadius: 0.005)
        tie.firstMaterial?.diffuse.contents = HydeTheme.uiColor(isPlayer ? 0x8F1A1A : 0x1A2128)
        let tieNode = SCNNode(geometry: tie); tieNode.position = SCNVector3(0, 0.13, 0.130)
        torsoNode.addChildNode(tieNode)

        // Neck + Proportioned Head + Hair / Headwear
        let skinMat = SCNMaterial()
        skinMat.lightingModel = .physicallyBased
        skinMat.diffuse.contents = HydeTheme.uiColor(0xC4A78E)
        skinMat.roughness.contents = 0.68

        let neck = SCNCylinder(radius: 0.062, height: 0.12); neck.materials = [skinMat]
        let neckNode = SCNNode(geometry: neck); neckNode.position = SCNVector3(0, 1.56, 0); root.addChildNode(neckNode)

        let head = SCNSphere(radius: 0.142); head.materials = [skinMat]
        let headNode = SCNNode(geometry: head)
        headNode.position = SCNVector3(0, 1.72, 0)
        headNode.scale = SCNVector3(0.92, 1.06, 0.98)
        root.addChildNode(headNode)

        if isPolice || outfitRaw == 5 {
            let crown = SCNCylinder(radius: 0.158, height: 0.10)
            crown.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x162238)
            let cn = SCNNode(geometry: crown); cn.position = SCNVector3(0, 1.84, 0); root.addChildNode(cn)
            let badge = SCNBox(width: 0.04, height: 0.04, length: 0.02, chamferRadius: 0.005)
            badge.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0xD9AC26); badge.firstMaterial?.metalness.contents = 0.85
            let bgn = SCNNode(geometry: badge); bgn.position = SCNVector3(0, 1.84, 0.155); root.addChildNode(bgn)
            let visor = SCNBox(width: 0.24, height: 0.03, length: 0.14, chamferRadius: 0.01)
            visor.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x0D1116)
            let vn = SCNNode(geometry: visor); vn.position = SCNVector3(0, 1.79, 0.13); root.addChildNode(vn)
        } else if outfitRaw == 3 {
            let hat = SCNSphere(radius: 0.168)
            hat.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0xD99622); hat.firstMaterial?.roughness.contents = 0.32
            let hn = SCNNode(geometry: hat); hn.position = SCNVector3(0, 1.79, 0); hn.scale = SCNVector3(1.05, 0.72, 1.10)
            root.addChildNode(hn)
        } else if outfitRaw == 6 {
            let hood = SCNSphere(radius: 0.178)
            hood.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x13181D)
            let hn = SCNNode(geometry: hood); hn.position = SCNVector3(0, 1.75, -0.02); hn.scale = SCNVector3(1.04, 1.02, 1.08)
            root.addChildNode(hn)
        } else {
            let hair = SCNSphere(radius: 0.150)
            hair.firstMaterial?.lightingModel = .physicallyBased
            hair.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x1D1815)
            hair.firstMaterial?.roughness.contents = 0.65
            let hn = SCNNode(geometry: hair); hn.position = SCNVector3(0, 1.77, -0.025); hn.scale = SCNVector3(0.98, 0.82, 1.05)
            root.addChildNode(hn)
        }

        // Articulated Arms (pivoted cleanly near shoulder!) + skin hands
        let lArmPivot = SCNNode(); lArmPivot.name = "lArm"; lArmPivot.position = SCNVector3(-0.30, 1.40, 0); root.addChildNode(lArmPivot)
        let rArmPivot = SCNNode(); rArmPivot.name = "rArm"; rArmPivot.position = SCNVector3( 0.30, 1.40, 0); root.addChildNode(rArmPivot)

        let armGeom = SCNCapsule(capRadius: 0.064, height: 0.62); armGeom.materials = [coatMat]
        let handGeom = SCNSphere(radius: 0.055); handGeom.materials = [skinMat]
        for pivot in [lArmPivot, rArmPivot] {
            let sleeve = SCNNode(geometry: armGeom); sleeve.position = SCNVector3(0, -0.27, 0); pivot.addChildNode(sleeve)
            let hand = SCNNode(geometry: handGeom); hand.position = SCNVector3(0, -0.58, 0.01); pivot.addChildNode(hand)
        }

        // Articulated Legs (pivoted cleanly at hip!) + dress shoes
        let lLegPivot = SCNNode(); lLegPivot.name = "lLeg"; lLegPivot.position = SCNVector3(-0.12, 0.78, 0); root.addChildNode(lLegPivot)
        let rLegPivot = SCNNode(); rLegPivot.name = "rLeg"; rLegPivot.position = SCNVector3( 0.12, 0.78, 0); root.addChildNode(rLegPivot)

        let legGeom = SCNCapsule(capRadius: 0.086, height: 0.78)
        legGeom.firstMaterial?.lightingModel = .physicallyBased
        legGeom.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x161B20)
        legGeom.firstMaterial?.roughness.contents = 0.75
        let shoeGeom = SCNBox(width: 0.14, height: 0.09, length: 0.26, chamferRadius: 0.03)
        shoeGeom.firstMaterial?.lightingModel = .physicallyBased
        shoeGeom.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x0D1013)
        shoeGeom.firstMaterial?.roughness.contents = 0.30
        for pivot in [lLegPivot, rLegPivot] {
            let leg = SCNNode(geometry: legGeom); leg.position = SCNVector3(0, -0.37, 0); pivot.addChildNode(leg)
            let shoe = SCNNode(geometry: shoeGeom); shoe.position = SCNVector3(0, -0.73, 0.05); pivot.addChildNode(shoe)
        }

        // Concealed weapon attachment on right hand
        let blade = SCNBox(width: 0.028, height: 0.035, length: 0.34, chamferRadius: 0.005)
        blade.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0xC9D3CF)
        blade.firstMaterial?.metalness.contents = 0.90; blade.firstMaterial?.roughness.contents = 0.14
        let weaponNode = SCNNode(geometry: blade)
        weaponNode.position = SCNVector3(0, -0.56, 0.16)
        weaponNode.isHidden = true
        rArmPivot.addChildNode(weaponNode)

        // Detective UV Forensic Torch + Volumetric Purple-Blue UV Beam Cone!
        let torchNode = SCNNode()
        let torchBody = SCNCylinder(radius: 0.028, height: 0.22)
        torchBody.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x181D21); torchBody.firstMaterial?.metalness.contents = 0.8
        let tbn = SCNNode(geometry: torchBody); tbn.eulerAngles.x = Float.pi * 0.5; torchNode.addChildNode(tbn)
        let lens = SCNSphere(radius: 0.03); lens.firstMaterial?.emission.contents = HydeTheme.uiColor(0x7B9CFF)
        let tln = SCNNode(geometry: lens); tln.position = SCNVector3(0, 0, 0.11); torchNode.addChildNode(tln)
        torchNode.position = SCNVector3(0, -0.55, 0.10)
        torchNode.isHidden = true
        rArmPivot.addChildNode(torchNode)

        let uvConeGeom = SCNCone(topRadius: 0.04, bottomRadius: 1.15, height: 3.4)
        let uvMat = SCNMaterial()
        uvMat.lightingModel = .constant
        uvMat.diffuse.contents = RedhookMaterials.lightBeamGradient
        uvMat.multiply.contents = HydeTheme.uiColor(0x6E9EFF)
        uvMat.blendMode = .add
        uvMat.writesToDepthBuffer = false
        uvMat.isDoubleSided = true
        uvConeGeom.materials = [uvMat]
        let uvConeNode = SCNNode(geometry: uvConeGeom)
        uvConeNode.position = SCNVector3(0, -0.15, 1.8)
        uvConeNode.eulerAngles.x = -Float.pi * 0.44
        uvConeNode.opacity = 0.45
        uvConeNode.isHidden = true
        torchNode.addChildNode(uvConeNode)

        // Grounded dark rain umbrella (for rainy-night pedestrians!)
        let umbrellaRoot = SCNNode()
        umbrellaRoot.name = "umbrella"
        let shaft = SCNCylinder(radius: 0.012, height: 0.92)
        shaft.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x1A1E22)
        let shf = SCNNode(geometry: shaft); shf.position = SCNVector3(0, 0.42, 0.04); umbrellaRoot.addChildNode(shf)
        let canopy = SCNCone(topRadius: 0.02, bottomRadius: 0.58, height: 0.24)
        canopy.firstMaterial?.lightingModel = .physicallyBased
        canopy.firstMaterial?.diffuse.contents = HydeTheme.uiColor(0x141A20)
        canopy.firstMaterial?.roughness.contents = 0.24
        let cnp = SCNNode(geometry: canopy); cnp.position = SCNVector3(0, 0.86, 0.04); umbrellaRoot.addChildNode(cnp)
        umbrellaRoot.position = SCNVector3(0, -0.50, 0.08)
        umbrellaRoot.isHidden = true
        lArmPivot.addChildNode(umbrellaRoot)

        return CharacterRigHandles(
            torso: torsoNode,
            lArm: lArmPivot,
            rArm: rArmPivot,
            lLeg: lLegPivot,
            rLeg: rLegPivot,
            weapon: weaponNode,
            umbrella: umbrellaRoot,
            uvTorch: torchNode,
            uvCone: uvConeNode
        )
    }
}
