import Foundation
import AppKit
import CoreGraphics

let outDir = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroTextures"
try? FileManager.default.createDirectory(atPath: outDir, withIntermediateDirectories: true)

struct SeededRNG {
    var state: UInt64
    mutating func next() -> Double {
        state = state &* 6364136223846793005 &+ 1442695040888963407
        return Double((state >> 11) & 0x1FFFFFFFFFFFFF) / Double(0x1FFFFFFFFFFFFF)
    }
    mutating func range(_ lo: Double, _ hi: Double) -> Double { lo + (hi - lo) * next() }
}

func savePNG(_ cgImg: CGImage, name: String) {
    let rep = NSBitmapImageRep(cgImage: cgImg)
    guard let data = rep.representation(using: .png, properties: [:]) else {
        print("ERROR encoding \(name)")
        return
    }
    let path = "\(outDir)/\(name)"
    try? data.write(to: URL(fileURLWithPath: path))
    print("[TEX] Saved \(path) (\(cgImg.width)x\(cgImg.height))")
}

func makeValueNoise(w: Int, h: Int, gridW: Int, gridH: Int, seed: UInt64) -> [Float] {
    var rng = SeededRNG(state: seed)
    var g = [Float](repeating: 0, count: (gridW + 1) * (gridH + 1))
    for i in 0..<g.count { g[i] = Float(rng.next()) }
    var out = [Float](repeating: 0, count: w * h)
    for y in 0..<h {
        let fy = Float(y) / Float(max(1, h - 1)) * Float(gridH)
        let y0 = min(gridH - 1, Int(fy))
        let ty = fy - Float(y0)
        let sy = ty * ty * (3 - 2 * ty)
        for x in 0..<w {
            let fx = Float(x) / Float(max(1, w - 1)) * Float(gridW)
            let x0 = min(gridW - 1, Int(fx))
            let tx = fx - Float(x0)
            let sx = tx * tx * (3 - 2 * tx)
            let v00 = g[y0 * (gridW + 1) + x0]
            let v10 = g[y0 * (gridW + 1) + x0 + 1]
            let v01 = g[(y0 + 1) * (gridW + 1) + x0]
            let v11 = g[(y0 + 1) * (gridW + 1) + x0 + 1]
            let a = v00 + (v10 - v00) * sx
            let b = v01 + (v11 - v01) * sx
            out[y * w + x] = a + (b - a) * sy
        }
    }
    return out
}

func makeContext(w: Int, h: Int) -> CGContext {
    let cs = CGColorSpaceCreateDeviceRGB()
    return CGContext(data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: w * 4,
                     space: cs, bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)!
}

func makeFbm(w: Int, h: Int, octaves: [(Int, Int, Float)], seed: UInt64) -> [Float] {
    var acc = [Float](repeating: 0, count: w * h)
    var totalW: Float = 0
    for (idx, (gw, gh, wt)) in octaves.enumerated() {
        let n = makeValueNoise(w: w, h: h, gridW: gw, gridH: gh, seed: seed &+ UInt64(idx * 97 + 13))
        for i in 0..<acc.count { acc[i] += n[i] * wt }
        totalW += wt
    }
    for i in 0..<acc.count { acc[i] /= totalW }
    return acc
}

// ---------------------------------------------------------------------------
// 1. T_SalsDiner_Sign_Weathered.png (2048x512 weathered rust-streaked steel sign)
// ---------------------------------------------------------------------------
func buildSalsDinerSign() {
    let w = 2048, h = 512
    let nMacro = makeFbm(w: w, h: h, octaves: [(12, 4, 0.55), (32, 10, 0.30), (96, 28, 0.15)], seed: 101)
    let nFine  = makeFbm(w: w, h: h, octaves: [(64, 18, 0.35), (180, 48, 0.35), (420, 110, 0.30)], seed: 202)
    let nStreak = makeFbm(w: w, h: h, octaves: [(140, 4, 0.50), (360, 8, 0.35), (720, 14, 0.15)], seed: 303)

    let txtCtx = makeContext(w: w, h: h)
    NSGraphicsContext.saveGraphicsState()
    NSGraphicsContext.current = NSGraphicsContext(cgContext: txtCtx, flipped: false)
    let font = NSFont(name: "DINCondensed-Bold", size: 286)
        ?? NSFont(name: "Impact", size: 256)
        ?? NSFont.boldSystemFont(ofSize: 240)
    let str = NSAttributedString(string: "SAL'S DINER", attributes: [
        .font: font,
        .foregroundColor: NSColor.white,
        .kern: 12.0
    ])
    let sz = str.size()
    str.draw(at: NSPoint(x: (CGFloat(w) - sz.width) * 0.5, y: (CGFloat(h) - sz.height) * 0.42))
    NSGraphicsContext.restoreGraphicsState()

    let txtBuf = txtCtx.data!.assumingMemoryBound(to: UInt8.self)
    let outCtx = makeContext(w: w, h: h)
    let outBuf = outCtx.data!.assumingMemoryBound(to: UInt8.self)

    for y in 0..<h {
        let yy = Float(y) / Float(h - 1)
        for x in 0..<w {
            let idx = y * w + x
            let nm = nMacro[idx]
            let nf = nFine[idx]
            let ns = nStreak[idx]

            // Deep weathered NYC dark green-slate painted steel (#182522 .. #2A3B36)
            var r: Float = 22.0 + 18.0 * nm + 9.0 * nf
            var g: Float = 36.0 + 24.0 * nm + 11.0 * nf
            var b: Float = 34.0 + 20.0 * nm + 10.0 * nf

            // Subtle authentic rust weathering along top steel cornice drip edge & dark vertical rain streaks!
            let rustRaw = max(0.0, min(1.0, (1.0 - yy * 3.4) * 1.15 + (ns - 0.50) * 1.35 + (nm - 0.5) * 0.45))
            let rust = pow(rustRaw, 2.35) * 0.56
            r = r * (1 - rust) + 84.0 * rust
            g = g * (1 - rust) + 44.0 * rust
            b = b * (1 - rust) + 26.0 * rust

            // Subtle rain grime wash
            let rainWash = max(0.0, (ns - 0.45) * 0.35) + max(0.0, (yy - 0.78) * 2.2) * 0.42
            let dim = max(0.55, 1.0 - rainWash)
            r *= dim; g *= dim; b *= dim

            // Recessed dark steel border molding & subtle panel seam
            if x < 20 || x > w - 21 || y < 18 || y > h - 19 {
                r *= 0.45; g *= 0.45; b *= 0.45
            } else if abs(x - 682) < 2 || abs(x - 1364) < 2 {
                r *= 0.72; g *= 0.72; b *= 0.72
            }

            // Crisp aged off-white painted block lettering with subtle fine grain & rain weathering (ZERO camo blotches!)
            let tAlpha = Float(txtBuf[idx * 4 + 3]) / 255.0
            if tAlpha > 0.01 {
                let fineWear = 0.80 + 0.20 * nf
                let streakDim = 1.0 - max(0.0, min(0.32, (ns - 0.54) * 0.95))
                let a = tAlpha * 0.86 * fineWear * streakDim
                let lr: Float = 176.0 * fineWear * (1 - rust * 0.35) + 88.0 * (rust * 0.35)
                let lg: Float = 174.0 * fineWear * (1 - rust * 0.45) + 52.0 * (rust * 0.45)
                let lb: Float = 160.0 * fineWear * (1 - rust * 0.55) + 34.0 * (rust * 0.55)
                r = r * (1 - a) + lr * a
                g = g * (1 - a) + lg * a
                b = b * (1 - a) + lb * a
            }

            outBuf[idx * 4 + 0] = UInt8(max(0, min(255, Int(r))))
            outBuf[idx * 4 + 1] = UInt8(max(0, min(255, Int(g))))
            outBuf[idx * 4 + 2] = UInt8(max(0, min(255, Int(b))))
            outBuf[idx * 4 + 3] = 255
        }
    }
    savePNG(outCtx.makeImage()!, name: "T_SalsDiner_Sign_Weathered.png")
}

// ---------------------------------------------------------------------------
// 2. T_Corliss_ClockFace_HQ.png (1024x1024 aged Georgian Roman numeral clock at 21:40)
// ---------------------------------------------------------------------------
func buildCorlissClockFace() {
    let sz = 1024
    let ctx = makeContext(w: sz, h: sz)
    let c = CGFloat(sz) * 0.5

    // Aged limestone masonry corners
    ctx.setFillColor(red: 0.24, green: 0.21, blue: 0.18, alpha: 1)
    ctx.fill(CGRect(x: 0, y: 0, width: sz, height: sz))

    // Dark cast-bronze bezel & carved stone rings
    ctx.setFillColor(red: 0.10, green: 0.09, blue: 0.08, alpha: 1)
    ctx.fillEllipse(in: CGRect(x: 24, y: 24, width: sz - 48, height: sz - 48))

    // Warm antique cream parchment backlit dial
    ctx.setFillColor(red: 0.76, green: 0.68, blue: 0.52, alpha: 1)
    ctx.fillEllipse(in: CGRect(x: 68, y: 68, width: sz - 136, height: sz - 136))

    ctx.setStrokeColor(red: 0.14, green: 0.12, blue: 0.10, alpha: 1)
    ctx.setLineWidth(10)
    ctx.strokeEllipse(in: CGRect(x: 92, y: 92, width: sz - 184, height: sz - 184))
    ctx.setLineWidth(4)
    ctx.strokeEllipse(in: CGRect(x: 126, y: 126, width: sz - 252, height: sz - 252))
    ctx.strokeEllipse(in: CGRect(x: 232, y: 232, width: sz - 464, height: sz - 464))

    // 60 crisp minute tick marks
    for i in 0..<60 {
        let ang = CGFloat(i) * (.pi * 2.0 / 60.0)
        let rOut: CGFloat = 416
        let rIn: CGFloat = (i % 5 == 0) ? 380 : 396
        ctx.setLineWidth((i % 5 == 0) ? 9 : 4)
        ctx.move(to: CGPoint(x: c + cos(ang) * rIn, y: c + sin(ang) * rIn))
        ctx.addLine(to: CGPoint(x: c + cos(ang) * rOut, y: c + sin(ang) * rOut))
        ctx.strokePath()
    }

    // Crisp Serif Roman Numerals XII, I..XI (CGContext origin is bottom-left!)
    let numerals = ["XII", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI"]
    NSGraphicsContext.saveGraphicsState()
    NSGraphicsContext.current = NSGraphicsContext(cgContext: ctx, flipped: false)
    let rFont = NSFont(name: "Georgia-Bold", size: 78) ?? NSFont.boldSystemFont(ofSize: 76)
    for (idx, num) in numerals.enumerated() {
        let ang = (.pi * 0.5) - CGFloat(idx) * (.pi * 2.0 / 12.0)
        let rx = c + cos(ang) * 320
        let ry = c + sin(ang) * 320
        let s = NSAttributedString(string: num, attributes: [
            .font: rFont,
            .foregroundColor: NSColor(calibratedRed: 0.09, green: 0.08, blue: 0.07, alpha: 1)
        ])
        let tsz = s.size()
        s.draw(at: NSPoint(x: rx - tsz.width * 0.5, y: ry - tsz.height * 0.5))
    }
    NSGraphicsContext.restoreGraphicsState()

    // Ornate wrought-iron clock hands pointing cleanly to 21:40 (9:40!)
    func drawHand(clockDegCWFromTop: CGFloat, length: CGFloat, tail: CGFloat, halfW: CGFloat) {
        let ang = (.pi * 0.5) - clockDegCWFromTop * (.pi / 180.0)
        let ca = cos(ang), sa = sin(ang)
        let px = -sa, py = ca
        ctx.setFillColor(red: 0.07, green: 0.06, blue: 0.06, alpha: 1)
        ctx.move(to: CGPoint(x: c - ca * tail + px * halfW * 0.65, y: c - sa * tail + py * halfW * 0.65))
        ctx.addLine(to: CGPoint(x: c + ca * length * 0.78 + px * halfW * 0.45, y: c + sa * length * 0.78 + py * halfW * 0.45))
        ctx.addLine(to: CGPoint(x: c + ca * length, y: c + sa * length))
        ctx.addLine(to: CGPoint(x: c + ca * length * 0.78 - px * halfW * 0.45, y: c + sa * length * 0.78 - py * halfW * 0.45))
        ctx.addLine(to: CGPoint(x: c - ca * tail - px * halfW * 0.65, y: c - sa * tail - py * halfW * 0.65))
        ctx.closePath()
        ctx.fillPath()
    }
    drawHand(clockDegCWFromTop: (9.0 + 40.0 / 60.0) * 30.0, length: 235, tail: 52, halfW: 22)
    drawHand(clockDegCWFromTop: 40.0 * 6.0, length: 348, tail: 65, halfW: 15)
    ctx.setFillColor(red: 0.08, green: 0.07, blue: 0.07, alpha: 1)
    ctx.fillEllipse(in: CGRect(x: c - 26, y: c - 26, width: 52, height: 52))

    // Smooth multi-octave milk-glass dial patina & soft radial falloff (NO coarse square noise!)
    let nPat = makeFbm(w: sz, h: sz, octaves: [(6, 6, 0.55), (18, 18, 0.30), (64, 64, 0.15)], seed: 404)
    let buf = ctx.data!.assumingMemoryBound(to: UInt8.self)
    for y in 0..<sz {
        for x in 0..<sz {
            let idx = y * sz + x
            let dx = (Float(x) - 512.0) / 512.0
            let dy = (Float(y) - 512.0) / 512.0
            let d = sqrt(dx * dx + dy * dy)
            let vign = max(0.62, min(1.02, 1.03 - 0.28 * d * d))
            let pat = 0.88 + 0.18 * nPat[idx]
            let m = vign * pat
            for ch in 0..<3 {
                buf[idx * 4 + ch] = UInt8(max(0, min(255, Int(Float(buf[idx * 4 + ch]) * m))))
            }
        }
    }
    savePNG(ctx.makeImage()!, name: "T_Corliss_ClockFace_HQ.png")
}

// ---------------------------------------------------------------------------
// 3. T_Luminol_ForensicWipe_HQ.png (1024x1024 RGBA organic rag-wipe Luminol streaks!)
// ---------------------------------------------------------------------------
func buildLuminolWipe() {
    let sz = 1024
    let ctx = makeContext(w: sz, h: sz)
    ctx.clear(CGRect(x: 0, y: 0, width: sz, height: sz))
    var rng = SeededRNG(state: 777)

    // Soft diffuse chemical smear pool near lower-left center
    for _ in 0..<34 {
        let r = CGFloat(rng.range(24, 110))
        let ox = CGFloat(rng.range(330, 520))
        let oy = CGFloat(rng.range(360, 540))
        let a = CGFloat(rng.range(0.05, 0.14))
        ctx.setFillColor(red: 0.45, green: 0.82, blue: 1.0, alpha: a)
        ctx.fillEllipse(in: CGRect(x: ox - r, y: oy - r, width: r * 2, height: r * 2))
    }

    // Sweeping concentric semicircular rag-wipe bristle arcs (Target Art B signature!)
    let cx: CGFloat = 490, cy: CGFloat = 530
    ctx.setLineCap(.round)
    for k in 0..<68 {
        let rad = 110.0 + CGFloat(k) * 4.5 + CGFloat(rng.range(-5, 5))
        let aStart = CGFloat(rng.range(-40, 35)) * .pi / 180.0
        let aEnd   = CGFloat(rng.range(125, 215)) * .pi / 180.0
        let steps = 42
        let lw = CGFloat(rng.range(1.6, 6.5))
        let alpha = CGFloat(rng.range(0.18, 0.72))
        ctx.setStrokeColor(red: 0.55, green: 0.88, blue: 1.0, alpha: alpha)
        ctx.setLineWidth(lw)
        for s in 0...steps {
            let t = CGFloat(s) / CGFloat(steps)
            let ang = aStart + (aEnd - aStart) * t
            let wob = sin(t * .pi * 3.0 + CGFloat(k)) * 6.0
            let pt = CGPoint(x: cx + cos(ang) * (rad + wob), y: cy + sin(ang) * (rad * 0.85 + wob))
            if s == 0 { ctx.move(to: pt) } else { ctx.addLine(to: pt) }
        }
        ctx.strokePath()
    }

    // Fine organic micro-spatter dots around the wipe zone
    for _ in 0..<320 {
        let ang = rng.range(0, Double.pi * 2)
        let dist = rng.range(50, 410)
        let px = CGFloat(512.0 + cos(ang) * dist)
        let py = CGFloat(512.0 + sin(ang) * dist * 0.88)
        let rr = CGFloat(rng.range(1.2, 4.5))
        ctx.setFillColor(red: 0.65, green: 0.92, blue: 1.0, alpha: CGFloat(rng.range(0.25, 0.85)))
        ctx.fillEllipse(in: CGRect(x: px - rr, y: py - rr, width: rr * 2, height: rr * 2))
    }

    // Apply organic noise breakup & smooth radial alpha fade (ZERO square edge!)
    let nTex = makeValueNoise(w: sz, h: sz, gridW: 72, gridH: 72, seed: 909)
    let buf = ctx.data!.assumingMemoryBound(to: UInt8.self)
    for y in 0..<sz {
        for x in 0..<sz {
            let idx = y * sz + x
            let dx = (Float(x) - 512.0) / 460.0
            let dy = (Float(y) - 512.0) / 460.0
            let rn = sqrt(dx * dx + dy * dy)
            let fade = pow(max(0.0, min(1.0, 1.0 - max(0.0, (rn - 0.60) / 0.38))), 1.8)
            let mod = fade * (0.55 + 0.65 * nTex[idx])
            let a = Float(buf[idx * 4 + 3]) / 255.0 * mod
            let core = min(1.0, a * 1.35)
            buf[idx * 4 + 0] = UInt8(max(0, min(255, Int(pow(core, 1.6) * 215.0))))
            buf[idx * 4 + 1] = UInt8(max(0, min(255, Int(pow(core, 1.05) * 245.0))))
            buf[idx * 4 + 2] = UInt8(max(0, min(255, Int(pow(core, 0.80) * 255.0))))
            buf[idx * 4 + 3] = UInt8(max(0, min(255, Int(core * 255.0))))
        }
    }
    savePNG(ctx.makeImage()!, name: "T_Luminol_ForensicWipe_HQ.png")
}

buildSalsDinerSign()
buildCorlissClockFace()
buildLuminolWipe()
