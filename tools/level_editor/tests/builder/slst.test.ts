import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { describe, expect, test } from "vitest";
import { PAGE_SIZE } from "../../builder/levelFiles";
import { POLY_IDS_MAX, polyId, slstChange, slstEntry, slstFitsPage, slstItems, zoneSlst } from "../../builder/slst";
import type { BuiltPolygon } from "../../builder/worldGeometry";
import type { WorldVertex } from "../../builder/worldMeshes";
import type { Vec3 } from "../../builder/vectors";
import { slstDecode, slstWalk, slstWords } from "./slstDecoder";

const range = (start: number, end: number, step = 1) => {
  const values = [];
  for (let value = start; step > 0 ? value < end : value > end; value += step) {
    values.push(value);
  }
  return values;
};

// a world mesh of one triangle with these corners, not offset
function triangleMesh(corners: Vec3[]): { vertices: WorldVertex[]; polygons: BuiltPolygon[]; zOffset: number } {
  const vertices = corners.map((at): WorldVertex => ({ at, colour: [0, 0, 0] }));
  const polygon: BuiltPolygon = {
    corners: [0, 1, 2],
    texinfo: 0,
    page: 0,
    twoSided: false,
  };
  return { vertices, polygons: [polygon], zOffset: 0 };
}

describe("sort lists", () => {
  // three polygons whose far edges (towards +z) are at z 100, 500 and 900; the
  // camera moves along -z from 1000 to 600 in steps of 200
  const POLY_ZMAX = [100, 500, 900];
  const CAMERA_ZS = [1000, 800, 600];

  test("full lists at the ends, and changes between", () => {
    // LevelUpdate copies item 0 at the first point and item N at the last (N points), and steps between with items 1..N-1
    const items = slstItems([POLY_ZMAX], CAMERA_ZS, 200, 50);
    expect(items.length).toBe(CAMERA_ZS.length + 1);
    expect(items.map((item) => slstWords(item).type & 1)).toEqual([0, 1, 1, 0]);
  });

  test("each point lists only polygons in front of the camera", () => {
    // in front for the whole step to the next point: zmax < cam z - step - near
    const items = slstItems([POLY_ZMAX], CAMERA_ZS, 200, 50);
    const ids = [0, 1, 2].map((index) => polyId(0, index));
    const expected = [ids.slice(0, 2), ids.slice(0, 2), ids.slice(0, 1)];
    expect(slstWalk(items)).toEqual(expected);
    expect(slstWalk(items, false)).toEqual(expected);
  });

  test("walking the path either way gives each point's list", () => {
    // polygons coming into view and leaving it, in runs longer than a node holds (16)
    const zmax = range(0, 300).map((z) => z * 10);
    const zmid = range(0, 300).map((z) => (z * 37) % 300);
    const cameras = range(3500, 600, -170);
    const items = slstItems([zmax, zmax.slice(0, 40)], cameras, 170, 50, [zmid, zmid.slice(0, 40)]);
    const expected = cameras.map((camera) => slstWords(slstItems([zmax, zmax.slice(0, 40)], [camera], 170, 50, [zmid, zmid.slice(0, 40)])[0]).words);
    expect(slstWalk(items)).toEqual(expected);
    expect(slstWalk(items, false)).toEqual(expected);
  });

  test("changes go both ways", () => {
    const ids = range(1, 200);
    const everyOther = (step: number) => ids.filter((_, index) => index % step === 0);
    const cases = [
      [[], ids.slice(0, 30)], [ids.slice(0, 30), []], [ids.slice(0, 50), ids.slice(10, 60)], [everyOther(2), everyOther(3)],
      [[...ids.slice(5, 40), ...ids.slice(90, 120)], [...ids.slice(0, 20), ...ids.slice(30, 100), ...ids.slice(150)]], [ids, ids],
    ];
    for (const [before, after] of cases) {
      const item = slstChange(before, after);
      expect(slstDecode(item, before, true)).toEqual(after);
      expect(slstDecode(item, after, false)).toEqual(before);
    }
  });

  test("a long path fits in a page", () => {
    const zmax = range(0, 4000).map((z) => z * 8);
    const items = slstItems([zmax], range(32000, 0, -128), 128, 50);
    expect(items.reduce((sum, item) => sum + item.length, 0)).toBeLessThan(PAGE_SIZE / 2);
  });

  test("it lists polygons farthest first", () => {
    // the game draws a list in order with no depth test, so a near wall has to come after what's behind it
    const items = slstItems([[500, 100], [500]], [1000], 200, 50, [[250, 50], [500]]);
    expect(slstWords(items[0]).words).toEqual([polyId(0, 1), polyId(0, 0), polyId(1, 0)]);
  });

  test("a list of more polygons than the game holds keeps the nearest", () => {
    // one camera's first and last lists are the same, stored once, so the entry fits a page; smallest z is farthest
    const worlds = [0, 1, 2, 3, 4].map((world) => Array(4000).fill(world * 100));
    const ids = slstWords(slstItems(worlds, [1000], 200, 50)[0]).words;
    expect(ids.length).toBe(POLY_IDS_MAX);
    expect(ids.filter((id) => id >> 12 === 4).length).toBe(4000); // all of the nearest world
    expect(ids.filter((id) => id >> 12 === 0).length).toBeLessThan(4000); // not all of the farthest
  });

  test("a sort list cut to fit a page reaches as far all along the path", () => {
    // 4000 polygons just ahead of the camera and 16000 far beyond them, more than a page holds: each list keeps
    // those within the same distance of its camera, not the nearest so many (which would cut at the same far
    // polygon, reaching further as the camera moves), so the level is drawn as far ahead everywhere
    const worlds = [range(30000, 34000), ...range(0, 4).map((world) => range(world * 4000, (world + 1) * 4000))];
    const zOf = (id: number) => worlds[id >> 12][id & 0xfff];
    const cameras = range(40000, 31900, -500);
    const lists = slstWalk(slstItems(worlds, cameras, 500, 50));
    const farthest = lists.map((list, index) => cameras[index] - Math.min(...list.map(zOf)));
    expect(Math.max(...farthest) - Math.min(...farthest)).toBeLessThanOrEqual(4);
  });

  test("a sort list that fits a page reaches everything", () => {
    expect(slstEntry([POLY_ZMAX], CAMERA_ZS, 200, 50).reach).toBe(Infinity);
  });

  test("a sort list cut to fit a page says how far ahead it reaches", () => {
    const worlds = [range(30000, 34000), ...range(0, 4).map((world) => range(world * 4000, (world + 1) * 4000))];
    const zOf = (id: number) => worlds[id >> 12][id & 0xfff];
    const cameras = range(40000, 31900, -500);
    const { items, reach } = slstEntry(worlds, cameras, 500, 50);
    const farthest = slstWalk(items).map((list, index) => cameras[index] - Math.min(...list.map(zOf)));
    expect(reach).toBeLessThan(Infinity);
    farthest.forEach((distance) => expect(distance).toBeLessThanOrEqual(reach));
    expect(Math.max(...farthest)).toBeGreaterThan(reach - 600);
  });

  test("a sort list too big for a page lists fewer polygons, more than 4095", () => {
    // a first list of POLY_IDS_MAX ids and a last of 16000 are more than a page holds
    const worlds = [0, 1, 2, 3, 4].map((world) => Array(4000).fill(world * 100));
    const items = slstItems(worlds, [1000, 300], 50, 50);
    expect(slstFitsPage(items)).toBe(true);
    expect(slstWords(items[0]).words.length).toBeGreaterThan(4095);
    expect(slstWords(items[0]).words.length).toBeLessThan(POLY_IDS_MAX);
  });

  test("a sort list whose item table takes it past a page doesn't fit", () => {
    const items = range(0, 1500).map((index) => { const item = Buffer.alloc(40); item.writeUInt16LE(index); return item; });
    expect(slstFitsPage(items)).toBe(false);
  });

  test("identical sort list items take their room once", () => {
    const item = Buffer.alloc(40000, 1);
    expect(slstFitsPage([item, item])).toBe(true);
  });

  test("it lists as many polygons as the game holds", () => {
    const slstH = readFileSync(fileURLToPath(new URL("../../../../src/slst.h", import.meta.url)), "utf8");
    const line = slstH.split(/\r?\n/).find((candidate) => candidate.startsWith("#define SLST_CUSTOM_POLY_IDS"))!;
    expect(Number(line.split(/\s+/)[2])).toBe(POLY_IDS_MAX);
  });

  test("a change is written as a wide change, item type 3", () => {
    expect(slstWords(slstChange([1, 2], [2, 3])).type).toBe(3);
  });

  describe("the wide changes the game's tests apply (tests/slst_wide_cases.h)", () => {
    const cases = readFileSync(fileURLToPath(new URL("../../../../tests/slst_wide_cases.h", import.meta.url)), "utf8");
    const array = (name: string) => cases.match(new RegExp(`${name}\\[\\] = \\{([^}]*)\\}`))![1].split(",").map(Number);
    const prefix = range(0, Number(cases.match(/#define SLST_WIDE_LONG_PREFIX (\d+)/)![1]));

    test("the short case is written as the game reads it", () => {
      expect(slstWords(slstChange(array("short_before"), array("short_after"))).words).toEqual(array("short_change"));
    });

    test("the case past 4095 is written as the game reads it", () => {
      const before = [...prefix, ...array("long_before")];
      const after = [...prefix, ...array("long_after")];
      expect(slstWords(slstChange(before, after)).words).toEqual(array("long_change"));
    });
  });

  test("a block of polygons coming into view together is one run", () => {
    const before = range(0, 100);
    const after = [...before.slice(0, 50), ...range(500, 520), ...before.slice(50)];
    expect(slstWords(slstChange(before, after)).words).toEqual([0, 1, 50, 20, ...range(500, 520)]);
  });

  test("a polygon coming into view alone is its place flagged and its id", () => {
    const before = range(0, 10);
    const after = [...before.slice(0, 5), 99, ...before.slice(5)];
    expect(slstWords(slstChange(before, after)).words).toEqual([0, 1, 0x8000 | 5, 99]);
  });

  test("a change reaches places past 4095", () => {
    // the game's own changes give a place in 12 bits; a custom level's lists go past it
    const full = range(0, 6000);
    const after = [...full.slice(0, 5000), 7000, ...full.slice(5000, -1)];
    const item = slstChange(full, after);
    expect(slstDecode(item, full, true)).toEqual(after);
    expect(slstDecode(item, after, false)).toEqual(full);
  });

  test("a zone's list takes in the next zone's meshes", () => {
    // the next zone is further along -z, so its meshes are offset by -16384 in this zone's frame, and come first
    const triangle = triangleMesh([[0, 0, 1000], [8, 0, 1000], [0, 0, 1008]]);
    const items = zoneSlst([triangle, { ...triangle, zOffset: -16384 }], [[0, 0, 3000]], 200).items;
    expect(slstWords(items[0]).words).toEqual([polyId(1, 0), polyId(0, 0)]);
  });

  test("a polygon the camera never sees is in no list, though it's in front of the camera", () => {
    const { vertices, polygons: [seen] } = triangleMesh([[0, 0, 1000], [8, 0, 1000], [0, 0, 1008]]);
    const mesh = { vertices, polygons: [{ ...seen, unseenByGameCamera: true }, seen], zOffset: 0 };
    const items = zoneSlst([mesh], [[0, 0, 3000]], 200).items;
    expect(slstWords(items[0]).words).toEqual([polyId(0, 1)]);
  });

  test("a camera looking steeply down lists the floor reaching back under it", () => {
    // a floor triangle from z 2000 to 3500, the camera 1930 above it at z 3000:
    // level, the triangle reaches behind it; tilted 54 degrees down, it's all in front
    const meshes = [triangleMesh([[0, 0, 2000], [800, 0, 2000], [0, 0, 3500]])];
    const cameras: [number, number, number][] = [[0, 1930, 3000]];
    expect(slstWords(zoneSlst(meshes, cameras, 128).items[0]).words).toEqual([]);
    expect(slstWords(zoneSlst(meshes, cameras, 128, (54 * Math.PI) / 180).items[0]).words).toEqual([polyId(0, 0)]);
  });

  test("a camera looking down draws a floor first, before a raised top just beyond it along the route", () => {
    // the top 800 up with its middle at z 990, the floor at its foot with its middle at z 1010:
    // looking down 45 degrees, the floor is further along the view
    const top = triangleMesh([[0, 800, 960], [800, 800, 1000], [0, 800, 1010]]);
    const floor = triangleMesh([[0, 0, 1000], [800, 0, 1010], [0, 0, 1020]]);
    const items = zoneSlst([top, floor], [[0, 3000, 4000]], 128, Math.PI / 4).items;
    expect(slstWords(items[0]).words).toEqual([polyId(1, 0), polyId(0, 0)]);
  });

  test("a camera looking down leaves out what is above and behind it", () => {
    const items = zoneSlst([triangleMesh([[0, 2400, 3200], [800, 2400, 3200], [0, 2400, 3500]])], [[0, 1930, 3000]], 128, (54 * Math.PI) / 180).items;
    expect(slstWords(items[0]).words).toEqual([]);
  });

  describe("a side view", () => {
    // two triangles 2000 in front of a camera at x 0: one in front of it, one far to its right
    const near = triangleMesh([[0, 0, 1000], [8, 0, 1000], [0, 0, 1008]]);
    const farRight = triangleMesh([[20000, 0, 1000], [20008, 0, 1000], [20000, 0, 1008]]);
    const camera: Vec3 = [0, 0, 3000];

    test("leaves out polygons too far left or right of the camera to be on screen", () => {
      expect(slstWords(zoneSlst([near, farRight], [camera], 200, 0, true).items[0]).words).toEqual([polyId(0, 0)]);
    });

    test("lists them again as the camera comes alongside", () => {
      const items = zoneSlst([near, farRight], [camera, [20000, 0, 3000]], 200, 0, true).items;
      expect(slstWords(items[items.length - 1]).words).toEqual([polyId(1, 0)]);
    });

    test("places a neighbouring zone's meshes by their offset along x", () => {
      const pulledIn = { ...farRight, xOffset: -20000 };
      expect(slstWords(zoneSlst([pulledIn], [camera], 200, 0, true).items[0]).words).toEqual([polyId(0, 0)]);
    });

    test("sees further either side the further away a polygon is", () => {
      // 4000 to the right: off screen at 2000 in front, on it at 20000 in front
      const close = triangleMesh([[4000, 0, 1000], [4008, 0, 1000], [4000, 0, 1008]]);
      const distant = triangleMesh([[4000, 0, -17000], [4008, 0, -17000], [4000, 0, -16992]]);
      expect(slstWords(zoneSlst([close, distant], [camera], 200, 0, true).items[0]).words).toEqual([polyId(1, 0)]);
    });
  });

  test("behind crash, a polygon far to the side is still listed", () => {
    const near = triangleMesh([[0, 0, 1000], [8, 0, 1000], [0, 0, 1008]]);
    const farRight = triangleMesh([[20000, 0, 1000], [20008, 0, 1000], [20000, 0, 1008]]);
    expect(slstWords(zoneSlst([near, farRight], [[0, 0, 3000]], 200).items[0]).words).toEqual([polyId(0, 0), polyId(1, 0)]);
  });
});
