// the shared levels in c1x's Supabase project (supabase/migrations/): a row in
// levels for each, listed with its author's display name in online_levels, and
// its picture and each version's zip in the levels bucket
import { isProblem, type Answer } from "./answer";
import type { Fetch } from "./fetch";
import { askSupabase, postJson } from "./supabase";

// who the player is signed in as: a SignIn is one
export interface Account {
  token: string;
  userId: string;
}

const NAME_TAKEN = "Someone already has that name: pick another.";
const NAME_LENGTH = "A name is 2 to 32 characters long.";
const CONFLICT = 409;
const BAD_REQUEST = 400;

export async function displayName(
  account: Account,
  fetchUrl: Fetch = fetch,
): Promise<Answer<string | null>> {
  const path = `/rest/v1/profiles?select=name&id=eq.${account.userId}`;
  const profiles = await askSupabase<{ name: string }[]>(fetchUrl, path, {}, account.token);
  if (isProblem(profiles)) {
    return profiles;
  }
  return profiles[0]?.name ?? null;
}

// the name taken (a unique name) or too short or long (a check) is refused as a
// conflict or a bad request
export async function setDisplayName(
  account: Account,
  name: string,
  fetchUrl: Fetch = fetch,
): Promise<Answer<object>> {
  const request = postJson({ id: account.userId, name });
  const headers = { ...request.headers, Prefer: "resolution=merge-duplicates" };
  const set = await askSupabase(fetchUrl, "/rest/v1/profiles", { ...request, headers }, account.token);
  if (!isProblem(set)) {
    return {};
  }
  if (set.status === CONFLICT) {
    return { ...set, problem: NAME_TAKEN };
  }
  if (set.status === BAD_REQUEST) {
    return { ...set, problem: NAME_LENGTH };
  }
  return set;
}

export interface OwnLevel {
  id: number;
  folder: string;
  version: number;
}

export interface NewLevel {
  name: string;
  folder: string;
  logo: Uint8Array;
}

export async function findOwnLevel(
  _account: Account,
  _folder: string,
  _fetchUrl: Fetch = fetch,
): Promise<Answer<OwnLevel | null>> {
  return { problem: "todo" };
}

export async function addLevel(
  _account: Account,
  _level: NewLevel,
  _fetchUrl: Fetch = fetch,
): Promise<Answer<OwnLevel>> {
  return { problem: "todo" };
}

export async function addLevelVersion(
  _account: Account,
  _level: OwnLevel,
  _zip: Uint8Array,
  _fetchUrl: Fetch = fetch,
): Promise<Answer<OwnLevel>> {
  return { problem: "todo" };
}
