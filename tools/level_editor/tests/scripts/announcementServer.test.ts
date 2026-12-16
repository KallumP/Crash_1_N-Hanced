import { describe, expect, test } from "vitest";
import { answering, inTimeZone, sentHeader } from "../helpers";
import { ANNOUNCEMENTS_MAX, listAnnouncements } from "../../scripts/announcementServer";
import { SUPABASE } from "../../scripts/supabase";

const ROW = { id: 3, message: "v1.5 is out", created_at: "2026-12-14T12:00:00+00:00" };

inTimeZone("UTC");

describe("listing the announcements", () => {
  test("asks for the newest few", async () => {
    const { fetchUrl, requests } = answering([ROW]);
    await listAnnouncements(fetchUrl);
    expect(requests[0].url).toBe(
      `${SUPABASE.url}/rest/v1/announcements?select=id,message,created_at`
        + `&order=id.desc&limit=${ANNOUNCEMENTS_MAX}`,
    );
  });

  test("asks without signing in", async () => {
    const { fetchUrl, requests } = answering([ROW]);
    await listAnnouncements(fetchUrl);
    expect(sentHeader(requests[0].init, "Authorization")).toBe(`Bearer ${SUPABASE.publishableKey}`);
  });

  test("is each one's id, message and the day it went up", async () => {
    const { fetchUrl } = answering([ROW]);
    expect(await listAnnouncements(fetchUrl)).toEqual([
      { id: 3, message: "v1.5 is out", day: "2026-12-14" },
    ]);
  });

  test("gives the day it went up where the player is", async () => {
    process.env.TZ = "Australia/Sydney";
    const { fetchUrl } = answering([{ ...ROW, created_at: "2026-12-14T23:30:00+00:00" }]);
    expect(await listAnnouncements(fetchUrl)).toMatchObject([{ day: "2026-12-15" }]);
  });

  test("is the level server's reason and status when it refuses", async () => {
    const { fetchUrl } = answering({ message: "boom" }, 500);
    expect(await listAnnouncements(fetchUrl)).toEqual({ problem: "boom", status: 500 });
  });
});
