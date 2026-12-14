// the announcements in c1x's Supabase project (see supabase/README.md)
import type { Answer } from "./answer";
import type { Fetch } from "./fetch";

export interface Announcement {
  id: number;
  message: string;
  day: string; // the day it went up where the player is, as YYYY-MM-DD
}

// announcements.h has the same number, as many as the launcher keeps
export const ANNOUNCEMENTS_MAX = 5;

export async function listAnnouncements(_fetchUrl: Fetch = fetch): Promise<Answer<Announcement[]>> {
  return [];
}
