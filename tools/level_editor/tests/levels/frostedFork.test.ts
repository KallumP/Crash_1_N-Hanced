import { existsSync, mkdtempSync, readFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { describe, expect, test } from "vitest";
import { buildLevel } from "../../builder/buildLevel";
import { parseObjects, type LevelObject, type Vec3 } from "../../src/objects";
import { overlappingBoxes, type Triangle } from "../../src/overlaps";

const LEVEL = fileURLToPath(new URL("../../../../level_src/6_frosted_fork", import.meta.url));
const STREAMS = fileURLToPath(new URL("../../../../streams", import.meta.url));
const hasStreams = ["s0000009", "s000000c", "s000002e"].every((file) => existsSync(join(STREAMS, `${file}.nsd`)));

const FORK = { start: 100, end: 176, channelHalfWidth: 3.5 }; // LANE_INNER and the fork's ends in make_frosted_fork.py
const SCALE = 400;
const BOX = 1; // BOX_UNITS / SCALE
const GAP_ONE_END = 119.2; // GAP_ONE in make_frosted_fork.py
const STAIRS = 138; // STAIRS in make_frosted_fork.py
const WATER_Z = -1.2; // WATER_Z in make_frosted_fork.py

const objects = parseObjects(readFileSync(join(LEVEL, "objects.json"), "utf8"));
const inFork = ({ at: [x, y] }: LevelObject) => y > FORK.start && y < FORK.end && Math.abs(x) > FORK.channelHalfWidth;
const laneOf = ({ at: [x] }: LevelObject) => Math.sign(x);
const forkSwitches = objects.filter((object) => object.switch !== undefined && inFork(object));
const outlinesOf = (number: number) => objects.filter((object) => object.outline === number);

// the .obj's triangles in blender's axes (its y up, -z along the route)
function mapTriangles(): Triangle[] {
  const text = readFileSync(join(LEVEL, "frosted_fork.obj"), "utf8");
  const vertices: Vec3[] = [];
  const triangles: Triangle[] = [];
  for (const line of text.split("\n")) {
    const [tag, ...rest] = line.trim().split(/\s+/);
    if (tag === "v") {
      const [x, y, z] = rest.map(Number);
      vertices.push([x, -z, y]);
    } else if (tag === "f") {
      const corners = rest.map((corner) => vertices[Number(corner.split("/")[0]) - 1]);
      for (let k = 1; k + 1 < corners.length; k++) {
        triangles.push([corners[0], corners[k], corners[k + 1]]);
      }
    }
  }
  return triangles;
}

// a player in each lane, never crossing, hits every switch short of its lane's first unopened bridge;
// the lanes whose bridges open in each round
function lanesOpenedByRound(): number[][] {
  const bridgeStart = (number: number) => Math.min(...outlinesOf(number).map((outline) => outline.at[1])) - BOX / 2;
  const unopened = new Set(forkSwitches.map((forkSwitch) => forkSwitch.switch!));
  const reach = (lane: number) =>
    Math.min(FORK.end, ...[...unopened].filter((n) => laneOf(outlinesOf(n)[0]) === lane).map(bridgeStart));
  const rounds: number[][] = [];
  for (;;) {
    const hit = forkSwitches.filter((s) => unopened.has(s.switch!) && s.at[1] < reach(laneOf(s)));
    if (hit.length === 0) return rounds;
    hit.forEach((s) => unopened.delete(s.switch!));
    rounds.push(hit.map((s) => -laneOf(s)));
  }
}

describe("frosted fork", () => {
  test.skipIf(!hasStreams)("builds with no warnings", () => {
    const levelsDir = mkdtempSync(join(tmpdir(), "frosted-fork-"));
    const lines: string[] = [];
    expect(buildLevel(LEVEL, { streamsDir: STREAMS, levelsDir, log: (line) => lines.push(line) })).toBe(true);
    expect(lines).toEqual([`wrote ${join(levelsDir, "6_frosted_fork")}`]);
  });

  test("each lane of the fork has three switches, one for each of the other lane's gaps", () => {
    expect(forkSwitches.filter((object) => laneOf(object) < 0)).toHaveLength(3);
    expect(forkSwitches.filter((object) => laneOf(object) > 0)).toHaveLength(3);
  });

  test("each fork switch fills in boxes only in the other lane of the fork", () => {
    expect(forkSwitches).not.toHaveLength(0);
    for (const forkSwitch of forkSwitches) {
      const outlines = outlinesOf(forkSwitch.switch!);
      expect(outlines).not.toHaveLength(0);
      outlines.forEach((outline) => {
        expect(inFork(outline)).toBe(true);
        expect(laneOf(outline)).toBe(-laneOf(forkSwitch));
      });
    }
  });

  test("nothing stands in the channel, and its shores are too far apart to jump between", () => {
    const channelEdges = mapTriangles()
      .flat()
      .filter(([, y, z]) => y > FORK.start + 1 && y < FORK.end - 1 && z > WATER_Z)
      .map(([x]) => Math.abs(x));
    expect(2 * Math.min(...channelEdges)).toBeGreaterThanOrEqual(6);
  });

  test("the first gap is bridged in iron to cross back over, the stairs and last gap in basic crates that break behind you", () => {
    const forkOutlines = objects.filter((object) => object.outline !== undefined && inFork(object));
    expect(forkOutlines).not.toHaveLength(0);
    forkOutlines.forEach((outline) => {
      expect(outline.box).toBe(outline.at[1] < GAP_ONE_END ? "iron" : "basic");
    });
  });

  test("a bridge's boxes are spaced apart along the route", () => {
    for (const number of forkSwitches.map((forkSwitch) => forkSwitch.switch!)) {
      const ys = [...new Set(outlinesOf(number).map((outline) => outline.at[1]))].sort((a, b) => a - b);
      ys.slice(1).forEach((y, k) => expect(y - ys[k] - BOX).toBeGreaterThanOrEqual(0.3));
    }
  });

  test("the lanes take turns, each opening the other's way once its own is open", () => {
    const rounds = lanesOpenedByRound();
    expect(rounds).toHaveLength(forkSwitches.length);
    rounds.forEach((lanes) => expect(lanes).toHaveLength(1));
    rounds.slice(1).forEach(([lane], k) => expect(lane).toBe(-rounds[k][0]));
  });

  test("the lanes' step up is too high to jump without its crates", () => {
    const floorAt = (y0: number, y1: number) =>
      Math.max(
        ...mapTriangles()
          .flat()
          .filter(([x, y]) => y >= y0 && y <= y1 && Math.abs(x) > 4.5 && Math.abs(x) < 7.5)
          .map(([, , z]) => z),
      );
    expect(floorAt(STAIRS + 1, STAIRS + 2) - floorAt(STAIRS - 2, STAIRS - 1)).toBeGreaterThanOrEqual(3);
  });

  test("no box is stuck in the ice or in another box", () => {
    expect([...overlappingBoxes(objects, SCALE, mapTriangles())]).toEqual([]);
  });
});
