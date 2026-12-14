# The ledge guard holds the stick back as the controller is read

Status: accepted (2026-12-14)

A blind player running or walking along the stage cannot see the edge coming, and the ledge warning says where it is but cannot stop a dash already under way. The ledge guard stops them for the player: while their fighter is on the ground, the stick's push toward a deadly end of the floor is held back, so the game's own rules keep the fighter on the stage; once the player jumps, nothing is held.

The game already stops a fighter at the end of a floor in its stopping states (walking, braking from a run, standing), unless the stick pushes toward the end past three quarters (`mpColl_8004A678_Floor` in `mpcoll.c`, reached through `ft_80084280`). Dashing and running use the other collision (`ft_800844EC`) and go over. So the guard writes only the stick: within a dash's reach of the end, just short of the push that starts a dash; close to it, a walk's push, below a run's (so a run brakes) and below three quarters (so the fighter stops and teeters).

It writes the stick where the game and the netplay code read the controller: `pc_a11y_pad_read`, called right after `PADRead` in `HSD_PadRenewRawStatus` (`controller.c`, offline) and in `capture_local_sample` (`net.c`, online). Online the held stick is the local player's input, sent to the peer as such, as steering's stick is (ADR-0004), so the two machines still simulate the same frames.

## Considered options

- **The pad hook steering uses** (`pc_a11y_pad` in `publish_locked`): it writes port 1's virtual pad, which aurora merges with a real gamepad's input by taking the stick pushed further. It can add a stick, but cannot hold back a gamepad's: the player's own push would win.
- **Writing the fighter's state**: stop the fighter at the edge, or turn a dash into a brake, in the fighter's own data. Exact, but online the peer's copy would not change, and the two machines would part; it would also be the fork's first write into the simulation.
- **Pressing for the player**: crouch or dash back to cancel a dash near the edge. It changes what the fighter does far more than a held stick, and a dash cannot be cancelled by crouching in Melee anyway.
- **Guidance only**: the ledge warning already gives it. It cannot stop a dash started too close, which is most dashes on a keyboard, whose push is all or nothing.

## Consequences

- A dash cannot be stopped once it starts, so the guard has to keep one from starting within a dash's reach of the edge. Its reach is reckoned from the fighter's dash speeds and a length in ticks, the longest dash of yours seen this visit or a tuning value until one is seen; the first dash of a visit can outrun a tuning value that is too short.
- Close to the edge the stick is held to a walk, so a forward smash by the stick and A there comes out as a forward tilt unless A is pressed with the stick: the jump, attack and special buttons let the stick through, but a stick pushed a tick before them is held.
- A stick read online reaches the fighter the netplay delay later, so the close zone grows with the delay and your speed toward the edge.
- The guard holds only what the game reads from the local controller. Knockback, moves that carry the fighter by themselves (a dash attack, some specials) and slopes are beyond it.
- The fork now writes input in two places, both on port 1's controller and nowhere in the simulation.
