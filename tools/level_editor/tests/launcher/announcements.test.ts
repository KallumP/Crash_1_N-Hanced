import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { describe, expect, test } from "vitest";
import {
  ANNOUNCEMENT_PREFIX,
  announcementLine,
  listAnnouncementsCommand,
} from "../../launcher/announcements";
import { ANNOUNCEMENTS_MAX, type Announcement } from "../../scripts/announcementServer";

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
  test("says each announcement's line", async () => {
    const older = { ...RELEASE, id: 2, message: "server down tonight" };
    expect((await listed([RELEASE, older])).said).toEqual([announcementLine(RELEASE), announcementLine(older)]);
  });

  test("works when it lists them", async () => {
    expect((await listed([RELEASE])).exitCode).toBe(0);
  });

  test("says when there are none", async () => {
    expect((await listed([])).said).toEqual(["no announcements"]);
  });

  test("works when there are none", async () => {
    expect((await listed([])).exitCode).toBe(0);
  });

  const OFFLINE = { problem: "the level server couldn't be reached (offline)" };

  test("says why it couldn't list them", async () => {
    expect((await listed(OFFLINE)).said).toEqual([
      "couldn't list the announcements: the level server couldn't be reached (offline)",
    ]);
  });

  test("fails when it can't list them", async () => {
    expect((await listed(OFFLINE)).exitCode).toBe(1);
  });
});

const repoFile = (path: string) =>
  readFileSync(fileURLToPath(new URL(`../../../../${path}`, import.meta.url)), "utf8");

describe("what the launcher reads", () => {
  test("is the line the launcher's tests read an announcement from", () => {
    const launcherTests = repoFile("tests/test_launcher_announcements.cpp");
    const readLine = /FindAnnouncements\("(announcement: 3\\t[^"]*)\\n"/.exec(launcherTests)?.[1];
    expect(readLine?.replace(/\\t/g, "\t")).toBe(announcementLine(RELEASE));
  });

  test("starts as the launcher's code says it does", () => {
    const launcherCode = repoFile("src/launcher/announcements.cpp");
    expect(/#define ANNOUNCEMENT "(.*)"/.exec(launcherCode)?.[1]).toBe(ANNOUNCEMENT_PREFIX);
  });

  test("has a message as long as the launcher keeps", () => {
    const migration = repoFile("supabase/migrations/20261214120000_announcements.sql");
    const launcherHeader = repoFile("src/launcher/announcements.h");
    expect(/char_length\(message\) between 1 and (\d+)/.exec(migration)?.[1])
      .toBe(/#define ANNOUNCEMENT_CHARACTERS_MAX (\d+)/.exec(launcherHeader)?.[1]);
  });

  test("is as many as the launcher keeps", () => {
    const launcherHeader = repoFile("src/launcher/announcements.h");
    expect(Number(/#define ANNOUNCEMENTS_MAX (\d+)/.exec(launcherHeader)?.[1])).toBe(ANNOUNCEMENTS_MAX);
  });
});
