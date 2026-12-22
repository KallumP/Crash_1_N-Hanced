import { describe, expect, test, vi } from "vitest";
import { runTools, toolsCommand, type ToolsHandlers } from "../../scripts/tools";

describe("the tools exe's commands", () => {
  test("build-level <level> builds a level", () => {
    expect(toolsCommand(["build-level", "1_tide_ruins"])).toEqual({ kind: "build-level", level: "1_tide_ruins" });
  });

  test("editor starts the level editor as a dev build's", () => {
    expect(toolsCommand(["editor"])).toEqual({ kind: "editor", version: "dev" });
  });

  test("editor <version> starts the level editor as that release's", () => {
    expect(toolsCommand(["editor", "1.9"])).toEqual({ kind: "editor", version: "1.9" });
  });

  test("check-update <version> looks for a newer release", () => {
    expect(toolsCommand(["check-update", "1.4"])).toEqual({ kind: "check-update", version: "1.4" });
  });

  test("list-online-levels lists the top online levels", () => {
    expect(toolsCommand(["list-online-levels"])).toEqual({
      kind: "list-online-levels",
      name: "",
    });
  });

  test("list-online-levels <name> lists the levels with that in their name", () => {
    expect(toolsCommand(["list-online-levels", "tide", "ruins"])).toEqual({
      kind: "list-online-levels",
      name: "tide ruins",
    });
  });

  test("list-announcements lists the newest announcements", () => {
    expect(toolsCommand(["list-announcements"])).toEqual({ kind: "list-announcements" });
  });

  test("check-level-updates says which downloaded levels have a newer file", () => {
    const command = toolsCommand(["check-level-updates"]);
    expect(command).toEqual({ kind: "check-level-updates" });
  });

  test("download-level <id> downloads an online level", () => {
    expect(toolsCommand(["download-level", "17302"])).toEqual({
      kind: "download-level",
      levelId: 17302,
    });
  });

  test("download-release <version> installs that release", () => {
    expect(toolsCommand(["download-release", "1.5"])).toEqual({
      kind: "download-release",
      version: "1.5",
    });
  });

  const NOT_IDS = ["", "abc", "1.5", "-3", "0"];

  test.each(NOT_IDS)("download-level needs a level's id: %j", (id) => {
    expect(toolsCommand(["download-level", id])).toEqual({ kind: "usage" });
  });

  test.each([
    [[]],
    [["build-level"]],
    [["build-level", "a", "b"]],
    [["editor", "now"]],
    [["editor", "1.9", "now"]],
    [["check-update"]],
    [["check-update", "1.4", "1.5"]],
    [["download-release"]],
    [["check-level-updates", "tide"]],
    [["list-announcements", "new"]],
    [["play"]],
  ])("anything else says how to use it: %j", (args) => {
    expect(toolsCommand(args)).toEqual({ kind: "usage" });
  });
});

const EXIT_CODE = 7; // a stand-in handler's, to show runTools gives it back

// handlers that only note being called, none touching the network or the disk
function standInHandlers(): ToolsHandlers {
  return {
    buildLevel: vi.fn(() => true),
    editor: vi.fn(async () => true),
    checkUpdate: vi.fn(async () => EXIT_CODE),
    listOnlineLevels: vi.fn(async () => EXIT_CODE),
    listAnnouncements: vi.fn(async () => EXIT_CODE),
    checkLevelUpdates: vi.fn(async () => EXIT_CODE),
    downloadLevel: vi.fn(async () => EXIT_CODE),
    downloadRelease: vi.fn(async () => EXIT_CODE),
  };
}

describe("the launcher's commands reach their own handlers", () => {
  test("check-update", async () => {
    const handlers = standInHandlers();
    expect(await runTools(["check-update", "1.4"], handlers)).toBe(EXIT_CODE);
    expect(handlers.checkUpdate).toHaveBeenCalledWith("1.4");
  });

  test("editor", async () => {
    const handlers = standInHandlers();
    expect(await runTools(["editor", "1.9"], handlers)).toBe(0);
    expect(handlers.editor).toHaveBeenCalledWith("1.9");
  });

  test("list-online-levels", async () => {
    const handlers = standInHandlers();
    expect(await runTools(["list-online-levels", "tide"], handlers)).toBe(EXIT_CODE);
    expect(handlers.listOnlineLevels).toHaveBeenCalledWith("tide");
  });

  test("list-announcements", async () => {
    const handlers = standInHandlers();
    expect(await runTools(["list-announcements"], handlers)).toBe(EXIT_CODE);
    expect(handlers.listAnnouncements).toHaveBeenCalled();
  });

  test("check-level-updates", async () => {
    const handlers = standInHandlers();
    expect(await runTools(["check-level-updates"], handlers)).toBe(EXIT_CODE);
    expect(handlers.checkLevelUpdates).toHaveBeenCalled();
  });

  test("download-level", async () => {
    const handlers = standInHandlers();
    expect(await runTools(["download-level", "17302"], handlers)).toBe(EXIT_CODE);
    expect(handlers.downloadLevel).toHaveBeenCalledWith(17302);
  });

  test("download-release", async () => {
    const handlers = standInHandlers();
    expect(await runTools(["download-release", "1.5"], handlers)).toBe(EXIT_CODE);
    expect(handlers.downloadRelease).toHaveBeenCalledWith("1.5");
  });

});
