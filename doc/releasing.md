# Releasing

A release is a zip players download from the repository's GitHub **Releases** page: the built launcher, game and tools (`c1x_tools.exe`: the level build, the level editor and the check for a newer release), ready to run on Windows without installing anything (see [What's in the zip](#whats-in-the-zip)).

## Making a release

1. On `master`, pulled, with nothing uncommitted.
2. Pick the version, two numbers like `1.3`: the first number for big changes, the second for everything else. `release.bat` suggests the next one, one more than the latest release's tag, so after `v1.4` it suggests `1.5` (the pull in step 1 brings the tag along).
3. On Windows, run `release.bat` from the project folder with the version, or double-click it and press Enter to take the version it suggests, or type another:

   ```
   release.bat 1.3
   ```

   What it does:

   - It checks the version is two numbers, before building anything.
   - It builds everything with `rebuild.bat` (see [Building](building.md)), so the launcher, the game, `c1x_tools.exe` and the level editor's page match `master`. This needs MSYS2 and Node.js (players don't).
   - The launcher and the game are built as that version (see [The release version](#the-release-version)).
   - It copies the release's files into `release/crash_1_n-hanced_v1.3_windows/` (in the project folder, beside `release.bat`) and zips that folder to `release/crash_1_n-hanced_v1.3_windows.zip`.
   - If the build fails, or something the release needs isn't there, it says so and makes no zip.

   To make the zip without building, run `npm run release -- 1.3` in `tools/level_editor`. It makes no zip unless the launcher there was built as 1.3.
4. Try the zip as a player would:
   - Unzip it into an empty folder (on a PC without MSYS2, if you can) and open `Crash_1_N-Hanced.exe`.
   - Check the top right corner says the version, such as `v1.3`.
   - Extract a disc image, play, and build one of the custom levels.
   - Extract Crash 2's and Crash 3's disc images in a player's customization, and play as a model from each.

   The link to a newer release can't show yet, as there isn't one. To see the check work, run `build\c1x_tools.exe check-update 1.0` in the unzipped folder: it should say `newer release:` and the latest version.
5. On GitHub, open **Releases**, then **Draft a new release**:
   - **Choose a tag**: type `v1.3` and choose to create it, on `master`. The tag has to be the version with a `v` before it: it's what launchers compare their own version with.
   - **Release title**: `Crash 1 Enhanced v1.3`.
   - **Description**: what's changed since the last release, from the [changelog](changelog.md).
   - Attach `release/crash_1_n-hanced_v1.3_windows.zip`.
   - **Publish release**, as the latest release and not a pre-release: launchers only ask for the latest.

   With the [GitHub CLI](https://cli.github.com/) instead: `gh release create v1.3 release/crash_1_n-hanced_v1.3_windows.zip --title "Crash 1 Enhanced v1.3" --notes-file notes.md`.

## The release version

`release.bat` sets `C1X_VERSION` to the version for the build, and `make` compiles it into the launcher and the game, which keeps it with each recording (see [Recorded inputs](settings.md#recorded-inputs)). Only `src/pc/release_version.cpp` holds it, and `make` builds that file again whenever the version isn't the one it was last built with.

A build without `C1X_VERSION` has no version, which is every build `rebuild.bat` or `rebuild.sh` makes on its own. Its recordings say `dev` in their `version` file. To try a version while developing, set it yourself: `set C1X_VERSION=1.3` before `rebuild.bat`, or `C1X_VERSION=1.3 ./rebuild.sh`.

`Crash_1_N-Hanced.exe --version` gives the version, which is how the release script checks the launcher it's about to zip. On Windows the launcher has no console, so typed at a prompt it shows nothing: add `| more` to see it.

When a released launcher opens, it runs `c1x_tools check-update <version>`. That asks GitHub for the repository's latest release and compares its tag with the version, as numbers (so 1.10 is newer than 1.9).

If the tag is newer, the launcher shows a link to the newest release's page beside its version (see [Launcher](launcher.md#version)). Run by hand, `check-update` also says when nothing is newer, or why it couldn't tell.

So players hear of a release once it's published on GitHub with its `v1.3` tag, and not before. Releases up to 1.4 have no check, so their players won't hear of it from the launcher.

To install a newer release, the launcher runs `c1x_tools download-release <version>`. That asks GitHub for the files of the release tagged with that version, and downloads the zip whose name ends with the player's system: `windows.zip` or `linux.zip`. The rest of the zip's name can be anything, and so can the name of the folder inside it.

A release with one zip that names no system, such as `c1x-1.3.zip`, is downloaded on any system. Launchers up to 1.8 only download a zip named exactly `c1x-<version>.zip`, so their players can't get releases after 1.9 from the launcher.

Launchers from 1.9 start the new release's `Crash_1_N-Hanced.exe`, or its `c1x_launcher.exe` if it has none.

## What's in the zip

The zip has a `crash_1_n-hanced_v<version>_windows` folder laid out like the repository, as the launcher works on the folder it's in and finds the game in `build/`. Its docs are HTML pages, made from the `.md` files when the release is built, as players may have nothing that shows Markdown: they open in any browser, and the launcher's **Help** tab opens them. Their links to each other go to the pages, and to headings in them as on GitHub.

- `Crash_1_N-Hanced.exe`, at the top
- `README.html`, from [`doc/release/README.md`](release/README.md): what a player needs to know
- `LICENSE.txt` (`LICENSE`, as a text file a browser shows), `settings.example.cfg` and `controls.example.cfg`
- `build/`: `Crash_1_N-Hanced_game.exe`, `c1x_tools.exe` and the game's DLLs, and `editor/`, the level editor's built page
- `streams/README.html`: the game's files go there
- `level_src/`: the files git has, so the included custom levels, with its readme as `README.html`
- `assets/`: the files git has, the pictures the game shows that aren't in its files (N-Hanced and CO-OP MODE on the title screen)
- `doc/`: the docs for players, as pages (running, the launcher, controls, settings, custom levels and the changelog)

What isn't in it:

- The game's files (`streams/`) and built levels (`build/levels/`): custom levels are built from the game's own files, so a built level holds them too. Players build the custom levels themselves, in the launcher.
- The acid cave's textures from the game: they're made from the player's own `streams/` when it's built (see its `game_textures.json`).
- The source code, the level editor's included (it's built, in `build/editor/` and `c1x_tools.exe`), the tests and the docs for working on Crash 1 N-Hanced.
- Anything of yours in `build/`, `level_src/` or the settings: only the files listed above go in.

The list is in `tools/level_editor/scripts/release.ts`, and the pages are made by `scripts/htmlDocs.ts`.
