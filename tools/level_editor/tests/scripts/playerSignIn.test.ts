import { existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { afterEach, beforeEach, describe, expect, test } from "vitest";
import {
  currentSignIn,
  forgetSignIn,
  saveSignIn,
  savedUserId,
  SIGN_IN_FILE,
} from "../../scripts/playerSignIn";
import type { SignIn } from "../../scripts/supabase";

let repo: string;
beforeEach(() => { repo = mkdtempSync(join(tmpdir(), "saved-sign-in-")); });
afterEach(() => { rmSync(repo, { recursive: true, force: true }); });

const NOW = 1700000000;
const SIGN_IN: SignIn = { token: "access", refreshToken: "refresh", expires: NOW + 3600, userId: "user-1" };
const REFRESHED: SignIn = { ...SIGN_IN, token: "new access", refreshToken: "new refresh", expires: NOW + 7200 };
const REFRESH_REFUSED = { problem: "Invalid Refresh Token", signedOut: true as const };
const OFFLINE = { problem: "the level server couldn't be reached (offline)" };
const signInFile = () => join(repo, "online_sign_in.json");

// a stand-in for refreshing, answering as given, and the refresh tokens it was sent
function standInRefresh(answer: SignIn | { problem: string; signedOut?: true } = REFRESHED) {
  const sent: string[] = [];
  const refresh = async (refreshToken: string) => {
    sent.push(refreshToken);
    return answer;
  };
  return { refresh, sent };
}

describe("keeping the player's sign-in", () => {
  test("is kept in the repo's online_sign_in.json", () => {
    saveSignIn(repo, SIGN_IN);
    expect(JSON.parse(readFileSync(signInFile(), "utf8"))).toEqual(SIGN_IN);
  });

  test("is gone once forgotten", () => {
    saveSignIn(repo, SIGN_IN);
    forgetSignIn(repo);
    expect(existsSync(signInFile())).toBe(false);
  });
});

describe("the signed-in player's user id", () => {
  test("is the saved sign-in's", () => {
    saveSignIn(repo, SIGN_IN);
    expect(savedUserId(repo)).toBe("user-1");
  });

  test("is the saved sign-in's once its token has run out", () => {
    saveSignIn(repo, { ...SIGN_IN, expires: NOW - 3600 });
    expect(savedUserId(repo)).toBe("user-1");
  });

  test("is null when signed out", () => {
    expect(savedUserId(repo)).toBeNull();
  });

  test("is null when the saved sign-in can't be read", () => {
    writeFileSync(signInFile(), "{");
    expect(savedUserId(repo)).toBeNull();
  });
});

describe("the player's current sign-in", () => {
  test("is null without one", async () => {
    expect(await currentSignIn(repo, NOW, standInRefresh().refresh)).toBeNull();
  });

  test("is the saved one while it hasn't run out, without refreshing", async () => {
    saveSignIn(repo, SIGN_IN);
    const { refresh, sent } = standInRefresh();
    expect(await currentSignIn(repo, NOW, refresh)).toEqual(SIGN_IN);
    expect(sent).toEqual([]);
  });

  test("is the saved one just over a minute before it runs out", async () => {
    saveSignIn(repo, SIGN_IN);
    const { refresh, sent } = standInRefresh();
    await currentSignIn(repo, SIGN_IN.expires - 61, refresh);
    expect(sent).toEqual([]);
  });

  test("is refreshed a minute before it runs out", async () => {
    saveSignIn(repo, SIGN_IN);
    const { refresh, sent } = standInRefresh();
    await currentSignIn(repo, SIGN_IN.expires - 60, refresh);
    expect(sent).toEqual(["refresh"]);
  });

  test.each(["token", "refreshToken", "expires", "userId"])("is null when the file has no %s", async (field) => {
    const { [field as keyof SignIn]: _left, ...rest } = SIGN_IN;
    writeFileSync(signInFile(), JSON.stringify(rest));
    expect(await currentSignIn(repo, NOW, standInRefresh().refresh)).toBeNull();
  });

  test("is the refreshed one once it's run out", async () => {
    saveSignIn(repo, SIGN_IN);
    expect(await currentSignIn(repo, SIGN_IN.expires, standInRefresh().refresh)).toEqual(REFRESHED);
  });

  test("saves the refreshed one", async () => {
    saveSignIn(repo, SIGN_IN);
    await currentSignIn(repo, SIGN_IN.expires, standInRefresh().refresh);
    expect(JSON.parse(readFileSync(signInFile(), "utf8"))).toEqual(REFRESHED);
  });

  test("is null when the refresh is refused", async () => {
    saveSignIn(repo, SIGN_IN);
    expect(await currentSignIn(repo, SIGN_IN.expires, standInRefresh(REFRESH_REFUSED).refresh)).toBeNull();
  });

  test("is forgotten when the refresh is refused", async () => {
    saveSignIn(repo, SIGN_IN);
    await currentSignIn(repo, SIGN_IN.expires, standInRefresh(REFRESH_REFUSED).refresh);
    expect(existsSync(signInFile())).toBe(false);
  });

  test("is why when the refresh can't be made", async () => {
    saveSignIn(repo, SIGN_IN);
    expect(await currentSignIn(repo, SIGN_IN.expires, standInRefresh(OFFLINE).refresh)).toEqual(OFFLINE);
  });

  test("is kept when the refresh can't be made", async () => {
    saveSignIn(repo, SIGN_IN);
    await currentSignIn(repo, SIGN_IN.expires, standInRefresh(OFFLINE).refresh);
    expect(existsSync(signInFile())).toBe(true);
  });
});

describe("the sign-in's file", () => {
  test("is the one the launcher watches", () => {
    const launcherCode = readFileSync(
      fileURLToPath(new URL("../../../../src/launcher/online_levels.cpp", import.meta.url)),
      "utf8",
    );
    expect(launcherCode).toContain(`#define SIGN_IN_FILE "${SIGN_IN_FILE}"`);
  });
});
