import AppKit
import CoreGraphics
import Foundation

let outDir = "/Users/galahad/.invincible-app/projects/hyde/ArtSource/HeroV9Tex"
try? FileManager.default.createDirectory(atPath: outDir, withIntermediateDirectories: true)

var rngSeed: UInt64 = 0x2026121699887766
func rand01() -> Double {
    rngSeed = rngSeed &* 6364136223846793005 &+ 1442695040888963407
    return Double((rngSeed >> 33) & 0xFFFFFFFF) / Double(0x100000000)
}

func makeCtx(_ w: Int, _ h: Int) -> CGContext {
    let cs = CGColorSpaceCreateDeviceRGB()
    return CGContext(
        data: nil, width: w, height: h, bitsPerComponent: 8, bytesPerRow: w * 4,
        space: cs, bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue
    )!
}

func savePNG(_ ctx: CGContext, _ name: String) {
    let img = ctx.makeImage()!
    let rep = NSBitmapImageRep(cgImage: img)
    let data = rep.representation(using: .png, properties: [:])!
    let path = "\(outDir)/\(name)"
    try! data.write(to: URL(fileURLWithPath: path))
    print("Generated \(name) (\(data.count / 1024) KB)")
}

func drawText(_ ctx: CGContext, _ text: String, x: CGFloat, y: CGFloat, w: CGFloat, h: CGFloat,
              size: CGFloat, weight: NSFont.Weight, color: NSColor, align: NSTextAlignment = .center,
              tracking: CGFloat = 0.0) {
    NSGraphicsContext.saveGraphicsState()
    let nsCtx = NSGraphicsContext(cgContext: ctx, flipped: false)
    NSGraphicsContext.current = nsCtx
    let style = NSMutableParagraphStyle()
    style.alignment = align
    let attrs: [NSAttributedString.Key: Any] = [
        .font: NSFont.systemFont(ofSize: size, weight: weight),
        .foregroundColor: color,
        .paragraphStyle: style,
        .kern: tracking
    ]
    (text as NSString).draw(in: NSRect(x: x, y: y, width: w, height: h), withAttributes: attrs)
    NSGraphicsContext.restoreGraphicsState()
}

// ---------------------------------------------------------------------------
// 1. T_V9_WindowInteriors_2K.png — Rich Brooklyn Brownstone Mullioned Warm Rooms!
// ---------------------------------------------------------------------------
do {
    let W = 1024, H = 1024
    let ctx = makeCtx(W, H)
    let cs = CGColorSpaceCreateDeviceRGB()
    // Deep warm tungsten room backdrop gradient
    let bgGrad = CGGradient(colorsSpace: cs, colors: [
        CGColor(red: 0.24, green: 0.14, blue: 0.06, alpha: 1.0),
        CGColor(red: 0.52, green: 0.32, blue: 0.14, alpha: 1.0),
        CGColor(red: 0.88, green: 0.62, blue: 0.28, alpha: 1.0),
        CGColor(red: 0.34, green: 0.20, blue: 0.09, alpha: 1.0),
    ] as CFArray, locations: [0.0, 0.35, 0.68, 1.0])!
    ctx.drawLinearGradient(bgGrad, start: CGPoint(x: 0, y: 0), end: CGPoint(x: 0, y: CGFloat(H)), options: [])

    // Subtle interior room silhouettes (ceiling crown, hanging lamp glow, bookshelves, sofa, curtains)
    let lampGlow = CGGradient(colorsSpace: cs, colors: [
        CGColor(red: 1.0, green: 0.86, blue: 0.56, alpha: 0.92),
        CGColor(red: 0.96, green: 0.66, blue: 0.26, alpha: 0.45),
        CGColor(red: 0.40, green: 0.22, blue: 0.08, alpha: 0.0),
    ] as CFArray, locations: [0.0, 0.42, 1.0])!
    ctx.drawRadialGradient(lampGlow, startCenter: CGPoint(x: 512, y: 690), startRadius: 15,
                           endCenter: CGPoint(x: 512, y: 690), endRadius: 460, options: [])

    // Warm room wall paneling & interior doorway/bookshelf silhouette
    ctx.setFillColor(red: 0.16, green: 0.09, blue: 0.04, alpha: 0.48)
    ctx.fill(CGRect(x: 110, y: 0, width: 170, height: 420))
    ctx.fill(CGRect(x: 740, y: 0, width: 160, height: 340))
    // Bookshelf horizontal shelves inside room
    ctx.setFillColor(red: 0.10, green: 0.05, blue: 0.02, alpha: 0.55)
    for sy in stride(from: 60, through: 360, by: 62) {
        ctx.fill(CGRect(x: 115, y: sy, width: 160, height: 10))
    }
    // Soft draped curtains framing left & right edges of the window
    let curtL = CGGradient(colorsSpace: cs, colors: [
        CGColor(red: 0.08, green: 0.06, blue: 0.05, alpha: 0.88),
        CGColor(red: 0.20, green: 0.13, blue: 0.08, alpha: 0.48),
        CGColor(red: 0.20, green: 0.13, blue: 0.08, alpha: 0.0),
    ] as CFArray, locations: [0.0, 0.55, 1.0])!
    ctx.drawLinearGradient(curtL, start: CGPoint(x: 0, y: 0), end: CGPoint(x: 245, y: 0), options: [])
    ctx.drawLinearGradient(curtL, start: CGPoint(x: 1024, y: 0), end: CGPoint(x: 775, y: 0), options: [])

    // Half-lowered translucent venetian blinds at top third
    for by in stride(from: 740, through: 1010, by: 16) {
        ctx.setFillColor(red: 0.10, green: 0.07, blue: 0.05, alpha: 0.46)
        ctx.fill(CGRect(x: 0, y: by, width: 1024, height: 7))
    }

    // Crisp authentic NYC dark-wood 6-over-6 sash window muntins & heavy central meeting rail!
    ctx.setFillColor(red: 0.045, green: 0.040, blue: 0.038, alpha: 0.96)
    ctx.fill(CGRect(x: 0, y: 0, width: 1024, height: 34))       // bottom sash
    ctx.fill(CGRect(x: 0, y: 990, width: 1024, height: 34))     // top sash
    ctx.fill(CGRect(x: 0, y: 0, width: 32, height: 1024))       // left frame
    ctx.fill(CGRect(x: 992, y: 0, width: 32, height: 1024))     // right frame
    ctx.fill(CGRect(x: 0, y: 492, width: 1024, height: 36))     // center double-hung meeting rail
    // Vertical muntins (3 columns)
    ctx.fill(CGRect(x: 336, y: 0, width: 16, height: 1024))
    ctx.fill(CGRect(x: 672, y: 0, width: 16, height: 1024))
    // Horizontal muntins (sub-panes)
    ctx.fill(CGRect(x: 0, y: 248, width: 1024, height: 14))
    ctx.fill(CGRect(x: 0, y: 748, width: 1024, height: 14))

    // Subtle diagonal wet rain reflection streak across outer glass
    ctx.setFillColor(red: 0.72, green: 0.84, blue: 1.0, alpha: 0.07)
    for rx in stride(from: 60, through: 980, by: 48) {
        ctx.fill(CGRect(x: rx, y: Int(rand01() * 300), width: 3, height: 260 + Int(rand01() * 380)))
    }
    savePNG(ctx, "T_V9_WindowInteriors_2K.png")
}

// ---------------------------------------------------------------------------
// 2. T_V9_PuddleMask_2K.png — Seamless Organic Rainwater Puddle Mask (White=Puddle, Black=Rough Asphalt)
// ---------------------------------------------------------------------------
do {
    let W = 1024, H = 1024
    let ctx = makeCtx(W, H)
    let cs = CGColorSpaceCreateDeviceRGB()
    // Base mid-damp rough asphalt (value ~ 0.14)
    ctx.setFillColor(red: 0.14, green: 0.14, blue: 0.14, alpha: 1.0)
    ctx.fill(CGRect(x: 0, y: 0, width: W, height: H))

    // Large seamless pooling rainwater puddles along street wheel-ruts and curb gutters!
    for _ in 0..<72 {
        let cx = rand01() * Double(W)
        let cy = rand01() * Double(H)
        let rx = 55.0 + rand01() * 185.0
        let ry = 35.0 + rand01() * 145.0
        let bright = 0.65 + rand01() * 0.35
        let col = CGColor(red: bright, green: bright, blue: bright, alpha: 0.72)
        let clear = CGColor(red: bright, green: bright, blue: bright, alpha: 0.0)
        let rg = CGGradient(colorsSpace: cs, colors: [col, clear] as CFArray, locations: [0.0, 1.0])!
        for dx in [-Double(W), 0.0, Double(W)] {
            for dy in [-Double(H), 0.0, Double(H)] {
                ctx.saveGState()
                ctx.translateBy(x: cx + dx, y: cy + dy)
                ctx.scaleBy(x: 1.0, y: ry / rx)
                ctx.drawRadialGradient(rg, startCenter: .zero, startRadius: 0, endCenter: .zero, endRadius: rx, options: [])
                ctx.restoreGState()
            }
        }
    }
    // Dark drier aggregate patches to maximize contrast between dry-damp & mirror puddles!
    for _ in 0..<60 {
        let cx = rand01() * Double(W)
        let cy = rand01() * Double(H)
        let rx = 45.0 + rand01() * 120.0
        let col = CGColor(red: 0.04, green: 0.04, blue: 0.04, alpha: 0.78)
        let clear = CGColor(red: 0.04, green: 0.04, blue: 0.04, alpha: 0.0)
        let rg = CGGradient(colorsSpace: cs, colors: [col, clear] as CFArray, locations: [0.0, 1.0])!
        for dx in [-Double(W), 0.0, Double(W)] {
            for dy in [-Double(H), 0.0, Double(H)] {
                ctx.drawRadialGradient(rg, startCenter: CGPoint(x: cx + dx, y: cy + dy), startRadius: 0,
                                       endCenter: CGPoint(x: cx + dx, y: cy + dy), endRadius: rx, options: [])
            }
        }
    }
    savePNG(ctx, "T_V9_PuddleMask_2K.png")
}

// ---------------------------------------------------------------------------
// 3. T_V9_AutumnMapleLeaves.png (RGBA Alpha-Masked Russet/Amber Maple Leaf Cluster!)
// ---------------------------------------------------------------------------
do {
    let W = 1024, H = 1024
    let ctx = makeCtx(W, H)
    ctx.clear(CGRect(x: 0, y: 0, width: W, height: H))

    // Draw organic branching dark wet twigs
    ctx.setStrokeColor(red: 0.14, green: 0.10, blue: 0.07, alpha: 1.0)
    ctx.setLineCap(.round)
    ctx.setLineWidth(14)
    ctx.move(to: CGPoint(x: 512, y: 50))
    ctx.addCurve(to: CGPoint(x: 520, y: 920), control1: CGPoint(x: 440, y: 360), control2: CGPoint(x: 590, y: 640))
    ctx.strokePath()
    for b in 0..<9 {
        let y0 = 160.0 + Double(b) * 82.0
        let side = (b % 2 == 0) ? 1.0 : -1.0
        ctx.setLineWidth(CGFloat(8.0 - Double(b) * 0.5))
        ctx.move(to: CGPoint(x: 512, y: y0))
        ctx.addQuadCurve(to: CGPoint(x: 512 + side * (220 + rand01() * 190), y: y0 + 90 + rand01() * 90),
                         control: CGPoint(x: 512 + side * 120, y: y0 + 25))
        ctx.strokePath()
    }

    // Draw 160 crisp 5-lobed autumn maple leaves (warm russet, burnt orange, deep ochre, dark crimson)
    func drawMapleLeaf(cx: Double, cy: Double, sz: Double, ang: Double) {
        ctx.saveGState()
        ctx.translateBy(x: cx, y: cy)
        ctx.rotate(by: ang)
        let p = CGMutablePath()
        p.move(to: CGPoint(x: 0, y: -sz * 0.4))
        p.addLine(to: CGPoint(x: -sz * 0.52, y: -sz * 0.18))
        p.addLine(to: CGPoint(x: -sz * 0.30, y: sz * 0.05))
        p.addLine(to: CGPoint(x: -sz * 0.62, y: sz * 0.35))
        p.addLine(to: CGPoint(x: -sz * 0.18, y: sz * 0.32))
        p.addLine(to: CGPoint(x: 0, y: sz * 0.78))
        p.addLine(to: CGPoint(x: sz * 0.18, y: sz * 0.32))
        p.addLine(to: CGPoint(x: sz * 0.62, y: sz * 0.35))
        p.addLine(to: CGPoint(x: sz * 0.30, y: sz * 0.05))
        p.addLine(to: CGPoint(x: sz * 0.52, y: -sz * 0.18))
        p.closeSubpath()

        let tone = rand01()
        let r: Double, g: Double, b: Double
        if tone < 0.38 { r = 0.56 + rand01() * 0.18; g = 0.24 + rand01() * 0.10; b = 0.06 + rand01() * 0.04 } // burnt russet
        else if tone < 0.72 { r = 0.72 + rand01() * 0.16; g = 0.39 + rand01() * 0.12; b = 0.08 + rand01() * 0.05 } // golden amber
        else { r = 0.42 + rand01() * 0.14; g = 0.12 + rand01() * 0.06; b = 0.05 + rand01() * 0.03 } // deep crimson-brown

        ctx.addPath(p)
        ctx.setFillColor(red: r, green: g, blue: b, alpha: 1.0)
        ctx.fillPath()
        ctx.setStrokeColor(red: r * 0.55, green: g * 0.48, blue: b * 0.4, alpha: 0.85)
        ctx.setLineWidth(1.8)
        ctx.move(to: CGPoint(x: 0, y: -sz * 0.35))
        ctx.addLine(to: CGPoint(x: 0, y: sz * 0.65))
        ctx.strokePath()
        ctx.restoreGState()
    }

    for _ in 0..<190 {
        let a = rand01() * Double.pi * 2.0
        let rad = sqrt(rand01()) * 425.0
        let cx = 512.0 + cos(a) * rad * 1.05
        let cy = 530.0 + sin(a) * rad * 0.96
        let sz = 42.0 + rand01() * 52.0
        drawMapleLeaf(cx: cx, cy: cy, sz: sz, ang: rand01() * Double.pi * 2.0)
    }
    savePNG(ctx, "T_V9_AutumnMapleLeaves.png")
}

// ---------------------------------------------------------------------------
// 4. T_V9_CrimeSceneTape_2K.png — Bold Weathered Yellow Barrier Tape ("CRIME SCENE DO NOT CROSS")
// ---------------------------------------------------------------------------
do {
    let W = 2048, H = 256
    let ctx = makeCtx(W, H)
    ctx.setFillColor(red: 0.90, green: 0.72, blue: 0.05, alpha: 1.0)
    ctx.fill(CGRect(x: 0, y: 0, width: W, height: H))
    // Subtle rain grime & polyethylene creases
    for _ in 0..<240 {
        ctx.setFillColor(red: 0.45, green: 0.36, blue: 0.04, alpha: 0.08 + rand01() * 0.09)
        ctx.fill(CGRect(x: rand01() * Double(W), y: rand01() * Double(H), width: 12 + rand01() * 80, height: 3 + rand01() * 14))
    }
    // Top & bottom subtle black trim border
    ctx.setFillColor(red: 0.05, green: 0.05, blue: 0.05, alpha: 0.92)
    ctx.fill(CGRect(x: 0, y: 12, width: W, height: 10))
    ctx.fill(CGRect(x: 0, y: H - 22, width: W, height: 10))
    // Repeated bold industrial block lettering matching Hero Art B!
    let msg = "CRIME SCENE DO NOT CROSS     CRIME SCENE DO NOT CROSS"
    drawText(ctx, msg, x: 0, y: 58, w: CGFloat(W), h: 145, size: 84, weight: .black,
             color: NSColor(calibratedRed: 0.05, green: 0.05, blue: 0.05, alpha: 0.96), align: .center, tracking: 2.0)
    savePNG(ctx, "T_V9_CrimeSceneTape_2K.png")
}

// ---------------------------------------------------------------------------
// 5. T_V9_TornPosters_2K.png — Peeling Wheatpaste Street Posters (for Sal's Diner Left Brick Wall!)
// ---------------------------------------------------------------------------
do {
    let W = 1024, H = 1024
    let ctx = makeCtx(W, H)
    ctx.clear(CGRect(x: 0, y: 0, width: W, height: H))
    // 3 weathered torn paper scraps with ragged alpha silhouette
    let scraps: [(Double, Double, Double, Double, Double, Double, Double)] = [
        (260, 560, 290, 390, 0.72, 0.66, 0.54),
        (680, 620, 210, 310, 0.64, 0.60, 0.52),
        (450, 240, 240, 220, 0.58, 0.52, 0.44),
    ]
    for (cx, cy, rw, rh, r, g, b) in scraps {
        let path = CGMutablePath()
        let pts = 28
        for i in 0..<pts {
            let t = Double(i) / Double(pts)
            let ang = t * Double.pi * 2.0
            let jitter = 0.80 + rand01() * 0.28
            let px = cx + cos(ang) * (rw * 0.5) * jitter
            let py = cy + sin(ang) * (rh * 0.5) * jitter
            if i == 0 { path.move(to: CGPoint(x: px, y: py)) }
            else { path.addLine(to: CGPoint(x: px, y: py)) }
        }
        path.closeSubpath()
        ctx.saveGState()
        ctx.addPath(path)
        ctx.clip()
        ctx.setFillColor(red: r, green: g, blue: b, alpha: 0.88)
        ctx.fill(CGRect(x: cx - rw, y: cy - rh, width: rw * 2, height: rh * 2))
        // Faded ink streaks & rain damp stains
        for _ in 0..<18 {
            ctx.setFillColor(red: 0.16, green: 0.14, blue: 0.12, alpha: 0.18 + rand01() * 0.25)
            ctx.fill(CGRect(x: cx - rw * 0.4 + rand01() * rw * 0.7, y: cy - rh * 0.4 + rand01() * rh * 0.7,
                            width: 40 + rand01() * 110, height: 8 + rand01() * 18))
        }
        drawText(ctx, "REDHOOK\nLIVE TONIGHT", x: CGFloat(cx - rw * 0.45), y: CGFloat(cy - 65),
                 w: CGFloat(rw * 0.9), h: 140, size: 32, weight: .black,
                 color: NSColor(calibratedRed: 0.12, green: 0.10, blue: 0.09, alpha: 0.55))
        ctx.restoreGState()
    }
    savePNG(ctx, "T_V9_TornPosters_2K.png")
}

// ---------------------------------------------------------------------------
// 6. T_V9_SalsDinerSign_V9.png — Exact Hero Art B Weathered Teal Steel + Distressed Cream "SAL'S DINER"
// ---------------------------------------------------------------------------
do {
    let W = 2048, H = 512
    let ctx = makeCtx(W, H)
    let cs = CGColorSpaceCreateDeviceRGB()
    // Aged blue-green teal oxidized fascia steel gradient
    let g = CGGradient(colorsSpace: cs, colors: [
        CGColor(red: 0.11, green: 0.18, blue: 0.19, alpha: 1.0),
        CGColor(red: 0.16, green: 0.25, blue: 0.25, alpha: 1.0),
        CGColor(red: 0.09, green: 0.14, blue: 0.15, alpha: 1.0),
    ] as CFArray, locations: [0.0, 0.55, 1.0])!
    ctx.drawLinearGradient(g, start: CGPoint(x: 0, y: 0), end: CGPoint(x: 0, y: CGFloat(H)), options: [])

    // Heavy vertical rust & rain-drip streaks from upper cornice!
    for _ in 0..<260 {
        let x = rand01() * Double(W)
        let h = 80.0 + rand01() * 340.0
        let isRust = rand01() < 0.55
        ctx.setFillColor(red: isRust ? 0.26 : 0.05, green: isRust ? 0.12 : 0.08, blue: isRust ? 0.06 : 0.08,
                         alpha: 0.14 + rand01() * 0.28)
        ctx.fill(CGRect(x: x, y: Double(H) - h, width: 4 + rand01() * 18, height: h))
    }
    // Recessed cornice molding lines top & bottom
    ctx.setFillColor(red: 0.06, green: 0.09, blue: 0.09, alpha: 0.9)
    ctx.fill(CGRect(x: 0, y: 0, width: W, height: 34))
    ctx.fill(CGRect(x: 0, y: H - 46, width: W, height: 46))
    ctx.setFillColor(red: 0.24, green: 0.30, blue: 0.29, alpha: 0.45)
    ctx.fill(CGRect(x: 0, y: 34, width: W, height: 8))
    ctx.fill(CGRect(x: 0, y: H - 54, width: W, height: 8))

    // Iconic distressed vintage cream-ivory "SAL'S DINER" lettering (Hero Art B!)
    drawText(ctx, "SAL'S DINER", x: 0, y: 112, w: CGFloat(W), h: 270, size: 224, weight: .heavy,
             color: NSColor(calibratedRed: 0.84, green: 0.79, blue: 0.68, alpha: 0.94), align: .center, tracking: 8.0)

    // Subtle rain-wear weathering speckles over lettering
    for _ in 0..<180 {
        ctx.setFillColor(red: 0.11, green: 0.15, blue: 0.15, alpha: 0.16 + rand01() * 0.24)
        ctx.fill(CGRect(x: rand01() * Double(W), y: 110 + rand01() * 260, width: 3 + rand01() * 12, height: 14 + rand01() * 75))
    }
    savePNG(ctx, "T_V9_SalsDinerSign_V9.png")
}

// ---------------------------------------------------------------------------
// 7. T_V9_RainStreaks_2K.png & T_V9_SteamPlume_2K.png — Crisp Cinema Rain + Volumetric Street Steam!
// ---------------------------------------------------------------------------
do {
    let W = 1024, H = 1024
    let ctx = makeCtx(W, H)
    ctx.clear(CGRect(x: 0, y: 0, width: W, height: H))
    ctx.setLineCap(.round)
    for _ in 0..<520 {
        let x = rand01() * Double(W)
        let y = rand01() * Double(H)
        let len = 45.0 + rand01() * 135.0
        let a = 0.08 + rand01() * 0.24
        ctx.setStrokeColor(red: 0.80, green: 0.88, blue: 0.98, alpha: a)
        ctx.setLineWidth(CGFloat(0.9 + rand01() * 1.4))
        ctx.move(to: CGPoint(x: x, y: y))
        ctx.addLine(to: CGPoint(x: x + len * 0.12, y: y - len))
        ctx.strokePath()
    }
    savePNG(ctx, "T_V9_RainStreaks_2K.png")

    let sctx = makeCtx(W, H)
    let cs = CGColorSpaceCreateDeviceRGB()
    sctx.clear(CGRect(x: 0, y: 0, width: W, height: H))
    for _ in 0..<48 {
        let t = rand01()
        let cx = 512.0 + (rand01() - 0.5) * (180.0 + t * 340.0)
        let cy = 140.0 + t * 680.0
        let rad = 90.0 + t * 190.0
        let fade = sin(t * Double.pi) * (0.08 + rand01() * 0.10)
        let c1 = CGColor(red: 0.78, green: 0.84, blue: 0.90, alpha: fade)
        let c2 = CGColor(red: 0.78, green: 0.84, blue: 0.90, alpha: 0.0)
        let rg = CGGradient(colorsSpace: cs, colors: [c1, c2] as CFArray, locations: [0.0, 1.0])!
        sctx.drawRadialGradient(rg, startCenter: CGPoint(x: cx, y: cy), startRadius: 0,
                                endCenter: CGPoint(x: cx, y: cy), endRadius: rad, options: [])
    }
    savePNG(sctx, "T_V9_SteamPlume_2K.png")
}

// ---------------------------------------------------------------------------
// 8. T_V9_FurBrindle.png, T_V9_FurTabby.png, T_V9_FurRat.png, T_V9_ForgedSteel.png
// ---------------------------------------------------------------------------
func makeFurTex(_ name: String, base: (Double, Double, Double), dark: (Double, Double, Double), light: (Double, Double, Double)) {
    let W = 512, H = 512
    let ctx = makeCtx(W, H)
    ctx.setFillColor(red: base.0, green: base.1, blue: base.2, alpha: 1.0)
    ctx.fill(CGRect(x: 0, y: 0, width: W, height: H))
    ctx.setLineCap(.round)
    for _ in 0..<4200 {
        let x = rand01() * Double(W)
        let y = rand01() * Double(H)
        let len = 8.0 + rand01() * 18.0
        let pick = rand01()
        let c = pick < 0.45 ? dark : (pick < 0.82 ? base : light)
        ctx.setStrokeColor(red: c.0, green: c.1, blue: c.2, alpha: 0.55 + rand01() * 0.35)
        ctx.setLineWidth(CGFloat(1.0 + rand01() * 1.6))
        ctx.move(to: CGPoint(x: x, y: y))
        ctx.addLine(to: CGPoint(x: x + (rand01() - 0.5) * 4.0, y: y + len))
        ctx.strokePath()
    }
    savePNG(ctx, name)
}

makeFurTex("T_V9_FurDog.png",   base: (0.20, 0.14, 0.09), dark: (0.06, 0.05, 0.04), light: (0.38, 0.28, 0.18))
makeFurTex("T_V9_FurCat.png",   base: (0.14, 0.13, 0.13), dark: (0.04, 0.04, 0.05), light: (0.30, 0.27, 0.24))
makeFurTex("T_V9_FurRat.png",   base: (0.13, 0.11, 0.10), dark: (0.05, 0.04, 0.04), light: (0.24, 0.21, 0.19))
makeFurTex("T_V9_FurCoyote.png",base: (0.28, 0.24, 0.19), dark: (0.10, 0.09, 0.08), light: (0.48, 0.42, 0.34))

// Forged Brushed High-Carbon Steel Texture for Chef Knife & Lead Pipe!
do {
    let W = 512, H = 512
    let ctx = makeCtx(W, H)
    ctx.setFillColor(red: 0.34, green: 0.36, blue: 0.39, alpha: 1.0)
    ctx.fill(CGRect(x: 0, y: 0, width: W, height: H))
    for _ in 0..<1800 {
        let y = rand01() * Double(H)
        let x = rand01() * Double(W)
        let v = 0.22 + rand01() * 0.36
        ctx.setFillColor(red: v, green: v + 0.01, blue: v + 0.03, alpha: 0.35)
        ctx.fill(CGRect(x: x, y: y, width: 28 + rand01() * 140, height: 1.4))
    }
    savePNG(ctx, "T_V9_ForgedSteel.png")
}

// 9. T_V9_PoliceLivery_APD.png — Sleek Authentic NYPD/Ashgrove PD Cruiser Door Decal!
do {
    let W = 2048, H = 256
    let ctx = makeCtx(W, H)
    ctx.clear(CGRect(x: 0, y: 0, width: W, height: H))
    // Crisp twin NYPD/APD navy blue pinstripes with clean door typography (matches Hero Art B white cruiser!)
    ctx.setFillColor(red: 0.07, green: 0.22, blue: 0.56, alpha: 0.98)
    ctx.fill(CGRect(x: 0, y: 172, width: W, height: 18))
    ctx.fill(CGRect(x: 0, y: 66, width: W, height: 12))
    drawText(ctx, "ASHGROVE PD", x: 0, y: 84, w: CGFloat(W), h: 86, size: 78, weight: .black,
             color: NSColor(calibratedRed: 0.07, green: 0.20, blue: 0.52, alpha: 0.98), align: .center, tracking: 6.0)
    savePNG(ctx, "T_V9_PoliceLivery_APD.png")
}

print("=== ALL V9 HERO TEXTURES GENERATED ===")
