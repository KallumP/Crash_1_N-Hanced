import { afterEach, beforeEach, describe, expect, test, vi } from "vitest";
import { mkdirSync, mkdtempSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { strToU8, zipSync } from "fflate";
import { toolsHandlers } from "../../scripts/tools";
import { saveSignIn } from "../../scripts/playerSignIn";
import type { OnlineLevel } from "../../scripts/levelServer";

let repo: string;
beforeEach(() => {
  repo = mkdtempSync(join(tmpdir(), "tools-repo-"));
  mkdirSync(join(repo, "level_src"));
  saveSignIn(repo, { token: "access", refreshToken: "refresh", expires: 0, userId: "user-1" });
  vi.spyOn(console, "log").mockImplementation(() => {});
});
afterEach(() => {
  vi.restoreAllMocks();
  rmSync(repo, { recursive: true, force: true });
});

const YOURS: OnlineLevel = {
  id: 7,
  name: "Tide Ruins",
  author: "kallum",
  owner: "user-1",
  folder: "1_tide_ruins",
  version: 1,
  downloads: 0,
  updated: "2026-12-09",
  zipUrl: "",
  c1xVersion: "1.9",
};
const ZIP = zipSync({ "1_tide_ruins/tide_ruins.obj": strToU8("o Floor\n") });

const said = () => vi.mocked(console.log).mock.calls.map(([line]) => line);

describe("the tools, signed in", () => {
  test("list the signed-in player's levels with their folder", async () => {
    await toolsHandlers(repo, { listOnlineLevels: async () => [YOURS] }).listOnlineLevels("");
    expect(said()[0]).toMatch(/\t1_tide_ruins$/);
  });

  test("don't count the download of the signed-in player's level", async () => {
    const counted: number[] = [];
    await toolsHandlers(repo, {
      fetchOnlineLevel: async () => YOURS,
      downloadFile: async () => ZIP,
      countDownload: async (id) => {
        counted.push(id);
        return {};
      },
      buildLevel: () => true,
    }).downloadLevel(7);
    expect(counted).toEqual([]);
  });
});
