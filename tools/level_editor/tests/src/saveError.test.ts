import { describe, expect, test } from "vitest";
import { errorAfterSave, saveErrorText } from "../../src/saveError";

describe("a save error", () => {
  test("says which file couldn't be saved, and why", () => {
    expect(saveErrorText("level.cfg", new Error("disk full"))).toBe("couldn't save level.cfg: disk full");
  });

  test("goes once a save works", () => {
    expect(errorAfterSave(saveErrorText("objects.json", new Error("disk full")))).toBeNull();
  });
});

describe("an error that isn't a save's", () => {
  test("stays once a save works", () => {
    expect(errorAfterSave("objects.json is not valid JSON")).toBe("objects.json is not valid JSON");
  });

  test("with no error, a save leaves none", () => {
    expect(errorAfterSave(null)).toBeNull();
  });
});
