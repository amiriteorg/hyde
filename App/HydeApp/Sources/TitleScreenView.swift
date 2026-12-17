import SwiftUI

/// Bold minimal HYDE: REDHOOK title & "Choose Your Life" configurator.
struct TitleScreenView: View {
    @ObservedObject var vm: HydeGameViewModel

    private let roles: [(Int, String, String, String)] = [
        (0, "KILLER", "Double life. Choose your targets, keep your alibi, clean your traces, beat the squad.", "figure.walk"),
        (1, "DETECTIVE", "Hunt a simulated adaptive killer across Redhook. Forensics, luminol, corkboard, interrogation.", "magnifyingglass"),
        (2, "FREE LIFE", "No killer seeded. Explore Redhook, stir scandals, sabotage rivals, watch the city run itself.", "building.2")
    ]

    private let killerIdentities: [(Int, String, String)] = [
        (0, "Corliss Student", "Curfew, lockers, campus lectures 09:00–12:00"),
        (1, "College Night Porter", "Master dorm keys, night shift 20:00–00:00"),
        (2, "Sal's Diner Barista", "Waterfront alibis, evening counter shift"),
        (3, "Construction Hand", "Hi-vis vest, unfinished tower concrete pour access")
    ]

    private let detectiveIdentities: [(Int, String, String)] = [
        (4, "Ashgrove Homicide Rookie", "Precinct access, lab priority, partner with DS Marsh"),
        (5, "Corliss Detective Club", "Student cover, campus gossip access, outsider edge"),
        (6, "Redhook Ledger Reporter", "Press pressure leverage, night economy sources")
    ]

    private let codeOptions: [(UInt32, String)] = [
        (1 << 0, "Only the guilty"),
        (1 << 1, "Never in daylight"),
        (1 << 2, "No witnesses"),
        (1 << 3, "Leave a calling card"),
        (1 << 4, "Never on campus")
    ]

    var body: some View {
        ZStack {
            LinearGradient(
                colors: [HydeTheme.deepSound, HydeTheme.wetAsphalt, Color.black],
                startPoint: .topLeading,
                endPoint: .bottomTrailing
            )
            .ignoresSafeArea()

            // Subtle architectural arterial hairline
            GeometryReader { geo in
                Path { p in
                    p.move(to: CGPoint(x: geo.size.width * 0.62, y: 0))
                    p.addLine(to: CGPoint(x: geo.size.width * 0.44, y: geo.size.height))
                }
                .stroke(HydeTheme.arterial.opacity(0.28), lineWidth: 2)
            }
            .ignoresSafeArea()

            ScrollView {
                VStack(alignment: .leading, spacing: 22) {
                    // Header
                    HStack(alignment: .top) {
                        VStack(alignment: .leading, spacing: 6) {
                            Text("HYDE")
                                .font(.system(size: 62, weight: .black, design: .default))
                                .tracking(10)
                                .foregroundColor(HydeTheme.bone)
                            HStack(spacing: 10) {
                                Rectangle().fill(HydeTheme.arterial).frame(width: 28, height: 3)
                                Text("REDHOOK · SYSTEMIC CRIME SANDBOX")
                                    .font(.system(size: 13, weight: .bold))
                                    .tracking(3)
                                    .foregroundColor(HydeTheme.seaFog)
                            }
                            Text("Thousands of witnesses, and none of them looking. A living harbour city that runs itself — choose who you are in it.")
                                .font(.system(size: 15))
                                .foregroundColor(HydeTheme.bone.opacity(0.75))
                                .frame(maxWidth: 620, alignment: .leading)
                                .padding(.top, 4)
                        }

                        Spacer()

                        VStack(alignment: .trailing, spacing: 8) {
                            Label(vm.input.controllerConnected ? vm.input.controllerName : "Controller Ready · Touch & Keys",
                                  systemImage: vm.input.controllerConnected ? "gamecontroller.fill" : "hand.tap")
                                .font(.system(size: 12, weight: .semibold))
                                .foregroundColor(HydeTheme.sodium)
                                .padding(.horizontal, 12)
                                .padding(.vertical, 6)
                                .background(HydeTheme.wetSlate.opacity(0.75))
                                .overlay(Rectangle().stroke(HydeTheme.sodium.opacity(0.45), lineWidth: 1))

                            if vm.hasSavedLife {
                                Button(action: { vm.resumeSavedLife() }) {
                                    HStack(spacing: 8) {
                                        Image(systemName: "arrow.uturn.forward")
                                        Text("RESUME SAVED LIFE")
                                            .font(.system(size: 13, weight: .heavy))
                                            .tracking(1.5)
                                    }
                                    .foregroundColor(HydeTheme.bone)
                                    .padding(.horizontal, 16)
                                    .padding(.vertical, 10)
                                    .background(HydeTheme.wetSlate)
                                    .overlay(Rectangle().stroke(HydeTheme.bone.opacity(0.4), lineWidth: 1))
                                }
                            }
                        }
                    }

                    // 1. Role Picker
                    sectionHeader("1 · CHOOSE YOUR ROLE")
                    HStack(spacing: 14) {
                        ForEach(roles, id: \.0) { roleId, title, desc, icon in
                            Button(action: {
                                vm.selectedRole = roleId
                                vm.selectedIdentity = (roleId == 1) ? 4 : 0
                            }) {
                                VStack(alignment: .leading, spacing: 8) {
                                    HStack {
                                        Image(systemName: icon)
                                            .foregroundColor(vm.selectedRole == roleId ? HydeTheme.arterial : HydeTheme.seaFog)
                                        Text(title)
                                            .font(.system(size: 16, weight: .black))
                                            .tracking(2)
                                            .foregroundColor(HydeTheme.bone)
                                        Spacer()
                                    }
                                    Text(desc)
                                        .font(.system(size: 13))
                                        .foregroundColor(HydeTheme.bone.opacity(0.75))
                                        .multilineTextAlignment(.leading)
                                }
                                .padding(14)
                                .frame(maxWidth: .infinity, minHeight: 102, alignment: .topLeading)
                                .background(vm.selectedRole == roleId ? HydeTheme.wetSlate : HydeTheme.deepSound.opacity(0.85))
                                .overlay(
                                    Rectangle().stroke(
                                        vm.selectedRole == roleId ? HydeTheme.arterial : HydeTheme.riverGrey.opacity(0.35),
                                        lineWidth: vm.selectedRole == roleId ? 2 : 1
                                    )
                                )
                            }
                        }
                    }

                    // 2. Identity + Mode Config side-by-side
                    HStack(alignment: .top, spacing: 18) {
                        VStack(alignment: .leading, spacing: 10) {
                            sectionHeader("2 · IDENTITY (YOUR COVER & SCHEDULE)")
                            let list = (vm.selectedRole == 1) ? detectiveIdentities : killerIdentities
                            ForEach(list, id: \.0) { id, title, desc in
                                Button(action: { vm.selectedIdentity = id }) {
                                    HStack {
                                        VStack(alignment: .leading, spacing: 2) {
                                            Text(title)
                                                .font(.system(size: 14, weight: .bold))
                                                .foregroundColor(HydeTheme.bone)
                                            Text(desc)
                                                .font(.system(size: 12))
                                                .foregroundColor(HydeTheme.seaFog)
                                        }
                                        Spacer()
                                        if vm.selectedIdentity == id {
                                            Image(systemName: "checkmark")
                                                .foregroundColor(HydeTheme.arterial)
                                                .font(.system(size: 13, weight: .black))
                                        }
                                    }
                                    .padding(11)
                                    .background(vm.selectedIdentity == id ? HydeTheme.wetSlate : HydeTheme.wetAsphalt)
                                    .overlay(Rectangle().stroke(
                                        vm.selectedIdentity == id ? HydeTheme.sodium : HydeTheme.riverGrey.opacity(0.25),
                                        lineWidth: 1
                                    ))
                                }
                            }
                        }
                        .frame(maxWidth: .infinity)

                        VStack(alignment: .leading, spacing: 12) {
                            if vm.selectedRole == 0 {
                                sectionHeader("3 · KILLER'S CODE (OPTIONAL RULES)")
                                LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible())], spacing: 8) {
                                    ForEach(codeOptions, id: \.0) { flag, label in
                                        let active = (vm.codeFlags & flag) != 0
                                        Button(action: {
                                            if active { vm.codeFlags &= ~flag } else { vm.codeFlags |= flag }
                                        }) {
                                            HStack(spacing: 6) {
                                                Image(systemName: active ? "checkmark.square.fill" : "square")
                                                    .foregroundColor(active ? HydeTheme.arterial : HydeTheme.seaFog)
                                                Text(label)
                                                    .font(.system(size: 12, weight: .semibold))
                                                    .foregroundColor(HydeTheme.bone)
                                                Spacer()
                                            }
                                            .padding(9)
                                            .background(active ? HydeTheme.wetSlate : HydeTheme.wetAsphalt)
                                            .overlay(Rectangle().stroke(active ? HydeTheme.arterial : HydeTheme.riverGrey.opacity(0.25), lineWidth: 1))
                                        }
                                    }
                                }
                            } else if vm.selectedRole == 1 {
                                sectionHeader("3 · ADAPTIVE KILLER DIALS")
                                VStack(alignment: .leading, spacing: 8) {
                                    Text("Cunning (cleanup & framing): \(Int(vm.killerCunning * 100))%")
                                        .font(.system(size: 12, weight: .semibold)).foregroundColor(HydeTheme.bone)
                                    Slider(value: $vm.killerCunning, in: 0.2...1.0).tint(HydeTheme.arterial)
                                    Text("Appetite (killing pace): \(Int(vm.killerAppetite * 100))%")
                                        .font(.system(size: 12, weight: .semibold)).foregroundColor(HydeTheme.bone)
                                    Slider(value: $vm.killerAppetite, in: 0.2...1.0).tint(HydeTheme.sodium)
                                }
                                .padding(12)
                                .background(HydeTheme.wetAsphalt)
                                .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.25), lineWidth: 1))
                            }

                            sectionHeader("GORE PRESENTATION & SHARED SEED")
                            HStack(spacing: 8) {
                                ForEach([(2, "Full"), (1, "Stylised"), (0, "Off")], id: \.0) { gId, gName in
                                    Button(action: { vm.selectedGoreMode = gId }) {
                                        Text("Gore: \(gName)")
                                            .font(.system(size: 12, weight: .bold))
                                            .foregroundColor(vm.selectedGoreMode == gId ? HydeTheme.bone : HydeTheme.seaFog)
                                            .padding(.horizontal, 12).padding(.vertical, 8)
                                            .background(vm.selectedGoreMode == gId ? HydeTheme.arterial : HydeTheme.wetAsphalt)
                                            .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.3), lineWidth: 1))
                                    }
                                }
                            }

                            TextField("Optional 'Solve My Murder' Seed Code (HYDE-...)", text: $vm.seedCodeInput)
                                .textFieldStyle(.plain)
                                .font(.system(size: 13, design: .monospaced))
                                .foregroundColor(HydeTheme.bone)
                                .padding(10)
                                .background(HydeTheme.wetAsphalt)
                                .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.35), lineWidth: 1))
                        }
                        .frame(maxWidth: .infinity)
                    }

                    if !vm.toastMessage.isEmpty {
                        Text(vm.toastMessage)
                            .font(.system(size: 13, weight: .semibold))
                            .foregroundColor(HydeTheme.sodium)
                    }

                    // Primary Launch Button
                    HStack {
                        Button(action: { vm.startNewLife() }) {
                            HStack(spacing: 12) {
                                Text("ENTER REDHOOK")
                                    .font(.system(size: 18, weight: .black))
                                    .tracking(4)
                                Image(systemName: "arrow.right")
                                    .font(.system(size: 16, weight: .bold))
                            }
                            .foregroundColor(HydeTheme.bone)
                            .padding(.horizontal, 34)
                            .padding(.vertical, 16)
                            .background(HydeTheme.arterial)
                            .overlay(Rectangle().stroke(HydeTheme.bone.opacity(0.35), lineWidth: 1))
                        }
                        Spacer()
                        Text("M / 18 · Adult Cast · Deterministic SimCore v2 · Zero Sexual Content")
                            .font(.system(size: 11))
                            .foregroundColor(HydeTheme.seaFog)
                    }
                    .padding(.top, 6)
                }
                .padding(32)
            }
        }
    }

    private func sectionHeader(_ text: String) -> some View {
        Text(text)
            .font(.system(size: 11, weight: .black))
            .tracking(2.2)
            .foregroundColor(HydeTheme.seaFog)
    }
}
