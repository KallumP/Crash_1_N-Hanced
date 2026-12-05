// a custom level put together from a real one: a chain of zones along the
// route, each with its world meshes, collision, camera path, sort list and
// entities, and the code and textures they need from the real level
import { CORE_EXEC_SLOTS, cutLevel, packEntries } from "./cutLevel";
import { withDonorObjects, type DonorObject } from "./donorObjects";
import { entityType } from "./entities";
import { stringToEid } from "./entryIds";
import type { Route } from "./fit";
import { CAM_LEAD, cameraOffsets, routeOf, zonesDrawn } from "./route";
import { DEFAULT_CAMERA, type Camera } from "../src/camera";
import { ENTRY_SLST, ENTRY_WGEO, ENTRY_ZDAT, type Entry, type Level, type Page } from "./levelFiles";
import type { BuiltWorld } from "./mapTextures";
import type { LevelMusic } from "./music";
import { blocksRectBytes, type Block } from "./octree";
import { FOLLOW_CAM_MODE, pathBytes, type PathLink } from "./paths";
import { zoneSlst } from "./slst";
import type { Templates } from "./templates";
import type { Vec3 } from "./vectors";
import { readWorldHeader, worldHeaderBytes, worldPolygonBytes, worldVertexBytes } from "./worldGeometry";
import { loadTexturePages, ZONE_MIDI, zoneHeaderBytes, type ZoneWorld } from "./zones";

export const MAP_CELL = 128; // collision cells
export const LID_TEST = 0x1; // custom levels use the test level id (see src/common.h)

const CAMERA_ROTATION = [-181, 1, 0]; // the camera's rotation at each path point, as on n. sanity beach (its tilt first)
const ANGLE_UNITS = 4096; // a whole turn, in the game's angles
const CAMERA_ZOOM = 1700;
const DIRECTION_UNIT = 4096; // a path's direction is a unit vector with a 12 bit fraction

// the way a camera path runs: along the route (-z behind crash, +x beside him)
function pathDirection({ axis, way }: Route): Vec3 {
  const direction: Vec3 = [0, 0, 0];
  direction[axis] = way * DIRECTION_UNIT;
  return direction;
}

// what goes in one zone: where its corner is from the first zone's, collision
// blocks, world meshes (relative to the zone) and their headers' extra
// texinfos, camera path points relative to the zone (none for zones the camera
// never reaches) and entities
export interface ZonePlan {
  offset: Vec3;
  blocks: Block[];
  worlds: BuiltWorld[];
  texinfos: Buffer[];
  points: Vec3[];
  entities: Buffer[];
}

export interface Assembly {
  level: Level;            // the real level
  templates: Templates;
  size: Vec3;              // each zone's
  zones: ZonePlan[];       // the first at the template zone's origin, the rest each along the route from the one before
  step: number;            // between camera path points
  spawnZone: number;       // the zone crash (its first entity) starts in
  pageEids: number[];      // texture pages for the meshes' texinfos
  texturePages: Page[];
  donors: DonorObject[];   // objects taken from other levels, such as enemies jungle rollers doesn't have
  camera?: Camera;         // how the follow camera looks at crash (level.cfg's); as it always was without one
  music?: LevelMusic | null; // music from another level the zones play (level.cfg's); the real level's without one
  onCut?: (zone: number, reach: number) => void; // told of each zone whose sort list was cut to fit a page, and how far it reaches
}

// how far behind crash the game keeps the camera along its path (its zoom): its
// distance back, and what the game takes off it (CAMERA_ZOOM is the usual CAM_LEAD's)
function cameraZoom(camera: Camera): number {
  return cameraOffsets(camera).lead + CAMERA_ZOOM - CAM_LEAD;
}

// the camera's rotation at each path point: tilted down as much more than the
// usual as its angle is steeper
function cameraRotation(camera: Camera): number[] {
  const tilt = Math.round(((camera.angle - DEFAULT_CAMERA.angle) * ANGLE_UNITS) / 360);
  return [CAMERA_ROTATION[0] - tilt, CAMERA_ROTATION[1], CAMERA_ROTATION[2]];
}

// how far below level the camera looks (radians), from its rotation's tilt
const lookDown = (rotation: number[]) => (-rotation[0] * 2 * Math.PI) / ANGLE_UNITS;

const zonePrefix = (index: number) => `Bm${String(index).padStart(2, "0")}`; // a zone's entries are this and Z, S, W, 1, 2, 3
const zoneEid = (index: number) => stringToEid(`${zonePrefix(index)}Z`);
const worldEid = (zone: number, world: number) => stringToEid(zonePrefix(zone) + (world === 0 ? "W" : String(world)));
const sortListEid = (zone: number) => stringToEid(`${zonePrefix(zone)}S`);

function worldEntries({ templates, zones, pageEids }: Assembly, origins: Vec3[]): Entry[] {
  return zones.flatMap((zone, zoneIndex) => zone.worlds.map((world, index) => ({
    eid: worldEid(zoneIndex, index),
    type: ENTRY_WGEO,
    items: [
      worldHeaderBytes(templates.world.items[0], origins[zoneIndex], world.polygons.length, world.vertices.length, pageEids, zone.texinfos[index]),
      Buffer.concat(world.polygons.map(worldPolygonBytes)),
      Buffer.concat(world.vertices.map(worldVertexBytes)),
    ],
  })));
}

// the zone's neighbours: the zone before and the zone after, where there are
function neighboursOf(zoneIndex: number, zoneCount: number): number[] {
  const before = zoneIndex > 0 ? [zoneEid(zoneIndex - 1)] : [];
  const after = zoneIndex + 1 < zoneCount ? [zoneEid(zoneIndex + 1)] : [];
  return [...before, ...after];
}

// the paths a zone's path leads on to: back to the end of the one before, on to the start of the next
function pathLinks(zones: ZonePlan[], zoneIndex: number, neighbours: number[]): PathLink[] {
  const links: PathLink[] = [];
  if (zoneIndex > 0 && zones[zoneIndex - 1].points.length) {
    links.push([1, 1, 0, 2]);
  }
  const next = zoneIndex + 1;
  if (next < zones.length && zones[next].points.length) {
    links.push([2, neighbours.indexOf(zoneEid(next)) + 1, 0, 1]);
  }
  return links;
}

// the zones a zone draws (zonesDrawn), in the assembly's route
function drawnZones({ zones, camera = DEFAULT_CAMERA }: Assembly, zoneIndex: number): number[] {
  return zonesDrawn(zoneIndex, zones.length, routeOf(camera));
}

// a zone's camera path and its sort list, which lists the meshes of the zones
// it draws, each by its z offset from the zone
function zonePath(assembly: Assembly, zoneIndex: number, neighbours: number[]): { path: Buffer; sortList: Entry } {
  const { zones, step, camera = DEFAULT_CAMERA } = assembly;
  const zone = zones[zoneIndex];
  const rotation = cameraRotation(camera);
  const listed = drawnZones(assembly, zoneIndex).flatMap((drawn) => zones[drawn].worlds.map((world) => ({
    ...world,
    zOffset: zones[drawn].offset[2] - zone.offset[2],
    xOffset: zones[drawn].offset[0] - zone.offset[0],
  })));
  const path = pathBytes({
    slst: sortListEid(zoneIndex),
    points: zone.points.map(([x, y, z]) => [x, y, z, rotation[0], rotation[1], rotation[2]]),
    camMode: FOLLOW_CAM_MODE,
    zoom: cameraZoom(camera),
    averageNodeDistance: step,
    direction: pathDirection(routeOf(camera)),
    links: pathLinks(zones, zoneIndex, neighbours),
    followHeight: cameraOffsets(camera).height,
  });
  const isSideView = camera.view === "side";
  const { items, reach } = zoneSlst(listed, zone.points, step, lookDown(rotation), isSideView);
  if (reach < Infinity) {
    assembly.onCut?.(zoneIndex, reach);
  }
  const sortList = { eid: sortListEid(zoneIndex), type: ENTRY_SLST, items };
  return { path, sortList };
}

// a zone's entry (and its sort list's, if it has a path)
function zoneEntries(assembly: Assembly, zoneIndex: number, origins: Vec3[]): Entry[] {
  const { templates, zones, size } = assembly;
  const zone = zones[zoneIndex];
  const neighbours = neighboursOf(zoneIndex, zones.length);
  const worlds: ZoneWorld[] = drawnZones(assembly, zoneIndex).flatMap((drawn) => zones[drawn].worlds.map((_, index) => ({
    eid: worldEid(drawn, index),
    origin: origins[drawn],
  })));
  const pathAndList = zone.points.length ? zonePath(assembly, zoneIndex, neighbours) : null;
  const paths = pathAndList ? [pathAndList.path] : [];
  const header = zoneHeaderBytes(templates.header, zoneEid(zoneIndex), worlds, paths.length, zone.entities.length, neighbours);
  const rect = blocksRectBytes(origins[zoneIndex], size, zone.blocks, MAP_CELL);
  const zoneEntry = { eid: zoneEid(zoneIndex), type: ENTRY_ZDAT, items: [header, rect, ...paths, ...zone.entities] };
  return pathAndList ? [pathAndList.sortList, zoneEntry] : [zoneEntry];
}

// what to keep of the real level: the code for crash, the hud, the core objects
// and the entities' types, the texture pages the meshes use, and the zones'
// music (jungle rollers', with its instruments; aku aku's song is its second track)
// unless they play music from another level
function keptEids({ level, templates, zones, pageEids, music }: Assembly): number[] {
  const slots = new Set([...CORE_EXEC_SLOTS, ...zones.flatMap((zone) => zone.entities.map((entity) => entityType(entity)[0]))]);
  const execMap = level.nsd.ldat.execMap;
  const ownPages = readWorldHeader(templates.world.items[0]).pages.filter((page) => page !== 0);
  const ownMusic = music ? [] : [templates.header.readUInt32LE(ZONE_MIDI)];
  return [...[...slots].map((slot) => execMap[slot]), ...ownPages, ...pageEids, ...ownMusic];
}

// the pages music from another level takes: its entry, and its instruments' pages
function musicPages(music: LevelMusic | null | undefined): Page[] {
  if (!music) {
    return [];
  }
  return [...packEntries(music.entries), ...music.pages];
}

export function assembleLevel(assembly: Assembly): Level {
  const { templates, zones, spawnZone, texturePages, donors } = assembly;
  const origins = zones.map((zone) => templates.origin.map((value, axis) => value + zone.offset[axis]) as Vec3);
  const entries = [...worldEntries(assembly, origins), ...zones.flatMap((_, index) => zoneEntries(assembly, index, origins))];
  const out = withDonorObjects(cutLevel(assembly.level, keptEids(assembly)), donors);
  out.pages = [...packEntries(entries), ...out.pages, ...texturePages, ...musicPages(assembly.music)];
  out.nsd.ldat.lid = LID_TEST;
  out.nsd.ldat.zoneSpawn = zoneEid(spawnZone);
  out.nsd.ldat.pathIndexSpawn = 0;
  zones.forEach((_, index) => loadTexturePages(out, zoneEid(index)));
  return out;
}
