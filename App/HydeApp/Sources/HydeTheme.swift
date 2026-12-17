import SwiftUI
import UIKit

enum HydeTheme {
    // Redhook & Blackwater Cove official GDD hex palette (strictly NO neon/cyberpunk)
    static let deepSound   = Color(hex: 0x0E1A22)
    static let wetAsphalt  = Color(hex: 0x1B2126)
    static let wetSlate    = Color(hex: 0x2B3640)
    static let brownstone  = Color(hex: 0x5A3B2E)
    static let riverGrey   = Color(hex: 0x5F6D73)
    static let seaFog      = Color(hex: 0x6E7F8A)
    static let uniformNavy = Color(hex: 0x1F2A4A)
    static let bone        = Color(hex: 0xD9D2C3)
    static let stationTube = Color(hex: 0xC9D3CF)
    static let sodium      = Color(hex: 0xD98E2B)
    static let lantern     = Color(hex: 0xE8A33D)
    static let parkRust    = Color(hex: 0x9C4A1A)
    static let arterial    = Color(hex: 0x9E1B1B)
    static let luminolGlow = Color(hex: 0x45D9F5) // Forensic chemical luminescence only

    static func uiColor(_ hex: UInt32, alpha: CGFloat = 1.0) -> UIColor {
        let r = CGFloat((hex >> 16) & 0xFF) / 255.0
        let g = CGFloat((hex >> 8) & 0xFF) / 255.0
        let b = CGFloat(hex & 0xFF) / 255.0
        return UIColor(red: r, green: g, blue: b, alpha: alpha)
    }

    static func outfitUIColor(_ outfitRaw: Int) -> UIColor {
        switch outfitRaw {
        case 1: return uiColor(0x1F2A4A) // Corliss Navy Uniform
        case 2: return uiColor(0x283038) // Night Porter Charcoal Coat
        case 3: return uiColor(0xC97D1A) // Hi-Vis Construction Vest
        case 4: return uiColor(0x3B4C3F) // Courier Delivery Jacket
        case 5: return uiColor(0x17243D) // Ashgrove Precinct Uniform
        case 6: return uiColor(0x12161A) // Dark Hooded Raincoat
        default: return uiColor(0x4A423A) // Civilian Trench
        }
    }

    static func disguiseLabel(_ raw: Int) -> String {
        switch raw {
        case 0: return "Civilian Trench"
        case 1: return "Corliss Blazer"
        case 2: return "Night Porter Coat"
        case 3: return "Hi-Vis Construction"
        case 4: return "Courier Jacket"
        case 5: return "Precinct Uniform"
        case 6: return "Dark Rain Hood"
        default: return "Civilian Trench"
        }
    }

    static func chainRoleLabel(_ raw: Int) -> String {
        switch raw {
        case 1: return "MEANS"
        case 2: return "MOTIVE"
        case 3: return "OPPORTUNITY"
        default: return "CLUE"
        }
    }

    static func chainRoleColor(_ raw: Int) -> Color {
        switch raw {
        case 1: return arterial
        case 2: return sodium
        case 3: return stationTube
        default: return seaFog
        }
    }
}

extension Color {
    init(hex: UInt32, alpha: Double = 1.0) {
        let r = Double((hex >> 16) & 0xFF) / 255.0
        let g = Double((hex >> 8) & 0xFF) / 255.0
        let b = Double(hex & 0xFF) / 255.0
        self.init(.sRGB, red: r, green: g, blue: b, opacity: alpha)
    }
}
