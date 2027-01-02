# Settings

Change the settings in the [launcher](launcher.md#settings)'s Settings tab. Each one below is named as the launcher names it, and hovering over it there says what it does too. Your settings are kept as soon as you change them.

### Level on title screen

The custom level that **CUSTOM LEVEL** on the title screen starts (under **LOAD GAME**). With **none**, the title screen has no **CUSTOM LEVEL** (see [Custom levels](custom_levels.md)).

### Display and sound

| Setting | Starts | What it does |
|---|---|---|
| **Fullscreen** | off | Fill the screen instead of a window. The picture keeps its 4:3 shape, with black bars at the sides on a widescreen, unless **Widescreen** is on. <kbd>Alt</kbd>+<kbd>Enter</kbd> or <kbd>F11</kbd> switches between the two while playing, without changing the setting. |
| **Widescreen** | on | Levels fill the whole width of the screen, showing more of the level at each side, and the window is 16:9. The title screen, the map and the screens between levels keep their 4:3 shape, and the lives, fruit and box counters stay where they are in it. |
| **Mute** | off | Start the game with no sound. |
| **Target frame rate** | 60 | How many frames a second to draw, from 30 to 240. The game itself still runs at the PS1's speed, so it plays the same; the frames in between show the camera and everything moving smoothly. 30 draws only the game's own frames. The counter can read a little off the setting: 144 shows about 150. |

### Camera

| Setting | Starts | What it does |
|---|---|---|
| **First person** | off | See levels from Crash's eyes. The mouse or a controller's right stick looks around, and Crash moves the way you're looking. The level carries on far ahead of and behind you, but its makers left out what the game's own camera never sees, so there can be gaps when you look away from the way the level goes. The title screen, map and cutscenes keep the game's own camera. Only works while **Couch co-op** is off. |
| **Show snout** | on | In first person, the tip of Crash's nose shows at the bottom of the view. Not when playing as another character, or on the hog levels. |
| **Third person** | off | See levels from just behind Crash. The mouse or right stick swings the view round him, and Crash moves the way you're looking. The view comes in closer rather than going into a wall or low ceiling, and crates and other objects between the camera and Crash aren't drawn, though enemies always are. As in first person, there can be gaps in the level when you look away from the way the level goes, and the title screen, map and cutscenes keep the game's own camera. Turning it on turns **First person** off, and turning **First person** on turns it off. Only works while **Couch co-op** is off. |
| **Look sensitivity** | 5 | How fast the mouse or right stick turns the first or third person view, from 1 to 10. |

### Powers

| Setting | Starts | What it does |
|---|---|---|
| **Double jump** | on | Press jump again in the air to jump once more. Crash gets the jump back when he lands. Just before landing on a box he bounces off, the press is left for the bounce. |
| **Hyper spin** | on | Spam press square while running to speed Crash up. He spins non-stop and never runs out of spins, but gets hard to control. Running into anything ends it. When you stop tapping he finishes his spin and slows back down. |
| **Slide** | on | Tap R1 or circle while moving to slide as in Crash 2, smashing boxes and knocking enemies away. It needs [Crash 2's files](running.md#crash-2s-and-3s-files): while they're missing, the launcher asks for your disc image under it to extract them. See [Sliding](#sliding). |

#### Sliding

- **Keep sliding:** tap R1 or circle during a slide or a spin on the ground, still holding a direction, to go straight into another slide.
- **Jump** out of a slide to jump higher. Spin on the way up, still holding jump, to go higher still.
- **Spin** (square) out of a slide for a slide spin: Crash leans the way he's going, and keeps the slide's speed if you let go of the direction.
- A slide doesn't use one of Crash's spins. With no direction held, circle spins.

Without Crash 2's files, R1 does nothing and circle always spins.

### Quality of life

| Setting | Starts | What it does |
|---|---|---|
| **Box counter** | on | Show how many of the level's boxes Crash has broken at the top of the screen, such as 12/49. It slides in with the lives and wumpa counters when triangle shows them, not each time a box breaks. Levels without a box gem (bosses, bonus rounds, the Great Hall) show only the number broken. |
| **Shadow outline** | on | Outline a player's shadow in yellow, to show where he'll land. |
| **Death-proof gems** | off | Dying doesn't cost the box gem. The boxes Crash broke and the switches he hit before the last checkpoint stay that way, and the box counter keeps counting them. Boxes broken after it come back, to break again. In Lights Out and Fumbling in the Dark, a death gives back the mask Crash had at the last checkpoint. |
| **Time trials** | off | Test your speed with time trials. Run into the clock at the start of a level, custom levels too, to start a timer. There are no bonus round tokens while it runs. Nothing stops it yet. |
| **Memory card** | off | Let the game's own save and load screens save your progress, as a PS1 memory card does (see below). Off leaves them without a card, as they were. |
| **Gemless saving** | off | With **Memory card** on, finishing any level, after a death or a boss too, offers the save screen, not just a gem or a bonus round. |
| **Skip splash screens** | on | Go straight to the main menu, skipping the Sony, Universal and Naughty Dog screens. |
| **Skip loading screen** | off | Don't show each level's loading screen while it loads. |
| **Loading screen time (ms)** | 1000 | Keep the loading screen up for at least this many milliseconds (1000 is a second), as levels load much faster than from the PS1's CD. 0 shows it only while loading. |

### Fixes

| Setting | Starts | What it does |
|---|---|---|
| **Fix model draw order** | on | Draw 3D models in front of or behind each other by how far away they are, so a crate can't be drawn over Crash in front of it. Off keeps the original game's order. |
| **Fix spinning + jumping off a ledge** | on | Let Crash jump for a moment after a spin carries him off a ledge (such as one he landed on mid-spin), as he can after walking off one. Off keeps the original game, where he can't jump until the spin ends. |

### Co-op

| Setting | Starts | What it does |
|---|---|---|
| **Couch co-op** | off | Two Crashes play together (see [Controls](controls.md#two-players)). The camera follows whoever is nearest it, and the other can walk out of view; in a custom level seen from behind, it sits between the two, left and right, as far as it can keep the one it follows well on screen. The level ends when either player reaches the end pad. Turning it on turns **First person** and **Third person** off. |
| **Friendly fire** | on | In co-op, a spun enemy can hurt the other player. |
| **Last one standing** | on | In co-op, a Crash who dies while the other plays on follows him as a ghost until he respawns on top of him 3 seconds later, and both go back to the last checkpoint only once both are down. A respawn doesn't count as a death. If he plays as Crash (Crash 1's, 2's or 3's) and [Crash 2's files](../streams/README.md) are extracted, his ghost is Crash 2's Angel Crash. Off, either Crash dying sends both back to the last checkpoint. |
| **Player 1 customization** | Crash | What player 1 looks like: Crash in colours of your own, or another model from the game. Click **Edit** to choose (see [Launcher](launcher.md#settings)). Player 1's look is used when playing alone too. Only the look changes: the hitbox and game logic stay the same as Crash's. Many models play their own animations for what Crash is doing. On Hog Wild and Whole Hog the model rides the hog in Crash's place, or in co-op player 1 rides on player 2. In a level with no room left for the model's textures, he's drawn as Crash. So is a Crash 2 or 3 model until that game's files are extracted from your own disc, and the summary says they're missing. |
| **Player 2 customization** | Skunk | What player 2 looks like, as for player 1. Player 2 starts as a skunk, so the two are easy to tell apart. |

### Debug info

| Setting | Starts | What it does |
|---|---|---|
| **FPS display** | on | Show how many frames are drawn a second in the top right corner (see **Target frame rate**). |
| **Speed display** | off | Show how fast Crash is moving in the top right corner. |
| **Spin display** | off | Show how many spins Crash has left in the top right corner, and the seconds until the next comes back. He holds up to 5, and each comes back 2 seconds after it's used. With **Hyper spin** on, they stay full while you keep tapping. |

### Replays

| Setting | Starts | What it does |
|---|---|---|
| **Replay inputs** | off | Play back the newest recording (see below), then hand over to you. Your run is recorded from there if you play on. |
| **Replay speed** | 1 | How fast a replay plays: this many times normal speed (up to 16), or 0 for as fast as possible. While it plays, <kbd>1</kbd> to <kbd>9</kbd> change it to that many times normal speed and <kbd>0</kbd> to as fast as possible, without changing the setting. The **REPLAYING INPUTS** label in the corner shows the speed, such as `4x`, or `max`. |
| **Show replay label** | on | Show the **REPLAYING INPUTS** label in the top right corner while a replay plays, with its speed and the version it was recorded on. |

## Memory card

With **Memory card** on, the game's own screens save and load your progress: **LOAD GAME** on the title screen, and the save screen after a bonus round or a gem. A save keeps what the PS1 game's does: the levels reached, gems and keys, lives and the sound settings.

With **Gemless saving** on as well, the save screen comes after every level you finish, even after a death, and after the bosses that go back to the map. It doesn't come when you quit a level, or in a custom level. Every save then keeps the levels you've finished; with it off, a gem save keeps only those up to your last bonus round, as on the PS1. Every level also keeps its bonus round tokens, so a bonus round can be played again.

Each save is a file in the `memory_card` folder, one for each slot the game shows (up to 15). To back a save up or move it to another PC, copy its file; to delete one, delete its file. Formatting the card on the game's screen deletes them all.

## Recorded inputs

Every run records the buttons both players pressed, in `build/recorded_inputs`, so it can be played back: to watch or record the run again, or to reproduce a bug. Recordings always stay on your PC and are never uploaded anywhere.

Each recording is a folder named for the time it started, holding everything it needs to play back the same: its inputs, settings, version and memory card. Move or share the whole folder.

Older recordings, made as separate files, are moved into a folder each when the launcher opens.

Recordings from v1.6 to v1.8 are converted when the launcher opens, so they can be replayed too. Settings that are newer than the recording, such as **Double jump**, are turned off in it. The game has changed since they were made, so one can still go out of step. Older versions can't play a converted recording, so keep a copy if you want to play it on the version it was made on. Recordings from before v1.6 can't be replayed.

**Replay inputs** plays the newest recording back, so delete or move newer folders to replay an older run. The newest is the last by name, so a folder you rename to start with a letter plays before any named for its time. It only plays back the same way with the same game files, and the same custom level if it started in one. With **Show replay label** on, under **REPLAYING INPUTS** in the corner it says the version the recording was made on, such as `recorded on v1.9`, so you can play it on that version if it goes out of step on yours.

If Crash could slide in the recording, its replay needs [Crash 2's files](running.md#crash-2s-and-3s-files) too. Without them it doesn't start, and the launcher asks for your disc image to extract them.

A replay plays with the settings it was recorded with, except the ones that only change how you watch it: **Replay inputs**, **Replay speed**, **Show replay label**, **Target frame rate**, **Fullscreen**, **Widescreen**, **Mute** and the displays (**FPS display**, **Speed display**, **Spin display** and **Box counter**). When it ends you play on from where it stopped, still with its settings, until you restart the game. A replay never changes your own settings or your saves.

To carry a run on from a replay, play on when it ends. From your first button press, the whole run is kept as a new recording: everything replayed, then what you play. The recording you replayed stays as it was, and only watching a replay makes no new one.

Saves you make while carrying a run on aren't kept in your own memory card.

Recordings are never deleted for you (each is about 22 KB a minute).

## Editing the settings file

The launcher keeps the settings in `settings.cfg`, which you can also edit by hand. Each setting's name there:

| In the launcher | In `settings.cfg` |
|---|---|
| Level on title screen | `boot_level`, the level's folder name |
| Fullscreen | `fullscreen` |
| Widescreen | `widescreen` |
| FPS display | `fps_display` |
| Mute | `mute` |
| Target frame rate | `frame_rate` |
| Box counter | `box_display` |
| Shadow outline | `shadow_outline` |
| Skip splash screens | `skip_splash_screens` |
| Skip loading screen | `skip_loading_screen` |
| Fix model draw order | `fix_model_draw_order` |
| Fix spinning + jumping off a ledge | `spin_ledge_jump` |
| Double jump | `double_jump` |
| Hyper spin | `hyper_spin` |
| Slide | `slide` |
| Speed display | `speed_display` |
| Spin display | `spin_display` |
| Death-proof gems | `death_proof_gems` |
| Time trials | `time_trials` |
| Loading screen time (ms) | `loading_screen_min_ms`, up to `60000` |
| First person | `first_person` |
| Show snout | `show_snout` |
| Third person | `third_person` |
| Look sensitivity | `look_sensitivity` |
| Couch co-op | `two_players` |
| Friendly fire | `friendly_fire` |
| Last one standing | `last_one_standing` |
| Player 1 customization | `p1_model`, and `p1_fur_color`, `p1_belly_color`, `p1_hair_color`, `p1_shorts_color` and `p1_shoes_color`, each six hex digits such as `ff3100` |
| Player 2 customization | the same, starting `p2_` |
| Memory card | `memory_card` |
| Gemless saving | `gemless_saving` |
| Replay inputs | `replay_inputs` |
| Replay speed | `replay_speed` |
| Show replay label | `show_replay_label` |

On and off settings take `on` or `off`.
