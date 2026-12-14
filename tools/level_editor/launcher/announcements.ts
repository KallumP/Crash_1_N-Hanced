// c1x_tools list-announcements: the newest announcements, one line each, for the
// launcher to show when it opens
import type { Answer } from "../scripts/answer";
import { listAnnouncements, type Announcement } from "../scripts/announcementServer";

// what's said before each announcement's line, which the launcher looks for.
// announcements.cpp has the same text, and a test checks the two are the same
export const ANNOUNCEMENT_PREFIX = "announcement: ";

export function announcementLine(_announcement: Announcement): string {
  return "";
}

export async function listAnnouncementsCommand(
  _say: (line: string) => void,
  _list: () => Promise<Answer<Announcement[]>> = listAnnouncements,
): Promise<number> {
  return 0;
}
