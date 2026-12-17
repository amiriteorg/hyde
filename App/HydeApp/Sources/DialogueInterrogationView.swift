import SwiftUI

/// Portrait dialogue, open-question topics, rumour planting, and Detective interrogation panel.
struct DialogueInterrogationView: View {
    @ObservedObject var vm: HydeGameViewModel
    let actorId: Int

    @State private var selectedAboutActorId: Int = -1
    @State private var rumourTargetId: Int = -1
    @State private var showRumourBox: Bool = false

    private var resident: HydeResidentSnapshot? {
        vm.residents.first(where: { $0.actorId == actorId })
    }

    var body: some View {
        ZStack {
            Color.black.opacity(0.68).ignoresSafeArea()
                .onTapGesture { vm.activePanel = .none }

            VStack(alignment: .leading, spacing: 14) {
                // Header portrait strip
                HStack(alignment: .center, spacing: 14) {
                    ZStack {
                        Rectangle()
                            .fill(Color(HydeTheme.outfitUIColor(resident?.outfit ?? 0)))
                            .frame(width: 64, height: 64)
                        Image(systemName: (resident?.isPolice == true) ? "shield.fill" : "person.fill")
                            .font(.system(size: 28))
                            .foregroundColor(HydeTheme.bone)
                    }
                    .overlay(Rectangle().stroke(HydeTheme.arterial, lineWidth: 2))

                    VStack(alignment: .leading, spacing: 3) {
                        Text((resident?.name ?? "Resident").uppercased())
                            .font(.system(size: 20, weight: .black))
                            .tracking(2)
                            .foregroundColor(HydeTheme.bone)
                        Text("\(resident?.roleTitle ?? "") · Age \(resident?.age ?? 21) · \(resident?.activity ?? "")")
                            .font(.system(size: 12, weight: .semibold))
                            .foregroundColor(HydeTheme.sodium)
                    }

                    Spacer()

                    // Composure & Suspicion meters
                    VStack(alignment: .trailing, spacing: 5) {
                        meterRow("COMPOSURE", value: resident?.composure ?? 1, color: HydeTheme.stationTube)
                        meterRow("SUSPICION", value: resident?.suspicionOfPlayer ?? 0, color: HydeTheme.arterial)
                    }

                    Button(action: { vm.activePanel = .none }) {
                        Image(systemName: "xmark")
                            .font(.system(size: 15, weight: .black))
                            .foregroundColor(HydeTheme.bone)
                            .frame(width: 36, height: 36)
                            .background(HydeTheme.wetSlate)
                    }
                }

                // Dialogue response box
                VStack(alignment: .leading, spacing: 8) {
                    Text(vm.activeDialogueReply?.text ?? resident?.voiceSample ?? "...")
                        .font(.system(size: 16, weight: .medium))
                        .foregroundColor(HydeTheme.bone)
                        .fixedSize(horizontal: false, vertical: true)

                    if let tell = vm.activeDialogueReply?.tellHint, !tell.isEmpty {
                        HStack(spacing: 6) {
                            Image(systemName: "exclamationmark.triangle.fill")
                            Text("TELL: \(tell)")
                                .font(.system(size: 12, weight: .bold))
                        }
                        .foregroundColor(HydeTheme.sodium)
                    }

                    if vm.activeDialogueReply?.confessed == true {
                        let isFalse = vm.activeDialogueReply?.falseConfession == true
                        Text(isFalse ? "CONFESSION UNDER EXTREME PRESSURE — VERIFY PHYSICAL EVIDENCE!" : "SUSPECT CONFESSED!")
                            .font(.system(size: 12, weight: .black))
                            .foregroundColor(HydeTheme.bone)
                            .padding(.horizontal, 10).padding(.vertical, 6)
                            .background(isFalse ? HydeTheme.sodium : HydeTheme.arterial)
                    }
                }
                .padding(14)
                .frame(maxWidth: .infinity, alignment: .leading)
                .background(HydeTheme.wetAsphalt)
                .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.4), lineWidth: 1))

                // Open-Question Topics
                Text("ASK ABOUT...")
                    .font(.system(size: 10, weight: .black)).tracking(2).foregroundColor(HydeTheme.seaFog)

                HStack(spacing: 8) {
                    topicButton("Whereabouts / Alibi") { vm.askQuestion(actorId: actorId, topic: 0) }
                    topicButton("Crime Scene / Place") { vm.askQuestion(actorId: actorId, topic: 2) }
                    topicButton("Press Secret") { vm.askQuestion(actorId: actorId, topic: 3) }
                    topicButton("City Rumours") { vm.askQuestion(actorId: actorId, topic: 4) }
                }

                // Ask about another specific named resident OR spread a rumour!
                HStack(spacing: 10) {
                    Menu {
                        ForEach(vm.residents.filter { $0.isNamed && $0.actorId != actorId }, id: \.actorId) { other in
                            Button(other.name) {
                                selectedAboutActorId = other.actorId
                                vm.askQuestion(actorId: actorId, topic: 1, aboutActorId: other.actorId)
                            }
                        }
                    } label: {
                        Label("Ask About a Resident...", systemImage: "person.2.fill")
                            .font(.system(size: 12, weight: .bold))
                            .foregroundColor(HydeTheme.bone)
                            .padding(.horizontal, 12).padding(.vertical, 9)
                            .background(HydeTheme.wetSlate)
                            .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.45), lineWidth: 1))
                    }

                    Menu {
                        ForEach(vm.residents.filter { $0.isNamed && $0.actorId != actorId }, id: \.actorId) { target in
                            Button("Spread rumour about \(target.name)") {
                                let claim = (target.stringId == "det_frank_dolan")
                                    ? "Frank Dolan was suspended twice for illegal searches"
                                    : "Saw \(target.name) acting shady near the crime scene after midnight"
                                vm.spreadRumour(listenerId: actorId, aboutId: target.actorId, claim: claim)
                            }
                        }
                    } label: {
                        Label("Spread Rumour (Social Sabotage)", systemImage: "bubble.left.and.exclamationmark.bubble.right.fill")
                            .font(.system(size: 12, weight: .bold))
                            .foregroundColor(HydeTheme.sodium)
                            .padding(.horizontal, 12).padding(.vertical, 9)
                            .background(HydeTheme.deepSound)
                            .overlay(Rectangle().stroke(HydeTheme.sodium.opacity(0.6), lineWidth: 1))
                    }
                }

                // Detective Mode Interrogation Tactics
                if vm.selectedRole == 1 {
                    Divider().background(HydeTheme.riverGrey.opacity(0.3))
                    Text("INTERROGATION TACTICS (PRESSURE VS. COMPOSURE)")
                        .font(.system(size: 10, weight: .black)).tracking(2).foregroundColor(HydeTheme.arterial)

                    HStack(spacing: 8) {
                        interrogateButton("PRESS", color: HydeTheme.arterial) { vm.interrogate(actorId: actorId, tactic: 0) }
                        interrogateButton("BLUFF", color: HydeTheme.sodium) { vm.interrogate(actorId: actorId, tactic: 2) }
                        interrogateButton("EMPATHIZE", color: HydeTheme.wetSlate) { vm.interrogate(actorId: actorId, tactic: 3) }
                        interrogateButton("SILENCE", color: HydeTheme.uniformNavy) { vm.interrogate(actorId: actorId, tactic: 4) }

                        Menu {
                            let collected = vm.evidence.filter { $0.collectedByPlayer }
                            if collected.isEmpty {
                                Text("No bagged evidence yet")
                            } else {
                                ForEach(collected, id: \.evidenceId) { ev in
                                    Button(ev.summary) {
                                        vm.interrogate(actorId: actorId, tactic: 1, evidenceId: ev.evidenceId)
                                    }
                                }
                            }
                        } label: {
                            Text("PRESENT EVIDENCE")
                                .font(.system(size: 11, weight: .black))
                                .foregroundColor(HydeTheme.bone)
                                .padding(.horizontal, 12).padding(.vertical, 9)
                                .background(HydeTheme.arterial)
                        }
                    }
                }
            }
            .padding(22)
            .frame(maxWidth: 740)
            .background(HydeTheme.deepSound)
            .overlay(Rectangle().stroke(HydeTheme.arterial.opacity(0.7), lineWidth: 2))
        }
    }

    private func topicButton(_ title: String, action: @escaping () -> Void) -> some View {
        Button(action: action) {
            Text(title)
                .font(.system(size: 12, weight: .bold))
                .foregroundColor(HydeTheme.bone)
                .padding(.horizontal, 12).padding(.vertical, 9)
                .frame(maxWidth: .infinity)
                .background(HydeTheme.wetSlate)
                .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.4), lineWidth: 1))
        }
    }

    private func interrogateButton(_ title: String, color: Color, action: @escaping () -> Void) -> some View {
        Button(action: action) {
            Text(title)
                .font(.system(size: 11, weight: .black))
                .tracking(1)
                .foregroundColor(HydeTheme.bone)
                .padding(.horizontal, 12).padding(.vertical, 9)
                .background(color)
        }
    }

    private func meterRow(_ label: String, value: Float, color: Color) -> some View {
        HStack(spacing: 6) {
            Text(label).font(.system(size: 9, weight: .black)).foregroundColor(HydeTheme.seaFog)
            ZStack(alignment: .leading) {
                Rectangle().fill(HydeTheme.wetSlate).frame(width: 84, height: 6)
                Rectangle().fill(color).frame(width: 84 * CGFloat(max(0, min(1, value))), height: 6)
            }
        }
    }
}
