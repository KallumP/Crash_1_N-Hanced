// the player's sign-in for sharing levels, kept in the repo's online_sign_in.json:
// made when they sign in from the level editor's Share, and sent with uploads.
// its token lasts an hour, then its refresh token gets a new one
import { readFileSync, rmSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { isProblem, type Answer } from "./answer";
import { refreshSignIn, type SignIn } from "./supabase";

const SIGN_IN_FILE = "online_sign_in.json";
// refreshed this early, so a token doesn't run out partway through an upload
const REFRESH_EARLY_SECONDS = 60;

const signInPath = (repo: string) => join(repo, SIGN_IN_FILE);

export function saveSignIn(repo: string, signIn: SignIn): void {
  writeFileSync(signInPath(repo), JSON.stringify(signIn));
}

export function forgetSignIn(repo: string): void {
  rmSync(signInPath(repo), { force: true });
}

const isString = (value: unknown) => typeof value === "string";

function isSignIn(saved: unknown): saved is SignIn {
  if (typeof saved !== "object" || saved === null) {
    return false;
  }
  const { token, refreshToken, expires, userId } = saved as Record<string, unknown>;
  return isString(token) && isString(refreshToken) && isString(userId)
    && typeof expires === "number";
}

// the sign-in kept in the file, or null if there isn't one it can read
function savedSignIn(repo: string): SignIn | null {
  try {
    const saved: unknown = JSON.parse(readFileSync(signInPath(repo), "utf8"));
    if (!isSignIn(saved)) {
      return null;
    }
    const { token, refreshToken, expires, userId } = saved;
    return { token, refreshToken, expires, userId };
  } catch {
    return null;
  }
}

// the clock, as a sign-in's expiry is: seconds since 1970
export const nowInSeconds = () => Date.now() / 1000;

const isStillFresh = (signIn: SignIn, now: number) => signIn.expires - REFRESH_EARLY_SECONDS > now;

type Refresh = (refreshToken: string) => Promise<Answer<SignIn>>;

// the player's sign-in at now, refreshed if its token has run out; null if they
// aren't signed in, or their refresh token was refused. refresh is a test's stand-in
export async function currentSignIn(
  repo: string,
  now: number,
  refresh: Refresh = refreshSignIn,
): Promise<Answer<SignIn | null>> {
  const saved = savedSignIn(repo);
  if (!saved || isStillFresh(saved, now)) {
    return saved;
  }
  const refreshed = await refresh(saved.refreshToken);
  if (isProblem(refreshed) && refreshed.signedOut) {
    forgetSignIn(repo);
    return null;
  }
  if (!isProblem(refreshed)) {
    saveSignIn(repo, refreshed);
  }
  return refreshed;
}
