"""A little kit to model low-poly things in code and write them as glTF.

A model is authored in the space of the cell it stands in, in sixteenths of the cell: x and z
0..16, y up from the floor, its front at z = 0. It is a bag of flat triangles, each with a color
and a PART — how the game treats it:

    FIXED  the color as it is
    PAINT  the color of the thing until its cell is painted, then the paint (the upholstery of a
           sofa, a door) — as light or dark as the color is among the painted colors of the model
    GLOW   it shines when the lamp is on (a lampshade)
    GLASS  a pane: drawn with the glass of the windows
    FIRE   a flame: it is there, shining, only while the thing burns — put out, it is gone

A face may show a picture instead of a flat color: a tile of the block atlas (Mesh.picture) —
the canvas of a painting, the front of a door, the fire of a hearth. The color of such a face is
white, or what the face is when a GLOW picture is off.

The glTF holds one mesh of one primitive: POSITION, NORMAL (flat: a model is facets, not
smoothing), COLOR_0 — linear RGB with the part in alpha (1, 0.75, 0.5, 0.25, 0.1) — and TEXCOORD_0:
(0, 0) for a flat face, and for a picture the place in its tile (u to the right, v down, 0..1)
with the number of the tile added to u — 1 for the first of the list the tool is given
(Generated/ModelList.hpp has the same list). In the file the model stands as glTF asks: centered
on the vertical axis, its front toward +Z, a unit — a meter (a cell); the game turns it back into
the cell (x, z → 0.5 − x, 0.5 − z).
"""
import base64
import json
import math
import struct

FIXED, PAINT, GLOW, GLASS, FIRE = 1.0, 0.75, 0.5, 0.25, 0.1


def rgb(text):
    """sRGB "#rrggbb" → linear."""
    v = int(text.lstrip("#"), 16)
    return tuple(((v >> s & 255) / 255.0) ** 2.2 for s in (16, 8, 0))


def _sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def _cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def _dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def _normal(a, b, c):
    n = _cross(_sub(b, a), _sub(c, a))
    length = math.sqrt(_dot(n, n))
    return (n[0] / length, n[1] / length, n[2] / length) if length > 1e-12 else None


def _mapped(tri, f, flip=False):
    """A triangle with its points moved by f; flipped — seen from the other side (a mirror)."""
    a, b, c, color, part, tile, uvs = tri
    if flip:
        return (f(a), f(c), f(b), color, part, tile, None if uvs is None else (uvs[0], uvs[2], uvs[1]))
    return (f(a), f(b), f(c), color, part, tile, uvs)


class Mesh:
    def __init__(self):
        # (a, b, c, color, part, tile, uvs): counter-clockwise seen from outside; tile — the name
        # of the tile of the atlas the triangle shows, with the place of its corners in it, or None
        self.tris = []

    # ---- the base: triangles and faces

    def tri(self, a, b, c, color, part=FIXED, tile=None, uvs=None):
        if _normal(a, b, c) is not None:
            self.tris.append((tuple(a), tuple(b), tuple(c), color, part, tile, uvs))

    def picture(self, corners, tile, color=(1.0, 1.0, 1.0), part=FIXED, rect=(0.0, 0.0, 1.0, 1.0)):
        """A flat quad that shows a tile of the atlas. The corners as the picture is looked at:
        bottom left, bottom right, top right, top left. rect — the part of the tile shown: left,
        top, right, bottom, 0..1."""
        bl, br, tr, tl = corners
        u0, v0, u1, v1 = rect
        self.tri(bl, br, tr, color, part, tile, ((u0, v1), (u1, v1), (u1, v0)))
        self.tri(bl, tr, tl, color, part, tile, ((u0, v1), (u1, v0), (u0, v0)))
        return self

    def face(self, points, outward, color, part=FIXED):
        """A flat convex polygon whose visible side looks along `outward`."""
        n = None
        for i in range(1, len(points) - 1):
            n = _normal(points[0], points[i], points[i + 1])
            if n is not None:
                break
        if n is None:
            return
        pts = list(points) if _dot(n, outward) >= 0 else list(reversed(points))
        for i in range(1, len(pts) - 1):
            self.tri(pts[0], pts[i], pts[i + 1], color, part)

    def sheet(self, points, color, part=FIXED):
        """A polygon seen from both sides: a leaf, a flag."""
        for i in range(1, len(points) - 1):
            self.tri(points[0], points[i], points[i + 1], color, part)
            self.tri(points[0], points[i + 1], points[i], color, part)

    def add(self, other):
        self.tris.extend(other.tris)
        return self

    # ---- solids

    def box(self, x0, y0, z0, x1, y1, z1, color, part=FIXED, faces="xXyYzZ"):
        """faces — the sides that are drawn: a small letter looks down its axis (z — the front),
        a capital one up it. A side left out is for a picture to take."""
        p = lambda x, y, z: (x, y, z)
        if "X" in faces:
            self.face([p(x1, y0, z0), p(x1, y1, z0), p(x1, y1, z1), p(x1, y0, z1)], (1, 0, 0), color, part)
        if "x" in faces:
            self.face([p(x0, y0, z0), p(x0, y1, z0), p(x0, y1, z1), p(x0, y0, z1)], (-1, 0, 0), color, part)
        if "Y" in faces:
            self.face([p(x0, y1, z0), p(x1, y1, z0), p(x1, y1, z1), p(x0, y1, z1)], (0, 1, 0), color, part)
        if "y" in faces:
            self.face([p(x0, y0, z0), p(x1, y0, z0), p(x1, y0, z1), p(x0, y0, z1)], (0, -1, 0), color, part)
        if "Z" in faces:
            self.face([p(x0, y0, z1), p(x1, y0, z1), p(x1, y1, z1), p(x0, y1, z1)], (0, 0, 1), color, part)
        if "z" in faces:
            self.face([p(x0, y0, z0), p(x1, y0, z0), p(x1, y1, z0), p(x0, y1, z0)], (0, 0, -1), color, part)
        return self

    def loft(self, rings, color, part=FIXED, cap_start=True, cap_end=True):
        """Rings of the same number of points joined by quads. A ring goes around by the growing
        angle seen from above (from +X toward +Z) and the rings follow each other upward for the
        outside of a body; going down the inside of a ring wall turns the faces inward, as it
        should."""
        for k in range(len(rings) - 1):
            a, b = rings[k], rings[k + 1]
            n = len(a)
            for i in range(n):
                j = (i + 1) % n
                self.tri(a[j], a[i], b[i], color, part)
                self.tri(a[j], b[i], b[j], color, part)
        if cap_start:
            ring = rings[0]
            c = tuple(sum(p[i] for p in ring) / len(ring) for i in range(3))
            for i in range(len(ring)):
                self.tri(c, ring[i], ring[(i + 1) % len(ring)], color, part)
        if cap_end:
            ring = rings[-1]
            c = tuple(sum(p[i] for p in ring) / len(ring) for i in range(3))
            for i in range(len(ring)):
                self.tri(c, ring[(i + 1) % len(ring)], ring[i], color, part)
        return self

    def lathe(self, cx, cz, profile, sides, color, part=FIXED, sx=1.0, sz=1.0, turn=0.0, caps=True):
        """A body of revolution around a vertical axis: profile — (radius, y) from the bottom up."""
        rings = []
        for r, y in profile:
            rings.append([(cx + r * sx * math.cos(turn + 2 * math.pi * i / sides), y, cz + r * sz * math.sin(turn + 2 * math.pi * i / sides))
                          for i in range(sides)])
        return self.loft(rings, color, part, cap_start=caps, cap_end=caps)

    def prism(self, cx, cz, r, y0, y1, sides, color, part=FIXED, r1=None, sx=1.0, sz=1.0, turn=None):
        """A cylinder or a cone frustum of a few sides; four sides stand square to the axes."""
        if turn is None:
            turn = math.pi / 4 if sides == 4 else 0.0
        return self.lathe(cx, cz, [(r, y0), (r if r1 is None else r1, y1)], sides, color, part, sx, sz, turn)

    def ball(self, cx, cy, cz, r, color, part=FIXED, sides=6, rings=3, sy=1.0):
        profile = [(r * math.sin(math.pi * k / rings), cy - r * sy * math.cos(math.pi * k / rings)) for k in range(rings + 1)]
        return self.lathe(cx, cz, profile, sides, color, part, caps=False)

    def pillow(self, x0, y0, z0, x1, y1, z1, color, part=FIXED, puff=1.0):
        """A soft box: its top and bottom edges are drawn in."""
        ring = lambda inset, y: [(x1 - inset, y, z1 - inset), (x0 + inset, y, z1 - inset), (x0 + inset, y, z0 + inset), (x1 - inset, y, z0 + inset)]
        h = (y1 - y0) * 0.3
        return self.loft([ring(puff, y0), ring(0, y0 + h), ring(0, y1 - h), ring(puff, y1)], color, part)

    def extrude_z(self, poly, z0, z1, color, part=FIXED):
        """A convex polygon of (x, y) pulled along z."""
        cx = sum(p[0] for p in poly) / len(poly)
        cy = sum(p[1] for p in poly) / len(poly)
        self.face([(x, y, z0) for x, y in poly], (0, 0, -1), color, part)
        self.face([(x, y, z1) for x, y in poly], (0, 0, 1), color, part)
        for i in range(len(poly)):
            (xa, ya), (xb, yb) = poly[i], poly[(i + 1) % len(poly)]
            self.face([(xa, ya, z0), (xb, yb, z0), (xb, yb, z1), (xa, ya, z1)], ((xa + xb) / 2 - cx, (ya + yb) / 2 - cy, 0), color, part)
        return self

    def extrude_x(self, poly, x0, x1, color, part=FIXED):
        """A convex polygon of (z, y) pulled along x."""
        cz = sum(p[0] for p in poly) / len(poly)
        cy = sum(p[1] for p in poly) / len(poly)
        self.face([(x0, y, z) for z, y in poly], (-1, 0, 0), color, part)
        self.face([(x1, y, z) for z, y in poly], (1, 0, 0), color, part)
        for i in range(len(poly)):
            (za, ya), (zb, yb) = poly[i], poly[(i + 1) % len(poly)]
            self.face([(x0, ya, za), (x0, yb, zb), (x1, yb, zb), (x1, ya, za)], (0, (ya + yb) / 2 - cy, (za + zb) / 2 - cz), color, part)
        return self

    def rod(self, a, b, r, color, part=FIXED, sides=4):
        """A thin straight bar between two points."""
        axis = _sub(b, a)
        length = math.sqrt(_dot(axis, axis))
        if length < 1e-9:
            return self
        d = (axis[0] / length, axis[1] / length, axis[2] / length)
        helper = (0.0, 1.0, 0.0) if abs(d[1]) < 0.9 else (1.0, 0.0, 0.0)
        u = _cross(d, helper)
        ul = math.sqrt(_dot(u, u))
        u = (u[0] / ul, u[1] / ul, u[2] / ul)
        v = _cross(d, u)
        ring = lambda p: [tuple(p[i] + r * (math.cos(2 * math.pi * k / sides) * u[i] + math.sin(2 * math.pi * k / sides) * v[i]) for i in range(3))
                          for k in range(sides)]
        ra, rb = ring(a), ring(b)
        for k in range(sides):
            j = (k + 1) % sides
            quad = [ra[k], ra[j], rb[j], rb[k]]
            center = tuple(sum(p[i] for p in quad) / 4 for i in range(3))
            self.face(quad, _sub(center, _axis_point(a, d, center)), color, part)
        self.face(ra, tuple(-x for x in d), color, part)
        self.face(rb, d, color, part)
        return self

    # ---- whole-model transforms

    def moved(self, dx, dy, dz):
        f = lambda p: (p[0] + dx, p[1] + dy, p[2] + dz)
        m = Mesh()
        m.tris = [_mapped(t, f) for t in self.tris]
        return m

    def turned(self, degrees, cx=8.0, cz=8.0):
        """Turned around a vertical axis, counter-clockwise seen from above with z down the page."""
        ca, sa = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
        f = lambda p: (cx + (p[0] - cx) * ca - (p[2] - cz) * sa, p[1], cz + (p[0] - cx) * sa + (p[2] - cz) * ca)
        m = Mesh()
        m.tris = [_mapped(t, f) for t in self.tris]
        return m

    def tilted(self, degrees, about_y, about_z):
        """Tilted around a line along x: the top leans toward +z for a positive angle."""
        ca, sa = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
        f = lambda p: (p[0], about_y + (p[1] - about_y) * ca - (p[2] - about_z) * sa, about_z + (p[1] - about_y) * sa + (p[2] - about_z) * ca)
        m = Mesh()
        m.tris = [_mapped(t, f) for t in self.tris]
        return m

    def mirrored_x(self, about=8.0):
        f = lambda p: (2 * about - p[0], p[1], p[2])
        m = Mesh()
        m.tris = [_mapped(t, f, True) for t in self.tris]
        return m

    def mirrored_z(self, about=8.0):
        f = lambda p: (p[0], p[1], 2 * about - p[2])
        m = Mesh()
        m.tris = [_mapped(t, f, True) for t in self.tris]
        return m

    # ---- the file

    def painted(self):
        """Whether a face of the model takes the paint of its cell."""
        return any(t[4] == PAINT for t in self.tris)

    def gltf(self, name, pictures=()):
        """pictures — the tiles the faces may show, in the order of their numbers (from 1)."""
        positions, normals, colors, coords = [], [], [], []
        lo, hi = [1e9] * 3, [-1e9] * 3
        for a, b, c, color, part, tile, uvs in self.tris:
            # The cell (sixteenths, front at z = 0) → glTF (meters, centered, front toward +Z).
            pts = [((8.0 - p[0]) / 16.0, p[1] / 16.0, (8.0 - p[2]) / 16.0) for p in (a, b, c)]
            n = _normal(*pts)
            if n is None:
                continue
            for k, p in enumerate(pts):
                positions.append(p)
                normals.append(n)
                colors.append((color[0], color[1], color[2], part))
                if tile is None:
                    coords.append((0.0, 0.0))
                else:
                    # The number of the tile is the whole part of u: the place in the tile stays
                    # inside (0, 1).
                    u, v = uvs[k]
                    coords.append((pictures.index(tile) + 1 + min(max(u, 0.002), 0.998), min(max(v, 0.0), 1.0)))
                for i in range(3):
                    lo[i], hi[i] = min(lo[i], p[i]), max(hi[i], p[i])
        count = len(positions)
        blob = b"".join(struct.pack("<3f", *p) for p in positions)
        blob += b"".join(struct.pack("<3f", *n) for n in normals)
        blob += b"".join(struct.pack("<4f", *c) for c in colors)
        blob += b"".join(struct.pack("<2f", *t) for t in coords)
        index_type = 5123 if count <= 65535 else 5125
        indices = struct.pack("<%d%s" % (count, "H" if index_type == 5123 else "I"), *range(count))
        index_offset = len(blob)
        blob += indices
        while len(blob) % 4:
            blob += b"\0"
        return {
            "asset": {"version": "2.0", "generator": "Neverland Tools/make_models.py"},
            "scene": 0,
            "scenes": [{"nodes": [0]}],
            "nodes": [{"name": name, "mesh": 0}],
            "meshes": [{"name": name, "primitives": [{"attributes": {"POSITION": 0, "NORMAL": 1, "COLOR_0": 2, "TEXCOORD_0": 3},
                                                      "indices": 4, "mode": 4}]}],
            "accessors": [
                {"bufferView": 0, "componentType": 5126, "count": count, "type": "VEC3", "min": lo, "max": hi},
                {"bufferView": 1, "componentType": 5126, "count": count, "type": "VEC3"},
                {"bufferView": 2, "componentType": 5126, "count": count, "type": "VEC4"},
                {"bufferView": 3, "componentType": 5126, "count": count, "type": "VEC2"},
                {"bufferView": 4, "componentType": index_type, "count": count, "type": "SCALAR"},
            ],
            "bufferViews": [
                {"buffer": 0, "byteOffset": 0, "byteLength": count * 12, "target": 34962},
                {"buffer": 0, "byteOffset": count * 12, "byteLength": count * 12, "target": 34962},
                {"buffer": 0, "byteOffset": count * 24, "byteLength": count * 16, "target": 34962},
                {"buffer": 0, "byteOffset": count * 40, "byteLength": count * 8, "target": 34962},
                {"buffer": 0, "byteOffset": index_offset, "byteLength": len(indices), "target": 34963},
            ],
            "buffers": [{"byteLength": len(blob), "uri": "data:application/octet-stream;base64," + base64.b64encode(blob).decode("ascii")}],
        }


def _axis_point(a, d, p):
    """The point of the line through `a` along the unit `d` nearest to p."""
    t = _dot(_sub(p, a), d)
    return (a[0] + d[0] * t, a[1] + d[1] * t, a[2] + d[2] * t)


def write(path, mesh, name, pictures=()):
    with open(path, "w") as f:
        json.dump(mesh.gltf(name, pictures), f, separators=(",", ":"))
        f.write("\n")
