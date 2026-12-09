// SPDX-License-Identifier: MIT
// Offline tests for the noble button layout (core/vr/ButtonLayout): physical Y as B, physical B as the left trigger, the physical
// left trigger as Y, each press keeping the meaning it began with.

#include "core/vr/ButtonLayout.hpp"

#include <cstdio>

namespace {

int gFailures = 0;

void Check(bool ok, char const* what, int line) {
    if (!ok) {
        std::printf("FAIL tests/ButtonLayoutTests.cpp line %d: %s\n", line, what);
        ++gFailures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

namespace bl = mevr::vr::button_layout;
using mevr::vr::controllers::State;

State Sample() {
    State s;
    s.active = true;
    return s;
}

constexpr std::uint32_t kAll = bl::kYIsB | bl::kBIsLT | bl::kLTIsY;

void Moves() {
    bl::Latch latch;
    State s = Sample();
    // Nothing pressed: nothing changes.
    State out = bl::Apply(s, kAll, latch);
    CHECK(!out.left.secondary && !out.right.secondary && out.left.trigger == 0.0f);

    // Y -> B.
    s.left.secondary = true;
    out = bl::Apply(s, kAll, latch);
    CHECK(out.right.secondary && !out.left.secondary);
    s.left.secondary = false;
    out = bl::Apply(s, kAll, latch);
    CHECK(!out.right.secondary && !out.left.secondary);

    // B -> the left trigger, fully pulled while held.
    s.right.secondary = true;
    out = bl::Apply(s, kAll, latch);
    CHECK(out.left.trigger == 1.0f && !out.right.secondary);
    s.right.secondary = false;
    out = bl::Apply(s, kAll, latch);
    CHECK(out.left.trigger == 0.0f && !out.right.secondary);

    // The left trigger -> Y, from half way; it isn't a trigger then.
    s.left.trigger = 0.4f;
    out = bl::Apply(s, kAll, latch);
    CHECK(!out.left.secondary && out.left.trigger == 0.4f);  // not pressed yet: an unmoved light touch keeps its trigger
    s.left.trigger = 0.8f;
    out = bl::Apply(s, kAll, latch);
    CHECK(out.left.secondary && out.left.trigger == 0.0f);
    s.left.trigger = 0.35f;  // still above the release point
    out = bl::Apply(s, kAll, latch);
    CHECK(out.left.secondary && out.left.trigger == 0.0f);
    s.left.trigger = 0.1f;
    out = bl::Apply(s, kAll, latch);
    CHECK(!out.left.secondary);
}

void PressesKeepTheirMeaning() {
    bl::Latch latch;
    State s = Sample();
    // A Y press that began unmoved stays Y when the move is allowed half-way.
    s.left.secondary = true;
    State out = bl::Apply(s, 0, latch);
    CHECK(out.left.secondary && !out.right.secondary);
    out = bl::Apply(s, kAll, latch);
    CHECK(out.left.secondary && !out.right.secondary);
    s.left.secondary = false;
    bl::Apply(s, kAll, latch);
    // A B press that began moved stays the trigger when the move is withdrawn half-way.
    s.right.secondary = true;
    out = bl::Apply(s, kAll, latch);
    CHECK(out.left.trigger == 1.0f && !out.right.secondary);
    out = bl::Apply(s, 0, latch);
    CHECK(out.left.trigger == 1.0f && !out.right.secondary);
    s.right.secondary = false;
    out = bl::Apply(s, 0, latch);
    CHECK(out.left.trigger == 0.0f);
    // Nothing allowed: the controllers as they are.
    s.right.secondary = true;
    s.left.trigger = 0.9f;
    out = bl::Apply(s, 0, latch);
    CHECK(out.right.secondary && out.left.trigger == 0.9f && !out.left.secondary);
    // Inactive: the latch forgets.
    s.active = false;
    bl::Apply(s, kAll, latch);
    CHECK(!latch.bDown && !latch.ltDown);
}

void Wish() {
    bl::SetWish(kAll, 1000);
    CHECK(bl::Allowed(1000) == kAll);
    CHECK(bl::Allowed(1000 + bl::kWishFreshMs) == kAll);
    CHECK(bl::Allowed(1001 + bl::kWishFreshMs) == 0);
    CHECK(bl::Allowed(999) == 0);
    bl::SetWish(0, 0);
    CHECK(bl::Allowed(5) == 0);
}

} // namespace

int RunButtonLayoutTests() {
    gFailures = 0;
    Moves();
    PressesKeepTheirMeaning();
    Wish();
    std::printf("button layout tests: %s\n", gFailures == 0 ? "ok" : "FAILED");
    return gFailures;
}
