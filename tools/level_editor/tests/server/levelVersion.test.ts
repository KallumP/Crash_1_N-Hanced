import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { DEV_BUILD_VERSION } from "../../scripts/releaseVersion";
import { toolsCommand } from "../../scripts/tools";
import { LEVEL_VERSION_FILE, writeLevelVersion } from "../../server/levelVersion";

let root: string; // a stand-in for level_src/

beforeEach(() => {
  root = mkdtempSync(join(tmpdir(), "level-version-"));
  mkdirSync(join(root, "cave"));
  writeFileSync(join(root, "cave", "cave.obj"), "o Floor\n");
});
afterEach(() => { rmSync(root, { recursive: true, force: true }); });

const repoFile = (path: string) =>
  readFileSync(fileURLToPath(new URL(`../../../../${path}`, import.meta.url)), "utf8");
const defineIn = (path: string, name: string) =>
  new RegExp(`#define ${name} "(.*)"`).exec(repoFile(path))?.[1];
// text as a C string literal would spell it
const asCString = (text: string) => text.replace(/"/g, '\\"').replace(/\n/g, "\\n");

describe("the level version, as the launcher reads it", () => {
  test("is in the file the launcher looks for", () => {
    expect(defineIn("src/launcher/level_version.h", "LEVEL_VERSION_FILE")).toBe(LEVEL_VERSION_FILE);
  });

  test("says a dev build the way the launcher spells it", () => {
    expect(defineIn("src/pc/release_version.h", "DEV_BUILD_VERSION")).toBe(DEV_BUILD_VERSION);
  });

  test("is written as the text the launcher's tests read", () => {
    writeLevelVersion(root, "cave", "1.9");
    const written = readFileSync(join(root, "cave", LEVEL_VERSION_FILE), "utf8");
    expect(repoFile("tests/test_launcher_level_version.cpp")).toContain(`"${asCString(written)}"`);
  });

  test("is saved by the editor the launcher starts", () => {
    const subcommand = defineIn("src/launcher/level_editor.cpp", "LEVEL_EDITOR_SUBCOMMAND") ?? "";
    expect(toolsCommand([subcommand]).kind).toBe("editor");
  });
});
