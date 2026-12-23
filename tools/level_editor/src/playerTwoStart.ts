// where player 2 starts beside player 1, as the game picks it (CoopSpawnBeside in
// src/pc/coop.cpp), so the editor can warn when that's in a wall
import { boxSize, stoneRolling } from "./coords";
import type { LevelObject, Vec3 } from "./objects";
import { floorBelow, reachesIntoLevel, type Triangle } from "./overlaps";

// in boxes: how far beside player 1 he tries first, how much nearer each try with
// no floor is, and how far over and under a spot its floor can be (the game's
// COOP_BESIDE_DISTANCE, COOP_BESIDE_STEP, FLOOR_ABOVE and FLOOR_BELOW)
const BESIDE = 2;
const STEP = 0.5;
const FLOOR_ABOVE = 0.6;
const FLOOR_BELOW = 1 / 3;

// in boxes: the space player 2 takes up over his floor, and the height between
// the players that's checked for a wall, clear of any step he could walk up
const BODY_HALF_WIDTH = 0.25;
const BODY_BOTTOM = 0.4;
const BODY_TOP = 1;
const WAY_BOTTOM = 0.7;
const WAY_HALF_WIDTH = 0.05;

const along = (from: Vec3, way: Vec3, distance: number): Vec3 =>
  from.map((value, axis) => value + way[axis] * distance + 0) as Vec3; // + 0 turns -0 into 0

// the height of the floor at spot (blender), or null if there's none close enough over or under it
function floorAt(spot: Vec3, box: number, triangles: Triangle[]): number | null {
  const top = spot[2] + FLOOR_ABOVE * box;
  const drop = floorBelow([spot[0], spot[1], top], triangles);
  if (drop === null || drop > (FLOOR_ABOVE + FLOOR_BELOW) * box) {
    return null;
  }
  return top - drop;
}

// along the game's x from one (blender), nearer while there's no floor, else on one; on its floor
export function playerTwoStart(one: Vec3, turn: number, scale: number, triangles: Triangle[]): Vec3 {
  const box = boxSize(scale);
  for (let boxes = BESIDE; boxes > 0; boxes -= STEP) {
    const spot = along(one, stoneRolling(turn), boxes * box);
    const floor = floorAt(spot, box, triangles);
    if (floor !== null) {
      return [spot[0], spot[1], floor];
    }
  }
  return one;
}

const isCheckpoint = (object: LevelObject) => object.box === "checkpoint";

// where player 1 starts from an object: the spawn's spot, or a checkpoint's
const isStart = (object: LevelObject) => object.kind === "spawn" || isCheckpoint(object);

const base = (object: LevelObject): Vec3 => [object.at[0], object.at[1], object.at[2] + object.raise];

function bodyInWall(two: Vec3, box: number, triangles: Triangle[]): boolean {
  const half = BODY_HALF_WIDTH * box;
  const min: Vec3 = [two[0] - half, two[1] - half, two[2] + BODY_BOTTOM * box];
  const max: Vec3 = [two[0] + half, two[1] + half, two[2] + BODY_TOP * box];
  return reachesIntoLevel(min, max, triangles);
}

function wallBetween(one: Vec3, two: Vec3, box: number, triangles: Triangle[]): boolean {
  const half = WAY_HALF_WIDTH * box;
  const min: Vec3 = [Math.min(one[0], two[0]) - half, Math.min(one[1], two[1]) - half, one[2] + WAY_BOTTOM * box];
  const max: Vec3 = [Math.max(one[0], two[0]) + half, Math.max(one[1], two[1]) + half, one[2] + BODY_TOP * box];
  return reachesIntoLevel(min, max, triangles);
}

// the spawn and checkpoints where player 2 would start in a wall, or with one between him and player 1
export function crampedStarts(objects: LevelObject[], turn: number, scale: number, triangles: Triangle[]): Set<number> {
  const box = boxSize(scale);
  const cramped = new Set<number>();
  objects.forEach((object, index) => {
    if (!isStart(object)) {
      return;
    }
    const one = base(object);
    const two = playerTwoStart(one, turn, scale, triangles);
    if (bodyInWall(two, box, triangles) || wallBetween(one, two, box, triangles)) {
      cramped.add(index);
    }
  });
  return cramped;
}
