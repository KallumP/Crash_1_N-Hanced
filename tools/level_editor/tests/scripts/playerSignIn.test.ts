import { existsSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { afterEach, beforeEach, describe, expect, test } from "vitest";
import {
  currentSignIn,
  forgetSignIn,
  hasSavedSignIn,
  saveSignIn,
} from "../../scripts/playerSignIn";
import type { SignIn } from "../../scripts/supabase";

let repo: string;
beforeEach(() => { repo = mkdtempSync(join(tmpdir(), "saved-sign-in-")); });
afterEach(() => { rmSync(repo, { recursive: true, force: true }); });

const NOW = 1700000000;
const SIGN_IN: SignIn = { token: "access", refreshToken: "refresh", expires: NOW + 3600, userId: "user-1" };
const REFRESHED: SignIn = { ...SIGN_IN, token: "new access", refreshToken: "new refresh", expires: NOW + 7200 };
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

  test("is there once saved, and not once forgotten", () => {
    saveSignIn(repo, SIGN_IN);
    expect(hasSavedSignIn(repo)).toBe(true);
    forgetSignIn(repo);
    expect(hasSavedSignIn(repo)).toBe(false);
  });

  test("a file without a refresh token isn't a sign-in", () => {
    writeFileSync(signInFile(), JSON.stringify({ token: "access", expires: NOW + 3600 }));
    expect(hasSavedSignIn(repo)).toBe(false);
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

  test("is refreshed, and saved, a minute before it runs out", async () => {
    saveSignIn(repo, SIGN_IN);
    const { refresh, sent } = standInRefresh();
    expect(await currentSignIn(repo, SIGN_IN.expires - 30, refresh)).toEqual(REFRESHED);
    expect(sent).toEqual(["refresh"]);
    expect(JSON.parse(readFileSync(signInFile(), "utf8"))).toEqual(REFRESHED);
  });

  test("is null, and forgotten, when the refresh is refused", async () => {
    saveSignIn(repo, SIGN_IN);
    const { refresh } = standInRefresh({ problem: "Invalid Refresh Token", signedOut: true });
    expect(await currentSignIn(repo, SIGN_IN.expires, refresh)).toBeNull();
    expect(existsSync(signInFile())).toBe(false);
  });

  test("is why, and kept, when the refresh can't be made", async () => {
    saveSignIn(repo, SIGN_IN);
    const { refresh } = standInRefresh({ problem: "the level server couldn't be reached (offline)" });
    expect(await currentSignIn(repo, SIGN_IN.expires, refresh)).toEqual({
      problem: "the level server couldn't be reached (offline)",
    });
    expect(hasSavedSignIn(repo)).toBe(true);
  });
});
