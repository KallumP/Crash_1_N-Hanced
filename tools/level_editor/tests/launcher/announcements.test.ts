import { describe, expect, test } from "vitest";
import {
  ANNOUNCEMENT_PREFIX,
  announcementLine,
  listAnnouncementsCommand,
} from "../../launcher/announcements";
import type { Announcement } from "../../scripts/announcementServer";

const RELEASE: Announcement = { id: 3, message: "v1.5 is out", day: "2026-12-14" };

// runs the command with stand-in announcements (or why there are none); its exit
// code and what it said
async function listed(announcements: Announcement[] | { problem: string }) {
  const said: string[] = [];
  const exitCode = await listAnnouncementsCommand((line) => said.push(line), async () => announcements);
  return { exitCode, said };
}

describe("an announcement's line", () => {
  test("is its id, day and message after the prefix, between tabs", () => {
    expect(announcementLine(RELEASE)).toBe(`${ANNOUNCEMENT_PREFIX}3\t2026-12-14\tv1.5 is out`);
  });

  test("has its message's tabs and line ends as spaces", () => {
    const announcement = { ...RELEASE, message: "v1.5\tis\r\nout" };
    expect(announcementLine(announcement)).toBe(`${ANNOUNCEMENT_PREFIX}3\t2026-12-14\tv1.5 is  out`);
  });
});

describe("listing the announcements", () => {
  test("says each announcement's line, and works", async () => {
    const older = { ...RELEASE, id: 2, message: "server down tonight" };
    expect(await listed([RELEASE, older])).toEqual({
      exitCode: 0,
      said: [announcementLine(RELEASE), announcementLine(older)],
    });
  });

  test("says when there are none", async () => {
    expect(await listed([])).toEqual({ exitCode: 0, said: ["no announcements"] });
  });

  test("says why it couldn't list them, and fails", async () => {
    const offline = { problem: "the level server couldn't be reached (offline)" };
    expect(await listed(offline)).toEqual({
      exitCode: 1,
      said: ["couldn't list the announcements: the level server couldn't be reached (offline)"],
    });
  });
});
