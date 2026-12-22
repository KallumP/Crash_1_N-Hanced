import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { existsSync, mkdtempSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { strToU8, zipSync } from "fflate";
import {
  DOWNLOADED_INTO,
  DOWNLOADED_PREFIX,
  downloadLevelCommand,
  type DownloadCalls,
} from "../../launcher/levelDownload";
import type { Problem } from "../../scripts/answer";
import type { OnlineLevel } from "../../scripts/levelServer";

let root: string; // a stand-in for level_src/

beforeEach(() => { root = mkdtempSync(join(tmpdir(), "level_src-")); });
afterEach(() => { rmSync(root, { recursive: true, force: true }); });

const TIDE_RUINS: OnlineLevel = {
  id: 7,
  name: "Tide Ruins",
  author: "kallum",
  owner: "user-1",
  folder: "1_tide_ruins",
  version: 3,
  downloads: 0,
  updated: "2026-12-09",
  zipUrl: "https://example.supabase.co/storage/v1/object/public/levels/u/1_tide_ruins/3.zip",
  c1xVersion: "1.9",
};
const ZIP = zipSync({ "1_tide_ruins/tide_ruins.obj": strToU8("o Floor\n") });

// stand-ins for the level server and the build, answering as given, and what they were asked
type StandInAnswers = Partial<{
  level: { problem: string };
  zip: Problem;
  count: { problem: string };
  builds: boolean;
}>;

function standInCalls(answers: StandInAnswers = {}) {
  const asked = {
    ids: [] as number[],
    urls: [] as string[],
    counted: [] as number[],
    built: [] as string[],
  };
  const calls: DownloadCalls = {
    fetchOnlineLevel: async (id) => {
      asked.ids.push(id);
      return answers.level ?? TIDE_RUINS;
    },
    downloadFile: async (url) => {
      asked.urls.push(url);
      return answers.zip ?? ZIP;
    },
    countDownload: async (id) => {
      asked.counted.push(id);
      return answers.count ?? {};
    },
    buildLevel: (name) => {
      asked.built.push(name);
      return answers.builds ?? true;
    },
  };
  return { calls, asked };
}

async function download(calls: DownloadCalls, userId: string | null = null) {
  const said: string[] = [];
  const exitCode = await downloadLevelCommand(
    root,
    7,
    userId,
    (line) => said.push(line),
    calls,
  );
  return { exitCode, said };
}

describe("downloading a level", () => {
  test("downloads its newest version's zip", async () => {
    const { calls, asked } = standInCalls();
    await download(calls);
    expect([asked.ids, asked.urls]).toEqual([[7], [TIDE_RUINS.zipUrl]]);
  });

  test("notes which online level and version it is", async () => {
    await download(standInCalls().calls);
    const note = readFileSync(join(root, "1_tide_ruins", ".online_level.json"), "utf8");
    expect(JSON.parse(note)).toEqual({ levelId: 7, version: 3 });
  });

  test("counts the download", async () => {
    const { calls, asked } = standInCalls();
    await download(calls);
    expect(asked.counted).toEqual([7]);
  });

  test("doesn't count an update of a level already downloaded", async () => {
    const { calls, asked } = standInCalls();
    await download(calls);
    await download(calls);
    expect(asked.counted).toEqual([7]);
  });

  test("builds it when the download can't be counted", async () => {
    const { calls, asked } = standInCalls({ count: { problem: "offline" } });
    await download(calls);
    expect(asked.built).toEqual(["1_tide_ruins"]);
  });

  test("says it downloaded, succeeding", async () => {
    expect(await download(standInCalls().calls)).toEqual({
      exitCode: 0,
      said: ["downloaded Tide Ruins into level_src/1_tide_ruins"],
    });
  });

  test("builds it", async () => {
    const { calls, asked } = standInCalls();
    await download(calls);
    expect(asked.built).toEqual(["1_tide_ruins"]);
  });

  test("fails when it doesn't build", async () => {
    expect((await download(standInCalls({ builds: false }).calls)).exitCode).toBe(1);
  });
});

describe("downloading a level the signed-in player uploaded", () => {
  const noteOf = () => join(root, "1_tide_ruins", ".online_level.json");

  test("notes nothing, so it's one of their own", async () => {
    await download(standInCalls().calls, "user-1");
    expect(existsSync(noteOf())).toBe(false);
  });

  test("doesn't count the download", async () => {
    const { calls, asked } = standInCalls();
    await download(calls, "user-1");
    expect(asked.counted).toEqual([]);
  });

  test("replaces a copy downloaded while signed out with one noting nothing", async () => {
    await download(standInCalls().calls);
    await download(standInCalls().calls, "user-1");
    expect(existsSync(noteOf())).toBe(false);
  });

  test("builds it", async () => {
    const { calls, asked } = standInCalls();
    await download(calls, "user-1");
    expect(asked.built).toEqual(["1_tide_ruins"]);
  });
});

describe("downloading a level another player uploaded, signed in", () => {
  test("notes which online level and version it is", async () => {
    await download(standInCalls().calls, "user-2");
    const note = readFileSync(join(root, "1_tide_ruins", ".online_level.json"), "utf8");
    expect(JSON.parse(note)).toEqual({ levelId: 7, version: 3 });
  });

  test("counts the download", async () => {
    const { calls, asked } = standInCalls();
    await download(calls, "user-2");
    expect(asked.counted).toEqual([7]);
  });
});

describe("a level that can't be downloaded", () => {
  test("says why the level server wouldn't give it", async () => {
    const { calls } = standInCalls({ level: { problem: "Level 7 isn't online." } });
    expect(await download(calls)).toEqual({
      exitCode: 1,
      said: ["couldn't download level 7: Level 7 isn't online."],
    });
  });

  test("says why its zip didn't download", async () => {
    const failed = { problem: "the download answered 500", status: 500 };
    const { calls } = standInCalls({ zip: failed });
    expect(await download(calls)).toEqual({
      exitCode: 1,
      said: ["couldn't download level 7: the download answered 500"],
    });
  });

  test("says its zip holds another folder than the level's", async () => {
    const { calls } = standInCalls();
    calls.fetchOnlineLevel = async () => ({ ...TIDE_RUINS, folder: "cave" });
    expect(await download(calls)).toEqual({
      exitCode: 1,
      said: ["couldn't download level 7: The zip must hold only the level's folder, cave."],
    });
  });

  test("fails when it can't be unzipped", async () => {
    const { calls } = standInCalls();
    calls.downloadFile = async () => new Uint8Array([1, 2, 3]);
    expect((await download(calls)).exitCode).toBe(1);
  });

  test("builds or counts nothing when it can't be unzipped", async () => {
    const { calls, asked } = standInCalls();
    calls.downloadFile = async () => new Uint8Array([1, 2, 3]);
    await download(calls);
    expect([asked.counted, asked.built]).toEqual([[], []]);
  });
});

describe("the line saying a level downloaded", () => {
  test("starts as the launcher's code looks for", () => {
    const launcherCode = readFileSync(
      fileURLToPath(new URL("../../../../src/launcher/online_levels.cpp", import.meta.url)),
      "utf8",
    );
    expect(launcherCode).toContain(`#define DOWNLOADED "${DOWNLOADED_PREFIX}"`);
  });

  test("names its folder after the text the launcher's code looks for", () => {
    const launcherCode = readFileSync(
      fileURLToPath(new URL("../../../../src/launcher/online_levels.cpp", import.meta.url)),
      "utf8",
    );
    expect(launcherCode).toContain(`#define DOWNLOADED_INTO "${DOWNLOADED_INTO}"`);
  });
});
