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
  rimsWithoutAWall,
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
const BANK_FOOT_LEAST = 10; // where the banks' feet come nearest the route, BANK_INNER less its wave in make_murky_swamp.py
const LOG = [194, 214]; // where the hollow log starts and ends, LOG in make_murky_swamp.py
// a spot on the island before the open water left for obstacles to cross, and one on the mound after it
const OPEN_WATER_NEAR_SHORE: Vec3 = [-0.5, 76, 0];
const OPEN_WATER_FAR_SHORE: Vec3 = [-1.5, 124, 0];
const OPEN_WATER = [82, 118]; // along the route, clear of both shores' worn edges
const ROUTE_HALF_WIDTH = 7;   // the dead stumps in the water either side stand further out
const LONGEST_JUMP = 2; // metres across, a jump Crash makes with room to spare
const HIGHEST_JUMP = 1; // metres up, likewise

const mapTriangles = (...objects: string[]) => mapAt(join(LEVEL, "murky_swamp.obj"), ...objects);

// where the level starts and ends, on its first island and its last: route() in make_murky_swamp.py
const START: Vec3 = [0, 1, 0];
const END: Vec3 = [0, 435, 0];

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

  test("the open water's near shore can be reached from the start in jumps Crash makes with room to spare", () => {
    const found = floors();
    const [start, shore] = [floorUnder(found, START), floorUnder(found, OPEN_WATER_NEAR_SHORE)];
    expect(start).toBeGreaterThanOrEqual(0);
    expect(shore).toBeGreaterThanOrEqual(0);
    expect(reachedInJumps(found, start).has(shore)).toBe(true);
  });

  test("the end can be reached from the open water's far shore in jumps Crash makes with room to spare", () => {
    const found = floors();
    const [shore, end] = [floorUnder(found, OPEN_WATER_FAR_SHORE), floorUnder(found, END)];
    expect(shore).toBeGreaterThanOrEqual(0);
    expect(end).toBeGreaterThanOrEqual(0);
    expect(reachedInJumps(found, shore).has(end)).toBe(true);
  });

  test("no floor stands in the open water left for obstacles to cross", () => {
    const inTheOpenWater = floors().flat().filter((corners) =>
      corners.every(([x, y]) => Math.abs(x) < ROUTE_HALF_WIDTH && y > OPEN_WATER[0] && y < OPEN_WATER[1]),
    );
    expect(inTheOpenWater.map(placeOf)).toEqual([]);
  });

  test("the hollow log's floor is 3 to 4.5 m wide and its roof 2.4 to 3.5 m above it, to walk and jump about in", () => {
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
    expect(Math.max(...roof.map(([, , z]) => z)) - floorZ).toBeGreaterThanOrEqual(2.4);
    expect(Math.max(...roof.map(([, , z]) => z)) - floorZ).toBeLessThanOrEqual(3.5);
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

  test("no face of the hollow log's funnel ends faces down far enough for the builder to leave it out, to be seen through", () => {
    const FUNNEL = 4; // LOG_FLARE_LENGTH in make_murky_swamp.py
    const FACING = 0.5; // FACING in builder/faces.ts: faces whose normal points further down than this aren't drawn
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

  test("every flat top faces up, for the builder keeps no face that faces down", () => {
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

  test("every top's edge over the water has a wall under it unless the builder would leave it out, for the sky shows behind it", () => {
    expect(rimsWithoutAWall(mapTriangles("terrain"), WATER_Z)).toEqual([]);
  });

  test("every corner is on the builder's grid, so building moves none and opens no gap between faces", () => {
    expect(cornersOffTheGrid(mapTriangles())).toEqual([]);
  });

  test("no water lies under a floor, where it could be drawn over it", () => {
    expect(waterUnderFloors(mapTriangles("terrain"), mapTriangles("pit_water"))).toEqual([]);
  });

  test("everything stands on a floor or in the water, never floating over a hole", () => {
    expect(feetOverHoles(mapTriangles("terrain"), WATER_Z)).toEqual([]);
  });
});
