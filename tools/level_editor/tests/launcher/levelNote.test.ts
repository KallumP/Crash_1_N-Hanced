import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { LEVEL_NOTE, readLevelNote, removeLevelNote, writeLevelNote } from "../../launcher/levelNote";

let folder: string; // a stand-in for a level's folder in level_src/

beforeEach(() => { folder = mkdtempSync(join(tmpdir(), "level-")); });
afterEach(() => { rmSync(folder, { recursive: true, force: true }); });

const notePath = () => join(folder, ".online_level.json");
const noteSaying = (text: string) => writeFileSync(notePath(), text);

describe("a downloaded level's note", () => {
  test("reads back as written", () => {
    writeLevelNote(folder, { levelId: 7, version: 3 });
    expect(readLevelNote(folder)).toEqual({ levelId: 7, version: 3 });
  });

  test("is gone once removed", () => {
    writeLevelNote(folder, { levelId: 7, version: 3 });
    removeLevelNote(folder);
    expect(existsSync(notePath())).toBe(false);
  });
});

describe("a level's note that can't be used", () => {
  test("is none when the folder has no note", () => {
    expect(readLevelNote(folder)).toBeNull();
  });

  test.each([
    ["can't be read", "{ not json"],
    ["isn't an object", "7"],
    ["has a level id that isn't a number", JSON.stringify({ levelId: "7", version: 3 })],
    ["has no version", JSON.stringify({ levelId: 7 })],
  ])("is none when it %s", (_kind, text) => {
    noteSaying(text);
    expect(readLevelNote(folder)).toBeNull();
  });
});

describe("the note as the launcher reads it", () => {
  const launcherCode = () => readFileSync(
    fileURLToPath(new URL("../../../../src/launcher/levels.cpp", import.meta.url)),
    "utf8",
  );

  test("is the file the launcher reads", () => {
    expect(launcherCode()).toContain(`#define LEVEL_NOTE "${LEVEL_NOTE}"`);
  });

  test("has the level id key the launcher looks for", () => {
    const key = /#define LEVEL_NOTE_ID_KEY "(.*)"/.exec(launcherCode())?.[1].replace(/\\"/g, '"');
    writeLevelNote(folder, { levelId: 7, version: 3 });
    expect(readFileSync(notePath(), "utf8")).toContain(key);
  });
});
