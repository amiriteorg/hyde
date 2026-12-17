#include "HydeWorld.h"

#include <iostream>
#include <string>

using namespace hyde;

int main(int argc, char** argv) {
    WorldConfig cfg;
    cfg.seed = 20261215ULL;
    cfg.role = Role::Killer;
    cfg.identity = Identity::CorlissStudent;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--detective") {
            cfg.role = Role::Detective;
            cfg.identity = Identity::RookieDetective;
        } else if (arg == "--free") {
            cfg.role = Role::FreeLife;
        } else if (arg == "--seed" && i + 1 < argc) {
            cfg.seed = std::stoull(argv[++i]);
        }
    }

    HydeWorld w;
    w.Init(cfg);

    std::cout << "=== HYDE: REDHOOK (Headless SimCore CLI) ===\n";
    std::cout << "Seed Code: " << w.ExportSeedCode() << "\n";
    std::cout << "Clock: " << FormatSimClock(w.Now()) << " | Weather: " << WeatherName(w.Weather()) << "\n";
    std::cout << "Role: " << RoleName(w.Config().role) << " (" << IdentityName(w.Config().identity) << ")\n";
    std::cout << "Zone: " << w.Player().currentZoneId << " | Heat: " << HeatName(w.Police().heat) << "\n";
    std::cout << "Residents: " << w.Residents().size() << " | Props: " << w.Props().size()
              << " | Cameras: " << w.Cameras().size() << "\n";

    auto actions = w.GetAvailableActionsNearPlayer(12.0f);
    std::cout << "\nNearby contextual actions:\n";
    for (const auto& a : actions) {
        std::cout << "  - " << a.label << " (" << a.subtitle << ")\n";
    }
    if (cfg.role == Role::Detective) {
        auto fair = w.VerifyCaseFairness();
        std::cout << "\nFairness Guard: " << (fair.isFair ? "FAIR" : "UNFAIR") << " [" << fair.summary << "]\n";
    }
    return 0;
}
