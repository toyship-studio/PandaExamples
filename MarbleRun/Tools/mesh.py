"""A mesh in the making: triangles gathered by material, and the glTF file it is written to."""
import json
import math
import pathlib
import struct


class Part:
    """The triangles of one material."""

    def __init__(self):
        self.positions, self.normals, self.uvs, self.indices = [], [], [], []

    def point(self, position, normal, uv=(0, 0)):
        self.positions.append(position)
        self.normals.append(normal)
        self.uvs.append(uv)
        return len(self.positions) - 1

    def grid(self, rows):
        """A surface over rows of (position, normal, uv): its front is where the normals look."""
        start = len(self.positions)
        columns = len(rows[0])
        for row in rows:
            for position, normal, uv in row:
                self.point(position, normal, uv)
        for r in range(len(rows) - 1):
            for c in range(columns - 1):
                a = start + r * columns + c
                self._quad(a, a + 1, a + columns + 1, a + columns)

    def _quad(self, a, b, c, d):
        for one, two, three in ((a, b, c), (a, c, d)):
            p, q, r = (self.positions[index] for index in (one, two, three))
            face = cross(minus(q, p), minus(r, p))
            if length(face) < 1e-9:
                continue  # the pole of a sphere: two corners are one
            front = dot(face, self.normals[one]) + dot(face, self.normals[two]) + dot(face, self.normals[three])
            self.indices += [one, two, three] if front > 0 else [one, three, two]

    def flat(self, *corners, toward=None):
        """A flat face with edges of its own: its corners in their order around it, seen
        counterclockwise from its front — or in any, when `toward` says where the front looks."""
        normal = unit(sum_of(cross(minus(b, corners[0]), minus(c, corners[0])) for b, c in zip(corners[1:], corners[2:])))
        if toward and dot(normal, toward) < 0:
            normal, corners = times(normal, -1), corners[::-1]
        first = [self.point(corner, normal) for corner in corners]
        for index in range(1, len(first) - 1):
            self.indices += [first[0], first[index], first[index + 1]]


class Mesh:
    def __init__(self):
        self.parts = {}

    def __getitem__(self, material):
        return self.parts.setdefault(material, Part())

    def add(self, other, move=(0, 0, 0), turn=(0, 0, 0), scale=1):
        """Another mesh put into this one: scaled, turned around x, y and z (degrees), moved."""
        for material, part in other.parts.items():
            own = self[material]
            start = len(own.positions)
            own.positions += [plus(rotated([scale * value for value in point], turn), move) for point in part.positions]
            own.normals += [rotated(normal, turn) for normal in part.normals]
            own.uvs += part.uvs
            own.indices += [start + index for index in part.indices]
        return self

    def write(self, file):
        """<file>.gltf and <file>.bin: one mesh, a primitive for a material."""
        file = pathlib.Path(file)
        file.parent.mkdir(parents=True, exist_ok=True)
        data, views, accessors, primitives, materials = bytearray(), [], [], [], []

        def stored(values, kind, code, component, target, limits=False):
            flat = [number for value in values for number in value] if kind != "SCALAR" else list(values)
            view = {"buffer": 0, "byteOffset": len(data), "byteLength": len(flat) * 4, "target": target}
            views.append(view)
            data.extend(struct.pack("<%d%s" % (len(flat), code), *flat))
            accessor = {"bufferView": len(views) - 1, "componentType": component, "count": len(values), "type": kind}
            if limits:
                accessor["min"] = [min(value[axis] for value in values) for axis in range(3)]
                accessor["max"] = [max(value[axis] for value in values) for axis in range(3)]
            accessors.append(accessor)
            return len(accessors) - 1

        for material, part in self.parts.items():
            materials.append({"name": material})
            primitives.append({
                "attributes": {
                    "POSITION": stored(part.positions, "VEC3", "f", 5126, 34962, limits=True),
                    "NORMAL": stored(part.normals, "VEC3", "f", 5126, 34962),
                    "TEXCOORD_0": stored(part.uvs, "VEC2", "f", 5126, 34962),
                },
                "indices": stored(part.indices, "SCALAR", "I", 5125, 34963),
                "material": len(materials) - 1,
            })
        file.with_suffix(".bin").write_bytes(data)
        file.with_suffix(".gltf").write_text(json.dumps({
            "asset": {"version": "2.0"},
            "scene": 0,
            "scenes": [{"nodes": [0]}],
            "nodes": [{"name": file.name, "mesh": 0}],
            "meshes": [{"name": file.name, "primitives": primitives}],
            "materials": materials,
            "accessors": accessors,
            "bufferViews": views,
            "buffers": [{"uri": file.name + ".bin", "byteLength": len(data)}],
        }, indent=1) + "\n")


def plus(a, b):
    return tuple(x + y for x, y in zip(a, b))


def sum_of(vectors):
    return tuple(map(sum, zip(*vectors)))


def minus(a, b):
    return tuple(x - y for x, y in zip(a, b))


def times(a, k):
    return tuple(x * k for x in a)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def length(a):
    return math.sqrt(dot(a, a))


def unit(a):
    size = length(a)
    return times(a, 1 / size) if size else a


def rotated(point, degrees):
    x, y, z = point
    for axis, angle in enumerate(degrees):
        c, s = math.cos(math.radians(angle)), math.sin(math.radians(angle))
        if axis == 0:
            y, z = c * y - s * z, s * y + c * z
        elif axis == 1:
            x, z = c * x + s * z, -s * x + c * z
        else:
            x, y = c * x - s * y, s * x + c * y
    return (x, y, z)
