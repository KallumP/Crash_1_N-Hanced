// sort lists (slst, see src/formats/slst.h and src/slst.cpp): for each camera
// path point, the polygons the game draws, in the order it draws them
import { ByteWriter, padTo4 } from "./bytes";
import { ENTRY_SLST, PAGE_SIZE } from "./levelFiles";
import { entryBytes } from "./levelWriting";
import type { Vec3 } from "./vectors";
import type { BuiltPolygon } from "./worldGeometry";
import type { WorldVertex } from "./worldMeshes";

export const POLY_IDS_MAX = 16383; // polygons the game lists for custom levels (SLST_CUSTOM_POLY_IDS in src/slst.h)
const REACH_SEARCHES = 16;         // binary search steps for the reach of lists too big for a page
const SLST_FULL = 0;               // item types: SlstUpdate copies an even one, applies an odd one
const SLST_WIDE_CHANGE = 3;        // the format: src/pc/slst_wide.h
const SLST_WIDE_SINGLE = 0x8000;
export const SLST_NEAR = 64;       // how far in front of the camera a polygon has to be to be listed

// a polygon's id: flag:1, world mesh index:3, polygon index:12
export const polyId = (world: number, polygon: number) => (world << 12) | polygon;

function slstItem(type: number, words: number[]): Buffer {
  const writer = new ByteWriter().u16(words.length).u16(type);
  words.forEach((word) => writer.u16(word));
  return padTo4(writer.toBuffer());
}

const slstFull = (ids: number[]) => slstItem(SLST_FULL, ids);

const PAGE_HEADER_ONE_ENTRY = 16 + 4 * 2; // a page's header and offsets, holding just one entry (entryPageBytes)

export const slstFitsPage = (items: Buffer[]) =>
  entryBytes({ eid: 0, type: ENTRY_SLST, items }).length <= PAGE_SIZE - PAGE_HEADER_ONE_ENTRY;

interface Run {
  place: number;
  ids: number[];
}

const runWords = ({ place, ids }: Run) =>
  ids.length === 1 ? [SLST_WIDE_SINGLE | place, ids[0]] : [place, ids.length, ...ids];

// the ids of list not in other, as one side of a wide change
function changeSide(list: number[], other: Set<number>): number[] {
  const runs: Run[] = [];
  list.forEach((id, place) => {
    if (other.has(id)) { return; }
    const last = runs[runs.length - 1];
    if (last && last.place + last.ids.length === place) {
      last.ids.push(id);
    } else {
      runs.push({ place, ids: [id] });
    }
  });
  return [runs.length, ...runs.flatMap(runWords)];
}

// the wide change from before to after. both lists are in the same order, so it only takes out and puts in ids
export function slstChange(before: number[], after: number[]): Buffer {
  return slstItem(SLST_WIDE_CHANGE, [...changeSide(before, new Set(after)), ...changeSide(after, new Set(before))]);
}

// how far a side view sees either side of its camera: this much for each unit
// in front of it (the game's view is about 0.8), and a margin
const SIDE_VIEW_SLOPE = 1;
const SIDE_VIEW_MARGIN = 512;

// where a polygon is across a side view: its least and greatest x, and its
// farthest place along the view
export interface SideExtent {
  xMin: number;
  xMax: number;
  far: number;
}

// a side view's camera on its way from x to the next point's x
interface SideCamera {
  x: number;
  nextX: number;
}

interface ListedPolygon {
  zmax: number;
  zmid: number;
  id: number;
  side?: SideExtent;
}

// whether a side view sees a polygon from a camera at cameraZ anywhere on its
// way along x; the further away the polygon, the more the view takes in either side
function isAlongside({ xMin, xMax, far }: SideExtent, cameraZ: number, { x, nextX }: SideCamera): boolean {
  const reach = (cameraZ - far) * SIDE_VIEW_SLOPE + SIDE_VIEW_MARGIN;
  return xMax >= Math.min(x, nextX) - reach && xMin <= Math.max(x, nextX) + reach;
}

// whether a polygon is on screen: in front of the camera for the whole step to
// the next point, and in a side view, near enough either side of it
function isOnScreen(polygon: ListedPolygon, cameraZ: number, step: number, near: number, side?: SideCamera): boolean {
  if (polygon.zmax >= cameraZ - step - near) {
    return false;
  }
  if (!side || !polygon.side) {
    return true;
  }
  return isAlongside(polygon.side, cameraZ, side);
}

// the polygons on screen from a camera at cameraZ for the whole step to the next
// point, within reach of it, at most POLY_IDS_MAX (the nearest), farthest first by
// their middles
function listAt(
  polygons: ListedPolygon[],
  cameraZ: number,
  step: number,
  near: number,
  reach: number,
  side?: SideCamera,
): number[] {
  const withinReach = (polygon: ListedPolygon) => cameraZ - polygon.zmax <= reach; // zmax: its end nearest the camera
  let front = polygons.filter((polygon) => withinReach(polygon) && isOnScreen(polygon, cameraZ, step, near, side));
  if (front.length > POLY_IDS_MAX) { // too many to list: leave out the farthest
    front = [...front].sort((first, second) => second.zmax - first.zmax).slice(0, POLY_IDS_MAX);
  }
  return [...front].sort((first, second) => first.zmid - second.zmid || first.id - second.id).map(({ id }) => id);
}

// a sort list for a camera path along -z (cameras at cameraZs): for each point,
// the polygons (of each world, by their largest z, one list per world) that stay
// in front of the camera all the way to the next point, so none is ever drawn
// from behind the camera, which the renderer would project mirrored. each list
// holds up to POLY_IDS_MAX, the nearest; if the items wouldn't fit a page, only
// those within the farthest reach that fits.
//
// the game draws a list in order with no depth test (SwTransformAndShadeWorlds
// in src/pc/gfx/soft.cpp), so each is farthest first by the polygons' middles
// (worldZmid, laid out like worldZmax; their largest z if not given), which
// zoneSlst takes along the camera's view.
//
// LevelUpdate copies item 0 at the first point and item N (one past the last
// point) at the last, so those are full lists; between them, item k is the
// change from point k-1's list to point k's. as every list is in the same
// order, a change is only what comes into view and what leaves it, so a long
// path stays small
//
// a side view (sideView: each world's polygons' extents across it, and the
// cameras' x) lists only the polygons near enough either side of the camera to see
export function slstItems(
  worldZmax: number[][],
  cameraZs: number[],
  step: number,
  near: number,
  worldZmid = worldZmax,
  sideView?: SideView,
): Buffer[] {
  return slstEntry(worldZmax, cameraZs, step, near, worldZmid, sideView).items;
}

// slstItems, and how far ahead its lists reach: Infinity, or the reach they were cut to, to fit a page
export function slstEntry(
  worldZmax: number[][],
  cameraZs: number[],
  step: number,
  near: number,
  worldZmid = worldZmax,
  sideView?: SideView,
): { items: Buffer[]; reach: number } {
  const polygons = worldZmax.flatMap((zmaxes, world) => zmaxes.map((zmax, index) => ({
    zmax,
    zmid: worldZmid[world][index],
    id: polyId(world, index),
    side: sideView?.extents[world][index],
  })));
  const itemsWithin = (reach: number) => {
    const lists = cameraZs.map((cameraZ, index) =>
      listAt(polygons, cameraZ, step, near, reach, sideCameraAt(sideView, index)));
    const changes = lists.slice(1).map((list, index) => slstChange(lists[index], list));
    return [slstFull(lists[0]), ...changes, slstFull(lists[lists.length - 1])];
  };
  const everything = itemsWithin(Infinity);
  if (slstFitsPage(everything)) {
    return { items: everything, reach: Infinity };
  }
  const farthest = Math.max(...cameraZs) - polygons.reduce((least, { zmax }) => Math.min(least, zmax), Infinity);
  return farthestFittingItems(itemsWithin, farthest);
}

// cut by distance, not by count: a polygon then comes into view once and leaves once, and the level is drawn as far
// ahead all along the path. the items within the farthest reach that fits a page, searched up to farthest
function farthestFittingItems(itemsWithin: (reach: number) => Buffer[], farthest: number): { items: Buffer[]; reach: number } {
  let low = 0;
  let high = farthest;
  let best = itemsWithin(low);
  for (let search = 0; search < REACH_SEARCHES; search++) {
    const middle = (low + high) / 2;
    const items = itemsWithin(middle);
    if (slstFitsPage(items)) {
      low = middle;
      best = items;
    } else {
      high = middle;
    }
  }
  return { items: best, reach: low };
}

// a side view's polygons' extents across it, by world, and its cameras' x
export interface SideView {
  extents: SideExtent[][];
  cameraXs: number[];
}

// the side view's camera at a point, on its way to the next (staying put at the last)
function sideCameraAt(sideView: SideView | undefined, index: number): SideCamera | undefined {
  if (!sideView) {
    return undefined;
  }
  const { cameraXs } = sideView;
  return { x: cameraXs[index], nextX: cameraXs[index + 1] ?? cameraXs[index] };
}

// a world mesh a zone's sort list covers, with its offset into the zone's frame
// along z, and along x (a side view's neighbouring zones)
export interface ListedMesh {
  vertices: WorldVertex[];
  polygons: BuiltPolygon[];
  zOffset: number;
  xOffset?: number;
}

// how far a point is along a camera's view, backwards: its z and height seen by
// a camera facing -z and looking lookDown (radians) below level. as with z
// alone (a level camera), less is further in front
const backAlongView = (z: number, height: number, lookDown: number) => z * Math.cos(lookDown) + height * Math.sin(lookDown);

// each camera's place along its view, at the lower of its height and the next
// point's, as the camera may go down between them
function cameraPlaces(cameras: Vec3[], lookDown: number): number[] {
  return cameras.map(([, height, z], index) => {
    const lower = Math.min(height, (cameras[index + 1] ?? cameras[index])[1]);
    return backAlongView(z, lower, lookDown);
  });
}

// the place along the view of a polygon the camera never sees: behind every camera, so in no list
const NEVER_IN_FRONT = Infinity;

// each mesh's polygons' places along the view: their corners' furthest back
function polygonPlaces({ vertices, polygons, zOffset }: ListedMesh, lookDown: number): number[] {
  return polygons.map(({ corners, unseenByGameCamera }) => {
    if (unseenByGameCamera) {
      return NEVER_IN_FRONT;
    }
    return Math.max(...corners.map((index) => {
      const [, height, z] = vertices[index].at;
      return backAlongView(z + zOffset, height, lookDown);
    }));
  });
}

// each mesh's polygons' middles along the view, to draw them farthest first:
// looking down, what's lower is further along it, as a wall's foot is beyond its top
function polygonMiddles({ vertices, polygons, zOffset }: ListedMesh, lookDown: number): number[] {
  return polygons.map(({ corners }) => {
    const points = corners.map((index) => vertices[index].at);
    const middle = (axis: number) => points.reduce((sum, point) => sum + point[axis], 0) / points.length;
    return backAlongView(middle(2) + zOffset, middle(1), lookDown);
  });
}

// each mesh's polygons' extents across a side view: their corners' least and
// greatest x (offset into the zone's frame) and farthest place along the view
function polygonSideExtents({ vertices, polygons, zOffset, xOffset = 0 }: ListedMesh, lookDown: number): SideExtent[] {
  return polygons.map(({ corners }) => {
    const points = corners.map((index) => vertices[index].at);
    const xs = points.map(([x]) => x + xOffset);
    const places = points.map(([, height, z]) => backAlongView(z + zOffset, height, lookDown));
    return { xMin: Math.min(...xs), xMax: Math.max(...xs), far: Math.min(...places) };
  });
}

// a side view of the meshes from the cameras, or none for a view from behind
function sideViewOf(listed: ListedMesh[], cameras: Vec3[], lookDown: number, isSideView: boolean): SideView | undefined {
  if (!isSideView) {
    return undefined;
  }
  return { extents: listed.map((mesh) => polygonSideExtents(mesh, lookDown)), cameraXs: cameras.map(([x]) => x) };
}

// slstEntry for a zone's path (its cameras' points, looking lookDown below level)
// over the meshes it lists: its own (offset 0) and its neighbours'. a camera
// looking down sees the floor reaching back under it, so whether a polygon is
// in front is taken along its view, not along z. a side view lists only what's
// near enough either side of the camera to see
export function zoneSlst(listed: ListedMesh[], cameras: Vec3[], step: number, lookDown = 0, isSideView = false): { items: Buffer[]; reach: number } {
  const worldPlaces = listed.map((mesh) => polygonPlaces(mesh, lookDown));
  const viewStep = step * Math.cos(lookDown);
  const sideView = sideViewOf(listed, cameras, lookDown, isSideView);
  return slstEntry(worldPlaces, cameraPlaces(cameras, lookDown), viewStep, SLST_NEAR, listed.map((mesh) => polygonMiddles(mesh, lookDown)), sideView);
}
