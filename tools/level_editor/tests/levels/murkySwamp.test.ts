import { existsSync, mkdtempSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";
import { describe, expect, test } from "vitest";
import { buildLevel } from "../../builder/buildLevel";
import type { Vec3 } from "../../src/objects";
import type { Triangle } from "../../src/overlaps";
import {
  cornersOffTheGrid,
  cutEdgesSharedWithWholeFaces,
  feetOverHoles,
  isInside,
  mapTriangles as mapAt,
  overlappingTops,
  placeOf,
  rimEdgesWithoutAWall,
  topCornersPartwayAlongTops,
  topCornersPartwayAlongWalls,
  topsFacingDown,
  unitNormal,
  waterUnderFloors,
} from "./mapChecks";

const LEVEL = fileURLToPath(new URL("../../../../level_src/murky_swamp", import.meta.url));
const STREAMS = fileURLToPath(new URL("../../../../streams", import.meta.url));
const hasStreams = ["s0000009"].every((file) => existsSync(join(STREAMS, `${file}.nsd`)));

const WATER_Z = -1.2; // WATER_Z in make_murky_swamp.py
const LEVEL_END = 440.4; // LEVEL_END in make_murky_swamp.py
const BANK_FOOT_LEAST = 10; // where the banks' feet come nearest the route, BANK_INNER less its wave in make_murky_swamp.py
const LOG = [194, 214]; // where the hollow log starts and ends, LOG in make_murky_swamp.py
// the open waters left for obstacles to cross, each from and to where along the route, clear of its shores' worn edges
const OPEN_WATERS = [[82, 118], [276, 288], [313, 382], [412, 423]];
// where each row of the first mound's slopes starts and ends along the route: slope_start() in make_murky_swamp.py
const SLOPE_ROWS = [[125, 130], [131.2, 136.2], [137.4, 142.4]];
const SLIPPERY_SLOPE_ANGLE = 14;  // degrees, a slippery slope's by default (level_src/README.md)
const SLIPPERY_SLOPE_REACH = 0.8; // metres either side of its line it slides Crash on
const ROUTE_HALF_WIDTH = 7;   // the dead stumps in the water either side stand further out
const LONGEST_JUMP = 2; // metres across, a jump Crash makes with room to spare
const HIGHEST_JUMP = 1; // metres up, likewise

const mapTriangles = (...objects: string[]) => mapAt(join(LEVEL, "murky_swamp.obj"), ...objects);

// where the level starts and ends, on its first island and its last: route() in make_murky_swamp.py
const START: Vec3 = [0, 1, 0];
const END: Vec3 = [0, 435, 0];

// the stretches between the waters crossed on obstacles: a spot on each one's first floor and one on its last
const STRETCHES: { name: string; from: Vec3; to: Vec3 }[] = [
  { name: "from the start to the first open water", from: START, to: [-0.5, 76, 0] },
  { name: "from the first open water to the tussock after the hollow log", from: [-1.5, 124, 0], to: [-1, 227.2, 0.3] },
  { name: "across the high mound", from: [0, 388, 0], to: [0, 408, 2.5] },
  { name: "across the end island", from: [0, 427, 0], to: END },
];

const key = (point: Vec3) => point.join();

// the floors Crash can stand on between the banks, each a run of tops sharing corners
function floors(): Triangle[][] {
  const tops = mapTriangles("terrain").filter(
    (corners) => unitNormal(corners)[2] > 0.7 && corners.every(([x, , z]) => Math.abs(x) < BANK_FOOT_LEAST && z > WATER_Z),
  );
  const parent = tops.map((_, k) => k);
  const root = (k: number): number => (parent[k] === k ? k : (parent[k] = root(parent[k])));
  const topWithCorner = new Map<string, number>();
  tops.forEach((corners, k) =>
    corners.forEach((corner) => {
      const other = topWithCorner.get(key(corner));
      if (other === undefined) topWithCorner.set(key(corner), k);
      else parent[root(k)] = root(other);
    }),
  );
  const groups = new Map<number, Triangle[]>();
  tops.forEach((corners, k) => groups.set(root(k), [...(groups.get(root(k)) ?? []), corners]));
  return [...groups.values()];
}

// a floor's outline: the edges of its tops that no other top of it shares
function outline(floor: Triangle[]): [Vec3, Vec3][] {
  const edges = new Map<string, [Vec3, Vec3][]>();
  for (const corners of floor) {
    corners.forEach((corner, k) => {
      const edge: [Vec3, Vec3] = [corner, corners[(k + 1) % 3]];
      const name = edge.map(key).sort().join("|");
      edges.set(name, [...(edges.get(name) ?? []), edge]);
    });
  }
  return [...edges.values()].filter((shared) => shared.length === 1).map(([edge]) => edge);
}

// the point of an edge nearest a point, seen from above
function nearestOn([a, b]: [Vec3, Vec3], [px, py]: Vec3): Vec3 {
  const [dx, dy] = [b[0] - a[0], b[1] - a[1]];
  const t = Math.max(0, Math.min(1, ((px - a[0]) * dx + (py - a[1]) * dy) / (dx * dx + dy * dy || 1)));
  return [a[0] + dx * t, a[1] + dy * t, a[2] + (b[2] - a[2]) * t];
}

// whether Crash can jump from one floor's outline to another's: near enough
// across somewhere, and no higher there than he jumps
function canJump(from: [Vec3, Vec3][], to: [Vec3, Vec3][]): boolean {
  return from.some(([corner]) =>
    to.some((edge) => {
      const landing = nearestOn(edge, corner);
      return Math.hypot(landing[0] - corner[0], landing[1] - corner[1]) <= LONGEST_JUMP && landing[2] - corner[2] <= HIGHEST_JUMP;
    }),
  );
}

const floorUnder = (floorsFound: Triangle[][], [x, y]: Vec3) =>
  floorsFound.findIndex((floor) => floor.some((corners) => isInside(x, y, corners)));

// the floors Crash can get to from one of them, jumping from floor to floor
function reachedInJumps(floorsFound: Triangle[][], start: number): Set<number> {
  const outlines = floorsFound.map(outline);
  const reached = new Set([start]);
  const next = [start];
  while (next.length > 0) {
    const from = next.pop()!;
    outlines.forEach((to, k) => {
      if (!reached.has(k) && canJump(outlines[from], to)) {
        reached.add(k);
        next.push(k);
      }
    });
  }
  return reached;
}

describe("murky swamp", () => {
  test.skipIf(!hasStreams)("builds with no warnings", () => {
    const levelsDir = mkdtempSync(join(tmpdir(), "murky-swamp-"));
    const lines: string[] = [];
    expect(buildLevel(LEVEL, { streamsDir: STREAMS, levelsDir, log: (line) => lines.push(line) })).toBe(true);
    expect(lines).toEqual([`wrote ${join(levelsDir, "murky_swamp")}`]);
  });

  test("its floors run at least 420 m along the route", () => {
    const along = floors().flat(2).map(([, y]) => y);
    expect(Math.max(...along) - Math.min(...along)).toBeGreaterThanOrEqual(420);
  });

  test.each(STRETCHES)("the stretch $name can be crossed in jumps Crash makes with room to spare", ({ from, to }) => {
    const found = floors();
    const [first, last] = [floorUnder(found, from), floorUnder(found, to)];
    expect(first).toBeGreaterThanOrEqual(0);
    expect(last).toBeGreaterThanOrEqual(0);
    expect(reachedInJumps(found, first).has(last)).toBe(true);
  });

  test("no floor stands in the open waters left for obstacles to cross", () => {
    const isInOpenWater = ([x, y]: Vec3) => Math.abs(x) < ROUTE_HALF_WIDTH && OPEN_WATERS.some(([from, to]) => y > from && y < to);
    const inOpenWater = floors().flat().filter((corners) => corners.every(isInOpenWater));
    expect(inOpenWater.map(placeOf)).toEqual([]);
  });

  test.each(SLOPE_ROWS)("the first mound's slopes from %d to %d m along are as steep as a slippery slope is by default, and no wider than one reaches", (from, to) => {
    const onASlope = floors().flat().filter((corners) => corners.every(([x, y]) => Math.abs(x) < ROUTE_HALF_WIDTH && y >= from && y <= to));
    const steepness = onASlope.map((corners) => (Math.acos(unitNormal(corners)[2]) * 180) / Math.PI);
    // each face is half of its slope across
    const widths = onASlope.map((corners) => Math.max(...corners.map(([x]) => x)) - Math.min(...corners.map(([x]) => x)));
    expect(onASlope.length).toBeGreaterThan(0);
    expect(Math.min(...steepness)).toBeGreaterThan(SLIPPERY_SLOPE_ANGLE - 1);
    expect(Math.max(...steepness)).toBeLessThan(SLIPPERY_SLOPE_ANGLE + 1);
    expect(Math.max(...widths)).toBeLessThanOrEqual(SLIPPERY_SLOPE_REACH + 0.1);
  });

  test("the hollow log's floor is 3 to 4.5 m wide and its roof 3.5 to 4.5 m above it, to walk and jump about in", () => {
    const middle = (LOG[0] + LOG[1]) / 2;
    const inTheLog = mapTriangles("terrain").filter((corners) =>
      corners.every(([x, y]) => Math.abs(x) < 3 && y >= middle - 1 && y <= middle + 1),
    );
    const floor = inTheLog.filter((corners) => corners.every(([, , z]) => z === corners[0][2]) && unitNormal(corners)[2] > 0.99);
    const floorZ = Math.min(...floor.map(([[, , z]]) => z));
    const floorXs = floor.filter(([[, , z]]) => z === floorZ).flat().map(([x]) => x);
    const roof = inTheLog.filter((corners) => unitNormal(corners)[2] < -0.1).flat();
    expect(Math.max(...floorXs) - Math.min(...floorXs)).toBeGreaterThanOrEqual(3);
    expect(Math.max(...floorXs) - Math.min(...floorXs)).toBeLessThanOrEqual(4.5);
    expect(Math.max(...roof.map(([, , z]) => z)) - floorZ).toBeGreaterThanOrEqual(3.5);
    expect(Math.max(...roof.map(([, , z]) => z)) - floorZ).toBeLessThanOrEqual(4.5);
  });

  test("the hollow log is closed over its floor's middle", () => {
    const middle = (LOG[0] + LOG[1]) / 2;
    const overhead = mapTriangles("terrain").filter((corners) => unitNormal(corners)[2] < -0.5 && corners.every(([, , z]) => z > 2) && isInside(0, middle, corners));
    expect(overhead.length).toBeGreaterThan(0);
  });

  test("the hollow log's funnel ends are open over the top, for the camera to see in", () => {
    const overFloorAt = (y: number) =>
      mapTriangles("terrain").filter((corners) => corners.every(([, , z]) => z > 3) && isInside(0, y, corners));
    expect(overFloorAt(LOG[0] + 1)).toEqual([]);
    expect(overFloorAt(LOG[1] - 1)).toEqual([]);
  });

  test("no face of the hollow log's funnel ends faces down far enough for the game's camera not to draw it, to be seen through", () => {
    const FUNNEL = 4; // LOG_FLARE_LENGTH in make_murky_swamp.py
    const FACING = 0.5; // FACING in builder/faces.ts: the game's camera draws no face whose normal points further down than this
    const inAFunnel = ([, y]: Vec3) => (y >= LOG[0] && y <= LOG[0] + FUNNEL) || (y >= LOG[1] - FUNNEL && y <= LOG[1]);
    const overhead = ([, , z]: Vec3) => z > 1.5; // over the floor, not the bark's underside on the water
    const hidden = mapTriangles("terrain").filter(
      (corners) => corners.every(inAFunnel) && corners.every(overhead) && unitNormal(corners)[2] < -FACING,
    );
    expect(hidden.map(placeOf)).toEqual([]);
  });

  test("the hollow log's ends flare out like a funnel, its mouths at least 1.3 times as wide as its middle", () => {
    const widthAt = (at: number) => {
      const xs = mapTriangles("terrain").flat().filter(([x, y]) => y === at && Math.abs(x) < 6).map(([x]) => x);
      return Math.max(...xs) - Math.min(...xs);
    };
    const middle = widthAt((LOG[0] + LOG[1]) / 2);
    expect(widthAt(LOG[0]) / middle).toBeGreaterThanOrEqual(1.3);
    expect(widthAt(LOG[1]) / middle).toBeGreaterThanOrEqual(1.3);
  });

  test("nothing reaches below the water, for the sort list to draw over it", () => {
    expect(Math.min(...mapTriangles().flat().map(([, , z]) => z))).toBeGreaterThanOrEqual(WATER_Z);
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

  test("every top's edge over the water has a wall under it, its far side seen in first and third person", () => {
    const isOnTheEndWall = ([, y]: Vec3) => y === LEVEL_END;
    const open = rimEdgesWithoutAWall(mapTriangles("terrain"), WATER_Z).filter((edge) => !edge.every(isOnTheEndWall));
    expect(open).toEqual([]);
  });

  test("every corner is on the builder's grid, so building moves none and opens no gap between faces", () => {
    expect(cornersOffTheGrid(mapTriangles())).toEqual([]);
  });

  test("the water reaches the end wall, for the sky shows between them", () => {
    const furthest = Math.max(...mapTriangles("pit_water").flat().map(([, y]) => y));
    expect(furthest).toBe(LEVEL_END);
  });

  test("no water lies under a floor, where it could be drawn over it", () => {
    expect(waterUnderFloors(mapTriangles("terrain"), mapTriangles("pit_water"))).toEqual([]);
  });

  test("everything stands on a floor or in the water, never floating over a hole", () => {
    expect(feetOverHoles(mapTriangles("terrain"), WATER_Z)).toEqual([]);
  });
});
