Custom levels
- Bonus levels
- Gem paths
- Custom island with custom levels
- How do animated textures work? Stream levels have animated looking water



Editor
- jaws of darkness horizontal spike trap obstacle
- allow spacees in the level name folder
- delete a level. need to know how to do this using the api or just request it by email to me
- cant grab axis through a model. It just does normal drag on the model
- zone size chooser? Should show error if a zone has too many objects
- invisible walls
- death zones

- the text about the game booting should go away once any changes are detected.
- prisoner hands
- different textuers for moving platforms? Some are the same code, but select what level the textures come from 
    - wall platforms and rotating platforms from slippery climb + sunset vista, 
    - inter map moving platforms, jaws of darkness + castle machinery, fumbling
- outlines dont always show as outlines, there is some weird behaviour in the editor



speed run mode
- Record the time take to complete each level along side which level was played, should be stored in a times folder, like inputs
- The final table should be like this "Level | Total time | Level time"


local multiplayer
- way to assign a controller to a player (if you want p1 on keyboard, and p2 on controller 1)

time trails
- Should be able to start a time trail by running over a clock object at the start of the level
- Should store the time from the start to the end
- Some boxes pause timer (i will define what box from each level)
- The end should show what relic was gotten (i define the time bands, bronze, gold plat)
- Show the relic list somewhere?

Generic
- reveal video should be called the "friend slop update"
- frosted fork should be a downloadable level rather than built into the game
- stuck in boulders. Boot me into every base game level so that i can see where the spawns are. And also boot into every base level's checkpoint as two player. The boulders one should get p2 stuck, but we need to see what others this will happen to. Spawns are happening outside of playable areas still
- in two player mode, when camera gets too far away from a player they fall out of the game. Very repeatabile, in nsanity, get p2 and p1 to past the first pit, then one of the players walks backwards. the player left behind falls to death. Fix this, both players should load geometry
- how to make other models work for the hog ride. We already have two crash models working
- an out of date level should rebuild when clicking play. This should happen at least for the base levels
- acid rain is still not showing the whole map, second section doesnt show far back
- play as models from crash 2 and 3, read from the player's own disc images (the launcher extracts them like crash 1's), converted from their model, animation and texture formats into crash 1's at load
    - coco: crash 2 and 3, with her own animations
    - fake crash: crash 2 and 3 (not in crash 1's files)
- europe support
- Jaws of Darkness's demo drifts from its recording: Crash dies 5 times in it
- linux download downloads a windows version...

- sunset vista demo gameplay doesnt playback properly
- jaws of darkness demo gamplay isnt right
- the lab demo gamplay isnt isnt right
- arrow iron crate rendering split in great gate
- a custom level's full sort list longer than its buffer (16383 ids) overflows it when loaded (SlstUpdate in src/slst.c copies it unchecked, as do the old type 1 changes): refuse or cut it to SlstPolyIdCount, as wide changes do. the builder never writes one, so only a broken or crafted level file
- the texture cache matches a texture by page, place, colour depth and uv region, not palette or blend mode (TextureLookup in src/pc/gfx/tex.c), so two polygons on one region with different palettes or blending share whichever was drawn first
    - first scan the levels for regions used with more than one palette or blend mode, to see if it ever shows
