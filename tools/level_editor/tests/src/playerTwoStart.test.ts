import { describe, expect, test } from "vitest";
import type { Vec3 } from "../../src/objects";
import { playerTwoStart } from "../../src/playerTwoStart";

const SCALE = 400; // a box is 1 m
type Tri = [Vec3, Vec3, Vec3];

// a floor facing up, from x0 to x1 and y -5 to 5
const floorAlong = (x0: number, x1: number): Tri[] => [
  [[x0, -5, 0], [x1, -5, 0], [x0, 5, 0]],
  [[x1, -5, 0], [x1, 5, 0], [x0, 5, 0]],
];
// a floor from -5 to 5 m each way
const floor: Tri[] = [[[-5, -5, 0], [5, -5, 0], [-5, 5, 0]], [[5, -5, 0], [5, 5, 0], [-5, 5, 0]]];

describe("where player 2 starts beside player 1, as the game picks it", () => {
  test("two boxes along the game's x, with floor there", () => {
    expect(playerTwoStart([0, 0, 0], 0, SCALE, floor)).toEqual([2, 0, 0]);
  });

  test("along the game's x as the level turns it", () => {
    expect(playerTwoStart([0, 0, 0], 90, SCALE, floor)).toEqual([0, -2, 0]);
  });

  test("half a box nearer at a time while there's no floor", () => {
    expect(playerTwoStart([0, 0, 0], 0, SCALE, floorAlong(-5, 1.2))).toEqual([1, 0, 0]);
  });

  test("on player 1, with no floor beside him", () => {
    expect(playerTwoStart([0, 0, 0], 0, SCALE, floorAlong(-5, 0.2))).toEqual([0, 0, 0]);
  });
});
