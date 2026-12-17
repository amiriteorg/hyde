import Foundation
import CoreGraphics
import ImageIO
import UniformTypeIdentifiers

let outDir = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroV9Tex"
try? FileManager.default.createDirectory(atPath: outDir, withIntermediateDirectories: true)

func savePNG(_ img: CGImage, name: String) {
    let url = URL(fileURLWithPath: "\(outDir)/\(name)")
    guard let dest = CGImageDestinationCreateWithURL(url as CFURL, UTType.png.identifier as CFString, 1, nil) else { return }
    CGImageDestinationAddImage(dest, img, nil)
    CGImageDestinationFinalize(dest)
    print("[V10_TEX] Saved \(name)")
}

func makeCtx(_ w: Int, _ h: Int) -> CGContext {
    let cs = CGColorSpaceCreateDeviceRGB()
    return CGContext(
        data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: w * 4,
        space: cs, bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue
    )!
}

// Deterministic fast PRNG
var rngState: UInt64 = 0x9E3779B97F4A7C15
func rnd() -> Double {
    rngState ^= rngState >> 12
    rngState ^= rngState << 25
    rngState ^= rngState >> 27
    let v = rngState &* 0x2545F4914F6CDD1D
    return Double(v >> 11) / Double(1 << 53)
}

// ---------------------------------------------------------------------------
// 1. T_V10_UVWallSpatter_2K.png — Organic irregular vertical UV Luminol spatter
//    & rain-diluted drips on dark wet brick mortar (Hero Art B lower-left wall!)
// ---------------------------------------------------------------------------
do {
    let W = 1024, H = 1024
    let ctx = makeCtx(W, H)
    ctx.setFillColor(red: 0, green: 0, blue: 0, alpha: 1)
    ctx.fill(CGRect(x: 0, y: 0, width: W, height: H))

    // Layered soft organic clouds of chemiluminescent cyan-blue splatter concentrated low-left
    func drawRadialGlow(cx: CGFloat, cy: CGFloat, r: CGFloat, cr: CGFloat, cg: CGFloat, cb: CGFloat, a: CGFloat) {
        let colors = [
            CGColor(red: cr, green: cg, blue: cb, alpha: a),
            CGColor(red: cr * 0.45, green: cg * 0.65, blue: cb * 0.95, alpha: a * 0.42),
            CGColor(red: 0, green: 0, blue: 0, alpha: 0)
        ] as CFArray
        let grad = CGGradient(colorsSpace: CGColorSpaceCreateDeviceRGB(), colors: colors, locations: [0.0, 0.42, 1.0])!
        ctx.drawRadialGradient(grad, startCenter: CGPoint(x: cx, y: cy), startRadius: 0,
                               endCenter: CGPoint(x: cx, y: cy), endRadius: r, options: [])
    }

    ctx.setBlendMode(.screen)
    // Main irregular cast-off / impact mist across lower brick courses (y=80..580 in CG bottom-up coords)
    for _ in 0..<42 {
        let cx = CGFloat(240 + rnd() * 540)
        let cy = CGFloat(100 + rnd() * 440)
        let rad = CGFloat(45 + rnd() * 135)
        let alpha = CGFloat(0.10 + rnd() * 0.22)
        drawRadialGlow(cx: cx, cy: cy, r: rad, cr: 0.28, cg: 0.80, cb: 1.0, a: alpha)
    }
    // Fine vertical rain-washed forensic drips & mortar-line seepage streaks!
    for _ in 0..<85 {
        let x0 = CGFloat(200 + rnd() * 620)
        let y0 = CGFloat(140 + rnd() * 520)
        let len = CGFloat(40 + rnd() * 210)
        let w = CGFloat(2.0 + rnd() * 7.0)
        ctx.setStrokeColor(red: 0.32, green: 0.84, blue: 1.0, alpha: CGFloat(0.16 + rnd() * 0.34))
        ctx.setLineWidth(w)
        ctx.setLineCap(.round)
        ctx.move(to: CGPoint(x: x0, y: y0))
        ctx.addCurve(
            to: CGPoint(x: x0 + CGFloat((rnd() - 0.5) * 18), y: max(20, y0 - len)),
            control1: CGPoint(x: x0 + CGFloat((rnd() - 0.5) * 14), y: y0 - len * 0.33),
            control2: CGPoint(x: x0 + CGFloat((rnd() - 0.5) * 14), y: y0 - len * 0.66)
        )
        ctx.strokePath()
    }
    // Subtle mortar horizontal traces catching UV
    for row in 0..<7 {
        let y = CGFloat(90 + row * 72)
        for _ in 0..<6 {
            let x0 = CGFloat(240 + rnd() * 460)
            let w = CGFloat(35 + rnd() * 130)
            ctx.setStrokeColor(red: 0.36, green: 0.88, blue: 1.0, alpha: CGFloat(0.12 + rnd() * 0.22))
            ctx.setLineWidth(CGFloat(3.0 + rnd() * 5.0))
            ctx.move(to: CGPoint(x: x0, y: y))
            ctx.addLine(to: CGPoint(x: x0 + w, y: y + CGFloat((rnd() - 0.5) * 6)))
            ctx.strokePath()
        }
    }
    // Soft vignette to zero at edges so ZERO hard rectangular plane seam ever appears!
    ctx.setBlendMode(.multiply)
    let vigColors = [
        CGColor(red: 1, green: 1, blue: 1, alpha: 1),
        CGColor(red: 1, green: 1, blue: 1, alpha: 1),
        CGColor(red: 0, green: 0, blue: 0, alpha: 1)
    ] as CFArray
    let vig = CGGradient(colorsSpace: CGColorSpaceCreateDeviceRGB(), colors: vigColors, locations: [0.0, 0.52, 0.96])!
    ctx.drawRadialGradient(vig, startCenter: CGPoint(x: 512, y: 360), startRadius: 40,
                           endCenter: CGPoint(x: 512, y: 480), endRadius: 490, options: [.drawsAfterEndLocation])

    if let img = ctx.makeImage() { savePNG(img, name: "T_V10_UVWallSpatter_2K.png") }
}

// ---------------------------------------------------------------------------
// 2. T_V10_TornPosters_Rect_2K.png — Ragged Rectangular Peeling Wheatpaste Posters
//    (Hero Art B left damp brick wall above CRIME SCENE DO NOT CROSS!)
// ---------------------------------------------------------------------------
do {
    let W = 1024, H = 1024
    let ctx = makeCtx(W, H)
    ctx.clear(CGRect(x: 0, y: 0, width: W, height: H))

    func drawTornPoster(x: CGFloat, y: CGFloat, w: CGFloat, h: CGFloat,
                        baseR: CGFloat, baseG: CGFloat, baseB: CGFloat,
                        hasDarkHeader: Bool, tearRight: Bool) {
        let path = CGMutablePath()
        let steps = 22
        var pts: [CGPoint] = []
        // Top ragged edge
        for i in 0...steps {
            let t = CGFloat(i) / CGFloat(steps)
            let jitter = CGFloat((rnd() - 0.5) * 18) + (tearRight && t > 0.65 ? -CGFloat(rnd() * 55) : 0)
            pts.append(CGPoint(x: x + t * w, y: y + h + jitter))
        }
        // Right ragged tear edge
        for i in 1...steps {
            let t = CGFloat(i) / CGFloat(steps)
            let bite = tearRight ? CGFloat(sin(Double(t) * 5.2) * 34 + (rnd() - 0.5) * 26) : CGFloat((rnd() - 0.5) * 18)
            pts.append(CGPoint(x: x + w - abs(bite), y: y + h * (1 - t)))
        }
        // Bottom ragged tear edge
        for i in 1...steps {
            let t = CGFloat(i) / CGFloat(steps)
            let jitter = CGFloat(abs(sin(Double(t) * 6.5)) * 42 + (rnd() - 0.5) * 24)
            pts.append(CGPoint(x: x + w * (1 - t), y: y + jitter))
        }
        // Left ragged edge
        for i in 1..<steps {
            let t = CGFloat(i) / CGFloat(steps)
            let jitter = CGFloat((rnd() - 0.5) * 20)
            pts.append(CGPoint(x: x + abs(jitter), y: y + h * t))
        }
        path.addLines(between: pts)
        path.closeSubpath()

        ctx.saveGState()
        ctx.addPath(path)
        ctx.clip()

        // Damp aged newsprint base
        ctx.setFillColor(red: baseR, green: baseG, blue: baseB, alpha: 0.94)
        ctx.fill(CGRect(x: x - 20, y: y - 20, width: w + 40, height: h + 40))

        // Subtle damp stain & grime mottling
        for _ in 0..<28 {
            let gx = x + CGFloat(rnd()) * w
            let gy = y + CGFloat(rnd()) * h
            let gr = CGFloat(25 + rnd() * 85)
            ctx.setFillColor(red: baseR * 0.48, green: baseG * 0.46, blue: baseB * 0.42, alpha: CGFloat(0.08 + rnd() * 0.16))
            ctx.fillEllipse(in: CGRect(x: gx - gr, y: gy - gr, width: gr * 2, height: gr * 2))
        }

        // Faded dark ink print bars & weathered graphic block (no readable giant oval text!)
        if hasDarkHeader {
            ctx.setFillColor(red: 0.14, green: 0.13, blue: 0.12, alpha: 0.52)
            ctx.fill(CGRect(x: x + 22, y: y + h - 92, width: w - 58, height: 42))
            ctx.setFillColor(red: 0.22, green: 0.19, blue: 0.16, alpha: 0.36)
            for row in 0..<7 {
                let lw = (w - 64) * CGFloat(0.55 + rnd() * 0.42)
                ctx.fill(CGRect(x: x + 24, y: y + h - 138 - CGFloat(row * 34), width: lw, height: 14))
            }
        } else {
            // Vintage gig / notice poster dark silhouette block + faded lines
            ctx.setFillColor(red: 0.18, green: 0.17, blue: 0.16, alpha: 0.42)
            ctx.fill(CGRect(x: x + 28, y: y + h * 0.36, width: w * 0.56, height: h * 0.38))
            for row in 0..<4 {
                ctx.fill(CGRect(x: x + 24, y: y + 48 + CGFloat(row * 26), width: (w - 60) * CGFloat(0.5 + rnd() * 0.4), height: 10))
            }
        }

        // Vertical rain-streak grime & crumpled paper crease lines
        for _ in 0..<18 {
            let sx = x + CGFloat(rnd()) * w
            ctx.setStrokeColor(red: 0.10, green: 0.09, blue: 0.08, alpha: CGFloat(0.08 + rnd() * 0.14))
            ctx.setLineWidth(CGFloat(1.5 + rnd() * 4.0))
            ctx.move(to: CGPoint(x: sx, y: y + h))
            ctx.addLine(to: CGPoint(x: sx + CGFloat((rnd() - 0.5) * 16), y: y))
            ctx.strokePath()
        }
        ctx.restoreGState()
    }

    // Two weathered peeling rectangular street flyers matching Hero Art B's exact left brick wall!
    drawTornPoster(x: 95,  y: 250, w: 340, h: 485, baseR: 0.48, baseG: 0.44, baseB: 0.37, hasDarkHeader: true,  tearRight: true)
    drawTornPoster(x: 560, y: 180, w: 320, h: 520, baseR: 0.54, baseG: 0.52, baseB: 0.48, hasDarkHeader: false, tearRight: true)
    // Small torn scrap lower center
    drawTornPoster(x: 415, y: 540, w: 155, h: 210, baseR: 0.44, baseG: 0.41, baseB: 0.35, hasDarkHeader: false, tearRight: false)

    if let img = ctx.makeImage() { savePNG(img, name: "T_V10_TornPosters_Rect_2K.png") }
}
