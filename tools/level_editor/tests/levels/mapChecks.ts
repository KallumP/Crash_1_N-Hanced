// checks for a level map made by a generator script, each giving the places it
// fails, none when the map passes: what the builder and the sort list need of a map
// to build and draw it without holes, cracks or specks
import { readFileSync } from "node:fs";
import type { Vec3 } from "../../src/objects";
import type { Triangle } from "../../src/overlaps";

const SCALE = 400;

// an .obj's triangles in blender's axes (its y up, -z along the route), all of
// them or only those of the named objects
export function mapTriangles(objPath: string, ...objects: string[]): Triangle[] {
  const vertices: Vec3[] = [];
  const triangles: Triangle[] = [];
  let current = "";
  for (const line of readFileSync(objPath, "utf8").split("\n")) {
    const [tag, ...rest] = line.trim().split(/\s+/);
    if (tag === "v") {
      const [x, y, z] = rest.map(Number);
      vertices.push([x, -z, y]);
    } else if (tag === "o") {
      current = rest[0];
    } else if (tag === "f" && (objects.length === 0 || objects.includes(current))) {
      const corners = rest.map((corner) => vertices[Number(corner.split("/")[0]) - 1]);
      for (let k = 1; k + 1 < corners.length; k++) {
        triangles.push([corners[0], corners[k], corners[k + 1]]);
      }
    }
  }
  return triangles;
}

// a triangle's unit normal, out of its front (anticlockwise seen from above)
export function unitNormal([a, b, c]: Triangle): Vec3 {
  const [u, v] = [b.map((value, k) => value - a[k]), c.map((value, k) => value - a[k])];
  const n: Vec3 = [u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]];
  const length = Math.hypot(...n);
  return [n[0] / length, n[1] / length, n[2] / length];
}

// whether a point is inside a triangle seen from above
export function isInside(px: number, py: number, [a, b, c]: Triangle): boolean {
  const side = (p: Vec3, q: Vec3) => (q[0] - p[0]) * (py - p[1]) - (q[1] - p[1]) * (px - p[0]);
  const [ab, bc, ca] = [side(a, b), side(b, c), side(c, a)];
  return (ab >= 0 && bc >= 0 && ca >= 0) || (ab <= 0 && bc <= 0 && ca <= 0);
}

export const isUpright = (corners: Triangle) => Math.abs(unitNormal(corners)[2]) < 0.01;

export const placeOf = (corners: Triangle) => corners.map(([x, y]) => `(${x.toFixed(2)}, ${y.toFixed(2)})`).join(" ");

const pointPlace = ([x, y]: Vec3) => `(${x.toFixed(2)}, ${y.toFixed(2)})`;

// the flat tops: faces facing up, every corner at the same height
const flatTops = (triangles: Triangle[]) =>
  triangles.filter((corners) => corners.every(([, , z]) => z === corners[0][2]) && unitNormal(corners)[2] > 0.99);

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

// triangles near each other, in squares of size metres seen from above
function bySquare(triangles: Triangle[], size: number): Map<string, Triangle[]> {
  const squares = new Map<string, Triangle[]>();
  for (const triangle of triangles) {
    const [xs, ys] = [0, 1].map((axis) => triangle.map((corner) => Math.floor(corner[axis] / size)));
    for (let x = Math.min(...xs); x <= Math.max(...xs); x++) {
      for (let y = Math.min(...ys); y <= Math.max(...ys); y++) {
        squares.set(`${x},${y}`, [...(squares.get(`${x},${y}`) ?? []), triangle]);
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

// whether a point lies on a segment partway along it, not at either end
function partwayAlong(point: Vec3, [a, b]: Vec3[]): boolean {
  const near = 1e-4;
  const along = b.map((value, k) => value - a[k]);
  const length = Math.hypot(...along);
  const t = point.reduce((sum, value, k) => sum + (value - a[k]) * along[k], 0) / length;
  const closest = a.map((value, k) => value + (along[k] * t) / length);
  return t > near && t < length - near && Math.hypot(...point.map((value, k) => value - closest[k])) < near;
}

// the game's own camera draws no face that faces down
export const topsFacingDown = (triangles: Triangle[]) =>
  triangles
    .filter((corners) => corners.every(([, , z]) => z === corners[0][2]) && unitNormal(corners)[2] < 0)
    .map(placeOf);

// faces folded over each other leave a hole beside them
export function overlappingTops(triangles: Triangle[]): string[] {
  const overlapping = new Set<string>();
  for (const tops of bySquare(flatTops(triangles), 2).values()) {
    tops.forEach((top, k) => {
      tops.slice(k + 1).filter((other) => overlap(top, other)).forEach(() => overlapping.add(placeOf(top)));
    });
  }
  return [...overlapping];
}

// a top's corner partway along another top's edge leaves a gap beside it, a crack
export function topCornersPartwayAlongTops(triangles: Triangle[]): string[] {
  const partway = new Set<string>();
  for (const tops of bySquare(flatTops(triangles), 2).values()) {
    for (const top of tops) {
      top.filter((corner) => tops.some((other) => partwayAlongAnEdge(corner, other))).forEach((corner) => partway.add(pointPlace(corner)));
    }
  }
  return [...partway];
}

// the builder cuts a face with its own uvs where the route crosses a multiple of
// a piece, but only if it reaches further along the route than a piece; the
// corner it cuts, snapped, opens a crack beside a face it leaves whole
const PIECE = 512 / SCALE;
const isCut = (corners: Triangle) => Math.max(...corners.map(([, y]) => y)) - Math.min(...corners.map(([, y]) => y)) > PIECE;
const crossesAPieceEnd = ([a, b]: Vec3[]) => Math.floor(a[1] / PIECE) !== Math.floor(b[1] / PIECE);

// triangles are those with uvs of their own: water has none, so the builder cuts all of it alike
export function cutEdgesSharedWithWholeFaces(triangles: Triangle[]): string[] {
  const facesOfEdge = new Map<string, Triangle[]>();
  for (const triangle of triangles) {
    triangle.forEach((corner, k) => {
      const edge = [corner, triangle[(k + 1) % 3]].map((point) => point.join()).sort().join("|");
      facesOfEdge.set(edge, [...(facesOfEdge.get(edge) ?? []), triangle]);
    });
  }
  return [...facesOfEdge.entries()]
    .filter(([edge, faces]) => {
      const ends = edge.split("|").map((point) => point.split(",").map(Number) as Vec3);
      return crossesAPieceEnd(ends) && new Set(faces.map(isCut)).size > 1;
    })
    .map(([edge]) => edge);
}

// a top's corner partway along a wall's edge leaves a slit beside it, a crack
export function topCornersPartwayAlongWalls(triangles: Triangle[], waterZ: number): string[] {
  const walls = triangles.filter(isUpright);
  const partway = new Set<string>();
  for (const corner of flatTops(triangles).flat().filter(([, , z]) => z > waterZ)) {
    const onAWall = walls.some((wall) =>
      wall.some((end, k) => Math.abs(end[1] - corner[1]) < 3 && partwayAlong(corner, [end, wall[(k + 1) % 3]])),
    );
    if (onAWall) partway.add(`(${corner[0].toFixed(2)}, ${corner[1].toFixed(2)}, ${corner[2]})`);
  }
  return [...partway];
}

// the game's camera draws no wall facing further away from it, along the route, than this (FACING in builder/faces.ts)
const FACING_AWAY = 0.5;

const cornerName = (corner: Vec3) => corner.join();
const edgeName = (a: Vec3, b: Vec3) => [a, b].map(cornerName).sort().join("|");

// how far the outside of a top's edge faces along the route, the top's corners going anticlockwise seen from above
const facesAlongTheRoute = ([a, b]: Vec3[]) => -(b[0] - a[0]) / Math.hypot(b[0] - a[0], b[1] - a[1]);

// a top's edge over the water with nothing beside it needs a wall under it,
// unless it faces too far away for the camera to draw one: off to the side of
// the route the camera sees round to it, and with no wall there, through to the sky
export function rimsWithoutAWall(triangles: Triangle[], waterZ: number): string[] {
  return rimEdgesWithoutAWall(triangles, waterZ)
    .filter((edge) => facesAlongTheRoute(edge) <= FACING_AWAY)
    .map(([a, b]) => `${pointPlace(a)} to ${pointPlace(b)} at ${a[2]}`);
}

// the edges of tops over the water with nothing beside them and no wall under them, whichever way they face
export function rimEdgesWithoutAWall(triangles: Triangle[], waterZ: number): Vec3[][] {
  const tops = flatTops(triangles).filter(([[, , z]]) => z > waterZ);
  const edges = tops.flatMap((top) => top.map((corner, k) => [corner, top[(k + 1) % 3]]));
  const timesUsed = new Map<string, number>();
  edges.forEach(([a, b]) => timesUsed.set(edgeName(a, b), (timesUsed.get(edgeName(a, b)) ?? 0) + 1));
  const others = triangles.filter((face) => !tops.includes(face));
  const walled = new Set(others.flatMap((face) => face.map((corner, k) => edgeName(corner, face[(k + 1) % 3]))));
  // walls meeting at a corner partway along the edge are under it too
  const hasWallsMeetingUnderIt = (edge: Vec3[]) => others.some((face) => face.some((corner) => partwayAlong(corner, edge)));
  return edges
    .filter(([a, b]) => timesUsed.get(edgeName(a, b)) === 1 && !walled.has(edgeName(a, b)))
    .filter((edge) => !hasWallsMeetingUnderIt(edge));
}

// the builder snaps corners to multiples of 8 units from the map's lowest:
// one off the grid moves, opening a gap between faces
export function cornersOffTheGrid(triangles: Triangle[]): string[] {
  const GRID = 8 / SCALE;
  const corners = triangles.flat();
  const lowest = [0, 1, 2].map((axis) => Math.min(...corners.map((corner) => corner[axis])));
  return corners
    .filter((corner) =>
      corner.some((value, axis) => {
        const steps = (value - lowest[axis]) / GRID;
        return Math.abs(steps - Math.round(steps)) > 1e-3;
      }),
    )
    .map(pointPlace);
}

// the sort list could draw water under a floor over it
export function waterUnderFloors(terrain: Triangle[], water: Triangle[]): string[] {
  const topsNear = bySquare(terrain.filter((corners) => unitNormal(corners)[2] > 0.01), 1);
  return water
    .filter((corners) => {
      const [x, y] = [0, 1].map((axis) => corners.reduce((sum, corner) => sum + corner[axis], 0) / 3);
      return (topsNear.get(`${Math.floor(x)},${Math.floor(y)}`) ?? []).some((top) => isInside(x, y, top));
    })
    .map(placeOf);
}

// the feet of walls standing on neither a floor nor the water, over a hole
export function feetOverHoles(terrain: Triangle[], waterZ: number): string[] {
  const floorsAt = (x: number, y: number, foot: number) =>
    terrain.some((top) => unitNormal(top)[2] > 0.01 && top[0][2] >= foot && top[0][2] <= foot + 1.5 && isInside(x, y, top));
  const feet = terrain.filter(isUpright).flatMap((side) => {
    const foot = Math.min(...side.map(([, , z]) => z));
    const bottom = side.filter(([, , z]) => z === foot);
    return bottom.length === 2 ? [[(bottom[0][0] + bottom[1][0]) / 2, (bottom[0][1] + bottom[1][1]) / 2, foot]] : [];
  });
  return feet.filter(([x, y, foot]) => foot > waterZ && !floorsAt(x, y, foot)).map(([x, y, z]) => `(${x.toFixed(2)}, ${y.toFixed(2)}, ${z})`);
}
