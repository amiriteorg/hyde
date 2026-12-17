import SwiftUI

/// In-world smartphone: The Redhook Ledger, @redhook_whisper gossip/viral feed, Full Redhook Map, and System/Save/Gore settings.
struct PhoneCityFeedView: View {
    @ObservedObject var vm: HydeGameViewModel
    @State private var tab: Int = 0

    var body: some View {
        ZStack {
            Color.black.opacity(0.72).ignoresSafeArea()
                .onTapGesture { vm.activePanel = .none }

            VStack(spacing: 0) {
                HStack {
                    Text("REDHOOK PHONE & CITY FEED")
                        .font(.system(size: 18, weight: .black))
                        .tracking(2.5)
                        .foregroundColor(HydeTheme.bone)
                    Spacer()
                    Text(vm.clockText)
                        .font(.system(size: 12, weight: .bold, design: .monospaced))
                        .foregroundColor(HydeTheme.sodium)
                    Button(action: { vm.activePanel = .none }) {
                        Image(systemName: "xmark")
                            .font(.system(size: 14, weight: .black))
                            .foregroundColor(HydeTheme.bone)
                            .frame(width: 34, height: 34)
                            .background(HydeTheme.wetSlate)
                    }
                }
                .padding(16)
                .background(HydeTheme.deepSound)

                // Tab bar
                HStack(spacing: 2) {
                    tabBtn(0, "THE LEDGER")
                    tabBtn(1, "@WHISPER FEED")
                    tabBtn(2, "REDHOOK MAP")
                    tabBtn(3, "LOG & SYSTEM")
                }
                .background(HydeTheme.wetAsphalt)

                ScrollView {
                    VStack(alignment: .leading, spacing: 12) {
                        if tab == 0 {
                            ledgerTab
                        } else if tab == 1 {
                            gossipTab
                        } else if tab == 2 {
                            mapTab
                        } else {
                            systemTab
                        }
                    }
                    .padding(18)
                }
            }
            .frame(maxWidth: 820, maxHeight: 620)
            .background(HydeTheme.wetAsphalt)
            .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.6), lineWidth: 2))
        }
    }

    private func tabBtn(_ idx: Int, _ title: String) -> some View {
        Button(action: { tab = idx }) {
            Text(title)
                .font(.system(size: 11, weight: .black))
                .tracking(1.4)
                .foregroundColor(tab == idx ? HydeTheme.bone : HydeTheme.seaFog)
                .frame(maxWidth: .infinity)
                .padding(.vertical, 11)
                .background(tab == idx ? HydeTheme.arterial : HydeTheme.deepSound)
        }
    }

    private var ledgerTab: some View {
        VStack(alignment: .leading, spacing: 10) {
            HStack {
                Text("THE REDHOOK LEDGER")
                    .font(.system(size: 16, weight: .black)).tracking(2).foregroundColor(HydeTheme.bone)
                Spacer()
                Text("PRESS PRESSURE: \(Int(vm.pressPressure * 100))%")
                    .font(.system(size: 11, weight: .black)).foregroundColor(HydeTheme.arterial)
            }
            ForEach(Array(vm.pressFeed.enumerated()), id: \.offset) { _, art in
                VStack(alignment: .leading, spacing: 5) {
                    Text(art.timestamp.uppercased())
                        .font(.system(size: 10, weight: .bold, design: .monospaced)).foregroundColor(HydeTheme.seaFog)
                    Text(art.headline)
                        .font(.system(size: 15, weight: .black)).foregroundColor(HydeTheme.bone)
                    Text(art.body)
                        .font(.system(size: 13)).foregroundColor(HydeTheme.bone.opacity(0.8))
                }
                .padding(12).frame(maxWidth: .infinity, alignment: .leading)
                .background(HydeTheme.deepSound)
                .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.3), lineWidth: 1))
            }
        }
    }

    private var gossipTab: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("CORLISS CAMPUS & WATERFRONT FEED")
                .font(.system(size: 11, weight: .black)).tracking(1.6).foregroundColor(HydeTheme.sodium)
            ForEach(Array(vm.gossipFeed.enumerated()), id: \.offset) { _, post in
                VStack(alignment: .leading, spacing: 5) {
                    HStack {
                        Text(post.author).font(.system(size: 12, weight: .black)).foregroundColor(HydeTheme.sodium)
                        if post.isViralVideo {
                            Text("VIRAL VIDEO")
                                .font(.system(size: 9, weight: .black))
                                .foregroundColor(HydeTheme.bone)
                                .padding(.horizontal, 6).padding(.vertical, 2)
                                .background(HydeTheme.arterial)
                        }
                        Spacer()
                        Text(post.timestamp).font(.system(size: 10, design: .monospaced)).foregroundColor(HydeTheme.seaFog)
                    }
                    Text(post.text).font(.system(size: 13)).foregroundColor(HydeTheme.bone)
                }
                .padding(12).frame(maxWidth: .infinity, alignment: .leading)
                .background(HydeTheme.deepSound)
            }
        }
    }

    private var mapTab: some View {
        VStack(alignment: .leading, spacing: 10) {
            Text("CINEMA VISTAS — EXPLORE EVERY DISTRICT OF REDHOOK")
                .font(.system(size: 11, weight: .black)).tracking(1.4).foregroundColor(HydeTheme.arterial)

            ScrollView(.horizontal, showsIndicators: false) {
                HStack(spacing: 8) {
                    ForEach([
                        ("corliss", "Corliss Clock Tower"),
                        ("rooftop", "Rooftop Skyline"),
                        ("ashgrove", "Ashgrove Brownstones"),
                        ("park", "Ravenhill Bridge"),
                        ("precinct", "Precinct & Towers"),
                        ("diner", "Sal's Diner"),
                        ("waterfront", "Blackwater Ferry"),
                        ("subway", "Subway Line")
                    ], id: \.0) { vid, title in
                        Button(title) {
                            vm.applyWorldVista(vid, hideHud: false)
                            vm.activePanel = .none
                        }
                        .font(.system(size: 11, weight: .black))
                        .foregroundColor(HydeTheme.bone)
                        .padding(.horizontal, 10).padding(.vertical, 8)
                        .background(HydeTheme.uniformNavy)
                        .overlay(Rectangle().stroke(HydeTheme.sodium.opacity(0.5), lineWidth: 1))
                    }
                }
            }

            Text("REDHOOK DISTRICTS — TAP ANY LOCATION TO WALK / TRANSIT THERE")
                .font(.system(size: 11, weight: .black)).tracking(1.4).foregroundColor(HydeTheme.sodium)

            LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible())], spacing: 8) {
                ForEach(vm.zones.filter { $0.zoneId != "redhook_avenue" }, id: \.zoneId) { z in
                    Button(action: { vm.fastTravelToZone(z.zoneId) }) {
                        HStack {
                            VStack(alignment: .leading, spacing: 2) {
                                Text(z.name)
                                    .font(.system(size: 13, weight: .bold))
                                    .foregroundColor(HydeTheme.bone)
                                HStack(spacing: 6) {
                                    Text(z.isRooftop ? "ROOFTOP" : (z.isIndoor ? "INTERIOR" : "STREET"))
                                        .font(.system(size: 9, weight: .black))
                                        .foregroundColor(HydeTheme.seaFog)
                                    if z.fearLevel > 0.3 {
                                        Text("FEAR \(Int(z.fearLevel * 100))%")
                                            .font(.system(size: 9, weight: .black))
                                            .foregroundColor(HydeTheme.arterial)
                                    }
                                }
                            }
                            Spacer()
                            Image(systemName: "arrow.right")
                                .font(.system(size: 12, weight: .bold))
                                .foregroundColor(HydeTheme.sodium)
                        }
                        .padding(10)
                        .background(HydeTheme.deepSound)
                        .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.35), lineWidth: 1))
                    }
                }
            }
        }
    }

    private var systemTab: some View {
        VStack(alignment: .leading, spacing: 14) {
            Text("SAVE, GORE & ACCESSIBILITY")
                .font(.system(size: 11, weight: .black)).tracking(1.6).foregroundColor(HydeTheme.sodium)

            HStack(spacing: 10) {
                Button("SAVE LIFE NOW") {
                    vm.saveLifeToDisk()
                    vm.showToast("Saved snapshot + action log (v2).")
                }
                .font(.system(size: 12, weight: .black)).foregroundColor(HydeTheme.bone)
                .padding(.horizontal, 14).padding(.vertical, 10).background(HydeTheme.uniformNavy)

                Button("RETURN TO TITLE") {
                    vm.saveLifeToDisk()
                    vm.activePanel = .none
                    vm.screen = .title
                }
                .font(.system(size: 12, weight: .black)).foregroundColor(HydeTheme.bone)
                .padding(.horizontal, 14).padding(.vertical, 10).background(HydeTheme.arterial)
            }

            HStack(spacing: 8) {
                Text("GORE PRESENTATION (RENDER ONLY):").font(.system(size: 11, weight: .bold)).foregroundColor(HydeTheme.seaFog)
                ForEach([(2, "Full"), (1, "Stylised"), (0, "Off")], id: \.0) { gId, name in
                    Button(name) { vm.updateGoreMode(gId) }
                        .font(.system(size: 11, weight: .black))
                        .foregroundColor(vm.goreMode == gId ? HydeTheme.bone : HydeTheme.seaFog)
                        .padding(.horizontal, 10).padding(.vertical, 6)
                        .background(vm.goreMode == gId ? HydeTheme.arterial : HydeTheme.deepSound)
                }
            }

            HStack(spacing: 8) {
                Text("DAY LENGTH:").font(.system(size: 11, weight: .bold)).foregroundColor(HydeTheme.seaFog)
                ForEach([(0.5, "Slower (60m)"), (1.0, "Standard (30m)"), (2.0, "Fast (15m)")], id: \.0) { sp, name in
                    Button(name) { vm.daySpeedMultiplier = sp }
                        .font(.system(size: 11, weight: .black))
                        .foregroundColor(vm.daySpeedMultiplier == sp ? HydeTheme.deepSound : HydeTheme.seaFog)
                        .padding(.horizontal, 10).padding(.vertical, 6)
                        .background(vm.daySpeedMultiplier == sp ? HydeTheme.sodium : HydeTheme.deepSound)
                }
            }

            Text("RECENT CITY EVENTS")
                .font(.system(size: 11, weight: .black)).tracking(1.6).foregroundColor(HydeTheme.seaFog)
            ForEach(Array(vm.eventLog.prefix(12).enumerated()), id: \.offset) { _, ev in
                HStack(alignment: .top, spacing: 8) {
                    Text(ev.timestamp).font(.system(size: 10, design: .monospaced)).foregroundColor(HydeTheme.seaFog)
                    Text(ev.text).font(.system(size: 12)).foregroundColor(HydeTheme.bone)
                }
            }
        }
    }
}

/// Quick Disguise & Inventory Wheel (D-Pad Down / HUD button).
struct DisguiseAndGearOverlayView: View {
    @ObservedObject var vm: HydeGameViewModel

    var body: some View {
        ZStack {
            Color.black.opacity(0.68).ignoresSafeArea()
                .onTapGesture { vm.activePanel = .none }

            VStack(alignment: .leading, spacing: 14) {
                HStack {
                    Text("DISGUISE & INVENTORY")
                        .font(.system(size: 18, weight: .black)).tracking(2.5).foregroundColor(HydeTheme.bone)
                    Spacer()
                    Button(action: { vm.activePanel = .none }) {
                        Image(systemName: "xmark").foregroundColor(HydeTheme.bone)
                            .frame(width: 32, height: 32).background(HydeTheme.wetSlate)
                    }
                }

                Text("UNLOCKED DISGUISES (CHANGING CLOTHES CLEARS BLOOD STAINS)")
                    .font(.system(size: 10, weight: .black)).tracking(1.4).foregroundColor(HydeTheme.sodium)
                LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible())], spacing: 8) {
                    ForEach(vm.unlockedDisguises, id: \.self) { raw in
                        Button(action: { vm.equipDisguise(raw) }) {
                            HStack {
                                Circle().fill(Color(HydeTheme.outfitUIColor(raw))).frame(width: 12, height: 12)
                                Text(HydeTheme.disguiseLabel(raw))
                                    .font(.system(size: 13, weight: .bold)).foregroundColor(HydeTheme.bone)
                                Spacer()
                                if vm.disguiseRaw == raw {
                                    Text("WORN").font(.system(size: 9, weight: .black)).foregroundColor(HydeTheme.sodium)
                                }
                            }
                            .padding(10).background(HydeTheme.deepSound)
                            .overlay(Rectangle().stroke(vm.disguiseRaw == raw ? HydeTheme.sodium : HydeTheme.riverGrey.opacity(0.3), lineWidth: 1))
                        }
                    }
                }

                Text("CARRIED ITEMS & TOOLS")
                    .font(.system(size: 10, weight: .black)).tracking(1.4).foregroundColor(HydeTheme.seaFog)
                if vm.inventoryProps.isEmpty {
                    Text("No props carried yet. Pick up knives, bleach, gloves, or disguises across Redhook.")
                        .font(.system(size: 12)).foregroundColor(HydeTheme.seaFog)
                } else {
                    ForEach(vm.inventoryProps, id: \.propId) { item in
                        Button(action: { vm.equipProp(item.propId) }) {
                            HStack {
                                VStack(alignment: .leading, spacing: 2) {
                                    Text(item.name).font(.system(size: 13, weight: .bold)).foregroundColor(HydeTheme.bone)
                                    Text(item.desc).font(.system(size: 11)).foregroundColor(HydeTheme.seaFog)
                                }
                                Spacer()
                                if vm.equippedPropId == item.propId {
                                    Text("EQUIPPED").font(.system(size: 9, weight: .black)).foregroundColor(HydeTheme.arterial)
                                }
                            }
                            .padding(10).background(HydeTheme.deepSound)
                        }
                    }
                }
            }
            .padding(20)
            .frame(maxWidth: 620)
            .background(HydeTheme.wetAsphalt)
            .overlay(Rectangle().stroke(HydeTheme.sodium.opacity(0.6), lineWidth: 2))
        }
    }
}
