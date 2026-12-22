import { describe, expect, test, vi } from "vitest";
import { addLevelVersion, findOwnLevel } from "../../scripts/levelServer";

const timeouts = vi.hoisted(() => [] as number[]);

vi.mock("../../scripts/fetch", () => ({
  fetchWithTimeout: async (_fetchUrl: unknown, _url: string, timeoutMs: number) => {
    timeouts.push(timeoutMs);
    return new Response(JSON.stringify([]), { status: 200 });
  },
}));

const ACCOUNT = { token: "access", userId: "user-1" };
const OWN_LEVEL = { id: 7, folder: "my_level", version: 2 };
const MINUTE_MS = 60 * 1000;

describe("how long the level server is waited for", () => {
  test("a level's zip is given 10 minutes to upload", async () => {
    timeouts.length = 0;
    const upload = { title: "My Level", c1xVersion: null, zip: new Uint8Array([1]) };
    await addLevelVersion(ACCOUNT, OWN_LEVEL, upload);
    expect(timeouts[0]).toBe(10 * MINUTE_MS);
  });

  test("any other request is given a minute", async () => {
    timeouts.length = 0;
    await findOwnLevel(ACCOUNT, "my_level");
    expect(timeouts).toEqual([MINUTE_MS]);
  });
});
