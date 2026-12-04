import { describe, expect, test } from "vitest";
import { bootedStatus, statusThatHolds } from "../../src/actionStatus";

describe("the note after setting a level as the game's custom level", () => {
  test("says CUSTOM LEVEL on the title screen starts it", () => {
    expect(bootedStatus("x").text).toBe("CUSTOM LEVEL on the game's title screen starts x");
  });

  test("goes while the level has unsaved changes", () => {
    expect(statusThatHolds(bootedStatus("x"), true)).toBeNull();
  });

  test("stays while the level is saved", () => {
    const booted = bootedStatus("x");
    expect(statusThatHolds(booted, false)).toBe(booted);
  });
});

describe("a status the level's changes don't touch", () => {
  test("stays while the level has unsaved changes", () => {
    const building = { text: "Building x..." };
    expect(statusThatHolds(building, true)).toBe(building);
  });

  test("with no status, changes leave none", () => {
    expect(statusThatHolds(null, true)).toBeNull();
  });
});
