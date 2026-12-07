import type { SignIn } from "./supabase";

export const saveSignIn = (_repo: string, _signIn: SignIn): void => {};
export const forgetSignIn = (_repo: string): void => {};
export const hasSavedSignIn = (_repo: string): boolean => false;
export const currentSignIn = async (
  _repo: string,
  _now: number,
  _refresh: unknown,
): Promise<unknown> => undefined;
