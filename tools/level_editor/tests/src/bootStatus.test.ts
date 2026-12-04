import { describe, expect, test } from "vitest";
import { bootedStatus, statusAfterEdit } from "../../src/bootStatus";

describe("the status after setting a level as the game's custom level", () => {
  test("says CUSTOM LEVEL on the title screen starts it", () => {
    expect(bootedStatus("x").text).toBe("CUSTOM LEVEL on the game's title screen starts x");
  });

  test("goes once the level is edited", () => {
    expect(statusAfterEdit(bootedStatus("x"))).toBeNull();
  });

  test("any other status stays when the level is edited", () => {
    const built = { text: "Built x" };
    expect(statusAfterEdit(built)).toBe(built);
  });

  test("no status stays none when the level is edited", () => {
    expect(statusAfterEdit(null)).toBeNull();
  });
});
