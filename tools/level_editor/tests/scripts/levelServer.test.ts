import { describe, expect, test } from "vitest";
import { displayName, setDisplayName } from "../../scripts/levelServer";
import { SUPABASE } from "../../scripts/supabase";

// a stand-in for fetch answering each request with the next answer (the last
// one over again once they run out), and the requests it was sent
export function standInFetch(...answers: { body: unknown; status?: number }[]) {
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
