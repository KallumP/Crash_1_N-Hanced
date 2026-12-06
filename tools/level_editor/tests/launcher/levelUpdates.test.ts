import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { tmpdir } from "node:os";
import { join } from "node:path";
import {
  checkLevelUpdatesCommand,
  LEVEL_UPDATE_PREFIX,
} from "../../launcher/levelUpdates";
import type { OnlineLevel } from "../../scripts/modio";

let root: string; // a stand-in for level_src/

beforeEach(() => { root = mkdtempSync(join(tmpdir(), "level_src-")); });
afterEach(() => { rmSync(root, { recursive: true, force: true }); });

// a level source in level_src/name, with note as its .modio.json if given
function addLevel(name: string, note?: string) {
  mkdirSync(join(root, name));
  writeFileSync(join(root, name, `${name}.obj`), "o Floor\n");
  if (note !== undefined) {
    writeFileSync(join(root, name, ".modio.json"), note);
  }
}

const onlineLevel = (id: number, fileId: number): OnlineLevel => ({
  id,
  name: `level ${id}`,
  author: "kallum",
  fileUrl: "",
  fileId,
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

const TIDE_NOTE = JSON.stringify({ modId: 17302, fileId: 1 });

describe("checking downloaded levels for updates", () => {
  test("says a level whose file on mod.io isn't the one downloaded", async () => {
    addLevel("tide", TIDE_NOTE);
    expect((await checked([onlineLevel(17302, 2)])).said).toEqual([
      `${LEVEL_UPDATE_PREFIX}tide\t17302`,
    ]);
  });

  test("works once mod.io answers", async () => {
    addLevel("tide", TIDE_NOTE);
    expect((await checked([onlineLevel(17302, 2)])).exitCode).toBe(0);
  });

  test("says nothing of a level whose file is the one downloaded", async () => {
    addLevel("tide", TIDE_NOTE);
    expect((await checked([onlineLevel(17302, 1)])).said).toEqual([]);
  });

  test("says nothing of a level taken off mod.io", async () => {
    addLevel("tide", TIDE_NOTE);
    expect((await checked([])).said).toEqual([]);
  });

  test("asks mod.io once, for every level noting its file", async () => {
    addLevel("tide", TIDE_NOTE);
    addLevel("cave", JSON.stringify({ modId: 17400, fileId: 5 }));
    const { askedFor } = await checked([]);
    expect(askedFor.map((ids) => [...ids].sort((a, b) => a - b))).toEqual([[17302, 17400]]);
  });

  test.each([
    ["one of the player's own", undefined],
    ["one whose note doesn't say its file", JSON.stringify({ modId: 17302 })],
    ["one whose note can't be read", "{ not json"],
  ])("leaves out a level that's %s", async (_kind, note) => {
    addLevel("tide", note);
    expect((await checked([onlineLevel(17302, 2)])).said).toEqual([]);
  });

  test("asks mod.io nothing when no level notes its file", async () => {
    addLevel("tide", JSON.stringify({ modId: 17302 }));
    expect((await checked([])).askedFor).toEqual([]);
  });

  test("leaves out a file in level_src", async () => {
    writeFileSync(join(root, "notes.txt"), TIDE_NOTE);
    expect((await checked([])).askedFor).toEqual([]);
  });

  test("says why it can't tell", async () => {
    addLevel("tide", TIDE_NOTE);
    expect(await checked({ problem: "mod.io didn't answer." })).toMatchObject({
      exitCode: 1,
      said: ["couldn't check the downloaded levels for updates: mod.io didn't answer."],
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
    addLevel("1_tide_ruins", JSON.stringify({ modId: 17302, fileId: 1 }));
    const { said } = await checked([onlineLevel(17302, 2)]);
    const launcherTest = readFileSync(
      fileURLToPath(new URL("../../../../tests/test_launcher_level_updates.c", import.meta.url)),
      "utf8",
    );
    expect(launcherTest).toContain(JSON.stringify(`${said[0]}\n`));
  });

  test("starts as the launcher's code says it does", () => {
    const launcherCode = readFileSync(
      fileURLToPath(new URL("../../../../src/launcher/level_updates.c", import.meta.url)),
      "utf8",
    );
    expect(/#define LEVEL_UPDATE_PREFIX "(.*)"/.exec(launcherCode)?.[1]).toBe(
      LEVEL_UPDATE_PREFIX,
    );
  });
});
