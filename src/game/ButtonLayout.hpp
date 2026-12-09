// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>

// The noble button layout on the mod's side (nobleirish's fork; core/vr/ButtonLayout moves the buttons in the host). Settings
// `[Controls]` in the game's MEVR.ini:
//   layout = noble      noble: Y reloads, B holds the weapon wheel, the left trigger sends the squad (hold, point, let go;
//                       double-tap calls them back), X the power wheel with time slowed and the power cast as you pick it.
//                       mevr: MEVR's own buttons (X power wheel, Y squad arc, B reload, left trigger weapon wheel).
//   slowTime = 0.15     the world's speed while the power wheel is open (noble layout); 1 keeps it running.
//   castOnPick = 1      noble layout: letting go of X on a power casts it at once (at what your left hand or gun points at,
//                       else the nearest enemy you look at); 0: it's only equipped, and a push of the left hand casts it.
// Each tick (after the features that claim the left hand) the mod tells the host which moves are allowed now: on foot in VR,
// no menu, and only while no wheel or biotic focus holds the button the move would take. Logs `button layout:`. Game thread.
namespace mevr::game::button_layout {

struct Link {
    void (*setButtonLayout)(std::uint32_t allowed) = nullptr;  // the host's (null: an older host; MEVR's own buttons)
    bool menuOpen = false;
};
void Tick(double deltaSeconds, Link const& link);

// The settings (read once a second).
bool Noble();
float SlowTime();      // 1: off
bool CastOnPick();

std::string StatusJson();
void Shutdown(Link const& link);

} // namespace mevr::game::button_layout
