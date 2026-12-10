# Running

To run c1x, open the [launcher](launcher.md) (`c1x_launcher.exe`) and click **Play**.

The game needs the `.nsd`/`.nsf` files from your Crash Bandicoot disc in `streams/`. The launcher checks for these files when it opens, and if any are missing it tells you which ones instead of showing **Play**.

With a disc image (`.bin` or `.iso`) made from a copy of the game you own, the launcher can extract the files for you: in its missing files message, choose the image with **Browse...** (or type its path) and click **Extract**. It says how it went below, and **Play** appears once the files are all there. It needs nothing else installed.

To add them by hand instead, copy every file in the disc's `S0` to `S3` folders into `streams/`, renamed to lowercase, then reopen the launcher.

The game boots into the title screen. With a level chosen as the launcher's **Level on title screen**, its main menu has **CUSTOM LEVEL** under **LOAD GAME**, which starts that level.
