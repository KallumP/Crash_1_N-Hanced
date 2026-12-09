// c1x's Supabase project, where custom levels are shared (see doc/custom_levels.md),
// asked over its http api: auth for signing in, rest for the levels' rows, and
// storage for their files
import { errorMessage } from "../src/errorMessage";
import { isProblem, type Answer, type Problem } from "./answer";
import { fetchWithTimeout, type Fetch } from "./fetch";

// the publishable key only reads what's public and signs players in, so it ships with the game
export const SUPABASE = {
  url: "https://cbyzezkhsafbeylceahd.supabase.co",
  publishableKey: "sb_publishable_J1xVXHRFK_siAbxZ3qw0pA_F3aM9V2V",
};

const REQUEST_TIMEOUT_MS = 60 * 1000;
// a level can be 50 MB, which takes minutes on a slow connection
export const UPLOAD_TIMEOUT_MS = 10 * 60 * 1000;

export interface SignIn {
  token: string;        // signs requests in as the player, for an hour
  refreshToken: string; // gets a new token once that runs out
  expires: number;      // when the token runs out, in seconds since 1970
  userId: string;
}

type RefusalBody = {
  msg?: string;
  message?: string;
  error_description?: string;
  error_code?: string;
  code?: unknown; // postgrest's error code, such as 23505 for a unique value taken
} | null;

// supabase emails an address at most once a minute
function tooSoonReason(refusal: RefusalBody): string {
  const seconds = /after (\d+) seconds/.exec(refusal?.msg ?? "")?.[1];
  const wait = seconds ? `${seconds} seconds` : "a minute";
  return `A code was emailed a moment ago. Check your inbox, or wait ${wait} to send another.`;
}

function refusalReason(answer: unknown, status: number): string {
  const refusal = answer as RefusalBody;
  if (refusal?.error_code === "over_email_send_rate_limit") {
    return tooSoonReason(refusal);
  }
  return refusal?.msg ?? refusal?.message ?? refusal?.error_description
    ?? `the level server answered ${status}`;
}

// a refused token means signed out (a wrong emailed code is refused too, but
// that request isn't signed in)
function refusedProblem(answer: unknown, status: number, token?: string): Problem {
  const { code } = (answer as RefusalBody) ?? {};
  const problem: Problem = { problem: refusalReason(answer, status), status };
  if (typeof code === "string") {
    problem.code = code;
  }
  if (status === 401 && token) {
    return { ...problem, signedOut: true };
  }
  return problem;
}

const headersFor = (token: string | undefined, init: RequestInit) => ({
  apikey: SUPABASE.publishableKey,
  Authorization: `Bearer ${token ?? SUPABASE.publishableKey}`,
  ...(init.headers as Record<string, string> | undefined),
});

// supabase's answer to a request at path, signed in with token if there is one,
// taken to be a T, or why there isn't one
export async function askSupabase<T>(
  fetchUrl: Fetch,
  path: string,
  init: RequestInit,
  token?: string,
  timeoutMs = REQUEST_TIMEOUT_MS,
): Promise<Answer<T>> {
  try {
    const request = { ...init, headers: headersFor(token, init) };
    const response = await fetchWithTimeout(fetchUrl, `${SUPABASE.url}${path}`, timeoutMs, request);
    const answer = await response.json().catch(() => null);
    if (!response.ok) {
      return refusedProblem(answer, response.status, token);
    }
    return answer as T;
  } catch (error) {
    return { problem: `the level server couldn't be reached (${errorMessage(error)})` };
  }
}

export const jsonRequest = (
  body: unknown,
  method = "POST",
  headers: Record<string, string> = {},
): RequestInit => ({
  method,
  headers: { "Content-Type": "application/json", ...headers },
  body: JSON.stringify(body),
});

export async function emailSignInCode(
  email: string,
  fetchUrl: Fetch = fetch,
): Promise<Answer<object>> {
  const sent = await askSupabase(fetchUrl, "/auth/v1/otp", jsonRequest({ email, create_user: true }));
  if (isProblem(sent)) {
    return sent;
  }
  return {};
}

type SessionAnswer = {
  access_token: string;
  refresh_token: string;
  expires_at: number;
  user: { id: string };
};

function signInOf(answer: Answer<SessionAnswer>): Answer<SignIn> {
  if (isProblem(answer)) {
    return answer;
  }
  return {
    token: answer.access_token,
    refreshToken: answer.refresh_token,
    expires: answer.expires_at,
    userId: answer.user.id,
  };
}

export async function signInWithCode(
  email: string,
  code: string,
  fetchUrl: Fetch = fetch,
): Promise<Answer<SignIn>> {
  const request = jsonRequest({ type: "email", email, token: code });
  return signInOf(await askSupabase<SessionAnswer>(fetchUrl, "/auth/v1/verify", request));
}

// a refresh token supabase refuses is one the player has to sign in again for;
// a busy or failing server (429, 5xx) or none at all leaves the sign-in to try again
const isRefusedToken = (status?: number) => status === 400 || status === 401;

export async function refreshSignIn(
  refreshToken: string,
  fetchUrl: Fetch = fetch,
): Promise<Answer<SignIn>> {
  const path = "/auth/v1/token?grant_type=refresh_token";
  const answer = await askSupabase<SessionAnswer>(fetchUrl, path, jsonRequest({ refresh_token: refreshToken }));
  if (isProblem(answer) && isRefusedToken(answer.status)) {
    return { ...answer, signedOut: true };
  }
  return signInOf(answer);
}
