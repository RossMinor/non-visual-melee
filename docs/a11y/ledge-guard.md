# The ledge guard

## The mental model

The game decides whether a fighter on the ground stops at the end of a floor or goes over it. In most ground states it stops them, unless the stick pushes toward the end past three quarters; a dash or a run goes over whatever the stick does. The ledge guard never touches the fighter: it only holds back how far the local controller's stick pushes toward a deadly end, so that the game's own rule does the stopping. Once the fighter leaves the ground, the guard lets go.

Each tick, `LedgeGuard::tick` (`src/pc/a11y/ledge_guard.cpp`) turns the match snapshot into a zone: for each side, how far the stick may push toward it. Each time the controller is read for the game, `pc_a11y_pad_read` (`hooks.cpp`) holds the stick to that zone. ADR-0013 has the decision and the options rejected.

## The two zones

Distances are from your feet to the end of the floor under you (`A11yMatchState.below`), on each side whose end is deadly, so a platform's end over the main floor holds nothing.

- **Close**: within the margin, plus how far your speed toward the end carries you while a stick read now reaches the fighter (the input delay, online the netplay delay, and a few ticks more). The stick is held to a walk's push, below a run's (`p_ftCommonData->x58_someLStickXThreshold`, so a run brakes) and below the edge stop's three quarters (so a walk or a brake stops at the end and teeters).
- **No dash**: beyond that, within a dash's reach: the larger of the fighter's dash speeds (`co_attrs.dash_initial_velocity`, `dash_max_velocity`) times a dash's length. The stick is held just short of the dash's push (`dash_smash_stick_threshold`), so no dash or smash turn starts toward the end, and you walk.

A dash's length is the longest of yours seen since the scene began (`motion_frame` while dashing), or the tuning value until one is seen.

## What goes through

- The stick pushed up past the tap jump's threshold, and the A, B, X and Y buttons: a jump, an attack or a special takes the stick as the player gives it.
- Everything while a jump is on its way (the squat before it, `KneeBend`), in the air, while paused, knocked out or before GO, and for a player not on the local controller.

## How the stick is read

The guard works on the raw stick, before the pad library: the library clamps the stick's reach to 80 and divides by 80 (`HSD_PadClampCheck3`, set up in `gmmain.c`), and the guard reckons with the clamp, so a diagonal push is held so that its sideways part reads as the cap.

## Gotchas

- The offline hook runs inside `HSD_PadRenewRawStatus`, in the decomp layer; online its result is overwritten by the netplay code's own sample, which the second hook holds the same way.
- A stick pushed a tick before an attack button is held, so a forward smash by the stick close to the edge can come out as a tilt.
- The zone is cleared as each scene starts, so no stick is held in a menu.
