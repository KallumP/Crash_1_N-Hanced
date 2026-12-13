import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { afterEach, beforeEach, describe, expect, test } from "vitest";
import {
  addLevel,
  addLevelVersion,
  countDownload,
  creatorName,
  fetchOnlineLevel,
  findOwnLevel,
  NAME_SEARCH_MAX,
  listOnlineLevels,
  listOnlineLevelsById,
  PAGE_MAX,
  setCreatorName,
  TOP_LEVELS,
} from "../../scripts/levelServer";
import { SUPABASE } from "../../scripts/supabase";

// a stand-in for fetch answering each request with the next answer (the last
// one over again once they run out), and the requests it was sent
function standInFetch(...answers: { body: unknown; status?: number }[]) {
  const requests: { url: string; init?: RequestInit }[] = [];
  const fetchUrl = async (url: string, init?: RequestInit) => {
    requests.push({ url, init });
    const { body, status = 200 } = answers[Math.min(requests.length, answers.length) - 1];
    return new Response(body === undefined ? null : JSON.stringify(body), { status });
  };
  return { fetchUrl, requests };
}

const answering = (body: unknown, status?: number) => standInFetch({ body, status });
const sentHeader = (init: RequestInit | undefined, name: string) =>
  new Headers(init?.headers).get(name);
const sentJson = (init?: RequestInit) => JSON.parse(String(init?.body));
const ACCOUNT = { token: "access", userId: "user-1" };
const rest = (path: string) => `${SUPABASE.url}/rest/v1/${path}`;
const storage = (path: string) => `${SUPABASE.url}/storage/v1/object/levels/${path}`;
const ZIP = new Uint8Array([4, 5, 6]);
const OWN_LEVEL = { id: 7, folder: "my_level", version: 2 };
const TITLE = "My Level";

describe("the player's creator name", () => {
  test("is asked for by their user id, signed in", async () => {
    const { fetchUrl, requests } = answering([{ name: "crash" }]);
    await creatorName(ACCOUNT, fetchUrl);
    expect(requests[0].url).toBe(rest("profiles?select=name&id=eq.user-1"));
    expect(sentHeader(requests[0].init, "Authorization")).toBe("Bearer access");
  });

  test("is the name they picked", async () => {
    const { fetchUrl } = answering([{ name: "crash" }]);
    expect(await creatorName(ACCOUNT, fetchUrl)).toBe("crash");
  });

  test("is null before they've picked one", async () => {
    const { fetchUrl } = answering([]);
    expect(await creatorName(ACCOUNT, fetchUrl)).toBeNull();
  });
});

describe("setting the player's creator name", () => {
  test("adds or replaces their profile with it", async () => {
    const { fetchUrl, requests } = answering(undefined, 201);
    await setCreatorName(ACCOUNT, "crash", fetchUrl);
    expect(requests[0].url).toBe(rest("profiles"));
    expect(requests[0].init?.method).toBe("POST");
    expect(sentHeader(requests[0].init, "Prefer")).toBe("resolution=merge-duplicates");
    expect(sentJson(requests[0].init)).toEqual({ id: "user-1", name: "crash" });
  });

  test("is nothing once it's set", async () => {
    const { fetchUrl } = answering(undefined, 201);
    expect(await setCreatorName(ACCOUNT, "crash", fetchUrl)).toEqual({});
  });

  test("says when someone else has the name", async () => {
    const { fetchUrl } = answering({ code: "23505", message: "duplicate key value" }, 409);
    expect(await setCreatorName(ACCOUNT, "crash", fetchUrl)).toEqual({
      problem: "Someone already has that name: pick another.",
      status: 409,
      code: "23505",
    });
  });

  test("says when the name's too short or too long", async () => {
    const { fetchUrl } = answering({ code: "23514", message: "violates check constraint" }, 400);
    expect(await setCreatorName(ACCOUNT, "c", fetchUrl)).toEqual({
      problem: "A name is 2 to 32 characters long.",
      status: 400,
      code: "23514",
    });
  });

  test("is the server's reason for any other refusal", async () => {
    const { fetchUrl } = answering({ code: "PGRST102", message: "Empty or invalid json" }, 400);
    expect(await setCreatorName(ACCOUNT, "crash", fetchUrl)).toMatchObject({
      problem: "Empty or invalid json",
    });
  });
});

describe("finding the player's own level", () => {
  test("asks for theirs in that folder, signed in", async () => {
    const { fetchUrl, requests } = answering([OWN_LEVEL]);
    await findOwnLevel(ACCOUNT, "my_level", fetchUrl);
    expect(requests[0].url).toBe(rest("levels?select=id,folder,version&owner=eq.user-1&folder=eq.my_level"));
    expect(sentHeader(requests[0].init, "Authorization")).toBe("Bearer access");
  });

  test("is its id, folder and version", async () => {
    const { fetchUrl } = answering([OWN_LEVEL]);
    expect(await findOwnLevel(ACCOUNT, "my_level", fetchUrl)).toEqual(OWN_LEVEL);
  });

  test("is null when they haven't uploaded it", async () => {
    const { fetchUrl } = answering([]);
    expect(await findOwnLevel(ACCOUNT, "my_level", fetchUrl)).toBeNull();
  });

  test("asks for a folder with & or # in its name as it's named", async () => {
    const { fetchUrl, requests } = answering([]);
    await findOwnLevel(ACCOUNT, "a&b#c", fetchUrl);
    expect(requests[0].url).toBe(rest("levels?select=id,folder,version&owner=eq.user-1&folder=eq.a%26b%23c"));
  });
});

describe("adding a level", () => {
  const NEW_LEVEL = { name: "My Level", folder: "my_level" };
  const added = () => answering([{ id: 7, folder: "my_level", version: 0 }], 201);

  test("posts its folder and name, signed in", async () => {
    const { fetchUrl, requests } = added();
    await addLevel(ACCOUNT, NEW_LEVEL, fetchUrl);
    expect(requests[0].url).toBe(rest("levels?select=id,folder,version"));
    expect(requests[0].init?.method).toBe("POST");
    expect(sentHeader(requests[0].init, "Prefer")).toBe("return=representation");
    expect(sentHeader(requests[0].init, "Authorization")).toBe("Bearer access");
    expect(sentJson(requests[0].init)).toEqual({ folder: "my_level", name: "My Level" });
  });

  test("is the new level, with no version yet", async () => {
    const { fetchUrl } = added();
    expect(await addLevel(ACCOUNT, NEW_LEVEL, fetchUrl)).toEqual({
      id: 7,
      folder: "my_level",
      version: 0,
    });
  });

  test("is why, when it's refused", async () => {
    const { fetchUrl } = answering({ message: "duplicate key value" }, 409);
    expect(await addLevel(ACCOUNT, NEW_LEVEL, fetchUrl)).toEqual({
      problem: "duplicate key value",
      status: 409,
    });
  });
});

describe("adding a level's next version", () => {
  const versioned = () => standInFetch({ body: { Key: "x" } }, { body: undefined, status: 204 });

  test("uploads its zip as the next version", async () => {
    const { fetchUrl, requests } = versioned();
    await addLevelVersion(ACCOUNT, OWN_LEVEL, TITLE, ZIP, fetchUrl);
    expect(requests[0].url).toBe(storage("user-1/my_level/3.zip"));
    expect(sentHeader(requests[0].init, "Content-Type")).toBe("application/zip");
    expect(sentHeader(requests[0].init, "x-upsert")).toBe("true");
    expect(requests[0].init?.body).toEqual(ZIP);
  });

  test("then raises its row's version", async () => {
    const { fetchUrl, requests } = versioned();
    await addLevelVersion(ACCOUNT, OWN_LEVEL, TITLE, ZIP, fetchUrl);
    expect(requests[1].url).toBe(rest("levels?id=eq.7"));
    expect(requests[1].init?.method).toBe("PATCH");
    expect(sentJson(requests[1].init)).toMatchObject({ version: 3 });
  });

  test("names its row with the level's title", async () => {
    const { fetchUrl, requests } = versioned();
    await addLevelVersion(ACCOUNT, OWN_LEVEL, TITLE, ZIP, fetchUrl);
    expect(sentJson(requests[1].init)).toMatchObject({ name: "My Level" });
  });

  test("sends only the row's name and version, the server keeping when it changed", async () => {
    const { fetchUrl, requests } = versioned();
    await addLevelVersion(ACCOUNT, OWN_LEVEL, TITLE, ZIP, fetchUrl);
    expect(Object.keys(sentJson(requests[1].init)).sort()).toEqual(["name", "version"]);
  });

  test("is the level at its new version", async () => {
    const { fetchUrl } = versioned();
    expect(await addLevelVersion(ACCOUNT, OWN_LEVEL, TITLE, ZIP, fetchUrl)).toEqual({
      ...OWN_LEVEL,
      version: 3,
    });
  });

  test("leaves the version when the zip's refused", async () => {
    const { fetchUrl, requests } = answering({ message: "Payload too large" }, 413);
    expect(await addLevelVersion(ACCOUNT, OWN_LEVEL, TITLE, ZIP, fetchUrl)).toEqual({
      problem: "Payload too large",
      status: 413,
    });
    expect(requests).toHaveLength(1);
  });
});

const LEVEL_ROW = {
  id: 7,
  name: "My Level",
  author: "crash",
  owner: "user-1",
  folder: "my_level",
  version: 3,
  downloads: 42,
  updated_at: "2026-12-09T18:30:00.123456+00:00",
};
const ONLINE_LEVEL = {
  id: 7,
  name: "My Level",
  author: "crash",
  folder: "my_level",
  version: 3,
  downloads: 42,
  updated: "2026-12-09",
  zipUrl: `${SUPABASE.url}/storage/v1/object/public/levels/user-1/my_level/3.zip`,
};
const LISTED = "online_levels?select=id,name,author,owner,folder,version,downloads,updated_at";

// the player's time zone, for the days levels were last updated
let playersZone: string | undefined;
beforeEach(() => {
  playersZone = process.env.TZ;
  process.env.TZ = "UTC";
});
afterEach(() => {
  process.env.TZ = playersZone;
});

describe("an online level's last updated day", () => {
  test("is the next day for a player ahead of the server's clock", async () => {
    process.env.TZ = "Australia/Sydney";
    const { fetchUrl } = answering([{ ...LEVEL_ROW, updated_at: "2026-12-09T23:30:00+00:00" }]);
    expect(await fetchOnlineLevel(7, fetchUrl)).toMatchObject({ updated: "2026-12-10" });
  });

  test("is the day before for a player behind the server's clock", async () => {
    process.env.TZ = "America/New_York";
    const { fetchUrl } = answering([{ ...LEVEL_ROW, updated_at: "2026-12-10T02:00:00+00:00" }]);
    expect(await fetchOnlineLevel(7, fetchUrl)).toMatchObject({ updated: "2026-12-09" });
  });
});

describe("listing the online levels", () => {
  test("without a name, asks for the most downloaded, not signed in", async () => {
    const { fetchUrl, requests } = answering([LEVEL_ROW]);
    await listOnlineLevels("", fetchUrl);
    expect(requests[0].url).toBe(rest(`${LISTED}&order=downloads.desc&limit=${TOP_LEVELS}`));
    expect(sentHeader(requests[0].init, "Authorization")).toBe(`Bearer ${SUPABASE.publishableKey}`);
  });

  test("with a name, asks for those with it anywhere in theirs, whatever its case", async () => {
    const { fetchUrl, requests } = answering([LEVEL_ROW]);
    await listOnlineLevels("tide ruins", fetchUrl);
    expect(requests[0].url).toBe(rest(
      `${LISTED}&order=downloads.desc&limit=${NAME_SEARCH_MAX}&name=ilike.*tide%20ruins*`,
    ));
  });

  test("with a name, matches %, _ and \\ in it as themselves", async () => {
    const { fetchUrl, requests } = answering([LEVEL_ROW]);
    await listOnlineLevels("5%_\\", fetchUrl);
    expect(requests[0].url).toBe(rest(
      `${LISTED}&order=downloads.desc&limit=${NAME_SEARCH_MAX}&name=ilike.*5%5C%25%5C_%5C%5C*`,
    ));
  });

  test("is each level, with its downloads, the day it was last updated and its newest version's zip", async () => {
    const { fetchUrl } = answering([LEVEL_ROW]);
    expect(await listOnlineLevels("", fetchUrl)).toEqual([ONLINE_LEVEL]);
  });

  test("is why, when they can't be listed", async () => {
    const { fetchUrl } = answering({ message: "boom" }, 500);
    expect(await listOnlineLevels("", fetchUrl)).toEqual({ problem: "boom", status: 500 });
  });
});

describe("listing online levels by id", () => {
  test("asks for those ids", async () => {
    const { fetchUrl, requests } = answering([LEVEL_ROW]);
    await listOnlineLevelsById([7, 9], fetchUrl);
    expect(requests[0].url).toBe(rest(`${LISTED}&id=in.(7,9)&limit=${PAGE_MAX}`));
  });

  test("asks a page at a time, for as many ids as it's given", async () => {
    const ids = Array.from({ length: PAGE_MAX + 1 }, (_, index) => index + 1);
    const { fetchUrl, requests } = answering([LEVEL_ROW]);
    expect(await listOnlineLevelsById(ids, fetchUrl)).toEqual([ONLINE_LEVEL, ONLINE_LEVEL]);
    expect(requests[1].url).toContain(`id=in.(${PAGE_MAX + 1})`);
  });
});

describe("fetching an online level", () => {
  test("asks for it by id", async () => {
    const { fetchUrl, requests } = answering([LEVEL_ROW]);
    await fetchOnlineLevel(7, fetchUrl);
    expect(requests[0].url).toBe(rest(`${LISTED}&id=eq.7`));
  });

  test("is the level", async () => {
    const { fetchUrl } = answering([LEVEL_ROW]);
    expect(await fetchOnlineLevel(7, fetchUrl)).toEqual(ONLINE_LEVEL);
  });

  test("says when it isn't online", async () => {
    const { fetchUrl } = answering([]);
    expect(await fetchOnlineLevel(7, fetchUrl)).toEqual({ problem: "Level 7 isn't online." });
  });
});

const REFUSED = { problem: "boom", status: 500 };
const refusing = () => answering({ message: "boom" }, 500);

describe("a read the level server refuses", () => {
  test("is why, for the player's creator name", async () => {
    expect(await creatorName(ACCOUNT, refusing().fetchUrl)).toEqual(REFUSED);
  });

  test("is why, for the player's own level", async () => {
    expect(await findOwnLevel(ACCOUNT, "my_level", refusing().fetchUrl)).toEqual(REFUSED);
  });

  test("is why, for an online level", async () => {
    expect(await fetchOnlineLevel(7, refusing().fetchUrl)).toEqual(REFUSED);
  });

  test("is why, for levels by id", async () => {
    expect(await listOnlineLevelsById([7], refusing().fetchUrl)).toEqual(REFUSED);
  });

  test("is why, for a download's count", async () => {
    expect(await countDownload(7, refusing().fetchUrl)).toEqual(REFUSED);
  });
});

describe("counting a download", () => {
  test("calls the download count for the level", async () => {
    const { fetchUrl, requests } = answering(undefined, 204);
    expect(await countDownload(7, fetchUrl)).toEqual({});
    expect(requests[0].url).toBe(rest("rpc/count_download"));
    expect(sentJson(requests[0].init)).toEqual({ level_id: 7 });
  });
});

// the number online_levels.h defines as name
function launchersNumber(name: string): number {
  const codeUrl = new URL("../../../../src/launcher/online_levels.h", import.meta.url);
  const launcherCode = readFileSync(fileURLToPath(codeUrl), "utf8");
  return Number(new RegExp(`#define ${name} (\\d+)`).exec(launcherCode)?.[1]);
}

describe("how many levels a list has", () => {
  test("without a search, is as many as the launcher says there are", () => {
    expect(launchersNumber("TOP_LEVELS")).toBe(TOP_LEVELS);
  });

  test("with a search, is as many as the launcher keeps", () => {
    expect(launchersNumber("ONLINE_LEVELS_MAX")).toBe(NAME_SEARCH_MAX);
  });
});
