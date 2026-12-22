// the shared levels in c1x's Supabase project (see supabase/README.md)
import { isProblem, type Answer } from "./answer";
import type { Fetch } from "./fetch";
import { NAME_LENGTH_PROBLEM } from "../src/signIn";
import { dayOf } from "./days";
import { askSupabase, jsonRequest, SUPABASE, UPLOAD_TIMEOUT_MS, type SignIn } from "./supabase";

export type Account = Pick<SignIn, "token" | "userId">;

const NAME_TAKEN_PROBLEM = "Someone already has that name: pick another.";
// postgres's codes for a value its unique index already has, and one its check refuses
const UNIQUE_VIOLATION = "23505";
const CHECK_VIOLATION = "23514";

export async function creatorName(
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

export async function setCreatorName(
  account: Account,
  name: string,
  fetchUrl: Fetch = fetch,
): Promise<Answer<object>> {
  const request = jsonRequest({ id: account.userId, name }, "POST", { Prefer: "resolution=merge-duplicates" });
  const set = await askSupabase(fetchUrl, "/rest/v1/profiles", request, account.token);
  if (!isProblem(set)) {
    return {};
  }
  if (set.code === UNIQUE_VIOLATION) {
    return { ...set, problem: NAME_TAKEN_PROBLEM };
  }
  if (set.code === CHECK_VIOLATION) {
    return { ...set, problem: NAME_LENGTH_PROBLEM };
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

const zipPath = (owner: string, folder: string, version: number) => `${owner}/${folder}/${version}.zip`;

// a level's row is added before its first zip, which can fail to upload
export const isUploaded = (level: OwnLevel) => level.version > 0;

async function uploadZip(
  account: Account,
  { folder }: OwnLevel,
  version: number,
  zip: Uint8Array,
  fetchUrl: Fetch,
): Promise<Answer<object>> {
  const path = zipPath(account.userId, folder, version);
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

export async function addLevel(
  account: Account,
  { name, folder }: NewLevel,
  fetchUrl: Fetch = fetch,
): Promise<Answer<OwnLevel>> {
  const request = jsonRequest({ folder, name }, "POST", { Prefer: "return=representation" });
  const path = `/rest/v1/levels?select=${OWN_LEVEL_COLUMNS}`;
  const added = await askSupabase<OwnLevel[]>(fetchUrl, path, request, account.token);
  if (isProblem(added)) {
    return added;
  }
  return added[0];
}

export interface LevelUpload {
  title: string;
  c1xVersion: string | null;
  zip: Uint8Array;
}

// each version is its own zip, so a download never gets a cached older one
export async function addLevelVersion(
  account: Account,
  level: OwnLevel,
  { title, c1xVersion, zip }: LevelUpload,
  fetchUrl: Fetch = fetch,
): Promise<Answer<OwnLevel>> {
  const version = level.version + 1;
  const uploaded = await uploadZip(account, level, version, zip, fetchUrl);
  if (isProblem(uploaded)) {
    return uploaded;
  }
  const request = jsonRequest({ name: title, version, c1x_version: c1xVersion }, "PATCH");
  const raised = await askSupabase(fetchUrl, `/rest/v1/levels?id=eq.${level.id}`, request, account.token);
  if (isProblem(raised)) {
    return raised;
  }
  return { ...level, version };
}

export interface OnlineLevel {
  id: number;
  name: string;
  author: string;   // its uploader's creator name
  owner: string;    // its uploader's user id
  folder: string;   // the folder its zip holds
  version: number;  // how many times it's been uploaded, not the c1x version it was made on
  downloads: number;
  updated: string;  // the day its newest version went up, as YYYY-MM-DD
  zipUrl: string;   // its newest version's zip
  c1xVersion: string | null; // null for a level last uploaded before versions were kept
}

export const isOwnedBy = (level: OnlineLevel, userId: string | null) => level.owner === userId;

type OnlineLevelRow = Omit<OnlineLevel, "zipUrl" | "updated" | "c1xVersion"> & {
  updated_at: string;
  c1x_version: string | null;
};

// online_levels.h has the same numbers: TOP_LEVELS, and ONLINE_LEVELS_MAX for
// NAME_SEARCH_MAX, as many as the launcher keeps
export const TOP_LEVELS = 10;
export const NAME_SEARCH_MAX = 100;
export const PAGE_MAX = 100; // the most ids asked for in one request

const LISTED_COLUMNS = [
  "id",
  "name",
  "author",
  "owner",
  "folder",
  "version",
  "downloads",
  "updated_at",
  "c1x_version",
];
const LISTED = `/rest/v1/online_levels?select=${LISTED_COLUMNS.join(",")}`;

function onlineLevelOf(row: OnlineLevelRow): OnlineLevel {
  const { id, name, author, version, owner, folder, downloads, updated_at, c1x_version } = row;
  const zipUrl = `${SUPABASE.url}/storage/v1/object/public/levels/${zipPath(owner, folder, version)}`;
  const updated = dayOf(updated_at);
  const c1xVersion = c1x_version;
  return { id, name, author, owner, folder, version, downloads, updated, zipUrl, c1xVersion };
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
  return `${sort}&limit=${NAME_SEARCH_MAX}&name=ilike.*${encodeURIComponent(likeText(name))}*`;
}

export async function listOnlineLevels(
  name: string,
  fetchUrl: Fetch = fetch,
): Promise<Answer<OnlineLevel[]>> {
  return levelsWhere(levelListQuery(name), fetchUrl);
}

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
  const counted = await askSupabase(fetchUrl, "/rest/v1/rpc/count_download", jsonRequest({ level_id: id }));
  if (isProblem(counted)) {
    return counted;
  }
  return {};
}
