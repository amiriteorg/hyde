import Foundation
import SceneKit
import UIKit
import CoreGraphics

/// Complete procedural PBR texture, normal map, IBL environment map, and Metal shader
/// library for Hyde: Redhook. Grounded GTA V / Hitman 47 coastal-noir aesthetic
/// (strictly zero neon / zero cyberpunk).
enum RedhookMaterials {

    struct PBRSet {
        let diffuse: UIImage
        let normal: UIImage
        let roughness: UIImage
        let emission: UIImage?
    }

    // MARK: - Cached Shared Assets (generated once per launch)

    static let nightIBL: UIImage = makeHarbourIBL(isNight: true)
    static let dayIBL: UIImage = makeHarbourIBL(isNight: false)
    static let nightSkyGradient: UIImage = makeSkyGradient(isNight: true)
    static let daySkyGradient: UIImage = makeSkyGradient(isNight: false)

    static let wetAsphalt: PBRSet = makeWetAsphaltSet()
    static let wetCobblestone: PBRSet = makeCobblestoneSet()
    static let wetSidewalk: PBRSet = makeSidewalkSet()
    static let pierPlanks: PBRSet = makePierPlanksSet()
    static let subwayTile: PBRSet = makeSubwayTileSet()
    static let fabricNormal: UIImage = normalFromHeight(makeFabricHeight(size: 128), strength: 0.75)

    static let brownstoneMain: PBRSet = makeFacadeSet(baseHex: 0x5A392C, mortarHex: 0x261B17, trimHex: 0x4E443C, windowHex: 0xE29B3B, cols: 4, rows: 5, litRatio: 3, seed: 11)
    static let brownstoneDark: PBRSet = makeFacadeSet(baseHex: 0x492F26, mortarHex: 0x1E1613, trimHex: 0x3D352F, windowHex: 0xD98E2B, cols: 4, rows: 6, litRatio: 2, seed: 23)
    static let collegeStone: PBRSet   = makeFacadeSet(baseHex: 0x363F47, mortarHex: 0x1C2228, trimHex: 0x5E676E, windowHex: 0xE8A846, cols: 5, rows: 4, litRatio: 3, seed: 37)
    static let officeTower: PBRSet    = makeFacadeSet(baseHex: 0x24313B, mortarHex: 0x151D24, trimHex: 0x42505C, windowHex: 0xC8D3CF, cols: 6, rows: 10, litRatio: 3, seed: 53)
    static let precinctBrick: PBRSet  = makeFacadeSet(baseHex: 0x3D464D, mortarHex: 0x20272C, trimHex: 0x5C676E, windowHex: 0xC9D5D2, cols: 5, rows: 3, litRatio: 4, seed: 71)
    static let dinerFacade: PBRSet    = makeDinerStorefrontSet()
    static let waterNormal: UIImage   = normalFromHeight(makeWaterRippleHeight(size: 256), strength: 1.8)

    static let softGlowHalo: UIImage = makeRadialGlow(innerAlpha: 0.72, midAlpha: 0.24)
    static let lightBeamGradient: UIImage = makeLightBeamGradient()
    static let steamPuff: UIImage = makeSteamPuffTexture()
    static let rainStreak: UIImage = makeRainStreakTexture()
    static let crimeTapeBanner: UIImage = makeCrimeSceneTapeTexture()
    static let policeSideDecal: UIImage = makePoliceDoorDecal()

    /// Validated native PBR only (zero invalid Metal shader modifiers — reflections driven by nightIBL + roughness + animated normal maps).
    static let wetRoadShaderModifiers: [SCNShaderModifierEntryPoint: String]? = nil
    static let riverWaterShaderModifiers: [SCNShaderModifierEntryPoint: String]? = nil

    // MARK: - Material Builders

    static func material(from set: PBRSet, repeatX: Float = 1, repeatY: Float = 1,
                         metalness: CGFloat = 0.06, emissionIntensity: CGFloat = 1.0,
                         normalIntensity: CGFloat = 1.0) -> SCNMaterial {
        let mat = SCNMaterial()
        mat.lightingModel = .physicallyBased
        mat.diffuse.contents = set.diffuse
        mat.normal.contents = set.normal
        mat.normal.intensity = normalIntensity
        mat.roughness.contents = set.roughness
        mat.metalness.contents = metalness
        if let em = set.emission {
            mat.emission.contents = em
            mat.emission.intensity = emissionIntensity
        }
        if repeatX != 1 || repeatY != 1 {
            let xform = SCNMatrix4MakeScale(repeatX, repeatY, 1)
            for prop in [mat.diffuse, mat.normal, mat.roughness, mat.emission] {
                prop.wrapS = .repeat
                prop.wrapT = .repeat
                prop.contentsTransform = xform
            }
        }
        return mat
    }

    // MARK: - Height -> Sobel Normal Map Generator (Pure CoreGraphics)

    static func normalFromHeight(_ heightImg: UIImage, strength: Float = 3.0) -> UIImage {
        guard let cg = heightImg.cgImage else { return heightImg }
        // Fast 256px max normal derivation (~4x faster startup while keeping crisp PBR lighting relief!)
        let w = min(256, cg.width)
        let h = min(256, cg.height)
        var gray = [UInt8](repeating: 128, count: w * h)
        let colorSpace = CGColorSpaceCreateDeviceGray()
        guard let ctx = CGContext(data: &gray, width: w, height: h, bitsPerComponent: 8,
                                  bytesPerRow: w, space: colorSpace, bitmapInfo: 0) else { return heightImg }
        ctx.interpolationQuality = .low
        ctx.draw(cg, in: CGRect(x: 0, y: 0, width: w, height: h))

        var rgba = [UInt8](repeating: 255, count: w * h * 4)
        let inv255: Float = 1.0 / 255.0
        gray.withUnsafeBufferPointer { gBuf in
            rgba.withUnsafeMutableBufferPointer { oBuf in
                for y in 0..<h {
                    let ym = (y == 0 ? h - 1 : y - 1) * w
                    let y0 = y * w
                    let yp = (y == h - 1 ? 0 : y + 1) * w
                    for x in 0..<w {
                        let xm = (x == 0 ? w - 1 : x - 1)
                        let xp = (x == w - 1 ? 0 : x + 1)
                        let tl = Float(gBuf[ym + xm]) * inv255
                        let t  = Float(gBuf[ym + x])  * inv255
                        let tr = Float(gBuf[ym + xp]) * inv255
                        let l  = Float(gBuf[y0 + xm]) * inv255
                        let r  = Float(gBuf[y0 + xp]) * inv255
                        let bl = Float(gBuf[yp + xm]) * inv255
                        let b  = Float(gBuf[yp + x])  * inv255
                        let br = Float(gBuf[yp + xp]) * inv255

                        let dx = (tr + 2.0 * r + br) - (tl + 2.0 * l + bl)
                        let dy = (bl + 2.0 * b + br) - (tl + 2.0 * t + tr)

                        var nx = -dx * strength
                        var ny = -dy * strength
                        var nz: Float = 1.0
                        let invLen = 1.0 / max(0.0001, sqrt(nx * nx + ny * ny + nz * nz))
                        nx *= invLen; ny *= invLen; nz *= invLen

                        let idx = (y0 + x) * 4
                        oBuf[idx]     = UInt8(max(0, min(255, Int((nx * 0.5 + 0.5) * 255.0))))
                        oBuf[idx + 1] = UInt8(max(0, min(255, Int((ny * 0.5 + 0.5) * 255.0))))
                        oBuf[idx + 2] = UInt8(max(0, min(255, Int((nz * 0.5 + 0.5) * 255.0))))
                        oBuf[idx + 3] = 255
                    }
                }
            }
        }

        let rgbSpace = CGColorSpaceCreateDeviceRGB()
        let outCtx = CGContext(data: &rgba, width: w, height: h, bitsPerComponent: 8,
                               bytesPerRow: w * 4, space: rgbSpace,
                               bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
        return UIImage(cgImage: outCtx.makeImage()!)
    }

    private static func makeWaterRippleHeight(size: Int) -> UIImage {
        let s = CGSize(width: size, height: size)
        return UIGraphicsImageRenderer(size: s).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.5, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: s))
            for i in 0..<180 {
                let x = CGFloat((i * 73 + 17) % size)
                let y = CGFloat((i * 41 + 29) % size)
                let w = CGFloat(18 + (i % 34))
                let h = CGFloat(3 + (i % 5))
                UIColor(white: i % 2 == 0 ? 0.68 : 0.34, alpha: 0.45).setFill()
                cg.fillEllipse(in: CGRect(x: x, y: y, width: w, height: h))
            }
        }
    }

    /// Soft fading gradient for volumetric streetlamp & UV beams (zero hard triangle edges!).
    private static func makeLightBeamGradient() -> UIImage {
        let size = CGSize(width: 64, height: 128)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            let grad = CGGradient(
                colorsSpace: CGColorSpaceCreateDeviceRGB(),
                colors: [UIColor(white: 1.0, alpha: 0.45).cgColor,
                         UIColor(white: 1.0, alpha: 0.14).cgColor,
                         UIColor(white: 1.0, alpha: 0.0).cgColor] as CFArray,
                locations: [0.0, 0.45, 1.0]
            )!
            cg.drawLinearGradient(grad, start: CGPoint(x: 32, y: 0), end: CGPoint(x: 32, y: 128), options: [])
        }
    }

    // MARK: - Equirectangular PBR Lighting Environment (IBL) & Atmospheric Skybox

    private static func makeHarbourIBL(isNight: Bool) -> UIImage {
        let size = CGSize(width: 512, height: 256)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            let skyColors: [CGColor] = isNight
                ? [HydeTheme.uiColor(0x0B151F).cgColor,
                   HydeTheme.uiColor(0x182938).cgColor,
                   HydeTheme.uiColor(0x2B3B45).cgColor,
                   HydeTheme.uiColor(0x161D22).cgColor,
                   HydeTheme.uiColor(0x0B1014).cgColor]
                : [HydeTheme.uiColor(0x2E4354).cgColor,
                   HydeTheme.uiColor(0x526A7B).cgColor,
                   HydeTheme.uiColor(0x7B8C96).cgColor,
                   HydeTheme.uiColor(0x2B3640).cgColor,
                   HydeTheme.uiColor(0x171F26).cgColor]
            let grad = CGGradient(colorsSpace: CGColorSpaceCreateDeviceRGB(),
                                  colors: skyColors as CFArray,
                                  locations: [0.0, 0.34, 0.50, 0.62, 1.0])!
            cg.drawLinearGradient(grad, start: .zero, end: CGPoint(x: 0, y: 256), options: [])

            // Soft cloudy overcast mist bands near horizon
            for i in 0..<14 {
                let cx = CGFloat((i * 73 + 21) % 512)
                let cy = CGFloat(68 + (i * 19) % 52)
                let col = isNight ? UIColor(red: 0.22, green: 0.30, blue: 0.36, alpha: 0.16)
                                  : UIColor(red: 0.68, green: 0.75, blue: 0.80, alpha: 0.24)
                col.setFill()
                cg.fillEllipse(in: CGRect(x: cx - 55, y: cy - 16, width: 110, height: 32))
            }

            // Warm sodium city-horizon bounce spots (gives wet asphalt & cars warm golden specular highlights!)
            let lampCount = isNight ? 18 : 8
            for i in 0..<lampCount {
                let lx = CGFloat(i) * (512.0 / CGFloat(lampCount)) + 12
                let ly: CGFloat = 122 + CGFloat((i % 3) * 5)
                let r: CGFloat = isNight ? 28 : 18
                let lampGrad = CGGradient(
                    colorsSpace: CGColorSpaceCreateDeviceRGB(),
                    colors: [HydeTheme.uiColor(0xF5B34A, alpha: isNight ? 0.85 : 0.35).cgColor,
                             HydeTheme.uiColor(0xD98E2B, alpha: isNight ? 0.30 : 0.10).cgColor,
                             UIColor.clear.cgColor] as CFArray,
                    locations: [0.0, 0.45, 1.0]
                )!
                cg.drawRadialGradient(lampGrad, startCenter: CGPoint(x: lx, y: ly), startRadius: 1,
                                      endCenter: CGPoint(x: lx, y: ly), endRadius: r, options: [])
            }

            // Cool overcast moon / cloud break high in sky
            let moonGrad = CGGradient(
                colorsSpace: CGColorSpaceCreateDeviceRGB(),
                colors: [HydeTheme.uiColor(isNight ? 0xB8CDE0 : 0xE6EEF5, alpha: isNight ? 0.55 : 0.72).cgColor,
                         UIColor.clear.cgColor] as CFArray,
                locations: [0.0, 1.0]
            )!
            cg.drawRadialGradient(moonGrad, startCenter: CGPoint(x: 340, y: 54), startRadius: 2,
                                  endCenter: CGPoint(x: 340, y: 54), endRadius: 68, options: [])
        }
    }

    private static func makeSkyGradient(isNight: Bool) -> UIImage {
        let size = CGSize(width: 256, height: 256)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            let cols: [CGColor] = isNight
                ? [HydeTheme.uiColor(0x09131C).cgColor,
                   HydeTheme.uiColor(0x162430).cgColor,
                   HydeTheme.uiColor(0x283640).cgColor]
                : [HydeTheme.uiColor(0x364A5B).cgColor,
                   HydeTheme.uiColor(0x556B79).cgColor,
                   HydeTheme.uiColor(0x768892).cgColor]
            let grad = CGGradient(colorsSpace: CGColorSpaceCreateDeviceRGB(),
                                  colors: cols as CFArray,
                                  locations: [0.0, 0.58, 1.0])!
            cg.drawLinearGradient(grad, start: .zero, end: CGPoint(x: 0, y: 256), options: [])
        }
    }

    // MARK: - Wet Asphalt PBR Set

    private static func makeWetAsphaltSet() -> PBRSet {
        let size = CGSize(width: 512, height: 512)
        let puddles: [CGRect] = [
            CGRect(x: 34, y: 62, width: 148, height: 84),
            CGRect(x: 288, y: 224, width: 174, height: 108),
            CGRect(x: 112, y: 356, width: 152, height: 82),
            CGRect(x: 320, y: 38, width: 118, height: 64),
            CGRect(x: 40, y: 230, width: 102, height: 68)
        ]

        let diffuse = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(0x181E23).setFill()
            cg.fill(CGRect(origin: .zero, size: size))

            // Fine mineral aggregate speckle & worn tire-track polishing
            for i in 0..<2400 {
                let x = CGFloat((i * 197 + 13) % 512)
                let y = CGFloat((i * 353 + 29) % 512)
                let w = CGFloat(1 + (i % 4))
                let shade = (i % 3 == 0) ? UIColor(white: 0.05, alpha: 0.42) : UIColor(white: 0.27, alpha: 0.14)
                shade.setFill()
                cg.fill(CGRect(x: x, y: y, width: w, height: w))
            }

            // Darker wheel-track lanes
            UIColor(white: 0.03, alpha: 0.26).setFill()
            cg.fill(CGRect(x: 108, y: 0, width: 58, height: 512))
            cg.fill(CGRect(x: 344, y: 0, width: 58, height: 512))

            // Tar-sealed hairline asphalt cracks
            UIColor(white: 0.02, alpha: 0.65).setStroke()
            cg.setLineWidth(2.2)
            cg.move(to: CGPoint(x: 68, y: 0))
            cg.addLine(to: CGPoint(x: 92, y: 144))
            cg.addLine(to: CGPoint(x: 78, y: 295))
            cg.addLine(to: CGPoint(x: 115, y: 512))
            cg.move(to: CGPoint(x: 388, y: 0))
            cg.addLine(to: CGPoint(x: 412, y: 185))
            cg.addLine(to: CGPoint(x: 374, y: 390))
            cg.addLine(to: CGPoint(x: 398, y: 512))
            cg.strokePath()

            // Dark mirrored rainwater puddles with soft feathered edges
            for pr in puddles {
                let pGrad = CGGradient(
                    colorsSpace: CGColorSpaceCreateDeviceRGB(),
                    colors: [UIColor(red: 0.05, green: 0.08, blue: 0.11, alpha: 0.68).cgColor,
                             UIColor(red: 0.08, green: 0.12, blue: 0.16, alpha: 0.15).cgColor,
                             UIColor.clear.cgColor] as CFArray,
                    locations: [0.0, 0.72, 1.0]
                )!
                cg.saveGState()
                cg.translateBy(x: pr.midX, y: pr.midY)
                cg.scaleBy(x: pr.width * 0.5, y: pr.height * 0.5)
                cg.drawRadialGradient(pGrad, startCenter: .zero, startRadius: 0, endCenter: .zero, endRadius: 1.0, options: [])
                cg.restoreGState()
            }

            // Weathered muted double-yellow centerline (scuffed & rain-worn)
            HydeTheme.uiColor(0x9E7B2E, alpha: 0.38).setFill()
            cg.fill(CGRect(x: 249, y: 0, width: 5, height: 512))
            cg.fill(CGRect(x: 258, y: 0, width: 5, height: 512))

            // Scattered wet autumn leaves near curb gutter
            for i in 0..<26 {
                let lx = CGFloat((i % 2 == 0) ? (8 + (i * 17) % 44) : (460 + (i * 13) % 44))
                let ly = CGFloat((i * 97 + 19) % 500)
                HydeTheme.uiColor(i % 2 == 0 ? 0x8F4318 : 0x6B3215, alpha: 0.75).setFill()
                cg.fillEllipse(in: CGRect(x: lx, y: ly, width: 8, height: 5))
            }

            // Cast-iron storm drain grate near curb
            HydeTheme.uiColor(0x0B0F12).setFill()
            cg.fill(CGRect(x: 18, y: 204, width: 38, height: 56))
            HydeTheme.uiColor(0x323C44).setFill()
            for gy in stride(from: 208, to: 258, by: 6) {
                cg.fill(CGRect(x: 21, y: gy, width: 32, height: 3))
            }
        }

        let roughness = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            // Damp coarse tarmac (0.56) with glossy wheel tracks (0.30) and mirror puddles (0.04)!
            UIColor(white: 0.56, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            UIColor(white: 0.32, alpha: 1.0).setFill()
            cg.fill(CGRect(x: 108, y: 0, width: 58, height: 512))
            cg.fill(CGRect(x: 344, y: 0, width: 58, height: 512))
            for pr in puddles {
                let pGrad = CGGradient(
                    colorsSpace: CGColorSpaceCreateDeviceGray(),
                    colors: [UIColor(white: 0.04, alpha: 1.0).cgColor,
                             UIColor(white: 0.14, alpha: 0.85).cgColor,
                             UIColor(white: 0.56, alpha: 0.0).cgColor] as CFArray,
                    locations: [0.0, 0.72, 1.0]
                )!
                cg.saveGState()
                cg.translateBy(x: pr.midX, y: pr.midY)
                cg.scaleBy(x: pr.width * 0.5, y: pr.height * 0.5)
                cg.drawRadialGradient(pGrad, startCenter: .zero, startRadius: 0, endCenter: .zero, endRadius: 1.0, options: [])
                cg.restoreGState()
            }
        }

        let height = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.52, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            for i in 0..<2600 {
                let x = CGFloat((i * 197 + 13) % 512)
                let y = CGFloat((i * 353 + 29) % 512)
                let w = CGFloat(1 + (i % 3))
                UIColor(white: (i % 2 == 0) ? 0.68 : 0.36, alpha: 0.6).setFill()
                cg.fill(CGRect(x: x, y: y, width: w, height: w))
            }
            // Puddles are perfectly flat water!
            UIColor(white: 0.45, alpha: 1.0).setFill()
            for pr in puddles { cg.fillEllipse(in: pr) }
        }

        return PBRSet(diffuse: diffuse, normal: normalFromHeight(height, strength: 2.6), roughness: roughness, emission: nil)
    }

    // MARK: - Wet Cobblestone Alley PBR Set (Ashgrove Alley & Waterfront Alleys)

    private static func makeCobblestoneSet() -> PBRSet {
        let size = CGSize(width: 512, height: 512)
        let stoneW = 42, stoneH = 26

        let diffuse = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(0x10151A).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            let stoneHexes: [UInt32] = [0x2B333A, 0x242C33, 0x333B42, 0x2F353A, 0x222930]
            for row in 0..<20 {
                let y = row * stoneH
                let xOff = (row % 2 == 0) ? 0 : stoneW / 2
                for col in -1..<14 {
                    let x = col * stoneW + xOff
                    let hIdx = (row * 17 + col * 31 + 100) % stoneHexes.count
                    HydeTheme.uiColor(stoneHexes[abs(hIdx)]).setFill()
                    let rect = CGRect(x: x + 2, y: y + 2, width: stoneW - 4, height: stoneH - 4)
                    cg.addPath(UIBezierPath(roundedRect: rect, cornerRadius: 5).cgPath)
                    cg.fillPath()
                }
            }
            // Wet puddle sheen across cobblestones
            UIColor(red: 0.06, green: 0.10, blue: 0.14, alpha: 0.48).setFill()
            cg.fillEllipse(in: CGRect(x: 90, y: 120, width: 240, height: 150))
        }

        let height = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.12, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            for row in 0..<20 {
                let y = row * stoneH
                let xOff = (row % 2 == 0) ? 0 : stoneW / 2
                for col in -1..<14 {
                    let x = col * stoneW + xOff
                    let shade: CGFloat = 0.72 + CGFloat((row * 13 + col * 7) % 5) * 0.05
                    UIColor(white: shade, alpha: 1.0).setFill()
                    let rect = CGRect(x: x + 3, y: y + 3, width: stoneW - 6, height: stoneH - 6)
                    cg.addPath(UIBezierPath(roundedRect: rect, cornerRadius: 6).cgPath)
                    cg.fillPath()
                }
            }
        }

        let roughness = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.28, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            UIColor(white: 0.05, alpha: 1.0).setFill()
            cg.fillEllipse(in: CGRect(x: 90, y: 120, width: 240, height: 150))
        }

        return PBRSet(diffuse: diffuse, normal: normalFromHeight(height, strength: 4.0), roughness: roughness, emission: nil)
    }

    // MARK: - Facade PBR Sets (Diffuse + Normal + Roughness + Selective Warm Window Emission!)

    private static func makeFacadeSet(baseHex: UInt32, mortarHex: UInt32, trimHex: UInt32,
                                      windowHex: UInt32, cols: Int, rows: Int, litRatio: Int, seed: Int) -> PBRSet {
        let size = CGSize(width: 512, height: 512)
        let baseCol = HydeTheme.uiColor(baseHex)
        var br: CGFloat = 0, bg: CGFloat = 0, bb: CGFloat = 0, ba: CGFloat = 0
        baseCol.getRed(&br, green: &bg, blue: &bb, alpha: &ba)

        let cellW = 512.0 / Double(cols)
        let cellH = 512.0 / Double(rows)

        let diffuse = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(mortarHex).setFill()
            cg.fill(CGRect(origin: .zero, size: size))

            // Varied individual weathered bricks / ashlar blocks
            for row in 0..<32 {
                let offset = (row % 2 == 0) ? 0 : 16
                for col in -1..<17 {
                    let h = abs((row * 53 + col * 29 + seed * 17) % 11)
                    let delta = CGFloat(h - 5) * 0.014
                    UIColor(red: max(0, min(1, br + delta)),
                            green: max(0, min(1, bg + delta * 0.9)),
                            blue: max(0, min(1, bb + delta * 0.8)), alpha: 1.0).setFill()
                    cg.fill(CGRect(x: col * 32 + offset + 1, y: row * 16 + 1, width: 30, height: 14))
                }
            }

            // Rain soot & splash grime at base and cornice top
            let topGrime = CGGradient(colorsSpace: CGColorSpaceCreateDeviceRGB(),
                                      colors: [UIColor(white: 0, alpha: 0.42).cgColor, UIColor.clear.cgColor] as CFArray,
                                      locations: [0.0, 1.0])!
            cg.drawLinearGradient(topGrime, start: .zero, end: CGPoint(x: 0, y: 42), options: [])
            let botGrime = CGGradient(colorsSpace: CGColorSpaceCreateDeviceRGB(),
                                      colors: [UIColor.clear.cgColor, UIColor(white: 0, alpha: 0.52).cgColor] as CFArray,
                                      locations: [0.0, 1.0])!
            cg.drawLinearGradient(botGrime, start: CGPoint(x: 0, y: 390), end: CGPoint(x: 0, y: 512), options: [])

            // Framed windows with lintels, stone sills, drip stains, curtains & mullions
            for r in 0..<rows {
                for c in 0..<cols {
                    let h = abs((r * 37 + c * 19 + seed) % 7)
                    let rect = CGRect(x: Double(c) * cellW + cellW * 0.20,
                                      y: Double(r) * cellH + cellH * 0.22,
                                      width: cellW * 0.60, height: cellH * 0.54)
                    // Rain drip stain below sill
                    UIColor(white: 0.0, alpha: 0.24).setFill()
                    cg.fill(CGRect(x: rect.minX, y: rect.maxY + 7, width: rect.width, height: 12))

                    // Carved stone lintel & projecting sill
                    HydeTheme.uiColor(trimHex).setFill()
                    cg.fill(CGRect(x: rect.minX - 7, y: rect.minY - 10, width: rect.width + 14, height: 9))
                    cg.fill(CGRect(x: rect.minX - 6, y: rect.maxY + 1, width: rect.width + 12, height: 8))

                    // Dark deep window reveal
                    HydeTheme.uiColor(0x0B1015).setFill()
                    cg.fill(rect.insetBy(dx: -3, dy: -3))

                    if h < litRatio {
                        // Warm interior gradient + half-drawn Venetian blind / curtain shadow
                        let wGrad = CGGradient(
                            colorsSpace: CGColorSpaceCreateDeviceRGB(),
                            colors: [HydeTheme.uiColor(windowHex, alpha: 0.92).cgColor,
                                     HydeTheme.uiColor(windowHex, alpha: 0.38).cgColor] as CFArray,
                            locations: [0.0, 1.0]
                        )!
                        cg.saveGState(); cg.clip(to: rect)
                        cg.drawLinearGradient(wGrad, start: CGPoint(x: rect.midX, y: rect.minY),
                                              end: CGPoint(x: rect.midX, y: rect.maxY), options: [])
                        // Subtle curtain/blind silhouette on upper third
                        UIColor(white: 0.06, alpha: 0.35).setFill()
                        cg.fill(CGRect(x: rect.minX, y: rect.minY, width: rect.width, height: rect.height * 0.26))
                        cg.restoreGState()
                    } else if h == litRatio {
                        HydeTheme.uiColor(0x212E38, alpha: 0.94).setFill()
                        cg.fill(rect)
                    } else {
                        HydeTheme.uiColor(0x0F171D, alpha: 0.97).setFill()
                        cg.fill(rect)
                    }

                    // Crisp window sash & mullions
                    HydeTheme.uiColor(0x0D1216).setFill()
                    cg.fill(CGRect(x: rect.midX - 2, y: rect.minY, width: 4, height: rect.height))
                    cg.fill(CGRect(x: rect.minX, y: rect.midY - 2, width: rect.width, height: 4))
                }
            }
        }

        // Selective window emission map (ONLY lit windows emit warm light — brick stays 100% dark!)
        let emission = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor.black.setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            for r in 0..<rows {
                for c in 0..<cols {
                    let h = abs((r * 37 + c * 19 + seed) % 7)
                    guard h < litRatio else { continue }
                    let rect = CGRect(x: Double(c) * cellW + cellW * 0.20,
                                      y: Double(r) * cellH + cellH * 0.22,
                                      width: cellW * 0.60, height: cellH * 0.54)
                    let wGrad = CGGradient(
                        colorsSpace: CGColorSpaceCreateDeviceRGB(),
                        colors: [HydeTheme.uiColor(windowHex, alpha: 0.65).cgColor,
                                 HydeTheme.uiColor(windowHex, alpha: 0.22).cgColor] as CFArray,
                        locations: [0.0, 1.0]
                    )!
                    cg.saveGState(); cg.clip(to: rect)
                    cg.drawLinearGradient(wGrad, start: CGPoint(x: rect.midX, y: rect.minY),
                                          end: CGPoint(x: rect.midX, y: rect.maxY), options: [])
                    UIColor.black.setFill()
                    cg.fill(CGRect(x: rect.minX, y: rect.minY, width: rect.width, height: rect.height * 0.24))
                    cg.fill(CGRect(x: rect.midX - 2, y: rect.minY, width: 4, height: rect.height))
                    cg.fill(CGRect(x: rect.minX, y: rect.midY - 2, width: rect.width, height: 4))
                    cg.restoreGState()
                }
            }
        }

        // Roughness map: matte damp brick (0.82), smooth specular window glass (0.08)!
        let roughness = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.80, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            // Rain-wet lower damp base slightly glossier
            UIColor(white: 0.55, alpha: 0.6).setFill()
            cg.fill(CGRect(x: 0, y: 410, width: 512, height: 102))
            for r in 0..<rows {
                for c in 0..<cols {
                    let rect = CGRect(x: Double(c) * cellW + cellW * 0.20,
                                      y: Double(r) * cellH + cellH * 0.22,
                                      width: cellW * 0.60, height: cellH * 0.54)
                    UIColor(white: 0.08, alpha: 1.0).setFill()
                    cg.fill(rect)
                }
            }
        }

        // Height map for brick mortar + recessed windows + projecting stone lintels/sills!
        let height = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.30, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            for row in 0..<32 {
                let offset = (row % 2 == 0) ? 0 : 16
                for col in -1..<17 {
                    UIColor(white: 0.64, alpha: 1.0).setFill()
                    cg.fill(CGRect(x: col * 32 + offset + 2, y: row * 16 + 2, width: 28, height: 12))
                }
            }
            for r in 0..<rows {
                for c in 0..<cols {
                    let rect = CGRect(x: Double(c) * cellW + cellW * 0.20,
                                      y: Double(r) * cellH + cellH * 0.22,
                                      width: cellW * 0.60, height: cellH * 0.54)
                    UIColor(white: 0.92, alpha: 1.0).setFill()
                    cg.fill(CGRect(x: rect.minX - 7, y: rect.minY - 10, width: rect.width + 14, height: 9))
                    cg.fill(CGRect(x: rect.minX - 6, y: rect.maxY + 1, width: rect.width + 12, height: 8))
                    UIColor(white: 0.14, alpha: 1.0).setFill()
                    cg.fill(rect)
                }
            }
        }

        return PBRSet(diffuse: diffuse, normal: normalFromHeight(height, strength: 3.4), roughness: roughness, emission: emission)
    }

    // MARK: - Grounded Sal's All-Night Diner Storefront PBR Set (Warm Fluorescent Interior Bays, ZERO Neon!)

    private static func makeDinerStorefrontSet() -> PBRSet {
        let size = CGSize(width: 512, height: 256)
        let diffuse = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            // Stainless steel & weathered green-grey lower wainscoting
            HydeTheme.uiColor(0x2E3B40).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            HydeTheme.uiColor(0x4F5C61).setFill()
            cg.fill(CGRect(x: 0, y: 175, width: 512, height: 81))
            // Ribbed diner metal trim lines
            UIColor(white: 0.1, alpha: 0.45).setFill()
            for y in stride(from: 184, to: 252, by: 12) { cg.fill(CGRect(x: 0, y: y, width: 512, height: 3)) }

            // 4 large warm-lit plate glass diner bays showing counter & stool silhouettes inside!
            for i in 0..<4 {
                let rect = CGRect(x: 20 + i * 122, y: 36, width: 106, height: 132)
                HydeTheme.uiColor(0x161D21).setFill()
                cg.fill(rect.insetBy(dx: -4, dy: -4))

                let grad = CGGradient(
                    colorsSpace: CGColorSpaceCreateDeviceRGB(),
                    colors: [HydeTheme.uiColor(0xDFD9C5).cgColor,
                             HydeTheme.uiColor(0xB8A67D).cgColor,
                             HydeTheme.uiColor(0x52483A).cgColor] as CFArray,
                    locations: [0.0, 0.55, 1.0]
                )!
                cg.saveGState(); cg.clip(to: rect)
                cg.drawLinearGradient(grad, start: CGPoint(x: rect.midX, y: rect.minY),
                                      end: CGPoint(x: rect.midX, y: rect.maxY), options: [])
                // Interior diner counter & booth silhouettes
                HydeTheme.uiColor(0x282420, alpha: 0.75).setFill()
                cg.fill(CGRect(x: rect.minX, y: rect.maxY - 38, width: rect.width, height: 38))
                for s in 0..<3 {
                    cg.fillEllipse(in: CGRect(x: rect.minX + 14 + CGFloat(s) * 32, y: rect.maxY - 56, width: 16, height: 18))
                }
                // Warm pendant lamp inside ceiling
                HydeTheme.uiColor(0xFFF3D4).setFill()
                cg.fill(CGRect(x: rect.midX - 18, y: rect.minY + 10, width: 36, height: 6))
                cg.restoreGState()
            }
        }

        let emission = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor.black.setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            for i in 0..<4 {
                let rect = CGRect(x: 20 + i * 122, y: 36, width: 106, height: 120)
                let grad = CGGradient(
                    colorsSpace: CGColorSpaceCreateDeviceRGB(),
                    colors: [HydeTheme.uiColor(0xD8D0B8, alpha: 0.85).cgColor,
                             HydeTheme.uiColor(0x9C895E, alpha: 0.35).cgColor] as CFArray,
                    locations: [0.0, 1.0]
                )!
                cg.saveGState(); cg.clip(to: rect)
                cg.drawLinearGradient(grad, start: CGPoint(x: rect.midX, y: rect.minY),
                                      end: CGPoint(x: rect.midX, y: rect.maxY), options: [])
                cg.restoreGState()
            }
        }

        let roughness = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.45, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            for i in 0..<4 {
                UIColor(white: 0.06, alpha: 1.0).setFill()
                cg.fill(CGRect(x: 20 + i * 122, y: 36, width: 106, height: 132))
            }
        }

        let height = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.70, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            for i in 0..<4 {
                UIColor(white: 0.18, alpha: 1.0).setFill()
                cg.fill(CGRect(x: 20 + i * 122, y: 36, width: 106, height: 132))
            }
        }

        return PBRSet(diffuse: diffuse, normal: normalFromHeight(height, strength: 2.8), roughness: roughness, emission: emission)
    }

    // MARK: - Sidewalk, Pier Planks, Subway Tile & Fabric Sets

    private static func makeSidewalkSet() -> PBRSet {
        let size = CGSize(width: 256, height: 256)
        let diffuse = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(0x363F46).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            for i in 0..<480 {
                let x = CGFloat((i * 89 + 7) % 256), y = CGFloat((i * 157 + 13) % 256)
                UIColor(white: i % 2 == 0 ? 0.14 : 0.36, alpha: 0.18).setFill()
                cg.fill(CGRect(x: x, y: y, width: 3, height: 3))
            }
            // Damp patch + fallen wet leaves
            UIColor(white: 0.08, alpha: 0.34).setFill()
            cg.fillEllipse(in: CGRect(x: 42, y: 92, width: 92, height: 64))
            for i in 0..<10 {
                HydeTheme.uiColor(i % 2 == 0 ? 0x8F4318 : 0x6B3215, alpha: 0.62).setFill()
                cg.fillEllipse(in: CGRect(x: CGFloat((i * 59 + 11) % 240), y: CGFloat((i * 83 + 17) % 240), width: 7, height: 4))
            }
            UIColor(white: 0.0, alpha: 0.35).setStroke()
            cg.setLineWidth(3)
            cg.stroke(CGRect(x: 1, y: 1, width: 254, height: 254))
            cg.move(to: CGPoint(x: 128, y: 0)); cg.addLine(to: CGPoint(x: 128, y: 256))
            cg.move(to: CGPoint(x: 0, y: 128)); cg.addLine(to: CGPoint(x: 256, y: 128))
            cg.strokePath()
        }
        let height = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.65, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            UIColor(white: 0.15, alpha: 1.0).setStroke()
            cg.setLineWidth(4)
            cg.stroke(CGRect(x: 1, y: 1, width: 254, height: 254))
            cg.move(to: CGPoint(x: 128, y: 0)); cg.addLine(to: CGPoint(x: 128, y: 256))
            cg.move(to: CGPoint(x: 0, y: 128)); cg.addLine(to: CGPoint(x: 256, y: 128))
            cg.strokePath()
        }
        let roughness = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.48, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            UIColor(white: 0.12, alpha: 1.0).setFill()
            cg.fillEllipse(in: CGRect(x: 42, y: 92, width: 92, height: 64))
        }
        return PBRSet(diffuse: diffuse, normal: normalFromHeight(height, strength: 2.8), roughness: roughness, emission: nil)
    }

    private static func makePierPlanksSet() -> PBRSet {
        let size = CGSize(width: 256, height: 256)
        let diffuse = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(0x2B221B).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            for y in stride(from: 0, to: 256, by: 20) {
                HydeTheme.uiColor(y % 40 == 0 ? 0x352920 : 0x423429).setFill()
                cg.fill(CGRect(x: 0, y: y, width: 256, height: 17))
                // Wood grain streaks & nail heads
                UIColor(white: 0, alpha: 0.18).setFill()
                cg.fill(CGRect(x: 0, y: y + 6, width: 256, height: 2))
                HydeTheme.uiColor(0x16191C).setFill()
                cg.fillEllipse(in: CGRect(x: 14, y: y + 7, width: 4, height: 4))
                cg.fillEllipse(in: CGRect(x: 236, y: y + 7, width: 4, height: 4))
            }
        }
        let height = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.10, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            for y in stride(from: 0, to: 256, by: 20) {
                UIColor(white: 0.72, alpha: 1.0).setFill()
                cg.fill(CGRect(x: 0, y: y + 1, width: 256, height: 16))
            }
        }
        let roughness = UIGraphicsImageRenderer(size: size).image { ctx in
            UIColor(white: 0.34, alpha: 1.0).setFill()
            ctx.cgContext.fill(CGRect(origin: .zero, size: size))
        }
        return PBRSet(diffuse: diffuse, normal: normalFromHeight(height, strength: 3.6), roughness: roughness, emission: nil)
    }

    private static func makeSubwayTileSet() -> PBRSet {
        let size = CGSize(width: 256, height: 256)
        let diffuse = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(0x889490).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            HydeTheme.uiColor(0x214238).setFill()
            cg.fill(CGRect(x: 0, y: 58, width: 256, height: 34))
            HydeTheme.uiColor(0x152721).setFill()
            cg.fill(CGRect(x: 0, y: 54, width: 256, height: 5))
            cg.fill(CGRect(x: 0, y: 92, width: 256, height: 5))
            UIColor(white: 0.0, alpha: 0.22).setFill()
            for y in stride(from: 0, to: 256, by: 16) { cg.fill(CGRect(x: 0, y: CGFloat(y), width: 256, height: 1.5)) }
            for x in stride(from: 0, to: 256, by: 32) { cg.fill(CGRect(x: CGFloat(x), y: 0, width: 1.5, height: 256)) }
            // Damp grime near platform floor
            let grime = CGGradient(colorsSpace: CGColorSpaceCreateDeviceRGB(),
                                   colors: [UIColor.clear.cgColor, UIColor(white: 0, alpha: 0.45).cgColor] as CFArray,
                                   locations: [0.0, 1.0])!
            cg.drawLinearGradient(grime, start: CGPoint(x: 0, y: 185), end: CGPoint(x: 0, y: 256), options: [])
        }
        let height = UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.72, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            UIColor(white: 0.25, alpha: 1.0).setFill()
            for y in stride(from: 0, to: 256, by: 16) { cg.fill(CGRect(x: 0, y: y, width: 256, height: 2)) }
            for x in stride(from: 0, to: 256, by: 32) { cg.fill(CGRect(x: x, y: 0, width: 2, height: 256)) }
        }
        let roughness = UIGraphicsImageRenderer(size: size).image { ctx in
            UIColor(white: 0.22, alpha: 1.0).setFill()
            ctx.cgContext.fill(CGRect(origin: .zero, size: size))
        }
        return PBRSet(diffuse: diffuse, normal: normalFromHeight(height, strength: 2.4), roughness: roughness, emission: nil)
    }

    private static func makeFabricHeight(size: Int) -> UIImage {
        let s = CGSize(width: size, height: size)
        return UIGraphicsImageRenderer(size: s).image { ctx in
            let cg = ctx.cgContext
            UIColor(white: 0.5, alpha: 1.0).setFill()
            cg.fill(CGRect(origin: .zero, size: s))
            for y in stride(from: 0, to: size, by: 4) {
                for x in stride(from: 0, to: size, by: 4) {
                    let v: CGFloat = ((x + y) % 8 == 0) ? 0.62 : 0.42
                    UIColor(white: v, alpha: 1.0).setFill()
                    cg.fill(CGRect(x: x, y: y, width: 3, height: 3))
                }
            }
        }
    }

    // MARK: - Volumetric Halo, Steam, Rain & Grounded Forensics Textures

    private static func makeRadialGlow(innerAlpha: CGFloat, midAlpha: CGFloat) -> UIImage {
        let size = CGSize(width: 128, height: 128)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            let grad = CGGradient(
                colorsSpace: CGColorSpaceCreateDeviceRGB(),
                colors: [UIColor(white: 1.0, alpha: innerAlpha).cgColor,
                         UIColor(white: 1.0, alpha: midAlpha).cgColor,
                         UIColor(white: 1.0, alpha: 0.0).cgColor] as CFArray,
                locations: [0.0, 0.35, 1.0]
            )!
            cg.drawRadialGradient(grad, startCenter: CGPoint(x: 64, y: 64), startRadius: 1,
                                  endCenter: CGPoint(x: 64, y: 64), endRadius: 62, options: [])
        }
    }

    private static func makeSteamPuffTexture() -> UIImage {
        let size = CGSize(width: 128, height: 128)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            let lobes: [(CGFloat, CGFloat, CGFloat)] = [
                (64, 64, 52), (48, 56, 36), (80, 62, 34), (62, 46, 32)
            ]
            for (cx, cy, r) in lobes {
                let grad = CGGradient(
                    colorsSpace: CGColorSpaceCreateDeviceRGB(),
                    colors: [UIColor(white: 0.92, alpha: 0.24).cgColor,
                             UIColor(white: 0.85, alpha: 0.0).cgColor] as CFArray,
                    locations: [0.0, 1.0]
                )!
                cg.drawRadialGradient(grad, startCenter: CGPoint(x: cx, y: cy), startRadius: 1,
                                      endCenter: CGPoint(x: cx, y: cy), endRadius: r, options: [])
            }
        }
    }

    private static func makeRainStreakTexture() -> UIImage {
        let size = CGSize(width: 16, height: 128)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            let grad = CGGradient(
                colorsSpace: CGColorSpaceCreateDeviceRGB(),
                colors: [UIColor(white: 0.95, alpha: 0.0).cgColor,
                         UIColor(white: 0.95, alpha: 0.65).cgColor,
                         UIColor(white: 0.95, alpha: 0.0).cgColor] as CFArray,
                locations: [0.0, 0.72, 1.0]
            )!
            cg.drawLinearGradient(grad, start: CGPoint(x: 8, y: 0), end: CGPoint(x: 8, y: 128), options: [])
        }
    }

    /// Grounded yellow police tape texture ("CRIME SCENE DO NOT CROSS").
    private static func makeCrimeSceneTapeTexture() -> UIImage {
        let size = CGSize(width: 512, height: 48)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(0xD4A826).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            HydeTheme.uiColor(0x14171A).setFill()
            cg.fill(CGRect(x: 0, y: 0, width: 512, height: 4))
            cg.fill(CGRect(x: 0, y: 44, width: 512, height: 4))
            let attrs: [NSAttributedString.Key: Any] = [
                .font: UIFont.systemFont(ofSize: 22, weight: .black),
                .foregroundColor: HydeTheme.uiColor(0x111417),
                .kern: 1.5
            ]
            NSString(string: "CRIME SCENE DO NOT CROSS  ·  CRIME SCENE").draw(in: CGRect(x: 8, y: 10, width: 500, height: 30), withAttributes: attrs)
        }
    }

    /// Yellow numbered forensic evidence marker card ("01", "02", "03").
    static func evidenceMarkerTexture(number: String) -> UIImage {
        let size = CGSize(width: 128, height: 128)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(0xD9AC26).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            HydeTheme.uiColor(0x161A1D).setStroke()
            cg.setLineWidth(6)
            cg.stroke(CGRect(x: 6, y: 6, width: 116, height: 116))
            let style = NSMutableParagraphStyle(); style.alignment = .center
            let attrs: [NSAttributedString.Key: Any] = [
                .font: UIFont.systemFont(ofSize: 64, weight: .black),
                .foregroundColor: HydeTheme.uiColor(0x121518),
                .paragraphStyle: style
            ]
            NSString(string: number).draw(in: CGRect(x: 0, y: 24, width: 128, height: 80), withAttributes: attrs)
        }
    }

    /// Grounded Ashgrove PD patrol cruiser side-door emblem & stripe texture.
    private static func makePoliceDoorDecal() -> UIImage {
        let size = CGSize(width: 256, height: 96)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            HydeTheme.uiColor(0xD8D4C8).setFill()
            cg.fill(CGRect(origin: .zero, size: size))
            HydeTheme.uiColor(0x17243A).setFill()
            cg.fill(CGRect(x: 0, y: 0, width: 256, height: 18))
            cg.fill(CGRect(x: 0, y: 78, width: 256, height: 18))
            let style = NSMutableParagraphStyle(); style.alignment = .center
            let attrs: [NSAttributedString.Key: Any] = [
                .font: UIFont.systemFont(ofSize: 22, weight: .black),
                .foregroundColor: HydeTheme.uiColor(0x17243A),
                .paragraphStyle: style,
                .kern: 2.0
            ]
            NSString(string: "ASHGROVE PD").draw(in: CGRect(x: 6, y: 34, width: 244, height: 32), withAttributes: attrs)
        }
    }

    /// Feathery, realistic chemiluminescent Luminol wipe arcs & wet coagulated blood spatter.
    static func forensicDecalTexture(isLuminol: Bool, stylised: Bool) -> UIImage {
        let size = CGSize(width: 256, height: 256)
        return UIGraphicsImageRenderer(size: size).image { ctx in
            let cg = ctx.cgContext
            if isLuminol {
                // Soft UV ambient glow pool on wet stone
                let pool = CGGradient(
                    colorsSpace: CGColorSpaceCreateDeviceRGB(),
                    colors: [HydeTheme.uiColor(0x52C8FA, alpha: 0.50).cgColor,
                             HydeTheme.uiColor(0x2B72B8, alpha: 0.22).cgColor,
                             UIColor.clear.cgColor] as CFArray,
                    locations: [0.0, 0.55, 1.0]
                )!
                cg.drawRadialGradient(pool, startCenter: CGPoint(x: 128, y: 128), startRadius: 4,
                                      endCenter: CGPoint(x: 128, y: 128), endRadius: 118, options: [])

                // Concentric rag-wipe bleach swirl arcs (just like forensic Luminol spray!)
                for pass in 0..<2 {
                    let alpha: CGFloat = (pass == 0) ? 0.35 : 0.88
                    let width: CGFloat = (pass == 0) ? 14.0 : 5.5
                    HydeTheme.uiColor(pass == 0 ? 0x45B4E8 : 0xB8F0FF, alpha: alpha).setStroke()
                    cg.setLineWidth(width)
                    cg.setLineCap(.round)
                    for i in 0..<6 {
                        let r = CGFloat(24 + i * 16)
                        let sA = CGFloat(0.15 + Double(i) * 0.22)
                        let eA = sA + CGFloat(2.4 + Double(i % 2) * 0.8)
                        cg.addArc(center: CGPoint(x: 128, y: 128), radius: r, startAngle: sA, endAngle: eA, clockwise: false)
                        cg.strokePath()
                    }
                }
                // Fine spray micro-speckle droplets
                HydeTheme.uiColor(0x9CEBFF, alpha: 0.75).setFill()
                for i in 0..<48 {
                    let a = CGFloat(i) * 0.618 * .pi * 2
                    let d = CGFloat(14 + (i * 23) % 98)
                    cg.fillEllipse(in: CGRect(x: 128 + cos(a) * d, y: 128 + sin(a) * d, width: 3.5, height: 3.5))
                }
            } else {
                let col = stylised ? HydeTheme.uiColor(0xA61D1D, alpha: 0.88) : HydeTheme.uiColor(0x52070A, alpha: 0.94)
                let edgeCol = stylised ? HydeTheme.uiColor(0x7A1212, alpha: 0.45) : HydeTheme.uiColor(0x2B0406, alpha: 0.55)
                let pool = CGGradient(
                    colorsSpace: CGColorSpaceCreateDeviceRGB(),
                    colors: [col.cgColor, edgeCol.cgColor, UIColor.clear.cgColor] as CFArray,
                    locations: [0.0, 0.72, 1.0]
                )!
                cg.drawRadialGradient(pool, startCenter: CGPoint(x: 128, y: 128), startRadius: 8,
                                      endCenter: CGPoint(x: 128, y: 128), endRadius: 72, options: [])
                col.setFill()
                for i in 0..<28 {
                    let a = CGFloat(i) * 0.79
                    let d = CGFloat(42 + (i * 19) % 68)
                    let r = CGFloat(4 + (i % 6) * 3)
                    cg.fillEllipse(in: CGRect(x: 128 + cos(a) * d - r/2, y: 128 + sin(a) * d - r/2, width: r, height: r * 0.8))
                }
            }
        }
    }
}
