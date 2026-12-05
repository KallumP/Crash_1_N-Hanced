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
const [LEFT, RIGHT] = [-1, 1];

const objects = parseObjects(readFileSync(join(LEVEL, "objects.json"), "utf8"));
const inFork = ({ at: [x, y] }: LevelObject) => y > FORK.start && y < FORK.end && Math.abs(x) > FORK.channelHalfWidth;
const laneOf = ({ at: [x] }: LevelObject) => Math.sign(x);
const forkSwitches = objects.filter((object) => object.switch !== undefined && inFork(object));
const outlinesOf = (number: number) => objects.filter((object) => object.outline === number);

// the .obj's triangles in blender's axes (its y up, -z along the route), all
// of them or only the named object's
function mapTriangles(object?: string): Triangle[] {
  const text = readFileSync(join(LEVEL, "frosted_fork.obj"), "utf8");
  const vertices: Vec3[] = [];
  const triangles: Triangle[] = [];
  let current = "";
  for (const line of text.split("\n")) {
    const [tag, ...rest] = line.trim().split(/\s+/);
    if (tag === "v") {
      const [x, y, z] = rest.map(Number);
      vertices.push([x, -z, y]);
    } else if (tag === "o") {
      current = rest[0];
    } else if (tag === "f" && (object === undefined || current === object)) {
      const corners = rest.map((corner) => vertices[Number(corner.split("/")[0]) - 1]);
      for (let k = 1; k + 1 < corners.length; k++) {
        triangles.push([corners[0], corners[k], corners[k + 1]]);
      }
    }
  }
  return triangles;
}

const bridgeStart = (number: number) => Math.min(...outlinesOf(number).map((outline) => outline.at[1])) - BOX / 2;
const stageOf = (number: number) => [GAP_ONE_END, STAIRS, FORK.end].findIndex((end) => bridgeStart(number) < end);

// a player in each lane, never crossing, hits every switch short of its lane's first unopened bridge,
// round after round: the round each switch is hit in
function roundsSwitchesAreHit(): Map<number, number> {
  const unopened = new Set(forkSwitches.map((forkSwitch) => forkSwitch.switch!));
  const reach = (lane: number) =>
    Math.min(FORK.end, ...[...unopened].filter((n) => laneOf(outlinesOf(n)[0]) === lane).map(bridgeStart));
  const rounds = new Map<number, number>();
  for (let round = 0; ; round++) {
    const hit = forkSwitches.filter((s) => unopened.has(s.switch!) && s.at[1] < reach(laneOf(s)));
    if (hit.length === 0) return rounds;
    hit.forEach((s) => {
      unopened.delete(s.switch!);
      rounds.set(s.switch!, round);
    });
  }
}

// a triangle's unit normal, out of its front (anticlockwise seen from above)
function unitNormal([a, b, c]: Triangle): Vec3 {
  const [u, v] = [b.map((value, k) => value - a[k]), c.map((value, k) => value - a[k])];
  const n: Vec3 = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]];
  const length = Math.hypot(...n);
  return [n[0] / length, n[1] / length, n[2] / length];
}

// whether a point is inside a triangle seen from above
function isInside(px: number, py: number, [a, b, c]: Triangle): boolean {
  const side = (p: Vec3, q: Vec3) => (q[0] - p[0]) * (py - p[1]) - (q[1] - p[1]) * (px - p[0]);
  const [ab, bc, ca] = [side(a, b), side(b, c), side(c, a)];
  return (ab >= 0 && bc >= 0 && ca >= 0) || (ab <= 0 && bc <= 0 && ca <= 0);
}

// the map's flat tops: faces facing up, every corner at the same height
const flatTops = () =>
  mapTriangles().filter((corners) => corners.every(([, , z]) => z === corners[0][2]) && unitNormal(corners)[2] > 0.99);

// whether two triangles at the same height share some of their inside seen
// from above, not just an edge or a corner: no edge of either separates them
function overlap(first: Triangle, second: Triangle): boolean {
  const separates = ([a, b]: Vec3[]) => {
    const across = [b[1] - a[1], a[0] - b[0]];
    const along = (corners: Triangle) => corners.map(([x, y]) => x * across[0] + y * across[1]);
    const [p, q] = [along(first), along(second)];
    const gap = 1e-6 * Math.hypot(across[0], across[1]);
    return Math.max(...p) <= Math.min(...q) + gap || Math.max(...q) <= Math.min(...p) + gap;
  };
  const edges = [first, second].flatMap((corners) => corners.map((corner, k) => [corner, corners[(k + 1) % 3]]));
  return first[0][2] === second[0][2] && !edges.some(separates);
}

// the flat tops near each other, in 2 m squares seen from above
function topsBySquare(): Map<string, Triangle[]> {
  const squares = new Map<string, Triangle[]>();
  for (const top of flatTops()) {
    const [xs, ys] = [0, 1].map((axis) => top.map((corner) => Math.floor(corner[axis] / 2)));
    for (let x = Math.min(...xs); x <= Math.max(...xs); x++) {
      for (let y = Math.min(...ys); y <= Math.max(...ys); y++) {
        squares.set(`${x},${y}`, [...(squares.get(`${x},${y}`) ?? []), top]);
      }
    }
  }
  return squares;
}

// whether a corner lies on an edge of a triangle at its height, partway along
// it rather than at either end, seen from above
function partwayAlongAnEdge(corner: Vec3, triangle: Triangle): boolean {
  const near = 1e-4;
  return triangle.some((a, k) => {
    const b = triangle[(k + 1) % 3];
    const [dx, dy] = [b[0] - a[0], b[1] - a[1]];
    const length = Math.hypot(dx, dy);
    const along = ((corner[0] - a[0]) * dx + (corner[1] - a[1]) * dy) / length;
    const off = Math.abs((corner[0] - a[0]) * dy - (corner[1] - a[1]) * dx) / length;
    return corner[2] === a[2] && off < near && along > near && along < length - near;
  });
}

// the builder cuts a face with its own uvs where the route crosses a multiple of
// a piece, but only if it reaches further along the route than a piece
const PIECE = 512 / SCALE;
const isCut = (corners: Triangle) => Math.max(...corners.map(([, y]) => y)) - Math.min(...corners.map(([, y]) => y)) > PIECE;
const crossesAPieceEnd = ([a, b]: Vec3[]) => Math.floor(a[1] / PIECE) !== Math.floor(b[1] / PIECE);

// whether a point lies on a segment partway along it, not at either end
function partwayAlong(point: Vec3, [a, b]: Vec3[]): boolean {
  const near = 1e-4;
  const along = b.map((value, k) => value - a[k]);
  const length = Math.hypot(...along);
  const t = point.reduce((sum, value, k) => sum + (value - a[k]) * along[k], 0) / length;
  const closest = a.map((value, k) => value + (along[k] * t) / length);
  return t > near && t < length - near && Math.hypot(...point.map((value, k) => value - closest[k])) < near;
}

const isUpright = (corners: Triangle) => Math.abs(unitNormal(corners)[2]) < 0.01;

const placeOf = (corners: Triangle) => corners.map(([x, y]) => `(${x.toFixed(2)}, ${y.toFixed(2)})`).join(" ");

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

  test("the lead swaps sides each stage: right over the first gap, left up the stairs, right over the last gap", () => {
    const rounds = roundsSwitchesAreHit();
    expect(rounds.size).toBe(forkSwitches.length);
    [RIGHT, LEFT, RIGHT].forEach((leader, stage) => {
      const [first, second] = [...rounds]
        .filter(([number]) => stageOf(number) === stage)
        .sort(([, a], [, b]) => a - b);
      expect(laneOf(outlinesOf(first[0])[0])).toBe(leader);
      expect(laneOf(outlinesOf(second[0])[0])).toBe(-leader);
      expect(second[1]).toBeGreaterThan(first[1]);
    });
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

  test("the lanes' stairs are one crate tall, the step a 2 m jump from its top", () => {
    const stairs = objects.filter((object) => object.outline !== undefined && inFork(object) && stageOf(object.outline) === 1);
    const STEP_TOP = 4.5; // FORK_HIGH in make_frosted_fork.py
    expect(stairs.length).toBeGreaterThan(0);
    expect(stairs.map((crate) => crate.stack)).toEqual(stairs.map(() => 1));
    expect(stairs.map((crate) => STEP_TOP - (crate.at[2] + BOX))).toEqual(stairs.map(() => 2));
  });

  test("the floes and icebergs have no walls facing away from the camera, to be drawn over their tops", () => {
    const FLOES = [[17.5, 33], [205, 219.5]]; // the frozen lake and the icebergs over the falls' pool
    const farWalls = mapTriangles().filter((corners) => {
      const [x, y] = [0, 1].map((axis) => corners.reduce((sum, corner) => sum + corner[axis], 0) / 3);
      const [, along, up] = unitNormal(corners);
      return Math.abs(x) < 3 && FLOES.some(([start, end]) => y > start && y < end) && Math.abs(up) < 0.5 && along > 0.01;
    });
    expect(farWalls).toEqual([]);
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

  test("the players start on a pillar each, with a gap between them and a jump to the shore", () => {
    const BESIDE = 2; // COOP_BESIDE_DISTANCE in src/pc/coop.h: where player two starts, right of player one
    const [x, y] = objects.find((object) => object.kind === "spawn")!.at;
    const tops = mapTriangles().filter((corners) => corners.every(([, , z]) => z === 0));
    const standsOn = (px: number, py: number) => tops.some((corners) => isInside(px, py, corners));
    expect(standsOn(x, y)).toBe(true);
    expect(standsOn(x + BESIDE, y)).toBe(true);
    expect(standsOn(x + BESIDE / 2, y)).toBe(false);
    expect(standsOn(x, y + 1.5)).toBe(false);
    expect(standsOn(x, y + 3)).toBe(true);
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

  test("every flat top faces up, for the builder keeps no face that faces down", () => {
    const facingDown = mapTriangles().filter(
      (corners) => corners.every(([, , z]) => z === corners[0][2]) && unitNormal(corners)[2] < 0,
    );
    expect(facingDown).toEqual([]);
  });

  test("no two top faces overlap, for faces folded over each other leave a hole beside them", () => {
    const overlapping = new Set<string>();
    for (const tops of topsBySquare().values()) {
      tops.forEach((top, k) => {
        tops.slice(k + 1).filter((other) => overlap(top, other)).forEach(() => overlapping.add(placeOf(top)));
      });
    }
    expect([...overlapping]).toEqual([]);
  });

  test("no top face's corner lies partway along another's edge, for the gap beside it shows as a crack", () => {
    const partway = new Set<string>();
    for (const tops of topsBySquare().values()) {
      for (const top of tops) {
        top.filter((corner) => tops.some((other) => partwayAlongAnEdge(corner, other)))
          .forEach(([x, y]) => partway.add(`(${x.toFixed(2)}, ${y.toFixed(2)})`));
      }
    }
    expect([...partway]).toEqual([]);
  });

  test("no edge the builder cuts is shared with a face it leaves whole, for the cut corner, snapped, opens a crack", () => {
    const facesOfEdge = new Map<string, Triangle[]>();
    // the water has no uvs of its own, so the builder cuts all of it alike
    for (const triangle of [...mapTriangles("terrain"), ...mapTriangles("scenery")]) {
      triangle.forEach((corner, k) => {
        const edge = [corner, triangle[(k + 1) % 3]].map((point) => point.join()).sort().join("|");
        facesOfEdge.set(edge, [...(facesOfEdge.get(edge) ?? []), triangle]);
      });
    }
    const mixed = [...facesOfEdge.entries()].filter(([edge, faces]) => {
      const ends = edge.split("|").map((point) => point.split(",").map(Number) as Vec3);
      return crossesAPieceEnd(ends) && new Set(faces.map(isCut)).size > 1;
    });
    expect(mixed.map(([edge]) => edge)).toEqual([]);
  });

  test("no top face's corner lies partway along a wall's edge, for the slit beside it shows as a crack", () => {
    const walls = mapTriangles().filter(isUpright);
    const partway = new Set<string>();
    for (const corner of flatTops().flat().filter(([, , z]) => z > WATER_Z)) {
      const onAWall = walls.some((wall) =>
        wall.some((end, k) => Math.abs(end[1] - corner[1]) < 3 && partwayAlong(corner, [end, wall[(k + 1) % 3]])),
      );
      if (onAWall) partway.add(`(${corner[0].toFixed(2)}, ${corner[1].toFixed(2)}, ${corner[2]})`);
    }
    expect([...partway]).toEqual([]);
  });

  test("every corner is on the builder's grid, so building moves none and opens no gap between faces", () => {
    const GRID = 8 / SCALE; // the builder snaps corners to multiples of 8 units from the map's lowest
    const corners = mapTriangles().flat();
    const lowest = [0, 1, 2].map((axis) => Math.min(...corners.map((corner) => corner[axis])));
    const offGrid = corners.filter((corner) =>
      corner.some((value, axis) => {
        const steps = (value - lowest[axis]) / GRID;
        return Math.abs(steps - Math.round(steps)) > 1e-3;
      }),
    );
    expect(offGrid.length).toBe(0);
  });

  test("no water lies under a floor, where it could be drawn over it", () => {
    const tops = mapTriangles("terrain").filter((corners) => unitNormal(corners)[2] > 0.01);
    const square = ([x, y]: number[]) => `${Math.floor(x)},${Math.floor(y)}`;
    const topsNear = new Map<string, Triangle[]>();
    for (const top of tops) {
      const [xs, ys] = [0, 1].map((axis) => top.map((corner) => Math.floor(corner[axis])));
      for (let x = Math.min(...xs); x <= Math.max(...xs); x++) {
        for (let y = Math.min(...ys); y <= Math.max(...ys); y++) {
          topsNear.set(`${x},${y}`, [...(topsNear.get(`${x},${y}`) ?? []), top]);
        }
      }
    }
    const underAFloor = mapTriangles("pit_water").filter((water) => {
      const [x, y] = [0, 1].map((axis) => water.reduce((sum, corner) => sum + corner[axis], 0) / 3);
      return (topsNear.get(square([x, y])) ?? []).some((top) => isInside(x, y, top));
    });
    expect(underAFloor.map(placeOf)).toEqual([]);
  });

  test("every rock stands on a floor or in the water, never floating over a hole", () => {
    const floorsAt = (x: number, y: number, foot: number) =>
      mapTriangles("terrain").some((top) =>
        unitNormal(top)[2] > 0.01 && top[0][2] >= foot && top[0][2] <= foot + 1.5 && isInside(x, y, top));
    const feet = mapTriangles("terrain").filter(isUpright).flatMap((side) => {
      const foot = Math.min(...side.map(([, , z]) => z));
      const bottom = side.filter(([, , z]) => z === foot);
      return bottom.length === 2 ? [[(bottom[0][0] + bottom[1][0]) / 2, (bottom[0][1] + bottom[1][1]) / 2, foot]] : [];
    });
    const floating = feet.filter(([x, y, foot]) => foot > WATER_Z && !floorsAt(x, y, foot));
    expect(floating.map(([x, y, z]) => `(${x.toFixed(2)}, ${y.toFixed(2)}, ${z})`)).toEqual([]);
  });

  test("no box is stuck in the ice or in another box", () => {
    expect([...overlappingBoxes(objects, SCALE, mapTriangles())]).toEqual([]);
  });
});
