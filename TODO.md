# Custom levels
- Bonus levels
- Gem paths
- Custom island with custom levels
- How do animated textures work? Stream levels have animated looking water
- custom map camera doesnt go behind spawn
- the floor on frosted doesnt show the shaddow outline

# Editor
- the rats from lights out arent in the editor
- ability to edit base levels
- the level server should refuse a zip at upload that doesn't hold just the level's folder of a level's kinds of files (an edge function doing the upload, with direct storage writes revoked); for now only the launcher's download checks it
- a kallump/kallum179 user only way to moderate the supabase, maybe a webpage
- new map option in the level editor?, maybe this lets you select a blender file and does the export automatically?
- custom background optionn
- jaws of darkness horizontal spike trap obstacle
- allow spacees in the level name folder
- delete a level. need to know how to do this using the api or just request it by email to me
- cant grab axis through a model. It just does normal drag on the model
- zone size chooser? Should show error if a zone has too many objects
- a platform that moves on touch vanishes under Crash once it's carried him about two zones (~80 m) from where it starts: the game ends an object when its start zone is no longer next to the camera's. Keep it alive while he rides it, or warn in the editor when a path is that long
- invisible walls
- death zones

- prisoner hands
- different textuers for moving platforms? Some are the same code, but select what level the textures come from 
    - wall platforms and rotating platforms from slippery climb + sunset vista, 
    - inter map moving platforms, jaws of darkness + castle machinery, fumbling
- outlines dont always show as outlines, there is some weird behaviour in the editor

# speed run mode
- Record the time take to complete each level along side which level was played, should be stored in a times folder, like inputs
- The final table should be like this "Level | Total time | Level time"

# local multiplayer
- way to assign a controller to a player (if you want p1 on keyboard, and p2 on controller 1)

# time trails
- Should be able to start a time trail by running over a clock object at the start of the level
- Should store the time from the start to the end
- Some boxes pause timer (i will define what box from each level)
- The end should show what relic was gotten (i define the time bands, bronze, gold plat)
- Show the relic list somewhere?

# co-op
- show both players in the end screens
- one player reaching an end pad should end the level even while the other is dying (now the death wins and both go back to the checkpoint)
- lights out and fumbling in the dark with death-proof gems: player two doesn't get his mask back after a death, and with last one standing player one doesn't either when he respawns on his own

# Generic
- fur color: hedgehog crash (brown colors), sonic crash (blue colors), mario?, zelda?
- crash when spinning gunman in cortext power replay: "2026-12-23_01-17-25"
- stormy ascent in widescreen: the sky ends before the right edge at the start, leaving black
- the lost city and sunset vista in widescreen: black at the left edge at the start, where the level runs out
- after 1.9 is released: name the release zip crash_1_n-hanced_vx.x_windows.zip and the launcher Crash_1_N-Hanced.exe (1.9 can update to both names; earlier versions can't)
- options page doesnt work on main menu. This could hold game settings, to change on the fly
- pit and static pillars in boulder levels render badly. Should be able to generate this terain on load when in first person.
- react web page on firebase for downloads and version history, should mention the combined view count of the official videos
- play as models from crash 2 and 3, read from the player's own disc images (the launcher extracts them like crash 1's), converted from their model, animation and texture formats into crash 1's at load
    - coco: crash 2 and 3, with her own animations
    - fake crash: crash 2 and 3 (not in crash 1's files)
- arrow iron crate rendering split in great gate

- option to make crash ride an na miata instead of a hog
- `npm run tools-exe` on its own makes a build/c1x_tools that can't run on Fedora (its node is a shared libnode); ./rebuild.sh downloads a node it can use, so build with that
- first and third person: looking far ahead or behind, the level stops and you see black. it should carry on further (the boulder levels already go a bit further than the rest)
- two player camera needs to bind to the closest player better. Things like jumping triggers it, it should be closest to the point on the floor if possible on front on levels
- how to make other models work for the hog ride. We already have two crash models working
- once a replay finishes and hands back to the keyboard, what is played after is not recorded, so a run cannot be carried on from a replay
- acid rain is still not showing the whole map, second section doesnt show far back
- europe support
- tawna bonus 2 (booted straight into) didnt look like it had an ending, maybe none of the bonus rounds do
- linux download downloads a windows version...

# demos
- sunset vista demo gameplay doesnt playback properly
- Jaws of Darkness's demo drifts from its recording: Crash dies 5 times in it
- the lab demo gamplay isnt isnt right

# found while doing other tickets
- a custom level's full sort list longer than its buffer (16383 ids) overflows it when loaded (SlstUpdate in src/slst.c copies it unchecked, as do the old type 1 changes): refuse or cut it to SlstPolyIdCount, as wide changes do. the builder never writes one, so only a broken or crafted level file
- the texture cache matches a texture by page, place, colour depth and uv region, not palette or blend mode (TextureLookup in src/pc/gfx/tex.c), so two polygons on one region with different palettes or blending share whichever was drawn first
    - first scan the levels for regions used with more than one palette or blend mode, to see if it ever shows
