// SPDX-License-Identifier: MIT
#include "game/ButtonLayout.hpp"

#include "core/Ini.hpp"
#include "core/Log.hpp"
#include "core/vr/ButtonLayout.hpp"
#include "core/vr/Controllers.hpp"
#include "core/vr/SettingsFile.hpp"
#include "engine/SettingsFile.hpp"
#include "game/HeadTracking.hpp"
#include "game/PowerWheel.hpp"
#include "game/SquadPowerWheel.hpp"
#include "game/SquadWeapons.hpp"

#include <Windows.h>

#include <algorithm>
#include <cctype>
#include <format>
#include <string>

namespace mevr::game::button_layout {
namespace {

namespace bl = vr::button_layout;

bool gNoble = true;  // the fork's default
float gSlowTime = 0.15f;
bool gCastOnPick = true;
std::uint64_t gSettingsAtMs = 0;
bool gTold = false;
std::uint32_t gAllowed = 0;
std::uint32_t gLoggedAllowed = 0xFFFFFFFFu;
std::string gWhy = "not run yet";

void RefreshSettings() {
    std::uint64_t const now = GetTickCount64();
    if (gSettingsAtMs != 0 && now - gSettingsAtMs < 1000) {
        return;
    }
    gSettingsAtMs = now;
    ini::Loaded const loaded = vr::settings_file::Load(engine::SettingsFile());
    bool noble = true;
    if (auto const v = ini::Get(loaded.file, "Controls", "layout")) {
        std::string s = *v;
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        noble = s.find("mevr") == std::string::npos && s != "0";
    }
    float slow = 0.15f;
    if (auto const v = ini::GetNumber(loaded.file, "Controls", "slowTime")) {
        slow = static_cast<float>(std::clamp(*v, 0.05, 1.0));
    }
    bool cast = true;
    if (auto const v = ini::GetNumber(loaded.file, "Controls", "castOnPick")) {
        cast = *v != 0.0;
    }
    if (!gTold || noble != gNoble || slow != gSlowTime || cast != gCastOnPick) {
        gTold = true;
        log::Info("button layout: {} ([Controls] layout); power wheel: time at {:.2f} while open, {} on the pick", noble
            ? "noble (Y reload, B weapon wheel, left trigger squad arc, X power wheel)"
            : "MEVR's own (X power wheel, Y squad arc, B reload, left trigger weapon wheel)", noble ? slow : 1.0f,
            noble && cast ? "cast" : "equipped");
    }
    gNoble = noble;
    gSlowTime = slow;
    gCastOnPick = cast;
}

} // namespace

void Tick(double /*deltaSeconds*/, Link const& link) {
    RefreshSettings();
    std::uint32_t allowed = 0;
    auto const mode = head_tracking::GameMode();
    bool const onFoot = mode && *mode == 0;
    vr::controllers::State const controllers = vr::controllers::Latest();
    if (!gNoble) {
        gWhy = "layout = mevr";
    } else if (link.setButtonLayout == nullptr) {
        gWhy = "the host is older than services v53";
    } else if (!onFoot) {
        gWhy = "not on foot";
    } else if (link.menuOpen) {
        gWhy = "a menu is open";
    } else if (!controllers.active) {
        gWhy = "the controllers aren't active";
    } else {
        gWhy = "on foot";
        bool const leftTriggerBusy = power_wheel::LeftTriggerClaimed() || power_wheel::OwnsLeftHand();
        allowed |= bl::kYIsB;  // the reload: B is never the game's on foot
        if (!leftTriggerBusy && !squad_power_wheel::IsOpen()) {
            allowed |= bl::kBIsLT;  // the weapon wheel
        }
        if (!leftTriggerBusy && !squad_weapons::IsOpen() && !squad_power_wheel::IsOpen()) {
            allowed |= bl::kLTIsY;  // the squad's arc
        }
    }
    gAllowed = allowed;
    if (allowed != gLoggedAllowed) {
        gLoggedAllowed = allowed;
        log::Info("button layout: moves now {}{}{}{} ({})", allowed == 0 ? "none" : "",
            (allowed & bl::kYIsB) != 0 ? "Y->reload " : "", (allowed & bl::kBIsLT) != 0 ? "B->weapon wheel " : "",
            (allowed & bl::kLTIsY) != 0 ? "LT->squad arc" : "", gWhy);
    }
    if (link.setButtonLayout != nullptr) {
        link.setButtonLayout(allowed);
    }
}

bool Noble() {
    RefreshSettings();
    return gNoble;
}

float SlowTime() {
    RefreshSettings();
    return gNoble ? gSlowTime : 1.0f;
}

bool CastOnPick() {
    RefreshSettings();
    return gNoble && gCastOnPick;
}

std::string StatusJson() {
    return std::format(R"({{"noble": {}, "allowed": {}, "why": "{}", "slowTime": {:.2f}, "castOnPick": {}}})", gNoble ? "true" : "false",
        gAllowed, gWhy, gSlowTime, gCastOnPick ? "true" : "false");
}

void Shutdown(Link const& link) {
    if (link.setButtonLayout != nullptr) {
        link.setButtonLayout(0);
    }
    gAllowed = 0;
}

} // namespace mevr::game::button_layout
