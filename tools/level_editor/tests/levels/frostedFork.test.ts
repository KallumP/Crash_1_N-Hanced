import { existsSync, mkdtempSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { describe, expect, test } from "vitest";
import { buildLevel } from "../../builder/buildLevel";
import {
  cornersOffTheGrid,
  cutEdgesSharedWithWholeFaces,
  feetOverHoles,
  mapTriangles as mapAt,
  overlappingTops,
  topCornersPartwayAlongTops,
  topCornersPartwayAlongWalls,
  topsFacingDown,
  unitNormal,
  waterUnderFloors,
} from "./mapChecks";

const LEVEL = fileURLToPath(new URL("../../../../level_src/6_frosted_fork", import.meta.url));
const STREAMS = fileURLToPath(new URL("../../../../streams", import.meta.url));
const hasStreams = ["s0000009", "s000000c", "s000002e"].every((file) => existsSync(join(STREAMS, `${file}.nsd`)));

const FORK = { start: 100, end: 176 }; // the fork's ends in make_frosted_fork.py
const STAIRS = 138; // STAIRS in make_frosted_fork.py
const WATER_Z = -1.2; // WATER_Z in make_frosted_fork.py

const mapTriangles = (...objects: string[]) => mapAt(join(LEVEL, "frosted_fork.obj"), ...objects);

describe("frosted fork", () => {
  test.skipIf(!hasStreams)("builds with no warnings", () => {
    const levelsDir = mkdtempSync(join(tmpdir(), "frosted-fork-"));
    const lines: string[] = [];
    expect(buildLevel(LEVEL, { streamsDir: STREAMS, levelsDir, log: (line) => lines.push(line) })).toBe(true);
    expect(lines).toEqual([`wrote ${join(levelsDir, "6_frosted_fork")}`]);
  });

  test("nothing stands in the channel, and its shores are too far apart to jump between", () => {
    const channelEdges = mapTriangles()
      .flat()
      .filter(([, y, z]) => y > FORK.start + 1 && y < FORK.end - 1 && z > WATER_Z)
      .map(([x]) => Math.abs(x));
    expect(2 * Math.min(...channelEdges)).toBeGreaterThanOrEqual(6);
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

  test("the floes and icebergs have walls facing away from the camera too, seen from the far side in first person", () => {
    const FLOES = [[17.5, 33], [205, 219.5]]; // the frozen lake and the icebergs over the falls' pool
    const farWalls = mapTriangles().filter((corners) => {
      const [x, y] = [0, 1].map((axis) => corners.reduce((sum, corner) => sum + corner[axis], 0) / 3);
      const [, along, up] = unitNormal(corners);
      return Math.abs(x) < 3 && FLOES.some(([start, end]) => y > start && y < end) && Math.abs(up) < 0.5 && along > 0.01;
    });
    expect(farWalls).not.toEqual([]);
  });

  test("nothing reaches below the water, for the sort list to draw over it", () => {
    const lowest = Math.min(...mapTriangles().flat().map(([, , z]) => z));
    expect(lowest).toBeGreaterThanOrEqual(WATER_Z);
  });

  test("the water reaches no further than the banks' feet, with none hidden under them", () => {
    const BANK_FOOT_MOST = 11.1; // BANK_INNER and wave's amount in make_frosted_fork.py
    const water = mapTriangles().filter((corners) => corners.every(([, , z]) => z === WATER_Z));
    expect(Math.max(...water.flat().map(([x]) => Math.abs(x)))).toBeLessThanOrEqual(BANK_FOOT_MOST);
  });

  test("the start shore's edges bend gently, with no sawtooth", () => {
    const START = [5.1, 12]; // the start camp, past its ragged front (CAMP_BACK), before it narrows to the lake
    const edges = new Map<number, number[]>();
    mapTriangles()
      .flat()
      .filter(([, y, z]) => z === 0 && y >= START[0] && y <= START[1])
      .forEach(([x, y]) => edges.set(y, [...(edges.get(y) ?? []), x]));
    const ys = [...edges.keys()].sort((a, b) => a - b);
    for (const side of [Math.min, Math.max]) {
      const xs = ys.map((y) => side(...edges.get(y)!));
      xs.slice(1).forEach((x, k) => expect(Math.abs(x - xs[k])).toBeLessThanOrEqual(0.25));
    }
  });

  test("the start shore's front, jumped onto from the pillars, is ragged, not a straight cut", () => {
    const frontWalls = mapTriangles().filter((corners) => {
      const [, along, up] = unitNormal(corners);
      const [x, y] = [0, 1].map((axis) => corners.reduce((sum, corner) => sum + corner[axis], 0) / 3);
      return Math.abs(up) < 0.5 && along < -0.5 && Math.abs(x) < 5 && y > 3.5 && y < 6;
    });
    const tops = frontWalls.flat().filter(([, , z]) => z === 0);
    const ys = tops.map(([, y]) => y);
    expect(Math.max(...ys) - Math.min(...ys)).toBeGreaterThanOrEqual(0.5);
  });

  test("the start shore's front meets the rest of it corner to corner, with no cracks between", () => {
    const CAMP_BACK = 5.1; // CAMP_BACK in make_frosted_fork.py
    const cornersOn = (isSide: (y: number) => boolean) =>
      new Set(
        mapTriangles()
          .filter((corners) => corners.every(([, y, z]) => z === 0 && y > 3.5 && y < 7 && (y === CAMP_BACK || isSide(y))))
          .flat()
          .filter(([, y]) => y === CAMP_BACK)
          .map(([x]) => x.toFixed(4)),
      );
    expect([...cornersOn((y) => y < CAMP_BACK)].sort()).toEqual([...cornersOn((y) => y > CAMP_BACK)].sort());
  });

  // the builder cuts a face along the route only if it's longer than a piece:
  // a cut face beside an uncut one would leave a corner partway along the
  // uncut one's edge, and a crack along it
  test("no top face of the start shore is longer along the route than a piece", () => {
    const PIECE = 1.28; // MAP_PIECE (512 units) in metres
    const lengths = mapTriangles()
      .filter((corners) => corners.every(([, y, z]) => z === 0 && y > 3.5 && y < 12))
      .map((corners) => Math.max(...corners.map(([, y]) => y)) - Math.min(...corners.map(([, y]) => y)));
    expect(Math.max(...lengths)).toBeLessThanOrEqual(PIECE);
  });

  test("the inlet between the shore and the checkpoint plateau is open water, for lily pads", () => {
    const INLET = [64, 84]; // the shore's end and the plateau's start in make_frosted_fork.py
    const BANK_INNER = 10.5; // BANK_INNER in make_frosted_fork.py
    const WORN_DEPTH = 0.8; // how far a worn floor's end reaches past it, WORN_DEPTH in make_frosted_fork.py
    const [start, end] = [INLET[0] + WORN_DEPTH, INLET[1] - WORN_DEPTH];
    const aboveWater = mapTriangles().filter((corners) =>
      corners.every(([x, y, z]) => y > start && y < end && Math.abs(x) < BANK_INNER && z > WATER_Z),
    );
    expect(aboveWater).toEqual([]);
  });

  test("every floor's end over the water is ragged, not a straight cut", () => {
    // where floors end over the water in make_frosted_fork.py: the start shore,
    // the lake's far shore and its end, the checkpoint plateau, the fork's gaps,
    // the falls' top and the end shore
    const ENDS = [16, 34.5, 64, 84, 114, 119.2, 160, 165.2, 204, 221];
    const BANK_INNER = 10.5; // BANK_INNER in make_frosted_fork.py
    const straightCuts = ENDS.filter((end) =>
      mapTriangles().some((corners) => {
        const xs = corners.map(([x]) => x);
        const facesAlong = Math.abs(unitNormal(corners)[1]) > 0.9 && Math.abs(unitNormal(corners)[2]) < 0.1;
        const nearEnd = corners.every(([x, y]) => Math.abs(y - end) <= 1 && Math.abs(x) < BANK_INNER - 1);
        return facesAlong && nearEnd && Math.max(...xs) - Math.min(...xs) > 0.5;
      }),
    );
    expect(straightCuts).toEqual([]);
  });

  test("every flat top faces up, for the game's camera draws no face that faces down", () => {
    expect(topsFacingDown(mapTriangles())).toEqual([]);
  });

  test("no two top faces overlap, for faces folded over each other leave a hole beside them", () => {
    expect(overlappingTops(mapTriangles())).toEqual([]);
  });

  test("no top face's corner lies partway along another's edge, for the gap beside it shows as a crack", () => {
    expect(topCornersPartwayAlongTops(mapTriangles())).toEqual([]);
  });

  test("no edge the builder cuts is shared with a face it leaves whole, for the cut corner, snapped, opens a crack", () => {
    expect(cutEdgesSharedWithWholeFaces(mapTriangles("terrain", "scenery"))).toEqual([]);
  });

  test("no top face's corner lies partway along a wall's edge, for the slit beside it shows as a crack", () => {
    expect(topCornersPartwayAlongWalls(mapTriangles(), WATER_Z)).toEqual([]);
  });

  test("every corner is on the builder's grid, so building moves none and opens no gap between faces", () => {
    expect(cornersOffTheGrid(mapTriangles())).toEqual([]);
  });

  test("no water lies under a floor, where it could be drawn over it", () => {
    expect(waterUnderFloors(mapTriangles("terrain"), mapTriangles("pit_water"))).toEqual([]);
  });

  test("every rock stands on a floor or in the water, never floating over a hole", () => {
    expect(feetOverHoles(mapTriangles("terrain"), WATER_Z)).toEqual([]);
  });
});
