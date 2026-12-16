# makes frosted_fork.obj, frosted_fork.mtl and its textures, in blender's axes
# (x across, y along the route, z up; written to the .obj as y up, -z along).
# run it from anywhere: python3 make_frosted_fork.py
import math
import os
import random

from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
NAME = "frosted_fork"

WATER_Z = -1.2   # the icy water, a pit
# where walls end: at the water, not under it. the sort list orders faces only by
# their middle along the route, so a wall going under could be drawn after the
# water in front of it and show through in teeth
FLOOR_BOTTOM = WATER_Z
GRID = 8 / 400       # the builder snaps every corner to multiples of 8 units, at 400 a metre
TEXTURE_METRES = 2.6  # a texture's size on a face, as the builder repeats it
BANK_INNER = 10.5
BANK_OUTER = 14.0
LEVEL_START = -4.0
START_Y = 2.0
START_PILLARS = (-1.0, 1.0)  # under the spawn and the second player, beside it
CAMP_BACK = 5.1   # where the start camp's ragged front meets its run: under a piece (1.28 m) past all of the front, so the builder cuts none of its faces
LEVEL_END = 246.0
LANE_INNER = 3.5   # the fork's channel is 7 m of water, too far to jump
LANE_OUTER = 8.5
LOW = 1.5          # the fork's floor
HIGH = 3.5         # the falls' top and the end shore
FORK_HIGH = 4.5    # the fork's lanes past their stairs, 3 m up: too high to jump
WORN = "worn"      # a strip's cap worn ragged by the water


# a strip's cap that's a step up from a lower floor, ending at its foot at that floor's height
class StepUpFrom:
    def __init__(self, height):
        self.height = height
WORN_DEPTH = 0.8   # how far past its end a worn cap reaches, at most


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
            out.write(f"# {NAME}, made by make_frosted_fork.py\nmtllib {NAME}.mtl\n")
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
def strip(sections, top="snow", side="ice", bottom=FLOOR_BOTTOM, obj="terrain", caps=(True, True), across=None):
    across = across or steps(0, 1, 3.0 / max(max(r - l for _, l, r, _ in sections), 0.1))
    ledge = caps[0].height if isinstance(caps[0], StepUpFrom) else None
    for k, ((y0, l0, r0, z0), (y1, l1, r1, z1)) in enumerate(zip(sections, sections[1:])):
        for u0, u1 in zip(across, across[1:]):
            a = (l0 + (r0 - l0) * u0, y0, z0)
            b = (l0 + (r0 - l0) * u1, y0, z0)
            c = (l1 + (r1 - l1) * u1, y1, z1)
            d = (l1 + (r1 - l1) * u0, y1, z1)
            quad(obj, top, a, b, c, d)
        # at a step up, the lower floor's sides end partway down the first sides' near edge
        at_ledge = lambda x: [(x, y0, ledge)] if k == 0 and ledge is not None else []
        MESH.face(obj, side, [(l1, y1, z1), (l1, y1, bottom), (l0, y0, bottom), *at_ledge(l0), (l0, y0, z0)])
        MESH.face(obj, side, [(r1, y1, z1), (r0, y0, z0), *at_ledge(r0), (r0, y0, bottom), (r1, y1, bottom)])
    for (y, l, r, z), (_, nl, nr, _), cap, outward in ((*sections[:2], caps[0], -1), (*sections[:-3:-1], caps[1], 1)):
        if cap == WORN:
            cap = worn_edge(y, l, r)
        if callable(cap):
            ragged_cap([l + (r - l) * u for u in across], y, z, outward, cap, top, side, bottom, obj)
        elif cap:
            ledge = cap.height if isinstance(cap, StepUpFrom) else None
            wall([l + (r - l) * u for u in across], y, z, bottom, outward, side, obj, ledge)


# an upright wall across the route at y, from z down to bottom, facing outward
# along it (-1 back, 1 on), with a corner at each of xs, and at each of them at
# the ledge's height too if a lower floor ends against it there, so whatever
# meets it meets it corner to corner. tiled for a wall too big for one image:
# its texture repeats across it
def wall(xs, y, z, bottom, outward, material, obj="terrain", ledge=None, tiled=False):
    heights = [z, ledge, bottom] if ledge is not None else [z, bottom]
    for high, low in zip(heights, heights[1:]):
        for x0, x1 in zip(xs, xs[1:]):
            if outward < 0:
                quad(obj, material, (x0, y, high), (x0, y, low), (x1, y, low), (x1, y, high), tiled)
            else:
                quad(obj, material, (x1, y, high), (x1, y, low), (x0, y, low), (x0, y, high), tiled)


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


# a round floe or iceberg: a ring of upright sides round a flat top
def floe(cx, cy, radius, z, top="ice", side="ice", bottom=FLOOR_BOTTOM, sides=10, wobble=0.06, seed=0):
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
        # the sort list orders faces by their middle along the route, so a far
        # wall ties with the top in front of it and can be drawn over it; the
        # camera, always behind, never sees a far wall, so there's none
        faces_away = x1 < x0
        if not faces_away:
            quad("terrain", side, (x0, y0, z), (x0, y0, bottom), (x1, y1, bottom), (x1, y1, z))
    return ring


def pine(x, y, z, height, seed):
    rng = random.Random(seed)
    sides = 4
    trunk = 0.25
    for k in range(sides):
        a0, a1 = 2 * math.pi * k / sides, 2 * math.pi * (k + 1) / sides
        p0 = (x + trunk * math.cos(a0), y + trunk * math.sin(a0))
        p1 = (x + trunk * math.cos(a1), y + trunk * math.sin(a1))
        quad("scenery", "bark", (p0[0], p0[1], z + 1.0), (p0[0], p0[1], z), (p1[0], p1[1], z), (p1[0], p1[1], z + 1.0))
    base = z + 0.8
    tiers = 2
    for tier in range(tiers):
        bottom = base + (height - 1.0) * tier / tiers * 0.7
        top = bottom + (height - 0.8) / tiers * 1.4
        radius = (1.6 - 0.5 * tier) * height / 5 * rng.uniform(0.9, 1.1)
        material = "pine"
        for k in range(6):
            a0, a1 = 2 * math.pi * k / 6, 2 * math.pi * (k + 1) / 6
            p0 = (x + radius * math.cos(a0), y + radius * math.sin(a0), bottom)
            p1 = (x + radius * math.cos(a1), y + radius * math.sin(a1), bottom)
            MESH.face("scenery", material, [p1, (x, y, top), p0])


# a boulder at height z: sunk into the floor there, or, off the floor's edge,
# standing in the water
def boulder(x, y, z, size, seed):
    bottom = max(z - 1.5, WATER_Z) if is_on_a_floor(x, y, z) else WATER_Z
    floe(x, y, size, z + size * 0.7, top="snow", side="rock", bottom=bottom, sides=7, wobble=0.25, seed=seed)


def is_on_a_floor(x, y, z):
    point = (x, y, z)
    return any(abs(top[0][2] - z) < 1e-6 and inside_or_on(point, *top)
               for top in terrain_triangles() if area_from_above(top) > 1e-9)


def wave(y, seed, amount=0.6):
    return amount * (math.sin(y * 0.21 + seed) * 0.6 + math.sin(y * 0.073 + seed * 2.3) * 0.4)


BANK_SEEDS = {-1: 1.0, 1: 4.0}
BANK_STEP = 2.0


# where a bank's icy face meets the water, on the left (-1) or the right (1)
def bank_foot(sign, y):
    return sign * (BANK_INNER + wave(y, BANK_SEEDS[sign]))


# the snowbanks either side: an upright icy face over the water, snow on top
# rising away from it, and pines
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
            quad("terrain", "cliff", *face)
            for t in tops:
                quad("terrain", "snow", *t)
        for j in range(1, len(ys) - 1, 2):
            rng = random.Random(j * 31 + int(seed))
            into = rng.uniform(1.4, 2.8)
            half = (BANK_OUTER - abs(inner[j])) / 2
            ground = rise[j] + (2.2 * into / half if into <= half else 2.2 + 0.6 * (into - half) / half)
            if rng.random() < 0.5:
                pine(inner[j] + sign * into, ys[j], ground - 0.2, rng.uniform(4.0, 6.5), j * 13 + int(seed))


# the walls closing the start and the end, from bank to bank: far wider than the cliff's image
def end_walls():
    for y, outward in ((LEVEL_START, 1), (LEVEL_END, -1)):
        xs = [-BANK_OUTER, bank_foot(-1, y), bank_foot(1, y), BANK_OUTER]
        wall(xs, y, 7.0, FLOOR_BOTTOM, outward, "cliff", tiled=True)


# the water from bank to bank, its edges on the banks' feet: none hidden under
# them, where it could be drawn over a cliff's face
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


# where the start camp's front is along the route, at x across: worn ragged,
# a jump from the pillars in the middle and further back towards the sides
def camp_front_y(x):
    return 4.35 + 0.3 * math.sin(1.4 * x + 0.6) + 0.18 * math.sin(3.1 * x + 2.0) + 0.2 * (x / 6) ** 2


# the route, start to end
def route():
    # the start: a snowy pillar for each player (the second starts 2 m right
    # of the first), then a jump to the camp, narrowing to the frozen lake
    for k, x in enumerate(START_PILLARS):
        floe(x, START_Y, 0.8, 0.0, top="snow", seed=60 + k)
    camp_front = lambda x: CAMP_BACK - camp_front_y(x)
    run(CAMP_BACK, 16, lambda y: -lerp(6, 3.5, (y - 12) / 4), lambda y: lerp(6, 3.5, (y - 12) / 4), 0.0, caps=(camp_front, WORN))

    # the frozen lake: floes 2 m apart at most
    for k, (x, y) in enumerate(((-1.0, 19.2), (1.0, 23.2), (-1.0, 27.2), (1.0, 31.2))):
        floe(x, y, 1.4, -0.2, seed=10 + k)
    # the shore, drifting left and ramping up onto a ridge
    centre = lambda y: lerp(0, -2, (y - 36) / 14)
    height = lambda y: lerp(0, LOW, (y - 46) / 8)
    run(34.5, 64, lambda y: centre(y) - 4, lambda y: centre(y) + 4, height, caps=(WORN, WORN))
    # the inlet, open water, then the checkpoint plateau, widening to the fork
    run(84, 100, lambda y: -lerp(4.5, LANE_OUTER, (y - 90) / 8), lambda y: lerp(4.5, LANE_OUTER, (y - 90) / 8), LOW,
        caps=(WORN, False), across=meeting_lanes(100))
    fork()
    # the rejoined plateau
    run(176, 190, -LANE_OUTER, LANE_OUTER, LOW, caps=(False, True), across=meeting_lanes(176))
    # up the frozen falls in two steps
    run(190, 196, -4.5, 4.5, 2.5, caps=(True, False))
    run(196, 204, -4.5, 4.5, HIGH, caps=(StepUpFrom(2.5), WORN))
    # icebergs over the falls' pool
    for k, (x, y, z) in enumerate(((-1.2, 206.6, 3.2), (1.2, 210.4, 3.0), (-1.0, 214.2, 3.4), (1.2, 218.0, 3.2))):
        floe(x, y, 1.3, z, seed=30 + k, wobble=0.08)
    # the end shore
    run(221, LEVEL_END, -5.5, 5.5, HIGH, caps=(WORN, False))


# each lane's gaps, where the other lane's switches fill in boxes (see objects.json)
GAP_ONE = (114.0, 119.2)     # water, bridged by iron boxes
STAIRS = 138.0               # the lane steps up 3 m here: a jump from a crate against it
GAP_THREE = (160.0, 165.2)   # water, iron boxes stepping down to the far shore


LANE_ACROSS = (0.0, 0.5, 1.0)  # where a lane's corners lie across it, from its left to its right


# where a plateau's corners lie across it at y, where it meets both lanes corner
# to corner: each lane's corners, and the middle of the channel between them
def corners_meeting_lanes(y):
    xs = []
    for l, r in ((-LANE_OUTER, -LANE_INNER), (LANE_INNER, LANE_OUTER)):
        l, r = ragged(l, y), ragged(r, y)
        xs += [l + (r - l) * u for u in LANE_ACROSS]
    channel_middle = (xs[2] + xs[3]) / 2
    xs.insert(3, channel_middle)
    return xs


# those corners as how far across the plateau each is, for its strip
def meeting_lanes(y):
    left, right = ragged(-LANE_OUTER, y), ragged(LANE_OUTER, y)
    return [(x - left) / (right - left) for x in corners_meeting_lanes(y)]


def lane(sign):
    edge = lambda inner, outer: (sign * inner, sign * outer) if sign > 0 else (sign * outer, sign * inner)
    l, r = edge(LANE_INNER, LANE_OUTER)
    run(100, GAP_ONE[0] - WORN_DEPTH, l, r, LOW, caps=(False, WORN), across=LANE_ACROSS)
    run(GAP_ONE[1] + WORN_DEPTH, STAIRS, l, r, LOW, caps=(WORN, False), across=LANE_ACROSS)
    # the step up: the lower floor ends against the higher one's wall
    run(STAIRS, STAIRS + 2, l, r, FORK_HIGH, caps=(StepUpFrom(LOW), False), across=LANE_ACROSS)
    run(STAIRS + 2, GAP_THREE[0] - WORN_DEPTH, l, r, FORK_HIGH, caps=(False, WORN), across=LANE_ACROSS)
    run(GAP_THREE[1] + WORN_DEPTH, 176, l, r, LOW, caps=(WORN, False), across=LANE_ACROSS)


def fork():
    lane(-1)
    lane(1)
    # the plateaus' faces over the channel's ends
    for y, outward in ((100, 1), (176, -1)):
        wall(corners_meeting_lanes(y)[2:5], y, LOW, FLOOR_BOTTOM, outward, "ice")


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


def snow_sparkle(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(90):
        x, y = rng.randrange(128), rng.randrange(128)
        draw.point((x, y), fill=(255, 255, 255))
    for _ in range(25):
        x, y = rng.randrange(128), rng.randrange(128)
        draw.ellipse((x - 6, y - 3, x + 6, y + 3), fill=(205, 220, 240))
    image.paste(image.filter(ImageFilter.SMOOTH), (0, 0))


def ice_cracks(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(9):
        x, y = rng.randrange(128), rng.randrange(128)
        for _ in range(5):
            nx, ny = x + rng.randint(-22, 22), y + rng.randint(-22, 22)
            draw.line((x, y, nx, ny), fill=(235, 250, 255), width=1)
            x, y = nx, ny
    for _ in range(6):
        x, y = rng.randrange(128), rng.randrange(128)
        draw.ellipse((x - 10, y - 5, x + 10, y + 5), fill=(150, 205, 230))


def water_ripples(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(30):
        x, y = rng.randrange(128), rng.randrange(128)
        w = rng.randint(8, 22)
        draw.arc((x - w, y - 3, x + w, y + 3), 200, 340, fill=(120, 185, 215), width=1)
    for _ in range(6):
        x, y = rng.randrange(128), rng.randrange(128)
        w = rng.randint(4, 9)
        draw.ellipse((x - w, y - w // 2, x + w, y + w // 2), fill=(215, 235, 245))


def cliff_layers(image, rng):
    draw = ImageDraw.Draw(image)
    y = 0
    while y < 128:
        h = rng.randint(6, 16)
        shade = rng.randint(-18, 18)
        draw.rectangle((0, y, 127, y + 1), fill=(150 + shade, 185 + shade, 215 + shade))
        y += h
    for _ in range(40):
        x, y = rng.randrange(128), rng.randrange(128)
        draw.line((x, y, x, y + rng.randint(4, 14)), fill=(225, 240, 250))


def rock_snow(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(14):
        x, y = rng.randrange(128), rng.randrange(128)
        draw.ellipse((x - 9, y - 5, x + 9, y + 5), fill=(225, 232, 240))
    for _ in range(10):
        x, y = rng.randrange(128), rng.randrange(128)
        draw.line((x, y, x + rng.randint(-15, 15), y + rng.randint(-15, 15)), fill=(70, 74, 82), width=2)


def pine_needles(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(160):
        x, y = rng.randrange(128), rng.randrange(128)
        draw.line((x, y, x + rng.randint(-5, 5), y + rng.randint(2, 6)), fill=(20, 70, 45))
    for _ in range(30):
        x, y = rng.randrange(128), rng.randrange(128)
        draw.ellipse((x - 5, y - 2, x + 5, y + 2), fill=(235, 242, 250))


def bark_lines(image, rng):
    draw = ImageDraw.Draw(image)
    for _ in range(30):
        x = rng.randrange(128)
        draw.line((x, 0, x + rng.randint(-3, 3), 127), fill=(55, 35, 25))


MATERIALS = {
    "snow": ((232, 240, 250), 10, snow_sparkle),
    "ice": ((170, 220, 240), 8, ice_cracks),
    "water": ((40, 95, 140), 10, water_ripples),
    "cliff": ((175, 205, 230), 10, cliff_layers),
    "rock": ((115, 120, 132), 14, rock_snow),
    "pine": ((35, 95, 60), 12, pine_needles),
    "bark": ((95, 65, 45), 12, bark_lines),
}


def write_textures():
    for k, (name, (base, noise, extra)) in enumerate(MATERIALS.items()):
        texture(name, base, noise, 100 + k, extra)
    with open(os.path.join(HERE, f"{NAME}.mtl"), "w") as out:
        for name in MATERIALS:
            out.write(f"newmtl {name}\nKd 1.000000 1.000000 1.000000\nd 1.000000\nillum 1\nmap_Kd {name}.png\n\n")


def main():
    route()
    for k, (x, y) in enumerate(((-6.5, 44), (5.0, 58), (-6.8, 90), (6.8, 92), (-6.0, 186), (6.0, 188), (-4.0, 236), (4.2, 230))):
        boulder(x, y, LOW if 84 <= y <= 190 else (HIGH if y > 200 else 0.0), 0.9, 70 + k)
    banks()
    end_walls()
    water()
    MESH.write(os.path.join(HERE, f"{NAME}.obj"))
    write_textures()


if __name__ == "__main__":
    main()
