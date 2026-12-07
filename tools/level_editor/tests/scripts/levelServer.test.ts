import { describe, expect, test } from "vitest";
import {
  addLevel,
  addLevelVersion,
  displayName,
  findOwnLevel,
  setDisplayName,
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
const LOGO = new Uint8Array([1, 2, 3]);
const ZIP = new Uint8Array([4, 5, 6]);
const OWN_LEVEL = { id: 7, folder: "my_level", version: 2 };

describe("the player's display name", () => {
  test("is asked for by their user id, signed in", async () => {
    const { fetchUrl, requests } = answering([{ name: "crash" }]);
    await displayName(ACCOUNT, fetchUrl);
    expect(requests[0].url).toBe(rest("profiles?select=name&id=eq.user-1"));
    expect(sentHeader(requests[0].init, "Authorization")).toBe("Bearer access");
  });

  test("is the name they picked", async () => {
    const { fetchUrl } = answering([{ name: "crash" }]);
    expect(await displayName(ACCOUNT, fetchUrl)).toBe("crash");
  });

  test("is null before they've picked one", async () => {
    const { fetchUrl } = answering([]);
    expect(await displayName(ACCOUNT, fetchUrl)).toBeNull();
  });
});

describe("setting the player's display name", () => {
  test("adds or replaces their profile with it", async () => {
    const { fetchUrl, requests } = answering(undefined, 201);
    await setDisplayName(ACCOUNT, "crash", fetchUrl);
    expect(requests[0].url).toBe(rest("profiles"));
    expect(requests[0].init?.method).toBe("POST");
    expect(sentHeader(requests[0].init, "Prefer")).toBe("resolution=merge-duplicates");
    expect(sentJson(requests[0].init)).toEqual({ id: "user-1", name: "crash" });
  });

  test("is nothing once it's set", async () => {
    const { fetchUrl } = answering(undefined, 201);
    expect(await setDisplayName(ACCOUNT, "crash", fetchUrl)).toEqual({});
  });

  test("says when someone else has the name", async () => {
    const { fetchUrl } = answering({ code: "23505", message: "duplicate key value" }, 409);
    expect(await setDisplayName(ACCOUNT, "crash", fetchUrl)).toEqual({
      problem: "Someone already has that name: pick another.",
      status: 409,
    });
  });

  test("says when the name's too short or too long", async () => {
    const { fetchUrl } = answering({ code: "23514", message: "violates check constraint" }, 400);
    expect(await setDisplayName(ACCOUNT, "c", fetchUrl)).toEqual({
      problem: "A name is 2 to 32 characters long.",
      status: 400,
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
});

describe("adding a level", () => {
  const NEW_LEVEL = { name: "My Level", folder: "my_level", logo: LOGO };
  const added = () => standInFetch({ body: { Key: "levels/user-1/my_level/logo.png" } }, {
    body: [{ id: 7, folder: "my_level", version: 0 }],
    status: 201,
  });

  test("uploads its logo to its folder under the player's id", async () => {
    const { fetchUrl, requests } = added();
    await addLevel(ACCOUNT, NEW_LEVEL, fetchUrl);
    expect(requests[0].url).toBe(storage("user-1/my_level/logo.png"));
    expect(requests[0].init?.method).toBe("POST");
    expect(sentHeader(requests[0].init, "Content-Type")).toBe("image/png");
    expect(sentHeader(requests[0].init, "x-upsert")).toBe("true");
    expect(requests[0].init?.body).toEqual(LOGO);
  });

  test("then adds its row, with its folder and name", async () => {
    const { fetchUrl, requests } = added();
    await addLevel(ACCOUNT, NEW_LEVEL, fetchUrl);
    expect(requests[1].url).toBe(rest("levels?select=id,folder,version"));
    expect(sentHeader(requests[1].init, "Prefer")).toBe("return=representation");
    expect(sentJson(requests[1].init)).toEqual({ folder: "my_level", name: "My Level" });
  });

  test("is the new level, with no version yet", async () => {
    const { fetchUrl } = added();
    expect(await addLevel(ACCOUNT, NEW_LEVEL, fetchUrl)).toEqual({
      id: 7,
      folder: "my_level",
      version: 0,
    });
  });

  test("adds no row when the logo's refused", async () => {
    const { fetchUrl, requests } = answering({ message: "Payload too large" }, 413);
    expect(await addLevel(ACCOUNT, NEW_LEVEL, fetchUrl)).toEqual({
      problem: "Payload too large",
      status: 413,
    });
    expect(requests).toHaveLength(1);
  });
});

describe("adding a level's next version", () => {
  const versioned = () => standInFetch({ body: { Key: "x" } }, { body: undefined, status: 204 });

  test("uploads its zip as the next version", async () => {
    const { fetchUrl, requests } = versioned();
    await addLevelVersion(ACCOUNT, OWN_LEVEL, ZIP, fetchUrl);
    expect(requests[0].url).toBe(storage("user-1/my_level/3.zip"));
    expect(sentHeader(requests[0].init, "Content-Type")).toBe("application/zip");
    expect(requests[0].init?.body).toEqual(ZIP);
  });

  test("then raises its row's version", async () => {
    const { fetchUrl, requests } = versioned();
    await addLevelVersion(ACCOUNT, OWN_LEVEL, ZIP, fetchUrl);
    expect(requests[1].url).toBe(rest("levels?id=eq.7"));
    expect(requests[1].init?.method).toBe("PATCH");
    expect(sentJson(requests[1].init)).toMatchObject({ version: 3 });
  });

  test("is the level at its new version", async () => {
    const { fetchUrl } = versioned();
    expect(await addLevelVersion(ACCOUNT, OWN_LEVEL, ZIP, fetchUrl)).toEqual({
      ...OWN_LEVEL,
      version: 3,
    });
  });

  test("leaves the version when the zip's refused", async () => {
    const { fetchUrl, requests } = answering({ message: "Payload too large" }, 413);
    expect(await addLevelVersion(ACCOUNT, OWN_LEVEL, ZIP, fetchUrl)).toEqual({
      problem: "Payload too large",
      status: 413,
    });
    expect(requests).toHaveLength(1);
  });
});
