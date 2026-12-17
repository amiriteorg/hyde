import SwiftUI

/// Minimal, high-contrast GTA / Hitman HUD over the live 3D Redhook viewport.
struct GameHUDView: View {
    @ObservedObject var vm: HydeGameViewModel

    var body: some View {
        ZStack {
            // Subtle arterial stress/blood vignette when bloody or Heat >= 4
            if vm.bloodyClothing || vm.heatLevel >= 4 {
                Rectangle()
                    .strokeBorder(HydeTheme.arterial.opacity(vm.heatLevel >= 4 ? 0.55 : 0.30), lineWidth: 8)
                    .ignoresSafeArea()
                    .allowsHitTesting(false)
            }

            // Subtle blue forensic shimmer during Luminol spray
            if vm.luminolFlashRemaining > 0 {
                Rectangle()
                    .strokeBorder(HydeTheme.luminolGlow.opacity(0.6), lineWidth: 5)
                    .ignoresSafeArea()
                    .allowsHitTesting(false)
            }

            VStack(spacing: 0) {
                // TOP ROW: Status Left | Live Ticker Center | Minimap Right
                HStack(alignment: .top, spacing: 12) {
                    topLeftStatusPanel
                    Spacer(minLength: 10)
                    topCenterBanner
                    Spacer(minLength: 10)
                    RedhookMinimapView(vm: vm)
                }
                .padding(.horizontal, 18)
                .padding(.top, 14)

                Spacer()

                // BOTTOM ROW: Touch Stick + Gear Left | Context Verbs Center-Right | Tool Dock Right
                HStack(alignment: .bottom, spacing: 16) {
                    VStack(alignment: .leading, spacing: 10) {
                        if vm.showTouchStick {
                            VirtualThumbstickView(
                                onChange: { x, y in
                                    vm.input.touchMoveX = x
                                    vm.input.touchMoveY = y
                                }
                            )
                        }
                        inventoryAndDisguiseBar
                    }

                    Spacer()

                    contextualVerbsStack

                    rightActionDock
                }
                .padding(.horizontal, 18)
                .padding(.bottom, 16)
            }
        }
    }

    private var topLeftStatusPanel: some View {
        VStack(alignment: .leading, spacing: 6) {
            HStack(spacing: 8) {
                Text(vm.clockText.uppercased())
                    .font(.system(size: 13, weight: .black, design: .monospaced))
                    .foregroundColor(HydeTheme.bone)
                Text("·")
                    .foregroundColor(HydeTheme.seaFog)
                Text(vm.weatherName.uppercased())
                    .font(.system(size: 11, weight: .bold))
                    .foregroundColor(HydeTheme.stationTube)
            }

            Text(vm.zoneName)
                .font(.system(size: 15, weight: .heavy))
                .foregroundColor(HydeTheme.sodium)
            Text(vm.districtName.uppercased())
                .font(.system(size: 10, weight: .bold))
                .tracking(1.6)
                .foregroundColor(HydeTheme.seaFog)

            // Heat 0..5 ladder
            HStack(spacing: 4) {
                Text("HEAT")
                    .font(.system(size: 10, weight: .black))
                    .tracking(1.2)
                    .foregroundColor(vm.heatLevel >= 3 ? HydeTheme.arterial : HydeTheme.seaFog)
                ForEach(1...5, id: \.self) { lvl in
                    Rectangle()
                        .fill(vm.heatLevel >= lvl ? (lvl >= 3 ? HydeTheme.arterial : HydeTheme.sodium) : HydeTheme.wetSlate)
                        .frame(width: 22, height: 6)
                }
                Text(vm.heatName)
                    .font(.system(size: 10, weight: .bold))
                    .foregroundColor(HydeTheme.bone.opacity(0.85))
            }
            .padding(.top, 2)

            // Double life & condition pills
            HStack(spacing: 6) {
                statusBadge(vm.disguiseName, color: HydeTheme.uniformNavy)
                if vm.bloodyClothing {
                    statusBadge("BLOODY", color: HydeTheme.arterial)
                }
                if vm.wearingGloves {
                    statusBadge("GLOVED", color: HydeTheme.wetSlate)
                }
                if vm.sneaking {
                    statusBadge("SNEAK", color: HydeTheme.riverGrey)
                }
                if vm.hiddenInShadows {
                    statusBadge("HIDDEN IN SHADOW", color: HydeTheme.wetSlate)
                }
                if vm.drivingVehicleId != -1 {
                    statusBadge("DRIVING", color: HydeTheme.sodium)
                }
                if vm.draggingBodyId != -1 {
                    statusBadge("DRAGGING BODY", color: HydeTheme.arterial)
                }
            }

            // Stress bar
            HStack(spacing: 6) {
                Text("STRESS")
                    .font(.system(size: 9, weight: .black))
                    .foregroundColor(HydeTheme.seaFog)
                GeometryReader { geo in
                    ZStack(alignment: .leading) {
                        Rectangle().fill(HydeTheme.wetSlate)
                        Rectangle()
                            .fill(vm.stress > 0.65 ? HydeTheme.arterial : HydeTheme.sodium)
                            .frame(width: geo.size.width * CGFloat(max(0.03, min(1, vm.stress))))
                    }
                }
                .frame(width: 96, height: 5)
                Text(vm.obligationDone ? "ALIBI OK" : "SHIFT DUE")
                    .font(.system(size: 9, weight: .black))
                    .foregroundColor(vm.obligationDone ? HydeTheme.stationTube : HydeTheme.sodium)
            }

            if vm.dolanTailing {
                HStack(spacing: 6) {
                    Image(systemName: "eye.fill")
                    Text("DET. FRANK DOLAN IS TAILING YOU")
                        .font(.system(size: 10, weight: .black))
                        .tracking(1)
                }
                .foregroundColor(HydeTheme.bone)
                .padding(.horizontal, 8).padding(.vertical, 4)
                .background(HydeTheme.arterial)
            }
        }
        .padding(11)
        .background(.ultraThinMaterial.opacity(0.45))
        .background(HydeTheme.deepSound.opacity(0.74))
        .clipShape(RoundedRectangle(cornerRadius: 4))
        .overlay(RoundedRectangle(cornerRadius: 4).stroke(HydeTheme.riverGrey.opacity(0.32), lineWidth: 1))
    }

    private var topCenterBanner: some View {
        VStack(spacing: 6) {
            if !vm.toastMessage.isEmpty {
                Text(vm.toastMessage)
                    .font(.system(size: 13, weight: .bold))
                    .foregroundColor(HydeTheme.bone)
                    .padding(.horizontal, 14)
                    .padding(.vertical, 8)
                    .background(HydeTheme.wetAsphalt.opacity(0.92))
                    .overlay(Rectangle().stroke(HydeTheme.sodium.opacity(0.65), lineWidth: 1))
                    .multilineTextAlignment(.center)
            }
            if !vm.innerVoiceMessage.isEmpty {
                Text(vm.innerVoiceMessage)
                    .font(.system(size: 12, weight: .semibold).italic())
                    .foregroundColor(HydeTheme.bone)
                    .padding(.horizontal, 14)
                    .padding(.vertical, 6)
                    .background(HydeTheme.arterial.opacity(0.90))
            }
        }
        .frame(maxWidth: 440)
    }

    private var contextualVerbsStack: some View {
        VStack(alignment: .trailing, spacing: 6) {
            ForEach(Array(vm.nearbyActions.prefix(5).enumerated()), id: \.offset) { idx, act in
                Button(action: { vm.executeAction(act) }) {
                    HStack(spacing: 10) {
                        Text(idx == 0 ? "A" : (idx == 1 ? "X" : "\(idx + 1)"))
                            .font(.system(size: 11, weight: .black, design: .monospaced))
                            .foregroundColor(act.isDangerous ? HydeTheme.bone : HydeTheme.deepSound)
                            .frame(width: 24, height: 24)
                            .background(act.isDangerous ? HydeTheme.arterial : HydeTheme.bone)

                        VStack(alignment: .leading, spacing: 1) {
                            Text(act.label)
                                .font(.system(size: 13, weight: .bold))
                                .foregroundColor(HydeTheme.bone)
                                .lineLimit(1)
                            Text(act.subtitle)
                                .font(.system(size: 10))
                                .foregroundColor(act.isDangerous ? HydeTheme.bone.opacity(0.8) : HydeTheme.seaFog)
                                .lineLimit(1)
                        }
                        Spacer(minLength: 4)
                    }
                    .padding(.horizontal, 10)
                    .padding(.vertical, 7)
                    .frame(width: 310)
                    .background(act.isDangerous ? HydeTheme.arterial.opacity(0.42) : HydeTheme.deepSound.opacity(0.90))
                    .overlay(
                        Rectangle().stroke(
                            act.isDangerous ? HydeTheme.arterial : HydeTheme.riverGrey.opacity(0.5),
                            lineWidth: idx == 0 ? 1.8 : 1
                        )
                    )
                }
            }
        }
    }

    private var inventoryAndDisguiseBar: some View {
        HStack(spacing: 8) {
            Button(action: { vm.activePanel = .disguiseWheel }) {
                HStack(spacing: 6) {
                    Image(systemName: "tshirt.fill")
                    Text(vm.inventoryProps.first(where: { $0.propId == vm.equippedPropId })?.name ?? "Gear & Disguise")
                        .font(.system(size: 12, weight: .bold))
                }
                .foregroundColor(HydeTheme.bone)
                .padding(.horizontal, 12).padding(.vertical, 8)
                .background(HydeTheme.wetSlate.opacity(0.9))
                .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.45), lineWidth: 1))
            }

            Button(action: { vm.shoulderRight.toggle() }) {
                Image(systemName: "camera.viewfinder")
                    .foregroundColor(HydeTheme.bone)
                    .frame(width: 36, height: 34)
                    .background(HydeTheme.deepSound.opacity(0.85))
                    .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.4), lineWidth: 1))
            }

            Button(action: { vm.showTouchStick.toggle() }) {
                Image(systemName: vm.showTouchStick ? "hand.tap.fill" : "gamecontroller.fill")
                    .foregroundColor(vm.showTouchStick ? HydeTheme.sodium : HydeTheme.bone)
                    .frame(width: 36, height: 34)
                    .background(HydeTheme.deepSound.opacity(0.85))
                    .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.4), lineWidth: 1))
            }
        }
    }

    private var rightActionDock: some View {
        VStack(spacing: 8) {
            HStack(spacing: 8) {
                hudToggleButton(icon: "eye", label: "FOCUS", active: vm.focusMode, accent: HydeTheme.sodium) {
                    vm.toggleFocusMode()
                }
                hudToggleButton(icon: "flashlight.on.fill", label: "TORCH", active: vm.flashlightOn, accent: HydeTheme.lantern) {
                    vm.toggleFlashlight()
                }
                hudToggleButton(icon: "moon.fill", label: "HIDE", active: vm.hiddenInShadows, accent: HydeTheme.stationTube) {
                    vm.toggleHideInShadows()
                }
                hudToggleButton(icon: "circle.dotted", label: "COIN", active: false, accent: HydeTheme.sodium) {
                    vm.throwCoinDistraction()
                }
            }
            HStack(spacing: 8) {
                hudToggleButton(icon: "sparkles", label: "LUMINOL", active: vm.luminolFlashRemaining > 0, accent: HydeTheme.luminolGlow) {
                    _ = vm.sprayLuminol()
                }
                hudToggleButton(icon: "camera.fill", label: "PHOTO", active: false, accent: HydeTheme.bone) {
                    vm.takePhoto()
                }
                hudToggleButton(
                    icon: vm.selectedRole == 1 ? "pin.fill" : "book.closed.fill",
                    label: vm.selectedRole == 1 ? "BOARD" : "JOURNAL",
                    active: vm.activePanel == .corkboard,
                    accent: HydeTheme.arterial
                ) {
                    vm.activePanel = .corkboard
                }
                hudToggleButton(icon: "iphone", label: "PHONE", active: vm.activePanel == .phone, accent: HydeTheme.bone) {
                    vm.activePanel = .phone
                }
            }
        }
    }

    private func hudToggleButton(icon: String, label: String, active: Bool, accent: Color, action: @escaping () -> Void) -> some View {
        Button(action: action) {
            VStack(spacing: 3) {
                Image(systemName: icon)
                    .font(.system(size: 14, weight: .bold))
                Text(label)
                    .font(.system(size: 9, weight: .black))
                    .tracking(0.8)
            }
            .foregroundColor(active ? HydeTheme.deepSound : HydeTheme.bone)
            .frame(width: 64, height: 48)
            .background(active ? accent : HydeTheme.deepSound.opacity(0.88))
            .overlay(Rectangle().stroke(active ? accent : HydeTheme.riverGrey.opacity(0.45), lineWidth: 1))
        }
    }

    private func statusBadge(_ text: String, color: Color) -> some View {
        Text(text.uppercased())
            .font(.system(size: 9, weight: .black))
            .tracking(0.8)
            .foregroundColor(HydeTheme.bone)
            .padding(.horizontal, 6)
            .padding(.vertical, 3)
            .background(color.opacity(0.92))
    }
}

/// Live tactical Redhook minimap (blocks, CCTV cones, residents, police, bodies, player heading).
struct RedhookMinimapView: View {
    @ObservedObject var vm: HydeGameViewModel

    var body: some View {
        VStack(alignment: .trailing, spacing: 4) {
            Canvas { ctx, size in
                // Dark harbour backdrop
                ctx.fill(Path(CGRect(origin: .zero, size: size)), with: .color(HydeTheme.deepSound.opacity(0.92)))

                func mapPt(_ x: Float, _ z: Float) -> CGPoint {
                    // Redhook spans x: -60..60, z: -58..102
                    let nx = CGFloat((x + 60.0) / 120.0) * size.width
                    let nz = CGFloat((z + 58.0) / 160.0) * size.height
                    return CGPoint(x: nx, y: nz)
                }

                // District quads
                let blocks: [(CGRect, Color)] = [
                    (CGRect(x: 0.06, y: 0.04, width: 0.40, height: 0.30), HydeTheme.uniformNavy.opacity(0.55)), // Corliss
                    (CGRect(x: 0.54, y: 0.04, width: 0.40, height: 0.30), HydeTheme.parkRust.opacity(0.35)),    // Park
                    (CGRect(x: 0.06, y: 0.39, width: 0.40, height: 0.28), HydeTheme.brownstone.opacity(0.55)),  // Ashgrove
                    (CGRect(x: 0.54, y: 0.39, width: 0.40, height: 0.28), HydeTheme.wetSlate.opacity(0.75)),    // Towers/Precinct
                    (CGRect(x: 0.06, y: 0.72, width: 0.88, height: 0.14), HydeTheme.riverGrey.opacity(0.35)),   // Cutter's Row
                    (CGRect(x: 0.00, y: 0.88, width: 1.00, height: 0.12), Color(hex: 0x0B1E29))                 // River
                ]
                for (r, col) in blocks {
                    let rect = CGRect(x: r.minX * size.width, y: r.minY * size.height, width: r.width * size.width, height: r.height * size.height)
                    ctx.fill(Path(rect), with: .color(col))
                }

                // Active CCTV cameras
                for cam in vm.cameras where cam.powered && !cam.tapesDestroyed {
                    let pt = mapPt(cam.pos.x, cam.pos.z)
                    let dot = CGRect(x: pt.x - 2.5, y: pt.y - 2.5, width: 5, height: 5)
                    ctx.fill(Path(ellipseIn: dot), with: .color(HydeTheme.sodium.opacity(0.85)))
                }

                // Moving & parked vehicles (patrol cars cyan/blue, civilian slate)
                for veh in vm.vehicles {
                    let pt = mapPt(veh.pos.x, veh.pos.z)
                    let rect = CGRect(x: pt.x - 3.5, y: pt.y - 2.0, width: 7, height: 4)
                    ctx.fill(Path(rect), with: .color(veh.isPolice ? Color(hex: 0x5BA2FF) : HydeTheme.stationTube.opacity(0.75)))
                }

                // Residents (police blue, dead arterial X, living bone/grey)
                for r in vm.residents where r.state == 0 || r.state == 2 {
                    let pt = mapPt(r.pos.x, r.pos.z)
                    let col: Color = (r.state == 2) ? HydeTheme.arterial : (r.isPolice ? Color(hex: 0x4580C8) : (r.isNamed ? HydeTheme.bone : HydeTheme.seaFog.opacity(0.6)))
                    let sz: CGFloat = (r.state == 2 || r.isPolice) ? 5.5 : (r.isNamed ? 4.2 : 2.8)
                    ctx.fill(Path(ellipseIn: CGRect(x: pt.x - sz/2, y: pt.y - sz/2, width: sz, height: sz)), with: .color(col))
                }

                // Player marker
                let pp = mapPt(vm.playerPos.x, vm.playerPos.z)
                ctx.fill(Path(ellipseIn: CGRect(x: pp.x - 4.5, y: pp.y - 4.5, width: 9, height: 9)), with: .color(HydeTheme.arterial))
                ctx.stroke(Path(ellipseIn: CGRect(x: pp.x - 4.5, y: pp.y - 4.5, width: 9, height: 9)), with: .color(HydeTheme.bone), lineWidth: 1.5)
            }
            .frame(width: 158, height: 158)
            .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.55), lineWidth: 1.5))
            .onTapGesture { vm.activePanel = .phone }

            Text("REDHOOK · TAP FOR MAP")
                .font(.system(size: 9, weight: .black))
                .tracking(1.2)
                .foregroundColor(HydeTheme.seaFog)
        }
    }
}

/// Smooth translucent virtual thumbstick for iPad touch fallback.
struct VirtualThumbstickView: View {
    let onChange: (Float, Float) -> Void
    @State private var knobOffset: CGSize = .zero
    private let radius: CGFloat = 46

    var body: some View {
        ZStack {
            Circle()
                .fill(HydeTheme.deepSound.opacity(0.55))
                .overlay(Circle().stroke(HydeTheme.bone.opacity(0.32), lineWidth: 1.5))
                .frame(width: radius * 2, height: radius * 2)

            Circle()
                .fill(HydeTheme.bone.opacity(0.85))
                .frame(width: 34, height: 34)
                .offset(knobOffset)
        }
        .gesture(
            DragGesture(minimumDistance: 0)
                .onChanged { value in
                    let dx = value.translation.width
                    let dy = value.translation.height
                    let dist = hypot(dx, dy)
                    let clamped = min(dist, radius)
                    let angle = atan2(dy, dx)
                    let cx = cos(angle) * clamped
                    let cy = sin(angle) * clamped
                    knobOffset = CGSize(width: cx, height: cy)
                    onChange(Float(cx / radius), Float(-cy / radius))
                }
                .onEnded { _ in
                    knobOffset = .zero
                    onChange(0, 0)
                }
        )
    }
}
