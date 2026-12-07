import type { Answer } from "./answer";
import type { Fetch } from "./fetch";

export const SUPABASE = { url: "https://example.supabase.co", anonKey: "anon-key" };

export interface SignIn {
  token: string;
  refreshToken: string;
  expires: number;
  userId: string;
}

const TODO = { problem: "todo" };

export async function askSupabase<T>(
  _fetchUrl: Fetch,
  _path: string,
  _init: RequestInit,
  _token?: string,
): Promise<Answer<T>> {
  return TODO;
}

export async function emailSignInCode(_email: string, _fetchUrl: Fetch = fetch): Promise<Answer<object>> {
  return TODO;
}

export async function signInWithCode(
  _email: string,
  _code: string,
  _fetchUrl: Fetch = fetch,
): Promise<Answer<SignIn>> {
  return TODO;
}

export async function refreshSignIn(_refreshToken: string, _fetchUrl: Fetch = fetch): Promise<Answer<SignIn>> {
  return TODO;
}
