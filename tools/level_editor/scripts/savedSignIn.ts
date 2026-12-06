// the player's mod.io sign-in, kept in the repo's modio_token.json: made when they
// sign in from the level editor's Share or the launcher's Online levels, and sent
// with uploads and downloads
import { readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import type { SignIn } from "./modio";

const TOKEN_FILE = "modio_token.json";

const tokenPath = (repo: string) => join(repo, TOKEN_FILE);

export function saveSignIn(repo: string, signIn: SignIn): void {
  writeFileSync(tokenPath(repo), JSON.stringify(signIn));
}

export function forgetSignIn(repo: string): void {
  rmSync(tokenPath(repo), { force: true });
}

function isSignIn(saved: unknown): saved is SignIn {
  if (typeof saved !== "object" || saved === null) {
    return false;
  }
  const hasToken = "token" in saved && typeof saved.token === "string";
  return hasToken && "expires" in saved && typeof saved.expires === "number";
}

// the sign-in kept in the token file, or null if there isn't one it can read
function savedSignIn(repo: string): SignIn | null {
  try {
    const saved: unknown = JSON.parse(readFileSync(tokenPath(repo), "utf8"));
    if (!isSignIn(saved)) {
      return null;
    }
    return { token: saved.token, expires: saved.expires };
  } catch {
    return null;
  }
}

// the clock, as a sign-in's expiry is: seconds since 1970
export const nowInSeconds = () => Date.now() / 1000;

// the player's token, if they've signed in and it hasn't run out at now
export function signedInToken(repo: string, now: number): string | null {
  const signIn = savedSignIn(repo);
  if (!signIn || signIn.expires <= now) {
    return null;
  }
  return signIn.token;
}
