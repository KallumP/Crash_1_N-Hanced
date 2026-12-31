# Launcher

The launcher is a small window for starting the game, changing its settings and controls, and opening the level editor. Open `Crash_1_N-Hanced.exe` to start it.

**Play** is at the top, with a tab each for Settings, Controls, Levels, the Level editor, News and Help below it.

## Version

The launcher's version is in the top right corner of its window, for example `v1.3`.

When it opens, it asks the update server once whether Crash 1 N-Hanced has a newer release. If it does, a button naming that release appears beside the version, for example **Version 1.4 is out**. Click it to install that release next to your Crash 1 N-Hanced folder, as `crash_1_n-hanced_v1.4_windows` beside `crash_1_n-hanced_v1.3_windows`, then **Open v1.4** to switch to it.

- Your settings, controls, game files, memory card and custom levels are copied in. Custom levels build again when you choose or play them.
- Your old folder isn't changed: delete it once you're happy with the new one.
- If it can't install, the button opens the release's download page instead.

If you download a release yourself, copy these across from the old folder:

- `memory_card/`, your saves
- `controls.cfg`, your keybinds

Everything else is quick to set up again in the launcher.

If you're offline, or the update server doesn't answer, it can't check, so the update button won't show. It checks again the next time the launcher opens.

## Going online

The launcher only goes online:

- when it opens:
  - to check for a newer release (see [Version](#version))
  - to look for news (see [News](#news))
- for online levels:
  - when you open the Levels tab, to check your downloaded levels for newer uploads
  - when you open its **Browse online levels** tab, to list them
  - when you click **Check again**
  - when you search for or download one
- when you install a new version through the launcher

## Game

**Play** saves the settings and controls (see below), then starts the game. If the level on the title screen isn't built, or is out of date, it's built first, and the game starts once it's built. The launcher stays open, and the game keeps running if you close it. While a level is building, **Play** is greyed out until it's built.

If any of the game's files are missing, the launcher lists them instead of showing **Play**, with a way to extract them from a disc image. See [Running](running.md) for adding them by hand; reopen the launcher once they're in place.

## Settings

The Settings tab has a field for each setting (see [Settings](settings.md) for what each does): a button for each on/off setting, lit while it's on (click it to turn it on or off), side by side under each group's title, and a row for each number, such as **Target frame rate** and **Replay speed**. The arrows each side of a slider move it up or down by one, and keep moving it while held. A field is greyed out when another setting means it doesn't apply. Hover over a field to see what it does, or why it's greyed out.

Under **Powers**, while **Slide** is on and Crash 2's files are missing, the launcher asks for a disc image of Crash 2 to extract them from (see [Running](running.md#crash-2s-and-3s-files)).

Under **Co-op**, **Player 1 customization** and **Player 2 customization** show each player's colours, or the name of the model they look like instead. Click **Edit**, or one of Crash's colour squares, to choose in a popup:

- **Chosen model** at the top names what the player looks like.
- The tabs below pick it: **Crash**, **Characters**, **Enemies**, **Crates** and **Pickups**. The popup opens on the player's model's tab, scrolled to the model.
- Each tab but **Crash** lists Crash 1's models, then Crash 2's, then Crash 3's. Crash 2's and 3's are read from your own copies of those games. While a game's files are missing, its part of the list asks for a disc image of it to extract them from instead (see [Running](running.md#crash-2s-and-3s-files)).
- A preview of the picked model is under the list.
- Many models play their own animations for what Crash is doing. The player still plays as Crash.
- On Hog Wild and Whole Hog the model rides the hog in Crash's place. In co-op player 1 rides on player 2, whatever each of them looks like.
- Clicking the **Crash** tab picks Crash. It holds his colours:
  - **Preset** picks a ready-made set of colours: **Default** (Crash's own), **Skunk**, which player 2 starts as, **Hedgehog**, **Fast Hedgehog**, **Princess** or **Hero**.
  - The list on the left picks a part (fur, belly, hair, shorts or shoes), and the picker beside it sets that part's colour.
- **Done** keeps your choices. **Cancel**, or Escape, leaves them as they were.

**Level on title screen**, the first setting, is the custom level that **CUSTOM LEVEL** on the game's title screen starts (under **LOAD GAME**): it lists the custom levels (see [Levels](#levels)), and **none**, which leaves **CUSTOM LEVEL** off the title screen. A level that isn't built says `(not built)`; choosing it builds it, then picks it once it's built.

Your settings are kept as soon as you change them.

When the level editor's **Build + boot** picks a level, the launcher shows it.

## Controls

The Controls tab shows each PlayStation button's keys, on its **Player 1 keyboard** tab, and game controller buttons, on its **Controller** tab (see [Controls](controls.md)). They're grouped by what they do: movement first, then jump, spin, slide, start and select, then the other buttons.

- Click a key, then press the key you want instead; on the Controller tab, click a controller button and press the one you want on a plugged in controller. Esc cancels.
- **+** gives a button another key or controller button, and **x** removes one. A button always keeps at least one.
- A left click always spins for player 1 too. It isn't listed, and can't be changed.
- **Reset to defaults** puts every button back to its default key and controller button.
- **Save** keeps them. **Play** saves too.

## Levels

The Levels tab has two tabs of its own: **View local levels** and **Browse online levels**.

**View local levels** lists the custom levels (see [Custom levels](custom_levels.md)) under **Comes with Crash 1 N-Hanced** (the levels that do), **Downloaded** and **Your own**. The **Level on title screen** setting lists them the same way.

Each is listed by its title, its loading screen's, set under **Level** in the level editor. When two levels have the same title, each shows its folder's name after it. Its **Made on** is the version of Crash 1 N-Hanced the level was last saved on in the level editor, such as `v1.9`. The level that **CUSTOM LEVEL** on the title screen starts is highlighted, with a blue dot after its title.

Beside each level is whether it's built: `built` in green, `out of date` in amber, `not built` greyed out. It says `out of date` when a file in its source folder was saved after it was built (its `.blend` doesn't count: export the `.obj` again).

**Play**, **Build** and **Delete** show on the row under the mouse; **Update** always shows, in place of the level's status.

- **Play** puts that level on the title screen and starts the game. A level that isn't built, or is out of date, is built first.
- **Build** builds that level, or **Rebuild** for one that's built already. While it builds, its row says `building...`, and how it went shows under the list. Once it's built, it's the level on the title screen. Only one level builds at a time.
- **Delete**, on a downloaded level or one of your own, deletes the level's folder and its build, once you've said yes. A level that was on the title screen comes off it.
- **Update** appears in place of a downloaded level's status when its maker has uploaded it again. It downloads the newer upload and builds it, with its row saying `updating...`. Any changes you made to the level are lost.
- **Check again**, at the top, looks for level sources added, and ones saved, since the launcher opened, and for newer uploads of downloaded levels.
- **Open levels folder**, beside it, opens the folder the levels are in, to drop a level into.

**Browse online levels** lists the 10 most downloaded levels players have shared (see [Sharing levels](custom_levels.md#sharing-levels)) when you open it. Type part of a name in the box and click **Find levels** to list the levels with that in their name. Each level shows the version it was made on, who made it, how many times it's been downloaded and the day it was last updated. Downloading needs no sign-in. Beside each level is:

- **Download**, which adds the level and builds it
- **Downloading...** while it does
- **Download**, greyed out, for a level you have already, including, while you're signed in, one you shared that's still in your own levels
- **Update**, for a level you have when its maker has uploaded it again

## Level editor

The level editor (see [Custom levels](custom_levels.md)) needs nothing installed.

- **Open editor** starts the editor, which opens in your browser.
- While it runs, the launcher shows its address, with **Open in browser** to open it again and **Stop** to stop it.
- Closing the launcher stops it too.

## News

When it opens, the launcher looks for news about Crash 1 N-Hanced, such as a new release or the online levels being down for a while. The newest news shows in the News tab, each with the day it was posted. While there's news you haven't dismissed, the tab is amber.

Click **Dismiss** on one to move it out of the way. Dismissed news stays dismissed when you install a newer release through the launcher. To read it again, click **Show dismissed** under the new news; **Restore** puts one back with the rest of the news.

While it's looking, the tab says so. If there's no news, or you're offline, it says there's no news right now; if you've dismissed all of it, it says there's no new news.

## Help

The Help tab has a button for each page of Crash 1 N-Hanced's guide (getting started, controls, settings, custom levels and what's new), which opens it in your browser.
