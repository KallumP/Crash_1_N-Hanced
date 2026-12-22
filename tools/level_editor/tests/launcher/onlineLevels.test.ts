import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { describe, expect, test } from "vitest";
import {
  listOnlineLevelsCommand,
  ONLINE_LEVEL_PREFIX,
  onlineLevelLine,
} from "../../launcher/onlineLevels";
import type { OnlineLevel } from "../../scripts/levelServer";

const TIDE_RUINS: OnlineLevel = {
  id: 17302,
  name: "Tide Ruins",
  author: "kallum",
  owner: "user-1",
  folder: "1_tide_ruins",
  version: 1,
  downloads: 42,
  updated: "2026-12-09",
  zipUrl: "",
  c1xVersion: "1.9",
};

// runs the command for name with stand-in levels (or why there are none); its exit
// code, what it said, and the names the list was asked for
async function listed(levels: OnlineLevel[] | { problem: string }, name = "", userId: string | null = null) {
  const said: string[] = [];
  const askedFor: string[] = [];
  const list = async (asked: string) => {
    askedFor.push(asked);
    return levels;
  };
  const exitCode = await listOnlineLevelsCommand(name, userId, (line) => said.push(line), list);
  return { exitCode, said, askedFor };
}

describe("an online level's line", () => {
  test("is its id, author, name, downloads, update day and c1x version after the prefix, between tabs", () => {
    expect(onlineLevelLine(TIDE_RUINS, null)).toBe(
      `${ONLINE_LEVEL_PREFIX}17302\tkallum\tTide Ruins\t42\t2026-12-09\t1.9`,
    );
  });

  test("has no tabs or line ends in its name or author but those", () => {
    const level = { ...TIDE_RUINS, name: "Tide\tRuins\r\n2", author: "kal\nlum" };
    expect(onlineLevelLine(level, null)).toBe(
      `${ONLINE_LEVEL_PREFIX}17302\tkal lum\tTide Ruins  2\t42\t2026-12-09\t1.9`,
    );
  });

  test("has an empty c1x version when it has none", () => {
    expect(onlineLevelLine({ ...TIDE_RUINS, c1xVersion: null }, null)).toBe(
      `${ONLINE_LEVEL_PREFIX}17302\tkallum\tTide Ruins\t42\t2026-12-09\t`,
    );
  });

  test("ends with its folder when the signed-in player uploaded it", () => {
    expect(onlineLevelLine(TIDE_RUINS, "user-1")).toBe(
      `${ONLINE_LEVEL_PREFIX}17302\tkallum\tTide Ruins\t42\t2026-12-09\t1.9\t1_tide_ruins`,
    );
  });

  test("has no folder when another player uploaded it", () => {
    expect(onlineLevelLine(TIDE_RUINS, "user-2")).toBe(
      `${ONLINE_LEVEL_PREFIX}17302\tkallum\tTide Ruins\t42\t2026-12-09\t1.9`,
    );
  });
});

describe("listing the online levels", () => {
  test("says each level's line, and works", async () => {
    const other = { ...TIDE_RUINS, id: 2, name: "Mossy Creek" };
    expect(await listed([TIDE_RUINS, other])).toMatchObject({
      exitCode: 0,
      said: [onlineLevelLine(TIDE_RUINS, null), onlineLevelLine(other, null)],
    });
  });

  test("ends the line of each level the signed-in player uploaded with its folder", async () => {
    expect((await listed([TIDE_RUINS], "", "user-1")).said[0]).toMatch(/\t1_tide_ruins$/);
  });

  test("says when there are none", async () => {
    expect(await listed([])).toMatchObject({
      exitCode: 0,
      said: ["no levels are online yet"],
    });
  });

  test("asks for the levels with the name in theirs", async () => {
    expect((await listed([TIDE_RUINS], "tide")).askedFor).toEqual(["tide"]);
  });

  test("says when none have the name in theirs", async () => {
    expect(await listed([], "zzz")).toMatchObject({
      exitCode: 0,
      said: ['no online levels have "zzz" in their name'],
    });
  });

  test("says why it couldn't list them, and fails", async () => {
    const offline = { problem: "the level server couldn't be reached (offline)" };
    expect(await listed(offline)).toMatchObject({
      exitCode: 1,
      said: ["couldn't list the online levels: the level server couldn't be reached (offline)"],
    });
  });
});

describe("what the launcher reads", () => {
  // the launcher's tests read Tide Ruins' line, with and without its folder
  const launcherTestLines = () => {
    const launcherTests = readFileSync(
      fileURLToPath(new URL("../../../../tests/test_launcher_online_levels.cpp", import.meta.url)),
      "utf8",
    );
    const lines = launcherTests.matchAll(/FindOnlineLevels\("(online level: 17302\\t[^"]*)\\n"/g);
    return [...lines].map(([, line]) => line.replace(/\\t/g, "\t"));
  };

  test("is the line the launcher's tests read another player's level from", () => {
    expect(launcherTestLines()).toContain(onlineLevelLine(TIDE_RUINS, "user-2"));
  });

  test("is the line the launcher's tests read a level of yours from", () => {
    expect(launcherTestLines()).toContain(onlineLevelLine(TIDE_RUINS, "user-1"));
  });

  test("is the line the launcher's tests read a level of yours with no c1x version from", () => {
    expect(launcherTestLines()).toContain(onlineLevelLine({ ...TIDE_RUINS, c1xVersion: null }, "user-1"));
  });

  test("starts as the launcher's code says it does", () => {
    const launcherCode = readFileSync(
      fileURLToPath(new URL("../../../../src/launcher/online_levels.cpp", import.meta.url)),
      "utf8",
    );
    expect(/#define ONLINE_LEVEL "(.*)"/.exec(launcherCode)?.[1]).toBe(
      ONLINE_LEVEL_PREFIX,
    );
  });
});
