import type { Answer } from "./answer";
import type { Fetch } from "./fetch";

export interface Account {
  token: string;
  userId: string;
}

export async function displayName(_account: Account, _fetchUrl: Fetch = fetch): Promise<Answer<string | null>> {
  return { problem: "todo" };
}

export async function setDisplayName(
  _account: Account,
  _name: string,
  _fetchUrl: Fetch = fetch,
): Promise<Answer<object>> {
  return { problem: "todo" };
}
