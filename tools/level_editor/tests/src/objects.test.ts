import { describe, expect, test } from "vitest";
import {
  numberSetting,
  settingMax,
  boxTypeName,
  formatObjects,
  hasNodes,
  hasPath,
  parseObjects,
  pillarCount,
  raisedSpot,
  type LevelObject,
  reverseButtonTitle,
} from "../../src/objects";
import { enemyObject, obstacleObject } from "../helpers";

describe("parseObjects", () => {
  test("reads spawn, end and boxes with their settings", () => {
    const objects = parseObjects(`[
      {"kind": "spawn", "at": [0.5, 3.5, 0.3]},
      {"kind": "box", "type": "basic", "at": [1, 10, 0], "stack": 2},
      {"kind": "box", "subtype": 9, "at": [2, 10, 0], "raise": 1.5},
      {"kind": "end", "at": [0, 48, 1.2], "raise": 0.15}
    ]`);
    expect(objects).toEqual([
      { kind: "spawn", at: [0.5, 3.5, 0.3], raise: 0, stack: 1 },
      { kind: "box", box: "basic", at: [1, 10, 0], raise: 0, stack: 2 },
      { kind: "box", box: 9, at: [2, 10, 0], raise: 1.5, stack: 1 },
      { kind: "end", at: [0, 48, 1.2], raise: 0.15, stack: 1 },
    ]);
  });

  test("reads any box type by name or subtype", () => {
    const objects = parseObjects(`[
      {"kind": "box", "type": "tnt", "at": [0, 0, 0]},
      {"kind": "box", "type": "iron_arrow", "at": [1, 0, 0]},
      {"kind": "box", "subtype": 15, "at": [2, 0, 0]},
      {"kind": "box", "subtype": 0, "at": [3, 0, 0]}
    ]`);
    expect(objects.map((object) => object.box)).toEqual(["tnt", "iron_arrow", 15, 0]);
  });

  test("reads every end of a level with several", () => {
    const end = (x: number) => `{"kind": "end", "at": [${x}, 0, 0]}`;
    const objects = parseObjects(`[${end(0)}, ${end(1)}]`);
    expect(objects.map((object) => object.at)).toEqual([[0, 0, 0], [1, 0, 0]]);
  });

  test.each([
    ["{", "isn't valid JSON"],
    ["{}", "should be a list of objects"],
    ["[1]", "object 1 should be"],
    ['[{"at": [0, 0, 0]}]', "object 1 has no kind"],
    ['[{"kind": "tnt", "at": [0, 0, 0]}]', /^object 1: unknown kind tnt$/],
    [
      '[{"kind": "spawn", "at": [0, 0, 0]}, {"kind": "spawn", "at": [1, 0, 0]}]',
      "object 2: there's already a spawn",
    ],
    ['[{"kind": "spawn", "at": [0, 0]}]', "object 1: at should be"],
    ['[{"kind": "spawn", "at": [0, 0, 0], "raise": "up"}]', "object 1: raise should be"],
    ['[{"kind": "box", "at": [0, 0, 0]}]', /^object 1: a box needs a type or a subtype number, not both$/],
    ['[{"kind": "box", "type": "nitro", "at": [0, 0, 0]}]', /^object 1: unknown box type nitro$/],
    ['[{"kind": "box", "subtype": 1, "at": [0, 0, 0]}]', /^object 1: unknown box subtype 1$/],
    ['[{"kind": "box", "subtype": 12, "at": [0, 0, 0]}]', /^object 1: unknown box subtype 12$/],
    ['[{"kind": "box", "subtype": 13, "at": [0, 0, 0]}]', /^object 1: unknown box subtype 13$/],
    ['[{"kind": "box", "type": "basic", "at": [0, 0, 0], "stack": 0}]', "object 1: stack should be"],
    ['[{"kind": "box", "type": "basic", "at": [0, 0, 0], "stack": 1.5}]', "object 1: stack should be"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("settings an object's kind doesn't have", () => {
  test.each([
    { what: "spawn", object: { kind: "spawn" }, setting: "stack", value: 2 },
    { what: "plant", object: { kind: "enemy", type: "plant" }, setting: "stack", value: 2 },
    { what: "box", object: { kind: "box", type: "basic" }, setting: "path", value: [[0, 0, 0], [1, 0, 0]] },
    { what: "box", object: { kind: "box", type: "basic" }, setting: "speed", value: 2 },
    { what: "box", object: { kind: "box", type: "basic" }, setting: "reverse", value: true },
    { what: "box", object: { kind: "box", type: "basic" }, setting: "count", value: 2 },
  ])("a $what refuses $setting as an unknown setting", ({ object, setting, value }) => {
    const text = JSON.stringify([{ ...object, at: [0, 0, 0], [setting]: value }]);
    expect(() => parseObjects(text)).toThrow(`object 1: unknown setting ${setting}`);
  });
});

describe("formatObjects", () => {
  test("writes one object a line, leaving out default settings", () => {
    expect(formatObjects([
      { kind: "box", box: "basic", at: [1, 10, 0], raise: 0, stack: 2 },
      { kind: "box", box: 9, at: [2, 10, 0], raise: 1.5, stack: 1 },
    ])).toBe(
      "[\n" +
      '  {"kind": "box", "type": "basic", "at": [1, 10, 0], "stack": 2},\n' +
      '  {"kind": "box", "subtype": 9, "at": [2, 10, 0], "raise": 1.5}\n' +
      "]\n");
  });

  test("puts a blank line between runs of different kinds", () => {
    expect(formatObjects([
      { kind: "spawn", at: [0, 0, 0], raise: 0, stack: 1 },
      { kind: "box", box: "life", at: [1, 1, 0], raise: 0, stack: 1 },
      { kind: "end", at: [0, 9, 0], raise: 0, stack: 1 },
    ])).toBe(
      "[\n" +
      '  {"kind": "spawn", "at": [0, 0, 0]},\n\n' +
      '  {"kind": "box", "type": "life", "at": [1, 1, 0]},\n\n' +
      '  {"kind": "end", "at": [0, 9, 0]}\n' +
      "]\n");
  });

  test("writes the spawn first and the end last, keeping the boxes' order", () => {
    // a switch's outline boxes go in order
    const text = formatObjects([
      { kind: "box", box: "basic", at: [1, 0, 0], raise: 0, stack: 1 },
      { kind: "end", at: [0, 9, 0], raise: 0, stack: 1 },
      { kind: "box", box: "life", at: [2, 0, 0], raise: 0, stack: 1 },
      { kind: "spawn", at: [0, 0, 0], raise: 0, stack: 1 },
    ]);
    const kinds = parseObjects(text).map((object) => (object.box === undefined ? object.kind : `${object.kind} ${object.box}`));
    expect(kinds).toEqual(["spawn", "box basic", "box life", "end"]);
  });

  test("rounds positions to the millimetre", () => {
    expect(formatObjects([{ kind: "spawn", at: [0.1 + 0.2, -1.23456, 2], raise: 0.30004, stack: 1 }]))
      .toBe('[\n  {"kind": "spawn", "at": [0.3, -1.235, 2], "raise": 0.3}\n]\n');
  });

  test("writes an empty list for no objects", () => {
    expect(formatObjects([])).toBe("[]\n");
  });

  test("reads back what it writes", () => {
    const objects = parseObjects(`[{"kind": "box", "type": "arrow", "at": [8, 35.5, 0], "raise": 2.5, "stack": 3}]`);
    expect(parseObjects(formatObjects(objects))).toEqual(objects);
  });
});

describe("switch numbers", () => {
  const switchBox = (fields: object) => ({ kind: "box", type: "switch", at: [0, 0, 0], ...fields });

  test("reads a switch's number", () => {
    const objects = parseObjects(JSON.stringify([switchBox({ switch: 1 }), switchBox({ switch: 2 })]));
    expect(objects.map((object) => object.switch)).toEqual([1, 2]);
  });

  test("reads the number of a switch given by its subtype", () => {
    const [object] = parseObjects(JSON.stringify([{ kind: "box", subtype: 7, at: [0, 0, 0], switch: 3 }]));
    expect(object.switch).toBe(3);
  });

  test.each([
    [[switchBox({})], "object 1: a switch needs a number"],
    [[switchBox({ switch: 0 })], "object 1: a switch's number should be a whole number, 1 or more"],
    [[switchBox({ switch: 1.5 })], "object 1: a switch's number should be a whole number, 1 or more"],
    [[switchBox({ switch: 1 }), switchBox({ switch: 1 })], "object 2: there's already a switch 1"],
    [[{ kind: "box", type: "basic", at: [0, 0, 0], switch: 1 }], "object 1: only a switch has a number"],
  ])("refuses %j", (objects, message) => {
    expect(() => parseObjects(JSON.stringify(objects))).toThrow(message);
  });

  test("writes a switch's number after its type", () => {
    expect(formatObjects([{ kind: "box", box: "switch", switch: 2, at: [0, 0, 0], raise: 0, stack: 1 }]))
      .toBe('[\n  {"kind": "box", "type": "switch", "switch": 2, "at": [0, 0, 0]}\n]\n');
  });
});

describe("outlines", () => {
  const switchBox = (number: number) => ({ kind: "box", type: "switch", at: [0, 0, 0], switch: number });
  const box = (type: string, fields: object) => ({ kind: "box", type, at: [0, 0, 0], ...fields });

  test("reads the switch a box is an outline of, before or after it", () => {
    const objects = parseObjects(JSON.stringify([box("life", { outline: 2 }), switchBox(1), switchBox(2), box("basic", { outline: 1 })]));
    expect(objects.map((object) => object.outline)).toEqual([2, undefined, undefined, 1]);
  });

  test("reads a switch that's an outline of another switch", () => {
    const objects = parseObjects(JSON.stringify([switchBox(1), { ...switchBox(2), outline: 1 }]));
    expect(objects[1]).toMatchObject({ switch: 2, outline: 1 });
  });

  test("writes a switch's outline after its number", () => {
    expect(formatObjects([{ kind: "box", box: "switch", switch: 2, outline: 1, at: [0, 0, 0], raise: 0, stack: 1 }]))
      .toBe('[\n  {"kind": "box", "type": "switch", "switch": 2, "at": [0, 0, 0], "outline": 1}\n]\n');
  });

  test("reads an outline whose switch isn't in the level, which the editor warns of", () => {
    const [object] = parseObjects(JSON.stringify([box("basic", { outline: 4 })]));
    expect(object.outline).toBe(4);
  });

  test.each([
    [[switchBox(1), box("basic", { outline: 0 })], "object 2: outline should be the number of a switch"],
    [[switchBox(1), box("basic", { outline: "1" })], "object 2: outline should be the number of a switch"],
    [[{ ...switchBox(1), outline: 1 }], "object 1: a switch can't be an outline of itself"],
  ])("refuses %j", (objects, message) => {
    expect(() => parseObjects(JSON.stringify(objects))).toThrow(message);
  });

  test("writes the switch a box is an outline of after its stack", () => {
    expect(formatObjects([{ kind: "box", box: "tnt", outline: 3, at: [0, 0, 0], raise: 0, stack: 2 }]))
      .toBe('[\n  {"kind": "box", "type": "tnt", "at": [0, 0, 0], "stack": 2, "outline": 3}\n]\n');
  });
});

describe("boxTypeName", () => {
  test("is the type a box was given", () => {
    expect(boxTypeName("life")).toBe("life");
  });

  test("is the type a subtype number has", () => {
    expect(boxTypeName(5)).toBe("iron");
    expect(boxTypeName(9)).toBe("aku_aku");
  });
});

describe("enemies", () => {
  test("reads an enemy by its type and spot", () => {
    const objects = parseObjects(`[
      {"kind": "enemy", "type": "plant", "at": [1, 10, 0]},
      {"kind": "enemy", "type": "crab", "at": [2, 30, 0]},
      {"kind": "enemy", "type": "turtle", "at": [3, 40, 0]},
      {"kind": "enemy", "type": "native", "at": [4, 50, 0]},
      {"kind": "enemy", "type": "badger", "at": [5, 60, 0]},
      {"kind": "enemy", "type": "bat", "at": [6, 70, 0], "raise": 3},
      {"kind": "enemy", "type": "leader_bats", "at": [7, 80, 0], "raise": 2},
      {"kind": "enemy", "type": "lizard", "at": [8, 90, 0]},
      {"kind": "enemy", "type": "red_lizard", "at": [9, 100, 0]},
      {"kind": "enemy", "type": "robot_dog", "at": [12, 130, 0]},
      {"kind": "enemy", "type": "barrel_roller", "at": [13, 140, 0]},
      {"kind": "enemy", "type": "walking_lizard", "at": [16, 170, 0]},
      {"kind": "enemy", "type": "camera_robot", "at": [17, 180, 0]},
      {"kind": "enemy", "type": "bird", "at": [18, 190, 0]},
      {"kind": "enemy", "type": "electric_scientist", "at": [19, 200, 0]},
      {"kind": "enemy", "type": "blob", "at": [15, 160, 0]},
      {"kind": "enemy", "type": "flying_camera", "at": [20, 210, 0]},
      {"kind": "enemy", "type": "gunman", "at": [14, 150, 0]},
      {"kind": "enemy", "type": "lab_assistant", "at": [10, 110, 0]},
      {"kind": "enemy", "type": "snake", "at": [11, 120, 0]}
    ]`);
    expect(objects).toEqual([
      { kind: "enemy", enemy: "plant", at: [1, 10, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "crab", at: [2, 30, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "turtle", at: [3, 40, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "native", at: [4, 50, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "badger", at: [5, 60, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "bat", at: [6, 70, 0], raise: 3, stack: 1 },
      { kind: "enemy", enemy: "leader_bats", at: [7, 80, 0], raise: 2, stack: 1 },
      { kind: "enemy", enemy: "lizard", at: [8, 90, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "red_lizard", at: [9, 100, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "robot_dog", at: [12, 130, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "barrel_roller", at: [13, 140, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "walking_lizard", at: [16, 170, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "camera_robot", at: [17, 180, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "bird", at: [18, 190, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "electric_scientist", at: [19, 200, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "blob", at: [15, 160, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "flying_camera", at: [20, 210, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "gunman", at: [14, 150, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "lab_assistant", at: [10, 110, 0], raise: 0, stack: 1 },
      { kind: "enemy", enemy: "snake", at: [11, 120, 0], raise: 0, stack: 1 },
    ]);
  });

  test.each([
    ['[{"kind": "enemy", "at": [0, 0, 0]}]', /^object 1: an enemy needs a type$/],
    ['[{"kind": "enemy", "type": "dragon", "at": [0, 0, 0]}]', /^object 1: unknown enemy type dragon$/],
    ['[{"kind": "enemy", "type": "plant", "at": [0, 0, 0], "path": [[0, 1, 0]]}]', /^object 1: a plant has no path$/],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });

  test("writes enemies after the boxes and before the end", () => {
    const text = formatObjects([
      { kind: "end", at: [0, 9, 0], raise: 0, stack: 1 },
      enemyObject("plant"),
      { kind: "box", box: "basic", at: [1, 0, 0], raise: 0, stack: 1 },
    ]);
    const kinds = parseObjects(text).map((object) => object.kind);
    expect(kinds).toEqual(["box", "enemy", "end"]);
  });

  test("reads back what it writes", () => {
    const objects = parseObjects(`[{"kind": "enemy", "type": "plant", "at": [8, 35.5, 0], "raise": 0.5}]`);
    expect(parseObjects(formatObjects(objects))).toEqual(objects);
  });
});

describe("enemy paths", () => {
  test("reads a path enemy's path, its nodes from where it stands", () => {
    // in metres
    const objects = parseObjects(`[
      {"kind": "enemy", "type": "crab", "at": [2, 30, 0], "path": [[-2, 0, 0], [0, 1, 0], [2, 0, 0]]},
      {"kind": "enemy", "type": "turtle", "at": [3, 40, 0], "path": [[0, -2.5, 0], [0, 2.5, 0.5]]},
      {"kind": "enemy", "type": "native", "at": [4, 45, 0], "path": [[-1, 0, 0], [1, 0, 0]]},
      {"kind": "enemy", "type": "badger", "at": [5, 48, 0], "path": [[0, 3, 0], [0, -3, 0]]},
      {"kind": "enemy", "type": "turtle", "at": [3, 50, 0]}
    ]`);
    expect(objects.map(({ path }) => path)).toEqual([[[-2, 0, 0], [0, 1, 0], [2, 0, 0]], [[0, -2.5, 0], [0, 2.5, 0.5]], [[-1, 0, 0], [1, 0, 0]], [[0, 3, 0], [0, -3, 0]], undefined]);
  });

  test("reads leader bats' second leader as their path", () => {
    // where it hovers, from the first (at, raised), in metres
    const [leaders] = parseObjects('[{"kind": "enemy", "type": "leader_bats", "at": [0, 0, 0], "path": [[-14, 2, 0]]}]');
    expect(leaders.path).toEqual([[-14, 2, 0]]);
  });

  test("reads a lab assistant's landing spot as its path", () => {
    // where its vials land, from it (at, raised), in metres
    const [assistant] = parseObjects('[{"kind": "enemy", "type": "lab_assistant", "at": [0, 0, 0], "path": [[0, -6, 0]]}]');
    expect(assistant.path).toEqual([[0, -6, 0]]);
  });

  test("reads a bat roost's swoop's end as its path", () => {
    // where its bats' swoop ends, from the roost (at, raised), in metres
    const [roost] = parseObjects('[{"kind": "enemy", "type": "bat", "at": [0, 0, 0], "path": [[10, -20, 0]]}]');
    expect(roost.path).toEqual([[10, -20, 0]]);
  });

  // leader bats' node is their second leader, a bat roost's its swoop's end and a lab
  // assistant's its landing spot: they have nodes, though only path enemies walk them
  test.each([
    ["crab", true, true],
    ["robot_dog", true, true],
    ["barrel_roller", true, true],
    ["walking_lizard", true, true],
    ["camera_robot", true, true],
    ["bird", true, true],
    ["electric_scientist", true, true],
    ["blob", true, true],
    ["flying_camera", true, true],
    ["leader_bats", true, false],
    ["bat", true, false],
    ["lab_assistant", true, false],
    ["fish", false, false],
    ["gunman", false, false],
  ] as const)("a %s has nodes: %s, walks a path: %s", (enemy, nodes, path) => {
    expect(hasNodes(enemyObject(enemy))).toBe(nodes);
    expect(hasPath(enemyObject(enemy))).toBe(path);
  });

  test("writes a path after the rest, to the millimetre, and reads it back", () => {
    const crab = enemyObject("crab", { at: [1, 2, 0], path: [[-2.00004, 0, 0], [2, 0.5, 0]] });
    const text = formatObjects([crab]);
    expect(text).toBe([
      "[",
      '  {"kind": "enemy", "type": "crab", "at": [1, 2, 0], "path": [[-2, 0, 0], [2, 0.5, 0]]}',
      "]",
      "",
    ].join("\n"));
    expect(parseObjects(text)).toEqual([{ ...crab, path: [[-2, 0, 0], [2, 0.5, 0]] }]);
  });

  test.each([
    ['[{"kind": "enemy", "type": "plant", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]', /^object 1: a plant has no path$/],
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "path": [[0, 0, 0]]}]', "object 1: a path should be 2 to 20 nodes"],
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0]]}]', "object 1: a path's nodes should each be [x, y, z] in metres"],
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "path": "across"}]', "object 1: a path should be 2 to"],
    ['[{"kind": "enemy", "type": "leader_bats", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]', "object 1: leader bats' path is their second leader, [[x, y, z]] in metres from the first"],
    ['[{"kind": "enemy", "type": "leader_bats", "at": [0, 0, 0], "path": []}]', "object 1: leader bats' path is their second leader"],
    ['[{"kind": "enemy", "type": "bat", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]', "object 1: a bat roost's path is its swoop's end, [[x, y, z]] in metres from the roost"],
    ['[{"kind": "enemy", "type": "lab_assistant", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]', "object 1: a lab assistant's path is where its vials land, [[x, y, z]] in metres from it"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });

  test("refuses a path of more than 20 nodes", () => {
    const nodes = Array.from({ length: 21 }, (_, index) => [index, 0, 0]);
    expect(() => parseObjects(JSON.stringify([{ kind: "enemy", type: "turtle", at: [0, 0, 0], path: nodes }]))).toThrow("2 to 20 nodes");
  });
});

describe("enemy speeds", () => {
  test("reads a path enemy's speed", () => {
    // how many times the game's own pace it walks at
    const objects = parseObjects(`[
      {"kind": "enemy", "type": "crab", "at": [0, 0, 0], "speed": 2},
      {"kind": "enemy", "type": "turtle", "at": [0, 0, 0], "speed": 0.5},
      {"kind": "enemy", "type": "native", "at": [0, 0, 0], "speed": 1.5},
      {"kind": "enemy", "type": "badger", "at": [0, 0, 0], "speed": 2.5},
      {"kind": "enemy", "type": "turtle", "at": [0, 0, 0]}
    ]`);
    expect(objects.map(({ speed }) => speed)).toEqual([2, 0.5, 1.5, 2.5, undefined]);
  });

  test("writes a speed after the rest, leaving out the game's own", () => {
    const turtle = enemyObject("turtle", { at: [1, 2, 0] });
    expect(formatObjects([{ ...turtle, speed: 1.5 }])).toContain('"at": [1, 2, 0], "speed": 1.5}');
    expect(formatObjects([{ ...turtle, speed: 1 }])).toContain('"at": [1, 2, 0]}');
    const withPath = formatObjects([{ ...turtle, path: [[0, 0, 0], [1, 0, 0]], speed: 2 }]);
    expect(withPath).toContain('"path": [[0, 0, 0], [1, 0, 0]], "speed": 2}');
    expect(parseObjects(withPath)).toEqual([{ ...turtle, path: [[0, 0, 0], [1, 0, 0]], speed: 2 }]);
  });

  test.each([
    ['[{"kind": "enemy", "type": "plant", "at": [0, 0, 0], "speed": 2}]', /^object 1: a plant has no speed$/],
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "speed": 4}]', "object 1: speed should be 0.25 to 3 (times the game's own pace, or a sliding pillar's, carrying platform's, moving platform's or lift platform's metres a second)"],
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "speed": 0.1}]', "object 1: speed should be 0.25 to 3"],
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "speed": "fast"}]', "object 1: speed should be 0.25 to 3"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("a rolling stone's direction", () => {
  test("a rolling stone can be reversed", () => {
    // to start at the other end of its track
    const objects = parseObjects(`[
      {"kind": "obstacle", "type": "rolling_stone", "at": [0, 0, 0], "reverse": true},
      {"kind": "obstacle", "type": "rolling_stone", "at": [0, 0, 0], "reverse": false},
      {"kind": "obstacle", "type": "rolling_stone", "at": [0, 0, 0]}
    ]`);
    expect(objects.map(({ reverse }) => reverse)).toEqual([true, undefined, undefined]);
  });

  test("a fish can be reversed", () => {
    // to leap the other way across the map
    const [fish] = parseObjects('[{"kind": "enemy", "type": "fish", "at": [0, 0, 0], "reverse": true}]');
    expect(fish.reverse).toBe(true);
  });

  test("writes it when it's reversed, and reads it back", () => {
    const stone = obstacleObject("rolling_stone", { at: [1, 2, 0] });
    const text = formatObjects([{ ...stone, reverse: true }]);
    expect(text).toContain('"at": [1, 2, 0], "reverse": true}');
    expect(parseObjects(text)).toEqual([{ ...stone, reverse: true }]);
    expect(formatObjects([stone])).toContain('"at": [1, 2, 0]}');
  });

  test.each([
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "reverse": true}]', "object 1: a crab has no reverse (rolling stones, fish and rotating obstacles do; reverse a crab's path instead)"],
    ['[{"kind": "enemy", "type": "lab_assistant", "at": [0, 0, 0], "reverse": true}]', "object 1: a lab_assistant has no reverse"],
    ['[{"kind": "obstacle", "type": "rolling_stone", "at": [0, 0, 0], "reverse": "yes"}]', "object 1: reverse should be true or false"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("a rolling stone's start", () => {
  test("a rolling stone can start partway along its track", () => {
    // 0 its first end, 1 its far end
    const objects = parseObjects(`[
      {"kind": "obstacle", "type": "rolling_stone", "at": [0, 0, 0], "start": 0.5},
      {"kind": "obstacle", "type": "rolling_stone", "at": [0, 0, 0], "start": 1, "reverse": true},
      {"kind": "obstacle", "type": "rolling_stone", "at": [0, 0, 0]}
    ]`);
    expect(objects.map(({ start, reverse }) => [start, reverse])).toEqual([[0.5, undefined], [1, true], [undefined, undefined]]);
  });

  test("writes it when it isn't 0, before reverse, and reads it back", () => {
    const stone = obstacleObject("rolling_stone", { at: [1, 2, 0] });
    const text = formatObjects([{ ...stone, start: 0.25, reverse: true }]);
    expect(text).toContain('"at": [1, 2, 0], "start": 0.25, "reverse": true}');
    expect(parseObjects(text)).toEqual([{ ...stone, start: 0.25, reverse: true }]);
    expect(formatObjects([{ ...stone, start: 0 }])).toContain('"at": [1, 2, 0]}');
  });

  test.each([
    ['[{"kind": "enemy", "type": "turtle", "at": [0, 0, 0], "start": 0.5}]', /^object 1: a turtle has no start$/],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "start": 0.5}]', /^object 1: a leaf has no start$/],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "reverse": true}]', "object 1: a leaf has no reverse"],
    ['[{"kind": "obstacle", "type": "rolling_stone", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]', /^object 1: a rolling_stone has no path$/],
    ['[{"kind": "obstacle", "type": "rolling_stone", "at": [0, 0, 0], "start": 1.5}]', "object 1: start should be 0 to 1 (how far along its track it starts)"],
    ['[{"kind": "obstacle", "type": "rolling_stone", "at": [0, 0, 0], "start": "middle"}]', "object 1: start should be 0 to 1"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("badger counts", () => {
  const badger = enemyObject("badger", { at: [1, 2, 0] });

  test("a badger can have a count", () => {
    // how many come out in each wave
    const objects = parseObjects(`[
      {"kind": "enemy", "type": "badger", "at": [0, 0, 0], "count": 4},
      {"kind": "enemy", "type": "badger", "at": [0, 0, 0]}
    ]`);
    expect(objects.map(({ count }) => count)).toEqual([4, undefined]);
  });

  test("a walking spider can have a count, its default left out when written", () => {
    // 1 without one, as fumbling in the dark's
    const walker = { ...badger, enemy: "walking_spider" as const };
    expect(parseObjects('[{"kind": "enemy", "type": "walking_spider", "at": [0, 0, 0], "count": 3}]')[0].count).toBe(3);
    expect(numberSetting(walker, "count")).toBe(1);
    expect(formatObjects([{ ...walker, count: 1 }])).toContain('"at": [1, 2, 0]}');
    expect(formatObjects([{ ...walker, count: 2 }])).toContain('"count": 2}');
  });

  test("a bat roost can have a count, its default left out when written", () => {
    // how many bats its roost sends, 4 without one, as temple ruins'
    const bat = { ...badger, enemy: "bat" as const };
    expect(parseObjects('[{"kind": "enemy", "type": "bat", "at": [0, 0, 0], "count": 6}]')[0].count).toBe(6);
    expect(numberSetting(bat, "count")).toBe(4);
    expect(formatObjects([{ ...bat, count: 4 }])).toContain('"at": [1, 2, 0]}');
    expect(formatObjects([{ ...bat, count: 1 }])).toContain('"count": 1}');
  });

  test("leader bats can have a count, its default left out when written", () => {
    // how many bats each flock has, 5 without one, as sunset vista's
    const leaders = { ...badger, enemy: "leader_bats" as const };
    expect(parseObjects('[{"kind": "enemy", "type": "leader_bats", "at": [0, 0, 0], "count": 2}]')[0].count).toBe(2);
    expect(numberSetting(leaders, "count")).toBe(5);
    expect(formatObjects([{ ...leaders, count: 5 }])).toContain('"at": [1, 2, 0]}');
    expect(formatObjects([{ ...leaders, count: 3 }])).toContain('"count": 3}');
  });

  test("writes a badger's count after the rest, leaving out the default", () => {
    // the default is 2
    expect(formatObjects([{ ...badger, count: 3 }])).toContain('"at": [1, 2, 0], "count": 3}');
    expect(formatObjects([{ ...badger, count: 2 }])).toContain('"at": [1, 2, 0]}');
    const withSpeed = formatObjects([{ ...badger, speed: 2, count: 5 }]);
    expect(withSpeed).toContain('"speed": 2, "count": 5}');
    expect(parseObjects(withSpeed)).toEqual([{ ...badger, speed: 2, count: 5 }]);
  });

  test.each([
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "count": 2}]', /^object 1: a crab has no count$/],
    ['[{"kind": "enemy", "type": "badger", "at": [0, 0, 0], "count": 0}]', "object 1: count should be 1 to 6 (how many badgers come out at once)"],
    ['[{"kind": "enemy", "type": "badger", "at": [0, 0, 0], "count": 7}]', "object 1: count should be 1 to 6"],
    ['[{"kind": "enemy", "type": "badger", "at": [0, 0, 0], "count": 2.5}]', "object 1: count should be 1 to 6"],
    ['[{"kind": "enemy", "type": "bat", "at": [0, 0, 0], "count": 7}]', "object 1: count should be 1 to 6"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("gunmen's ranges", () => {
  const gunman = () => enemyObject("gunman", { at: [1, 2, 0] });

  test("a gunman can have a range", () => {
    // how near crash comes, in metres, before he starts shooting
    expect(parseObjects('[{"kind": "enemy", "type": "gunman", "at": [0, 0, 0], "range": 24.5}]')[0].range).toBe(24.5);
  });

  test("a default range is left out when written", () => {
    // cortex power's gunmen's: 16 metres
    expect(numberSetting(gunman(), "range")).toBe(16);
    expect(formatObjects([{ ...gunman(), range: 16 }])).toContain('"at": [1, 2, 0]}');
    expect(formatObjects([{ ...gunman(), range: 30 }])).toContain('"range": 30}');
  });

  test.each([
    ['[{"kind": "enemy", "type": "plant", "at": [0, 0, 0], "range": 20}]', /^object 1: a plant has no range$/],
    ['[{"kind": "enemy", "type": "gunman", "at": [0, 0, 0], "range": 1}]', "object 1: range should be 2 to 40 (how near crash comes, in metres, before he shoots)"],
    ['[{"kind": "enemy", "type": "gunman", "at": [0, 0, 0], "range": 41}]', "object 1: range should be 2 to 40"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("bat roosts' delays", () => {
  const roost = (enemy: "bat" | "leader_bats") => enemyObject(enemy, { at: [1, 2, 0] });

  test("a bat roost or leader bats can have a delay", () => {
    // the seconds between their flocks, in halves of a second or finer
    expect(parseObjects('[{"kind": "enemy", "type": "bat", "at": [0, 0, 0], "delay": 3.5}]')[0].delay).toBe(3.5);
    expect(parseObjects('[{"kind": "enemy", "type": "leader_bats", "at": [0, 0, 0], "delay": 12}]')[0].delay).toBe(12);
  });

  test("a default delay is left out when written", () => {
    // a bat roost's is 10 seconds (temple ruins') and leader bats' 4.5 (sunset vista's)
    expect([numberSetting(roost("bat"), "delay"), numberSetting(roost("leader_bats"), "delay")]).toEqual([10, 4.5]);
    expect(formatObjects([{ ...roost("bat"), delay: 10 }])).toContain('"at": [1, 2, 0]}');
    expect(formatObjects([{ ...roost("leader_bats"), delay: 4.5 }])).toContain('"at": [1, 2, 0]}');
    expect(formatObjects([{ ...roost("bat"), count: 2, delay: 3 }])).toContain('"count": 2, "delay": 3}');
  });

  test.each([
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "delay": 2}]', /^object 1: a crab has no delay$/],
    ['[{"kind": "enemy", "type": "bat", "at": [0, 0, 0], "delay": 0.2}]', "object 1: delay should be 0.25 to 20 (the seconds between its flocks, or before a timed plank breaks)"],
    ['[{"kind": "enemy", "type": "leader_bats", "at": [0, 0, 0], "delay": 21}]', "object 1: delay should be 0.25 to 20"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("obstacles", () => {
  test("reads an obstacle with its type", () => {
    const objects = parseObjects(`[
      {"kind": "obstacle", "type": "lily_pad", "at": [1, 2, 0], "raise": 0.5},
      {"kind": "obstacle", "type": "leaf", "at": [3, 4, 0]}
    ]`);
    expect(objects).toEqual([
      { kind: "obstacle", obstacle: "lily_pad", at: [1, 2, 0], raise: 0.5, stack: 1 },
      { kind: "obstacle", obstacle: "leaf", at: [3, 4, 0], raise: 0, stack: 1 },
    ]);
  });

  test("writes obstacles after the enemies and before the end, and reads them back", () => {
    const text = formatObjects([
      { kind: "end", at: [0, 9, 0], raise: 0, stack: 1 },
      { kind: "obstacle", obstacle: "leaf", at: [1, 2, 0], raise: 0, stack: 1 },
      enemyObject("plant"),
    ]);
    expect(text).toContain('{"kind": "obstacle", "type": "leaf", "at": [1, 2, 0]}');
    expect(parseObjects(text).map((object) => object.kind)).toEqual(["enemy", "obstacle", "end"]);
  });

  test.each([
    ['[{"kind": "obstacle", "at": [0, 0, 0]}]', /^object 1: an obstacle needs a type$/],
    ['[{"kind": "obstacle", "type": "raft", "at": [0, 0, 0]}]', /^object 1: unknown obstacle type raft$/],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "speed": 2}]', "object 1: a leaf has no speed"],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "count": 2}]', /^object 1: unknown setting count$/],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("wooden pillars", () => {
  test("a wooden peg is an obstacle, with no path", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "wooden_peg", "at": [1, 2, 0], "raise": 1}]'))
      .toEqual([{ kind: "obstacle", obstacle: "wooden_peg", at: [1, 2, 0], raise: 1, stack: 1 }]);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "wooden_peg", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a wooden_peg has no path");
  });
});

describe("slamming walls", () => {
  test("slamming walls slam every so many seconds (3 without), put off by an offset", () => {
    const [walls] = parseObjects('[{"kind": "obstacle", "type": "slamming_walls", "at": [1, 2, 0], "every": 4, "offset": 1}]');
    expect([walls.every, walls.offset]).toEqual([4, 1]);
    expect(numberSetting(obstacleObject("slamming_walls"), "every")).toBe(3);
  });

  test("slamming walls are an obstacle, with no path", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "slamming_walls", "at": [1, 2, 0]}]'))
      .toEqual([{ kind: "obstacle", obstacle: "slamming_walls", at: [1, 2, 0], raise: 0, stack: 1 }]);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "slamming_walls", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a slamming_walls has no path");
  });
});

describe("lift platforms", () => {
  test("a lift platform can have a path and a speed, in metres a second up to 6, read back as written; 2 without", () => {
    const [lift] = parseObjects('[{"kind": "obstacle", "type": "lift_platform", "at": [1, 2, 0], "path": [[0, 0, 0], [0, 0, 5]], "speed": 3}]');
    expect([lift.path, lift.speed]).toEqual([[[0, 0, 0], [0, 0, 5]], 3]);
    expect(parseObjects(formatObjects([lift]))).toEqual([lift]);
    expect(numberSetting(obstacleObject("lift_platform"), "speed")).toBe(2);
    expect(settingMax("speed", "lift_platform")).toBe(6);
  });
});

describe("floor fires", () => {
  test("a floor fire bursts every 2 seconds without an every, read back as written; a steady fire has no every", () => {
    const [fire] = parseObjects('[{"kind": "obstacle", "type": "floor_fire", "at": [1, 2, 0], "every": 5}]');
    expect(fire.every).toBe(5);
    expect(parseObjects(formatObjects([fire]))).toEqual([fire]);
    expect(numberSetting(obstacleObject("floor_fire"), "every")).toBe(2);
    expect(parseObjects('[{"kind": "obstacle", "type": "floor_fire", "at": [0, 0, 0], "offset": 1}]')[0].offset).toBe(1);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "steady_fire", "at": [0, 0, 0], "every": 5}]')).toThrow("a steady_fire has no every");
  });
});

describe("rotating pillars", () => {
  test("rotating pillars can have a radius, turn time, count and way round, read back as written; 4 m, 20 s and 5 without", () => {
    const [pillars] = parseObjects('[{"kind": "obstacle", "type": "rotating_pillars", "at": [1, 2, 0], "radius": 6, "every": 10, "platforms": 8, "reverse": true}]');
    expect([pillars.radius, pillars.every, pillars.platforms, pillars.reverse]).toEqual([6, 10, 8, true]);
    expect(parseObjects(formatObjects([pillars]))).toEqual([pillars]);
    const plain = obstacleObject("rotating_pillars");
    expect([numberSetting(plain, "radius"), numberSetting(plain, "every"), numberSetting(plain, "platforms")]).toEqual([4, 20, 5]);
    expect(settingMax("platforms", "rotating_pillars")).toBe(9);
  });

  // temple ruins' code has 4, 5, 8 or 9 go round
  test.each([[1, 4], [4, 4], [5, 5], [6, 5], [7, 8], [8, 8], [9, 9]])("%i rotating pillars go round as %i", (asked, count) => {
    expect(pillarCount({ ...obstacleObject("rotating_pillars"), platforms: asked })).toBe(count);
  });
});

describe("rotating platforms", () => {
  test("rotating pots or platforms have how many go round, how far out, which way and how fast, written and read back", () => {
    const [hub] = parseObjects('[{"kind": "obstacle", "type": "rotating_platforms", "at": [1, 2, 0], "reverse": true, "every": 4, "offset": 1, "platforms": 4, "radius": 2.5}]');
    expect(hub).toEqual({ kind: "obstacle", obstacle: "rotating_platforms", at: [1, 2, 0], raise: 0, stack: 1, reverse: true, every: 4, offset: 1, platforms: 4, radius: 2.5 });
    expect(parseObjects(formatObjects([hub]))).toEqual([hub]);
  });

  test.each([
    ["rotating_pots", 3],
    ["rotating_platforms", 2],
  ] as const)("without them, a %s's are sunset vista's: %i going round 3.5 m out, a turn every 6 seconds", (type, platforms) => {
    const hub = obstacleObject(type);
    expect([numberSetting(hub, "platforms"), numberSetting(hub, "radius"), numberSetting(hub, "every")]).toEqual([platforms, 3.5, 6]);
  });

  test.each([
    ['[{"kind": "obstacle", "type": "rotating_pots", "at": [0, 0, 0], "platforms": 8}]', "object 1: platforms should be 1 to 7 (how many go round)"],
    ['[{"kind": "obstacle", "type": "rotating_pots", "at": [0, 0, 0], "platforms": 2.5}]', "object 1: platforms should be 1 to 7"],
    ['[{"kind": "obstacle", "type": "rotating_pots", "at": [0, 0, 0], "radius": 0.5}]', "object 1: radius should be 1 to 10 (how far out they go round, in metres)"],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "radius": 2}]', /^object 1: a leaf has no radius$/],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("pushing blocks and platforms", () => {
  test("they push out every so many seconds, put off by an offset, as a spiked log; without them, as sunset vista's (60 frames) and near it (2.5 s, its platforms' 70 frames)", () => {
    const [block] = parseObjects('[{"kind": "obstacle", "type": "pushing_block", "at": [1, 2, 0], "every": 3, "offset": 1}]');
    expect([block.every, block.offset]).toEqual([3, 1]);
    expect(numberSetting(obstacleObject("pushing_block"), "every")).toBeCloseTo(2);
    expect(numberSetting(obstacleObject("pushing_platform"), "every")).toBe(2.5);
    expect(numberSetting(obstacleObject("short_pushing_platform"), "every")).toBe(2.5);
  });

  test.each(["pushing_block", "pushing_platform"])("a %s is an obstacle, with no path", (type) => {
    expect(parseObjects(`[{"kind": "obstacle", "type": "${type}", "at": [1, 2, 0], "raise": 1}]`))
      .toEqual([{ kind: "obstacle", obstacle: type, at: [1, 2, 0], raise: 1, stack: 1 }]);
    expect(() => parseObjects(`[{"kind": "obstacle", "type": "${type}", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]`))
      .toThrow(`a ${type} has no path`);
  });
});

describe("gates", () => {
  test("a gate can be turned (the way it falls), read back as written; 0 (towards the camera) without", () => {
    const [gate] = parseObjects('[{"kind": "obstacle", "type": "low_wide_gate", "at": [1, 2, 0], "rotation": 90}]');
    expect(gate.rotation).toBe(90);
    expect(parseObjects(formatObjects([gate]))).toEqual([gate]);
    expect(numberSetting(obstacleObject("tall_thin_gate"), "rotation")).toBe(0);
  });

  test.each(["tall_thin_gate", "low_wide_gate"])("a %s is an obstacle, with no path", (type) => {
    expect(parseObjects(`[{"kind": "obstacle", "type": "${type}", "at": [1, 2, 0]}]`))
      .toEqual([{ kind: "obstacle", obstacle: type, at: [1, 2, 0], raise: 0, stack: 1 }]);
    expect(() => parseObjects(`[{"kind": "obstacle", "type": "${type}", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]`))
      .toThrow(`a ${type} has no path`);
  });
});

describe("pillars", () => {
  test.each(["dropping_pillar", "sliding_pillar"])("a %s is an obstacle", (type) => {
    expect(parseObjects(`[{"kind": "obstacle", "type": "${type}", "at": [1, 2, 0], "raise": 1}]`))
      .toEqual([{ kind: "obstacle", obstacle: type, at: [1, 2, 0], raise: 1, stack: 1 }]);
  });

  test("a sliding pillar's speed goes up to 6 metres a second, and an enemy's up to 3 times its pace", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "sliding_pillar", "at": [0, 0, 0], "speed": 6}]')[0].speed).toBe(6);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "sliding_pillar", "at": [0, 0, 0], "speed": 6.5}]')).toThrow("object 1: speed should be 0.25 to 6");
    expect(() => parseObjects('[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "speed": 4}]')).toThrow("object 1: speed should be 0.25 to 3");
    expect([settingMax("speed", "sliding_pillar"), settingMax("speed", "crab")]).toEqual([6, 3]);
  });

  test("a sliding pillar can have a speed, in metres a second, read back as written; 1 without", () => {
    const [pillar] = parseObjects('[{"kind": "obstacle", "type": "sliding_pillar", "at": [1, 2, 0], "speed": 2}]');
    expect(pillar.speed).toBe(2);
    expect(parseObjects(formatObjects([pillar]))).toEqual([pillar]);
    expect(numberSetting(obstacleObject("sliding_pillar"), "speed")).toBe(1);
  });

  test("a rising pillar rises every so many seconds (4 without, near temple ruins' 127 frames), put off by an offset", () => {
    const [pillar] = parseObjects('[{"kind": "obstacle", "type": "rising_pillar", "at": [1, 2, 0], "every": 4, "offset": 1}]');
    expect([pillar.every, pillar.offset]).toEqual([4, 1]);
    expect(numberSetting(obstacleObject("rising_pillar"), "every")).toBe(4);
  });

  test("a rising pillar is an obstacle, with no path", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "rising_pillar", "at": [1, 2, 0]}]'))
      .toEqual([{ kind: "obstacle", obstacle: "rising_pillar", at: [1, 2, 0], raise: 0, stack: 1 }]);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "rising_pillar", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a rising_pillar has no path");
  });

  test("a sliding pillar can have a path, read back as written; a dropping one can't", () => {
    const [pillar] = parseObjects('[{"kind": "obstacle", "type": "sliding_pillar", "at": [1, 2, 0], "path": [[0, 0, 0], [0, 3, 0], [2, 3, 0]]}]');
    expect(pillar.path).toEqual([[0, 0, 0], [0, 3, 0], [2, 3, 0]]);
    expect(parseObjects(formatObjects([pillar]))).toEqual([pillar]);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "dropping_pillar", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow(/a dropping_pillar has no path$/);
  });

  test("a carrying platform can have a path, read back as written", () => {
    const [platform] = parseObjects('[{"kind": "obstacle", "type": "carrying_platform", "at": [1, 2, 0], "path": [[0, 0, 0], [6, 0, 0], [6, 4, 1]]}]');
    expect(platform.path).toEqual([[0, 0, 0], [6, 0, 0], [6, 4, 1]]);
    expect(parseObjects(formatObjects([platform]))).toEqual([platform]);
  });

  test("a carrying platform can have a speed, in metres a second up to 6, read back as written; temple ruins' 1.5 without", () => {
    const [platform] = parseObjects('[{"kind": "obstacle", "type": "carrying_platform", "at": [1, 2, 0], "speed": 3}]');
    expect(platform.speed).toBe(3);
    expect(parseObjects(formatObjects([platform]))).toEqual([platform]);
    expect(numberSetting(obstacleObject("carrying_platform"), "speed")).toBe(1.5);
    expect(settingMax("speed", "carrying_platform")).toBe(6);
  });

  // its own default is 1.5, so 1 (an enemy's default) is still written
  test("a carrying platform's speed of 1 is written, and read back as 1", () => {
    const platform = { ...obstacleObject("carrying_platform", { at: [1, 2, 0] }), speed: 1 };
    expect(formatObjects([platform])).toContain('"speed": 1}');
    expect(parseObjects(formatObjects([platform]))[0].speed).toBe(1);
  });
});

describe("bounce pads", () => {
  test("a bounce pad is an obstacle, with no path", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "bounce_pad", "at": [1, 2, 0]}]'))
      .toEqual([{ kind: "obstacle", obstacle: "bounce_pad", at: [1, 2, 0], raise: 0, stack: 1 }]);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "bounce_pad", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a bounce_pad has no path");
  });
});

describe("steam vents", () => {
  test("a steam vent is an obstacle, puffing every 3 seconds without an every (castle machinery's 90 frames), put off by an offset", () => {
    const [vent] = parseObjects('[{"kind": "obstacle", "type": "steam_vent", "at": [1, 2, 0], "every": 4, "offset": 1}]');
    expect([vent.every, vent.offset]).toEqual([4, 1]);
    expect(numberSetting(obstacleObject("steam_vent"), "every")).toBe(3);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "steam_vent", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a steam_vent has no path");
  });
});

describe("moving platforms", () => {
  test("a moving platform can have a path and a speed, in metres a second up to 6, read back as written; 2 without", () => {
    const [platform] = parseObjects('[{"kind": "obstacle", "type": "moving_platform", "at": [1, 2, 0], "path": [[0, 0, 0], [3, 0, 0]], "speed": 4}]');
    expect([platform.path, platform.speed]).toEqual([[[0, 0, 0], [3, 0, 0]], 4]);
    expect(parseObjects(formatObjects([platform]))).toEqual([platform]);
    expect(numberSetting(obstacleObject("moving_platform"), "speed")).toBe(2);
    expect(settingMax("speed", "moving_platform")).toBe(6);
  });
});

describe("dropping platforms", () => {
  test("a dropping platform is an obstacle, with no path, shaking 0.75 of a second before it drops (near sunset vista's 20 frames) and staying down 2 (its 60) without a shake and down", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "dropping_platform", "at": [1, 2, 0]}]'))
      .toEqual([{ kind: "obstacle", obstacle: "dropping_platform", at: [1, 2, 0], raise: 0, stack: 1 }]);
    expect(numberSetting(obstacleObject("dropping_platform"), "shake")).toBe(0.75);
    expect(numberSetting(obstacleObject("dropping_platform"), "down")).toBe(2);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "dropping_platform", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a dropping_platform has no path");
  });

  test("its shake and down are read back as written", () => {
    const [platform] = parseObjects('[{"kind": "obstacle", "type": "dropping_platform", "at": [1, 2, 0], "shake": 1.5, "down": 4}]');
    expect([platform.shake, platform.down]).toEqual([1.5, 4]);
    expect(parseObjects(formatObjects([platform]))).toEqual([platform]);
  });

  test.each([
    ['[{"kind": "obstacle", "type": "dropping_platform", "at": [0, 0, 0], "shake": 0.1}]', "object 1: shake should be 0.25 to 5 (the seconds it shakes before it drops)"],
    ['[{"kind": "obstacle", "type": "dropping_platform", "at": [0, 0, 0], "down": 11}]', "object 1: down should be 0.25 to 10 (the seconds it stays dropped)"],
    ['[{"kind": "obstacle", "type": "dropping_platform", "at": [0, 0, 0], "down": 0.2}]', "object 1: down should be 0.25 to 10"],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "shake": 1}]', /^object 1: a leaf has no shake$/],
  ])("refuses %s", (json, message) => {
    expect(() => parseObjects(json)).toThrow(message);
  });
});

describe("falling platforms", () => {
  test("a falling platform is an obstacle, with no path", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "falling_platform", "at": [1, 2, 0]}]'))
      .toEqual([{ kind: "obstacle", obstacle: "falling_platform", at: [1, 2, 0], raise: 0, stack: 1 }]);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "falling_platform", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a falling_platform has no path");
  });
});

describe("seesaws", () => {
  test("a seesaw is an obstacle, with no path", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "seesaw", "at": [1, 2, 0]}]'))
      .toEqual([{ kind: "obstacle", obstacle: "seesaw", at: [1, 2, 0], raise: 0, stack: 1 }]);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "seesaw", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a seesaw has no path");
  });
});

describe("timed planks", () => {
  test("a timed plank is an obstacle, with no path", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "timed_plank", "at": [1, 2, 0]}]'))
      .toEqual([{ kind: "obstacle", obstacle: "timed_plank", at: [1, 2, 0], raise: 0, stack: 1 }]);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "timed_plank", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a timed_plank has no path");
  });

  test("a timed plank breaks a delay after crash stands on it, in seconds, read back as written; 3 without", () => {
    const [plank] = parseObjects('[{"kind": "obstacle", "type": "timed_plank", "at": [1, 2, 0], "delay": 5}]');
    expect(plank.delay).toBe(5);
    expect(parseObjects(formatObjects([plank]))).toEqual([plank]);
    expect(numberSetting(obstacleObject("timed_plank"), "delay")).toBe(3);
  });
});

describe("breaking planks", () => {
  test("a breaking plank is an obstacle, with no path", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "breaking_plank", "at": [1, 2, 0]}]'))
      .toEqual([{ kind: "obstacle", obstacle: "breaking_plank", at: [1, 2, 0], raise: 0, stack: 1 }]);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "breaking_plank", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a breaking_plank has no path");
  });
});

describe("fire pits", () => {
  test("a fire pit is an obstacle, with no path", () => {
    expect(parseObjects('[{"kind": "obstacle", "type": "fire_pit", "at": [1, 2, 0]}]'))
      .toEqual([{ kind: "obstacle", obstacle: "fire_pit", at: [1, 2, 0], raise: 0, stack: 1 }]);
    expect(() => parseObjects('[{"kind": "obstacle", "type": "fire_pit", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]'))
      .toThrow("a fire_pit has no path");
  });

  test("a fire pit's flames come every so many seconds, put off by an offset, as a spiked log's pushes", () => {
    const [pit] = parseObjects('[{"kind": "obstacle", "type": "fire_pit", "at": [1, 2, 0], "every": 5, "offset": 2.5}]');
    expect(pit).toEqual({ kind: "obstacle", obstacle: "fire_pit", at: [1, 2, 0], raise: 0, stack: 1, every: 5, offset: 2.5 });
    expect(parseObjects(formatObjects([pit]))).toEqual([pit]);
  });

  test("without them, its flames come every 4 seconds (the great gate's 120 frames) with no offset", () => {
    const pit = obstacleObject("fire_pit");
    expect([numberSetting(pit, "every"), numberSetting(pit, "offset")]).toEqual([4, 0]);
  });
});

describe("spiked logs", () => {
  test.each(["rising_spiked_log", "falling_spiked_log"])("a %s is an obstacle, with no path", (type) => {
    expect(parseObjects(`[{"kind": "obstacle", "type": "${type}", "at": [1, 2, 0], "raise": 1}]`))
      .toEqual([{ kind: "obstacle", obstacle: type, at: [1, 2, 0], raise: 1, stack: 1 }]);
    expect(() => parseObjects(`[{"kind": "obstacle", "type": "${type}", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]`))
      .toThrow(`a ${type} has no path`);
  });

  test("a spiked log can push every so many seconds, its pushes put off by an offset in seconds, written and read back", () => {
    const [log] = parseObjects('[{"kind": "obstacle", "type": "rising_spiked_log", "at": [1, 2, 0], "every": 4.5, "offset": 1.5}]');
    expect(log).toEqual({ kind: "obstacle", obstacle: "rising_spiked_log", at: [1, 2, 0], raise: 0, stack: 1, every: 4.5, offset: 1.5 });
    expect(parseObjects(formatObjects([log]))).toEqual([log]);
  });

  test("without them, it pushes every 6 seconds (the great gate's 180 frames) with no offset, left out when written", () => {
    const log = obstacleObject("falling_spiked_log");
    expect([numberSetting(log, "every"), numberSetting(log, "offset")]).toEqual([6, 0]);
    expect(formatObjects([{ ...log, every: 6, offset: 0 }])).toContain('"at": [0, 0, 0]}');
  });

  test.each([
    ['[{"kind": "obstacle", "type": "rising_spiked_log", "at": [0, 0, 0], "every": 0.2}]', "object 1: every should be 0.25 to 20 (the seconds between its pushes or flames)"],
    ['[{"kind": "obstacle", "type": "falling_spiked_log", "at": [0, 0, 0], "every": 21}]', "object 1: every should be 0.25 to 20"],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "every": 5}]', /^object 1: a leaf has no every$/],
    ['[{"kind": "obstacle", "type": "rising_spiked_log", "at": [0, 0, 0], "offset": 21}]', "object 1: offset should be 0 to 20 (the seconds its pushes or flames are put off by)"],
    ['[{"kind": "obstacle", "type": "rising_spiked_log", "at": [0, 0, 0], "start": 0.5}]', /^object 1: a rising_spiked_log has no start$/],
    ['[{"kind": "obstacle", "type": "rising_spiked_log", "at": [0, 0, 0], "reverse": true}]', "object 1: a rising_spiked_log has no reverse"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("obstacle paths", () => {
  test("a leaf can have a path, written after its type and read back", () => {
    const path = [[0, 0, 0], [2, -3, 0.5]];
    const [leaf] = parseObjects(JSON.stringify([{ kind: "obstacle", type: "leaf", at: [1, 2, 0], path }]));
    expect(leaf.path).toEqual(path);
    expect(hasPath(leaf)).toBe(true);
    const text = formatObjects([leaf]);
    expect(text).toContain('"type": "leaf", "at": [1, 2, 0], "path": [[0, 0, 0], [2, -3, 0.5]]}');
    expect(parseObjects(text)).toEqual([leaf]);
  });

  test("a leaf without a path has one all the same (its drift), and a lily pad none", () => {
    const [leaf, pad] = parseObjects('[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0]}, {"kind": "obstacle", "type": "lily_pad", "at": [0, 0, 0]}]');
    expect(hasPath(leaf)).toBe(true);
    expect(hasPath(pad)).toBe(false);
    expect(hasNodes(pad)).toBe(false);
  });

  test.each([
    ['[{"kind": "obstacle", "type": "lily_pad", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]', /^object 1: a lily_pad has no path$/],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "path": [[0, 0, 0]]}]', "object 1: a path should be 2 to 20 nodes"],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "path": [[0, 0], [1, 0, 0]]}]', "object 1: a path's nodes should each be [x, y, z]"],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "speed": 2}]', "object 1: a leaf has no speed"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("mossy slides", () => {
  test("a mossy slide can have a length, angle and rotation, written after the rest and read back", () => {
    const [slide] = parseObjects('[{"kind": "obstacle", "type": "mossy_slide", "at": [1, 2, 0], "raise": 1, "length": 9.5, "angle": 20, "rotation": 135}]');
    expect(slide).toEqual({ kind: "obstacle", obstacle: "mossy_slide", at: [1, 2, 0], raise: 1, stack: 1, length: 9.5, angle: 20, rotation: 135 });
    const text = formatObjects([slide]);
    expect(text).toContain('"raise": 1, "length": 9.5, "angle": 20, "rotation": 135}');
    expect(parseObjects(text)).toEqual([slide]);
  });

  test("its length and angle are the great gate's short slide's without them, left out when written", () => {
    // 4 m (1600 units at scale 400) down a slope of 14 degrees
    const slide = obstacleObject("mossy_slide");
    expect([numberSetting(slide, "length"), numberSetting(slide, "angle"), numberSetting(slide, "rotation")]).toEqual([4, 14, 0]);
    expect(formatObjects([{ ...slide, length: 4, angle: 14, rotation: 0 }])).toContain('"at": [0, 0, 0]}');
  });

  test.each([
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "length": 5}]', /^object 1: a leaf has no length$/],
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "angle": 5}]', "object 1: unknown setting angle"],
    ['[{"kind": "obstacle", "type": "mossy_slide", "at": [0, 0, 0], "length": 1}]', "object 1: length should be 2 to 20 (how long it is, in metres)"],
    ['[{"kind": "obstacle", "type": "mossy_slide", "at": [0, 0, 0], "angle": 40}]', "object 1: angle should be 5 to 30 (how steeply it slopes, in degrees)"],
    ['[{"kind": "obstacle", "type": "mossy_slide", "at": [0, 0, 0], "rotation": 360}]', "object 1: rotation should be 0 to 359 (which way it slides down, from across the map, or falls, from towards the camera: degrees anticlockwise seen from above)"],
    ['[{"kind": "obstacle", "type": "leaf", "at": [0, 0, 0], "rotation": 90}]', /^object 1: a leaf has no rotation$/],
    ['[{"kind": "obstacle", "type": "mossy_slide", "at": [0, 0, 0], "path": [[0, 0, 0], [1, 0, 0]]}]', "object 1: a mossy_slide has no path"],
  ])("refuses %s", (text, message) => {
    expect(() => parseObjects(text)).toThrow(message);
  });
});

describe("reverse direction buttons", () => {
  test("rotating pots, platforms and pillars have one, as rolling stones and fish do", () => {
    const reversible = [
      obstacleObject("rotating_pots"),
      obstacleObject("rotating_platforms"),
      obstacleObject("rotating_pillars"),
      obstacleObject("rolling_stone"),
      enemyObject("fish"),
    ];
    reversible.forEach((object) => expect(reverseButtonTitle(object)).toBeTruthy());
  });

  test("a rotating obstacle's says its arrow shows which way it goes round", () => {
    expect(reverseButtonTitle(obstacleObject("rotating_pots"))).toBe("The arrow on its circle shows which way it goes round");
  });

  test("an obstacle that can't be reversed has none", () => {
    expect(reverseButtonTitle(obstacleObject("fire_pit"))).toBeUndefined();
  });
});

describe("cycles", () => {
  test.each([
    ['{"kind": "obstacle", "type": "rising_spiked_log", "at": [0, 0, 0], "every": 0.25}', "every"],
    ['{"kind": "obstacle", "type": "fire_pit", "at": [0, 0, 0], "every": 0.25}', "every"],
    ['{"kind": "obstacle", "type": "rotating_pillars", "at": [0, 0, 0], "every": 0.25}', "every"],
    ['{"kind": "enemy", "type": "bat", "at": [0, 0, 0], "delay": 0.25}', "delay"],
    ['{"kind": "obstacle", "type": "timed_plank", "at": [0, 0, 0], "delay": 0.25}', "delay"],
    ['{"kind": "obstacle", "type": "dropping_platform", "at": [0, 0, 0], "shake": 0.25}', "shake"],
    ['{"kind": "obstacle", "type": "dropping_platform", "at": [0, 0, 0], "down": 0.25}', "down"],
  ] as const)("anything on a cycle can go as short as a quarter of a second: %s", (json, setting) => {
    expect(parseObjects(`[${json}]`)[0][setting]).toBe(0.25);
  });
});

describe("? boxes' drops", () => {
  const question = (more = "") => `[{"kind": "box", "type": "question", "at": [0, 0, 0]${more}}]`;

  test("a ? box's drop is read as written", () => {
    expect(parseObjects(question(', "drop": "life"'))[0].drop).toBe("life");
    expect(parseObjects(question(', "drop": "wumpa"'))[0].drop).toBe("wumpa");
  });

  test("a ? box given by its subtype can have a drop", () => {
    expect(parseObjects('[{"kind": "box", "subtype": 10, "at": [0, 0, 0], "drop": "life"}]')[0].drop).toBe("life");
  });

  test("a ? box without a drop has none", () => {
    expect(parseObjects(question())[0].drop).toBeUndefined();
  });

  test("a life drop is written, and read back the same", () => {
    const [box] = parseObjects(question(', "drop": "life"'));
    expect(formatObjects([box])).toContain('"drop": "life"');
    expect(parseObjects(formatObjects([box]))).toEqual([box]);
  });

  test("a wumpa drop is left out, as a ? box drops wumpa without one", () => {
    const [box] = parseObjects(question(', "drop": "wumpa"'));
    expect(formatObjects([box])).not.toContain("drop");
  });

  test.each([
    ['[{"kind": "box", "type": "basic", "at": [0, 0, 0], "drop": "life"}]', /^object 1: only a \? box has a drop$/],
    [question(', "drop": "gem"'), /^object 1: drop should be wumpa or life$/],
    ['[{"kind": "enemy", "type": "crab", "at": [0, 0, 0], "drop": "life"}]', "object 1"],
  ])("refuses %s", (json, message) => {
    expect(() => parseObjects(json)).toThrow(message);
  });
});

describe("raisedSpot", () => {
  test("is where the object stands, lifted by its raise", () => {
    const box: LevelObject = { kind: "box", at: [1, 2, 3], raise: 0.5, stack: 1, box: "basic" };
    expect(raisedSpot(box)).toEqual([1, 2, 3.5]);
  });
});
