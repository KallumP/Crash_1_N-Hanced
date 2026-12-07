import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { existsSync, mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { readLevelNote, removeLevelNote, writeLevelNote } from "../../launcher/levelNote";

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

describe("a folder without a note", () => {
  test("has none to read", () => {
    expect(readLevelNote(folder)).toBeNull();
  });

  test.each([
    ["can't be read", "{ not json"],
    ["isn't an object", "7"],
    ["has a level id that isn't a number", JSON.stringify({ levelId: "7", version: 3 })],
    ["has no version", JSON.stringify({ levelId: 7 })],
  ])("has none when its note %s", (_kind, text) => {
    noteSaying(text);
    expect(readLevelNote(folder)).toBeNull();
  });
});
