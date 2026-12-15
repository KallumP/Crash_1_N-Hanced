import { afterEach, beforeEach, describe, expect, test } from "vitest";
import {
  mkdirSync,
  mkdtempSync,
  readdirSync,
  readFileSync,
  renameSync,
  rmSync,
  writeFileSync,
} from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { strToU8, zipSync } from "fflate";
import { unzipLevel } from "../../launcher/levelUnzip";

let root: string; // a stand-in for level_src/

beforeEach(() => { root = mkdtempSync(join(tmpdir(), "level_src-")); });
afterEach(() => { rmSync(root, { recursive: true, force: true }); });

// a zip of files, each with its own path as its text, and the folders given
function zipOf(paths: string[], folders: string[] = []): Uint8Array {
  const files = Object.fromEntries(paths.map((path) => [path, strToU8(path)]));
  const folderEntries = Object.fromEntries(
    folders.map((folder) => [folder, new Uint8Array()]),
  );
  return zipSync({ ...folderEntries, ...files });
}

const NOTE = { levelId: 7, version: 3 };
const TIDE_RUINS = ["1_tide_ruins/tide_ruins.obj", "1_tide_ruins/level.cfg"];
const filesIn = (name: string) => readdirSync(join(root, name)).sort();

describe("unzipping a level", () => {
  test("puts its folder in level_src, succeeding", () => {
    expect(unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE)).toEqual({});
    expect(readFileSync(join(root, "1_tide_ruins", "tide_ruins.obj"), "utf8")).toBe(
      "1_tide_ruins/tide_ruins.obj",
    );
  });

  test("notes which online level and version it is", () => {
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE);
    const note = readFileSync(join(root, "1_tide_ruins", ".online_level.json"), "utf8");
    expect(JSON.parse(note)).toEqual(NOTE);
  });

  test("skips folders inside the level's folder", () => {
    unzipLevel(
      root,
      "1_tide_ruins",
      zipOf([...TIDE_RUINS, "1_tide_ruins/backup/old.obj"]),
      NOTE,
    );
    expect(filesIn("1_tide_ruins")).toEqual([
      ".online_level.json",
      "level.cfg",
      "tide_ruins.obj",
    ]);
  });

  test.each([
    "1_tide_ruins/..\\escape.obj",
    "1_tide_ruins/C:escape.obj",
    "1_tide_ruins/..",
  ])(
    "skips a file whose name could leave the level's folder: %j",
    (path) => {
      unzipLevel(root, "1_tide_ruins", zipOf([...TIDE_RUINS, path]), NOTE);
      expect(filesIn("1_tide_ruins")).toEqual([
        ".online_level.json",
        "level.cfg",
        "tide_ruins.obj",
      ]);
      expect(readdirSync(root)).toEqual(["1_tide_ruins"]);
    },
  );

  test.each(["1_tide_ruins/make_level.py", "1_tide_ruins/setup.exe", "1_tide_ruins/.hidden.png"])(
    "skips a file that isn't a level's: %j",
    (path) => {
      unzipLevel(root, "1_tide_ruins", zipOf([...TIDE_RUINS, path]), NOTE);
      expect(filesIn("1_tide_ruins")).toEqual([
        ".online_level.json",
        "level.cfg",
        "tide_ruins.obj",
      ]);
    },
  );

  test("replaces the level downloaded from the same online level before", () => {
    unzipLevel(root, "1_tide_ruins", zipOf([...TIDE_RUINS, "1_tide_ruins/old.png"]), NOTE);
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE);
    expect(filesIn("1_tide_ruins")).toEqual([
      ".online_level.json",
      "level.cfg",
      "tide_ruins.obj",
    ]);
  });
});

describe("unzipping a level of the player's own", () => {
  const OWN = { isOwn: true };

  test("notes nothing", () => {
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE, OWN);
    expect(filesIn("1_tide_ruins")).toEqual(["level.cfg", "tide_ruins.obj"]);
  });

  test("replaces a copy of it with a note", () => {
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE);
    expect(unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE, OWN)).toEqual({});
  });

  test("says the player has it already when it's in level_src with no note", () => {
    mkdirSync(join(root, "1_tide_ruins"));
    expect(unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE, OWN)).toEqual({
      problem: 'You have this level already: it\'s in the "View local levels" tab.',
    });
  });
});

describe("a new version that can't be written", () => {
  const unwritable = `1_tide_ruins/${"x".repeat(300)}.png`; // longer than a file name may be

  test("says why", () => {
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE);
    const result = unzipLevel(root, "1_tide_ruins", zipOf([...TIDE_RUINS, unwritable]), { ...NOTE, version: 4 });
    expect(result).toMatchObject({ problem: expect.stringContaining("The level couldn't be written") });
  });

  test("keeps the version already downloaded", () => {
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE);
    unzipLevel(root, "1_tide_ruins", zipOf([...TIDE_RUINS, unwritable]), { ...NOTE, version: 4 });
    expect(JSON.parse(readFileSync(join(root, "1_tide_ruins", ".online_level.json"), "utf8"))).toEqual(NOTE);
  });

  test("leaves nothing else in level_src", () => {
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE);
    unzipLevel(root, "1_tide_ruins", zipOf([...TIDE_RUINS, unwritable]), { ...NOTE, version: 4 });
    expect(readdirSync(root)).toEqual(["1_tide_ruins"]);
  });
});

describe("other folders downloaded from the same online level", () => {
  test("are replaced, as one renamed is the same level", () => {
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE);
    renameSync(join(root, "1_tide_ruins"), join(root, "tide_renamed"));
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE);
    expect(readdirSync(root)).toEqual(["1_tide_ruins"]);
  });

  test("leave a level downloaded from another online level", () => {
    unzipLevel(root, "cave", zipOf(["cave/cave.obj"]), { levelId: 1, version: 1 });
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE);
    expect(readdirSync(root).sort()).toEqual(["1_tide_ruins", "cave"]);
  });

  test("leave a level of the player's own", () => {
    mkdirSync(join(root, "mine"));
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE);
    expect(readdirSync(root).sort()).toEqual(["1_tide_ruins", "mine"]);
  });
});

describe("a zip that can't be unzipped as a level", () => {
  test("has its files outside a folder", () => {
    expect(unzipLevel(root, "1_tide_ruins", zipOf(["tide_ruins.obj"]), NOTE)).toEqual({
      problem: "The zip must hold only the level's folder, 1_tide_ruins.",
    });
  });

  test("holds another folder beside the level's", () => {
    expect(unzipLevel(root, "1_tide_ruins", zipOf([...TIDE_RUINS, "cave/cave.obj"]), NOTE)).toEqual({
      problem: "The zip must hold only the level's folder, 1_tide_ruins.",
    });
  });

  test("has no map", () => {
    expect(unzipLevel(root, "1_tide_ruins", zipOf(["1_tide_ruins/level.cfg"]), NOTE)).toEqual({
      problem: "1_tide_ruins has no map (a .obj) in it.",
    });
  });

  test("has a folder the game can't boot by its name", () => {
    const zip = zipOf(["tide ruins/tide_ruins.obj"]);
    expect(unzipLevel(root, "tide ruins", zip, NOTE)).toEqual({
      problem: "The level's folder, tide ruins, can only have letters, digits, _ and - in its name.",
    });
  });

  test("would replace a level that wasn't downloaded", () => {
    mkdirSync(join(root, "1_tide_ruins"));
    writeFileSync(join(root, "1_tide_ruins", "mine.obj"), "mine");
    expect(unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE)).toEqual({
      problem: "There's already a level called 1_tide_ruins in the \"View local levels\" tab. "
        + "If it's this one, you have it already; if not, rename its folder in level_src first.",
    });
    expect(filesIn("1_tide_ruins")).toEqual(["mine.obj"]);
  });

  test("would replace a level whose note can't be read", () => {
    mkdirSync(join(root, "1_tide_ruins"));
    writeFileSync(join(root, "1_tide_ruins", ".online_level.json"), "{ not json");
    expect(unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE)).toEqual({
      problem: "There's already a level called 1_tide_ruins in the \"View local levels\" tab. "
        + "If it's this one, you have it already; if not, rename its folder in level_src first.",
    });
  });

  test("would replace a level from another online level", () => {
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), { levelId: 1, version: 1 });
    expect(unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE)).toEqual({
      problem: "There's already a level called 1_tide_ruins in the \"View local levels\" tab. "
        + "If it's this one, you have it already; if not, rename its folder in level_src first.",
    });
  });

  test("unzips to more than the most a level may be", () => {
    const fewBytes = 10;
    expect(unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE, { unzippedMax: fewBytes })).toEqual({
      problem: "The level is too big once unzipped.",
    });
  });

  test("too big once unzipped, writes nothing", () => {
    unzipLevel(root, "1_tide_ruins", zipOf(TIDE_RUINS), NOTE, { unzippedMax: 10 });
    expect(readdirSync(root)).toEqual([]);
  });

  test("isn't a zip", () => {
    expect(unzipLevel(root, "1_tide_ruins", new Uint8Array([1, 2, 3]), NOTE)).toEqual({
      problem: "The download isn't a zip.",
    });
  });
});
