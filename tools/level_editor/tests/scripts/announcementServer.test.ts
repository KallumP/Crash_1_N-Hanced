import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { ANNOUNCEMENTS_MAX, listAnnouncements } from "../../scripts/announcementServer";
import { SUPABASE } from "../../scripts/supabase";

// a stand-in for fetch answering body with status, and the requests it was sent
function answering(body: unknown, status = 200) {
  const requests: { url: string; init?: RequestInit }[] = [];
  const fetchUrl = async (url: string, init?: RequestInit) => {
    requests.push({ url, init });
    return new Response(JSON.stringify(body), { status });
  };
  return { fetchUrl, requests };
}

const ROW = { id: 3, message: "v1.5 is out", created_at: "2026-12-14T12:00:00+00:00" };

// the player's time zone, for the day each announcement went up
let playersZone: string | undefined;
beforeEach(() => {
  playersZone = process.env.TZ;
  process.env.TZ = "UTC";
});
afterEach(() => {
  process.env.TZ = playersZone;
});

describe("listing the announcements", () => {
  test("asks for the newest few, not signed in", async () => {
    const { fetchUrl, requests } = answering([ROW]);
    await listAnnouncements(fetchUrl);
    expect(requests[0].url).toBe(
      `${SUPABASE.url}/rest/v1/announcements?select=id,message,created_at`
        + `&order=id.desc&limit=${ANNOUNCEMENTS_MAX}`,
    );
    expect(new Headers(requests[0].init?.headers).get("Authorization"))
      .toBe(`Bearer ${SUPABASE.publishableKey}`);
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

  test("is why, when they can't be listed", async () => {
    const { fetchUrl } = answering({ message: "boom" }, 500);
    expect(await listAnnouncements(fetchUrl)).toEqual({ problem: "boom", status: 500 });
  });
});
