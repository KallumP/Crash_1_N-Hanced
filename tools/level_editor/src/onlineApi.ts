// the editor server's online levels api (server/onlineApi.ts)

import type { Uploaded } from "../scripts/levelUpload";
import type { Fetch } from "../scripts/fetch";
import type { OwnLevel } from "../scripts/levelServer";

export type { OwnLevel, Uploaded };

// the server's answer when the player's sign-in is missing or has run out
const NOT_SIGNED_IN = 401;

class RefusedError extends Error {
  constructor(message: string, readonly status: number) {
    super(message);
  }
}

// whether what a request threw says the player isn't signed in any more
export const isSignedOutError = (error: unknown) =>
  error instanceof RefusedError && error.status === NOT_SIGNED_IN;

const levelUrl = (name: string) => `/api/online/levels/${encodeURIComponent(name)}`;

// the response's json, or a RefusedError with its text if the server refused
async function answer<T>(response: Response): Promise<T> {
  if (!response.ok) {
    throw new RefusedError(await response.text(), response.status);
  }
  return response.json();
}

const post = (fetchUrl: Fetch, url: string, body: unknown = {}) =>
  fetchUrl(url, { method: "POST", body: JSON.stringify(body) });

// each takes fetch, or a test's stand-in for it

// whether the player's signed in, and their display name, null until they pick one
export interface OnlineAccount {
  signedIn: boolean;
  displayName: string | null;
}

export async function fetchAccount(fetchUrl: Fetch = fetch): Promise<OnlineAccount> {
  return answer(await fetchUrl("/api/online/account"));
}

export async function sendSignInEmail(
  email: string,
  fetchUrl: Fetch = fetch,
): Promise<void> {
  await answer(await post(fetchUrl, "/api/online/email", { email }));
}

// email is the one the code was sent to
export async function submitSignInCode(
  email: string,
  code: string,
  fetchUrl: Fetch = fetch,
): Promise<void> {
  await answer(await post(fetchUrl, "/api/online/code", { email, code }));
}

export async function submitDisplayName(
  name: string,
  fetchUrl: Fetch = fetch,
): Promise<void> {
  await answer(await post(fetchUrl, "/api/online/display-name", { name }));
}

export async function signOut(fetchUrl: Fetch = fetch): Promise<void> {
  await answer(await post(fetchUrl, "/api/online/sign-out"));
}

// the player's level for the level source, or null if it isn't online
export async function fetchOwnLevel(
  name: string,
  fetchUrl: Fetch = fetch,
): Promise<OwnLevel | null> {
  const own = await answer<{ online: OwnLevel | null }>(await fetchUrl(levelUrl(name)));
  return own.online;
}

// logo is the level's picture, a base64 png, or null if there's none
export async function uploadLevel(
  name: string,
  logo: string | null,
  fetchUrl: Fetch = fetch,
): Promise<Uploaded> {
  return answer(await post(fetchUrl, `${levelUrl(name)}/upload`, { logo }));
}
