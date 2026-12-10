import { describe, expect, test } from "vitest";
import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { BASE_LEVEL } from "../../builder/baseLevel";

function gameCode(path: string): string {
  return readFileSync(fileURLToPath(new URL(`../../../../src/${path}`, import.meta.url)), "utf8");
}

describe("the level custom levels are built from", () => {
  test("is the one the launcher looks for in streams", () => {
    const id = /#define LID_JUNGLEROLLERS\s+(0x[0-9a-f]+)/i.exec(gameCode("common.h"));
    expect(gameCode("launcher/streams.c")).toContain('StreamFileName(LID_JUNGLEROLLERS, "nsd"');
    expect(Number(id?.[1])).toBe(BASE_LEVEL.lid);
  });
});
