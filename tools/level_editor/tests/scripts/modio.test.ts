import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { describe, expect, test } from "vitest";
import type { Fetch } from "../../scripts/fetch";
import {
  addLevelFile,
  addLevelMod,
  findOwnLevelMod,
  listOnlineLevels,
  listOnlineLevelsById,
  fetchOnlineLevel,
  MODIO_GAME,
  MODIO_PAGE_MAX,
  LEVELS_WITH_NAME,
  TOP_LEVELS,
  emailSignInCode,
  signInWithCode,
} from "../../scripts/modio";

// a stand-in for fetch answering every request with answer, and the requests it was sent
function standInFetch(answer: unknown, status = 200) {
  const requests: { url: string; init?: RequestInit }[] = [];
  const fetchUrl = async (url: string, init?: RequestInit) => {
    requests.push({ url, init });
    return new Response(JSON.stringify(answer), { status });
  };
  return { fetchUrl, requests };
}

const formOf = (init?: RequestInit) => init?.body as FormData;
const sentHeader = (init: RequestInit | undefined, name: string) =>
  new Headers(init?.headers).get(name);
const LOGO = new Uint8Array([1, 2, 3]);
const ZIP = new Uint8Array([4, 5, 6]);
const NEW_LEVEL = {
  name: "Tide Ruins",
  summary: "A beach.",
  folder: "1_tide_ruins",
  logo: LOGO,
};
const MOD_ANSWER = { id: 17302 };

describe("adding a level's mod", () => {
  test("posts to the game's mods", async () => {
    const { fetchUrl, requests } = standInFetch(MOD_ANSWER);
    await addLevelMod("token", NEW_LEVEL, fetchUrl);
    expect(requests[0].url).toBe(`${MODIO_GAME.apiUrl}/games/${MODIO_GAME.gameId}/mods`);
    expect(requests[0].init?.method).toBe("POST");
  });

  test("sends its name, summary and Level tag", async () => {
    const { fetchUrl, requests } = standInFetch(MOD_ANSWER);
    await addLevelMod("token", NEW_LEVEL, fetchUrl);
    const form = formOf(requests[0].init);
    expect([form.get("name"), form.get("summary"), form.get("tags[]")]).toEqual([
      "Tide Ruins",
      "A beach.",
      "Level",
    ]);
  });

  test("keeps the level's folder name as its metadata", async () => {
    const { fetchUrl, requests } = standInFetch(MOD_ANSWER);
    await addLevelMod("token", NEW_LEVEL, fetchUrl);
    expect(formOf(requests[0].init).get("metadata_blob")).toBe("1_tide_ruins");
  });

  test("sends its logo as a png", async () => {
    const { fetchUrl, requests } = standInFetch(MOD_ANSWER);
    await addLevelMod("token", NEW_LEVEL, fetchUrl);
    const logo = formOf(requests[0].init).get("logo") as File;
    expect([logo.name, logo.type, new Uint8Array(await logo.arrayBuffer())]).toEqual([
      "logo.png",
      "image/png",
      LOGO,
    ]);
  });

  test("is the new mod's id", async () => {
    const { fetchUrl } = standInFetch(MOD_ANSWER);
    expect(await addLevelMod("token", NEW_LEVEL, fetchUrl)).toEqual({ id: 17302 });
  });

  test("is mod.io's reason when it refuses", async () => {
    const refusal = {
      error: {
        code: 422,
        message: "Validation failed.",
        errors: { summary: "Too long." },
      },
    };
    const { fetchUrl } = standInFetch(refusal, 422);
    expect(await addLevelMod("token", NEW_LEVEL, fetchUrl)).toEqual({
      problem: "Validation failed. Too long.",
    });
  });

  test("is what mod.io answered when its refusal isn't json", async () => {
    const fetchUrl = async () => new Response("Bad Gateway", { status: 502 });
    expect(await addLevelMod("token", NEW_LEVEL, fetchUrl)).toEqual({
      problem: "mod.io answered 502",
    });
  });

  test("says when mod.io can't be reached", async () => {
    const fetchUrl = async () => { throw new Error("offline"); };
    expect(await addLevelMod("token", NEW_LEVEL, fetchUrl)).toEqual({
      problem: "mod.io couldn't be reached (offline)",
    });
  });
});

describe("adding a level's file", () => {
  test("posts to its mod's files", async () => {
    const { fetchUrl, requests } = standInFetch({ id: 1 });
    await addLevelFile("token", 17302, ZIP, fetchUrl);
    expect(requests[0].url).toBe(
      `${MODIO_GAME.apiUrl}/games/${MODIO_GAME.gameId}/mods/17302/files`,
    );
  });

  test("sends the zip as its file data", async () => {
    const { fetchUrl, requests } = standInFetch({ id: 1 });
    await addLevelFile("token", 17302, ZIP, fetchUrl);
    const file = formOf(requests[0].init).get("filedata") as File;
    expect([file.name, new Uint8Array(await file.arrayBuffer())]).toEqual([
      "level.zip",
      ZIP,
    ]);
  });
});

const formFields = (init?: RequestInit) => Object.fromEntries(
  new URLSearchParams(String(init?.body)),
);

describe("sending a sign-in code", () => {
  test("posts the email and the game's api key to mod.io's email request", async () => {
    const { fetchUrl, requests } = standInFetch({ code: 200 });
    await emailSignInCode("me@example.com", fetchUrl);
    expect(requests[0].url).toBe(`${MODIO_GAME.apiUrl}/oauth/emailrequest`);
    expect(formFields(requests[0].init)).toEqual({
      api_key: MODIO_GAME.apiKey,
      email: "me@example.com",
    });
  });

  test("sends them as a form", async () => {
    const { fetchUrl, requests } = standInFetch({ code: 200 });
    await emailSignInCode("me@example.com", fetchUrl);
    const contentType = sentHeader(requests[0].init, "Content-Type");
    expect(contentType).toBe("application/x-www-form-urlencoded");
  });

  test("is nothing wrong once it's sent", async () => {
    const { fetchUrl } = standInFetch({ code: 200 });
    expect(await emailSignInCode("me@example.com", fetchUrl)).toEqual({});
  });
});

describe("signing in with a code", () => {
  test("posts the code and the game's api key to mod.io's email exchange", async () => {
    const { fetchUrl, requests } = standInFetch({
      access_token: "token",
      date_expires: 1800000000,
    });
    await signInWithCode("AB12C", fetchUrl);
    expect(requests[0].url).toBe(`${MODIO_GAME.apiUrl}/oauth/emailexchange`);
    expect(formFields(requests[0].init)).toEqual({
      api_key: MODIO_GAME.apiKey,
      security_code: "AB12C",
    });
  });

  test("is the player's token and when it runs out", async () => {
    const { fetchUrl } = standInFetch({
      access_token: "token",
      date_expires: 1800000000,
    });
    expect(await signInWithCode("AB12C", fetchUrl)).toEqual({
      token: "token",
      expires: 1800000000,
    });
  });

  test("is mod.io's reason, not signed out, when it refuses a wrong code", async () => {
    const { fetchUrl } = standInFetch(
      { error: { code: 401, message: "The security code is invalid." } },
      401,
    );
    expect(await signInWithCode("WRONG", fetchUrl)).toEqual({
      problem: "The security code is invalid.",
    });
  });
});

describe("finding the player's own mod for a level", () => {
  const OWN_MODS = {
    data: [{ id: 17302, metadata_blob: "1_tide_ruins" }],
  };

  test("asks for the player's mods of the game with the level's folder as their metadata", async () => {
    const { fetchUrl, requests } = standInFetch(OWN_MODS);
    await findOwnLevelMod("token", "1_tide_ruins", fetchUrl);
    const url = new URL(requests[0].url);
    expect(`${url.origin}${url.pathname}`).toBe(`${MODIO_GAME.apiUrl}/me/mods`);
    expect(Object.fromEntries(url.searchParams)).toEqual({
      game_id: String(MODIO_GAME.gameId),
      metadata_blob: "1_tide_ruins",
    });
  });

  test("is the mod's id", async () => {
    const { fetchUrl } = standInFetch(OWN_MODS);
    expect(await findOwnLevelMod("token", "1_tide_ruins", fetchUrl)).toEqual({
      id: 17302,
    });
  });

  test("is none when the player has no mod for it", async () => {
    const { fetchUrl } = standInFetch({ data: [] });
    expect(await findOwnLevelMod("token", "1_tide_ruins", fetchUrl)).toBeNull();
  });

  test("is none when mod.io answers with another level's mod", async () => {
    const { fetchUrl } = standInFetch({
      data: [{ id: 1, metadata_blob: "2_mossy_creek" }],
    });
    expect(await findOwnLevelMod("token", "1_tide_ruins", fetchUrl)).toBeNull();
  });

  test("is mod.io's reason, signed out, when it refuses the player's token", async () => {
    const { fetchUrl } = standInFetch(
      { error: { code: 401, message: "Your access token has expired." } },
      401,
    );
    expect(await findOwnLevelMod("token", "1_tide_ruins", fetchUrl)).toEqual({
      problem: "Your access token has expired.",
      signedOut: true,
    });
  });
});

const LEVEL_ANSWER = {
  id: 17302,
  name: "Tide Ruins",
  metadata_blob: "1_tide_ruins",
  submitted_by: { username: "kallum" },
  modfile: { id: 52001, download: { binary_url: "https://mod.io/files/tide.zip" } },
};

describe("listing the levels on mod.io", () => {
  // the url listOnlineLevels asked for, given name
  async function listUrl(name: string): Promise<URL> {
    const { fetchUrl, requests } = standInFetch({ data: [LEVEL_ANSWER] });
    await listOnlineLevels(name, fetchUrl);
    return new URL(requests[0].url);
  }

  test("asks for the game's mods (each is a level, tagged or not)", async () => {
    const url = await listUrl("");
    expect(`${url.origin}${url.pathname}`).toBe(
      `${MODIO_GAME.apiUrl}/games/${MODIO_GAME.gameId}/mods`,
    );
  });

  test("asks for the 10 most downloaded, with the game's api key", async () => {
    expect(Object.fromEntries((await listUrl("")).searchParams)).toEqual({
      api_key: MODIO_GAME.apiKey,
      _sort: "-downloads_total",
      _limit: "10",
    });
  });

  test("with a name, asks for the 100 most downloaded with it in theirs", async () => {
    expect(Object.fromEntries((await listUrl("tide ruins")).searchParams)).toEqual({
      api_key: MODIO_GAME.apiKey,
      _sort: "-downloads_total",
      _limit: "100",
      "name-lk": "*tide ruins*",
    });
  });

  test("is each level's id, name, author and file", async () => {
    const { fetchUrl } = standInFetch({ data: [LEVEL_ANSWER] });
    expect(await listOnlineLevels("", fetchUrl)).toEqual([
      {
        id: 17302,
        name: "Tide Ruins",
        author: "kallum",
        fileUrl: "https://mod.io/files/tide.zip",
        fileId: 52001,
      },
    ]);
  });

  test("leaves out a level with no file yet", async () => {
    const { fetchUrl } = standInFetch({ data: [{ ...LEVEL_ANSWER, modfile: null }] });
    expect(await listOnlineLevels("", fetchUrl)).toEqual([]);
  });
});

describe("the levels on mod.io with the ids given", () => {
  test("asks for the game's mods with those ids, with the game's api key", async () => {
    const { fetchUrl, requests } = standInFetch({ data: [LEVEL_ANSWER] });
    await listOnlineLevelsById([17302, 17400], fetchUrl);
    const url = new URL(requests[0].url);
    expect(`${url.origin}${url.pathname}`).toBe(
      `${MODIO_GAME.apiUrl}/games/${MODIO_GAME.gameId}/mods`,
    );
    expect(Object.fromEntries(url.searchParams)).toEqual({
      api_key: MODIO_GAME.apiKey,
      "id-in": "17302,17400",
      _limit: String(MODIO_PAGE_MAX),
    });
  });

  test("asks for a page of them at a time, as mod.io answers no more", async () => {
    const ids = Array.from({ length: MODIO_PAGE_MAX + 1 }, (_, i) => i + 1);
    const { fetchUrl, requests } = standInFetch({ data: [] });
    await listOnlineLevelsById(ids, fetchUrl);
    const asked = requests.map((request) => new URL(request.url).searchParams.get("id-in"));
    expect(asked.map((idIn) => idIn?.split(",").length)).toEqual([MODIO_PAGE_MAX, 1]);
  });

  test("is the levels of every page", async () => {
    const ids = Array.from({ length: MODIO_PAGE_MAX + 1 }, (_, i) => i + 1);
    const { fetchUrl } = standInFetch({ data: [LEVEL_ANSWER] });
    expect(await listOnlineLevelsById(ids, fetchUrl)).toHaveLength(2);
  });

  test("is each level with a file", async () => {
    const { fetchUrl } = standInFetch({
      data: [LEVEL_ANSWER, { ...LEVEL_ANSWER, id: 17400, modfile: null }],
    });
    expect(await listOnlineLevelsById([17302, 17400], fetchUrl)).toEqual([
      {
        id: 17302,
        name: "Tide Ruins",
        author: "kallum",
        fileUrl: "https://mod.io/files/tide.zip",
        fileId: 52001,
      },
    ]);
  });

  test("says why mod.io wouldn't answer", async () => {
    const { fetchUrl } = standInFetch({ error: { message: "Down." } }, 503);
    expect(await listOnlineLevelsById([17302], fetchUrl)).toHaveProperty("problem");
  });
});

describe("a level on mod.io, by its id", () => {
  test("asks for the mod with the game's api key", async () => {
    const { fetchUrl, requests } = standInFetch(LEVEL_ANSWER);
    await fetchOnlineLevel(17302, fetchUrl);
    const url = new URL(requests[0].url);
    expect(`${url.origin}${url.pathname}`).toBe(
      `${MODIO_GAME.apiUrl}/games/${MODIO_GAME.gameId}/mods/17302`,
    );
    expect(url.searchParams.get("api_key")).toBe(MODIO_GAME.apiKey);
  });

  test("is the level", async () => {
    const { fetchUrl } = standInFetch(LEVEL_ANSWER);
    expect(await fetchOnlineLevel(17302, fetchUrl)).toEqual({
      id: 17302,
      name: "Tide Ruins",
      author: "kallum",
      fileUrl: "https://mod.io/files/tide.zip",
      fileId: 52001,
    });
  });

  test("says when it has no file yet", async () => {
    const { fetchUrl } = standInFetch({ ...LEVEL_ANSWER, modfile: null });
    expect(await fetchOnlineLevel(17302, fetchUrl)).toEqual({
      problem: "Tide Ruins has no file on mod.io yet.",
    });
  });
});

describe("a request signed in as the player", () => {
  test.each([
    [
      "adding a level's mod",
      (fetchUrl: Fetch) => addLevelMod("token", NEW_LEVEL, fetchUrl),
    ],
    [
      "adding a level's file",
      (fetchUrl: Fetch) => addLevelFile("token", 17302, ZIP, fetchUrl),
    ],
    [
      "finding the player's own mod",
      (fetchUrl: Fetch) => findOwnLevelMod("token", "1_tide_ruins", fetchUrl),
    ],
  ])("sends the player's token: %s", async (_request, send) => {
    const { fetchUrl, requests } = standInFetch({ ...MOD_ANSWER, data: [] });
    await send(fetchUrl);
    expect(sentHeader(requests[0].init, "Authorization")).toBe("Bearer token");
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
    expect(launchersNumber("ONLINE_LEVELS_MAX")).toBe(LEVELS_WITH_NAME);
  });
});
