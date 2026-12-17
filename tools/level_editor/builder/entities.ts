// entities (zone_entity in src/formats/zdat.h): parent zone, spawn flags,
// group, id, point count, 3 init flags, type, subtype, then the points, in
// units of 4 zone units relative to the zone
import { BOX_TYPES, type EnemyType, type ObjectType, type ObstacleType } from "../src/objects";
import { padTo4 } from "./bytes";
import type { Vec3 } from "./vectors";

const ENTITY_ID = 8;
const ENTITY_PATH_LENGTH = 10;
export const ENTITY_INIT_FLAGS = 12; // init_flags_a, _b, _c (int16 each)
const ENTITY_TYPE = 18;
const ENTITY_POINTS = 20;
const POINT_BYTES = 6; // x, y, z (int16 each), in units of 4 zone units
export const ENTITY_IDS_MAX = 303;  // ids index spawns[GOOL_SPAWN_COUNT] in src/gool.cpp
const ENTITY_MAIN_IDS = [1, 2, 3, 4]; // ids that make the main object (crash): GoolObjectSpawn in src/gool.cpp

export const CRASH: [number, number] = [0, 0];
export const WARP_PAD: [number, number] = [32, 1]; // WarpC: the warp pad that ends a level, as on n. sanity beach
export const BOX_TYPE = 34;      // BoxsC: boxes, by subtype
export const BOX_HEIGHT = 400;   // a box on top of another is this much higher (GoolObjectSpawn in src/gool.cpp)
// each enemy's entity type (its exec map slot) and subtype: the plant PlanC, the
// rolling stone JunOC, the crab CrabC, the turtle TurtC, the native SheNC, and
// the badger PillC (an invisible spawner that sends badgers along its path), the
// warthog WartC, and the spiders SpidC: subtype 1 drops from its thread, subtype
// 3 is an invisible spawner, like the badger's, that sends spiders along its path,
// the monkey MonkC, and up the creek's river objects RivOC: subtypes 6 and 7 its
// biting plants with blue and green leaves, subtype 5 its leaping fish, and
// temple ruins' ruins objects RuiOC: subtype 9 a bat roost, which sends out bats
// (subtype 11) along its path, and sunset vista's: subtype 12 a bat roost that
// sends them whether crash is near or not, stopped by killing its two leader
// bats (subtype 14), and the lost city's lizards LizaC: subtype 1 green, leaping
// back and forth along its path, subtype 2 red, hopping along it after crash,
// and stormy ascent's lab assistant LabAC subtype 0, throwing vials across the map,
// and temple ruins' cobra, subtype 1 of its PlanC, in slot 26 (see MOVED_ENEMY_CODE),
// and heavy machinery's grey robot dog PoRoC subtype 0, walking back and forth along its path,
// and toxic waste's barrel roller FatsC subtype 0, rolling barrels (BaraC) down his path,
// and cortex power's gunman MafiC subtype 0, shooting at crash,
// and castle machinery's camera robot PoREC subtype 0, hovering back and forth along its path,
// and slippery climb's bird, subtype 15 of its castle objects CasOC, flying back and forth along its path,
// and the lab's walking lab assistant, subtype 1 of its LabAC, in slot 24 (see MOVED_ENEMY_CODE),
// and the lab's blob spawner frogC subtype 2, sending blobs (its subtype 3) hopping along its path,
// and castle machinery's (and heavy machinery's) flying camera PoRoC subtype 6, the robot dog's code, floating up and down its path
export const ENEMY_ENTITIES: Record<EnemyType, [number, number]> = {
  plant: [25, 0], snake: [26, 1], crab: [31, 0], turtle: [19, 0], native: [38, 0], badger: [35, 0], warthog: [7, 1],
  spider: [43, 1], walking_spider: [43, 3], monkey: [1, 2],
  blue_river_plant: [28, 6], green_river_plant: [28, 7], fish: [28, 5], bat: [42, 9], leader_bats: [42, 12], lizard: [47, 1], red_lizard: [47, 2], walking_lizard: [46, 5], lab_assistant: [54, 0], robot_dog: [9, 0], barrel_roller: [17, 0], gunman: [12, 0], camera_robot: [10, 0], bird: [53, 15], electric_scientist: [24, 1], blob: [36, 2], flying_camera: [9, 6],
};
// each obstacle's entity type and subtype: up the creek's river objects RivOC
// (the river enemies' code), subtype 1 its lily pad and 2 its floating leaf,
// and the great gate's objects WalOC, subtype 0 its totem's wooden peg, and
// jungle rollers' own JunOC, subtype 6 its rolling stone, and the great gate's
// WalOC subtype 2, its mossy slide's invisible slider
export const OBSTACLE_ENTITIES: Record<ObstacleType, [number, number]> = {
  lily_pad: [28, 1],
  leaf: [28, 2],
  wooden_peg: [33, 0],
  rolling_stone: [22, 6],
  mossy_slide: [33, 2],
  rising_spiked_log: [33, 3],
  falling_spiked_log: [33, 4],
  fire_pit: [33, 5],
  dropping_pillar: [11, 4],
  sliding_pillar: [11, 2],
  tall_thin_gate: [23, 13],
  low_wide_gate: [23, 18],
  pushing_block: [46, 4],
  pushing_platform: [46, 7],
  rotating_pots: [46, 0],
  rotating_platforms: [46, 8],
  slamming_walls: [6, 7],
  rising_pillar: [13, 6],
  carrying_platform: [13, 3],
  bounce_pad: [14, 0],
  steam_vent: [14, 1],
  moving_platform: [15, 2],
  dropping_platform: [46, 10],
  falling_platform: [20, 0],
  seesaw: [46, 2],
  timed_plank: [18, 1],
  breaking_plank: [18, 3],
  rotating_pillars: [6, 0],
  lift_platform: [15, 7],
  floor_fire: [42, 4],
  steady_fire: [42, 4],
  short_pushing_platform: [46, 7],
};

// temple ruins' slamming walls' left half (RuiOC subtype 8, in its level's slot):
// slamming walls' entity is their right half (subtype 7), and the builder places
// this beside it, moved to the walls' slot
export const SLAMMING_WALL_LEFT: [number, number] = [42, 8];

// an enemy's or obstacle's entity type and subtype
export function objectEntity(type: ObjectType): [number, number] {
  if (type in OBSTACLE_ENTITIES) {
    return OBSTACLE_ENTITIES[type as ObstacleType];
  }
  return ENEMY_ENTITIES[type as EnemyType];
}

// enemies whose code goes in another exec slot in custom levels than in their
// level, under another name, as jungle rollers' own code has its slot and name:
// temple ruins' cobra is its PlanC, in slot 25, as jungle rollers' plant is.
// donorSlot is its slot in its level, name its code's name in custom levels.
// their slot in custom levels is ENEMY_ENTITIES' (one no level uses)
export const MOVED_ENEMY_CODE: Partial<Record<ObjectType, { donorSlot: number; name: string }>> = {
  snake: { donorSlot: 25, name: "SnakC" },
  electric_scientist: { donorSlot: 54, name: "LabEC" }, // the lab's LabAC: stormy ascent's lab assistant has slot 54 and the name
  tall_thin_gate: { donorSlot: 22, name: "BldOC" }, // boulder dash's JunOC: jungle rollers' own, naming other models
  low_wide_gate: { donorSlot: 22, name: "BldOC" },
  slamming_walls: { donorSlot: 42, name: "RuiWC" },
  rotating_pillars: { donorSlot: 42, name: "RuiWC" }, // the slamming walls' code, moved the same // temple ruins' RuiOC: sunset vista's (the bats') has slot 42 and the name
  rising_pillar: { donorSlot: 11, name: "PoPTC" }, // temple ruins' PoPlC: boulder dash's pillars' has slot 11 and the name
  carrying_platform: { donorSlot: 11, name: "PoPTC" },
  lift_platform: { donorSlot: 11, name: "PoPCC" }, // the moving platform's code
  moving_platform: { donorSlot: 11, name: "PoPCC" }, // slippery climb's PoPlC: boulder dash's and temple ruins' name their own models
  falling_platform: { donorSlot: 11, name: "PoPWC" }, // the lost city's PoPlC: boulder dash's, temple ruins' and slippery climb's name their own models
  timed_plank: { donorSlot: 23, name: "BrgNC" }, // road to nowhere's BridC: boulder dash's gates' code has slot 23
  breaking_plank: { donorSlot: 23, name: "BrgNC" },
};

// an obstacle's entity type and subtype in the level it's taken from
export function donorObstacleType(obstacle: ObstacleType): [number, number] {
  const [type, subtype] = OBSTACLE_ENTITIES[obstacle];
  return [MOVED_ENEMY_CODE[obstacle]?.donorSlot ?? type, subtype];
}

// an enemy's entity type and subtype in the level it's taken from
export function donorEntityType(enemy: EnemyType): [number, number] {
  const [type, subtype] = ENEMY_ENTITIES[enemy];
  return [MOVED_ENEMY_CODE[enemy]?.donorSlot ?? type, subtype];
}

// sunset vista's leader bat (RuiOC subtype 14): two hover where a leader bats
// roost's bats come in and go out, and killing both stops it; its first init
// flag is its roost's entity id
export const LEADER_BAT: [number, number] = [42, 14];
// a rolling stone's first init flag is where in its cycle along its path and
// back it starts (its script's, seen in the game): 0 at its first point rolling
// forward, this at its last, twice this back at its first. a stone starts
// elsewhere this way, not by turning its path round, which spins it backwards
export const STONE_FAR_END = 128;

// a rolling stone's first init flag for starting start of the way along its path
// (0 to 1), rolling forward, or back towards its first point if reverse
export function stoneStartFlag(start: number, reverse: boolean): number {
  const along = Math.round(STONE_FAR_END * start);
  return reverse ? (2 * STONE_FAR_END - along) % (2 * STONE_FAR_END) : along;
}

export const IRON_OUTLINE = 19; // the game's iron outline box, which a switch fills in as an iron box
export const PLAIN_OUTLINE = 13; // and its plain outline box
export const UNBREAKABLE_BOXES: number[] = [BOX_TYPES.iron, BOX_TYPES.switch, BOX_TYPES.iron_arrow, IRON_OUTLINE];

// a switch (! box) fills in its outline boxes along a chain of ids in their
// entities' init_flags_c: the switch's is the first outline box's id, each
// outline box's the next one's, and the last's 0; each switch has its own, as on
// road to nowhere. a plain or iron outline's init_flags_b marks the first in
// its chain 12, the rest 4 (as on n. sanity beach); any other box's (one the
// game has no outline box of) is left as placed, which hides it until its switch is hit
const OUTLINE_FIRST = 12;
const OUTLINE_REST = 4;

// an entity's type (its exec map slot) and subtype
export const entityType = (item: Buffer): [number, number] => [item[ENTITY_TYPE], item[ENTITY_TYPE + 1]];

export const entityId = (item: Buffer) => item.readUInt16LE(ENTITY_ID);

function withField(item: Buffer, write: (copy: Buffer) => void): Buffer {
  const copy = Buffer.from(item);
  write(copy);
  return copy;
}

export const withEntityId = (item: Buffer, id: number) => withField(item, (copy) => copy.writeUInt16LE(id, ENTITY_ID));
export const withSubtype = (item: Buffer, subtype: number) => withField(item, (copy) => { copy[ENTITY_TYPE + 1] = subtype; });
export const withEntityType = (item: Buffer, type: number) => withField(item, (copy) => { copy[ENTITY_TYPE] = type; });

// the entity with its first point at (x, y, z), zone units relative to its zone
export function withPosition(item: Buffer, [x, y, z]: Vec3): Buffer {
  return withField(item, (copy) => {
    [x, y, z].forEach((coordinate, axis) => copy.writeInt16LE(Math.floor(coordinate / 4), ENTITY_POINTS + 2 * axis));
  });
}

// where an entity's first point is, zone units relative to its zone
export function entityPosition(item: Buffer): Vec3 {
  return [0, 1, 2].map((axis) => 4 * item.readInt16LE(ENTITY_POINTS + 2 * axis)) as Vec3;
}

// all of an entity's points: where it moves along (an enemy) or each place it is, zone units relative to its zone
export function entityPath(item: Buffer): Vec3[] {
  return Array.from({ length: item.readUInt16LE(ENTITY_PATH_LENGTH) }, (_, index) =>
    [0, 1, 2].map((axis) => 4 * item.readInt16LE(ENTITY_POINTS + index * POINT_BYTES + 2 * axis)) as Vec3);
}

// the entity with points (zone units relative to its zone) as its path, in place of its own
export function withPath(item: Buffer, points: Vec3[]): Buffer {
  const header = Buffer.from(item.subarray(0, ENTITY_POINTS));
  header.writeUInt16LE(points.length, ENTITY_PATH_LENGTH);
  const body = Buffer.alloc(points.length * POINT_BYTES);
  points.forEach((point, index) => point.forEach((coordinate, axis) =>
    body.writeInt16LE(Math.floor(coordinate / 4), index * POINT_BYTES + 2 * axis)));
  return padTo4(Buffer.concat([header, body]));
}

// the entity with its whole path moved so that it starts at at (zone units
// relative to its zone), its shape kept, or mirrored along x with xWay -1,
// such as a fish's leap
export function withPathFrom(item: Buffer, at: Vec3, xWay = 1): Buffer {
  const path = entityPath(item);
  const ways: Vec3 = [xWay, 1, 1];
  return withPath(item, path.map((point) => point.map((value, axis) => at[axis] + ways[axis] * (value - path[0][axis])) as Vec3));
}

// a box's first init flag is what it holds beyond the usual (a token, say); 0 for nothing
// an entity's spawn flags (after its zone pointer): bit 0 has the game leave
// its rotation alone rather than take it from its init flags (src/gool.cpp),
// for an entity whose init flags are settings (its timing), not its rotation
const ENTITY_SPAWN_FLAGS = 4;
const SPAWN_NO_ROTATION = 1;
export const withNoRotationFromFlags = (item: Buffer) =>
  withField(item, (copy) => copy.writeUInt16LE(copy.readUInt16LE(ENTITY_SPAWN_FLAGS) | SPAWN_NO_ROTATION, ENTITY_SPAWN_FLAGS));
export const withInitFlagA = (item: Buffer, value: number) => withField(item, (copy) => copy.writeInt16LE(value, ENTITY_INIT_FLAGS));
export const withInitFlagB = (item: Buffer, value: number) => withField(item, (copy) => copy.writeInt16LE(value, ENTITY_INIT_FLAGS + 2));
export const withInitFlagC = (item: Buffer, value: number) => withField(item, (copy) => copy.writeInt16LE(value, ENTITY_INIT_FLAGS + 4));

// count ids for new entities, from the lowest up: not taken, nor the main object's, and at most ENTITY_IDS_MAX
export function newEntityIds(count: number, taken: Set<number>): number[] {
  const free = [];
  for (let id = 1; id <= ENTITY_IDS_MAX; id++) {
    if (!ENTITY_MAIN_IDS.includes(id) && !taken.has(id)) {
      free.push(id);
    }
  }
  if (free.length < count) {
    throw new Error(`${count + taken.size} objects, more than the game can have in a level (${free.length + taken.size})`);
  }
  return free.slice(0, count);
}

// a box placed in a level: its subtype, the zone it's in, its index in the zone's
// entities, and its id; a switch's number, or the number of the switch it's an outline of
export interface PlacedBox {
  subtype: number;
  zone: number;
  index: number;
  id: number;
  switch?: number;
  outline?: number;
}

const GAME_OUTLINES: number[] = [PLAIN_OUTLINE, IRON_OUTLINE]; // the game's own outline boxes

// the entity of a placed box, changed by change, in place in entities (a list per zone)
function changePlaced(entities: Buffer[][], { zone, index }: PlacedBox, change: (item: Buffer) => Buffer): void {
  entities[zone][index] = change(entities[zone][index]);
}

const isSwitchBox = (box: PlacedBox) => box.switch !== undefined;

// the outline boxes of switch number, in the order they're placed, but a switch last: each box filled
// in fills in the next, so a switch's own chain follows on from it (the game stops it there, until
// the switch is hit: src/pc/switchchain.h)
function outlinesOf(placedBoxes: PlacedBox[], number: number): PlacedBox[] {
  const outlines = placedBoxes.filter((box) => box.outline === number);
  return [...outlines.filter((box) => !isSwitchBox(box)), ...outlines.filter(isSwitchBox)];
}

// chains a switch's outline boxes and points the switch at the first; a switch among them keeps its own chain
function linkSwitch(entities: Buffer[][], switchBox: PlacedBox, outlines: PlacedBox[]): void {
  changePlaced(entities, switchBox, (item) => withInitFlagC(item, outlines[0]?.id ?? 0));
  outlines.forEach((outline, place) => {
    if (isSwitchBox(outline)) {
      return;
    }
    const next = outlines[place + 1]?.id ?? 0;
    changePlaced(entities, outline, (item) => withChainPlace(withInitFlagC(item, next), outline.subtype, place));
  });
}

// a game outline box's entity with its place in its chain marked; any other box's as it was
function withChainPlace(item: Buffer, subtype: number, place: number): Buffer {
  if (!GAME_OUTLINES.includes(subtype)) {
    return item;
  }
  if (place === 0) {
    return withInitFlagB(item, OUTLINE_FIRST);
  }
  return withInitFlagB(item, OUTLINE_REST);
}

// an error if an outline is of a switch that isn't among switches
function checkOutlinesHaveSwitches(placedBoxes: PlacedBox[], switches: PlacedBox[]): void {
  const numbers = new Set(switches.map((box) => box.switch));
  const orphan = placedBoxes.find((box) => box.outline !== undefined && !numbers.has(box.outline));
  if (orphan) {
    throw new Error(`an outline box is an outline of switch ${orphan.outline}, but the level has no switch ${orphan.outline}`);
  }
}

// numbers in words: "2", "2 and 3", "2, 3 and 4"
function listNumbers(numbers: number[]): string {
  if (numbers.length === 1) {
    return `${numbers[0]}`;
  }
  return `${numbers.slice(0, -1).join(", ")} and ${numbers[numbers.length - 1]}`;
}

// an error if a switch fills in more than one switch: only the last box of its chain can be one
function checkOneSwitchOutlineEach(switches: PlacedBox[]): void {
  for (const switchBox of switches) {
    const switchOutlines = switches.filter((box) => box.outline === switchBox.switch);
    if (switchOutlines.length > 1) {
      const numbers = listNumbers(switchOutlines.map((box) => box.switch!));
      throw new Error(`switch ${switchBox.switch} fills in switches ${numbers}, but a switch can fill in only one switch`);
    }
  }
}

// the switches hidden until one another is hit, going from switchBox to the switch it's an outline of (none if no loop)
function switchLoopFrom(switchBox: PlacedBox, switches: PlacedBox[]): number[] {
  const line: number[] = [];
  let current: PlacedBox | undefined = switchBox;
  while (current?.outline !== undefined && !line.includes(current.switch!)) {
    line.push(current.switch!);
    const outline: number = current.outline;
    current = switches.find((box) => box.switch === outline);
  }
  if (current === undefined || !line.includes(current.switch!)) {
    return [];
  }
  return line.slice(line.indexOf(current.switch!));
}

// an error if switches are outlines of one another in a loop, so none of them can be hit
function checkNoSwitchLoops(switches: PlacedBox[]): void {
  for (const switchBox of switches) {
    const loop = switchLoopFrom(switchBox, switches);
    if (loop.length > 0) {
      throw new Error(`switches ${listNumbers(loop)} are each hidden until another of them is hit, so none of them can be hit`);
    }
  }
}

// links each switch to the outline boxes with its number, in place in entities (a list per zone)
export function linkSwitches(entities: Buffer[][], placedBoxes: PlacedBox[]): void {
  const switches = placedBoxes.filter(isSwitchBox);
  checkOutlinesHaveSwitches(placedBoxes, switches);
  checkOneSwitchOutlineEach(switches);
  checkNoSwitchLoops(switches);
  for (const switchBox of switches) {
    linkSwitch(entities, switchBox, outlinesOf(placedBoxes, switchBox.switch!));
  }
}
