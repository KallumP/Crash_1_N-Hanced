import { existsSync } from "node:fs";
import { fileURLToPath } from "node:url";
import { describe, expect, test } from "vitest";
import { LAB_ASSISTANT_REACH, throwFlags } from "../../src/labAssistantThrow";
import { BAT_SWOOP, FISH_LEAP, LEAF_DRIFT, leafDriftShares, LEADER_BATS_FLIGHT, leaderBatsGap, pillarSlideShares } from "../../src/coords";
import type { EnemyType, LevelObject, ObstacleType } from "../../src/objects";
import { DEFAULT_SKY, type Sky } from "../../src/sky";
import { DEFAULT_CAMERA } from "../../src/camera";
import { enemyObject, expectNear, obstacleObject } from "../helpers";
import { readCameraPath, readZoneHeader, readZoneRect } from "./zoneReaders";
import { BASE_LEVEL } from "../../builder/baseLevel";
import { BOX_HEIGHT, BOX_TYPE, ENEMY_ENTITIES, LEADER_BAT, OBSTACLE_ENTITIES, ENTITY_INIT_FLAGS, entityId, entityPath, entityPosition, entityType, STONE_FAR_END, WARP_PAD } from "../../builder/entities";
import { EID_NONE, stringToEid } from "../../builder/entryIds";
import type { RgbImage } from "../../builder/images";
import { ENTRY_SLST, ENTRY_WGEO, ENTRY_ZDAT, entriesById, PAGE_SOUNDS, PAGE_TEXTURE, readLevel, type Entry, type Level } from "../../builder/levelFiles";
import { CORE_EXEC_SLOTS } from "../../builder/cutLevel";
import { donorObject, OBJECT_DONORS, objectDonorObjects } from "../../builder/donorObjects";
import type { Vec3 } from "../../builder/vectors";
import { LID_TEST, makeMap, type MapOptions } from "../../builder/makeMap";
import { FOLLOW_CAM_MODE } from "../../builder/paths";
import { CAM_LEAD, CAM_OFFSET, SIDE_CAMERA_DROP } from "../../builder/route";
import { colour5551 } from "../../builder/tpage";
import {
  levelEntity,
  STONE_TRACK_LIFT,
  stoneTrack,
  warpPadBase,
} from "../../builder/templates";
import { readWorldHeader, readWorldPolygon, readWorldVertex, TEXINFOS_AT } from "../../builder/worldGeometry";
import { zoneEntities, zoneOrigin, zoneWorldEids } from "../../builder/zones";

const STONE_RGB: [number, number, number] = [90, 90, 100];
const stone = (): RgbImage => ({ width: 32, height: 32, rgb: new Uint8Array(32 * 32 * 3).map((_, index) => STONE_RGB[index % 3]) });

// a map as blender exports it: a floor 8 m by 16 m, a wall, and a spawn marker
const MAP_OBJ = `o Floor
v -4 0 -8
v -4 0 8
v 4 0 8
v 4 0 -8
f 1 2 3 4
o Wall
v 4 0 -8
v 4 2 -8
v 4 2 8
v 4 0 8
f 5 6 7 8
o Spawn
v 0 1 5
v 0.1 1 5
v 0 1.1 5
f 9 10 11
`;
const TEXTURED_OBJ = MAP_OBJ.replace("o Floor\n", "o Floor\nusemtl stone\n").replace("o Wall\n", "o Wall\nusemtl plain\n");
// a floor 100 m long: 40000 units at the default scale, so 3 zones of 16384
const LONG_OBJ = "o Floor\nv -4 0 -50\nv -4 0 50\nv 4 0 50\nv 4 0 -50\nf 1 2 3 4\n";

const STREAMS = fileURLToPath(new URL("../../../../streams", import.meta.url));
const hasBase = existsSync(`${STREAMS}/${BASE_LEVEL.file}.nsd`);
const N_SANITY_BEACH = 0x9;
const hasBeach = existsSync(`${STREAMS}/s0000009.nsd`);
const hasGreatGate = existsSync(`${STREAMS}/s0000012.nsd`); // the great gate (0x12)
const hasBoulderDash = existsSync(`${STREAMS}/s0000013.nsd`); // boulder dash (0x13)
const hasRoadToNowhere = existsSync(`${STREAMS}/s0000014.nsd`); // road to nowhere (0x14)
const hasFumbling = existsSync(`${STREAMS}/s000002a.nsd`); // fumbling in the dark (0x2a)
const hasUpTheCreek = existsSync(`${STREAMS}/s0000018.nsd`); // up the creek (0x18)
const hasSunsetVista = existsSync(`${STREAMS}/s0000023.nsd`); // sunset vista (0x23)
const hasLostCity = existsSync(`${STREAMS}/s0000020.nsd`); // the lost city (0x20)
const hasStormyAscent = existsSync(`${STREAMS}/s0000022.nsd`); // stormy ascent (0x22)
const hasTempleRuins = existsSync(`${STREAMS}/s000001c.nsd`); // temple ruins (0x1c)
const hasHeavyMachinery = existsSync(`${STREAMS}/s0000006.nsd`); // heavy machinery (0x6)
const hasTheLab = existsSync(`${STREAMS}/s0000029.nsd`); // the lab (0x29)

// a model's texture infos, after its header's poly count, scale and texinfo count (src/gfx.c's
// TgeoOnLoad): a textured one (colour word bit 31) is its colour, texture page and region, else its colour
function textureInfos(model: Entry): { colour: number; page?: number }[] {
  const header = model.items[0];
  const infos: { colour: number; page?: number }[] = [];
  for (let at = 20; at + 4 <= header.length;) {
    const colour = header.readUInt32LE(at);
    if (colour >>> 31) {
      infos.push({ colour, page: header.readUInt32LE(at + 4) });
      at += 12;
    } else {
      infos.push({ colour });
      at += 4;
    }
  }
  return infos;
}
const hasToxicWaste = existsSync(`${STREAMS}/s0000007.nsd`); // toxic waste (0x7)
const hasCortexPower = existsSync(`${STREAMS}/s0000003.nsd`); // cortex power (0x3)
const hasCastleMachinery = existsSync(`${STREAMS}/s0000037.nsd`); // castle machinery (0x37)
const hasSlipperyClimb = existsSync(`${STREAMS}/s000002e.nsd`); // slippery climb (0x2e)

const readOtherLevel = (lid: number) => readLevel(STREAMS, lid);

// a reader of other levels that notes which it reads
function recordingReader() {
  const read: number[] = [];
  const readEach = (lid: number) => {
    read.push(lid);
    return readLevel(STREAMS, lid);
  };
  return { read, readOtherLevel: readEach };
}

const object = (kind: LevelObject["kind"], at: [number, number, number], more: Partial<LevelObject> = {}): LevelObject =>
  ({ kind, at, raise: 0, stack: 1, ...more });
const box = (at: [number, number, number], subtype: number, more: Partial<LevelObject> = {}) => object("box", at, { box: subtype, ...more });
// an enemy at blender (1, 2, 0), on the floor, unless more moves it
const enemy = (type: EnemyType, more: Partial<LevelObject> = {}) => enemyObject(type, { at: [1, 2, 0], ...more });
// and an obstacle there
const obstacle = (type: ObstacleType, more: Partial<LevelObject> = {}) => obstacleObject(type, { at: [1, 2, 0], ...more });

// blender (1, 2, 0), where enemy() puts an enemy, in the zone at scale 256: the floor's
// corner is a cell (128) in from the zone's, and its top is at 128
const SPOT_IN_ZONE: Vec3 = [1408, 128, 1664];
const [SPOT_X, FLOOR_Y, SPOT_Z] = SPOT_IN_ZONE;

// how far each point of a path is from the one before
const stepLengths = (points: Vec3[]) => points.slice(1).map((point, index) => Math.hypot(...point.map((value, axis) => value - points[index][axis])));

const soundEidsOf = (level: Level) => level.pages.filter((page) => page.type === PAGE_SOUNDS).flatMap((page) => page.entries.map(({ eid }) => eid));
// every texture page's and every entry's eid in the level, as often as it's there
const everyEidOf = (level: Level) => level.pages.flatMap((page) => (page.type === PAGE_TEXTURE ? [page.eid] : page.entries.map(({ eid }) => eid)));

interface Built {
  level: Level;
  entries: Map<number, Entry>;
  zone: Entry;
}

describe.skipIf(!hasBase)("making a level from a map", () => {
  const base = hasBase ? readLevel(STREAMS, BASE_LEVEL.lid) : null!;

  function make(text = MAP_OBJ, options: MapOptions = {}): Built {
    const level = makeMap(base, text, options);
    const entries = entriesById(level);
    return { level, entries, zone: entries.get(level.nsd.ldat.zoneSpawn)! };
  }

  // the test map at scale 256 with objects, reading other levels from the streams
  const build = (objects: LevelObject[] = [], more: MapOptions = {}) => make(MAP_OBJ, { scale: 256, objects, readOtherLevel, ...more });

  const headerOf = (zone: Entry) => readZoneHeader(zone.items[0]);
  const cameraPathOf = (zone: Entry) => readCameraPath(zone.items[headerOf(zone).pathsIndex]);
  const zoneZ = (zone: Entry) => readZoneRect(zone.items[1]).at[2];
  const crashAt = (zone: Entry) => entityPosition(zoneEntities(zone)[0]);
  const zonesOf = ({ entries }: Built) => [...entries.values()].filter((entry) => entry.type === ENTRY_ZDAT)
    .sort((first, second) => zoneZ(second) - zoneZ(first)); // from the start (+z)
  const warpPads = (built: Built) => zonesOf(built).flatMap((zone) =>
    zoneEntities(zone).filter((item) => entityType(item).join() === WARP_PAD.join()).map((item) => ({ zone, at: entityPosition(item) })));
  const boxes = (zone: Entry) => zoneEntities(zone).filter((item) => entityType(item)[0] === BOX_TYPE)
    .map((item) => ({ subtype: entityType(item)[1], id: entityId(item), at: entityPosition(item) }));
  const texturePages = (level: Level) => level.pages.filter((page) => page.type === PAGE_TEXTURE);
  const firstWorld = ({ entries, zone }: Built) => entries.get(zoneWorldEids(zone)[0])!;
  const polygonsOf = (world: Entry) => {
    const count = readWorldHeader(world.items[0]).polygonCount;
    const bytesAt = (index: number) => world.items[1].subarray(8 * index, 8 * index + 8);
    return Array.from({ length: count }, (_, index) => readWorldPolygon(bytesAt(index)));
  };

  const isOfType = (item: Buffer, type: readonly number[]) => entityType(item).join() === type.join();
  const enemies = (zone: Entry) => zoneEntities(zone)
    .filter((item) => Object.values(ENEMY_ENTITIES).some((type) => isOfType(item, type)))
    .map((item) => ({ type: entityType(item), id: entityId(item), path: entityPath(item), initFlagA: item.readInt16LE(ENTITY_INIT_FLAGS) }));
  // the zone's rolling stones, as enemies() has the enemies
  const stones = (zone: Entry) => zoneEntities(zone)
    .filter((item) => isOfType(item, OBSTACLE_ENTITIES.rolling_stone))
    .map((item) => ({ type: entityType(item), id: entityId(item), path: entityPath(item), initFlagA: item.readInt16LE(ENTITY_INIT_FLAGS) }));
  const enemyOfType = (zone: Entry, type: readonly number[]) => enemies(zone).find((placed) => placed.type.join() === type.join())!;
  // the init flags a, b and c of the zone's first entity of a type
  const initFlagsOf = (zone: Entry, type: readonly number[]) => {
    const item = zoneEntities(zone).find((entity) => isOfType(entity, type))!;
    return [0, 1, 2].map((flag) => item.readInt16LE(ENTITY_INIT_FLAGS + 2 * flag));
  };

  const worldsOf = ({ entries, zone }: Built) => zoneWorldEids(zone).map((eid) => entries.get(eid)!);
  // every world vertex, relative to the zone
  const worldVertices = (built: Built) => worldsOf(built).flatMap((world) => {
    const header = readWorldHeader(world.items[0]);
    const origin = zoneOrigin(built.zone);
    return Array.from({ length: header.vertexCount }, (_, index) =>
      readWorldVertex(world.items[2].subarray(8 * index, 8 * index + 8)).at.map((value, axis) => value + header.origin[axis] - origin[axis]));
  });

  test("a plain map is one zone holding only crash", () => {
    const built = make();
    const { level, zone } = built;
    expect(level.nsd.ldat.lid).toBe(LID_TEST);
    const { pathsIndex, pathCount, entityCount } = headerOf(zone);
    expect([pathCount, entityCount]).toEqual([1, 1]);
    expect(entityType(zone.items[pathsIndex + 1])).toEqual([0, 0]); // crash
    expect(level.nsd.ldat.execMap.filter((eid) => eid !== EID_NONE).length).toBe(CORE_EXEC_SLOTS.length);
    const entriesOfType = (type: number) => [...built.entries.values()].filter((entry) => entry.type === type).length;
    expect([entriesOfType(ENTRY_ZDAT), entriesOfType(ENTRY_SLST)]).toEqual([1, 1]);
    expect(entriesOfType(ENTRY_WGEO)).toBe(zone.items[0].readUInt32LE(0));
  });

  test("the map's faces become its world meshes", () => {
    const built = build();
    expect(readWorldHeader(firstWorld(built).items[0]).polygonCount).toBeGreaterThan(4); // floor and wall, sliced
    const vertices = worldVertices(built);
    const extentAlong = (axis: number) => Math.max(...vertices.map((vertex) => vertex[axis])) - Math.min(...vertices.map((vertex) => vertex[axis]));
    // as wide and long as the floor (8 m by 16 m) and as high as the wall (2 m), at scale 256
    expect([0, 1, 2].map(extentAlong)).toEqual([8 * 256, 2 * 256, 16 * 256]);
  });

  test("a level has jungle rollers' music and its instruments", () => {
    const { entries } = make();
    expect(["So0cM", "I00cN", "I01cN", "I02cN", "I03cN"].every((name) => entries.has(stringToEid(name)))).toBe(true);
  });

  // the camera's path as level.cfg's camera settings make it (route.test.ts has the sums)
  const cameraPathFor = (camera?: MapOptions["camera"]) => cameraPathOf(build([], { camera }).zone);

  test("a larger camera distance puts the camera further back and higher", () => {
    const usual = cameraPathFor();
    const far = cameraPathFor({ distance: 2, angle: 42, view: "behind" });
    expect(far.followHeight).toBeGreaterThan(usual.followHeight);
    expect(far.points[0][1]).toBeGreaterThan(usual.points[0][1]); // higher above the floor
    expect(far.zoom).toBeGreaterThan(usual.zoom); // further behind crash along its path
  });

  test("a steeper camera angle keeps the camera nearer behind crash", () => {
    expect(cameraPathFor({ distance: 1, angle: 70, view: "behind" }).zoom).toBeLessThan(cameraPathFor().zoom); // and higher up
  });

  test("a steeper camera angle tilts the camera further down", () => {
    const USUAL_ANGLE = 42;
    const USUAL_TILT = -181; // n. sanity beach's
    const ANGLE_UNITS = 4096; // a whole turn, in the game's angles
    const tiltOf = (angle: number) => cameraPathFor({ distance: 1, angle, view: "behind" }).points[0][3];
    expect(tiltOf(USUAL_ANGLE)).toBe(USUAL_TILT);
    expect(tiltOf(USUAL_ANGLE + 18)).toBe(USUAL_TILT - Math.round((18 * ANGLE_UNITS) / 360));
  });

  test("the camera path uses the follow camera", () => {
    const { zone } = make();
    expect(cameraPathOf(zone).camMode).toBe(FOLLOW_CAM_MODE);
  });

  test("crash starts on the ground at the spawn marker", () => {
    const [x, y, z] = crashAt(build().zone);
    // the floor's corner is at the zone's corner plus a cell of margin
    expectNear(x, 128 + 4 * 256, 16); // the marker's middle, on multiples of 8
    expect(z).toBe(128 + 5 * 256 + 8 * 256);
    expect(y).toBeGreaterThan(128);
    expect(y).toBeLessThanOrEqual(128 + 128);
  });

  test("a spawn object puts crash where it is", () => {
    // blender (2, -3, 0) is the .obj's (2, 0, 3): on the floor, away from the marker
    const [x, y, z] = crashAt(build([object("spawn", [2, -3, 0])]).zone);
    expectNear([x, z], [128 + 6 * 256, 128 + 11 * 256], 16);
    expect(y).toBeGreaterThan(128);
    expect(y).toBeLessThanOrEqual(128 + 128);
  });

  test("a raised spawn object puts crash in the air", () => {
    const [, y] = crashAt(build([object("spawn", [2, -3, 1.5], { raise: 0.25 })]).zone);
    expectNear(y, 128 + 1.75 * 256 + 100, 8); // the floor's at 128; crash is kept 100 up
  });

  test("an end object puts a warp pad where it is, with its code", () => {
    // blender (-2, 4, 0) is the .obj's (-2, 0, -4)
    const built = build([object("end", [-2, 4, 0])]);
    const [pad] = warpPads(built);
    expect(warpPads(built).length).toBe(1);
    expect(pad.zone.eid).toBe(built.zone.eid);
    expectNear([pad.at[0], pad.at[2]], [128 + 2 * 256, 128 + 4 * 256], 16);
    expect(pad.at[1]).toBe(128); // on the floor's top
    expect(entityType(zoneEntities(built.zone)[0])).toEqual([0, 0]); // crash stays first
    expect(built.entries.has(built.level.nsd.ldat.execMap[WARP_PAD[0]])).toBe(true);
  });

  test("every end object gets its own warp pad", () => {
    const pads = warpPads(build([object("end", [-2, 4, 0]), object("end", [2, 4, 0])]));
    expect(new Set(pads.map(({ at }) => at[0])).size).toBe(2);
  });

  test("every end object has the warp pad's base under it", () => {
    const built = build([object("end", [-2, 4, 0.5]), object("end", [2, 4, 0.5])]);
    const twoSided = polygonsOf(firstWorld(built)).filter((polygon) => polygon.twoSided);
    expect(twoSided.length).toBe(2 * warpPadBase(base).polygons.length);
  });

  test("raise lifts the warp pad", () => {
    const [pad] = warpPads(build([object("end", [-2, 4, 0], { raise: 0.25 })]));
    expect(pad.at[1]).toBe(128 + 64);
  });

  test("without an end object there's no warp pad", () => {
    expect(warpPads(build())).toEqual([]);
  });

  test("an end object has the warp pad's base under it", () => {
    const built = build([object("end", [-2, 4, 0.5])]);
    const pages = readWorldHeader(firstWorld(built).items[0]).pages;
    const plainPages = readWorldHeader(firstWorld(build()).items[0]).pages;
    const basePage = pages.find((page) => !plainPages.includes(page));
    expect(basePage).toBeDefined();
    expect(texturePages(built.level).map(({ eid }) => eid)).toContain(basePage);
  });

  test("the warp pad's base is drawn from both sides", () => {
    const built = build([object("end", [-2, 4, 0.5])]);
    const twoSided = polygonsOf(firstWorld(built)).filter((polygon) => polygon.twoSided);
    expect(twoSided.length).toBe(warpPadBase(base).polygons.length);
  });

  test("the map's own polygons are drawn from their front only", () => {
    const polygons = polygonsOf(firstWorld(build()));
    expect(polygons.filter((polygon) => polygon.twoSided)).toEqual([]);
  });

  test("a box goes where it is", () => {
    // blender (1, 2, 0) is the .obj's (1, 0, -2); the game draws a box half a box along +x and +z
    // from where it's kept, so it's kept that far back for its middle to be at at
    const [placed] = boxes(build([box([1, 2, 0], 6)]).zone);
    expect(placed.subtype).toBe(6);
    expectNear([placed.at[0], placed.at[2]], [SPOT_X - BOX_HEIGHT / 2, SPOT_Z - BOX_HEIGHT / 2], 16);
    expect(placed.at[1]).toBe(FLOOR_Y);
  });

  test("a rolling stone's start and reverse set where in its cycle it starts", () => {
    // its init flag a counts through its cycle there and back (seen in the game): STONE_FAR_END
    // x start rolling forward, twice that less it rolling back; its path is the same either
    // way (rolling -x, so it spins the right way)
    const placed = (more: Partial<LevelObject>) => stones(build([obstacle("rolling_stone", more)]).zone)[0];
    const flags = [{}, { start: 1 }, { start: 0.5 }, { start: 0.5, reverse: true }, { start: 1, reverse: true }, { reverse: true }]
      .map((more) => placed(more).initFlagA);
    const halfWay = STONE_FAR_END / 2;
    expect(flags).toEqual([0, STONE_FAR_END, halfWay, 2 * STONE_FAR_END - halfWay, STONE_FAR_END, 0]);
    expect(placed({ start: 0.5, reverse: true }).path).toEqual(placed({}).path);
  });

  test("an enemy is placed where it is, with an id of its own", () => {
    const built = build([enemy("plant"), box([2, 2, 0], 2)]);
    const [plant] = enemies(built.zone);
    expect(plant.type).toEqual(ENEMY_ENTITIES.plant);
    expect(plant.path.length).toBe(1);
    expectNear(plant.path[0], SPOT_IN_ZONE, 16);
    expect(plant.path[0][1]).toBe(FLOOR_Y);
    expect(plant.id).not.toBe(boxes(built.zone)[0].id);
  });

  describe.skipIf(!hasTempleRuins || !hasBoulderDash)("rising pillars, from temple ruins", () => {
    // temple ruins' PoPlC isn't boulder dash's (its dropping and sliding pillars'), so it moves to slot 13 as PoPTC
    test("a rising pillar is temple ruins' PoPlC subtype 6, moved to its own slot, with its pillar, rising 1600 from its spot", () => {
      const { level, entries, zone } = build([obstacle("rising_pillar"), obstacle("dropping_pillar", { at: [1, 6, 0] })]);
      expect(OBSTACLE_ENTITIES.rising_pillar).toEqual([13, 6]);
      expect(level.nsd.ldat.execMap[13]).toBe(stringToEid("PoPTC"));
      expect(level.nsd.ldat.execMap[11]).toBe(stringToEid("PoPlC"));
      expect(entries.has(stringToEid("PlUsG"))).toBe(true);
      const path = entityPath(zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.rising_pillar))!);
      expect(path.length).toBe(9);
      expectNear(path[0], SPOT_IN_ZONE, 16);
      expectNear(path[8], [SPOT_IN_ZONE[0], SPOT_IN_ZONE[1] + 1600, SPOT_IN_ZONE[2]], 16);
    });
  });

  describe.skipIf(!hasTempleRuins)("carrying platforms, from temple ruins", () => {
    const carryPath = (more: Partial<LevelObject> = {}) => {
      const { zone } = build([obstacle("carrying_platform", more)]);
      return entityPath(zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.carrying_platform))!);
    };

    test("a carrying platform is temple ruins' PoPlC subtype 3, moved as a rising pillar's, with its own model", () => {
      const { level, entries } = build([obstacle("carrying_platform")]);
      expect(OBSTACLE_ENTITIES.carrying_platform).toEqual([13, 3]);
      expect(level.nsd.ldat.execMap[13]).toBe(stringToEid("PoPTC"));
      expect(entries.has(stringToEid("PlPsG"))).toBe(true);
      expect(entries.has(stringToEid("PlUsG"))).toBe(false);
    });

    test("without a path, it carries crash 6 m straight across the map (at scale 256: 1536), as many points as temple ruins' first", () => {
      const path = carryPath();
      expect(path.length).toBe(25);
      expectNear(path[0], SPOT_IN_ZONE, 16);
      expectNear(path.at(-1)!, [SPOT_IN_ZONE[0] + 1536, SPOT_IN_ZONE[1], SPOT_IN_ZONE[2]], 16);
    });

    test("with a path, it carries crash along its nodes", () => {
      const path = carryPath({ path: [[0, 0, 0], [0, 4, 0], [2, 4, 1]] });
      expectNear(path[0], SPOT_IN_ZONE, 16);
      expectNear(path.at(-1)!, [SPOT_IN_ZONE[0] + 512, SPOT_IN_ZONE[1] + 256, SPOT_IN_ZONE[2] - 1024], 16);
    });

    // its init flag A is its step along its path a frame (30 a second), in 256ths of a point (its
    // code's own 51 without): its 24 steps' 6144 over the frames its path's length takes at its
    // speed, in metres a second (at scale 256)
    const platform = (more: object) => zoneEntities(build([obstacle("carrying_platform", more as Partial<LevelObject>)]).zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.carrying_platform))!;
    test.each([
      { more: {}, step: 51 },                                                  // 6 m at 1.5 m/s: 120 frames, temple ruins' own pace
      { more: { path: [[0, 0, 0], [0, 4, 0]], speed: 2 }, step: 102 },         // 4 m at 2 m/s: 60 frames
      { more: { path: [[0, 0, 0], [0, 20, 0]], speed: 0.25 }, step: 3 },       // 20 m at 0.25 m/s: 2400 frames
    ] as const)("a carrying platform ($more) steps $step 256ths of a point a frame, not turned by it", ({ more, step }) => {
      const placed = platform(more);
      expect(placed.readInt16LE(ENTITY_INIT_FLAGS)).toBe(step);
      expect(placed.readUInt16LE(4) & 1).toBe(1);
    });
  });

  describe.skipIf(!hasTempleRuins)("rotating pillars, from temple ruins", () => {
    // temple ruins' RuiOC subtype 0: a hub its pillars go round, moved with the slamming walls
    test("rotating pillars are temple ruins' RuiOC subtype 0, in the slamming walls' slot (6), at their spot, with their pillar (Ra1sG)", () => {
      const { level, entries, zone } = build([obstacle("rotating_pillars")]);
      expect(OBSTACLE_ENTITIES.rotating_pillars).toEqual([6, 0]);
      expect(level.nsd.ldat.execMap[6]).toBe(stringToEid("RuiWC"));
      expect(entries.has(stringToEid("Ra1sG"))).toBe(true);
      const hub = zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.rotating_pillars))!;
      expectNear(entityPath(hub)[0], SPOT_IN_ZONE, 16);
      expect(hub.readUInt16LE(4) & 1).toBe(1);
    });

    // init flag A: the radius, in 400s of game units (4 m at scale 256: 1024, so 3); B: its turn
    // in degrees a second, less than 0 the way temple ruins' first goes; C: its code's preset,
    // for how many go round (10: 4, 0: 5, 11: 8, 1: 9)
    test.each([
      { more: {}, flags: [3, -18, 0] },
      { more: { radius: 8, every: 10, reverse: true, platforms: 8 }, flags: [5, 36, 11] },
      { more: { platforms: 4 }, flags: [3, -18, 10] },
      { more: { platforms: 9, radius: 1 }, flags: [1, -18, 1] },
    ])("rotating pillars ($more) have their radius, turn and count in their init flags", ({ more, flags }) => {
      const { zone } = build([obstacle("rotating_pillars", more as Partial<LevelObject>)]);
      expect(initFlagsOf(zone, OBSTACLE_ENTITIES.rotating_pillars)).toEqual(flags);
    });

    test("a level with rotating pillars and slamming walls shares their code", () => {
      const { level } = build([obstacle("rotating_pillars"), obstacle("slamming_walls", { at: [1, 10, 0] })]);
      expect(level.nsd.ldat.execMap[6]).toBe(stringToEid("RuiWC"));
    });
  });

  describe.skipIf(!hasTempleRuins)("slamming walls, from temple ruins", () => {
    // temple ruins' RuiOC isn't sunset vista's (the bats'), so it moves to slot 6 as RuiWC
    test("slamming walls are temple ruins' RuiOC subtypes 7 (the right half) and 8 (the left), moved to their own slot, 1200 either side of the spot, sliding in to meet there", () => {
      const { level, entries, zone } = build([obstacle("slamming_walls")]);
      expect(OBSTACLE_ENTITIES.slamming_walls).toEqual([6, 7]);
      expect(level.nsd.ldat.execMap[6]).toBe(stringToEid("RuiWC"));
      expect(["RcRsG", "RcLsG"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      const half = (subtype: number) => zoneEntities(zone).find((item) => isOfType(item, [6, subtype]))!;
      const [right, left] = [entityPath(half(7)), entityPath(half(8))];
      expectNear(right[0], [SPOT_IN_ZONE[0] + 1200, SPOT_IN_ZONE[1], SPOT_IN_ZONE[2]], 16);
      expectNear(left[0], [SPOT_IN_ZONE[0] - 1200, SPOT_IN_ZONE[1], SPOT_IN_ZONE[2]], 16);
      expectNear(right.at(-1)!, SPOT_IN_ZONE, 16);
      expectNear(left.at(-1)!, SPOT_IN_ZONE, 16);
    });

    // each takes two entities, one a half, so six halves need six ids
    test("three slamming walls' six halves each have their own entity id", () => {
      const walls = [2, 6, 10].map((z) => obstacle("slamming_walls", { at: [1, 2, z] }));
      const { entries } = build(walls);
      const ids = zonesOf({ entries } as Built).flatMap((zone) => zoneEntities(zone))
        .filter((item) => isOfType(item, [6, 7]) || isOfType(item, [6, 8])).map((item) => entityId(item));
      expect(ids.length).toBe(6);
      expect(new Set(ids).size).toBe(6);
      expect(ids).not.toContain(0);
    });

    // its code spawns its pieces (CHLD, opcode 0x8a, the type in bits 12-17) of its
    // own type, 42 in temple ruins: moved, they're of the walls' slot
    test("slamming walls' code spawns its pieces in its own slot", () => {
      const code = build([obstacle("slamming_walls")]).entries.get(stringToEid("RuiWC"))!.items[1];
      const words = Array.from({ length: code.length / 4 }, (_, index) => code.readUInt32LE(index * 4));
      const spawnedTypes = words.filter((word) => word >>> 24 === 0x8a).map((word) => (word >>> 12) & 0x3f);
      expect(spawnedTypes).not.toContain(42);
      expect(spawnedTypes.filter((type) => type === 6).length).toBe(9);
    });
  });

  describe.skipIf(!hasTempleRuins)("slamming walls' sides", () => {
    // each half has faces on three sides only (temple ruins' are set in its corridor's walls), so
    // they're drawn from both sides (no_cull in their texture infos' colour words), as are a bat's (the same code's)
    test.each([
      { with: "alone", objects: () => [obstacle("slamming_walls")] },
      { with: "a bat", objects: () => [obstacle("slamming_walls"), enemy("bat", { at: [1, 8, 0] })] },
    ])("with slamming walls $with, the walls' halves (RcLsG, RcRsG) are drawn from both sides", ({ objects }) => {
      const { entries, level } = build(objects());
      const pages = texturePages(level).map(({ eid }) => eid);
      ["RcLsG", "RcRsG"].forEach((name) => {
        const infos = textureInfos(entries.get(stringToEid(name))!);
        expect(infos.every(({ colour }) => (colour & (1 << 28)) !== 0)).toBe(true);
        expect(infos.every(({ page }) => page === undefined || pages.includes(page))).toBe(true);
      });
    });
  });

  describe.skipIf(!hasTempleRuins)("slamming walls' timing", () => {
    // init flag A: the frames between slams (90 without one: 3 s); B: the frames into them it starts, on both halves
    test.each([
      { more: {}, flags: [90, 0] },
      { more: { every: 4, offset: 1 }, flags: [120, 90] },
    ])("slamming walls ($more) have their slams' timing in both halves' init flags", ({ more, flags }) => {
      const { zone } = build([obstacle("slamming_walls", more)]);
      const halves = zoneEntities(zone).filter((item) => isOfType(item, [6, 7]) || isOfType(item, [6, 8]));
      expect(halves.length).toBe(2);
      halves.forEach((half) => {
        expect([half.readInt16LE(ENTITY_INIT_FLAGS), half.readInt16LE(ENTITY_INIT_FLAGS + 2)]).toEqual(flags);
        expect(half.readUInt16LE(4) & 1).toBe(1);
      });
    });
  });

  describe.skipIf(!hasTempleRuins)("rising pillars' timing", () => {
    // init flag A: the frames a rise and fall takes (120 without one: 4 s);
    // B: how far through it the pillar is, in 256ths (ahead), so an offset puts it behind
    test.each([
      { more: {}, flags: [120, 0] },
      { more: { every: 4, offset: 1 }, flags: [120, 192] },
      { more: { every: 3, offset: 1.5 }, flags: [90, 128] },
    ])("a rising pillar ($more) has its rise's timing in its init flags, not turned by them", ({ more, flags }) => {
      const { zone } = build([obstacle("rising_pillar", more)]);
      const [pillar] = zoneEntities(zone).filter((item) => isOfType(item, OBSTACLE_ENTITIES.rising_pillar));
      expect([pillar.readInt16LE(ENTITY_INIT_FLAGS), pillar.readInt16LE(ENTITY_INIT_FLAGS + 2)]).toEqual(flags);
      expect(pillar.readUInt16LE(4) & 1).toBe(1);
    });
  });

  describe.skipIf(!hasTempleRuins)("snakes, from temple ruins", () => {
    test("a snake is temple ruins' cobra, in its own exec slot, at its spot", () => {
      const [snake] = enemies(build([enemy("snake")]).zone);
      expect(snake.type).toEqual([ENEMY_ENTITIES.snake[0], 1]);
      expect(snake.path.length).toBe(1);
      expectNear(snake.path[0], SPOT_IN_ZONE, 16);
    });

    test("a level with a snake has temple ruins' cobra and its models, and jungle rollers' plant", () => {
      const { level, entries } = build([enemy("snake"), enemy("plant", { at: [-1, 4, 0] })]);
      const { execMap } = level.nsd.ldat;
      expect([execMap[ENEMY_ENTITIES.plant[0]], execMap[ENEMY_ENTITIES.snake[0]]]).toEqual([stringToEid("PlanC"), stringToEid("SnakC")]);
      expect(["JuPsG", "JuPsV", "JupsV", "JuPcG"].every((name) => entries.has(stringToEid(name)))).toBe(true);
    });
  });

  describe("badgers", () => {
    const placedPath = (more: Partial<LevelObject> = {}) => enemies(build([enemy("badger", more)]).zone)[0].path;
    const JUNGLE_ROLLERS_BADGER_STEP = 400;

    test("a badger is jungle rollers' badger spawner", () => {
      const [placed] = enemies(build([enemy("badger")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.badger);
      expect(placed.initFlagA).toBe(levelEntity(base, ...ENEMY_ENTITIES.badger).readInt16LE(ENTITY_INIT_FLAGS));
    });

    test("by default badgers run along the route towards the spawn, centred on their spot, in jungle rollers' steps", () => {
      const run = placedPath().slice(0, -1);
      run.forEach(([x, y]) => expectNear([x, y], [SPOT_X, FLOOR_Y], 8));
      expect(run[0][2]).toBeLessThan(run.at(-1)![2]); // the spawn is the +z way
      expectNear((run[0][2] + run.at(-1)![2]) / 2, SPOT_Z, 8);
      stepLengths(run).forEach((step) => expectNear(step, JUNGLE_ROLLERS_BADGER_STEP, 8));
    });

    test("a badger's count goes into its init flag c", () => {
      expect(initFlagsOf(build([enemy("badger", { count: 6 })]).zone, ENEMY_ENTITIES.badger)[2]).toBe(6);
    });

    test("badgers dive away below the end of their path", () => {
      const BADGER_DIVE = 1160; // as jungle rollers' badgers
      const [last, dive] = placedPath().slice(-2);
      expect(dive).toEqual([last[0], last[1] - BADGER_DIVE, last[2]]);
    });

    test("badgers run their own path in jungle rollers' steps, longer the faster they are", () => {
      const path: Vec3[] = [[0, 2, 0], [0, -2, 0]]; // 4 m: 1024 units at scale 256
      const [normal, fast] = [placedPath({ path }), placedPath({ path, speed: 2.5 })].map((points) => points.slice(0, -1));
      expect([normal.length, fast.length]).toEqual([4, 2]); // steps of 341 and 1024
      stepLengths(normal).forEach((step) => expectNear(step, 1024 / 3, 8));
      stepLengths(fast).forEach((step) => expectNear(step, 1024, 8));
    });
  });

  test("a level with a badger has jungle rollers' badger code, model and animation", () => {
    const { level, entries } = build([enemy("badger")]);
    expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.badger[0]]).toBe(stringToEid("PillC"));
    expect(["Pi10G", "Pi10V"].every((name) => entries.has(stringToEid(name)))).toBe(true);
  });

  test("rolling stones' tracks get a world mesh of their own", () => {
    const track = stoneTrack(base);
    const withStones = build([obstacle("rolling_stone"), obstacle("rolling_stone", { at: [-1, 4, 0] })]);
    const without = build();
    expect(worldsOf(withStones).length).toBe(worldsOf(without).length + 1);
    const tracksMesh = readWorldHeader(worldsOf(withStones).at(-1)!.items[0]);
    expect(tracksMesh.polygonCount).toBe(2 * track.polygons.length);
  });

  test("a rolling stone rolls jungle rollers' path, centred over its spot on its lifted track", () => {
    const track = stoneTrack(base);
    const [placed] = stones(build([obstacle("rolling_stone")]).zone);
    expect(placed.type).toEqual(OBSTACLE_ENTITIES.rolling_stone);
    // the track's floor is lifted over the spot, under the path's middle
    const start = [SPOT_X - track.path[5][0], FLOOR_Y + STONE_TRACK_LIFT - track.floor, SPOT_Z - track.path[5][2]];
    expect(placed.path.length).toBe(track.path.length);
    placed.path.forEach((point, index) => expectNear(point, track.path[index].map((value, axis) => start[axis] + value), 8));
  });

  describe.skipIf(!hasBeach)("crabs, from n. sanity beach", () => {
    test("by default a crab walks n. sanity beach's crab path, centred on its spot", () => {
      const beachPath = entityPath(levelEntity(readLevel(STREAMS, N_SANITY_BEACH), ...ENEMY_ENTITIES.crab));
      const middle = beachPath[Math.floor(beachPath.length / 2)];
      const [placed] = enemies(build([enemy("crab")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.crab);
      expect(placed.path.length).toBe(beachPath.length);
      placed.path.forEach((point, index) => expectNear(point, SPOT_IN_ZONE.map((value, axis) => value + beachPath[index][axis] - middle[axis]), 8));
    });

    test("a level with a crab has its code, model, texture page and sounds", () => {
      const { level, entries } = build([enemy("crab")]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.crab[0]]).toBe(stringToEid("CrabC"));
      expect(entries.has(stringToEid("Cr19G"))).toBe(true);
      expect(texturePages(level).some((page) => page.eid === stringToEid("Ju49T"))).toBe(true);
      expect(soundEidsOf(level)).toContain(stringToEid("CC19A"));
    });

    test("two crabs bring each of their entries once", () => {
      const twoCrabs = build([enemy("crab"), enemy("crab", { at: [-1, 4, 0] })]);
      expect(enemies(twoCrabs.zone).length).toBe(2);
      const everyEid = everyEidOf(twoCrabs.level);
      expect(everyEid.length).toBe(new Set(everyEid).size);
    });

    test("a level without crabs has none of their code", () => {
      expect(build().level.nsd.ldat.execMap[ENEMY_ENTITIES.crab[0]]).toBe(EID_NONE);
    });

    test("a crab walks its own path, raised with it, in equal steps", () => {
      const [placed] = enemies(build([enemy("crab", { raise: 0.5, path: [[0, 0, 0], [2, 0, 0.25]] })]).zone);
      expect(placed.path.length).toBe(6); // 516 units (2 m across, 0.25 m up) in 5 steps
      stepLengths(placed.path).forEach((step) => expectNear(step, 103.2, 8));
      // raised 0.5 m is 128 higher, its end 64 higher again
      expectNear(placed.path[0], [SPOT_X, FLOOR_Y + 128, SPOT_Z], 8);
      expectNear(placed.path[5], [SPOT_X + 512, FLOOR_Y + 192, SPOT_Z], 8);
    });

    test("a crab without other levels to take it from is an error", () => {
      expect(() => build([enemy("crab")], { readOtherLevel: undefined })).toThrow(/crab/);
    });
  });

  describe.skipIf(!hasBeach)("turtles, from n. sanity beach", () => {
    test("by default a turtle walks n. sanity beach's turtle path, straightened along the route and centred on its spot", () => {
      const beachPath = entityPath(levelEntity(readLevel(STREAMS, N_SANITY_BEACH), ...ENEMY_ENTITIES.turtle));
      const middle = beachPath[Math.floor(beachPath.length / 2)];
      const [placed] = enemies(build([enemy("turtle")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.turtle);
      expect(placed.path.length).toBe(beachPath.length);
      // it walks back and forth, so either way round
      const alongTheRoute = [...placed.path].sort((first, second) => first[2] - second[2]);
      alongTheRoute.forEach((point, index) => {
        expect(point[0]).toBe(placed.path[0][0]);
        expect(point[1]).toBe(placed.path[0][1]);
        expectNear(point, [SPOT_X, FLOOR_Y, SPOT_Z + beachPath[index][2] - middle[2]], 8);
      });
    });

    test("a level with a turtle has its code, models, texture page and sounds", () => {
      const { level, entries } = build([enemy("turtle")]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.turtle[0]]).toBe(stringToEid("TurtC"));
      expect(["Tu19G", "Tu49G", "Tu19V", "Tu59V"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(texturePages(level).some((page) => page.eid === stringToEid("Ju49T"))).toBe(true);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(["Tbo9A", "Tup9A", "Tfl9A"].map(stringToEid)));
    });

    test("a level with a crab and a turtle has what they share once", () => {
      const both = build([enemy("turtle"), enemy("crab", { at: [-1, 4, 0] })]);
      expect(enemies(both.zone).map(({ type }) => type)).toEqual(expect.arrayContaining([ENEMY_ENTITIES.turtle, ENEMY_ENTITIES.crab]));
      const everyEid = everyEidOf(both.level);
      expect(everyEid.filter((eid) => eid === stringToEid("Ju49T")).length).toBe(1);
      expect(everyEid.filter((eid) => eid === stringToEid("fli0A")).length).toBe(1);
      expect(everyEid.length).toBe(new Set(everyEid).size);
    });

    test("a turtle walks through its own path's nodes in equal steps", () => {
      const lPath: Vec3[] = [[0, 0, 0], [0, 2, 0], [2, 2, 0]]; // 2 m along the route, then 2 m across: 1024 units at scale 256
      const [placed] = enemies(build([enemy("turtle", { path: lPath })]).zone);
      expect(placed.path.length).toBe(11); // 10 steps of 102.4
      const [start, corner, end] = [placed.path[0], placed.path[5], placed.path[10]];
      expectNear(start, SPOT_IN_ZONE, 8);
      expectNear(corner[0], start[0], 8);
      expectNear(Math.abs(corner[2] - start[2]), 512, 8);
      expectNear(Math.abs(end[0] - corner[0]), 512, 8);
      expectNear(end[2], corner[2], 8);
      placed.path.forEach((point) => expectNear(point[1], FLOOR_Y, 8));
    });

    test("a faster turtle's path points are further apart", () => {
      const path: Vec3[] = [[0, 0, 0], [4, 0, 0]]; // 4 m across: 1024 units at scale 256
      const placedAt = (speed?: number) => enemies(build([enemy("turtle", { path, speed })]).zone)[0].path;
      const [normal, fast, slow] = [placedAt(), placedAt(2), placedAt(0.5)];
      expect([normal.length, fast.length, slow.length]).toEqual([11, 6, 21]); // steps of 102.4, 204.8 and 51.2
      stepLengths(fast).forEach((step) => expectNear(step, 204.8, 8));
      stepLengths(slow).forEach((step) => expectNear(step, 51.2, 8));
      expectNear(fast[5][0], normal[10][0], 8);
    });

    test("a turtle without other levels to take it from is an error", () => {
      expect(() => build([enemy("turtle")], { readOtherLevel: undefined })).toThrow(/turtle/);
    });
  });

  // a piece of code's instructions (by its name) in the level built with objects
  const builtCode = (objects: LevelObject[], code: string) => build(objects).entries.get(stringToEid(code))!.items[1];
  // and in the level an enemy is taken from, as patched for custom levels (donorObjects.test.ts has the patches)
  const patchedDonorCode = (type: EnemyType, code: string) => {
    const donor = readOtherLevel(OBJECT_DONORS[type]!.lid);
    const entries = objectDonorObjects(new Map([[type, donor]])).flatMap((object) => object.entries);
    return entries.find(({ eid }) => eid === stringToEid(code))!.items[1];
  };

  describe.skipIf(!hasUpTheCreek)("river plants and fish, from up the creek", () => {
    test("a level with a river plant has up the creek's river code, models, animations and sounds", () => {
      const { level, entries } = build([enemy("blue_river_plant")]);
      const { execMap } = level.nsd.ldat;
      expect([execMap[ENEMY_ENTITIES.blue_river_plant[0]], execMap[55]]).toEqual([stringToEid("RivOC"), stringToEid("WateC")]);
      expect(["RV1fG", "Rv1fG", "RF1fG", "RV1fV", "Rv1fV", "RF1fV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(["FJufA", "FSpfA"].map(stringToEid)));
    });

    test.each(["blue_river_plant", "green_river_plant"] as const)("a %s stands at its spot", (type) => {
      const [placed] = enemies(build([enemy(type)]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES[type]);
      expect(placed.path.length).toBe(1);
      expectNear(placed.path[0], SPOT_IN_ZONE, 16);
    });

    test("a fish leaps from its spot", () => {
      const [placed] = enemies(build([enemy("fish")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.fish);
      expectNear(placed.path[0], SPOT_IN_ZONE, 16);
    });

    test("a reversed fish leaps the other way across the map", () => {
      const [placed] = enemies(build([enemy("fish", { reverse: true })]).zone);
      const [first, last] = [placed.path[0], placed.path.at(-1)!];
      expect(last.map((value, axis) => value - first[axis])).toEqual([-1600, 0, 0]);
    });

    test("a fish's leap is the one the editor draws", () => {
      const [placed] = enemies(build([enemy("fish")]).zone);
      const [x0, y0] = placed.path[0];
      expect(placed.path.map(([x, y]) => [x - x0, y - y0])).toEqual(FISH_LEAP);
    });

    test("a level's river code is up the creek's as patched for custom levels", () => {
      expect(builtCode([enemy("green_river_plant")], "RivOC")).toEqual(patchedDonorCode("green_river_plant", "RivOC"));
    });

    test("a level with both river plants and a fish reads up the creek once", () => {
      const reader = recordingReader();
      const objects = [enemy("blue_river_plant"), enemy("green_river_plant", { at: [-1, 4, 0] }), enemy("fish", { at: [1, 6, 0] })];
      build(objects, { readOtherLevel: reader.readOtherLevel });
      expect(reader.read).toEqual([0x18]);
    });
  });

  describe.skipIf(!hasUpTheCreek)("lily pads and leaves, from up the creek", () => {
    // the zone's obstacles of a type: their paths, relative to their first point
    const obstaclePaths = (zone: Entry, type: ObstacleType) => zoneEntities(zone)
      .filter((item) => isOfType(item, OBSTACLE_ENTITIES[type]))
      .map((item) => entityPath(item));
    const fromFirst = (path: Vec3[]) => path.map((point) => point.map((value, axis) => value - path[0][axis]));

    test("a level with only obstacles has up the creek's river code", () => {
      const { level, entries } = build([obstacle("lily_pad")]);
      expect(level.nsd.ldat.execMap[OBSTACLE_ENTITIES.lily_pad[0]]).toBe(stringToEid("RivOC"));
      expect(entries.get(stringToEid("RivOC"))!.items[1]).toEqual(patchedDonorCode("fish", "RivOC"));
    });

    test("a lily pad sinks from its spot, down up the creek's first lily pad's path", () => {
      const [path] = obstaclePaths(build([obstacle("lily_pad")]).zone, "lily_pad");
      expectNear(path[0], SPOT_IN_ZONE, 16);
      expect(path.length).toBe(21);
      expect(fromFirst(path).at(-1)).toEqual([0, -384, 0]);
    });

    test("a leaf drifts from its spot, along up the creek's first leaf's path", () => {
      const [path] = obstaclePaths(build([obstacle("leaf")]).zone, "leaf");
      expectNear(path[0], SPOT_IN_ZONE, 16);
      expect(path.length).toBe(13);
      expect(fromFirst(path).at(-1)).toEqual([400, 0, 2400]);
    });

    test("a leaf starts drifting as soon as it spawns", () => {
      const [, , startsWithin] = initFlagsOf(build([obstacle("leaf")]).zone, OBSTACLE_ENTITIES.leaf);
      expect(startsWithin).toBe(0);
    });

    test("a leaf with a path of its own starts drifting as soon as it spawns", () => {
      const leaf = obstacle("leaf", { path: [[0, 0, 0], [4, 0, 0]] });
      const [, , startsWithin] = initFlagsOf(build([leaf]).zone, OBSTACLE_ENTITIES.leaf);
      expect(startsWithin).toBe(0);
    });

    test("a leaf starts its drift at its first node, half way round", () => {
      const [, startShare] = initFlagsOf(build([obstacle("leaf")]).zone, OBSTACLE_ENTITIES.leaf);
      expect(startShare).toBe(128);
    });

    test("a leaf's drift is the one the editor draws", () => {
      const [path] = obstaclePaths(build([obstacle("leaf")]).zone, "leaf");
      expect(fromFirst(path).map(([x, , z]) => [x, z])).toEqual(LEAF_DRIFT);
    });

    test("a leaf with a path drifts along its nodes, its points as far along as its own drift's", () => {
      // 4 m along blender +x (the game's +x) at scale 256, so its drift's 13
      // points spread over 1024 units with its own easing (bunched at the ends)
      const [path] = obstaclePaths(build([obstacle("leaf", { path: [[0, 0, 0], [4, 0, 0]] })]).zone, "leaf");
      expect(path.length).toBe(LEAF_DRIFT.length);
      expectNear(path[0], SPOT_IN_ZONE, 16);
      expectNear(path[12], [SPOT_X + 1024, FLOOR_Y, SPOT_Z], 16);
      const shares = path.map(([x]) => (x - path[0][0]) / 1024);
      leafDriftShares().forEach((share, point) => expectNear(shares[point], share, 0.01));
    });

    test("a leaf's path bends where its nodes do", () => {
      const [path] = obstaclePaths(build([obstacle("leaf", { path: [[0, 0, 0], [2, 0, 0], [2, 2, 0]] })]).zone, "leaf");
      const corner = path.find(([x, , z]) => Math.abs(x - (SPOT_X + 512)) < 40 && Math.abs(z - SPOT_Z) > 40);
      expect(corner).toBeDefined(); // past the corner it turns along the map
      expectNear(path[12], [SPOT_X + 512, FLOOR_Y, SPOT_Z - 512], 16);
    });

    test("a raised obstacle is raised", () => {
      const [path] = obstaclePaths(build([obstacle("lily_pad", { raise: 1 })]).zone, "lily_pad");
      expectNear(path[0][1], FLOOR_Y + 256, 16); // 1 m at scale 256
    });

    test("a level with obstacles and river enemies reads up the creek once", () => {
      const reader = recordingReader();
      build([enemy("fish"), obstacle("lily_pad", { at: [-1, 4, 0] }), obstacle("leaf", { at: [1, 6, 0] })], { readOtherLevel: reader.readOtherLevel });
      expect(reader.read).toEqual([0x18]);
    });

    test("an obstacle without other levels to take it from is an error", () => {
      expect(() => build([obstacle("leaf")], { readOtherLevel: undefined })).toThrow(/leaf/);
    });
  });

  describe.skipIf(!hasGreatGate)("wooden pillars, from the great gate", () => {
    test("a level with a wooden peg has the great gate's totem code (WalOC), and its models", () => {
      const { level, entries } = build([obstacle("wooden_peg")]);
      expect(level.nsd.ldat.execMap[OBSTACLE_ENTITIES.wooden_peg[0]]).toBe(stringToEid("WalOC"));
      expect(["WP1iG", "WS1iG"].every((name) => entries.has(stringToEid(name)))).toBe(true);
    });

    test("a wooden peg stands at its spot", () => {
      const placed = zoneEntities(build([obstacle("wooden_peg")]).zone).filter((item) => isOfType(item, OBSTACLE_ENTITIES.wooden_peg));
      expect(placed.length).toBe(1);
      const path = entityPath(placed[0]);
      expect(path.length).toBe(1);
      expectNear(path[0], SPOT_IN_ZONE, 16);
    });

    test("a level with wooden pillars and natives reads the great gate once", () => {
      const reader = recordingReader();
      build([enemy("native"), obstacle("wooden_peg", { at: [1, 6, 0] })], { readOtherLevel: reader.readOtherLevel });
      expect(reader.read).toEqual([0x12]);
    });
  });

  describe.skipIf(!hasSunsetVista)("pushing blocks and platforms, from sunset vista", () => {
    test.each([
      { type: "pushing_block", subtype: 4, models: ["Rp1wG", "Rp7wG"] },
      { type: "pushing_platform", subtype: 7, models: ["Rw1wG", "Rw3wG"] },
    ] as const)("a $type is sunset vista's RWaOC subtype $subtype, with its models and no others, at its spot", ({ type, subtype, models }) => {
      const { level, entries, zone } = build([obstacle(type)]);
      expect(OBSTACLE_ENTITIES[type]).toEqual([46, subtype]);
      expect(level.nsd.ldat.execMap[46]).toBe(stringToEid("RWaOC"));
      expect(models.every((model) => entries.has(stringToEid(model)))).toBe(true);
      expect(entries.has(stringToEid("Li1wG"))).toBe(false);
      const placed = zoneEntities(zone).filter((item) => isOfType(item, OBSTACLE_ENTITIES[type]));
      expect(placed.length).toBe(1);
      expectNear(entityPath(placed[0])[0], SPOT_IN_ZONE, 16);
    });

    test.each([
      { type: "pushing_block", more: {}, flags: [60, 0] },
      { type: "pushing_platform", more: {}, flags: [75, 0] },
      { type: "short_pushing_platform", more: {}, flags: [75, 0] },
      { type: "pushing_platform", more: { every: 4, offset: 1 }, flags: [120, 90] },
    ] as const)("a $type ($more) has its timing in its init flags", ({ type, more, flags }) => {
      expect(initFlagsOf(build([obstacle(type, more)]).zone, OBSTACLE_ENTITIES[type]).slice(0, 2)).toEqual(flags);
    });

    // its init flag C's bit 1 picks its model with a top (Rp7w; without, Rp1w, which has none:
    // sunset vista's all push out of walls, their tops hidden). custom levels' stand in the open
    test("a pushing block is the one with a top", () => {
      const placed = zoneEntities(build([obstacle("pushing_block")]).zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.pushing_block))!;
      expect(placed.readInt16LE(ENTITY_INIT_FLAGS + 4) & 2).toBe(2);
    });

    // init flag A: the frames a turn takes; B: the frames into it it starts; C: how
    // many go round (bits 12 to 14), the other way round (bit 11) and how far out
    // (bits 0 to 9, in 4s of game units: 3.5 m at scale 256 is 896, so 224)
    test.each([
      { type: "rotating_pots", subtype: 0, more: {}, flags: [180, 0, (3 << 12) | 224] },
      { type: "rotating_platforms", subtype: 8, more: { platforms: 4, radius: 2, reverse: true, every: 4, offset: 1 }, flags: [120, 90, (4 << 12) | (1 << 11) | 128] },
      { type: "rotating_platforms", subtype: 8, more: { radius: 10, platforms: 1 }, flags: [180, 0, (1 << 12) | 640] },
    ] as const)("a $type ($more) is sunset vista's RWaOC subtype $subtype, its turn in its init flags", ({ type, subtype, more, flags }) => {
      const { zone } = build([obstacle(type, more)]);
      expect(OBSTACLE_ENTITIES[type]).toEqual([46, subtype]);
      expect(initFlagsOf(zone, OBSTACLE_ENTITIES[type])).toEqual(flags);
    });

    test("a rotating pot hub brings its pots (Rp3wG), and a rotating platform hub its platforms (Rw1wG)", () => {
      expect(build([obstacle("rotating_pots")]).entries.has(stringToEid("Rp3wG"))).toBe(true);
      expect(build([obstacle("rotating_platforms")]).entries.has(stringToEid("Rw1wG"))).toBe(true);
    });

    // init flag A: the frames it shakes before it drops; B: the frames it stays dropped;
    // C 0: its short platform (Rw2w; 1 its long one, Rw4w)
    test.each([
      { more: {}, flags: [23, 60, 0] },
      { more: { shake: 1, down: 3 }, flags: [30, 90, 0] },
    ])("a dropping platform ($more) is sunset vista's RWaOC subtype 10, at its spot, its timing in its init flags, not turned by them", ({ more, flags }) => {
      const { zone, entries } = build([obstacle("dropping_platform", more as Partial<LevelObject>)]);
      expect(OBSTACLE_ENTITIES.dropping_platform).toEqual([46, 10]);
      expect(entries.has(stringToEid("Rw2wG"))).toBe(true);
      const placed = zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.dropping_platform))!;
      expectNear(entityPath(placed)[0], SPOT_IN_ZONE, 16);
      expect(initFlagsOf(zone, OBSTACLE_ENTITIES.dropping_platform)).toEqual(flags);
      expect(placed.readUInt16LE(4) & 1).toBe(1);
    });

    // init flag A: which of its code's eight layouts of blocks it spawns (0: two either side)
    test("a seesaw is sunset vista's RWaOC subtype 2, at its spot, laid out as its first, with its blocks (Rp4wG) and not the other ruins objects' models", () => {
      const { zone, entries } = build([obstacle("seesaw")]);
      expect(OBSTACLE_ENTITIES.seesaw).toEqual([46, 2]);
      expect(entries.has(stringToEid("Rp4wG"))).toBe(true);
      expect(entries.has(stringToEid("Rw2wG"))).toBe(false);
      const placed = zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.seesaw))!;
      expectNear(entityPath(placed)[0], SPOT_IN_ZONE, 16);
      expect(initFlagsOf(zone, OBSTACLE_ENTITIES.seesaw)).toEqual([0, 0, 0]);
    });

    // init flag C's bit 0 picks its slab: Rw3w (1800 out) set, as sunset vista's first's (3), or Rw1w (1000) clear
    test.each([
      { type: "pushing_platform", c: 3 },
      { type: "short_pushing_platform", c: 2 },
    ] as const)("a $type is sunset vista's RWaOC subtype 7 with init flag C $c", ({ type, c }) => {
      const { zone, entries } = build([obstacle(type)]);
      expect(OBSTACLE_ENTITIES[type]).toEqual([46, 7]);
      expect(initFlagsOf(zone, OBSTACLE_ENTITIES[type])[2]).toBe(c);
      expect(entries.has(stringToEid(c === 3 ? "Rw3wG" : "Rw1wG"))).toBe(true);
    });

    // sunset vista's slabs (Rw1w 10 triangles, Rw3w 18) have no face at the end in its walls (their
    // lowest z): capped there, the same for every type that brings them, so they share them
    test.each(["pushing_platform", "short_pushing_platform", "rotating_platforms"] as const)("with a %s, the slabs are capped at their wall end", (type) => {
      const { entries } = build([obstacle(type)]);
      const triangles = (name: string) => entries.get(stringToEid(name))?.items[0].readUInt32LE(0);
      expect(triangles("Rw1wG")).toBe(12);
      if (type !== "rotating_platforms") {
        expect(triangles("Rw3wG")).toBe(20);
      }
    });

    test("a level with pushing and rotating platforms has their slabs once, capped", () => {
      const { entries } = build([obstacle("pushing_platform"), obstacle("short_pushing_platform", { at: [1, 6, 0] }), obstacle("rotating_platforms", { at: [1, 12, 0] })]);
      expect(entries.get(stringToEid("Rw1wG"))!.items[0].readUInt32LE(0)).toBe(12);
    });

    test("pushing blocks and platforms read sunset vista once", () => {
      const reader = recordingReader();
      build([obstacle("pushing_block"), obstacle("pushing_platform", { at: [1, 6, 0] })], { readOtherLevel: reader.readOtherLevel });
      expect(reader.read).toEqual([0x23]);
    });
  });

  describe.skipIf(!hasBoulderDash)("pillars, from boulder dash", () => {
    test.each([
      { type: "dropping_pillar", subtype: 4 },
      { type: "sliding_pillar", subtype: 2 },
    ] as const)("a $type is boulder dash's PoPlC subtype $subtype, with its pillar's model", ({ type, subtype }) => {
      const { level, entries } = build([obstacle(type)]);
      expect(OBSTACLE_ENTITIES[type]).toEqual([11, subtype]);
      expect(level.nsd.ldat.execMap[11]).toBe(stringToEid("PoPlC"));
      expect(entries.has(stringToEid("PlPeG"))).toBe(true);
    });

    test("a dropping pillar stands at its spot", () => {
      const placed = zoneEntities(build([obstacle("dropping_pillar")]).zone).filter((item) => isOfType(item, OBSTACLE_ENTITIES.dropping_pillar));
      expect(placed.length).toBe(1);
      expect(entityPath(placed[0]).length).toBe(1);
      expectNear(entityPath(placed[0])[0], SPOT_IN_ZONE, 16);
    });

    test("a sliding pillar slides from its spot 800 across the map and back, along boulder dash's path", () => {
      const placed = zoneEntities(build([obstacle("sliding_pillar")]).zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.sliding_pillar))!;
      const path = entityPath(placed);
      expect(path.length).toBe(14);
      expectNear(path[0], SPOT_IN_ZONE, 16);
      expectNear(path.at(-1)!, [SPOT_IN_ZONE[0] + 800, SPOT_IN_ZONE[1], SPOT_IN_ZONE[2]], 16);
    });

    test("a sliding pillar with a path slides along its nodes, its points as far along them as boulder dash's are along its slide", () => {
      // 4 m along blender +y (the game's -z) at scale 256: its 14 points spread over 1024 units, bunched at the ends
      const placed = zoneEntities(build([obstacle("sliding_pillar", { path: [[0, 0, 0], [0, 4, 0]] })]).zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.sliding_pillar))!;
      const path = entityPath(placed);
      expect(path.length).toBe(14);
      expectNear(path[0], SPOT_IN_ZONE, 16);
      expectNear(path[13], [SPOT_IN_ZONE[0], SPOT_IN_ZONE[1], SPOT_IN_ZONE[2] - 1024], 16);
      const shares = path.map(([, , z]) => (path[0][2] - z) / 1024);
      pillarSlideShares().forEach((share, point) => expectNear(shares[point], share, 0.01));
    });

    // its init flag A is the frames its slide there and back takes (30 a second), whatever its
    // length: from its path's length (metres at scale 256) and its speed, in metres a second
    const pillar = (more: object) => zoneEntities(build([obstacle("sliding_pillar", more as Partial<LevelObject>)]).zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.sliding_pillar))!;
    test.each([
      { more: {}, frames: 188 },                                                   // its own 800 units: 3.125 m, there and back at 1 m/s
      { more: { path: [[0, 0, 0], [0, 4, 0]], speed: 2 }, frames: 120 },           // 8 m at 2 m/s: 4 s
      { more: { path: [[0, 0, 0], [0, 40, 0]], speed: 0.5 }, frames: 4800 },       // 80 m at 0.5 m/s: 160 s
    ] as const)("a sliding pillar ($more) slides there and back in $frames frames, not turned by them", ({ more, frames }) => {
      const placed = pillar(more);
      expect(placed.readInt16LE(ENTITY_INIT_FLAGS)).toBe(frames);
      expect(placed.readUInt16LE(4) & 1).toBe(1);
    });

    test("a long sliding pillar's path has a point at least every 400 (a metre at scale 400), still eased at its ends", () => {
      const path = entityPath(pillar({ path: [[0, 0, 0], [0, 40, 0]] })); // 10240 units at scale 256
      expect(path.length).toBeGreaterThanOrEqual(27);
      const steps = path.slice(1).map((point, index) => Math.hypot(...point.map((value, axis) => value - path[index][axis])));
      expect(Math.max(...steps)).toBeLessThanOrEqual(420);
      expect(steps[0]).toBeLessThan(steps[Math.floor(steps.length / 2)]);
      expectNear(path.at(-1)!, [SPOT_IN_ZONE[0], SPOT_IN_ZONE[1], SPOT_IN_ZONE[2] - 10240], 16);
    });

    // boulder dash's objects' code (JunOC, slot 22) is jungle rollers' own code
    // naming other models, so it moves to slot 23 as BldOC
    test.each([
      { type: "tall_thin_gate", subtype: 13, model: "JB4eG" },
      { type: "low_wide_gate", subtype: 18, model: "JB3eG" },
    ] as const)("a $type is boulder dash's JunOC subtype $subtype, moved to its own slot, with its model ($model), standing at its spot", ({ type, subtype, model }) => {
      const { level, entries, zone } = build([obstacle(type)]);
      expect(OBSTACLE_ENTITIES[type]).toEqual([23, subtype]);
      expect(level.nsd.ldat.execMap[23]).toBe(stringToEid("BldOC"));
      expect(entries.has(stringToEid(model))).toBe(true);
      const placed = zoneEntities(zone).filter((item) => isOfType(item, OBSTACLE_ENTITIES[type]));
      expect(placed.length).toBe(1);
      expectNear(entityPath(placed[0])[0], SPOT_IN_ZONE, 16);
    });

    // its knocking over waited for boulder dash's boulder (global 3) to be about
    // before it looked at what hit it: it doesn't wait (0x26b, GLBR 3 becomes MOVE 0x100, push())
    test("a gate falls when crash walks into it, with no boulder about", () => {
      const code = build([obstacle("tall_thin_gate")]).entries.get(stringToEid("BldOC"))!.items[1];
      expect(code.readUInt32LE(0x26b * 4)).toBe(0x11801e1f);
    });

    // its init flags are its rotation (not settings), drawn as Ry(C) Rx(A) Ry(B - C): B and C
    // both its turn (4096 a full turn) stand it turned, and tip it over (A, as it falls) the way it faces
    test.each([
      { rotation: 0, yaw: 0 },
      { rotation: 90, yaw: 1024 },
      { rotation: 270, yaw: 3072 },
    ])("a gate turned $rotation degrees has a yaw of $yaw", ({ rotation, yaw }) => {
      const placed = zoneEntities(build([obstacle("low_wide_gate", { rotation })]).zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.low_wide_gate))!;
      expect([0, 2, 4].map((at) => placed.readInt16LE(ENTITY_INIT_FLAGS + at))).toEqual([0, yaw, yaw]);
      expect(placed.readUInt16LE(4) & 1).toBe(0);
    });

    test("a gate takes one more texture page, without boulder dash's boulder and the rest it never shows", () => {
      const { entries, level } = build([obstacle("low_wide_gate"), obstacle("tall_thin_gate", { at: [1, 6, 0] })]);
      expect(texturePages(level).length).toBe(texturePages(build().level).length + 1);
      expect(["JuSeG", "JuLeG", "JuFeG"].some((name) => entries.has(stringToEid(name)))).toBe(false);
    });

    test("a gate leaves jungle rollers' own objects' code (its rolling stone's) as it is", () => {
      const { level, entries } = build([obstacle("low_wide_gate"), obstacle("rolling_stone", { at: [1, 8, 0] })]);
      expect(level.nsd.ldat.execMap[22]).toBe(stringToEid("JunOC"));
      const baseCode = entriesById(readLevel(STREAMS, BASE_LEVEL.lid)).get(stringToEid("JunOC"))!;
      expect(entries.get(stringToEid("JunOC"))!.items).toEqual(baseCode.items);
    });

    test("dropping and sliding pillars read boulder dash once", () => {
      const reader = recordingReader();
      build([obstacle("dropping_pillar"), obstacle("sliding_pillar", { at: [1, 6, 0] })], { readOtherLevel: reader.readOtherLevel });
      expect(reader.read).toEqual([0x13]);
    });
  });

  describe.skipIf(!hasGreatGate)("fire pits, from the great gate", () => {
    // what crash's code (its constants, item 2, from 0x80) names for when he's
    // set alight: the great gate's crash burning, his model, and his sounds
    const CRASH_FIRE = ["WF10V", "WF10G", "BDC0A", "BLI0A", "WF20V", "BDA0A", "WF30V", "WF40V", "WF50V"];
    const crashFireEntries = (entries: Map<number, Entry>) => {
      const constants = entries.get(stringToEid("WillC"))!.items[2];
      return CRASH_FIRE.map((_, index) => constants.readUInt32LE(0x80 + 4 * index));
    };

    test("a fire pit is the great gate's WalOC subtype 5, standing at its spot", () => {
      const { level, zone } = build([obstacle("fire_pit")]);
      expect(OBSTACLE_ENTITIES.fire_pit).toEqual([33, 5]);
      expect(level.nsd.ldat.execMap[33]).toBe(stringToEid("WalOC"));
      const placed = zoneEntities(zone).filter((item) => isOfType(item, OBSTACLE_ENTITIES.fire_pit));
      expect(placed.length).toBe(1);
      expect(entityPath(placed[0]).length).toBe(1);
      expectNear(entityPath(placed[0])[0], SPOT_IN_ZONE, 16);
    });

    test("a level with a fire pit has the great gate's crash on fire, and crash's code opens it", () => {
      const { entries } = build([obstacle("fire_pit")]);
      expect(crashFireEntries(entries)).toEqual(CRASH_FIRE.map(stringToEid));
      expect(CRASH_FIRE.filter((name) => !entries.has(stringToEid(name)))).toEqual([]);
    });

    test("and crash's animations (his code's last item, from 0x94, every 8 bytes) play him burning", () => {
      const animations = build([obstacle("fire_pit")]).entries.get(stringToEid("WillC"))!.items.at(-1)!;
      const burning = [0, 1, 2, 3, 4].map((index) => animations.readUInt32LE(0x94 + 8 * index));
      expect(burning).toEqual(["WF10V", "WF20V", "WF30V", "WF40V", "WF50V"].map(stringToEid));
    });

    // init flag A: the frames between its flames; B: the frames into them it starts
    test.each([
      { more: {}, flags: [120, 0] },
      { more: { every: 3, offset: 1 }, flags: [90, 60] },
    ])("a fire pit ($more) has its flames' timing in its init flags", ({ more, flags }) => {
      expect(initFlagsOf(build([obstacle("fire_pit", more)]).zone, OBSTACLE_ENTITIES.fire_pit).slice(0, 2)).toEqual(flags);
    });

    // its flame (WalOC subtype 6, spawned by it) timed itself by its own init
    // flags, which a spawned object hasn't: it reads its parent's (the pit's)
    test.each(["fire_pit", "wooden_peg", "rising_spiked_log"] as const)("the great gate's objects' code, with a %s, has the flame read its fire pit's timing", (type) => {
      const code = build([obstacle(type)]).entries.get(stringToEid("WalOC"))!.items[1];
      const at = (index: number) => code.readUInt32LE(index * 4);
      expect([at(0x203), at(0x204), at(0x208), at(0x209)]).toEqual([0x82094000, 0x15017c57, 0x82094000, 0x15017c58]);
    });

    const colourWords = (model: Entry) => textureInfos(model).map(({ colour }) => colour);
    const NO_CULL = 1 << 28;

    test.each(["fire_pit", "wooden_peg"] as const)("with a %s, the fire pit's bowl (WT1iG) is drawn from both sides, so its top can't be seen through close up", (type) => {
      const model = build([obstacle(type)]).entries.get(stringToEid("WT1iG"))!;
      expect(colourWords(model).length).toBeGreaterThan(0);
      expect(colourWords(model).every((word) => (word & NO_CULL) !== 0)).toBe(true);
    });

    // spawn flags bit 0: the game doesn't take its init flags as its rotation
    // (src/gool.c), as its timing in them would turn it (a fire pit tipped into the floor)
    test.each(["fire_pit", "rising_spiked_log", "falling_spiked_log"] as const)("a %s isn't turned by the timing in its init flags", (type) => {
      const placed = zoneEntities(build([obstacle(type)]).zone).find((item) => isOfType(item, OBSTACLE_ENTITIES[type]))!;
      expect(placed.readUInt16LE(4) & 1).toBe(1);
    });

    test("a level without a fire pit keeps the base level's crash code", () => {
      const { entries } = build([obstacle("wooden_peg")]);
      const baseCrash = entriesById(readLevel(STREAMS, BASE_LEVEL.lid)).get(stringToEid("WillC"))!;
      expect(entries.get(stringToEid("WillC"))!.items).toEqual(baseCrash.items);
      expect(entries.has(stringToEid("WF10V"))).toBe(false);
    });
  });

  describe.skipIf(!hasGreatGate)("spiked logs, from the great gate", () => {
    test.each([
      { type: "rising_spiked_log", subtype: 3 },
      { type: "falling_spiked_log", subtype: 4 },
    ] as const)("a $type is the great gate's WalOC subtype $subtype, with its spiked log's model", ({ type, subtype }) => {
      const { level, entries, zone } = build([obstacle(type)]);
      expect(OBSTACLE_ENTITIES[type]).toEqual([33, subtype]);
      expect(level.nsd.ldat.execMap[33]).toBe(stringToEid("WalOC"));
      expect(entries.has(stringToEid("SL1iG"))).toBe(true);
      const placed = zoneEntities(zone).filter((item) => isOfType(item, OBSTACLE_ENTITIES[type]));
      expect(placed.length).toBe(1);
      expect(entityPath(placed[0]).length).toBe(1);
    });

    test("a rising spiked log stands at its spot, pushing up out of the floor there", () => {
      const placed = zoneEntities(build([obstacle("rising_spiked_log")]).zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.rising_spiked_log))!;
      expectNear(entityPath(placed)[0], SPOT_IN_ZONE, 16);
    });

    test("a falling spiked log hangs 1600 over its spot (as the great gate's over their floor), so it comes down on it", () => {
      const placed = zoneEntities(build([obstacle("falling_spiked_log")]).zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.falling_spiked_log))!;
      expectNear(entityPath(placed)[0], [SPOT_IN_ZONE[0], SPOT_IN_ZONE[1] + 1600, SPOT_IN_ZONE[2]], 16);
    });

    // init flag A: the frames between its pushes (30 a second); B: the frames into
    // them it starts, so its pushes come that much sooner: an offset puts them off,
    // as starting that much less far into them (round its pushes, past a whole one)
    test.each([
      { type: "rising_spiked_log", more: {}, flags: [180, 0] },
      { type: "falling_spiked_log", more: { every: 3, offset: 1 }, flags: [90, 60] },
      { type: "rising_spiked_log", more: { offset: 2 }, flags: [180, 120] },
      { type: "rising_spiked_log", more: { every: 3, offset: 4 }, flags: [90, 60] },
      { type: "rising_spiked_log", more: { every: 3, offset: 3 }, flags: [90, 0] },
    ] as const)("a $type ($more) has its pushes' timing in its init flags", ({ type, more, flags }) => {
      expect(initFlagsOf(build([obstacle(type, more)]).zone, OBSTACLE_ENTITIES[type]).slice(0, 2)).toEqual(flags);
    });

    test("rising and falling spiked logs with a wood platform read the great gate once", () => {
      const reader = recordingReader();
      build([obstacle("wooden_peg"), obstacle("rising_spiked_log", { at: [1, 6, 0] }), obstacle("falling_spiked_log", { at: [1, 8, 0] })], { readOtherLevel: reader.readOtherLevel });
      expect(reader.read).toEqual([0x12]);
    });
  });

  describe.skipIf(!hasGreatGate)("mossy slides, from the great gate", () => {
    const slidePaths = (zone: Entry) => zoneEntities(zone).filter((item) => isOfType(item, OBSTACLE_ENTITIES.mossy_slide)).map(entityPath);
    const fromFirst = (path: Vec3[]) => path.map((point) => point.map((value, axis) => value - path[0][axis]));

    // its way across the floor: the game's x (across the map) turned anticlockwise seen from above, towards -z (away from the camera)
    test.each([
      { more: {}, length: 1024, angle: 14, way: [1, 0] },                                   // 4 m at scale 256
      { more: { length: 8, angle: 20 }, length: 2048, angle: 20, way: [1, 0] },
      { more: { length: 2, angle: 5, rotation: 180 }, length: 512, angle: 5, way: [-1, 0] },
      { more: { rotation: 90 }, length: 1024, angle: 14, way: [0, -1] },
      { more: { rotation: 270 }, length: 1024, angle: 14, way: [0, 1] },
    ])("its slider ($more) slides from its spot along its slope and on 400 past it", ({ more, length, angle, way }) => {
      const [path] = slidePaths(build([obstacle("mossy_slide", more)]).zone);
      expectNear(path[0], SPOT_IN_ZONE, 16);
      const run = length + 400;
      expectNear(fromFirst(path).at(-1)!, [way[0] * run, -run * Math.tan((angle * Math.PI) / 180), way[1] * run], 16);
      const steps = fromFirst(path).slice(1).map(([x, , z], point) => Math.hypot(x - fromFirst(path)[point][0], z - fromFirst(path)[point][2]));
      steps.forEach((step) => expectNear(step, 450, 60));
    });

    test("it takes no texture pages: it's invisible, so the great gate's models don't come with it", () => {
      expect(texturePages(build([obstacle("mossy_slide")]).level).length).toBe(texturePages(build().level).length);
    });

    test("with a wood platform too, the platform's models and pages still come", () => {
      const pages = (objects: LevelObject[]) => texturePages(build(objects).level).length;
      expect(pages([obstacle("wooden_peg"), obstacle("mossy_slide", { at: [1, 6, 0] })])).toBe(pages([obstacle("wooden_peg")]));
    });

    test("it adds nothing to the map: the slope is modelled in blender", () => {
      expect(worldsOf(build([obstacle("mossy_slide", { raise: 1 })])).map((world) => world.items[1].length))
        .toEqual(worldsOf(build()).map((world) => world.items[1].length));
    });

    test("a level with mossy slides and wood platforms reads the great gate once", () => {
      const reader = recordingReader();
      build([obstacle("wooden_peg"), obstacle("mossy_slide", { at: [1, 6, 0] })], { readOtherLevel: reader.readOtherLevel });
      expect(reader.read).toEqual([0x12]);
    });
  });

  describe.skipIf(!hasStormyAscent)("lab assistants, from stormy ascent", () => {
    // a placed lab assistant's init flags: its facing, and its vials' speeds along the game's x and z
    const assistantFlags = (more: Partial<LevelObject> = {}) => initFlagsOf(build([enemy("lab_assistant", more)]).zone, ENEMY_ENTITIES.lab_assistant);

    test("a lab assistant stands at its spot", () => {
      const [placed] = enemies(build([enemy("lab_assistant")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.lab_assistant);
      expect(placed.path.length).toBe(1);
      expectNear(placed.path[0], SPOT_IN_ZONE, 16);
    });

    test("without a landing spot, a lab assistant throws to its default landing spot", () => {
      // back along the game's x, as far as stormy ascent's first throws (labAssistantThrow.test.ts)
      const defaultLanding: Vec3 = [-Math.round(LAB_ASSISTANT_REACH), 0, 0];
      expect(assistantFlags()).toEqual(throwFlags([0, 0, 0], defaultLanding));
    });

    // a landing spot 6 m back along the route towards the spawn, from the assistant in
    // game units at scale 256: 1536 along the game's z
    const BACK_6_M: Vec3 = [0, 0, 1536];

    test("a lab assistant throws to its landing spot", () => {
      const [facing, ...speeds] = assistantFlags({ path: [[0, -6, 0]] });
      expect(facing).toBe(0); // facing along the game's +z
      expect([facing, ...speeds]).toEqual(throwFlags([0, 0, 0], BACK_6_M));
    });

    test("a lab assistant aims at a lower or angled landing spot", () => {
      const twoMetresLower: Vec3 = [0, -512, 1536];
      expect(assistantFlags({ path: [[0, -6, -2]] })).toEqual(throwFlags([0, 0, 0], twoMetresLower));
      const sixMetresAcross: Vec3 = [-1536, 0, 1536];
      const angled = assistantFlags({ path: [[-6, -6, 0]] });
      expect(angled[0]).toBe(-512); // an eighth of a turn (4096)
      expect(angled).toEqual(throwFlags([0, 0, 0], sixMetresAcross));
    });

    test("a level's lab assistant code is stormy ascent's as patched for custom levels", () => {
      expect(builtCode([enemy("lab_assistant")], "LabAC")).toEqual(patchedDonorCode("lab_assistant", "LabAC"));
    });

    test("a level with a lab assistant has stormy ascent's lab assistant code, models and sounds", () => {
      const { level, entries } = build([enemy("lab_assistant")]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.lab_assistant[0]]).toBe(stringToEid("LabAC"));
      expect(["LW1EG", "LW1EV", "Vi1KG", "Vi1KV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      const donor = donorObject(readLevel(STREAMS, 0x22), ENEMY_ENTITIES.lab_assistant[0]);
      expect(donor.sounds.length).toBeGreaterThan(0);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(donor.sounds.map(({ eid }) => eid)));
    });
  });

  describe.skipIf(!hasLostCity)("lizards, from the lost city", () => {
    test("a level with a lizard has the lost city's lizard code, models, texture pages and sounds", () => {
      const { level, entries } = build([enemy("lizard")]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.lizard[0]]).toBe(stringToEid("LizaC"));
      expect(["LizgG", "LizgV", "LizrG", "LizrV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      const donor = donorObject(readLevel(STREAMS, 0x20), ENEMY_ENTITIES.lizard[0]);
      const pageEids = texturePages(level).map((page) => page.eid);
      expect(pageEids).toEqual(expect.arrayContaining(donor.texturePages.map((page) => page.eid)));
      expect(donor.sounds.length).toBeGreaterThan(0);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(donor.sounds.map(({ eid }) => eid)));
    });

    // the lost city's steps: green lizards leap 1600, red lizards hop 800
    test.each([["lizard", 1600], ["red_lizard", 800]] as const)("by default a %s goes across the map, centred on its spot, in the lost city's steps", (type, step) => {
      const [placed] = enemies(build([enemy(type)]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES[type]);
      placed.path.forEach(([, y, z]) => expectNear([y, z], [FLOOR_Y, SPOT_Z], 8));
      expectNear((placed.path[0][0] + placed.path.at(-1)![0]) / 2, SPOT_X, 8);
      stepLengths(placed.path).forEach((length) => expectNear(length, step, 8));
    });

    test("a level with a walking lizard has the lost city's ruins code and its walk, keeping jungle rollers' own shadow", () => {
      const { level, entries } = build([enemy("walking_lizard")]);
      const { execMap } = level.nsd.ldat;
      expect(execMap[ENEMY_ENTITIES.walking_lizard[0]]).toBe(stringToEid("RWaOC"));
      expect(["Ig1wG", "Ig1wV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(execMap[29]).toBe(stringToEid("ShadC")); // the shadow it spawns, jungle rollers' as well as the lost city's
    });

    test("a walking lizard brings only its own texture page, not the lost city's other ruins objects", () => {
      // RWaOC is all the lost city's ruins objects: their models take three more pages
      const { level, entries } = build([enemy("walking_lizard")]);
      const pageNames = texturePages(level).map((page) => page.eid);
      expect(pageNames).toContain(stringToEid("Ru1wT"));
      expect(["Ru2wT", "Ru3wT", "Ru6wT"].some((name) => pageNames.includes(stringToEid(name)))).toBe(false);
      expect(["Rw1wG", "Rp1wG", "Li1wG"].some((name) => entries.has(stringToEid(name)))).toBe(false);
    });

    test("by default a walking lizard paces across the map, centred on its spot, in the lost city's steps", () => {
      const [placed] = enemies(build([enemy("walking_lizard")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.walking_lizard);
      placed.path.forEach(([, y, z]) => expectNear([y, z], [FLOOR_Y, SPOT_Z], 8));
      expectNear((placed.path[0][0] + placed.path.at(-1)![0]) / 2, SPOT_X, 8);
      stepLengths(placed.path).forEach((length) => expectNear(length, 400, 8));
    });

    test("a level with both lizards reads the lost city once", () => {
      const reader = recordingReader();
      build([enemy("lizard"), enemy("red_lizard", { at: [-1, 4, 0] })], { readOtherLevel: reader.readOtherLevel });
      expect(reader.read).toEqual([0x20]);
    });
  });

  describe.skipIf(!hasSunsetVista)("floor fires, from sunset vista", () => {
    const CRASH_BURNING = ["WF10V", "WF10G", "BDC0A", "BLI0A", "WF20V", "BDA0A", "WF30V", "WF40V", "WF50V"];
    const fire = (type: "floor_fire" | "steady_fire", more: Partial<LevelObject> = {}) => {
      const { level, entries, zone } = build([obstacle(type, more)]);
      return { level, entries, placed: zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES[type]))! };
    };

    test.each(["floor_fire", "steady_fire"] as const)("a %s is sunset vista's RuiOC subtype 4 (the bats' code), at its spot, with crash's burning death", (type) => {
      const { level, entries, placed } = fire(type);
      expect(OBSTACLE_ENTITIES[type]).toEqual([42, 4]);
      expect(level.nsd.ldat.execMap[42]).toBe(stringToEid("RuiOC"));
      expectNear(entityPath(placed)[0], SPOT_IN_ZONE, 16);
      expect(placed.readUInt16LE(4) & 1).toBe(1);
      const constants = entries.get(stringToEid("WillC"))!.items[2];
      expect(CRASH_BURNING.map((_, index) => constants.readUInt32LE(0x80 + 4 * index))).toEqual(CRASH_BURNING.map(stringToEid));
    });

    // init flag B: the frames each of its flames waits from its last before it bursts again
    test.each([
      { type: "floor_fire", more: {}, frames: 60 },
      { type: "floor_fire", more: { every: 5 }, frames: 150 },
      { type: "steady_fire", more: {}, frames: 1 },
    ] as const)("a $type ($more) waits $frames frames between its flames", ({ type, more, frames }) => {
      expect(fire(type, more as Partial<LevelObject>).placed.readInt16LE(ENTITY_INIT_FLAGS + 2)).toBe(frames);
    });

    // init flag C: how a burst's hold counts, each frame taking it from the count to 0x4000 (the
    // code's own adds 0x100: about 2 s): a floor fire's -1 as the game's, a steady fire's 0 holding
    // for good. flag A: its flames' head start into their first wait, in frames (their wait less
    // its offset), so they first burst its offset in; 0 without one (the game's huge default: at once)
    test.each([
      { type: "floor_fire", more: {}, flags: [0, -1] },
      { type: "floor_fire", more: { every: 2, offset: 1 }, flags: [30, -1] }, // 60 frames' wait less 30
      { type: "floor_fire", more: { every: 4, offset: 4 }, flags: [0, -1] },  // an offset of its every is none
      { type: "steady_fire", more: {}, flags: [0, 0] },
    ] as const)("a $type ($more) has its start and its flames' hold in its init flags A and C", ({ type, more, flags }) => {
      const { placed } = fire(type, more as Partial<LevelObject>);
      expect([placed.readInt16LE(ENTITY_INIT_FLAGS), placed.readInt16LE(ENTITY_INIT_FLAGS + 4)]).toEqual(flags);
    });

    // a flame's code: its burst's hold counts by its fire's flag C (0x25b); it bursts on its timer
    // wherever crash is (0x1df: it waited for him within its fire's obj[0x1e0], about 11 m); its timer
    // starts obj[0x1e0] frames into its wait (0x1b8, not its whole wait), which the fire works out as
    // its flag A in frames (0x17a, 0x17b: it was flag A x 1024)
    test.each(["floor_fire", "bat"] as const)("with a %s, the ruins objects' code times flames by their fire's flags", (type) => {
      const built = type === "bat" ? build([enemy("bat")]) : build([obstacle(type)]);
      const code = built.entries.get(stringToEid("RuiOC"))!.items[1];
      expect([0x17a, 0x17b, 0x1b8, 0x1df, 0x25b].map((at) => code.readUInt32LE(at * 4))).toEqual([0x15028e17, 0x00e1f800, 0x01e60e27, 0x0c800e1f, 0x01c59b04]);
    });

    test("a level with floor fires and bats shares their code", () => {
      const { level } = build([obstacle("floor_fire"), enemy("bat", { at: [1, 10, 0] })]);
      expect(level.nsd.ldat.execMap[42]).toBe(stringToEid("RuiOC"));
    });
  });

  describe.skipIf(!hasSunsetVista)("bats, from sunset vista", () => {
    const bat = (more: Partial<LevelObject> = {}) => enemy("bat", { raise: 3, ...more });
    const leaderBats = (more: Partial<LevelObject> = {}) => bat({ enemy: "leader_bats", ...more });

    test("a level with a bat has sunset vista's ruins code, models, texture page and sounds", () => {
      const { level, entries } = build([bat()]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.bat[0]]).toBe(stringToEid("RuiOC"));
      expect(["Ba1wG", "Ba1wV", "Ba2wG", "Ba2wV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(texturePages(level).some((page) => page.eid === stringToEid("Ru6wT"))).toBe(true);
      const sounds = donorObject(readLevel(STREAMS, 0x23), ENEMY_ENTITIES.bat[0]).sounds.map(({ eid }) => eid);
      expect(sounds.length).toBeGreaterThan(0);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(sounds));
    });

    // sunset vista's code reaches only its bats and leader bats, not temple ruins' three pages
    test("bats add two texture pages", () => {
      const pageCount = (built: Built) => texturePages(built.level).length;
      expect(pageCount(build([bat(), bat({ at: [-1, 4, 0] })])) - pageCount(build())).toBe(2);
    });

    test("a bat roost's first flock waits its code's default time", () => {
      const [, , firstWait] = initFlagsOf(build([bat()]).zone, ENEMY_ENTITIES.bat);
      expect(firstWait).toBe(0);
    });

    test("a bat roost's and leader bats' delay goes into their init flag b in frames", () => {
      // 30 frames a second, rounded
      const delayFlag = (roost: LevelObject) => initFlagsOf(build([roost]).zone, ENEMY_ENTITIES[roost.enemy!])[1];
      expect([delayFlag(bat({ delay: 3 })), delayFlag(bat({ delay: 2.25 }))]).toEqual([90, 68]);
      expect(delayFlag(leaderBats({ delay: 12 }))).toBe(360);
    });

    test("a bat roost is at its spot, raised", () => {
      const [placed] = enemies(build([bat()]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.bat);
      expectNear(placed.path[0], [SPOT_X, FLOOR_Y + 768, SPOT_Z], 16); // raise 3 is 768 more at scale 256
    });

    test("a bat roost's swoop is the one the editor draws", () => {
      const [placed] = enemies(build([bat()]).zone);
      const [, y0, z0] = placed.path[0];
      expect(placed.path.map(([, y, z]) => [z - z0, y - y0])).toEqual(BAT_SWOOP);
    });

    test("a bat roost swoops to its path's node, keeping its dip", () => {
      const TEN_METRES_ACROSS = [2560, 0, 0]; // along the game's x at scale 256
      const SWOOP_POINTS = 14; // temple ruins'
      const SWOOP_DIP = -1336; // its lowest, from where it starts
      const [placed] = enemies(build([bat({ path: [[10, 0, 0]] })]).zone);
      expect(placed.path.length).toBe(SWOOP_POINTS);
      const [first, last] = [placed.path[0], placed.path.at(-1)!];
      expect(last.map((value, axis) => value - first[axis])).toEqual(TEN_METRES_ACROSS);
      expect(Math.min(...placed.path.map(([, y]) => y)) - first[1]).toBe(SWOOP_DIP);
    });

    test("a bat roost's count goes into its init flag a", () => {
      expect(enemies(build([bat({ count: 6 })]).zone)[0].initFlagA).toBe(6);
    });

    test("leader bats' roost is where their flight starts", () => {
      const placed = enemyOfType(build([leaderBats()]).zone, ENEMY_ENTITIES.leader_bats);
      // 200 before the first leader (at, raised 3: 768 more at scale 256), 1700 over it and 400 behind
      expectNear(placed.path[0], [SPOT_X + 200, FLOOR_Y + 768 + 1700, SPOT_Z + 400], 16);
    });

    // leader bats' roost and leaders, each with where it is in the level, and
    // the leaders' positions from the roost
    function leaderBatsLayout(built: Built) {
      const items = zonesOf(built).flatMap((zone) => zoneEntities(zone).map((item) => ({ item, origin: zoneOrigin(zone) })));
      const placedAt = ({ item, origin }: (typeof items)[number]) => entityPosition(item).map((value, axis) => value + origin[axis]);
      const roost = items.find(({ item }) => isOfType(item, ENEMY_ENTITIES.leader_bats))!;
      const leaders = items.filter(({ item }) => isOfType(item, LEADER_BAT));
      const offsets = leaders.map((leader) => placedAt(leader).map((value, axis) => value - placedAt(roost)[axis]));
      return { roost: roost.item, leaders: leaders.map(({ item }) => item), offsets };
    }

    // as sunset vista's: the leaders 200 and 6200 back along the game's x from where
    // their flight starts and 400 back along z, but down at its lowest (1700), where crash can spin them
    const FIRST_LEADER = [-200, -1700, -400];
    const SECOND_LEADER = [-6200, -1700, -400];

    test("leader bats' two leaders are where the flock comes in and goes out, each pointing at the roost", () => {
      const { roost, leaders, offsets } = leaderBatsLayout(build([leaderBats()]));
      expect(leaders.length).toBe(2);
      leaders.forEach((leader) => expect(leader.readInt16LE(ENTITY_INIT_FLAGS)).toBe(entityId(roost))); // init flag a
      expect(offsets).toEqual([FIRST_LEADER, SECOND_LEADER]);
      expect(new Set([roost, ...leaders].map(entityId)).size).toBe(3);
    });

    test("leader bats' second leader and their flight's end follow their path's node", () => {
      const METRE_UP = 256; // at scale 256
      const FLIGHT = [-6400, 0, 0]; // from its start to its end, back along the game's x
      const gap = leaderBatsGap(0, 256);
      const path = [[gap[0], gap[1], gap[2] + 1]] as Vec3[]; // the second leader's usual node, a metre up
      const { roost, offsets } = leaderBatsLayout(build([leaderBats({ path })]));
      expect(offsets[1]).toEqual([SECOND_LEADER[0], SECOND_LEADER[1] + METRE_UP, SECOND_LEADER[2]]);
      const flight = entityPath(roost);
      expect(flight.at(-1)!.map((value, axis) => value - flight[0][axis])).toEqual([FLIGHT[0], METRE_UP, FLIGHT[2]]);
    });

    test("leader bats' flight is the one the editor draws", () => {
      const placed = enemyOfType(build([leaderBats()]).zone, ENEMY_ENTITIES.leader_bats);
      const [x0, y0] = placed.path[0];
      expect(placed.path.map(([x, y]) => [x - x0, y - y0])).toEqual(LEADER_BATS_FLIGHT);
    });

    test("a leader bats roost's count goes into its init flag a", () => {
      expect(enemyOfType(build([leaderBats({ count: 6 })]).zone, ENEMY_ENTITIES.leader_bats).initFlagA).toBe(6);
    });
  });

  describe.skipIf(!hasFumbling)("spiders, from fumbling in the dark", () => {
    test("a level with a spider has fumbling in the dark's spider code, models and animations", () => {
      const { level, entries } = build([enemy("spider")]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.spider[0]]).toBe(stringToEid("SpidC"));
      expect(["SpSsG", "SpDsG", "SpdsG", "Sp1sG", "SpSsV", "SpDsV", "SpdsV", "Sp1sV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
    });

    test("a spider hangs over its spot", () => {
      const [placed] = enemies(build([enemy("spider")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.spider);
      expect(placed.path.length).toBe(1);
      expectNear(placed.path[0], SPOT_IN_ZONE, 16);
    });

    test("by default a walking spider runs along the route towards the spawn, centred on its spot, in fumbling in the dark's steps, then drops", () => {
      const FUMBLING_STEP = 800;
      const [placed] = enemies(build([enemy("walking_spider")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.walking_spider);
      const run = placed.path.slice(0, -1);
      run.forEach(([x, y]) => expectNear([x, y], [SPOT_X, FLOOR_Y], 8));
      expect(run[0][2]).toBeLessThan(run.at(-1)![2]); // starting ahead, running back towards the spawn (+z)
      expectNear((run[0][2] + run.at(-1)![2]) / 2, SPOT_Z, 8);
      stepLengths(run).forEach((step) => expectNear(step, FUMBLING_STEP, 8));
      const [last, drop] = placed.path.slice(-2);
      expect(drop).toEqual([last[0], last[1] - 1600, last[2]]);
    });

    test("a walking spider's count goes into its init flag c", () => {
      expect(initFlagsOf(build([enemy("walking_spider", { count: 3 })]).zone, ENEMY_ENTITIES.walking_spider)[2]).toBe(3);
    });

    test("a level with both kinds of spider reads fumbling in the dark once", () => {
      const reader = recordingReader();
      build([enemy("spider"), enemy("walking_spider", { at: [-1, 4, 0] })], { readOtherLevel: reader.readOtherLevel });
      expect(reader.read).toEqual([0x2a]);
    });
  });

  describe.skipIf(!hasRoadToNowhere)("warthogs, from road to nowhere", () => {
    const withWarthog = (more: Partial<LevelObject> = {}) => build([enemy("warthog", more)]);

    test("a level with a warthog has road to nowhere's warthog code, model, animations and grunts", () => {
      const { level, entries } = withWarthog();
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.warthog[0]]).toBe(stringToEid("WartC"));
      expect(["WartG", "WarHV", "WarRV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(soundEidsOf(level).filter((eid) => ["WH1kA", "WH2kA", "WH3kA"].map(stringToEid).includes(eid)).length).toBe(3);
    });

    test("by default a warthog charges along the route, centred on its spot, in road to nowhere's steps", () => {
      const ROAD_TO_NOWHERE_STEP = 5200 / 7; // its run in 7 steps of about 743
      const [placed] = enemies(withWarthog().zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.warthog);
      placed.path.forEach(([x, y]) => expectNear([x, y], [SPOT_X, FLOOR_Y], 8));
      expectNear((placed.path[0][2] + placed.path.at(-1)![2]) / 2, SPOT_Z, 8);
      stepLengths(placed.path).forEach((step) => expectNear(step, ROAD_TO_NOWHERE_STEP, 8));
    });

    test("a faster warthog has longer steps", () => {
      const firstStep = (more: Partial<LevelObject>) => stepLengths(enemies(withWarthog(more).zone)[0].path)[0];
      expect(firstStep({ speed: 2 })).toBeGreaterThan(firstStep({}));
    });

    test("a level without warthogs has none of their code", () => {
      expect(build().level.nsd.ldat.execMap[ENEMY_ENTITIES.warthog[0]]).toBe(EID_NONE);
    });
  });

  describe.skipIf(!hasTheLab)("electric scientists, from the lab", () => {
    const SCIENTIST_SLOT = 24; // the lab's LabAC (slot 54 there), moved: stormy ascent's lab assistant has 54
    const SPARK_SLOT = 44; // the lab's PoRoC (slot 9 there), moved: heavy machinery's robot dog has 9
    // the exec slots a piece of code spawns from (CHLD's slot, bits 12-19)
    const spawnSlots = (code: Buffer) => new Set(Array.from({ length: code.length / 4 }, (_, index) => code.readUInt32LE(index * 4))
      .filter((instruction) => instruction >>> 24 === 0x8a || instruction >>> 24 === 0x91)
      .map((instruction) => (instruction >>> 12) & 0xff));

    test("a level with an electric scientist has the lab's walking lab assistant and its spark, each in its own slot under its own name", () => {
      const { level, entries } = build([enemy("electric_scientist")]);
      const { execMap } = level.nsd.ldat;
      expect([execMap[SCIENTIST_SLOT], execMap[SPARK_SLOT]]).toEqual([stringToEid("LabEC"), stringToEid("SprkC")]);
      expect([execMap[54], execMap[9]]).toEqual([EID_NONE, EID_NONE]);
      expect(["LW1EG", "Ls1FG", "Ls2FG"].every((name) => entries.has(stringToEid(name)))).toBe(true);
    });

    test("an electric scientist's code spawns its vials and spark from their moved slots", () => {
      const { entries } = build([enemy("electric_scientist")]);
      const scientist = spawnSlots(entries.get(stringToEid("LabEC"))!.items[1]);
      expect(scientist.has(SCIENTIST_SLOT) && scientist.has(SPARK_SLOT)).toBe(true);
      expect(scientist.has(54) || scientist.has(9)).toBe(false);
      expect(spawnSlots(entries.get(stringToEid("SprkC"))!.items[1]).has(9)).toBe(false);
    });

    test.skipIf(!hasStormyAscent || !hasHeavyMachinery)("a level with an electric scientist, a lab assistant and a robot dog has all three's code", () => {
      const { level } = build([enemy("electric_scientist"), enemy("lab_assistant", { at: [-1, 4, 0] }), enemy("robot_dog", { at: [1, 6, 0] })]);
      const { execMap } = level.nsd.ldat;
      expect([execMap[SCIENTIST_SLOT], execMap[SPARK_SLOT], execMap[54], execMap[9]]).toEqual(["LabEC", "SprkC", "LabAC", "PoRoC"].map(stringToEid));
    });

    // crash's (WillC's) animations: the one his sparks play on him, which the base level's crash has only a placeholder for
    const CRASH_SHOCKED_AT = 72;
    const crashShockedAnimation = (entries: Map<number, Entry>) => {
      const animations = entries.get(stringToEid("WillC"))!.items.at(-1)!;
      return animations.readUInt32LE(CRASH_SHOCKED_AT + 4);
    };

    test("a level with an electric scientist has the lab's crash shocked by his sparks, and crash's code plays it", () => {
      const { entries } = build([enemy("electric_scientist")]);
      expect(crashShockedAnimation(entries)).toBe(stringToEid("WS10V"));
      expect(["WS10V", "WS10G"].every((name) => entries.has(stringToEid(name)))).toBe(true);
    });

    test("a level without an electric scientist keeps the base level's crash code", () => {
      const { entries } = build([enemy("crab")]);
      const baseCrash = entriesById(readLevel(STREAMS, BASE_LEVEL.lid)).get(stringToEid("WillC"))!;
      expect(entries.get(stringToEid("WillC"))!.items).toEqual(baseCrash.items);
      expect(entries.has(stringToEid("WS10V"))).toBe(false);
    });

    test("by default an electric scientist walks along the route, centred on its spot, in the lab's steps", () => {
      const [placed] = enemies(build([enemy("electric_scientist")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.electric_scientist);
      placed.path.forEach(([x, y]) => expectNear([x, y], [SPOT_X, FLOOR_Y], 8));
      expectNear((placed.path[0][2] + placed.path.at(-1)![2]) / 2, SPOT_Z, 8);
      stepLengths(placed.path).forEach((step) => expectNear(step, 400, 8));
    });
  });

  describe.skipIf(!hasHeavyMachinery)("robot dogs, from heavy machinery", () => {
    const withRobotDog = (more: Partial<LevelObject> = {}) => build([enemy("robot_dog", more)]);

    test("a level with a robot dog has heavy machinery's robot code, models and sounds", () => {
      const { level, entries } = withRobotDog();
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.robot_dog[0]]).toBe(stringToEid("PoRoC"));
      expect(["PRS1G", "PRSSV", "Psr5G"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(["sv26A", "sv16A", "srh3A"].map(stringToEid)));
    });

    test("by default a robot dog walks along the route, centred on its spot, in heavy machinery's steps", () => {
      const HEAVY_MACHINERY_STEP = 400;
      const [placed] = enemies(withRobotDog().zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.robot_dog);
      placed.path.forEach(([x, y]) => expectNear([x, y], [SPOT_X, FLOOR_Y], 8));
      expectNear((placed.path[0][2] + placed.path.at(-1)![2]) / 2, SPOT_Z, 8);
      stepLengths(placed.path).forEach((step) => expectNear(step, HEAVY_MACHINERY_STEP, 8));
    });

    test("a robot dog has heavy machinery's robot dogs' init flags", () => {
      // flag b its size (12 x 256: 0.75)
      expect(initFlagsOf(withRobotDog().zone, ENEMY_ENTITIES.robot_dog)).toEqual([200, 12, 0]);
    });
  });

  describe.skipIf(!hasHeavyMachinery)("flying cameras, from heavy machinery (castle machinery's are the same)", () => {
    test("a level with a flying camera has heavy machinery's robot code and the flying camera's model and animation", () => {
      const { level, entries, zone } = build([enemy("flying_camera")]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.flying_camera[0]]).toBe(stringToEid("PoRoC"));
      expect(["Psr5G", "Psr5V"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(enemies(zone)[0].type).toEqual([9, 6]);
    });

    test("by default a flying camera floats up 1200 (3 m at scale 400) from its spot, in steps of 400", () => {
      const [placed] = enemies(build([enemy("flying_camera")]).zone);
      placed.path.forEach(([x, , z]) => expectNear([x, z], [SPOT_X, SPOT_Z], 8));
      expectNear(placed.path[0][1], FLOOR_Y, 8);
      expectNear(placed.path.at(-1)![1], FLOOR_Y + 1200, 8);
      stepLengths(placed.path).forEach((step) => expectNear(step, 400, 8));
    });

    test("a level with a flying camera and a robot dog has the one robot code for both", () => {
      const { level, zone } = build([enemy("flying_camera"), enemy("robot_dog", { at: [1, 6, 0] })]);
      expect(level.nsd.ldat.execMap[9]).toBe(stringToEid("PoRoC"));
      expect(enemies(zone).map(({ type }) => type)).toEqual(expect.arrayContaining([[9, 6], [9, 0]]));
    });
  });

  describe.skipIf(!hasToxicWaste)("barrel rollers, from toxic waste", () => {
    const withBarrelRoller = (more: Partial<LevelObject> = {}) => build([enemy("barrel_roller", more)]);

    test("a level with a barrel roller has toxic waste's barrel roller and barrels, their models and sounds", () => {
      const { level, entries } = withBarrelRoller();
      const { execMap } = level.nsd.ldat;
      expect([execMap[ENEMY_ENTITIES.barrel_roller[0]], execMap[16]]).toEqual([stringToEid("FatsC"), stringToEid("BaraC")]);
      expect(["Fat1G", "Fat2G", "BaV7G", "BaD7G"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(["laf7A", "brl7A", "bnc7A"].map(stringToEid)));
    });

    test("a barrel roller's barrels have their ends capped, as toxic waste's are open tubes", () => {
      // their 20 side polygons, and a fan of 8 over each end's ring of 10 vertices
      const { entries } = withBarrelRoller();
      const polygonCount = (name: string) => entries.get(stringToEid(name))!.items[0].readUInt32LE(0);
      expect([polygonCount("BaV7G"), polygonCount("BaD7G")]).toEqual([36, 36]);
    });

    test("a level with a barrel roller doesn't have toxic waste's water code", () => {
      const { level, entries } = withBarrelRoller();
      expect(entries.has(stringToEid("WateC"))).toBe(false);
      expect(level.nsd.ldat.execMap[55]).toBe(EID_NONE);
    });

    test("by default a barrel roller stands half his barrels' path from his spot, away from the spawn, and they roll back past it in toxic waste's steps", () => {
      const TOXIC_WASTE_STEP = 400;
      const [placed] = enemies(withBarrelRoller().zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.barrel_roller);
      placed.path.forEach(([x, y]) => expectNear([x, y], [SPOT_X, FLOOR_Y], 8));
      expect(placed.path[0][2]).toBeLessThan(placed.path.at(-1)![2]); // the spawn is the +z way
      expectNear((placed.path[0][2] + placed.path.at(-1)![2]) / 2, SPOT_Z, 8);
      stepLengths(placed.path).forEach((step) => expectNear(step, TOXIC_WASTE_STEP, 8));
    });
  });

  describe.skipIf(!hasCastleMachinery)("bounce pads, from castle machinery", () => {
    test("a bounce pad is castle machinery's PoObC subtype 0, in its own slot 14, at its spot, with its spring and no other model", () => {
      const { level, entries, zone } = build([obstacle("bounce_pad")]);
      expect(OBSTACLE_ENTITIES.bounce_pad).toEqual([14, 0]);
      expect(level.nsd.ldat.execMap[14]).toBe(stringToEid("PoObC"));
      expect(entries.has(stringToEid("PoSpG"))).toBe(true);
      const pad = zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.bounce_pad))!;
      expectNear(entityPath(pad)[0], SPOT_IN_ZONE, 16);
    });
  });

  describe.skipIf(!hasCastleMachinery)("steam vents, from castle machinery", () => {
    const CRASH_BURNING = ["WF10V", "WF10G", "BDC0A", "BLI0A", "WF20V", "BDA0A", "WF30V", "WF40V", "WF50V"];

    test("a steam vent is castle machinery's PoObC subtype 1, in slot 14, at its spot, not turned by its timing", () => {
      const { level, zone } = build([obstacle("steam_vent")]);
      expect(OBSTACLE_ENTITIES.steam_vent).toEqual([14, 1]);
      expect(level.nsd.ldat.execMap[14]).toBe(stringToEid("PoObC"));
      const vent = zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.steam_vent))!;
      expectNear(entityPath(vent)[0], SPOT_IN_ZONE, 16);
      expect(vent.readUInt16LE(4) & 1).toBe(1);
    });

    // its steam kills crash with his burning death, as a fire pit's flames do
    test("a level with a steam vent has crash's burning death, and crash's code opens it", () => {
      const { entries } = build([obstacle("steam_vent")]);
      const constants = entries.get(stringToEid("WillC"))!.items[2];
      expect(CRASH_BURNING.map((_, index) => constants.readUInt32LE(0x80 + 4 * index))).toEqual(CRASH_BURNING.map(stringToEid));
      expect(CRASH_BURNING.filter((name) => !entries.has(stringToEid(name)))).toEqual([]);
    });

    // init flag A: the frames between its puffs; B: the frames into them it starts
    test.each([
      { more: {}, flags: [90, 0] },
      { more: { every: 2, offset: 0.5 }, flags: [60, 45] },
    ])("a steam vent ($more) has its puffs' timing in its init flags", ({ more, flags }) => {
      expect(initFlagsOf(build([obstacle("steam_vent", more)]).zone, OBSTACLE_ENTITIES.steam_vent).slice(0, 2)).toEqual(flags);
    });
  });

  describe.skipIf(!hasCastleMachinery)("camera robots, from castle machinery", () => {
    test("a level with a camera robot has castle machinery's camera robot code, model, animations and sounds", () => {
      const { level, entries } = build([enemy("camera_robot")]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.camera_robot[0]]).toBe(stringToEid("PoREC"));
      expect(["PRE1G", "PREAV", "PRESV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(["R1H6A"].map(stringToEid)));
    });

    test("by default a camera robot rises 1200 (3 m at scale 400) from its spot, in castle machinery's steps", () => {
      // 1200 game units, whatever the scale
      const [placed] = enemies(build([enemy("camera_robot")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.camera_robot);
      placed.path.forEach(([x, , z]) => expectNear([x, z], [SPOT_X, SPOT_Z], 8));
      expectNear(placed.path[0][1], FLOOR_Y, 8);
      expectNear(placed.path.at(-1)![1], FLOOR_Y + 1200, 8);
      stepLengths(placed.path).forEach((step) => expectNear(step, 75, 8));
    });
  });

  describe.skipIf(!hasLostCity)("falling platforms, from the lost city", () => {
    // its code isn't boulder dash's, temple ruins' nor slippery climb's (each names its own models)
    test("a falling platform is the lost city's PoPlC subtype 0, moved to slot 20, at its spot, with its slab (PlDwG)", () => {
      const { level, entries, zone } = build([obstacle("falling_platform")]);
      expect(OBSTACLE_ENTITIES.falling_platform).toEqual([20, 0]);
      expect(level.nsd.ldat.execMap[20]).toBe(stringToEid("PoPWC"));
      expect(entries.has(stringToEid("PlDwG"))).toBe(true);
      const placed = zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.falling_platform))!;
      expectNear(entityPath(placed)[0], SPOT_IN_ZONE, 16);
    });

    test("a level with falling and moving platforms and dropping pillars has all three pieces of code", () => {
      const { level } = build([obstacle("falling_platform"), obstacle("moving_platform", { at: [1, 6, 0] }), obstacle("dropping_pillar", { at: [1, 10, 0] })]);
      expect([20, 15, 11].map((slot) => level.nsd.ldat.execMap[slot])).toEqual(["PoPWC", "PoPCC", "PoPlC"].map(stringToEid));
    });
  });

  describe.skipIf(!hasRoadToNowhere)("timed planks, from road to nowhere", () => {
    // its slot (23) is the one boulder dash's gates' code (BldOC) takes in custom levels
    test("a timed plank is road to nowhere's BridC subtype 1, moved to slot 18, at its spot, with its plank (BD1kG) and not its level's other planks", () => {
      const { level, entries, zone } = build([obstacle("timed_plank")]);
      expect(OBSTACLE_ENTITIES.timed_plank).toEqual([18, 1]);
      expect(level.nsd.ldat.execMap[18]).toBe(stringToEid("BrgNC"));
      expect(entries.has(stringToEid("BD1kG"))).toBe(true);
      expect(entries.has(stringToEid("Bs1kG"))).toBe(false);
      const placed = zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.timed_plank))!;
      expectNear(entityPath(placed)[0], SPOT_IN_ZONE, 16);
    });

    test("a timed plank's code spawns its own kind (CHLD 0x17 at 0x106) in its new slot", () => {
      const code = build([obstacle("timed_plank")]).entries.get(stringToEid("BrgNC"))!.items[1];
      expect((code.readUInt32LE(0x106 * 4) >>> 12) & 0x3f).toBe(18);
    });

    // init flag A: the frames it waits, once crash is first over its middle, before it breaks
    test.each([
      { more: {}, frames: 90 },
      { more: { delay: 5 }, frames: 150 },
    ])("a timed plank ($more) breaks $frames frames after crash stands on it, not turned by its flags", ({ more, frames }) => {
      const placed = zoneEntities(build([obstacle("timed_plank", more as Partial<LevelObject>)]).zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.timed_plank))!;
      expect(placed.readInt16LE(ENTITY_INIT_FLAGS)).toBe(frames);
      expect(placed.readUInt16LE(4) & 1).toBe(1);
    });

    // it broke as soon as crash was over its middle (its status_a's 0x1000, set by GoolCollide in
    // src/gool.c): its break (0x8e, CSNZ state 1) branches to added code (after its 0x163 words)
    // that starts a timer the first time (obj[0xfc], its frame count, into obj[0x16c]) and breaks
    // once 0x100 times the frames since reach its flag A (obj[0xbc]); its wobble's timing is as it was
    test("a timed plank's code breaks its flag A's frames after crash is first over its middle", () => {
      const code = build([obstacle("timed_plank")]).entries.get(stringToEid("BrgNC"))!;
      const words = (from: number, count: number) => Array.from({ length: count }, (_, index) => code.items[1].readUInt32LE((from + index) * 4));
      expect(words(0x73, 2)).toEqual([0x10017800, 0x00e1f018]);
      expect(code.items[2].readInt32LE(0x5c)).toBe(90);
      expect(words(0x8e, 1)).toEqual([(0x82094000 | (0x163 - 0x8f)) >>> 0]);
      expect(words(0x163, 11)).toEqual([
        0x8227c003, 0x11e43e1f, 0x8217c001, 0x11e27e43, 0x11e43e1f, 0x8227c004, 0x01e43e27, 0x02801e1f, 0x0ce17e1f, 0x8257c001, 0x82894000,
      ]);
    });

    test("a breaking plank is road to nowhere's BridC subtype 3, in slot 18 too, at its spot, with its plank (BE1kG)", () => {
      const { level, entries, zone } = build([obstacle("breaking_plank")]);
      expect(OBSTACLE_ENTITIES.breaking_plank).toEqual([18, 3]);
      expect(level.nsd.ldat.execMap[18]).toBe(stringToEid("BrgNC"));
      expect(entries.has(stringToEid("BE1kG"))).toBe(true);
      expect(entries.has(stringToEid("Bs1kG"))).toBe(false);
      const placed = zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.breaking_plank))!;
      expectNear(entityPath(placed)[0], SPOT_IN_ZONE, 16);
    });

    // it breaks into its falling plank (Be1kV, its code's animation 0xa00 for subtype 3, in its
    // break, state 1): without it the game crashed the moment crash touched it
    test("a breaking plank brings the falling plank it breaks into (Be1kG)", () => {
      const { entries } = build([obstacle("breaking_plank")]);
      expect(["Be1kG", "Be1kV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
    });

    test("timed and breaking planks share their code, each with its own plank", () => {
      const { entries } = build([obstacle("timed_plank"), obstacle("breaking_plank", { at: [1, 6, 0] })]);
      expect(["BD1kG", "BE1kG"].every((name) => entries.has(stringToEid(name)))).toBe(true);
    });

    test("a level with timed planks and gates has both codes", () => {
      const { level } = build([obstacle("timed_plank"), obstacle("tall_thin_gate", { at: [1, 6, 0] })]);
      expect([level.nsd.ldat.execMap[18], level.nsd.ldat.execMap[23]]).toEqual([stringToEid("BrgNC"), stringToEid("BldOC")]);
    });
  });

  describe.skipIf(!hasSlipperyClimb)("lift platforms, from slippery climb", () => {
    const lift = (more: Partial<LevelObject> = {}) => {
      const { level, entries, zone } = build([obstacle("lift_platform", more)]);
      return { level, entries, placed: zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.lift_platform))! };
    };

    // the moving platform's code (slippery climb's PoPlC, moved to slot 15), its subtype 7
    test("a lift platform is slippery climb's PoPlC subtype 7, in slot 15, with its slab (PlUyG)", () => {
      const { level, entries } = lift();
      expect(OBSTACLE_ENTITIES.lift_platform).toEqual([15, 7]);
      expect(level.nsd.ldat.execMap[15]).toBe(stringToEid("PoPCC"));
      expect(entries.has(stringToEid("PlUyG"))).toBe(true);
    });

    test("without a path, it goes from its spot 3 m straight up (at scale 256: 768), as many points as slippery climb's first", () => {
      const path = entityPath(lift().placed);
      expect(path.length).toBe(12);
      expectNear(path[0], SPOT_IN_ZONE, 16);
      expectNear(path.at(-1)!, [SPOT_IN_ZONE[0], SPOT_IN_ZONE[1] + 768, SPOT_IN_ZONE[2]], 16);
    });

    // its init flag A: its step along its points a frame, in 256ths of one, so its 11 steps
    // take the frames its path's length takes at its speed (metres a second), as a carrying platform's
    test.each([
      { more: {}, step: 63 },             // 3 m at 2 m/s: 45 frames
      { more: { speed: 1 }, step: 31 },   // 90 frames
    ])("a lift platform ($more) steps $step 256ths of a point a frame, not turned by it", ({ more, step }) => {
      const { placed } = lift(more as Partial<LevelObject>);
      expect(placed.readInt16LE(ENTITY_INIT_FLAGS)).toBe(step);
      expect(placed.readUInt16LE(4) & 1).toBe(1);
    });

    test("a level with lift and moving platforms shares their code, each with its slab", () => {
      const { entries } = build([obstacle("lift_platform"), obstacle("moving_platform", { at: [1, 8, 0] })]);
      expect(["PlUyG", "PlPyG"].every((name) => entries.has(stringToEid(name)))).toBe(true);
    });
  });

  describe.skipIf(!hasSlipperyClimb)("moving platforms, from slippery climb", () => {
    const platform = (more: Partial<LevelObject> = {}) => {
      const { level, entries, zone } = build([obstacle("moving_platform", more)]);
      return { level, entries, placed: zoneEntities(zone).find((item) => isOfType(item, OBSTACLE_ENTITIES.moving_platform))! };
    };

    // its code isn't boulder dash's nor temple ruins' (those name their own models), so it has a slot of its own
    test("a moving platform is slippery climb's PoPlC subtype 2, moved to slot 15, with its slab and not its level's other platforms", () => {
      const { level, entries } = platform();
      expect(OBSTACLE_ENTITIES.moving_platform).toEqual([15, 2]);
      expect(level.nsd.ldat.execMap[15]).toBe(stringToEid("PoPCC"));
      expect(entries.has(stringToEid("PlPyG"))).toBe(true);
      expect(entries.has(stringToEid("PlUyG"))).toBe(false);
    });

    test("without a path, it slides from its spot 4 m straight across the map (at scale 256: 1024), as many points as slippery climb's first", () => {
      const path = entityPath(platform().placed);
      expect(path.length).toBe(12);
      expectNear(path[0], SPOT_IN_ZONE, 16);
      expectNear(path.at(-1)!, [SPOT_IN_ZONE[0] + 1024, SPOT_IN_ZONE[1], SPOT_IN_ZONE[2]], 16);
    });

    // its init flag A is the frames its slide there and back takes, as a sliding pillar's
    test.each([
      { more: {}, frames: 120 },                                        // 4 m there and back at 2 m/s: 4 s
      { more: { path: [[0, 0, 0], [0, 6, 0]], speed: 4 }, frames: 90 }, // 6 m at 4 m/s: 3 s
    ] as const)("a moving platform ($more) slides there and back in $frames frames, not turned by them", ({ more, frames }) => {
      const { placed } = platform(more as Partial<LevelObject>);
      expect(placed.readInt16LE(ENTITY_INIT_FLAGS)).toBe(frames);
      expect(placed.readUInt16LE(4) & 1).toBe(1);
    });

    // its code puts it |A/2 - (frames + B's share of A) % A| along its path: with B 0 at its far
    // end on the level's first frame; half way round (128 of 256) at its first node, where the editor shows it
    test("a moving platform starts at its first node: its init flag B half way round its slide", () => {
      expect(platform().placed.readInt16LE(ENTITY_INIT_FLAGS + 2)).toBe(128);
    });
  });

  describe.skipIf(!hasSlipperyClimb)("birds, from slippery climb", () => {
    test("a level with a bird has slippery climb's castle objects code, the bird's model, flapping and sounds", () => {
      const { level, entries } = build([enemy("bird")]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.bird[0]]).toBe(stringToEid("CasOC"));
      expect(["Cb1yG", "Cb1yV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(["lt3rA"].map(stringToEid)));
    });

    test("by default a bird flies up 1200 (3 m at scale 400) from its spot, in slippery climb's steps", () => {
      const [placed] = enemies(build([enemy("bird")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.bird);
      placed.path.forEach(([x, , z]) => expectNear([x, z], [SPOT_X, SPOT_Z], 8));
      expectNear(placed.path[0][1], FLOOR_Y, 8);
      expectNear(placed.path.at(-1)![1], FLOOR_Y + 1200, 8);
      stepLengths(placed.path).forEach((step) => expectNear(step, 150, 8));
    });
  });

  describe.skipIf(!hasTheLab)("blobs, from the lab", () => {
    const withBlob = (more: Partial<LevelObject> = {}) => build([enemy("blob", more)]);

    test("a level with a blob has the lab's blob code, model, animations and sounds", () => {
      const { level, entries } = withBlob();
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.blob[0]]).toBe(stringToEid("frogC"));
      expect(["Fr1FG", "Fr1FV", "Fr2FV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(["jl2rA", "jl3rA"].map(stringToEid)));
    });

    test("by default blobs come from half their path from its spot, away from the spawn, back past it in the lab's steps", () => {
      const THE_LAB_STEP = 400;
      const [placed] = enemies(withBlob().zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.blob);
      const hops = placed.path.slice(0, -1);
      hops.forEach(([x, y]) => expectNear([x, y], [SPOT_X, FLOOR_Y], 8));
      expect(hops[0][2]).toBeLessThan(hops.at(-1)![2]); // the spawn is the +z way
      expectNear((hops[0][2] + hops.at(-1)![2]) / 2, SPOT_Z, 8);
      stepLengths(hops).forEach((step) => expectNear(step, THE_LAB_STEP, 8));
    });

    test("a blob's path ends 800 below its last node, where its blobs sink into the floor, as the lab's do", () => {
      const [placed] = enemies(withBlob().zone);
      const [last, sunk] = placed.path.slice(-2);
      expect(sunk).toEqual([last[0], last[1] - 800, last[2]]);
    });
  });

  describe.skipIf(!hasCortexPower)("gunmen, from cortex power", () => {
    test("a level with a gunman has cortex power's gunman code, models and sounds", () => {
      const { level, entries } = build([enemy("gunman")]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.gunman[0]]).toBe(stringToEid("MafiC"));
      expect(["SlimG", "MTraG", "SliMV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(["gun3A", "laf3A"].map(stringToEid)));
    });

    test("a gunman stands at his spot", () => {
      const [placed] = enemies(build([enemy("gunman")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.gunman);
      expect(placed.path.length).toBe(1);
      expectNear(placed.path[0], SPOT_IN_ZONE, 16);
    });

    test("a gunman isn't linked to another object, as cortex power's first is (by its init flag a)", () => {
      expect(initFlagsOf(build([enemy("gunman")]).zone, ENEMY_ENTITIES.gunman)[0]).toBe(0);
    });

    test("a gunman's range goes into his init flag c, in game units", () => {
      // 16 m without one; at scale 256
      const rangeFlag = (gunman: LevelObject) => initFlagsOf(build([gunman]).zone, ENEMY_ENTITIES.gunman)[2];
      expect(rangeFlag(enemy("gunman"))).toBe(4096);
      expect(rangeFlag(enemy("gunman", { range: 30.5 }))).toBe(7808);
    });

    test("a gunman's range is at most what his init flag c holds", () => {
      const placed = initFlagsOf(build([enemy("gunman", { range: 40 })], { scale: 1000 }).zone, ENEMY_ENTITIES.gunman);
      expect(placed[2]).toBe(32767);
    });

    test("a level's gunman code is cortex power's as patched for custom levels", () => {
      expect(builtCode([enemy("gunman")], "MafiC")).toEqual(patchedDonorCode("gunman", "MafiC"));
    });
  });

  describe.skipIf(!hasGreatGate)("monkeys, from the great gate", () => {
    test("a level with a monkey has the great gate's monkey code, model, animations and chatter", () => {
      const { level, entries } = build([enemy("monkey")]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.monkey[0]]).toBe(stringToEid("MonkC"));
      expect(["Mo1fG", "Mo1fV", "Mo2fV", "Mo3fV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
      expect(soundEidsOf(level)).toEqual(expect.arrayContaining(["Mp1iA", "Mp2iA", "chmiA"].map(stringToEid)));
    });

    test("by default a monkey walks across the map, centred on its spot, in the great gate's steps", () => {
      const GREAT_GATE_MONKEY_STEP = 480;
      const [placed] = enemies(build([enemy("monkey")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.monkey);
      placed.path.forEach(([, y, z]) => expectNear([y, z], [FLOOR_Y, SPOT_Z], 8));
      expectNear((placed.path[0][0] + placed.path.at(-1)![0]) / 2, SPOT_X, 8);
      stepLengths(placed.path).forEach((step) => expectNear(step, GREAT_GATE_MONKEY_STEP, 8));
    });

    test("a monkey's path starts at the editor's first node", () => {
      const path: Vec3[] = [[-3, 0, 0], [3, 0, 0]]; // from -x to +x
      const [placed] = enemies(build([enemy("monkey", { path })]).zone);
      // the game starts a monkey at its path's far end, so its path goes into the level the other
      // way round: its last point is the path's first node, 3 m to -x, 768 to -x at scale 256
      expectNear(placed.path.at(-1)![0], SPOT_X - 768, 8);
      expectNear(placed.path[0][0], SPOT_X + 768, 8);
    });

    test("a level with a monkey and a native reads the great gate once", () => {
      const reader = recordingReader();
      build([enemy("monkey"), enemy("native", { at: [-1, 4, 0] })], { readOtherLevel: reader.readOtherLevel });
      expect(reader.read).toEqual([0x12]);
    });
  });

  describe.skipIf(!hasGreatGate)("natives, from the great gate", () => {
    test("by default a native walks across the map, centred on its spot, in the great gate's steps", () => {
      const GREAT_GATE_NATIVE_STEP = 1972 / 4; // its walk in 4 steps
      const [placed] = enemies(build([enemy("native")]).zone);
      expect(placed.type).toEqual(ENEMY_ENTITIES.native);
      placed.path.forEach(([, y, z]) => expectNear([y, z], [FLOOR_Y, SPOT_Z], 8));
      expectNear((placed.path[0][0] + placed.path.at(-1)![0]) / 2, SPOT_X, 8);
      stepLengths(placed.path).forEach((step) => expectNear(step, GREAT_GATE_NATIVE_STEP, 8));
    });

    test("natives walk their own path in the great gate's steps, longer the faster they are", () => {
      const path: Vec3[] = [[0, 0, 0], [8, 0, 0]]; // 8 m across: 2048 units at scale 256
      const placedAt = (speed?: number) => enemies(build([enemy("native", { path, speed })]).zone)[0].path;
      const [normal, fast] = [placedAt(), placedAt(2)];
      expect([normal.length, fast.length]).toEqual([5, 3]); // steps of 512 and 1024
      stepLengths(normal).forEach((step) => expectNear(step, 512, 8));
      stepLengths(fast).forEach((step) => expectNear(step, 1024, 8));
    });

    test("a level with a native has the great gate's native code, model and animations", () => {
      const { level, entries, zone } = build([enemy("native")]);
      expect(enemies(zone).map(({ type }) => type)).toEqual([ENEMY_ENTITIES.native]);
      expect(level.nsd.ldat.execMap[ENEMY_ENTITIES.native[0]]).toBe(stringToEid("SheNC"));
      expect(["Na1iG", "Na1iV", "Na2iV"].every((name) => entries.has(stringToEid(name)))).toBe(true);
    });

    test("a level without natives has none of their code", () => {
      expect(build().level.nsd.ldat.execMap[ENEMY_ENTITIES.native[0]]).toBe(EID_NONE);
    });

    test.skipIf(!hasBeach)("a level with a crab and a native reads both their levels and has nothing twice", () => {
      const reader = recordingReader();
      const both = build([enemy("native"), enemy("crab", { at: [-1, 4, 0] })], { readOtherLevel: reader.readOtherLevel });
      expect(reader.read.sort((first, second) => first - second)).toEqual([0x9, 0x12]);
      expect(enemies(both.zone).map(({ type }) => type)).toEqual(expect.arrayContaining([ENEMY_ENTITIES.native, ENEMY_ENTITIES.crab]));
      const everyEid = everyEidOf(both.level);
      expect(everyEid.filter((eid) => eid === stringToEid("fli0A")).length).toBe(1);
      expect(everyEid.length).toBe(new Set(everyEid).size);
    });

    test.skipIf(!hasBeach)("a native adds no texture pages", () => {
      const pageEids = (objects: LevelObject[]) => texturePages(build(objects).level).map(({ eid }) => eid);
      const crabAndTurtle = [enemy("crab", { at: [-1, 4, 0] }), enemy("turtle", { at: [0, 3, 0] })];
      expect(pageEids([...crabAndTurtle, enemy("native")])).toEqual(pageEids(crabAndTurtle));
    });

    test("a native without other levels to take it from is an error", () => {
      expect(() => build([enemy("native")], { readOtherLevel: undefined })).toThrow(/native/);
    });
  });

  test("a rolling stone's track is placed with its floor under the middle of its path, lifted over the stone's spot", () => {
    const track = stoneTrack(base);
    const middle = track.path[5];
    const offset = [SPOT_X - middle[0], FLOOR_Y + STONE_TRACK_LIFT - track.floor, SPOT_Z - middle[2]];
    const placedVertices = worldVertices(build([obstacle("rolling_stone")]));
    const isPlaced = (wanted: number[]) => placedVertices.some((vertex) => vertex.every((value, axis) => Math.abs(value - wanted[axis]) <= 16));
    const floorVertices = track.vertices.filter(({ at }) => at[1] === track.floor);
    expect(floorVertices.length).toBeGreaterThan(0);
    floorVertices.forEach(({ at }) => expect(isPlaced(at.map((value, axis) => value + offset[axis]))).toBe(true));
  });

  test("a stack is boxes one on another, one after another", () => {
    const stack = boxes(build([box([1, 2, 0.5], 2, { stack: 3 })]).zone);
    expect(stack.length).toBe(3);
    stack.slice(1).forEach((above, index) => {
      expect([above.at[0], above.at[2]]).toEqual([stack[index].at[0], stack[index].at[2]]);
      expect(above.at[1]).toBe(stack[index].at[1] + BOX_HEIGHT);
    });
  });

  test("a ? box's first init flag is what it drops: 97 for a life, 0 for wumpa", () => {
    const { zone } = build([box([1, 2, 0.5], 10, { drop: "life", stack: 2 }), box([-1, 2, 0.5], 10)]);
    const flagsA = zoneEntities(zone).filter((item) => entityType(item)[0] === BOX_TYPE).map((item) => item.readInt16LE(ENTITY_INIT_FLAGS));
    expect(flagsA).toEqual([97, 97, 0]);
  });

  test("every object has its own id", () => {
    const { zone } = build([
      box([1, 2, 0.5], 2, { stack: 2 }),
      box([-1, 2, 0.5], 9),
      object("end", [-2, 4, 0.5]),
      object("end", [2, 4, 0.5]),
    ]);
    const ids = zoneEntities(zone).map(entityId);
    expect(ids.length).toBe(6); // crash, 3 boxes and the 2 warp pads
    expect(new Set(ids).size).toBe(ids.length);
  });

  test("the level header counts the boxes that can be broken", () => {
    const objects = [box([1, 2, 0.5], 2, { stack: 2 }), box([-1, 2, 0.5], 9), box([1, 3, 0.5], 5), box([-1, 3, 0.5], 7)];
    expect(build(objects).level.nsd.ldat.boxTotal).toBe(3); // not the iron or switch boxes
    expect(build().level.nsd.ldat.boxTotal).toBe(0);
  });

  test("tnts count towards the box total, iron arrows don't", () => {
    const objects = [box([1, 2, 0.5], 0), box([-1, 2, 0.5], 0), box([1, 3, 0.5], 15)];
    expect(build(objects).level.nsd.ldat.boxTotal).toBe(2);
  });

  test("an outline counts towards the box total as the box it fills in as", () => {
    const outline = (at: Vec3, subtype: number) => box(at, subtype, { outline: 1 });
    const objects = [box([1, 3, 0.5], 7, { switch: 1 }), outline([1, 2, 0.5], 2), outline([-1, 2, 0.5], 8), outline([-1, 3, 0.5], 5)];
    expect(build(objects).level.nsd.ldat.boxTotal).toBe(2); // not the switch or the iron outline
  });

  test("a plain or iron outline is placed as the game's outline of it", () => {
    const objects = [box([1, 3, 0.5], 7, { switch: 1 }), box([1, 2, 0.5], 2, { outline: 1 }), box([-1, 2, 0.5], 5, { outline: 1 })];
    expect(boxes(build(objects).zone).map(({ subtype }) => subtype)).toEqual([7, 13, 19]);
  });

  test("any other outline keeps its own subtype, its second init flag 3", () => {
    const objects = [box([1, 3, 0.5], 7, { switch: 1 }), box([1, 2, 0.5], 8, { outline: 1, stack: 2 })];
    const placed = zoneEntities(build(objects).zone).filter((item) => entityType(item).join() === [BOX_TYPE, 8].join());
    expect(placed.map((item) => item.readInt16LE(ENTITY_INIT_FLAGS + 2))).toEqual([3, 3]);
  });

  const skyIn = (zone: Entry) => headerOf(zone).sky;
  const VISIBILITY_DEPTH = 6144000; // how far away objects are drawn, n. sanity beach's

  test("every zone has the level's sky", () => {
    const sky: Sky = { top: [10, 20, 30], bottom: [40, 50, 60], split: 100 };
    const zones = zonesOf(make(LONG_OBJ, { sky }));
    expect(zones.length).toBeGreaterThan(1);
    for (const zone of zones) {
      expect(skyIn(zone)).toEqual({ ...sky, visibility: VISIBILITY_DEPTH });
    }
  });

  test("a level without a sky uses n. sanity beach's", () => {
    expect(skyIn(make().zone)).toEqual({ ...DEFAULT_SKY, visibility: VISIBILITY_DEPTH });
  });

  test("turning the map a quarter swaps its length and width", () => {
    // the floor is 16 m long and 8 m wide: turned a quarter, its length runs along x
    const rectOf = (turn: number) => readZoneRect(build([], { turn }).zone.items[1]);
    const [plain, turned] = [rectOf(0), rectOf(90)];
    expect(plain.depth).toBeGreaterThan(plain.width);
    expect(turned.width).toBeGreaterThan(turned.depth);
  });

  test("material images become a texture page the map's mesh uses", () => {
    const plain = make(TEXTURED_OBJ);
    const built = make(TEXTURED_OBJ, { images: new Map([["stone", stone()]]) });
    expect(texturePages(built.level).length).toBe(texturePages(plain.level).length + 1);
    const plainEids = texturePages(plain.level).map(({ eid }) => eid);
    const added = texturePages(built.level).find(({ eid }) => !plainEids.includes(eid))!;
    expect(readWorldHeader(firstWorld(built).items[0]).pages).toContain(added.eid);
  });

  test("textured polygons use their material's tile", () => {
    const built = make(TEXTURED_OBJ, { images: new Map([["stone", stone()]]) });
    const world = firstWorld(built);
    const header = readWorldHeader(world.items[0]);
    const page = texturePages(built.level).find(({ eid }) => eid === header.pages[header.pageCount - 1])!;
    const polygons = polygonsOf(world);
    const onPage = polygons.filter((polygon) => header.pages[polygon.page] === page.eid);
    expect(onPage.length).toBeGreaterThan(0);
    for (const { texinfo } of onPage) {
      expect(texinfo + 1).toBeLessThan(header.texinfoWords); // within the mesh's texture infos
      const paletteRow = (world.items[0].readUInt32LE(TEXINFOS_AT + 4 * texinfo + 4) >> 6) & 127;
      const palette = Array.from({ length: 16 }, (_, colour) => page.data.readUInt16LE(paletteRow * 512 + 2 * colour));
      expect(palette).toContain(colour5551(STONE_RGB));
    }
  });

  describe("a long map", () => {
    const built = hasBase ? make(LONG_OBJ) : null!;
    const zones = hasBase ? zonesOf(built) : [];
    const neighbours = (zone: Entry) => headerOf(zone).neighbours;
    const ZONE_LENGTH = 16384; // along z, the most a zone holds

    test("is a chain of zones along the route", () => {
      expect(zones.length).toBe(3);
      const rects = zones.map((zone) => readZoneRect(zone.items[1]));
      rects.slice(1).forEach((next, index) => {
        const { at: [x, y, z], width, height, depth } = rects[index];
        expect(depth).toBe(ZONE_LENGTH);
        expect(next.at[2]).toBe(z - ZONE_LENGTH); // the next one along -z, touching
        expect([next.at[0], next.at[1], next.width, next.height]).toEqual([x, y, width, height]);
      });
    });

    test("each zone lists itself, then the zones either side", () => {
      const [a, b, c] = zones.map(({ eid }) => eid);
      expect(zones.map(neighbours)).toEqual([[a, b], [b, a, c], [c, b]]);
    });

    test("its zones aren't left/right zones, and their camera paths run along -z", () => {
      const ZONE_FLAG_SIDE_SCROLL = 0x4000;
      for (const zone of zones) {
        expect(headerOf(zone).flags & ZONE_FLAG_SIDE_SCROLL).toBe(0);
        expect(cameraPathOf(zone).direction).toEqual([0, 0, -4096]);
      }
    });

    test("its paths lead on to the next zones and back", () => {
      // a link is (relation, the zone's index in the zone's neighbours, its path's index there, goal)
      const [BEFORE, AFTER] = [1, 2]; // the path before or after this one
      const [ITS_START, ITS_END] = [1, 2]; // arriving at that path's start or end
      // a zone's neighbours are itself, then the zone before it if there is one, then the zone after
      const [FIRST_OTHER, SECOND_OTHER] = [1, 2];
      const links = zones.map((zone) => cameraPathOf(zone).links);
      expect(links).toEqual([
        [[AFTER, FIRST_OTHER, 0, ITS_START]],
        [[BEFORE, FIRST_OTHER, 0, ITS_END], [AFTER, SECOND_OTHER, 0, ITS_START]],
        [[BEFORE, FIRST_OTHER, 0, ITS_END]],
      ]);
    });

    test("crash is in the zone the level spawns in", () => {
      expect(zones.map((zone) => headerOf(zone).entityCount)).toEqual([1, 0, 0]);
      expect(built.level.nsd.ldat.zoneSpawn).toBe(zones[0].eid);
      const z = crashAt(zones[0])[2]; // relative to its zone
      expect(z).toBeGreaterThanOrEqual(0);
      expect(z).toBeLessThan(ZONE_LENGTH);
    });

    test("every zone loads the texture pages", () => {
      for (const zone of zones) {
        expect(headerOf(zone).loadList.pageCount).toBe(texturePages(built.level).length);
      }
    });

    test("a zone draws its own and the next zone's meshes", () => {
      const ZONE_WORLDS_MAX = 8; // the most world meshes a zone lists
      const worlds = zones.map(zoneWorldEids);
      worlds.slice(0, -1).forEach((listed, index) => {
        expect(listed.some((eid) => worlds[index + 1].includes(eid))).toBe(true);
      });
      worlds.forEach((listed) => expect(listed.length).toBeLessThanOrEqual(ZONE_WORLDS_MAX));
    });

    test("an end object far along it is in the last zone", () => {
      // blender y 45 is the .obj's z -45: 5 m from the far end, in the third zone
      const withEnd = make(LONG_OBJ, { objects: [object("end", [0, 45, 0])] });
      const [pad] = warpPads(withEnd);
      expect(pad.zone.eid).toBe(zonesOf(withEnd)[2].eid);
      expectNear(pad.at[2], 128 + 2000, 16);
    });
  });

  describe("a side view", () => {
    const SIDE = { camera: { ...DEFAULT_CAMERA, view: "side" as const } };
    const ZONE_LENGTH = 4096; // along the route: 32 cells, as the zones either side are live too
    const zoneX = (zone: Entry) => readZoneRect(zone.items[1]).at[0];
    // the zones from the start of the route (-x) to its end (+x)
    const zonesAlongX = ({ entries }: Built) => 
        [...entries.values()]
        .filter((entry) => entry.type === ENTRY_ZDAT)
        .sort((first, second) => zoneX(first) - zoneX(second));

    test("turns the map so its route runs left to right (along +x)", () => {
      const vertices = worldVertices(build([], SIDE));
      const extentAlong = (axis: number) => Math.max(...vertices.map((vertex) => vertex[axis])) - Math.min(...vertices.map((vertex) => vertex[axis]));
      // the floor, 16 m along the route, is 16 m along x and 8 m across, along z
      expect([0, 1, 2].map(extentAlong)).toEqual([16 * 256, 2 * 256, 8 * 256]);
    });

    test("crash starts as far along the route as he does behind, from the left end", () => {
      const FLOOR_IN = 128; // the floor's low corner is a cell in from the zone's
      const FLOOR_LENGTH = 16 * 256;
      const fromStartBehind = FLOOR_IN + FLOOR_LENGTH - crashAt(build().zone)[2]; // from the floor's +z end
      const fromStartSide = crashAt(build([], SIDE).zone)[0] - FLOOR_IN; // from its -x end
      expectNear(fromStartSide, fromStartBehind, 16);
    });

    describe("of a long map", () => {
      const SIDE_LONG_OBJ = "o Floor\nv -4 0 -12.5\nv -4 0 12.5\nv 4 0 12.5\nv 4 0 -12.5\nf 1 2 3 4\n"; // three zones long
      const built = hasBase ? make(SIDE_LONG_OBJ, SIDE) : null!;
      const zones = hasBase ? zonesAlongX(built) : [];

      test("is a chain of zones along +x", () => {
        expect(zones.length).toBe(3);
        const rects = zones.map((zone) => readZoneRect(zone.items[1]));
        rects.slice(1).forEach((next, index) => {
          const { at: [x, y, z], width, height, depth } = rects[index];
          expect(width).toBe(ZONE_LENGTH);
          expect(next.at[0]).toBe(x + ZONE_LENGTH); // the next one along +x, touching
          expect([next.at[1], next.at[2], next.height, next.depth]).toEqual([y, z, height, depth]);
        });
      });

      test("each zone lists itself, then the zones either side", () => {
        const [a, b, c] = zones.map(({ eid }) => eid);
        expect(zones.map((zone) => headerOf(zone).neighbours)).toEqual([[a, b], [b, a, c], [c, b]]);
      });

      // the camera sees either side of crash, so a zone draws the zones either side of it too
      test("a zone draws its own meshes and the meshes of the zones either side", () => {
        const ZONE_WORLDS_MAX = 8; // the most world meshes a zone lists
        const zoneOrigins = (zone: Entry) => new Set(headerOf(zone).worlds.map(({ origin }) => origin.join()));
        expect(zones.map((zone) => zoneOrigins(zone).size)).toEqual([2, 3, 2]);
        zones.forEach((zone) => expect(headerOf(zone).worlds.length).toBeLessThanOrEqual(ZONE_WORLDS_MAX));
      });

      // the camera sees only a few metres either side of crash, so the game's
      // limit of polygons drawn at once goes on what's on screen
      test("a zone's sort lists leave out the zones too far left or right of the camera to see", () => {
        const middle = zones[1];
        const items = built.entries.get(cameraPathOf(middle).slst)!.items;
        const originXs = headerOf(middle).worlds.map(({ origin }) => origin[0]);
        const listedOriginXs = (list: Buffer) => {
          const ids = Array.from({ length: list.readUInt16LE(0) }, (_, index) => list.readUInt16LE(4 + 2 * index));
          return new Set(ids.map((id) => originXs[(id >> 12) & 7]));
        };
        const leftX = Math.min(...originXs);
        const rightX = Math.max(...originXs);
        expect(listedOriginXs(items[0]).has(rightX)).toBe(false); // the camera at the zone's left end
        expect(listedOriginXs(items[items.length - 1]).has(leftX)).toBe(false); // and at its right end
      });

      test("each zone's camera path runs along +x beside crash, out across from him", () => {
        const CRASH_LIFT = 100; // crash starts this far above where he's put
        const CAM_EDGE = 200; // the path runs from this far in from the map's start, whichever way crash goes
        const [, crashY, crashZ] = crashAt(zones[0]);
        const paths = zones.map((zone) => cameraPathOf(zone).points);
        expect(paths.every((points) => points.length > 0)).toBe(true);
        expect(paths[0][0][0]).toBe(CAM_EDGE);
        for (const points of paths) {
          expect(points.every(([x]) => x >= 0 && x < ZONE_LENGTH)).toBe(true);
          expect(points.slice(1).every((point, index) => point[0] > points[index][0])).toBe(true);
          expect(points.every(([, y, z]) => z === crashZ + CAM_LEAD && y === crashY - CRASH_LIFT + CAM_OFFSET[1] - SIDE_CAMERA_DROP)).toBe(true);
        }
      });

      test("its camera paths run right (+x), in zones that aren't left/right zones", () => {
        // ZONE_FLAG_SIDE_SCROLL in src/formats/zdat.h: src/cam.c would look ahead the way
        // such a zone's path runs, and the camera stays level with crash
        const ZONE_FLAG_SIDE_SCROLL = 0x4000;
        for (const zone of zones) {
          expect(headerOf(zone).flags & ZONE_FLAG_SIDE_SCROLL).toBe(0);
          expect(cameraPathOf(zone).direction).toEqual([4096, 0, 0]);
        }
      });

      test("crash starts in the left-most zone", () => {
        expect(built.level.nsd.ldat.zoneSpawn).toBe(zones[0].eid);
        expect(zones.map((zone) => headerOf(zone).entityCount)).toEqual([1, 0, 0]);
      });

      test("an end object far along it is in the right-most zone", () => {
        const withEnd = make(SIDE_LONG_OBJ, { ...SIDE, objects: [object("end", [0, 11, 0])] });
        const [pad] = warpPads(withEnd);
        expect(pad.zone.eid).toBe(zonesAlongX(withEnd)[2].eid);
      });
    });
  });
});
