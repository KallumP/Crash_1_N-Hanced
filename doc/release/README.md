# Crash 1 N-Hanced

Crash 1 N-Hanced is a fan-made PC version of *Crash Bandicoot*, with extra options and new levels to play. It's unofficial, and built on [c1](https://github.com/wurlyfox/c1) by wurlyfox.

**You need your own copy of Crash Bandicoot:** the disc, or a disc image (`.bin` or `.iso`) of it. Crash 1 N-Hanced doesn't come with the game.

## Playing

1. Open `Crash_1_N-Hanced.exe`.
2. The first time, it says the game's files are missing. Click **Browse...**, choose your disc image, then click **Extract**. You only need to do this once.
   - Using the disc instead? See [getting the game's files](streams/README.md).
3. Click **Play**.

### Controls and settings

The launcher has a tab for each:

- **Controls**: choose which keys do what. See [Controls](doc/controls.md) for the keys to start with.
- **Settings**: such as full screen and the speed display. See [Settings](doc/settings.md) for what each one does.

The launcher's **Help** tab opens this guide, and the others.

## Custom levels

### Play the new levels

It comes with new levels of its own, listed under **Comes with Crash 1 N-Hanced**.

1. In the launcher, open the **Levels** tab.
2. Hover over a level and click **Play**. It builds the level first if it needs it, then starts the game.
3. Choose **CUSTOM LEVEL** on the title screen (under **LOAD GAME**).

The normal game is still there: choose **START** instead. To take **CUSTOM LEVEL** off the title screen, open **Settings** and set **Level on title screen** to **none**.

### Make your own

1. Make a map in [Blender](https://www.blender.org/), which is free.
2. In the launcher, open the **Level editor** tab and click **Open editor**. It opens in your web browser.
3. Place Crash's start, the end, and boxes, enemies and obstacles, then build it and play it.

The full guide is in [Custom levels](doc/custom_levels.md).

## What's in this folder

| | |
|---|---|
| `Crash_1_N-Hanced.exe` | Open this to play |
| `build` | The game, the level editor, and the levels you've built |
| `streams` | The game's files, once you've added them |
| `level_src` | The custom levels, and the ones you make |
| `doc` | The guides, and [what's new](doc/changelog.md) |

## Licence

Crash 1 N-Hanced's own work is free to use under the MIT licence. That doesn't cover the original c1 port or Crash Bandicoot itself: see [LICENSE](LICENSE).
