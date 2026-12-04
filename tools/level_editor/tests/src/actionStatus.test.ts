import { describe, expect, test } from "vitest";
import { bootedStatus, builtStatus, statusThatHolds } from "../../src/actionStatus";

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

describe("the note after a build", () => {
  test("says what it built", () => {
    expect(builtStatus("x", ["a warning"], "the output").text).toBe("Built x, with 1 warning");
  });

  test("shows the build's whole output on hover", () => {
    expect(builtStatus("x", [], "the output").detail).toBe("the output");
  });

  test("goes while the level has unsaved changes", () => {
    expect(statusThatHolds(builtStatus("x", [], "the output"), true)).toBeNull();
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
