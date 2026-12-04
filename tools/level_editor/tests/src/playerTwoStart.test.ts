import { describe, expect, test } from "vitest";
import { newObject } from "../../src/editor";
import type { Vec3 } from "../../src/objects";
import { crampedStarts, playerTwoStart } from "../../src/playerTwoStart";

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

// a wall across the floor at x 1.5, 3 m high
const wall: Tri[] = [[[1.5, -5, 0], [1.5, 5, 0], [1.5, -5, 3]], [[1.5, 5, 0], [1.5, 5, 3], [1.5, -5, 3]]];
// a solid block from x 1.7 to 2.3, all round and on top (faces out), 3 m high
const block: Tri[] = [
  [[1.7, -5, 0], [1.7, 5, 3], [1.7, 5, 0]], [[1.7, -5, 0], [1.7, -5, 3], [1.7, 5, 3]],
  [[2.3, -5, 0], [2.3, 5, 0], [2.3, 5, 3]], [[2.3, -5, 0], [2.3, 5, 3], [2.3, -5, 3]],
  [[1.7, -5, 3], [2.3, -5, 3], [2.3, 5, 3]], [[1.7, -5, 3], [2.3, 5, 3], [1.7, 5, 3]],
];
// a step a third of a box high, from x 2.1 on
const step: Tri[] = [
  [[2.1, -5, 0], [2.1, 5, 0.3], [2.1, 5, 0]], [[2.1, -5, 0], [2.1, -5, 0.3], [2.1, 5, 0.3]],
  [[2.1, -5, 0.3], [5, -5, 0.3], [5, 5, 0.3]], [[2.1, -5, 0.3], [5, 5, 0.3], [2.1, 5, 0.3]],
];

describe("the spawn and checkpoints where player 2 starts in a wall or behind one", () => {
  test("a spawn with room beside it is fine", () => {
    expect(crampedStarts([newObject("spawn", [0, 0, 0])], 0, SCALE, floor)).toEqual(new Set());
  });

  test("a spawn with a wall between it and player 2's start is flagged", () => {
    expect(crampedStarts([newObject("spawn", [0, 0, 0])], 0, SCALE, [...floor, ...wall])).toEqual(new Set([0]));
  });

  test("a spawn with player 2's start inside a block is flagged", () => {
    expect(crampedStarts([newObject("spawn", [0, 0, 0])], 0, SCALE, [...floor, ...block])).toEqual(new Set([0]));
  });

  test("a checkpoint with a wall between it and player 2's start is flagged", () => {
    expect(crampedStarts([newObject("checkpoint", [0, 0, 0])], 0, SCALE, [...floor, ...wall])).toEqual(new Set([0]));
  });

  test("a spawn with a low step beside player 2's start is fine", () => {
    expect(crampedStarts([newObject("spawn", [0, 0, 0])], 0, SCALE, [...floor, ...step])).toEqual(new Set());
  });

  test("another box with a wall beside it is fine", () => {
    expect(crampedStarts([newObject("basic", [0, 0, 0])], 0, SCALE, [...floor, ...wall])).toEqual(new Set());
  });

  test("a spawn with no floor beside it is fine: player 2 starts on player 1", () => {
    expect(crampedStarts([newObject("spawn", [0, 0, 0])], 0, SCALE, floorAlong(-5, 0.2))).toEqual(new Set());
  });
});
