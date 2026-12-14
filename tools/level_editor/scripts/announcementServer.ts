// the announcements in c1x's Supabase project (see supabase/README.md)
import { isProblem, type Answer } from "./answer";
import type { Fetch } from "./fetch";
import { dayOf } from "./levelServer";
import { askSupabase } from "./supabase";

export interface Announcement {
  id: number;
  message: string;
  day: string; // the day it went up where the player is, as YYYY-MM-DD
}

type AnnouncementRow = Omit<Announcement, "day"> & { created_at: string };

// announcements.h has the same number, as many as the launcher keeps
export const ANNOUNCEMENTS_MAX = 5;

const LISTED = `/rest/v1/announcements?select=id,message,created_at&order=id.desc&limit=${ANNOUNCEMENTS_MAX}`;

export async function listAnnouncements(fetchUrl: Fetch = fetch): Promise<Answer<Announcement[]>> {
  const rows = await askSupabase<AnnouncementRow[]>(fetchUrl, LISTED, {});
  if (isProblem(rows)) {
    return rows;
  }
  return rows.map(({ id, message, created_at }) => ({ id, message, day: dayOf(created_at) }));
}
