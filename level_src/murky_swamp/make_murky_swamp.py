# makes murky_swamp.obj, murky_swamp.mtl and its textures, in blender's axes
# (x across, y along the route, z up; written to the .obj as y up, -z along).
# run it from anywhere: python3 make_murky_swamp.py
import math
import os
import random

from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
NAME = "murky_swamp"

WATER_Z = -1.2   # the swamp water, a pit
# where walls end: at the water, not under it. the sort list orders faces only by
# their middle along the route, so a wall going under could be drawn after the
# water in front of it and show through in teeth
FLOOR_BOTTOM = WATER_Z
GRID = 8 / 400       # the builder snaps every corner to multiples of 8 units, at 400 a metre
TEXTURE_METRES = 2.6  # a texture's size on a face, as the builder repeats it
BANK_INNER = 11.0
BANK_OUTER = 15.0
LEVEL_START = -5.0
LEVEL_END = 440.4
MOUND_SHORE = 0.7  # the first mound's low shore, before its slopes
# the slopes up the first mound, for slippery slopes, one on each: how long each
# is along the route and how far it rises (14 degrees, a slippery slope's by
# default), half its width (as far as a slippery slope reaches either side of its
# line), the gap to jump from one to the next, where the first starts, their
# middle across the route, and how far either side of it the last two are
SLOPE_LENGTH = 5.0
SLOPE_RISE = 1.24
SLOPE_HALF = 0.8
SLOPE_GAP = 1.2
SLOPES_START = 125.0
SLOPES_MIDDLE = -0.8
SIDE_SLOPES = 2.3
SLOPE_ROWS = 3
MOUND = MOUND_SHORE + SLOPE_ROWS * SLOPE_RISE  # the first mound's top: the platform after its slopes
SHORE_SLOPE_ACROSS = (0.42, 0.5, 0.58)        # how far across the shore the first slope's left, middle and right are
HIGH_MOUND = 2.6   # the second's
WORN = "worn"      # a strip's cap worn ragged by the water


WORN_DEPTH = 0.8   # how far past its end a worn cap reaches, at most
# how far along the route a wall can face before the builder leaves it out
# (FACING in its faces.ts, 0.5), and a little over, as snapping to the grid turns a wall a little
FAR_WALL = 0.6


# a face's own uvs, all on its image: projected onto the plane it most faces,
# TEXTURE_METRES to the image, squeezed onto it if the face is bigger. the
# builder slices a face with uvs off its image every texture repeat across and
# up, so this keeps faces whole but for its slices along the route
def face_uvs(corners):
    a, b, c = corners[0], corners[1], corners[2]
    e1 = [b[k] - a[k] for k in range(3)]
    e2 = [c[k] - a[k] for k in range(3)]
    normal = [abs(e1[1] * e2[2] - e1[2] * e2[1]), abs(e1[2] * e2[0] - e1[0] * e2[2]), abs(e1[0] * e2[1] - e1[1] * e2[0])]
    facing = normal.index(max(normal))
    axes = [axis for axis in range(3) if axis != facing]
    flat = [(corner[axes[0]], corner[axes[1]]) for corner in corners]
    low = [min(point[k] for point in flat) for k in range(2)]
    size = max(TEXTURE_METRES, *(max(point[k] for point in flat) - low[k] for k in range(2)))
    return [((u - low[0]) / size, (v - low[1]) / size) for u, v in flat]


class Obj:
    def __init__(self):
        self.vertices = []
        self.uvs = []
        self.objects = {}  # name: {material: [(face's vertex indices, whether it's tiled)]}

    # every corner on the builder's grid, so building moves none of them and
    # faces that meet here still meet once built. a tiled face has no uvs of its
    # own: the builder repeats its texture across it, however big it is
    def face(self, obj, material, corners, tiled=False):
        corners = dedupe([on_grid(corner) for corner in corners])
        if len(corners) < 3:
            return
        start = len(self.vertices) + 1
        self.vertices.extend(corners)
        self.uvs.extend(face_uvs(corners))
        indices = list(range(start, start + len(corners)))
        self.objects.setdefault(obj, {}).setdefault(material, []).append((indices, tiled))

    def write(self, path):
        with open(path, "w") as out:
            out.write(f"# {NAME}, made by make_murky_swamp.py\nmtllib {NAME}.mtl\n")
            for x, y, z in self.vertices:
                out.write(f"v {x:.4f} {z:.4f} {-y + 0:.4f}\n")
            for u, v in self.uvs:
                out.write(f"vt {u:.4f} {v:.4f}\n")
            for obj, materials in self.objects.items():
                out.write(f"o {obj}\n")
                for material, faces in materials.items():
                    out.write(f"usemtl {material}\n")
                    for face, tiled in faces:
                        out.write("f " + " ".join(str(index) if tiled else f"{index}/{index}" for index in face) + "\n")


MESH = Obj()


def quad(obj, material, a, b, c, d, tiled=False):
    MESH.face(obj, material, [a, b, c, d], tiled)


def steps(start, end, most):
    count = max(1, math.ceil(abs(end - start) / most))
    return [start + (end - start) * k / count for k in range(count + 1)]


# a strip of floor along the route: sections (y, left x, right x, top z), its
# sides upright walls down to bottom, its ends capped
def strip(sections, top="moss", side="mud", bottom=FLOOR_BOTTOM, obj="terrain", caps=(True, True), across=None):
    across = across or steps(0, 1, 3.0 / max(max(r - l for _, l, r, _ in sections), 0.1))
    for (y0, l0, r0, z0), (y1, l1, r1, z1) in zip(sections, sections[1:]):
        for u0, u1 in zip(across, across[1:]):
            a = (l0 + (r0 - l0) * u0, y0, z0)
            b = (l0 + (r0 - l0) * u1, y0, z0)
            c = (l1 + (r1 - l1) * u1, y1, z1)
            d = (l1 + (r1 - l1) * u0, y1, z1)
            quad(obj, top, a, b, c, d)
        quad(obj, side, (l1, y1, z1), (l1, y1, bottom), (l0, y0, bottom), (l0, y0, z0))
        quad(obj, side, (r1, y1, z1), (r0, y0, z0), (r0, y0, bottom), (r1, y1, bottom))
    for (y, l, r, z), (_, nl, nr, _), cap, outward in ((*sections[:2], caps[0], -1), (*sections[:-3:-1], caps[1], 1)):
        if cap == WORN:
            cap = worn_edge(y, l, r)
        if callable(cap):
            ragged_cap([l + (r - l) * u for u in across], y, z, outward, cap, top, side, bottom, obj)
        elif cap:
            wall([l + (r - l) * u for u in across], y, z, bottom, outward, side, obj)


# an upright wall across the route at y, from z down to bottom, facing outward
# along it (-1 back, 1 on), with a corner at each of xs, so whatever meets it
# meets it corner to corner. tiled for a wall too big for one image: its texture
# repeats across it
def wall(xs, y, z, bottom, outward, material, obj="terrain", tiled=False):
    for x0, x1 in zip(xs, xs[1:]):
        if outward < 0:
            quad(obj, material, (x0, y, z), (x0, y, bottom), (x1, y, bottom), (x1, y, z), tiled)
        else:
            quad(obj, material, (x1, y, z), (x1, y, bottom), (x0, y, bottom), (x0, y, z), tiled)


# a strip's end worn ragged: past the row of corners xs at y, outward along the
# route (-1 at its start, 1 at its end) by offset(x). its top's corners along
# the strip are those corners, so it meets the strip corner to corner, with no cracks between
def ragged_cap(xs, y, z, outward, offset, top, side, bottom, obj):
    edge = lambda x: (x, y + outward * offset(x), z)
    outline = [(xs[0], y, z)]
    for xa, xb in zip(xs, xs[1:]):
        front = [on_grid(edge(x)) for x in steps(xa, xb, 0.4)]
        # on the grid before it's cut up, so snapping can't flip a thin triangle
        for corners in ear_clipped(dedupe([on_grid((xa, y, z)), *front, on_grid((xb, y, z))])):
            MESH.face(obj, top, facing_up(corners))
        outline.extend(front if xa == xs[0] else front[1:])
    outline.append((xs[-1], y, z))
    for p, q in zip(outline, outline[1:]):
        if p != q:
            a, b = (p, q) if outward < 0 else (q, p)
            quad(obj, side, a, (a[0], a[1], bottom), (b[0], b[1], bottom), b)


def on_grid(point):
    return tuple(round(value / GRID) * GRID for value in point)


# a polygon's corners without any repeated one after another, nor the last repeating the first
def dedupe(corners):
    kept = [c for c, previous in zip(corners, corners[-1:] + corners[:-1]) if c != previous]
    return kept or corners[:1]


def turn(a, b, c):
    return (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])


def inside_or_on(p, a, b, c):
    return turn(a, b, p) >= 0 and turn(b, c, p) >= 0 and turn(c, a, p) >= 0


# a polygon seen from above cut into triangles that never fold over each other,
# however its outline wobbles: each cut takes off a corner with nothing else inside it
def ear_clipped(corners):
    if sum(turn(corners[0], p, q) for p, q in zip(corners[1:], corners[2:])) < 0:
        corners = corners[::-1]
    triangles = []
    while len(corners) > 3:
        for k in range(len(corners)):
            a, b, c = corners[k - 1], corners[k], corners[(k + 1) % len(corners)]
            others = [p for p in corners if p not in (a, b, c)]
            if turn(a, b, c) > 1e-12 and not any(inside_or_on(p, a, b, c) for p in others):
                triangles.append([a, b, c])
                del corners[k]
                break
        else:
            raise ValueError(f"no corner to cut off of {corners}")
    if turn(*corners) > 1e-12:
        triangles.append(corners)
    return triangles


# how far a worn cap reaches past its strip's end at y, l to r across, at x:
# none at its sides, rounding its corners, and wobbling across its middle
def worn_edge(y, l, r):
    def offset(x):
        u = (x - l) / (r - l)
        if u <= 1e-9 or u >= 1 - 1e-9:
            return 0.0
        wobble = 0.6 + 0.25 * math.sin(1.4 * x + y) + 0.15 * math.sin(3.1 * x + 2 * y)
        return WORN_DEPTH * math.sqrt(math.sin(math.pi * u)) * wobble
    return offset


# a top face's corners in the order that faces it up: anticlockwise seen from above
def facing_up(corners):
    (ax, ay, _), (bx, by, _), (cx, cy, _) = corners
    return corners if (bx - ax) * (cy - ay) - (cx - ax) * (by - ay) > 0 else corners[::-1]


# a shore's edge at x, worn by the water: the same at any y for the same x,
# so floors that meet there meet edge to edge. it wobbles slowly: sampled every
# metre, a quicker wobble zigzags, which looks like a sawtooth seen at a slant
def ragged(x, y):
    return x + 0.3 * math.sin(0.35 * y + 1.7 * x) + 0.12 * math.sin(0.9 * y + x)


# a run of floor from y0 to y1, sections every 1 m so it can bend
def run(y0, y1, left, right, z=0.0, **options):
    ys = steps(y0, y1, 1.0)
    value = lambda f, y: f(y) if callable(f) else f
    strip([(y, ragged(value(left, y), y), ragged(value(right, y), y), value(z, y)) for y in ys], **options)


# a round stump or tussock: a ring of upright sides round a flat top
def floe(cx, cy, radius, z, top="moss", side="mud", bottom=FLOOR_BOTTOM, sides=10, wobble=0.06, seed=0):
    rng = random.Random(seed)
    ring = []
    for k in range(sides):
        angle = 2 * math.pi * k / sides
        r = radius * (1 + rng.uniform(-wobble, wobble))
        ring.append((cx + r * math.cos(angle), cy + r * math.sin(angle)))
    # its top a fan round the centre and a ring of quads round that, no face
    # longer along the route than a piece, so the builder cuts none of them
    middle = lambda x, y: ((cx + x) / 2, (cy + y) / 2, z)
    for k in range(sides):
        (x0, y0), (x1, y1) = ring[k], ring[(k + 1) % sides]
        MESH.face("terrain", top, [(cx, cy, z), middle(x0, y0), middle(x1, y1)])
        quad("terrain", top, middle(x0, y0), (x0, y0, z), (x1, y1, z), middle(x1, y1))
        # the builder draws no wall facing well away from the camera, along the
        # route, so there's none. one facing only a little away has to be there:
        # off to the side of the route the camera sees round to it, and with no
        # wall, through the hole in the water under the top to the sky
        faces_along_the_route = (x0 - x1) / math.hypot(x1 - x0, y1 - y0)
        if faces_along_the_route <= FAR_WALL:
            quad("terrain", side, (x0, y0, z), (x0, y0, bottom), (x1, y1, bottom), (x1, y1, z))
    return ring


# a swamp cypress: its trunk flaring out at its foot, a flat, spreading crown
# and moss hanging from it on the side the camera sees
def cypress(x, y, z, height, seed):
    rng = random.Random(seed)
    sides = 5
    around = lambda r, k, h: (x + r * math.cos(2 * math.pi * k / sides), y + r * math.sin(2 * math.pi * k / sides), h)
    rings = [(z, 0.7), (z + 0.6, 0.36), (z + height * 0.8, 0.2)]
    for (z0, r0), (z1, r1) in zip(rings, rings[1:]):
        for k in range(sides):
            quad("scenery", "bark", around(r1, k, z1), around(r0, k, z0), around(r0, k + 1, z0), around(r1, k + 1, z1))
    for tier in range(2):
        bottom = z + height * (0.62 + 0.16 * tier)
        top = bottom + height * 0.18
        # every face of the crown reaching more than a piece along the route, so the builder cuts all alike
        radius = max(1.6, (2.8 - 0.8 * tier) * height / 6 * rng.uniform(0.9, 1.1))
        for k in range(6):
            a0, a1 = 2 * math.pi * k / 6, 2 * math.pi * (k + 1) / 6
            p0 = (x + radius * math.cos(a0), y + radius * math.sin(a0), bottom)
            p1 = (x + radius * math.cos(a1), y + radius * math.sin(a1), bottom)
            MESH.face("scenery", "cypress", [p1, (x, y, top), p0])
            if tier == 0 and math.sin(a0) < -0.2:
                hanging_moss(p0[0], p0[1], bottom, rng.uniform(0.8, 1.8))


# a strand of moss hanging from a branch, facing the camera
def hanging_moss(x, y, z, length):
    MESH.face("scenery", "hanging_moss", [(x - 0.2, y, z), (x, y, z - length), (x + 0.2, y, z)])


# a clump of reeds standing in the water, facing the camera
def reeds(x, y, seed):
    rng = random.Random(seed)
    for _ in range(3):
        foot_x, foot_y = x + rng.uniform(-0.5, 0.5), y + rng.uniform(-0.3, 0.3)
        tip = (foot_x + rng.uniform(-0.3, 0.3), foot_y, WATER_Z + rng.uniform(1.0, 2.0))
        MESH.face("scenery", "reed", [(foot_x - 0.08, foot_y, WATER_Z), (foot_x + 0.08, foot_y, WATER_Z), tip])


# a dead tree's stump standing in the water, off the route
def snag(x, y, height, radius, seed):
    floe(x, y, radius, WATER_Z + height, top="moss", side="bark", sides=7, wobble=0.15, seed=seed)


# a boulder at height z: sunk into the floor there, or, off the floor's edge,
# standing in the water
def boulder(x, y, z, size, seed):
    bottom = max(z - 1.4, WATER_Z) if is_on_a_floor(x, y, z) else WATER_Z
    floe(x, y, size, z + size * 0.7, top="moss", side="bank", bottom=bottom, sides=7, wobble=0.25, seed=seed)


def is_on_a_floor(x, y, z):
    point = (x, y, z)
    return any(abs(top[0][2] - z) < 1e-6 and inside_or_on(point, *top)
               for top in terrain_triangles() if area_from_above(top) > 1e-9)


def wave(y, seed, amount=0.6):
    return amount * (math.sin(y * 0.21 + seed) * 0.6 + math.sin(y * 0.073 + seed * 2.3) * 0.4)


BANK_SEEDS = {-1: 1.0, 1: 4.0}
BANK_STEP = 2.0


# where a bank's muddy face meets the water, on the left (-1) or the right (1)
def bank_foot(sign, y):
    return sign * (BANK_INNER + wave(y, BANK_SEEDS[sign]))


# the banks either side: an upright muddy face over the water, grass on top
# rising away from it, cypresses, and reeds at its foot
def banks():
    ys = steps(LEVEL_START, LEVEL_END, BANK_STEP)
    for sign, seed in BANK_SEEDS.items():
        inner = [bank_foot(sign, y) for y in ys]
        rise = [3.2 + wave(y, seed + 7, 0.8) for y in ys]
        for k in range(len(ys) - 1):
            y0, y1 = ys[k], ys[k + 1]
            i0, i1 = inner[k], inner[k + 1]
            z0, z1 = rise[k], rise[k + 1]
            o0 = o1 = sign * BANK_OUTER
            m0, m1 = (i0 + o0) / 2, (i1 + o1) / 2
            hi0, hi1 = z0 + 2.2, z1 + 2.2
            face = [(i1, y1, z1), (i1, y1, FLOOR_BOTTOM), (i0, y0, FLOOR_BOTTOM), (i0, y0, z0)]
            tops = [[(i0, y0, z0), (m0, y0, hi0), (m1, y1, hi1), (i1, y1, z1)],
                    [(m0, y0, hi0), (o0, y0, hi0 + 0.6), (o1, y1, hi1 + 0.6), (m1, y1, hi1)]]
            if sign < 0:
                face = face[::-1]
                tops = [t[::-1] for t in tops]
            quad("terrain", "bank", *face)
            for t in tops:
                quad("terrain", "grass", *t)
        for j in range(1, len(ys) - 1, 2):
            rng = random.Random(j * 31 + int(seed))
            into = rng.uniform(1.4, 2.8)
            half = (BANK_OUTER - abs(inner[j])) / 2
            ground = rise[j] + (2.2 * into / half if into <= half else 2.2 + 0.6 * (into - half) / half)
            if rng.random() < 0.5:
                cypress(inner[j] + sign * into, ys[j], ground - 0.2, rng.uniform(5.0, 8.0), j * 13 + int(seed))
            if rng.random() < 0.6:
                reeds(inner[j] - sign * rng.uniform(0.5, 1.2), ys[j] + 1, j * 7 + int(seed))


# the walls closing the start and the end, from bank to bank: far wider than the bank's image
def end_walls():
    for y, outward in ((LEVEL_START, 1), (LEVEL_END, -1)):
        xs = [-BANK_OUTER, bank_foot(-1, y), bank_foot(1, y), BANK_OUTER]
        wall(xs, y, 7.0, FLOOR_BOTTOM, outward, "bank", tiled=True)


# the water from bank to bank, its edges on the banks' feet: none hidden under
# them, where it could be drawn over a bank's face
# the water: wherever between the banks no terrain top covers it, so none lies
# hidden under a floor, where the sort list could draw it over the floor. the
# route is cut into bands at every top's corner, each band's uncovered spans
# being water; a span carries on into the next band while the same two edges
# bound it, and has a corner at every top's corner on its ends' lines
def water():
    tops = [triangle for triangle in terrain_triangles() if area_from_above(triangle) > 1e-9]
    corners_at = {}
    for triangle in tops:
        for x, y, _ in triangle:
            corners_at.setdefault(y, set()).add(x)
    lines = sorted(y for y in corners_at if LEVEL_START <= y <= LEVEL_END)
    open_spans = {}
    for y0, y1 in zip(lines, lines[1:]):
        middle = (y0 + y1) / 2
        spans = {bounds: start for bounds in uncovered_spans(tops, middle)
                 for start in [open_spans.pop(bounds, y0)]}
        for bounds, start in open_spans.items():
            water_span(bounds, start, y0, corners_at)
        open_spans = spans
    for bounds, start in open_spans.items():
        water_span(bounds, start, lines[-1], corners_at)


def terrain_triangles():
    for faces in MESH.objects["terrain"].values():
        for face, _ in faces:
            corners = [MESH.vertices[index - 1] for index in face]
            for k in range(1, len(corners) - 1):
                yield corners[0], corners[k], corners[k + 1]


def area_from_above(triangle):
    return turn(*triangle) / 2


# the edges bounding each span across the route at y that no top covers,
# between the banks: (the left one, the right one), each an edge's two ends
def uncovered_spans(tops, y):
    covered = []
    for triangle in tops:
        crossing = [(a, b) for a, b in zip(triangle, triangle[1:] + triangle[:1]) if min(a[1], b[1]) < y < max(a[1], b[1])]
        if len(crossing) == 2:
            covered.append(sorted((x_along(edge, y), edge) for edge in crossing))
    covered.sort(key=lambda span: span[0][0])
    merged = []  # [left, right, left edge, right edge], each a run of tops touching each other
    for (left, left_edge), (right, right_edge) in covered:
        if merged and left <= merged[-1][1] + 1e-9:
            if right > merged[-1][1]:
                merged[-1][1], merged[-1][3] = right, right_edge
        else:
            merged.append([left, right, left_edge, right_edge])
    return [(merged[k][3], merged[k + 1][2]) for k in range(len(merged) - 1)]


def x_along(edge, y):
    (ax, ay, _), (bx, by, _) = edge
    if y == ay:
        return ax
    if y == by:
        return bx
    return ax + (bx - ax) * (y - ay) / (by - ay)


# a span of water from y0 to y1 between its two edges: a strip from its corners
# along y0 to its corners along y1
def water_span(bounds, y0, y1, corners_at):
    left, right = bounds
    ends = []
    for y in (y0, y1):
        # a corner partway along an edge is rounded onto the grid under the top
        # beside it, so the water never stops short of the edge and leaves a slit
        l = math.floor(x_along(left, y) / GRID + 1e-6) * GRID
        r = math.ceil(x_along(right, y) / GRID - 1e-6) * GRID
        ends.append(dedupe([(x, y, WATER_Z) for x in [l, *sorted(x for x in corners_at[y] if l < x < r), r]]))
    near, far = ends
    i = j = 0
    while i < len(near) - 1 or j < len(far) - 1:
        if j == len(far) - 1 or (i < len(near) - 1 and near[i + 1][0] <= far[j + 1][0]):
            corners = [near[i], near[i + 1], far[j]]
            i += 1
        else:
            corners = [near[i], far[j + 1], far[j]]
            j += 1
        if abs(turn(*corners)) > 1e-12:
            MESH.face("pit_water", "water", facing_up(corners), tiled=True)


def lerp(a, b, t):
    return a + (b - a) * max(0.0, min(1.0, t))


def stumps(spots, seed):
    for k, (x, y, z) in enumerate(spots):
        floe(x, y, 1.15, z, top="moss", side="bark", sides=9, wobble=0.1, seed=seed + k)


def tussocks(spots, seed):
    for k, (x, y, z) in enumerate(spots):
        floe(x, y, 1.35, z, top="moss", side="mud", sides=10, wobble=0.15, seed=seed + k)


# where each island's middle is across the route, at y along it
ISLAND_TWO = lambda y: lerp(0, 2, (y - 29) / 19)
ISLAND_THREE = lambda y: lerp(2, -1, (y - 62) / 18)
# the first mound's shore bends across to where its slopes start, which run straight along the route
MOUND_MIDDLE = lambda y: lerp(-2, SLOPES_MIDDLE, (y - 120) / (SLOPES_START - 120))
ISLAND_FOUR = lambda y: lerp(0, 3, (y - 253.4) / 21)
ISLAND_FIVE = lambda y: lerp(-1, -3, (y - 290.4) / 20)
HIGH_MOUND_MIDDLE = lambda y: lerp(-0.6, 2, (y - 384.4) / 26)

# the hollow log lying in the water midway: where it starts and ends along the
# route, its floor's height, its hollow's and its bark's radius, its roof's stretch, how far each
# of its ends flares out, as a funnel, and over how many metres
LOG = (194.0, 214.0)
LOG_FLOOR = 0.4
LOG_HOLLOW = 2.0
LOG_BARK = 2.5
LOG_ROOF = 1.5  # how much taller than round its upper half is, hollow and bark: headroom, and more of a way in for the camera
LOG_FLARE = 0.45
LOG_FLARE_LENGTH = 4.0
LOG_OPEN = 60  # degrees either side of its top the funnels are rotted open, so the camera sees in: the builder leaves out any face pointing further down than this
LOG_ANGLES = [22.5 * k for k in range(17)]  # round the log from its top, its last corner its first again


# how much wider than its middle the log is at y: flaring out towards its ends
def log_flare(y):
    into = min(y - LOG[0], LOG[1] - y)
    return 1 + LOG_FLARE * max(0.0, 1 - into / LOG_FLARE_LENGTH) ** 2


# the angles round the log at y, and the hollow's outline and the bark's across
# it, a corner of each at each of LOG_ANGLES, where the funnels' openings end and where the hollow's floor meets its sides. the bark sits on the water, however wide; the hollow's
# middle is a little higher than the bark's, so no corner of the log's ends
# shares a height with the one beside it, and its floor is level
def log_outlines(y):
    flare = log_flare(y)
    bark_radius, hollow_radius = LOG_BARK * flare, LOG_HOLLOW * flare
    bark_middle = WATER_Z + bark_radius
    hollow_middle = bark_middle + 0.05
    floor_edge = math.degrees(math.acos((LOG_FLOOR - hollow_middle) / hollow_radius))
    angles = sorted([*LOG_ANGLES, LOG_OPEN, 360 - LOG_OPEN, floor_edge, 360 - floor_edge])
    def hollow(angle):
        a = math.radians(angle)
        x, z = hollow_radius * math.sin(a), hollow_middle + hollow_radius * raised(math.cos(a))
        if z < LOG_FLOOR:
            along = (LOG_FLOOR - hollow_middle) / math.cos(a)
            x, z = along * math.sin(a), LOG_FLOOR
        return x, z
    bark = lambda angle: (bark_radius * math.sin(math.radians(angle)), bark_middle + bark_radius * raised(math.cos(math.radians(angle))))
    return angles, [hollow(angle) for angle in angles], [bark(angle) for angle in angles], hollow_middle, bark_middle


# how far up from the log's middle a corner is, for its share of the radius there: its upper half is stretched
def raised(up):
    return up * LOG_ROOF if up > 0 else up


# a face's corners in the order that faces it towards direction
def facing(corners, direction):
    a, b, c = corners[0], corners[1], corners[2]
    e1 = [b[k] - a[k] for k in range(3)]
    e2 = [c[k] - a[k] for k in range(3)]
    normal = [e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]]
    return corners if sum(normal[k] * direction[k] for k in range(3)) > 0 else corners[::-1]


# whether the log is rotted open between two angles round it, along a funnel
def is_open(angle0, angle1, in_funnel):
    near_top = lambda angle: min(angle, 360 - angle) <= LOG_OPEN + 1e-6
    return in_funnel and near_top(angle0) and near_top(angle1)


# a face between the hollow's corner and the bark's at each of two places, facing direction
def cut_face(hollow0, bark0, hollow1, bark1, direction):
    MESH.face("terrain", "heartwood", facing([hollow0, bark0, bark1, hollow1], direction))


def hollow_log():
    ys = steps(*LOG, 1.0)
    sections = [(y, *log_outlines(y)) for y in ys]
    funnel_ends = (LOG[0] + LOG_FLARE_LENGTH, LOG[1] - LOG_FLARE_LENGTH)
    in_funnel = lambda y0, y1: y1 <= funnel_ends[0] + 1e-6 or y0 >= funnel_ends[1] - 1e-6
    for (y0, angles, hollow0, bark0, hm0, bm0), (y1, _, hollow1, bark1, hm1, bm1) in zip(sections, sections[1:]):
        for k in range(len(hollow0) - 1):
            if is_open(angles[k], angles[k + 1], in_funnel(y0, y1)):
                continue
            (ha, hza), (hb, hzb), (hc, hzc), (hd, hzd) = hollow0[k], hollow0[k + 1], hollow1[k + 1], hollow1[k]
            inward = (-(ha + hb) / 2, 0, (hm0 + hm1) / 2 - (hza + hzb) / 2)
            MESH.face("terrain", "heartwood", facing([(ha, y0, hza), (hb, y0, hzb), (hc, y1, hzc), (hd, y1, hzd)], inward))
            (ba, bza), (bb, bzb), (bc, bzc), (bd, bzd) = bark0[k], bark0[k + 1], bark1[k + 1], bark1[k]
            outward = ((ba + bb) / 2, 0, (bza + bzb) / 2 - (bm0 + bm1) / 2)
            MESH.face("terrain", "bark", facing([(ba, y0, bza), (bb, y0, bzb), (bc, y1, bzc), (bd, y1, bzd)], outward))
            # the rotted edge, where the wood stops beside the opening
            for edge, other in ((k, k + 1), (k + 1, k)):
                beside = (edge - 1, edge) if edge == k else (edge, edge + 1)
                if 0 <= beside[0] and beside[1] < len(angles) and is_open(angles[beside[0]], angles[beside[1]], in_funnel(y0, y1)):
                    (hx0, hz0), (bx0, bz0), (hx1, hz1), (bx1, bz1) = hollow0[edge], bark0[edge], hollow1[edge], bark1[edge]
                    toward = (hollow0[other][0] - hx0) * -1, 0, 1
                    cut_face((hx0, y0, hz0), (bx0, y0, bz0), (hx1, y1, hz1), (bx1, y1, bz1), toward)
    # the log's ends, and where each funnel's opening stops along it
    for (y, angles, hollow, bark, _, _), outward, opening in ((sections[0], -1, True), (sections[-1], 1, True)):
        for k in range(len(hollow) - 1):
            if not is_open(angles[k], angles[k + 1], opening):
                cut_face((hollow[k][0], y, hollow[k][1]), (bark[k][0], y, bark[k][1]),
                         (hollow[k + 1][0], y, hollow[k + 1][1]), (bark[k + 1][0], y, bark[k + 1][1]), (0, outward, 0))
    for funnel_end, toward in zip(funnel_ends, (-1, 1)):
        y, angles, hollow, bark, _, _ = next(section for section in sections if abs(section[0] - funnel_end) < 1e-6)
        for k in range(len(hollow) - 1):
            if is_open(angles[k], angles[k + 1], True):
                cut_face((hollow[k][0], y, hollow[k][1]), (bark[k][0], y, bark[k][1]),
                         (hollow[k + 1][0], y, hollow[k + 1][1]), (bark[k + 1][0], y, bark[k + 1][1]), (0, toward, 0))


# the first mound: a low shore, then slopes for slippery slopes to go on, in a
# colour of their own, a jump apart: one up from the shore, one after it, then
# one either side, and past them a platform to stand on, its top
def mound():
    left = lambda y: MOUND_MIDDLE(y) - 5
    right = lambda y: MOUND_MIDDLE(y) + 5
    run(120, SLOPES_START, left, right, MOUND_SHORE, caps=(WORN, True), across=[0, 0.21, *SHORE_SLOPE_ACROSS, 0.79, 1])
    l, r = ragged(left(SLOPES_START), SLOPES_START), ragged(right(SLOPES_START), SLOPES_START)
    shore_corners = (l + (r - l) * SHORE_SLOPE_ACROSS[0], l + (r - l) * SHORE_SLOPE_ACROSS[-1])
    slope(0, SLOPES_MIDDLE, foot=shore_corners, caps=(False, True))
    slope(1, SLOPES_MIDDLE)
    slope(2, SLOPES_MIDDLE - SIDE_SLOPES)
    slope(2, SLOPES_MIDDLE + SIDE_SLOPES)
    run(slope_start(SLOPE_ROWS), 150, SLOPES_MIDDLE - 4, SLOPES_MIDDLE + 4, MOUND, caps=(True, WORN))


# where along the route a row of the mound's slopes starts, the first row 0
def slope_start(row):
    return SLOPES_START + row * (SLOPE_LENGTH + SLOPE_GAP)


# one of the mound's slopes, in its row, its middle across the route at middle:
# straight along the route, but for the first, whose foot is the shore's corners
def slope(row, middle, foot=None, caps=(True, True)):
    y0 = slope_start(row)
    foot = foot or (middle - SLOPE_HALF, middle + SLOPE_HALF)
    up = lambda y: (y - y0) / SLOPE_LENGTH
    strip([(y, lerp(foot[0], middle - SLOPE_HALF, up(y)), lerp(foot[1], middle + SLOPE_HALF, up(y)),
            MOUND_SHORE + (row + up(y)) * SLOPE_RISE) for y in steps(y0, y0 + SLOPE_LENGTH, 1.0)],
          top="slick", caps=caps, across=[0, 0.5, 1])

# the route, start to end: islands of mud and moss, a jump apart, over the water
def route():
    narrowing = lambda y: lerp(5, 3.5, (y - 8) / 6)
    run(-3.5, 14, lambda y: -narrowing(y), narrowing, 0.0, caps=(WORN, WORN))
    stumps(((-0.8, 16.6, 0.3), (1.0, 19.8, 0.6), (-0.6, 23.0, 0.4), (0.8, 26.2, 0.1)), seed=10)
    run(29.2, 48, lambda y: ISLAND_TWO(y) - 4, lambda y: ISLAND_TWO(y) + 4, 0.0, caps=(WORN, WORN))
    # a fallen log over to the next island
    strip([(y, 1.3, 2.7, 0.2) for y in steps(49.2, 61.0, 1.0)], top="bark", side="bark")
    run(62.2, 80, lambda y: ISLAND_THREE(y) - 4.5, lambda y: ISLAND_THREE(y) + 4.5, 0.2, caps=(WORN, WORN))
    # open water from here to the mound, 40 m of it: crossed on obstacles placed in the editor
    mound()
    stumps(((1.6, 152.4, 3.6), (-0.2, 155.6, 2.6), (1.4, 158.8, 1.6), (-0.4, 162.0, 0.8)), seed=30)
    run(164.6, 176, -4, 4, LOG_FLOOR, caps=(WORN, WORN))
    tussocks(((0.0, 179.4, 0.3), (2.0, 182.6, 0.5), (0.0, 185.8, 0.3)), seed=90)
    # through a hollow log, a hop from a small island at either end
    run(188.4, LOG[0] - 1, -4, 4, LOG_FLOOR, caps=(WORN, WORN))
    hollow_log()
    run(LOG[1] + 1, 224, -4, 4, LOG_FLOOR, caps=(WORN, WORN))
    # too far apart to jump between: the gaps are crossed on obstacles placed in the editor
    tussocks(((-1.0, 227.2, 0.3), (1.0, 236.8, 0.6)), seed=95)
    stumps(((-1.0, 244.0, 0.6),), seed=80)
    run(253.0, 274.4, lambda y: ISLAND_FOUR(y) - 4.5, lambda y: ISLAND_FOUR(y) + 4.5, 0.0, caps=(WORN, WORN))
    # open water to the fifth island, crossed on obstacles placed in the editor
    run(289.8, 310.4, lambda y: ISLAND_FIVE(y) - 4, lambda y: ISLAND_FIVE(y) + 4, 0.3, caps=(WORN, WORN))
    # open water from here to the high mound, 74 m of it: crossed on obstacles placed in the editor
    run(384.4, 410.4, lambda y: HIGH_MOUND_MIDDLE(y) - 5, lambda y: HIGH_MOUND_MIDDLE(y) + 5,
        lambda y: lerp(0.9, HIGH_MOUND, (y - 390.4) / 10), caps=(WORN, WORN))
    # open water to the end island, crossed on obstacles placed in the editor
    # the end island, against the end wall
    run(425.0, LEVEL_END, -5.5, 5.5, 0.0, caps=(WORN, False))


# trees and mossy stones on the islands, clear of the way across them
def island_scenery():
    for k, (x, y, z) in enumerate(((-3.0, 4, 0.0), (ISLAND_TWO(40) + 2.6, 40, 0.0), (ISLAND_THREE(70) - 3.0, 70, 0.2),
                                   (SLOPES_MIDDLE - 3.0, 147, MOUND), (2.6, 170, LOG_FLOOR), (-2.4, 220, LOG_FLOOR),
                                   (ISLAND_FOUR(264.4) + 2.6, 264.4, 0.0), (ISLAND_FIVE(300.4) - 2.6, 300.4, 0.3),
                                   (HIGH_MOUND_MIDDLE(400.4) - 3.2, 400.4, HIGH_MOUND),
                                   (3.6, 432.4, 0.0))):
        cypress(x, y, z, 6.5 + k % 3, 50 + k)
    for k, (x, y, z) in enumerate(((2.6, 7, 0.0), (ISLAND_TWO(34) - 2.4, 34, 0.0), (ISLAND_THREE(76) + 2.8, 76, 0.2),
                                   (SLOPES_MIDDLE + 3.0, 148, MOUND), (-2.6, 167, LOG_FLOOR),
                                   (ISLAND_FOUR(258.4) - 2.4, 258.4, 0.0), (ISLAND_FIVE(294.4) + 2.4, 294.4, 0.3),
                                   (HIGH_MOUND_MIDDLE(406.4) + 3.0, 406.4, HIGH_MOUND),
                                   (-3.4, 428.4, 0.0))):
        boulder(x, y, z, 0.7, 70 + k)


# along the route, the stretch of the last open water with no dead stumps at its sides: obstacles
# placed in the editor go there
NO_SNAGS = (337, 373)


# dead stumps standing in the water either side of the route. one left out still takes its
# numbers from rng, so the others stay as they are
def snags():
    rng = random.Random(5)
    for k, y in enumerate(range(8, int(LEVEL_END) - 8, 9)):
        if LOG[0] - 3 < y < LOG[1] + 3:
            continue
        side = -1 if k % 2 else 1
        x = side * rng.uniform(8.0, 9.2)
        snag_y, height, radius = y + rng.uniform(-2, 2), rng.uniform(0.6, 3.0), rng.uniform(0.4, 0.7)
        has_reeds = rng.random() < 0.5
        if has_reeds:
            reeds_y = y + rng.uniform(-1, 1)
        if NO_SNAGS[0] < y < NO_SNAGS[1]:
            continue
        snag(x, snag_y, height, radius, 200 + k)
        if has_reeds:
            reeds(x - side * 0.9, reeds_y, 300 + k)


def texture(name, base, noise, seed, extra=None):
    rng = random.Random(seed)
    size = 128
    image = Image.new("RGB", (size, size), base)
    pixels = image.load()
    for y in range(size):
        for x in range(size):
            d = rng.randint(-noise, noise)
            r, g, b = pixels[x, y]
            pixels[x, y] = (max(0, min(255, r + d)), max(0, min(255, g + d)), max(0, min(255, b + d)))
    if extra:
        extra(image, rng)
    image.save(os.path.join(HERE, f"{name}.png"))


def specks(image, rng, count, colour, size):
    draw = ImageDraw.Draw(image)
    for _ in range(count):
        x, y = rng.randrange(128), rng.randrange(128)
        w = rng.randint(*size)
        draw.ellipse((x - w, y - w // 2, x + w, y + w // 2), fill=colour)


def moss_clumps(image, rng):
    specks(image, rng, 70, (70, 110, 40), (2, 6))
    specks(image, rng, 40, (40, 70, 30), (1, 4))
    specks(image, rng, 15, (95, 80, 50), (3, 7))
    image.paste(image.filter(ImageFilter.SMOOTH), (0, 0))


def mud_puddles(image, rng):
    specks(image, rng, 30, (60, 45, 28), (4, 10))
    specks(image, rng, 50, (110, 90, 60), (1, 3))
    image.paste(image.filter(ImageFilter.SMOOTH), (0, 0))


def bank_roots(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(14):
        x, y = rng.randrange(128), rng.randrange(40)
        for _ in range(6):
            nx, ny = x + rng.randint(-10, 10), y + rng.randint(4, 16)
            draw.line((x, y, nx, ny), fill=(70, 50, 30), width=2)
            x, y = nx, ny
    specks(image, rng, 20, (60, 90, 35), (3, 8))


def swamp_water(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(25):
        x, y = rng.randrange(128), rng.randrange(128)
        w = rng.randint(8, 22)
        draw.arc((x - w, y - 3, x + w, y + 3), 200, 340, fill=(80, 95, 55), width=1)
    specks(image, rng, 120, (95, 140, 45), (1, 2))
    specks(image, rng, 10, (50, 60, 35), (6, 14))


def bark_lines(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(30):
        x = rng.randrange(128)
        draw.line((x, 0, x + rng.randint(-3, 3), 127), fill=(45, 35, 25))
    specks(image, rng, 12, (65, 95, 40), (3, 7))


def slick_algae(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(40):
        x = rng.randrange(128)
        draw.line((x, 0, x + rng.randint(-3, 3), 127), fill=(rng.randint(34, 50), rng.randint(72, 92), rng.randint(28, 40)))
    specks(image, rng, 30, (24, 44, 22), (2, 5))
    image.paste(image.filter(ImageFilter.SMOOTH), (0, 0))

def heartwood_fibres(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(50):
        y = rng.randrange(128)
        draw.line((0, y, 127, y + rng.randint(-3, 3)), fill=(rng.randint(85, 105), rng.randint(55, 70), 35))
    specks(image, rng, 25, (70, 50, 30), (2, 6))
    specks(image, rng, 12, (80, 105, 45), (2, 5))


def cypress_needles(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(180):
        x, y = rng.randrange(128), rng.randrange(128)
        draw.line((x, y, x + rng.randint(-5, 5), y + rng.randint(2, 6)), fill=(40, 70, 30))
    specks(image, rng, 30, (110, 130, 70), (1, 3))


def moss_strands(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(60):
        x = rng.randrange(128)
        draw.line((x, 0, x + rng.randint(-4, 4), 127), fill=(rng.randint(120, 160), rng.randint(140, 170), rng.randint(100, 120)))


def reed_stalks(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(20):
        x = rng.randrange(128)
        draw.line((x, 0, x, 127), fill=(70, 100, 40), width=2)


MATERIALS = {
    "moss": ((75, 95, 45), 14, moss_clumps),
    "mud": ((85, 68, 45), 12, mud_puddles),
    "bank": ((95, 75, 50), 12, bank_roots),
    "grass": ((70, 100, 45), 14, moss_clumps),
    "water": ((55, 68, 42), 8, swamp_water),
    "bark": ((80, 65, 50), 12, bark_lines),
    "slick": ((38, 62, 30), 10, slick_algae),
    "heartwood": ((120, 82, 48), 12, heartwood_fibres),
    "cypress": ((55, 85, 40), 12, cypress_needles),
    "hanging_moss": ((130, 150, 110), 10, moss_strands),
    "reed": ((100, 125, 60), 10, reed_stalks),
}


def write_textures():
    for k, (name, (base, noise, extra)) in enumerate(MATERIALS.items()):
        texture(name, base, noise, 100 + k, extra)
    with open(os.path.join(HERE, f"{NAME}.mtl"), "w") as out:
        for name in MATERIALS:
            out.write(f"newmtl {name}\nKd 1.000000 1.000000 1.000000\nd 1.000000\nillum 1\nmap_Kd {name}.png\n\n")


def main():
    route()
    island_scenery()
    snags()
    banks()
    end_walls()
    water()
    MESH.write(os.path.join(HERE, f"{NAME}.obj"))
    write_textures()


if __name__ == "__main__":
    main()
