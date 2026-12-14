/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "ledge_guard.hpp"
#include "match_state.hpp"
#include "pc/pc.h"
#include <algorithm>
#include <cmath>

namespace a11y {

namespace {

/* The cap toward one side: 1 while the deadly end is beyond a dash's
 * reach, the dash cap within it, the walk cap close to it. */
float side_cap(const A11yFloorEnd& end, int side, const A11yMatchState& match,
    const LedgeGuardMapping& mapping, float latency, float dash_ticks) {
    if (!end.deadly) {
        return 1.0f;
    }
    const A11yYourMovement& movement = match.movement;
    /* Past the end counts as at it. */
    const float ahead = static_cast<float>(side) * (end.x - match.you.x);
    const float toward = std::max(0.0f, static_cast<float>(side) * movement.ground_velocity);
    const float close = mapping.margin + toward * latency;
    const float dash_speed = std::max(movement.dash_initial_velocity, movement.dash_max_velocity);
    const float reach = close + dash_speed * dash_ticks;
    if (ahead <= close) {
        /* Below a run's push, so a run brakes, and below the edge stop's,
         * so a walk or a brake stops at the end. */
        return std::min(
            {mapping.walk_stick, movement.run_stick - kStickGap, kEdgeStopStick - kStickGap});
    }
    if (ahead <= reach) {
        return movement.dash_stick - kStickGap;
    }
    return 1.0f;
}

const char* zone_word(float cap, const LedgeGuardZone& zone) {
    if (!zone.active || cap >= 1.0f) {
        return "free";
    }
    return cap < kEdgeStopStick - kStickGap ? "walk" : "no dash";
}

}  // namespace

LedgeGuardZone ledge_guard_zone(const A11yMatchState& match, const LedgeGuardMapping& mapping,
    int input_delay, float dash_ticks) {
    LedgeGuardZone zone;
    const A11yYourMovement& movement = match.movement;
    if (!you_in_play(match) || match.you.airborne || !match.below.found ||
        !movement.on_local_port || movement.motion == A11Y_MOTION_KNEE_BEND)
    {
        return zone;
    }
    const float latency = static_cast<float>(std::max(0, input_delay + mapping.extra_ticks));
    zone.active = true;
    zone.jump_stick = movement.jump_stick;
    zone.left = side_cap(match.below.left, -1, match, mapping, latency, dash_ticks);
    zone.right = side_cap(match.below.right, 1, match, mapping, latency, dash_ticks);
    return zone;
}

int ledge_guard_stick_x(int x, int y, bool free, const LedgeGuardZone& zone) {
    if (!zone.active || free || x == 0) {
        return x;
    }
    const int side = x > 0 ? 1 : -1;
    const float cap = side > 0 ? zone.right : zone.left;
    if (cap >= 1.0f) {
        return x;
    }
    /* The stick as the game reads it: its reach clamped to 80, then
     * divided by 80. */
    const float fx = static_cast<float>(x);
    const float fy = static_cast<float>(y);
    const float reach = std::sqrt(fx * fx + fy * fy);
    const float scale = reach > kStickRawReach ? kStickRawReach / reach : 1.0f;
    if (fy * scale / kStickRawReach >= zone.jump_stick) {
        return x;
    }
    if (std::fabs(fx) * scale / kStickRawReach <= cap) {
        return x;
    }
    /* The largest x the game reads as the cap, y kept: within the reach
     * as it is, or, when y alone would take it past the reach, where the
     * clamp brings x back to the cap. */
    const float within = cap * kStickRawReach;
    float held = within;
    if (std::sqrt(within * within + fy * fy) > kStickRawReach && cap < 1.0f) {
        held = cap * std::fabs(fy) / std::sqrt(1.0f - cap * cap);
    }
    held = std::min(held, std::fabs(fx));
    return side * static_cast<int>(std::floor(held));
}

LedgeGuard::LedgeGuard(ValueModel& model, bool log)
    : m_margin(model.group("ledge_guard", "Ledge guard")
                   .add_number(NumberSpec{"margin", "Margin",
                       "World units short of a deadly end where the ledge guard holds the stick to "
                       "a walk, beyond what your speed carries you meanwhile.",
                       "units", LedgeGuardMapping{}.margin, 0.0f, 40.0f, 1.0f})),
      m_extra_ticks(
          model.group("ledge_guard", "Ledge guard")
              .add_number(NumberSpec{"extra_ticks", "Extra ticks",
                  "Ticks the held stick is reckoned to take to reach your fighter, beyond the "
                  "input delay.",
                  "ticks", static_cast<float>(LedgeGuardMapping{}.extra_ticks), 0.0f, 20.0f,
                  1.0f})),
      m_dash_ticks(
          model.group("ledge_guard", "Ledge guard")
              .add_number(NumberSpec{"dash_ticks", "Dash ticks",
                  "A dash's length while none of yours has been seen this visit; a longer one "
                  "seen since is used instead.",
                  "ticks", LedgeGuardMapping{}.dash_ticks, 0.0f, 60.0f, 1.0f})),
      m_walk_stick(
          model.group("ledge_guard", "Ledge guard")
              .add_number(NumberSpec{"walk_stick", "Walk stick",
                  "How far the stick may push toward a deadly end close to it, 0 to 1: a walk.", "",
                  LedgeGuardMapping{}.walk_stick, 0.1f, 0.7f, 0.05f})),
      m_log(log) {}

LedgeGuardMapping LedgeGuard::mapping() const {
    LedgeGuardMapping mapping;
    mapping.margin = m_margin.value();
    mapping.extra_ticks = static_cast<int>(std::lround(m_extra_ticks.value()));
    mapping.dash_ticks = m_dash_ticks.value();
    mapping.walk_stick = m_walk_stick.value();
    return mapping;
}

void LedgeGuard::set_on(bool on) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_on == on) {
        return;
    }
    m_on = on;
    if (m_log) {
        pc_log_line("[a11y] ledge guard %s", on ? "on" : "off");
    }
    if (!on) {
        m_zone = LedgeGuardZone{};
    }
}

void LedgeGuard::tick(const A11yMatchState& match, int input_delay) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (match.running && match.movement.motion == A11Y_MOTION_DASH) {
        m_dash_seen = std::max(m_dash_seen, match.movement.motion_frame + 1.0f);
    }
    const LedgeGuardMapping map = mapping();
    LedgeGuardZone now;
    if (m_on) {
        now = ledge_guard_zone(match, map, input_delay, std::max(map.dash_ticks, m_dash_seen));
    }
    log_zone(m_zone, now);
    m_zone = now;
}

void LedgeGuard::forget() {
    std::lock_guard<std::mutex> lock(m_mutex);
    log_zone(m_zone, LedgeGuardZone{});
    m_zone = LedgeGuardZone{};
    m_dash_seen = 0.0f;
}

int LedgeGuard::stick_x(int x, int y, bool free) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return ledge_guard_stick_x(x, y, free, m_zone);
}

void LedgeGuard::log_zone(const LedgeGuardZone& was, const LedgeGuardZone& now) const {
    if (!m_log) {
        return;
    }
    /* Each side's word as it changes, not each tick's caps. */
    const char* left_was = zone_word(was.left, was);
    const char* left_now = zone_word(now.left, now);
    const char* right_was = zone_word(was.right, was);
    const char* right_now = zone_word(now.right, now);
    if (left_was != left_now || right_was != right_now) {
        pc_log_line("[a11y] ledge guard: left %s, right %s", left_now, right_now);
    }
}

}  // namespace a11y
