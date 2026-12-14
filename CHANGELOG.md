# Non-Visual Melee changes

What changed in each release of Non-Visual Melee, newest first.

## Unreleased

### New

- **Ledge guard.** A new switch, after Steering in the accessibility
  settings: while you are on the ground, your stick cannot take you off the
  stage. Near an edge you walk instead of dashing, and at the edge you stop;
  jump to go over it. Off by default.

## 0.3.0 (2026-12-07)

Plays online with Melee-PC v0.4.2.

### New

- **Event Match.** The list of events is read: each event's level and name,
  whether you have cleared it, the fighter it gives you, your high score and
  its description. Up and Down move, X and Y skip nine events, A starts.
- **Multi-Man Melee high scores.** Character select in Multi-Man Melee names
  each character with its high score, the KOs or the clear time, and its
  opening adds the total high score, as in the Home-Run Contest.
- **Multi-Man Melee results.** As a Multi-Man Melee run ends, your screen
  reader says its clear time in 10-Man and 100-Man Melee, or else how many
  enemies you knocked out; character select then waits for it to finish.
- **Multi-Man Melee's KO counter.** During a Multi-Man Melee run, your screen
  reader says how many enemies are left in 10-Man and 100-Man Melee, or how
  many you have knocked out in the others, each time it changes. KO counter,
  a new switch in Match announcement settings, turns it off.
- **Gap warning rises near the bottom.** A new switch in Cue and sound
  settings makes the gap warning's hum rise in pitch as you fall toward the
  bottom, where you would be knocked out, so you hear how far you have left
  to recover. Off by default. Gap warning rise height sets how high above
  the bottom the rise starts.
- **Interval and side distances in the menus.** New rows in Cue and sound
  settings: Opponent's position cue interval, the time between the opponent's
  pulses, and a side distance each for the opponent's position cue, the item
  cues and positional sound effects: how far to your side something must be
  before it sounds fully from that side.
- **Ear delay.** A sound to one side now reaches your far ear a fraction of
  a millisecond after your near ear, as it does in life (interaural time
  difference), which helps you hear where it comes from, most of all on
  headphones. The game's own sounds get it in Stereo, as they did on the
  GameCube, and the cues get the same delay for the same place.
- **C-stick attacks in single-player modes.** (from the Melee-PC project, by
  forkyfoo) A new row in the Gameplay category of Settings, C-stick in 1P
  modes, lets the C-stick (the right stick on other gamepads) do smash
  attacks and aerials in Classic, Adventure, All-Star, Event, Training and
  the Stadium modes, as it does in VS. Off by default.
- **Linux.** (contributed by devinprater) Non-Visual Melee can be built and
  played on Linux (x86-64), community-maintained.
  The menus speak through Orca or Speech Dispatcher, and the match
  announcements through eSpeak NG voices.
  [Non-Visual Melee on Linux](https://github.com/ohylli/non-visual-melee/blob/master/docs/building-linux.md)
  explains the build.

### Changed

- **Side distances start at 100.** The opponent's position cue and the item
  cues now start where positional sound effects do, a little further than
  before, so they move more gradually toward the side. A settings file from
  an earlier version keeps its old value, 80: set Opponent's position cue
  side distance and Items side distance to 100 to match.
- **Cues nearer the middle up close.** With the ear delay making a side
  easier to hear, the opponent's position cue, the item cues and the ledge
  warning now sound nearer the middle when the opponent or item is right
  beside you or you stand at the edge, so the move to the side as it gets
  further is easier to hear. A settings file from an earlier version keeps
  its old values. To change them, open `a11y.ini` in Notepad: type
  `%APPDATA%\melee-pc` in the Run dialog (Windows+R) or File Explorer's
  address bar and press Enter, and the file is in that folder. Change these
  three lines, then save; the game picks the change up even while it runs:
  - `opponent_position.pan_floor = 0.2` to `opponent_position.pan_floor = 0.1`
  - `ledge_warning.pan_floor = 0.15` to `ledge_warning.pan_floor = 0.1`
  - `item_cues.pan_floor = 0.2` to `item_cues.pan_floor = 0.1`

### Fixed

- **Coins can be collected.** (a fix from the Melee-PC project, by forkyfoo)
  In Coin matches and the Spare Change event, most coins could not be picked
  up, and some went straight back to the player who was hit. Online, a Coin
  match now needs both players on a version with this fix: against Melee-PC
  v0.4.2 or an earlier Non-Visual Melee, the two games fall out of step once
  a coin is touched.
- **Multi-Man Melee clears are saved.** Clearing 10-Man or 100-Man Melee is
  saved with its time again: character select shows your clear time as that
  character's high score, not the KOs, and clearing 100-Man brings its
  challenger.
- **Multi-Man Melee's wireframes.** The opponents' voice no longer says
  "last stock" or 0% when a new wireframe takes the place of one you knocked
  out.

## 0.2.0 (2026-12-01)

Plays online with Melee-PC v0.4.2.

### New

- **Positional sound effects.** (contributed by BlindWizard) Each fighter's own sounds, such as attacks,
  jumps, landings and hits, now come from where that fighter is and grow
  quieter with distance, instead of always playing in the middle. Your own
  fighter's sounds play in the middle, or from where you stand with Sound
  effects relative to you off. While you are knocked out every fighter's sounds come
  from where they are on the stage. In Cue and sound settings you can switch it off,
  choose how sounds are placed and set how quiet far ones get.
- **Stage sounds switch.** (contributed by BlindWizard) Mutes the sounds a stage makes of its own, such
  as Corneria's Arwings or Mute City's cars, so the fighters are easier to
  hear. In Cue and sound settings. The stage's echo is the separate Reverb setting.
- **Home-Run Contest.** On its character select each character is named
  with its high score, and the screen's opening also says the total high
  score. In the contest your screen reader says Sandbag's distance as it
  flies, then the result: the distance, with "New record" when it beats the
  high score, or "No Distance". Though the stage reaches far to the right,
  your position cue pans across the platform as you move, and Sandbag in
  flight sounds from the right. The Non-Visual Melee guide has a new
  Home-Run Contest section that explains the mode and its stage.
- **The pause screen in 1P Mode.** Pausing a 1P mode's match, Training
  aside, says "Paused" and the buttons the screen offers: Z to retry, where
  the mode has it, and L+R+A+Start to leave the match.

### Changed

- **Cue settings is now Cue and sound settings.** The submenu also holds
  the positional sound effects and Stage sounds, and its description now
  says so.

### Fixed

- **Character select after a match.** "Ready to fight" no longer cuts off the
  screen's opening when you come back to it with your character still
  chosen.

## 0.1.0 (2026-11-24)

Plays online with Melee-PC v0.4.2.

### New

The first beta. What it reads and plays:

- **Modes:** Training, Multi-Man Melee, and VS. Melee and Special Melee, on one
  computer or online.
- **The launcher and the port menu**, read aloud, with an Accessibility
  category in both for the switches, volumes, voices and a preview of each
  sound. The launcher tells you when a newer Non-Visual Melee release is out.
- **The game's menus:** the main menu and its screens, the rules screens,
  Options, Training's pause menu, the results screen, memory card prompts and
  unlock notices.
- **Character select and stage select:** the D-pad steps the cursor from one
  thing to the next, saying where it goes.
- **Matches:** two voices announce damage, stocks and the items players take,
  and audio cues tell you where you and the nearest opponent are, warn of gaps
  and ledges, and lead you to items.
- **Online play** over LAN and Direct Connect, against Non-Visual Melee and
  melee-pc players, with melee-netcheck to test your network.

The [Non-Visual Melee guide](https://github.com/ohylli/non-visual-melee/blob/master/ACCESSIBILITY.md)
says what is and is not accessible yet, and how to get started.
