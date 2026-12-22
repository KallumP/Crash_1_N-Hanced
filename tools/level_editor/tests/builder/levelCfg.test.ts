import { mkdirSync, mkdtempSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { describe, expect, test } from "vitest";
import { levelOptions, readLevelCfg } from "../../builder/levelCfg";
import { DEFAULT_CAMERA } from "../../src/camera";
import { DEFAULT_MUSIC, DEFAULT_MUSIC_VOLUME } from "../../src/music";
import { DEFAULT_SKY } from "../../src/sky";

// a temporary level source folder, holding level.cfg with text (if given)
function sourceFolder(text?: string): string {
  const folder = mkdtempSync(join(tmpdir(), "level-cfg-"));
  if (text !== undefined) {
    writeFileSync(join(folder, "level.cfg"), text);
  }
  return folder;
}

describe("a level's scale, turn and sky", () => {
  test("without a level.cfg, a level has the default options", () => {
    // the default scale, no turn and n. sanity beach's sky
    expect(levelOptions(sourceFolder())).toMatchObject({ scale: 400, turn: 0, sky: DEFAULT_SKY, camera: DEFAULT_CAMERA, music: DEFAULT_MUSIC, musicVolume: DEFAULT_MUSIC_VOLUME });
  });

  test("level.cfg sets them, skipping comments and blank lines", () => {
    expect(levelOptions(sourceFolder("# the castle\n\nturn = 270\nscale=2000\n"))).toMatchObject({ scale: 2000, turn: 270, sky: DEFAULT_SKY, camera: DEFAULT_CAMERA, music: DEFAULT_MUSIC, musicVolume: DEFAULT_MUSIC_VOLUME });
  });

  test("level.cfg sets the sky", () => {
    // its top and bottom colours, and how far down the screen they split
    const folder = sourceFolder("sky_top = 10, 20, 30\nsky_bottom=0,0,255\nsky_split = 100\n");
    expect(levelOptions(folder).sky).toEqual({ top: [10, 20, 30], bottom: [0, 0, 255], split: 100 });
    expect(levelOptions(sourceFolder("sky_split = 0\n")).sky).toEqual({ ...DEFAULT_SKY, split: 0 });
  });

  test("level.cfg can set just one", () => {
    expect(levelOptions(sourceFolder("turn = 90\n"))).toMatchObject({ scale: 400, turn: 90, sky: DEFAULT_SKY, camera: DEFAULT_CAMERA, music: DEFAULT_MUSIC, musicVolume: DEFAULT_MUSIC_VOLUME });
  });

  test("level.cfg sets the camera's distance and angle", () => {
    // how far the camera is from crash (times its usual distance), and how far above him it looks down from (degrees)
    expect(levelOptions(sourceFolder("camera_distance = 1.5\ncamera_angle = 30\n")).camera).toEqual({ distance: 1.5, angle: 30, view: "behind" });
    expect(levelOptions(sourceFolder("camera_angle = 60\n")).camera).toEqual({ distance: 1, angle: 60, view: "behind" });
  });

  test("level.cfg sets the camera's view: behind crash, or beside him for a side-on level", () => {
    expect(levelOptions(sourceFolder("camera_view = side\n")).camera).toEqual({ ...DEFAULT_CAMERA, view: "side" });
    expect(levelOptions(sourceFolder("camera_view = behind\n")).camera).toEqual({ ...DEFAULT_CAMERA, view: "behind" });
    expect(levelOptions(sourceFolder()).camera.view).toBe("behind");
  });

  test("level.cfg sets the music, one of the game's soundtracks", () => {
    expect(levelOptions(sourceFolder("music = the_lost_city\n")).music).toBe("the_lost_city");
  });

  test("level.cfg's music can be an audio file in the level's folder", () => {
    for (const file of ["my song.mp3", "theme.ogg", "loop.FLAC", "take2.wav"]) {
      const folder = sourceFolder(`music = ${file}\n`);
      writeFileSync(join(folder, file), "");
      expect(levelOptions(folder).music).toBe(file);
    }
  });

  test("level.cfg sets the volume of the level's own song, a percent of the game's music loudness", () => {
    expect(levelOptions(sourceFolder("music_volume = 150\n")).musicVolume).toBe(150);
    expect(levelOptions(sourceFolder("music_volume = 25\n")).musicVolume).toBe(25);
  });

  test("the version level.cfg says it was made on doesn't stop it building", () => {
    expect(levelOptions(sourceFolder("c1x_version = 1.9\nturn = 90\n")).turn).toBe(90);
  });

  test("level.cfg sets the title its loading screen shows", () => {
    expect(levelOptions(sourceFolder("title = Rock N Roll\n")).title).toBe("Rock N Roll");
  });

  test("without a title, the level's is its folder's name in words", () => {
    const folder = join(mkdtempSync(join(tmpdir(), "level-cfg-")), "2_mossy_creek");
    mkdirSync(folder);
    expect(levelOptions(folder).title).toBe("Mossy Creek");
    writeFileSync(join(folder, "level.cfg"), "title =\n");
    expect(levelOptions(folder).title).toBe("Mossy Creek");
  });

  test("ones given override level.cfg", () => {
    const folder = sourceFolder("turn = 270\nscale = 2000\n");
    expect(levelOptions(folder, { scale: 1000 })).toMatchObject({ scale: 1000, turn: 270, sky: DEFAULT_SKY, camera: DEFAULT_CAMERA, music: DEFAULT_MUSIC, musicVolume: DEFAULT_MUSIC_VOLUME });
    expect(levelOptions(folder, { turn: 0 })).toMatchObject({ scale: 2000, turn: 0, sky: DEFAULT_SKY, camera: DEFAULT_CAMERA, music: DEFAULT_MUSIC, musicVolume: DEFAULT_MUSIC_VOLUME });
  });
});

describe("a bad level.cfg is an error naming it and its line", () => {
  const readError = (text: string) => () => readLevelCfg(sourceFolder(text));

  test("a value that isn't a whole number", () => {
    expect(readError("turn = 90\nscale = big\n")).toThrow(/level\.cfg, line 2: scale has to be a whole number, not big/);
  });

  test("an unknown setting, without listing the ones there are", () => {
    expect(readError("tilt = 90\n")).toThrow(/level\.cfg, line 1: unknown setting tilt$/);
  });

  test("a sky colour that isn't three numbers from 0 to 255", () => {
    expect(readError("sky_top = 10, 20\n")).toThrow(/level\.cfg, line 1: sky_top has to be red, green, blue \(0 to 255 each\), not 10, 20/);
    expect(readError("sky_bottom = 300, 0, 0\n")).toThrow(/sky_bottom has to be red, green, blue/);
  });

  test("a sky split off the screen", () => {
    expect(readError("sky_split = 217\n")).toThrow(/level\.cfg, line 1: sky_split has to be 0 to 216, not 217/);
  });

  test("a camera distance or angle out of its range", () => {
    expect(readError("camera_distance = 4\n")).toThrow(/level\.cfg, line 1: camera_distance has to be 0\.5 to 3, not 4/);
    expect(readError("camera_distance = far\n")).toThrow(/camera_distance has to be 0\.5 to 3, not far/);
    expect(readError("camera_angle = 90\n")).toThrow(/level\.cfg, line 1: camera_angle has to be 10 to 80, not 90/);
    expect(readError("camera_angle = 30.5\n")).toThrow(/camera_angle has to be a whole number, not 30\.5/);
  });

  test("a camera view that isn't behind or side", () => {
    expect(readError("camera_view = above\n")).toThrow(/level\.cfg, line 1: camera_view has to be behind or side, not above/);
    expect(readError("camera_view =\n")).toThrow(/camera_view has to be behind or side, not nothing/);
  });

  test("music that isn't one of the soundtracks, without listing them", () => {
    expect(readError("music = sunset_vista\n")).toThrow(/level\.cfg, line 1: music has to be one of the game's songs, or an audio file in the level's folder, not sunset_vista$/);
  });

  test("music naming an audio file the level's folder doesn't have", () => {
    expect(readError("music = missing.mp3\n")).toThrow(/level\.cfg, line 1: music is missing\.mp3, but the level's folder has no file called that/);
  });

  test("music naming a file that isn't audio the game plays", () => {
    expect(readError("music = notes.txt\n")).toThrow(/music has to be one of the game's songs, or an audio file in the level's folder, not notes\.txt$/);
  });

  test("a song volume out of its range, or not a whole percent", () => {
    expect(readError("music_volume = 300\n")).toThrow(/level\.cfg, line 1: music_volume has to be 25 to 200, not 300/);
    expect(readError("music_volume = 10\n")).toThrow(/music_volume has to be 25 to 200, not 10/);
    expect(readError("music_volume = 50.5\n")).toThrow(/music_volume has to be a whole number, not 50\.5/);
  });

  test("a title the loading screen can't draw", () => {
    expect(readError("title = Café\n")).toThrow(/level\.cfg, line 1: a title can only have letters, spaces and .*, not é/);
  });

  test("a line without a value", () => {
    expect(readError("scale\n")).toThrow(/level\.cfg, line 1: expected key = value/);
  });
});
