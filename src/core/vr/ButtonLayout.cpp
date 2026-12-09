// SPDX-License-Identifier: MIT
#include "core/vr/ButtonLayout.hpp"

#include <algorithm>
#include <atomic>

namespace mevr::vr::button_layout {
namespace {

std::atomic<std::uint32_t> gWish{0};
std::atomic<std::uint64_t> gWishMs{0};
Latch gHostLatch;  // the host's render thread only

// One press's meaning: decided when it goes down, kept until it's released.
bool Step(bool down, bool& wasDown, bool& moved, bool allowed) {
    if (down && !wasDown) {
        moved = allowed;
    } else if (!down) {
        moved = false;
    }
    wasDown = down;
    return down && moved;
}

} // namespace

controllers::State Apply(controllers::State const& physical, std::uint32_t allowed, Latch& latch) {
    controllers::State out = physical;
    if (!physical.active) {
        latch = {};
        return out;
    }
    controllers::Hand const& l = physical.left;
    controllers::Hand const& r = physical.right;
    bool const y = Step(l.secondary, latch.yDown, latch.yMoved, (allowed & kYIsB) != 0);
    bool const b = Step(r.secondary, latch.bDown, latch.bMoved, (allowed & kBIsLT) != 0);
    bool const ltPressed = latch.ltDown ? l.trigger > kTriggerUp : l.trigger >= kTriggerDown;
    bool const lt = Step(ltPressed, latch.ltDown, latch.ltMoved, (allowed & kLTIsY) != 0);

    // Each moved press leaves its own button and becomes the other's; an unmoved press keeps its button.
    bool const yStays = l.secondary && !latch.yMoved;
    bool const bStays = r.secondary && !latch.bMoved;
    out.left.secondary = yStays || lt;               // Y: its own unmoved press, or the trigger moved to it
    out.right.secondary = bStays || y;               // B: its own unmoved press, or Y moved to it
    float trigger = latch.ltMoved ? 0.0f : l.trigger;  // the trigger moved to Y reaches nothing as a trigger
    if (b) {
        trigger = 1.0f;                              // B moved to the trigger: fully pulled while held
    }
    out.left.trigger = std::clamp(trigger, 0.0f, 1.0f);
    if (latch.ltMoved) {
        out.left.triggerTouch = false;               // the index finger's rest isn't a pinch of the moved trigger
    }
    return out;
}

void SetWish(std::uint32_t allowed, std::uint64_t nowMs) {
    gWish.store(allowed, std::memory_order_relaxed);
    gWishMs.store(nowMs, std::memory_order_relaxed);
}

std::uint32_t Allowed(std::uint64_t nowMs) {
    std::uint64_t const at = gWishMs.load(std::memory_order_relaxed);
    if (at == 0 || nowMs < at || nowMs - at > kWishFreshMs) {
        return 0;
    }
    return gWish.load(std::memory_order_relaxed);
}

controllers::State ApplyWish(controllers::State const& physical, std::uint64_t nowMs) {
    return Apply(physical, Allowed(nowMs), gHostLatch);
}

} // namespace mevr::vr::button_layout
