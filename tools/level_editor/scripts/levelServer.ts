// the shared levels in c1x's Supabase project (supabase/migrations/): a row in
// levels for each, listed with its author's display name in online_levels, and
// its picture and each version's zip in the levels bucket
import { isProblem, type Answer } from "./answer";
import type { Fetch } from "./fetch";
import { askSupabase, postJson, SUPABASE, UPLOAD_TIMEOUT_MS } from "./supabase";

// who the player is signed in as: a SignIn is one
export interface Account {
  token: string;
  userId: string;
}

const NAME_TAKEN = "Someone already has that name: pick another.";
const NAME_LENGTH = "A name is 2 to 32 characters long.";
// postgres's codes for a value its unique index already has, and one its check refuses
const UNIQUE_VIOLATION = "23505";
const CHECK_VIOLATION = "23514";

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
  if (set.code === UNIQUE_VIOLATION) {
    return { ...set, problem: NAME_TAKEN };
  }
  if (set.code === CHECK_VIOLATION) {
    return { ...set, problem: NAME_LENGTH };
  }
  return set;
}

// one of the player's levels: its version is the newest zip's, 0 before the first
export interface OwnLevel {
  id: number;
  folder: string;
  version: number;
}

export interface NewLevel {
  name: string;   // the title players see
  folder: string; // its folder in level_src/
}

const OWN_LEVEL_COLUMNS = "id,folder,version";

// a level's row is added before its first zip, which can fail to upload
export const isUploaded = (level: OwnLevel) => level.version > 0;

// puts a version's zip in the levels bucket, replacing one that's there (a retried upload)
async function uploadZip(
  account: Account,
  { folder }: OwnLevel,
  version: number,
  zip: Uint8Array,
  fetchUrl: Fetch,
): Promise<Answer<object>> {
  const path = `${account.userId}/${folder}/${version}.zip`;
  const request = {
    method: "POST",
    headers: { "Content-Type": "application/zip", "x-upsert": "true" },
    body: zip,
  };
  const url = `/storage/v1/object/levels/${path}`;
  return askSupabase(fetchUrl, url, request, account.token, UPLOAD_TIMEOUT_MS);
}

export async function findOwnLevel(
  account: Account,
  folder: string,
  fetchUrl: Fetch = fetch,
): Promise<Answer<OwnLevel | null>> {
  const owned = `owner=eq.${account.userId}&folder=eq.${encodeURIComponent(folder)}`;
  const query = `select=${OWN_LEVEL_COLUMNS}&${owned}`;
  const levels = await askSupabase<OwnLevel[]>(fetchUrl, `/rest/v1/levels?${query}`, {}, account.token);
  if (isProblem(levels)) {
    return levels;
  }
  return levels[0] ?? null;
}

// its row; it's listed once addLevelVersion adds its first zip
export async function addLevel(
  account: Account,
  { name, folder }: NewLevel,
  fetchUrl: Fetch = fetch,
): Promise<Answer<OwnLevel>> {
  const request = postJson({ folder, name });
  const headers = { ...request.headers, Prefer: "return=representation" };
  const path = `/rest/v1/levels?select=${OWN_LEVEL_COLUMNS}`;
  const added = await askSupabase<OwnLevel[]>(fetchUrl, path, { ...request, headers }, account.token);
  if (isProblem(added)) {
    return added;
  }
  return added[0];
}

// each version is its own zip, so a download never gets a cached older one
export async function addLevelVersion(
  account: Account,
  level: OwnLevel,
  title: string,
  zip: Uint8Array,
  fetchUrl: Fetch = fetch,
): Promise<Answer<OwnLevel>> {
  const version = level.version + 1;
  const uploaded = await uploadZip(account, level, version, zip, fetchUrl);
  if (isProblem(uploaded)) {
    return uploaded;
  }
  const request = {
    method: "PATCH",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify({ name: title, version, updated_at: new Date().toISOString() }),
  };
  const raised = await askSupabase(fetchUrl, `/rest/v1/levels?id=eq.${level.id}`, request, account.token);
  if (isProblem(raised)) {
    return raised;
  }
  return { ...level, version };
}

// a level players can download
export interface OnlineLevel {
  id: number;
  name: string;
  author: string;   // its uploader's display name
  version: number;
  zipUrl: string;   // its newest version's zip
}

type OnlineLevelRow = Omit<OnlineLevel, "zipUrl"> & { owner: string; folder: string };

// online_levels.h has the same numbers, TOP_LEVELS for the launcher to say and
// ONLINE_LEVELS_MAX for as many as it keeps, and a test checks they're the same
export const TOP_LEVELS = 10;
export const LEVELS_WITH_NAME = 100;
export const PAGE_MAX = 100; // the most ids asked for in one request

const LISTED = "/rest/v1/online_levels?select=id,name,author,owner,folder,version";

function onlineLevelOf({ id, name, author, version, owner, folder }: OnlineLevelRow): OnlineLevel {
  const zipUrl = `${SUPABASE.url}/storage/v1/object/public/levels/${owner}/${folder}/${version}.zip`;
  return { id, name, author, version, zipUrl };
}

async function levelsWhere(query: string, fetchUrl: Fetch): Promise<Answer<OnlineLevel[]>> {
  const rows = await askSupabase<OnlineLevelRow[]>(fetchUrl, `${LISTED}&${query}`, {});
  if (isProblem(rows)) {
    return rows;
  }
  return rows.map(onlineLevelOf);
}

// like's wildcards, and its escape, matched as themselves
const likeText = (text: string) => text.replace(/[\\%_]/g, (wildcard) => `\\${wildcard}`);

function levelListQuery(name: string): string {
  const sort = "order=downloads.desc";
  if (!name) {
    return `${sort}&limit=${TOP_LEVELS}`;
  }
  return `${sort}&limit=${LEVELS_WITH_NAME}&name=ilike.*${encodeURIComponent(likeText(name))}*`;
}

// the most downloaded levels, or those with name in theirs
export async function listOnlineLevels(
  name: string,
  fetchUrl: Fetch = fetch,
): Promise<Answer<OnlineLevel[]>> {
  return levelsWhere(levelListQuery(name), fetchUrl);
}

// the levels online among those with ids, a page of ids at a time
export async function listOnlineLevelsById(
  ids: number[],
  fetchUrl: Fetch = fetch,
): Promise<Answer<OnlineLevel[]>> {
  const levels: OnlineLevel[] = [];
  for (let start = 0; start < ids.length; start += PAGE_MAX) {
    const pageOfIds = ids.slice(start, start + PAGE_MAX);
    const page = await levelsWhere(`id=in.(${pageOfIds.join(",")})&limit=${PAGE_MAX}`, fetchUrl);
    if (isProblem(page)) {
      return page;
    }
    levels.push(...page);
  }
  return levels;
}

export async function fetchOnlineLevel(
  id: number,
  fetchUrl: Fetch = fetch,
): Promise<Answer<OnlineLevel>> {
  const levels = await levelsWhere(`id=eq.${id}`, fetchUrl);
  if (isProblem(levels)) {
    return levels;
  }
  return levels[0] ?? { problem: `Level ${id} isn't online.` };
}

export async function countDownload(
  id: number,
  fetchUrl: Fetch = fetch,
): Promise<Answer<object>> {
  const counted = await askSupabase(fetchUrl, "/rest/v1/rpc/count_download", postJson({ level_id: id }));
  if (isProblem(counted)) {
    return counted;
  }
  return {};
}
