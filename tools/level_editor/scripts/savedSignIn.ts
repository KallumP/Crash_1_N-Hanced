// the player's mod.io sign-in, kept in the repo's modio_token.json: made when they
// sign in from the level editor's Share or the launcher's Online levels, and sent
// with uploads and downloads
import { existsSync, readFileSync, rmSync, writeFileSync } from "node:fs";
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

// the sign-in a token file's json holds, or null if it's missing its token or expiry
function signInIn(saved: unknown): SignIn | null {
  const { token, expires } = (saved ?? {}) as Partial<Record<keyof SignIn, unknown>>;
  if (typeof token !== "string" || typeof expires !== "number") {
    return null;
  }
  return { token, expires };
}

// the sign-in kept in the token file, or null if there isn't one it can read
function savedSignIn(repo: string): SignIn | null {
  if (!existsSync(tokenPath(repo))) {
    return null;
  }
  try {
    return signInIn(JSON.parse(readFileSync(tokenPath(repo), "utf8")));
  } catch {
    return null;
  }
}

// the player's token, if they've signed in and it hasn't run out; now in seconds since 1970
export function signedInToken(repo: string, now: number): string | null {
  const signIn = savedSignIn(repo);
  if (!signIn || signIn.expires <= now) {
    return null;
  }
  return signIn.token;
}
