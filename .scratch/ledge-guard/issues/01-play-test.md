# 01 Play test the ledge guard by ear, offline and online

Status: ready-for-human
Type: task
Blocked by: none

The ledge guard (ADR-0013, primer `docs/a11y/ledge-guard.md`) is unit-tested only (`test_ledge_guard.cpp`): its zones and the held stick against hand-written snapshots. No build of the game has run it, and nobody has played with it.

With Ledge guard on, the maintainer plays a match with NVDA on Final Destination and Battlefield, on the keyboard and on a controller, and checks:

- Running or dashing at an edge, from the middle and from close to it, never takes the fighter over it: they brake and teeter at the end. Note any character whose first dash of a match still goes over (its dash longer than the Dash ticks tuning value).
- Jumping near the edge, with the stick held toward it, keeps the jump's full sideways speed, and the fighter can drift and recover as without the guard.
- Walking off a platform onto the main floor still works.
- Moving away from an edge feels the same as with the guard off.
- How far from the edge the walk starts, and whether that feels too far or too close (the Margin tuning value, and the No dash zone's width).
- A forward smash near the edge: with A and the stick together, and with the smash attack stick.
- Online, against a fork build and a base port build: the same, and no desync.

The game log's `[a11y] ledge guard` lines say when each side's zone changes (`free`, `no dash`, `walk`).

Findings become new issues here.

## Comments
