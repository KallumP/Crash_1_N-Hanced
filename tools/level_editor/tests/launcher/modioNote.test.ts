import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { mkdtempSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { readModioNote, writeModioNote } from "../../launcher/modioNote";

let folder: string; // a stand-in for a level's folder in level_src/

beforeEach(() => { folder = mkdtempSync(join(tmpdir(), "level-")); });
afterEach(() => { rmSync(folder, { recursive: true, force: true }); });

const noteSaying = (text: string) => writeFileSync(join(folder, ".modio.json"), text);

describe("a level's mod.io note", () => {
  test("reads back as written", () => {
    writeModioNote(folder, { modId: 17302, fileId: 52001 });
    expect(readModioNote(folder)).toEqual({ modId: 17302, fileId: 52001 });
  });

  test("has no file when it doesn't say one", () => {
    noteSaying(JSON.stringify({ modId: 17302 }));
    expect(readModioNote(folder)).toEqual({ modId: 17302, fileId: null });
  });

  test("has no file when its file isn't a number", () => {
    noteSaying(JSON.stringify({ modId: 17302, fileId: "52001" }));
    expect(readModioNote(folder)).toEqual({ modId: 17302, fileId: null });
  });
});

describe("a folder without a mod.io note", () => {
  test("has none to read", () => {
    expect(readModioNote(folder)).toBeNull();
  });

  test.each([
    ["can't be read", "{ not json"],
    ["isn't an object", "17302"],
    ["has a mod that isn't a number", JSON.stringify({ modId: "17302", fileId: 1 })],
  ])("has none when its note %s", (_kind, text) => {
    noteSaying(text);
    expect(readModioNote(folder)).toBeNull();
  });
});
