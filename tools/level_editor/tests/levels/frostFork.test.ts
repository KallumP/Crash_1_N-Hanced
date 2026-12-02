import { existsSync, mkdtempSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { describe, expect, test } from "vitest";
import { buildLevel } from "../../builder/buildLevel";

const LEVEL = fileURLToPath(new URL("../../../../level_src/6_frost_fork", import.meta.url));
const STREAMS = fileURLToPath(new URL("../../../../streams", import.meta.url));
const hasStreams = ["s0000009", "s000000c", "s000002e"].every((file) => existsSync(join(STREAMS, `${file}.nsd`)));

describe("frost fork", () => {
  test.skipIf(!hasStreams)("builds with no warnings", () => {
    const levelsDir = mkdtempSync(join(tmpdir(), "frost-fork-"));
    const lines: string[] = [];
    expect(buildLevel(LEVEL, { streamsDir: STREAMS, levelsDir, log: (line) => lines.push(line) })).toBe(true);
    expect(lines).toEqual([`wrote ${join(levelsDir, "6_frost_fork")}`]);
  });
});
