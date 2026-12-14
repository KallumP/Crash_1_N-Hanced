// c1x_tools list-announcements: the newest announcements, one line each, for the
// launcher to show when it opens
import { isProblem, type Answer } from "../scripts/answer";
import { listAnnouncements, type Announcement } from "../scripts/announcementServer";
import { oneLine } from "./onlineLevels";

// what's said before each announcement's line, which the launcher looks for.
// announcements.cpp has the same text, and a test checks the two are the same
export const ANNOUNCEMENT_PREFIX = "announcement: ";

// the prefix, then the announcement's id, day and message, with tabs between
export function announcementLine({ id, day, message }: Announcement): string {
  return `${ANNOUNCEMENT_PREFIX}${[id, day, oneLine(message)].join("\t")}`;
}

// says each announcement's line, or that there are none, or why it can't tell;
// returns the exit code, 1 when it can't tell. list is a test's stand-in
export async function listAnnouncementsCommand(
  say: (line: string) => void,
  list: () => Promise<Answer<Announcement[]>> = listAnnouncements,
): Promise<number> {
  const announcements = await list();
  if (isProblem(announcements)) {
    say(`couldn't list the announcements: ${announcements.problem}`);
    return 1;
  }
  if (announcements.length === 0) {
    say("no announcements");
  }
  announcements.forEach((announcement) => say(announcementLine(announcement)));
  return 0;
}
