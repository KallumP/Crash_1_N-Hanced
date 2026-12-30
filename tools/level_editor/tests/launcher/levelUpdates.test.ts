import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { tmpdir } from "node:os";
import { join } from "node:path";
import {
  checkLevelUpdatesCommand,
  LEVEL_UPDATE_PREFIX,
} from "../../launcher/levelUpdates";
import type { OnlineLevel } from "../../scripts/levelServer";

let root: string; // a stand-in for level_src/

beforeEach(() => { root = mkdtempSync(join(tmpdir(), "level_src-")); });
afterEach(() => { rmSync(root, { recursive: true, force: true }); });

// a level source in level_src/name, with note as its .online_level.json if given
function addLevel(name: string, note?: string) {
  mkdirSync(join(root, name));
  writeFileSync(join(root, name, `${name}.obj`), "o Floor\n");
  if (note !== undefined) {
    writeFileSync(join(root, name, ".online_level.json"), note);
  }
}

const onlineLevel = (id: number, version: number): OnlineLevel => ({
  id,
  name: `level ${id}`,
  author: "kallum",
  owner: "user-1",
  folder: `level_${id}`,
  version,
  downloads: 0,
  updated: "2026-12-09",
  zipUrl: "",
  c1xVersion: "1.9",
});

// runs the command with stand-in online levels (or why they couldn't be had);
// its exit code, what it said, and the ids each list was asked for
async function checked(online: OnlineLevel[] | { problem: string }) {
  const said: string[] = [];
  const askedFor: number[][] = [];
  const list = async (ids: number[]) => {
    askedFor.push(ids);
    return online;
  };
  const exitCode = await checkLevelUpdatesCommand(root, (line) => said.push(line), list);
  return { exitCode, said, askedFor };
}

const TIDE_NOTE = JSON.stringify({ levelId: 17302, version: 1 });

describe("checking downloaded levels for updates", () => {
  test("says a level with a newer version online than the one downloaded", async () => {
    addLevel("tide", TIDE_NOTE);
    expect((await checked([onlineLevel(17302, 2)])).said).toEqual([
      `${LEVEL_UPDATE_PREFIX}tide\t17302`,
    ]);
  });

  test("works once the level server answers", async () => {
    addLevel("tide", TIDE_NOTE);
    expect((await checked([onlineLevel(17302, 2)])).exitCode).toBe(0);
  });

  test("says nothing of a level whose version is the one downloaded", async () => {
    addLevel("tide", TIDE_NOTE);
    expect((await checked([onlineLevel(17302, 1)])).said).toEqual([]);
  });

  test("says nothing of a level downloaded at a newer version than is listed", async () => {
    addLevel("tide", JSON.stringify({ levelId: 17302, version: 3 }));
    expect((await checked([onlineLevel(17302, 2)])).said).toEqual([]);
  });

  test("says nothing of a level taken offline", async () => {
    addLevel("tide", TIDE_NOTE);
    expect((await checked([])).said).toEqual([]);
  });

  test("asks the level server once, for every downloaded level", async () => {
    addLevel("tide", TIDE_NOTE);
    addLevel("cave", JSON.stringify({ levelId: 17400, version: 5 }));
    const { askedFor } = await checked([]);
    const sorted = askedFor.map((ids) => [...ids].sort((a, b) => a - b));
    expect(sorted).toEqual([[17302, 17400]]);
  });

  test("leaves out a level that's one of the player's own", async () => {
    addLevel("tide");
    expect((await checked([onlineLevel(17302, 2)])).said).toEqual([]);
  });

  test("leaves out a level whose note doesn't say its version, asking the level server nothing", async () => {
    addLevel("tide", JSON.stringify({ levelId: 17302 }));
    const { said, askedFor } = await checked([onlineLevel(17302, 2)]);
    expect({ said, askedFor }).toEqual({ said: [], askedFor: [] });
  });

  test("leaves out a file in level_src", async () => {
    writeFileSync(join(root, "notes.txt"), TIDE_NOTE);
    expect((await checked([])).askedFor).toEqual([]);
  });

  test("says why it can't tell", async () => {
    addLevel("tide", TIDE_NOTE);
    expect(await checked({ problem: "the level server didn't answer." })).toMatchObject({
      exitCode: 1,
      said: ["couldn't check the downloaded levels for updates: the level server didn't answer."],
    });
  });
});

describe("checking with no level_src", () => {
  test("says nothing, and works", async () => {
    rmSync(root, { recursive: true });
    expect(await checked([])).toEqual({ exitCode: 0, said: [], askedFor: [] });
  });
});

describe("what the launcher reads", () => {
  test("is the line its tests read", async () => {
    addLevel("1_tide_ruins", TIDE_NOTE);
    const { said } = await checked([onlineLevel(17302, 2)]);
    const url = new URL(
      "../../../../tests/test_launcher_level_updates.cpp",
      import.meta.url,
    );
    const launcherTest = readFileSync(fileURLToPath(url), "utf8");
    expect(launcherTest).toContain(JSON.stringify(`${said[0]}\n`));
  });

  test("starts as the launcher's code says it does", () => {
    const launcherCode = readFileSync(
      fileURLToPath(new URL("../../../../src/launcher/level_updates.cpp", import.meta.url)),
      "utf8",
    );
    expect(/#define LEVEL_UPDATE_PREFIX "(.*)"/.exec(launcherCode)?.[1]).toBe(
      LEVEL_UPDATE_PREFIX,
    );
  });
});
