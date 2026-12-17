import SwiftUI

/// Post-mortem Ending screen showing how the life ended + exportable "Solve My Murder" seed code.
struct EndingOverlayView: View {
    @ObservedObject var vm: HydeGameViewModel

    var body: some View {
        ZStack {
            Color.black.opacity(0.86).ignoresSafeArea()

            VStack(alignment: .leading, spacing: 18) {
                HStack(spacing: 10) {
                    Rectangle().fill(HydeTheme.arterial).frame(width: 28, height: 3)
                    Text("LIFE ENDED · \(vm.clockText.uppercased())")
                        .font(.system(size: 12, weight: .black))
                        .tracking(2.4)
                        .foregroundColor(HydeTheme.seaFog)
                }

                Text(vm.endingTitle.uppercased())
                    .font(.system(size: 46, weight: .black))
                    .tracking(4)
                    .foregroundColor(HydeTheme.bone)

                Text(vm.endingSummary)
                    .font(.system(size: 17, weight: .medium))
                    .foregroundColor(HydeTheme.bone.opacity(0.88))
                    .fixedSize(horizontal: false, vertical: true)

                Divider().background(HydeTheme.riverGrey.opacity(0.35))

                HStack(spacing: 24) {
                    statBlock("FINAL HEAT", vm.heatName)
                    statBlock("KILLS", "\(vm.killsCommitted)")
                    statBlock("CODE UPHELD", "\(vm.codeAdherences)")
                    statBlock("CODE BROKEN", "\(vm.codeViolations)")
                }

                VStack(alignment: .leading, spacing: 4) {
                    Text("SHARE THIS SEED ('SOLVE MY MURDER')")
                        .font(.system(size: 10, weight: .black)).tracking(1.6).foregroundColor(HydeTheme.sodium)
                    Text(vm.exportSeedCode())
                        .font(.system(size: 14, weight: .bold, design: .monospaced))
                        .foregroundColor(HydeTheme.bone)
                        .padding(10)
                        .background(HydeTheme.deepSound)
                        .overlay(Rectangle().stroke(HydeTheme.riverGrey.opacity(0.4), lineWidth: 1))
                }

                HStack(spacing: 12) {
                    Button(action: { vm.screen = .title }) {
                        Text("START A NEW LIFE")
                            .font(.system(size: 15, weight: .black))
                            .tracking(2)
                            .foregroundColor(HydeTheme.bone)
                            .padding(.horizontal, 24)
                            .padding(.vertical, 14)
                            .background(HydeTheme.arterial)
                    }
                }
            }
            .padding(32)
            .frame(maxWidth: 680, alignment: .leading)
            .background(HydeTheme.wetAsphalt)
            .overlay(Rectangle().stroke(HydeTheme.arterial, lineWidth: 2))
        }
    }

    private func statBlock(_ label: String, _ value: String) -> some View {
        VStack(alignment: .leading, spacing: 2) {
            Text(label).font(.system(size: 10, weight: .black)).foregroundColor(HydeTheme.seaFog)
            Text(value).font(.system(size: 15, weight: .heavy)).foregroundColor(HydeTheme.bone)
        }
    }
}
