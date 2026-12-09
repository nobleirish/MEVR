// SPDX-License-Identifier: MIT
#pragma once

#include "core/vr/Controllers.hpp"

#include <cstdint>

// The "noble" button layout (nobleirish's fork; [Controls] layout = noble): the controls of his earlier ME2 VR add-on (v31) on
// top of MEVR's own features, by moving which PHYSICAL button reaches which of MEVR's LOGICAL buttons, on foot only:
//
//   physical            logical (MEVR's feature)
//   Y        (left)  -> B      the reload (game/Reload's bButton)
//   B        (right) -> LT     the game's weapon wheel at the hand (game/SquadWeapons), held while B is held
//   LT       (left)  -> Y      the squad's arc (game/SquadPlace): hold, point, let go; double-tap calls the squad back
//   X        (left)  -> X      the power wheel (unchanged; game/PowerWheel adds the slowed time and the cast on the pick)
//
// The mod says each tick which moves are allowed now (on foot in VR, no wheel holding the left hand, the left trigger not the
// biotics' focus...) through HostServices v53 setButtonLayout; the host keeps that wish while it's fresh (kWishFreshMs) and
// applies it to the PHYSICAL sample it publishes, before the roles' order (core/vr/Handedness). Each press keeps the meaning it
// began with until it's released (Latch), so a press never changes its button half-way. Game-independent; tested offline.
namespace mevr::vr::button_layout {

inline constexpr std::uint32_t kYIsB = 1;    // physical Y reaches the mod as B (the reload)
inline constexpr std::uint32_t kBIsLT = 2;   // physical B reaches the mod as the left trigger (the weapon wheel)
inline constexpr std::uint32_t kLTIsY = 4;   // physical left trigger reaches the mod as Y (the squad's arc)

inline constexpr float kTriggerDown = 0.5f;  // the physical left trigger counts as pressed from here
inline constexpr float kTriggerUp = 0.3f;    // ...and as released below this

struct Latch {
    bool yDown = false, yMoved = false;
    bool bDown = false, bMoved = false;
    bool ltDown = false, ltMoved = false;
};

// The physical sample with the allowed moves applied (`allowed`: the k... bits). A press that began moved stays moved until it's
// released, whatever `allowed` says meanwhile; one that began unmoved stays unmoved.
controllers::State Apply(controllers::State const& physical, std::uint32_t allowed, Latch& latch);

// The host's copy of the mod's wish (HostServices::setButtonLayout), any thread. Allowed() is 0 once the wish is older than
// kWishFreshMs (the mod stopped ticking: a load, the mod reloading), so the buttons are the controllers' own again.
inline constexpr std::uint64_t kWishFreshMs = 1500;
void SetWish(std::uint32_t allowed, std::uint64_t nowMs);
std::uint32_t Allowed(std::uint64_t nowMs);

// The host's render thread: Apply with the fresh wish and the host's own latch.
controllers::State ApplyWish(controllers::State const& physical, std::uint64_t nowMs);

} // namespace mevr::vr::button_layout
