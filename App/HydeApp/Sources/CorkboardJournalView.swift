import SwiftUI

/// Detective Corkboard (spatial cards + red contradiction / gold 3-chain threads + Lab/Warrants/Arrest)
/// AND Killer Murder Journal (learned routines, Code tracker, Heat stage, Retire as Ghost, Seed Code).
struct CorkboardJournalView: View {
    @ObservedObject var vm: HydeGameViewModel

    var body: some View {
        ZStack {
            Color.black.opacity(0.76).ignoresSafeArea()
                .onTapGesture { vm.activePanel = .none }

            VStack(spacing: 0) {
                // Top Bar
                HStack {
                    VStack(alignment: .leading, spacing: 2) {
                        Text(vm.selectedRole == 1 ? "DETECTIVE CORKBOARD" : "KILLER JOURNAL")
                            .font(.system(size: 22, weight: .black))
                            .tracking(3)
                            .foregroundColor(HydeTheme.bone)
                        Text(vm.selectedRole == 1
                             ? "Tap two cards to tie a thread · Contradictions pulse arterial red · Means+Motive+Opportunity turns GOLD"
                             : "Double-life schedules, Killer's Code, active Police Heat & disposal routes")
                            .font(.system(size: 12))
                            .foregroundColor(HydeTheme.seaFog)
                    }
                    Spacer()
                    Button(action: { vm.activePanel = .none }) {
                        Label("CLOSE", systemImage: "xmark")
                            .font(.system(size: 12, weight: .black))
                            .foregroundColor(HydeTheme.bone)
                            .padding(.horizontal, 14).padding(.vertical, 8)
                            .background(HydeTheme.wetSlate)
                    }
                }
                .padding(18)
                .background(HydeTheme.deepSound)

                Divider().background(HydeTheme.arterial)

                if vm.selectedRole == 1 {
                    detectiveCorkboardBody
                } else {
                    killerJournalBody
                }
            }
            .frame(maxWidth: 1060, maxHeight: 680)
            .background(HydeTheme.wetAsphalt)
            .overlay(Rectangle().stroke(HydeTheme.arterial, lineWidth: 2))
        }
    }

    private var detectiveCorkboardBody: some View {
        HStack(spacing: 0) {
            // LEFT 65%: Spatial Corkboard Pin & Thread Canvas
            GeometryReader { geo in
                ZStack {
                    // Dark cork / slate board grid
                    HydeTheme.deepSound.opacity(0.95)
                    Canvas { ctx, size in
                        // Subtle pinboard grid
                        for x in stride(from: 0, to: size.width, by: 40) {
                            var p = Path()
                            p.move(to: CGPoint(x: x, y: 0))
                            p.addLine(to: CGPoint(x: x, y: size.height))
                            ctx.stroke(p, with: .color(HydeTheme.wetSlate.opacity(0.28)), lineWidth: 1)
                        }
                        for y in stride(from: 0, to: size.height, by: 40) {
                            var p = Path()
                            p.move(to: CGPoint(x: 0, y: y))
                            p.addLine(to: CGPoint(x: size.width, y: y))
                            ctx.stroke(p, with: .color(HydeTheme.wetSlate.opacity(0.28)), lineWidth: 1)
                        }

                        // Draw threads between pinned cards
                        for th in vm.threads {
                            guard let p1 = vm.pins.first(where: { $0.pinId == th.fromPin }),
                                  let p2 = vm.pins.first(where: { $0.pinId == th.toPin }) else { continue }
                            var line = Path()
                            line.move(to: CGPoint(x: CGFloat(p1.boardX) * size.width, y: CGFloat(p1.boardY) * size.height))
                            line.addLine(to: CGPoint(x: CGFloat(p2.boardX) * size.width, y: CGFloat(p2.boardY) * size.height))
                            let col: Color = th.isGoldChain ? HydeTheme.lantern : (th.isContradiction ? HydeTheme.arterial : HydeTheme.bone.opacity(0.65))
                            ctx.stroke(line, with: .color(col), lineWidth: th.isGoldChain ? 3.5 : 2.2)
                        }
                    }

                    if vm.pins.isEmpty {
                        VStack(spacing: 8) {
                            Image(systemName: "pin.slash").font(.system(size: 32)).foregroundColor(HydeTheme.seaFog)
                            Text("Board is empty. Inspect crime scenes, spray Luminol, or interview residents to pin cards.")
                                .font(.system(size: 14)).foregroundColor(HydeTheme.seaFog)
                                .multilineTextAlignment(.center).frame(maxWidth: 360)
                        }
                    }

                    ForEach(vm.pins, id: \.pinId) { pin in
                        let selected = (vm.selectedPinForLinking == pin.pinId)
                        Button(action: { vm.handlePinTap(pin.pinId) }) {
                            VStack(alignment: .leading, spacing: 3) {
                                HStack(spacing: 4) {
                                    Circle()
                                        .fill(pin.category == "person" ? HydeTheme.arterial : HydeTheme.chainRoleColor(pin.chainRole))
                                        .frame(width: 7, height: 7)
                                    Text(pin.category == "person" ? "SUSPECT" : HydeTheme.chainRoleLabel(pin.chainRole))
                                        .font(.system(size: 9, weight: .black))
                                        .foregroundColor(HydeTheme.deepSound.opacity(0.75))
                                }
                                Text(pin.label)
                                    .font(.system(size: 11, weight: .heavy))
                                    .foregroundColor(HydeTheme.deepSound)
                                    .lineLimit(2)
                                Text(pin.detail)
                                    .font(.system(size: 9))
                                    .foregroundColor(HydeTheme.wetSlate)
                                    .lineLimit(2)
                            }
                            .padding(8)
                            .frame(width: 150, alignment: .leading)
                            .background(HydeTheme.bone)
                            .overlay(Rectangle().stroke(selected ? HydeTheme.lantern : HydeTheme.arterial, lineWidth: selected ? 3 : 1))
                            .shadow(color: .black.opacity(0.45), radius: 5, y: 3)
                        }
                        .position(x: CGFloat(pin.boardX) * geo.size.width, y: CGFloat(pin.boardY) * geo.size.height)
                    }
                }
            }

            Divider().background(HydeTheme.riverGrey.opacity(0.4))

            // RIGHT 35%: Lab Queue, Warrants & Arrest Panel
            ScrollView {
                VStack(alignment: .leading, spacing: 14) {
                    Text("CITY FORENSICS LAB (POLITICAL CAPITAL: \(Int(vm.politicalCapital * 100))%)")
                        .font(.system(size: 10, weight: .black)).tracking(1.4).foregroundColor(HydeTheme.sodium)

                    let bagged = vm.evidence.filter { $0.collectedByPlayer }
                    if bagged.isEmpty {
                        Text("Bag physical traces at crime scenes to send to Dr. Isaac Brandt's lab.")
                            .font(.system(size: 12)).foregroundColor(HydeTheme.seaFog)
                    } else {
                        ForEach(bagged, id: \.evidenceId) { ev in
                            VStack(alignment: .leading, spacing: 4) {
                                Text(ev.summary).font(.system(size: 12, weight: .bold)).foregroundColor(HydeTheme.bone)
                                Text(ev.forensicDetail).font(.system(size: 10)).foregroundColor(HydeTheme.seaFog)
                                if ev.labAnalyzed {
                                    Text("LAB COMPLETE").font(.system(size: 9, weight: .black)).foregroundColor(HydeTheme.stationTube)
                                } else if ev.submittedToLab {
                                    Text("IN LAB QUEUE...").font(.system(size: 9, weight: .black)).foregroundColor(HydeTheme.sodium)
                                } else {
                                    HStack(spacing: 6) {
                                        Button("Queue (12h)") { vm.submitToLab(evidenceId: ev.evidenceId, priority: false) }
                                            .font(.system(size: 10, weight: .bold)).foregroundColor(HydeTheme.bone)
                                            .padding(.horizontal, 8).padding(.vertical, 4).background(HydeTheme.wetSlate)
                                        Button("Priority (3h)") { vm.submitToLab(evidenceId: ev.evidenceId, priority: true) }
                                            .font(.system(size: 10, weight: .bold)).foregroundColor(HydeTheme.deepSound)
                                            .padding(.horizontal, 8).padding(.vertical, 4).background(HydeTheme.sodium)
                                    }
                                }
                            }
                            .padding(8).frame(maxWidth: .infinity, alignment: .leading)
                            .background(HydeTheme.deepSound)
                        }
                    }

                    Divider().background(HydeTheme.riverGrey.opacity(0.3))
                    Text("WARRANTS & FORMAL ARREST")
                        .font(.system(size: 10, weight: .black)).tracking(1.4).foregroundColor(HydeTheme.arterial)

                    ForEach(vm.residents.filter { $0.isNamed && !$0.isPolice && $0.state == 0 }, id: \.actorId) { r in
                        HStack {
                            VStack(alignment: .leading, spacing: 1) {
                                Text(r.name).font(.system(size: 12, weight: .bold)).foregroundColor(HydeTheme.bone)
                                Text(r.roleTitle).font(.system(size: 10)).foregroundColor(HydeTheme.seaFog)
                            }
                            Spacer()
                            if !r.hasWarrant {
                                Button("Warrant") { vm.requestWarrant(actorId: r.actorId) }
                                    .font(.system(size: 10, weight: .bold)).foregroundColor(HydeTheme.sodium)
                                    .padding(.horizontal, 7).padding(.vertical, 4)
                                    .background(HydeTheme.deepSound)
                            }
                            Button("ARREST") { vm.accuseSuspect(actorId: r.actorId) }
                                .font(.system(size: 10, weight: .black)).foregroundColor(HydeTheme.bone)
                                .padding(.horizontal, 8).padding(.vertical, 4)
                                .background(HydeTheme.arterial)
                        }
                        .padding(7)
                        .background(HydeTheme.deepSound.opacity(0.8))
                    }
                }
                .padding(14)
            }
            .frame(width: 340)
        }
    }

    private var killerJournalBody: some View {
        ScrollView {
            HStack(alignment: .top, spacing: 18) {
                // Left: Double life, Code & Police Pressure
                VStack(alignment: .leading, spacing: 12) {
                    Text("DOUBLE LIFE & CODE")
                        .font(.system(size: 11, weight: .black)).tracking(2).foregroundColor(HydeTheme.sodium)

                    VStack(alignment: .leading, spacing: 6) {
                        Text("Kills committed: \(vm.killsCommitted)").font(.system(size: 13, weight: .bold)).foregroundColor(HydeTheme.bone)
                        Text("Code upheld: \(vm.codeAdherences) · Broken: \(vm.codeViolations)").font(.system(size: 12)).foregroundColor(HydeTheme.seaFog)
                        Text("City Heat: \(vm.heatName) · Press: \(Int(vm.pressPressure * 100))%").font(.system(size: 12)).foregroundColor(HydeTheme.arterial)
                        Text("Det. Frank Dolan Hunch: \(Int(vm.dolanSuspicion * 100))%").font(.system(size: 12)).foregroundColor(HydeTheme.sodium)
                        Text("Daily obligation (\(vm.obligationZone)): \(vm.obligationDone ? "Completed" : "Pending")")
                            .font(.system(size: 12)).foregroundColor(vm.obligationDone ? HydeTheme.stationTube : HydeTheme.sodium)
                    }
                    .padding(12).frame(maxWidth: .infinity, alignment: .leading).background(HydeTheme.deepSound)

                    Text("DISPOSAL & COVER ROUTES")
                        .font(.system(size: 11, weight: .black)).tracking(2).foregroundColor(HydeTheme.seaFog)
                    Text("• Pier 2 Deep River Drop — current takes body (tide may return on Day 3)\n• Unfinished Tower Open Concrete Pour — permanent before morning pour\n• Pier 1 Industrial Cold Store — slows time-of-death window\n• Closed Subway Ghost Station — forgotten tunnel alcove\n• Ashgrove Corner Store Bleach — hides blood from naked eye (not luminol!)")
                        .font(.system(size: 12)).foregroundColor(HydeTheme.bone.opacity(0.85))
                        .padding(12).background(HydeTheme.deepSound)

                    HStack(spacing: 10) {
                        Button("STOP KILLING (THE GHOST)") { vm.retireAsGhost() }
                            .font(.system(size: 11, weight: .black)).foregroundColor(HydeTheme.bone)
                            .padding(.horizontal, 12).padding(.vertical, 10).background(HydeTheme.uniformNavy)

                        Button("FAST-FORWARD 4H") { vm.advanceHours(4) }
                            .font(.system(size: 11, weight: .black)).foregroundColor(HydeTheme.deepSound)
                            .padding(.horizontal, 12).padding(.vertical, 10).background(HydeTheme.sodium)
                    }

                    Text("SOLVE MY MURDER SEED CODE")
                        .font(.system(size: 10, weight: .black)).tracking(1.6).foregroundColor(HydeTheme.seaFog)
                    Text(vm.exportSeedCode())
                        .font(.system(size: 13, weight: .bold, design: .monospaced))
                        .foregroundColor(HydeTheme.bone)
                        .padding(10).frame(maxWidth: .infinity, alignment: .leading)
                        .background(HydeTheme.deepSound)
                }
                .frame(maxWidth: .infinity)

                // Right: Target Dossiers & Learned Schedules
                VStack(alignment: .leading, spacing: 10) {
                    Text("REDHOOK RESIDENTS & TARGETS")
                        .font(.system(size: 11, weight: .black)).tracking(2).foregroundColor(HydeTheme.arterial)

                    ForEach(vm.residents.filter { $0.isNamed }, id: \.actorId) { r in
                        HStack {
                            VStack(alignment: .leading, spacing: 2) {
                                Text(r.name + (r.state == 2 ? " [DECEASED]" : (r.state == 6 ? " [EXPELLED]" : "")))
                                    .font(.system(size: 13, weight: .bold))
                                    .foregroundColor(r.state == 0 ? HydeTheme.bone : HydeTheme.arterial)
                                Text("\(r.roleTitle) · Now: \(r.zoneId) (\(r.activity))")
                                    .font(.system(size: 11)).foregroundColor(HydeTheme.seaFog)
                            }
                            Spacer()
                            if r.scheduleLearned {
                                Text("TRACKED")
                                    .font(.system(size: 9, weight: .black))
                                    .foregroundColor(HydeTheme.sodium)
                                    .padding(.horizontal, 6).padding(.vertical, 3)
                                    .background(HydeTheme.wetSlate)
                            }
                        }
                        .padding(9).background(HydeTheme.deepSound)
                    }
                }
                .frame(maxWidth: .infinity)
            }
            .padding(18)
        }
    }
}
