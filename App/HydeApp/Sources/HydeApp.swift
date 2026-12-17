import SwiftUI

@main
struct HydeApp: App {
    @StateObject private var vm = HydeGameViewModel()

    var body: some Scene {
        WindowGroup {
            HydeRootView(vm: vm)
                .preferredColorScheme(.dark)
                .statusBarHidden(true)
        }
    }
}

struct HydeRootView: View {
    @ObservedObject var vm: HydeGameViewModel

    var body: some View {
        ZStack {
            if vm.screen == .title {
                TitleScreenView(vm: vm)
            } else {
                RedhookSceneViewRepresentable(viewModel: vm)
                    .ignoresSafeArea()

                if !vm.cinemaHudHidden {
                    GameHUDView(vm: vm)
                }

                switch vm.activePanel {
                case .none:
                    EmptyView()
                case .dialogue(let actorId):
                    DialogueInterrogationView(vm: vm, actorId: actorId)
                case .corkboard:
                    CorkboardJournalView(vm: vm)
                case .phone:
                    PhoneCityFeedView(vm: vm)
                case .disguiseWheel:
                    DisguiseAndGearOverlayView(vm: vm)
                }

                if vm.endingRaw != 0 {
                    EndingOverlayView(vm: vm)
                }
            }
        }
        .background(HydeTheme.deepSound.ignoresSafeArea())
    }
}
