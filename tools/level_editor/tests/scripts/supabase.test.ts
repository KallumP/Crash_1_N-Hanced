import { describe, expect, test } from "vitest";
import {
  askSupabase,
  emailSignInCode,
  refreshSignIn,
  signInWithCode,
  SUPABASE,
} from "../../scripts/supabase";

// a stand-in for fetch answering every request with answer, and the requests it was sent
function standInFetch(answer: unknown, status = 200) {
  const requests: { url: string; init?: RequestInit }[] = [];
  const fetchUrl = async (url: string, init?: RequestInit) => {
    requests.push({ url, init });
    return new Response(JSON.stringify(answer), { status });
  };
  return { fetchUrl, requests };
}

const sentHeader = (init: RequestInit | undefined, name: string) =>
  new Headers(init?.headers).get(name);
const sentJson = (init?: RequestInit) => JSON.parse(String(init?.body));

const SESSION_ANSWER = {
  access_token: "access",
  refresh_token: "refresh",
  expires_at: 1700003600,
  user: { id: "user-1" },
};
const SIGN_IN = {
  token: "access",
  refreshToken: "refresh",
  expires: 1700003600,
  userId: "user-1",
};

describe("asking supabase", () => {
  test("sends the anon key, as the key and the bearer, when not signed in", async () => {
    const { fetchUrl, requests } = standInFetch([]);
    await askSupabase(fetchUrl, "/rest/v1/online_levels", {});
    expect(requests[0].url).toBe(`${SUPABASE.url}/rest/v1/online_levels`);
    expect(sentHeader(requests[0].init, "apikey")).toBe(SUPABASE.publishableKey);
    expect(sentHeader(requests[0].init, "Authorization")).toBe(`Bearer ${SUPABASE.publishableKey}`);
  });

  test("sends the player's token as the bearer when signed in", async () => {
    const { fetchUrl, requests } = standInFetch([]);
    await askSupabase(fetchUrl, "/rest/v1/levels", {}, "access");
    expect(sentHeader(requests[0].init, "Authorization")).toBe("Bearer access");
  });

  test("is the answer's json", async () => {
    const { fetchUrl } = standInFetch([{ id: 1 }]);
    expect(await askSupabase(fetchUrl, "/rest/v1/levels", {})).toEqual([{ id: 1 }]);
  });

  test.each([
    [{ msg: "Email rate limit exceeded" }, "Email rate limit exceeded"],
    [{ message: "duplicate key value" }, "duplicate key value"],
    [{ error_description: "Invalid Refresh Token" }, "Invalid Refresh Token"],
    [null, "the level server answered 500"],
  ])("a refusal %j is its message", async (answer, problem) => {
    const { fetchUrl } = standInFetch(answer, 500);
    expect(await askSupabase(fetchUrl, "/rest/v1/levels", {})).toEqual({
      problem,
      status: 500,
    });
  });

  test("a signed-in request refused as unauthorised is signed out", async () => {
    const { fetchUrl } = standInFetch({ message: "JWT expired" }, 401);
    expect(await askSupabase(fetchUrl, "/rest/v1/levels", {}, "access")).toEqual({
      problem: "JWT expired",
      status: 401,
      signedOut: true,
    });
  });

  test("says when supabase can't be reached", async () => {
    const fetchUrl = async () => { throw new Error("offline"); };
    expect(await askSupabase(fetchUrl, "/rest/v1/levels", {})).toEqual({
      problem: "the level server couldn't be reached (offline)",
    });
  });
});

describe("emailing a sign-in code", () => {
  test("posts the email to the one-time code sign-in, making an account if it's new", async () => {
    const { fetchUrl, requests } = standInFetch({});
    await emailSignInCode("crash@example.com", fetchUrl);
    expect(requests[0].url).toBe(`${SUPABASE.url}/auth/v1/otp`);
    expect(requests[0].init?.method).toBe("POST");
    expect(sentJson(requests[0].init)).toEqual({
      email: "crash@example.com",
      create_user: true,
    });
  });

  test("is nothing once it's sent", async () => {
    const { fetchUrl } = standInFetch({});
    expect(await emailSignInCode("crash@example.com", fetchUrl)).toEqual({});
  });

  test("asked for again too soon, says one was just sent and how long to wait", async () => {
    const tooSoon = {
      code: 429,
      error_code: "over_email_send_rate_limit",
      msg: "For security purposes, you can only request this after 35 seconds.",
    };
    const { fetchUrl } = standInFetch(tooSoon, 429);
    expect(await emailSignInCode("crash@example.com", fetchUrl)).toEqual({
      problem: "A code was emailed a moment ago. Check your inbox, or wait 35 seconds to send another.",
      status: 429,
    });
  });

  test("asked for again too soon with no wait given, says to wait a minute", async () => {
    const { fetchUrl } = standInFetch({ error_code: "over_email_send_rate_limit" }, 429);
    expect(await emailSignInCode("crash@example.com", fetchUrl)).toEqual({
      problem: "A code was emailed a moment ago. Check your inbox, or wait a minute to send another.",
      status: 429,
    });
  });
});

describe("signing in with the emailed code", () => {
  test("posts the email and code to be checked", async () => {
    const { fetchUrl, requests } = standInFetch(SESSION_ANSWER);
    await signInWithCode("crash@example.com", "123456", fetchUrl);
    expect(requests[0].url).toBe(`${SUPABASE.url}/auth/v1/verify`);
    expect(sentJson(requests[0].init)).toEqual({
      type: "email",
      email: "crash@example.com",
      token: "123456",
    });
  });

  test("is the sign-in: its tokens, when it runs out and whose it is", async () => {
    const { fetchUrl } = standInFetch(SESSION_ANSWER);
    expect(await signInWithCode("crash@example.com", "123456", fetchUrl)).toEqual(SIGN_IN);
  });

  test("a wrong code is the refusal, not signed out", async () => {
    const { fetchUrl } = standInFetch({ msg: "Token has expired or is invalid" }, 403);
    expect(await signInWithCode("crash@example.com", "000000", fetchUrl)).toEqual({
      problem: "Token has expired or is invalid",
      status: 403,
    });
  });
});

describe("refreshing a sign-in", () => {
  test("posts the refresh token", async () => {
    const { fetchUrl, requests } = standInFetch(SESSION_ANSWER);
    await refreshSignIn("refresh", fetchUrl);
    expect(requests[0].url).toBe(`${SUPABASE.url}/auth/v1/token?grant_type=refresh_token`);
    expect(sentJson(requests[0].init)).toEqual({ refresh_token: "refresh" });
  });

  test("is the new sign-in", async () => {
    const { fetchUrl } = standInFetch(SESSION_ANSWER);
    expect(await refreshSignIn("refresh", fetchUrl)).toEqual(SIGN_IN);
  });

  test("a refused refresh token is signed out", async () => {
    const { fetchUrl } = standInFetch({ error_description: "Invalid Refresh Token" }, 400);
    expect(await refreshSignIn("refresh", fetchUrl)).toEqual({
      problem: "Invalid Refresh Token",
      status: 400,
      signedOut: true,
    });
  });

  test.each([429, 500, 503])("a refresh refused by a busy or failing server (%i) isn't signed out", async (status) => {
    const { fetchUrl } = standInFetch({ message: "try later" }, status);
    expect(await refreshSignIn("refresh", fetchUrl)).toEqual({ problem: "try later", status });
  });

  test("a refresh that can't reach supabase isn't signed out", async () => {
    const fetchUrl = async () => { throw new Error("offline"); };
    expect(await refreshSignIn("refresh", fetchUrl)).toEqual({
      problem: "the level server couldn't be reached (offline)",
    });
  });
});
