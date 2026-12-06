import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { mkdtempSync, readFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { strToU8, zipSync } from "fflate";
import {
  DOWNLOADED_PREFIX,
  downloadLevelCommand,
  SIGN_IN_TO_DOWNLOAD,
  type DownloadCalls,
} from "../../launcher/levelDownload";
import type { Problem } from "../../scripts/answer";
import type { OnlineLevel } from "../../scripts/modio";

let root: string; // a stand-in for level_src/

beforeEach(() => { root = mkdtempSync(join(tmpdir(), "level_src-")); });
afterEach(() => { rmSync(root, { recursive: true, force: true }); });

const TIDE_RUINS: OnlineLevel = {
  id: 17302,
  name: "Tide Ruins",
  author: "kallum",
  fileUrl: "https://mod.io/files/tide.zip",
  fileId: 52001,
};
const ZIP = zipSync({ "1_tide_ruins/tide_ruins.obj": strToU8("o Floor\n") });

// stand-ins for mod.io and the build, answering as given, and what they were asked
type StandInAnswers = Partial<{
  level: { problem: string };
  zip: Problem;
  builds: boolean;
  token: string | null; // the player's saved sign-in
}>;

function standInCalls(answers: StandInAnswers = {}) {
  const asked = {
    ids: [] as number[],
    urls: [] as string[],
    headers: [] as Record<string, string>[],
    built: [] as string[],
    forgotSignIn: false,
  };
  const calls: DownloadCalls = {
    fetchOnlineLevel: async (id) => {
      asked.ids.push(id);
      return answers.level ?? TIDE_RUINS;
    },
    downloadFile: async (url, headers) => {
      asked.urls.push(url);
      asked.headers.push(headers);
      return answers.zip ?? ZIP;
    },
    signedInToken: () => answers.token ?? null,
    forgetSignIn: () => {
      asked.forgotSignIn = true;
    },
    buildLevel: (name) => {
      asked.built.push(name);
      return answers.builds ?? true;
    },
  };
  return { calls, asked };
}

async function download(calls: DownloadCalls) {
  const said: string[] = [];
  const exitCode = await downloadLevelCommand(
    root,
    17302,
    (line) => said.push(line),
    calls,
  );
  return { exitCode, said };
}

describe("downloading a level", () => {
  test("downloads the mod's newest file", async () => {
    const { calls, asked } = standInCalls();
    await download(calls);
    expect([asked.ids, asked.urls]).toEqual([[17302], [TIDE_RUINS.fileUrl]]);
  });

  test("downloads the file signed in, when the player has signed in", async () => {
    const { calls, asked } = standInCalls({ token: "abc" });
    await download(calls);
    expect(asked.headers).toEqual([{ Authorization: "Bearer abc" }]);
  });

  test("downloads the file without a sign-in, when the player hasn't signed in", async () => {
    const { calls, asked } = standInCalls();
    await download(calls);
    expect(asked.headers).toEqual([{}]);
  });

  test("notes which mod.io level and file it is", async () => {
    await download(standInCalls().calls);
    const note = readFileSync(join(root, "1_tide_ruins", ".modio.json"), "utf8");
    expect(JSON.parse(note)).toEqual({ modId: 17302, fileId: 52001 });
  });

  test("builds it, saying so", async () => {
    const { calls, asked } = standInCalls();
    expect(await download(calls)).toEqual({
      exitCode: 0,
      said: ["downloaded Tide Ruins into level_src/1_tide_ruins"],
    });
    expect(asked.built).toEqual(["1_tide_ruins"]);
  });

  test("fails when it doesn't build", async () => {
    expect((await download(standInCalls({ builds: false }).calls)).exitCode).toBe(1);
  });
});

describe("a level that can't be downloaded", () => {
  test("says why mod.io wouldn't give it", async () => {
    const { calls } = standInCalls({ level: { problem: "Not found." } });
    expect(await download(calls)).toEqual({
      exitCode: 1,
      said: ["couldn't download level 17302: Not found."],
    });
  });

  test("says why its file didn't download", async () => {
    const failed = { problem: "the download answered 500", status: 500 };
    const { calls } = standInCalls({ zip: failed });
    expect(await download(calls)).toEqual({
      exitCode: 1,
      said: ["couldn't download level 17302: the download answered 500"],
    });
  });

  test.each([401, 403, 404])(
    "asks the player to sign in when its file is refused (%i) and they haven't",
    async (status) => {
      const refused = { problem: `the download answered ${status}`, status };
      const { calls } = standInCalls({ zip: refused });
      expect(await download(calls)).toEqual({ exitCode: 1, said: [SIGN_IN_TO_DOWNLOAD] });
    },
  );

  test("says why its file was refused when the player has signed in", async () => {
    const refused = { problem: "the download answered 404", status: 404 };
    const { calls } = standInCalls({ zip: refused, token: "abc" });
    expect((await download(calls)).said).toEqual([
      "couldn't download level 17302: the download answered 404",
    ]);
  });

  test("asks the player to sign in again when mod.io rejects their saved sign-in", async () => {
    const rejected = { problem: "the download answered 401", status: 401 };
    const { calls } = standInCalls({ zip: rejected, token: "abc" });
    expect((await download(calls)).said).toEqual([SIGN_IN_TO_DOWNLOAD]);
  });

  test("forgets a saved sign-in mod.io rejects", async () => {
    const rejected = { problem: "the download answered 401", status: 401 };
    const { calls, asked } = standInCalls({ zip: rejected, token: "abc" });
    await download(calls);
    expect(asked.forgotSignIn).toBe(true);
  });

  test("keeps the saved sign-in when its file is refused for another reason", async () => {
    const refused = { problem: "the download answered 404", status: 404 };
    const { calls, asked } = standInCalls({ zip: refused, token: "abc" });
    await download(calls);
    expect(asked.forgotSignIn).toBe(false);
  });

  test("builds nothing when it can't be unzipped, and fails", async () => {
    const { calls, asked } = standInCalls();
    calls.downloadFile = async () => new Uint8Array([1, 2, 3]);
    expect((await download(calls)).exitCode).toBe(1);
    expect(asked.built).toEqual([]);
  });
});

describe("the line asking for a sign-in", () => {
  test("is the one the launcher's code looks for", () => {
    const launcherCode = readFileSync(
      fileURLToPath(new URL("../../../../src/launcher/sign_in.c", import.meta.url)),
      "utf8",
    );
    expect(/#define SIGN_IN_TO_DOWNLOAD "(.*)"/.exec(launcherCode)?.[1]).toBe(
      SIGN_IN_TO_DOWNLOAD,
    );
  });
});

describe("the line saying a level downloaded", () => {
  test("starts as the launcher's code looks for", () => {
    const launcherCode = readFileSync(
      fileURLToPath(new URL("../../../../src/launcher/online_levels.c", import.meta.url)),
      "utf8",
    );
    expect(launcherCode).toContain(`#define DOWNLOADED "${DOWNLOADED_PREFIX}"`);
  });
});
