import { afterEach, beforeEach, describe, expect, test } from "vitest";
import { dayOf } from "../../scripts/days";

let playersZone: string | undefined;
beforeEach(() => {
  playersZone = process.env.TZ;
});
afterEach(() => {
  process.env.TZ = playersZone;
});

describe("the day of a server's timestamp", () => {
  test("is its UTC day for a player in UTC", () => {
    process.env.TZ = "UTC";
    expect(dayOf("2026-12-09T18:30:00.123456+00:00")).toBe("2026-12-09");
  });

  test("is the next day for a player ahead of the server's clock", () => {
    process.env.TZ = "Australia/Sydney";
    expect(dayOf("2026-12-09T23:30:00+00:00")).toBe("2026-12-10");
  });

  test("is the day before for a player behind the server's clock", () => {
    process.env.TZ = "America/New_York";
    expect(dayOf("2026-12-10T02:00:00+00:00")).toBe("2026-12-09");
  });
});
