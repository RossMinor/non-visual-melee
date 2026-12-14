/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The ledge guard against hand-written match snapshots on Final
 * Destination's floor as measured (docs/a11y/gameplay-state.md, "Sizes
 * measured"): free in the middle, no dash within a dash's reach of a deadly
 * end, a walk close to it, the close zone widening with your speed toward
 * the end, nothing held on a platform's safe end, in the air, on a jump's
 * way, while paused or out, or on another controller; the raw stick as the
 * game reads it, a tap jump and the free buttons let through; and the
 * guard's own switch, forgetting and the dash it learns. Its own
 * pc_log_line. */
#include "ledge_guard.hpp"
#include "test_match_snapshot.hpp"
#include "value_model.hpp"
#include <cassert>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <iostream>

extern "C" void pc_log_line(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    std::vprintf(fmt, args);
    va_end(args);
    std::printf("\n");
}

namespace {

using namespace match_test;
using a11y::LedgeGuardMapping;
using a11y::LedgeGuardZone;

bool near(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}

/* The game's stick thresholds as its common data holds them. */
constexpr float kDashStick = 0.8f;
constexpr float kRunStick = 0.62f;
constexpr float kJumpStick = 0.6625f;
/* The caps they make with the default mapping. */
constexpr float kNoDash = kDashStick - a11y::kStickGap;
constexpr float kWalk = 0.5f;

/* Final Destination's deadly ends. */
constexpr float kRightEnd = 85.6f;
constexpr float kLeftEnd = -85.6f;

/* You standing at x on Final Destination's main floor, a fighter whose
 * dash starts at 2 and reaches 2.2, on controller 1. */
A11yMatchState standing(float x) {
    A11yMatchState match{};
    match.running = true;
    match.you = fighter(0, x, 0.0f);
    match.below.found = true;
    match.below.line = 1;
    match.below.left = A11yFloorEnd{kLeftEnd, 0.0f, true};
    match.below.right = A11yFloorEnd{kRightEnd, 0.0f, true};
    match.stage = final_destination();
    A11yYourMovement& movement = match.movement;
    movement.on_local_port = true;
    movement.dash_initial_velocity = 2.0f;
    movement.dash_max_velocity = 2.2f;
    movement.dash_stick = kDashStick;
    movement.run_stick = kRunStick;
    movement.jump_stick = kJumpStick;
    return match;
}

/* Offline: the stick read now reaches the fighter on the next tick. */
LedgeGuardZone zone(const A11yMatchState& match, float dash_ticks = 20.0f) {
    return a11y::ledge_guard_zone(match, LedgeGuardMapping{}, 1, dash_ticks);
}

/* With the defaults standing still: the close zone is the margin, 5 units,
 * and the dash's reach 2.2 a tick for 20 ticks beyond it, to 49. */
void free_in_the_middle() {
    const LedgeGuardZone z = zone(standing(0.0f));
    assert(z.active);
    assert(near(z.left, 1.0f) && near(z.right, 1.0f));
    assert(near(z.jump_stick, kJumpStick));
    /* Just beyond the reach on the right. */
    assert(near(zone(standing(kRightEnd - 49.5f)).right, 1.0f));
}

void no_dash_within_a_dash_of_the_end() {
    LedgeGuardZone z = zone(standing(kRightEnd - 48.5f));
    assert(near(z.right, kNoDash));
    assert(near(z.left, 1.0f));
    z = zone(standing(kLeftEnd + 20.0f));
    assert(near(z.left, kNoDash));
    assert(near(z.right, 1.0f));
}

void walk_close_to_the_end() {
    LedgeGuardZone z = zone(standing(kRightEnd - 4.5f));
    assert(near(z.right, kWalk));
    /* At the end and past it count alike. */
    assert(near(zone(standing(kRightEnd)).right, kWalk));
    assert(near(zone(standing(kRightEnd + 1.0f)).right, kWalk));
    z = zone(standing(kLeftEnd + 2.0f));
    assert(near(z.left, kWalk));
}

/* A run's push lower than the walk's: the walk cap goes below it, so the
 * run still brakes. */
void walk_cap_stays_below_a_run() {
    A11yMatchState match = standing(kRightEnd - 2.0f);
    match.movement.run_stick = 0.4f;
    assert(near(zone(match).right, 0.4f - a11y::kStickGap));
}

/* Running right at 2 a tick, 4 ticks reckoned (the delay and 3 more):
 * the close zone grows by 8 to 13 units, the reach to 57. Running left,
 * the right side keeps its standing zones. */
void speed_toward_the_end_widens_the_zones() {
    A11yMatchState match = standing(kRightEnd - 12.0f);
    assert(near(zone(match).right, kNoDash));
    match.movement.ground_velocity = 2.0f;
    assert(near(zone(match).right, kWalk));
    match = standing(kRightEnd - 56.0f);
    assert(near(zone(match).right, 1.0f));
    match.movement.ground_velocity = 2.0f;
    assert(near(zone(match).right, kNoDash));
    match = standing(kRightEnd - 12.0f);
    match.movement.ground_velocity = -2.0f;
    assert(near(zone(match).right, kNoDash));
}

/* Online, a delay of 3 more ticks: 2 a tick toward the end adds 6. */
void the_netplay_delay_widens_the_close_zone() {
    A11yMatchState match = standing(kRightEnd - 18.0f);
    match.movement.ground_velocity = 2.0f;
    assert(near(a11y::ledge_guard_zone(match, LedgeGuardMapping{}, 1, 20.0f).right, kNoDash));
    assert(near(a11y::ledge_guard_zone(match, LedgeGuardMapping{}, 4, 20.0f).right, kWalk));
}

void a_longer_dash_reaches_further() {
    const A11yMatchState match = standing(kRightEnd - 60.0f);
    assert(near(zone(match, 20.0f).right, 1.0f));
    assert(near(zone(match, 30.0f).right, kNoDash));
}

void a_safe_end_holds_nothing() {
    A11yMatchState match = standing(kRightEnd - 2.0f);
    match.below.right.deadly = false;
    const LedgeGuardZone z = zone(match);
    assert(z.active);
    assert(near(z.right, 1.0f));
}

void nothing_held_off_the_ground_or_out_of_play() {
    A11yMatchState match = standing(kRightEnd - 2.0f);
    match.you.airborne = true;
    assert(!zone(match).active);
    match = standing(kRightEnd - 2.0f);
    match.movement.motion = A11Y_MOTION_KNEE_BEND;
    assert(!zone(match).active);
    match = standing(kRightEnd - 2.0f);
    match.paused = true;
    assert(!zone(match).active);
    match = standing(kRightEnd - 2.0f);
    match.you.out = true;
    assert(!zone(match).active);
    match = standing(kRightEnd - 2.0f);
    match.you.can_move = false;
    assert(!zone(match).active);
    match = standing(kRightEnd - 2.0f);
    match.movement.on_local_port = false;
    assert(!zone(match).active);
    match = standing(kRightEnd - 2.0f);
    match.below.found = false;
    assert(!zone(match).active);
    match = standing(kRightEnd - 2.0f);
    match.running = false;
    assert(!zone(match).active);
}

/* How the game reads a raw stick's x: its reach clamped to 80, divided by
 * 80. */
float game_x(int x, int y) {
    const float reach = std::sqrt(static_cast<float>(x * x + y * y));
    const float scale = reach > 80.0f ? 80.0f / reach : 1.0f;
    return static_cast<float>(x) * scale / 80.0f;
}

LedgeGuardZone walk_right() {
    return zone(standing(kRightEnd - 2.0f));
}

void the_stick_is_held_to_the_cap() {
    const LedgeGuardZone z = walk_right();
    /* A full push right, as a keyboard gives it. */
    int x = a11y::ledge_guard_stick_x(127, 0, false, z);
    assert(x == 40);
    assert(game_x(x, 0) <= kWalk);
    /* A push already under the cap is left alone. */
    assert(a11y::ledge_guard_stick_x(30, 0, false, z) == 30);
    /* Away from the end, left alone. */
    assert(a11y::ledge_guard_stick_x(-127, 0, false, z) == -127);
    assert(a11y::ledge_guard_stick_x(0, 0, false, z) == 0);
    /* Down and right, past the reach: the clamp is reckoned with. */
    x = a11y::ledge_guard_stick_x(100, -70, false, z);
    assert(game_x(x, -70) <= kWalk + 1e-4f);
    assert(game_x(x, -70) > kWalk - 0.02f);
    /* The no-dash cap: just under the dash's push. */
    const LedgeGuardZone no_dash = zone(standing(kRightEnd - 30.0f));
    x = a11y::ledge_guard_stick_x(127, 0, false, no_dash);
    assert(game_x(x, 0) <= kNoDash);
    assert(game_x(x, 0) > kNoDash - 0.02f);
}

void jumps_and_attacks_go_through() {
    const LedgeGuardZone z = walk_right();
    assert(a11y::ledge_guard_stick_x(127, 0, true, z) == 127);
    /* Up and right, past the tap jump's push. */
    assert(a11y::ledge_guard_stick_x(80, 80, false, z) == 80);
    /* Up a little and right: held. */
    assert(a11y::ledge_guard_stick_x(127, 20, false, z) < 127);
}

void an_inactive_zone_holds_nothing() {
    assert(a11y::ledge_guard_stick_x(127, 0, false, LedgeGuardZone{}) == 127);
}

/* The guard as the hooks drive it: off, it holds nothing; on, the tick's
 * zone; a dash longer than the default seen widens the reach; forgetting
 * drops the zone and the dash. */
void the_guard_follows_its_switch_and_learns_a_dash() {
    a11y::ValueModel model;
    model.group("ledge_guard", "Ledge guard")
        .add_switch(a11y::SwitchSpec{"on", "Ledge guard", "", false, true});
    a11y::LedgeGuard guard(model, true);
    const A11yMatchState close = standing(kRightEnd - 2.0f);
    guard.tick(close, 1);
    assert(guard.stick_x(127, 0, false) == 127);
    guard.set_on(true);
    guard.tick(close, 1);
    assert(guard.stick_x(127, 0, false) == 40);

    /* 60 units out: beyond a 20-tick dash's reach. */
    const A11yMatchState far = standing(kRightEnd - 60.0f);
    guard.tick(far, 1);
    assert(guard.stick_x(127, 0, false) == 127);
    /* A dash of 30 ticks seen. */
    A11yMatchState dashing = standing(0.0f);
    dashing.movement.motion = A11Y_MOTION_DASH;
    dashing.movement.motion_frame = 29.0f;
    guard.tick(dashing, 1);
    guard.tick(far, 1);
    assert(guard.stick_x(127, 0, false) < 127);

    guard.forget();
    assert(guard.stick_x(127, 0, false) == 127);
    guard.tick(far, 1);
    assert(guard.stick_x(127, 0, false) == 127);

    guard.tick(close, 1);
    guard.set_on(false);
    assert(guard.stick_x(127, 0, false) == 127);
}

}  // namespace

int main() {
    free_in_the_middle();
    no_dash_within_a_dash_of_the_end();
    walk_close_to_the_end();
    walk_cap_stays_below_a_run();
    speed_toward_the_end_widens_the_zones();
    the_netplay_delay_widens_the_close_zone();
    a_longer_dash_reaches_further();
    a_safe_end_holds_nothing();
    nothing_held_off_the_ground_or_out_of_play();
    the_stick_is_held_to_the_cap();
    jumps_and_attacks_go_through();
    an_inactive_zone_holds_nothing();
    the_guard_follows_its_switch_and_learns_a_dash();
    std::cout << "ledge_guard: all tests passed\n";
    return 0;
}
