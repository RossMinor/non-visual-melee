/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The ledge guard (ADR-0013, primer docs/a11y/ledge-guard.md): while you
 * are on the ground, it holds back your stick's push toward a deadly end of
 * the floor under you, so you cannot run or walk off it; once you jump, it
 * lets go. It writes nothing but the stick: the game's own rules stop you.
 *
 * The game stops a fighter at the end of a floor in most of its ground
 * states (walking, braking, standing) unless the stick is pushed toward the
 * end past three quarters (mpColl_8004A678_Floor). A dash or a run goes over
 * whatever the stick does. So the guard works in two zones:
 * - Within a dash's reach of the end, it keeps the stick just short of the
 *   push that starts a dash, so no dash starts toward the end; you walk.
 * - Close to the end, it holds the stick to a walk's push, below a run's and
 *   below three quarters, so a run brakes and a walk stops and teeters.
 * The stick pushed up for a tap jump, or the jump, attack or special
 * buttons, go through untouched, and so does everything while a jump is on
 * its way.
 *
 * Its zones come from the match snapshot after each tick; its hooks hold the
 * stick back as the game, or the netplay code, reads the local controller
 * (pc_a11y_pad_read), so online the peer receives the held stick as the
 * player's own (the same as steering, ADR-0004). */
#pragma once
#include "game_access.h"
#include "value_model.hpp"
#include <mutex>

namespace a11y {

/* The stick's raw scale: the pad library clamps the stick's reach to 80 and
 * divides by 80 (HSD_PadClampCheck3 with gmmain.c's settings). */
constexpr float kStickRawReach = 80.0f;

/* The game's own rule: a fighter in a stopping state stops at the end of
 * its floor unless the stick pushes toward the end at least this far. */
constexpr float kEdgeStopStick = 0.75f;

/* How far below a threshold of the game's the guard holds the stick, so a
 * stick read a little differently still falls short of it. */
constexpr float kStickGap = 0.05f;

/* The ledge guard's mapping, as its tuning values hold it. */
struct LedgeGuardMapping {
    /* World units short of the end where the close zone starts, beyond what
     * your speed carries you while the held stick is on its way. */
    float margin = 5.0f;
    /* Ticks the held stick is reckoned to take beyond the input delay
     * (online the netplay delay) to reach the fighter. */
    int extra_ticks = 3;
    /* A dash's length in ticks while no dash of yours has been seen this
     * visit; a longer one seen since is used instead. */
    float dash_ticks = 20.0f;
    /* The push, on the stick's 0 to 1 scale, the stick is held to in the
     * close zone: a walk's. */
    float walk_stick = 0.5f;
};

/* How far toward each side the stick may push this tick, on the stick's
 * own 0 to 1 scale: 1 lets it push all the way. */
struct LedgeGuardZone {
    bool active = false;
    float left = 1.0f;
    float right = 1.0f;
    /* The stick pushed up past this jumps, and goes through. */
    float jump_stick = 1.0f;
    bool operator==(const LedgeGuardZone&) const = default;
};

/* The zone a snapshot makes, a pure function: none outside a match, while
 * paused or out, in the air, on a jump's way, with no floor under you or
 * with your fighter on another controller. input_delay is the ticks a stick
 * read now takes to reach the fighter: 1 offline. dash_ticks is the dash's
 * length to reckon with. */
LedgeGuardZone ledge_guard_zone(const A11yMatchState& match, const LedgeGuardMapping& mapping,
    int input_delay, float dash_ticks);

/* The raw stick x (the controller's, before the pad library) after the
 * guard, for raw x and y. `free` is true while a jump, attack or special
 * button is pressed, which the guard lets through. */
int ledge_guard_stick_x(int x, int y, bool free, const LedgeGuardZone& zone);

class LedgeGuard {
public:
    /* Registers the guard's tuning values in the ledge_guard group, whose
     * switch the switches register. */
    LedgeGuard(ValueModel& model, bool log);

    /* The Ledge guard switch under Accessibility, from the switches. */
    void set_on(bool on);
    /* After each tick, from the match snapshot. */
    void tick(const A11yMatchState& match, int input_delay);
    /* A scene entered: no zone until the next match's ticks, and a dash
     * seen in an earlier visit, perhaps another fighter's, is forgotten. */
    void forget();
    /* As the local controller is read: the raw stick x the game gets. Any
     * thread. */
    int stick_x(int x, int y, bool free) const;

private:
    LedgeGuardMapping mapping() const;
    void log_zone(const LedgeGuardZone& was, const LedgeGuardZone& now) const;

    Number m_margin;
    Number m_extra_ticks;
    Number m_dash_ticks;
    Number m_walk_stick;
    bool m_log;
    bool m_on = false;
    float m_dash_seen = 0.0f;
    mutable std::mutex m_mutex;
    LedgeGuardZone m_zone;
};

}  // namespace a11y
