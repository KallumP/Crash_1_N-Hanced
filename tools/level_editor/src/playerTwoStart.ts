// where player 2 starts beside player 1, as the game picks it (CoopSpawnBeside in
// src/pc/coop.c), so the editor can warn when that's in a wall
import { boxSize, stoneRolling } from "./coords";
import type { LevelObject, Vec3 } from "./objects";
import { floorBelow, type Triangle } from "./overlaps";

// in boxes: how far beside player 1 he tries first, how much nearer each try with
// no floor is, and how far over and under a spot its floor can be (the game's
// COOP_BESIDE_DISTANCE, COOP_BESIDE_STEP, FLOOR_ABOVE and FLOOR_BELOW)
const BESIDE = 2;
const STEP = 0.5;
const FLOOR_ABOVE = 0.6;
const FLOOR_BELOW = 1 / 3;

const along = (from: Vec3, way: Vec3, distance: number): Vec3 =>
  from.map((value, axis) => value + way[axis] * distance + 0) as Vec3; // + 0 turns -0 into 0

function hasFloor(spot: Vec3, box: number, triangles: Triangle[]): boolean {
  const above: Vec3 = [spot[0], spot[1], spot[2] + FLOOR_ABOVE * box];
  const drop = floorBelow(above, triangles);
  return drop !== null && drop <= (FLOOR_ABOVE + FLOOR_BELOW) * box;
}

// along the game's x from one (blender), nearer while there's no floor, else on one
export function playerTwoStart(one: Vec3, turn: number, scale: number, triangles: Triangle[]): Vec3 {
  const box = boxSize(scale);
  for (let boxes = BESIDE; boxes > 0; boxes -= STEP) {
    const spot = along(one, stoneRolling(turn), boxes * box);
    if (hasFloor(spot, box, triangles)) {
      return spot;
    }
  }
  return one;
}

export function crampedStarts(objects: LevelObject[], turn: number, scale: number, triangles: Triangle[]): Set<number> {
  return new Set();
}
