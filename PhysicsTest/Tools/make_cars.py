#!/usr/bin/env python3
"""The models of the vehicle track: the bodies of the two cars and the wheel they share.

    python3 -I Tools/make_cars.py

writes Assets/Models/roadster.gltf, pickup.gltf and wheel.gltf: low poly, a material per kind of
surface (paint, glass, trim, lights, rubber, rim). The editor makes a .mat of every material when
it takes the files, and gives a model its id: once it has (the project was opened with the new
files), the tool also shows the models in `Assets/Vehicle.world` — a child of the car per
primitive, under "Body" and under the "Tire" of every wheel. Run it again after the shapes
change; a model whose materials changed is dressed anew.

A body is drawn in the space of the chassis entity, in meters: the middle of the collider box at
the origin, the front toward -Z, up +Y. What the physics fixes and the shapes have to fit: the
collider is 1.4 x 0.4 x 3.4, the axles are at z = +-1.3, a wheel of radius 0.35 stands at
x = +-0.85, 0.25 under the middle, and travels 0.2 down and 0.18 up. So a body is a narrow tub
between the wheels, and what covers a wheel is a fender high enough for the wheel at the top of
its travel.
"""
import base64
import json
import math
import os
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
MODELS = os.path.join(HERE, "..", "Assets", "Models")

AXLE_Z = 1.3
WHEEL_X = 0.85
WHEEL_Y = -0.25
WHEEL_RADIUS = 0.35

# name: base color, metallic, roughness, emissive color, emissive strength
MATERIALS = {
    "paint_red": ((0.74, 0.06, 0.05), 0.35, 0.34, None, 0.0),
    "paint_blue": ((0.06, 0.22, 0.66), 0.35, 0.34, None, 0.0),
    "glass": ((0.04, 0.07, 0.10), 0.0, 0.06, None, 0.0),
    "trim": ((0.035, 0.035, 0.04), 0.0, 0.72, None, 0.0),
    "rubber": ((0.02, 0.02, 0.022), 0.0, 0.92, None, 0.0),
    "rim": ((0.78, 0.79, 0.81), 1.0, 0.28, None, 0.0),
    "rim_dark": ((0.10, 0.10, 0.11), 0.85, 0.5, None, 0.0),
    "headlight": ((1.0, 0.96, 0.84), 0.0, 0.2, (1.0, 0.93, 0.76), 3.0),
    "taillight": ((0.55, 0.02, 0.02), 0.0, 0.3, (1.0, 0.06, 0.04), 2.5),
}


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def unit(v):
    length = math.sqrt(dot(v, v))
    return (v[0] / length, v[1] / length, v[2] / length) if length > 1e-9 else None


def middle(points):
    n = float(len(points))
    return (sum(p[0] for p in points) / n, sum(p[1] for p in points) / n, sum(p[2] for p in points) / n)


class Model:
    """Triangles by material. A face is given with a point that lies behind it — inside the solid
    it is a side of — and is wound to look away from that point, so no shape has to mind its winding."""

    def __init__(self):
        self.parts = {}

    def tri(self, material, a, b, c, normals=None):
        n = unit(cross(sub(b, a), sub(c, a)))
        if n is None:
            return
        self.parts.setdefault(material, []).append(((a, b, c), normals or (n, n, n)))

    def face(self, material, points, inside, normals=None):
        """A convex polygon that looks away from `inside`. `normals` — one per point, for a round surface."""
        n = unit(cross(sub(points[1], points[0]), sub(points[2], points[0])))
        if n is None and len(points) > 3:
            n = unit(cross(sub(points[2], points[0]), sub(points[3], points[0])))
        if n is None:
            return
        if dot(n, sub(middle(points), inside)) < 0:
            points = list(reversed(points))
            normals = list(reversed(normals)) if normals else None
        for i in range(1, len(points) - 1):
            self.tri(material, points[0], points[i], points[i + 1],
                     (normals[0], normals[i], normals[i + 1]) if normals else None)

    def box(self, material, lo, hi):
        x0, y0, z0 = lo
        x1, y1, z1 = hi
        inside = ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2)
        corners = lambda xs, ys, zs: [(x, y, z) for x, y, z in zip(xs, ys, zs)]
        self.face(material, corners((x0, x0, x0, x0), (y0, y1, y1, y0), (z0, z0, z1, z1)), inside)
        self.face(material, corners((x1, x1, x1, x1), (y0, y1, y1, y0), (z0, z0, z1, z1)), inside)
        self.face(material, corners((x0, x1, x1, x0), (y0, y0, y0, y0), (z0, z0, z1, z1)), inside)
        self.face(material, corners((x0, x1, x1, x0), (y1, y1, y1, y1), (z0, z0, z1, z1)), inside)
        self.face(material, corners((x0, x1, x1, x0), (y0, y0, y1, y1), (z0, z0, z0, z0)), inside)
        self.face(material, corners((x0, x1, x1, x0), (y0, y0, y1, y1), (z1, z1, z1, z1)), inside)

    def both_sides(self, material, lo, hi):
        """A box and its mirror across the middle of the car."""
        self.box(material, lo, hi)
        self.box(material, (-hi[0], lo[1], lo[2]), (-lo[0], hi[1], hi[2]))


# ------------------------------------------------------------------------------------ the tub

# A cross-section of a body: the right half from the floor up, mirrored to the left.
#   floor (half width, height) - sill - belt - shoulder - top edge - the middle of the top.
BANDS = ["sill", "door", "shoulder", "window", "roof", "roof", "window", "shoulder", "door", "sill", "floor"]


def ring(z, floor_w, floor_y, body_w, sill_y, belt_y, shoulder_w, top_w, top_y, crown=0.015):
    right = [(floor_w, floor_y, z), (body_w, sill_y, z), (body_w, belt_y, z), (shoulder_w, belt_y + 0.03, z), (top_w, top_y, z)]
    left = [(-x, y, z) for x, y, _ in reversed(right)]
    return right + [(0.0, top_y + crown, z)] + left


def loft(model, rings, looks):
    """The skin between the rings. `looks` — per segment: band -> material."""
    for index in range(len(rings) - 1):
        a, b = rings[index], rings[index + 1]
        inside = middle(a + b)
        for edge in range(len(a)):
            nxt = (edge + 1) % len(a)
            model.face(looks[index][BANDS[edge]], [a[edge], a[nxt], b[nxt], b[edge]], inside)
    # The two ends.
    model.face(looks[0]["door"], rings[0], middle(rings[1]))
    model.face(looks[-1]["door"], rings[-1], middle(rings[-2]))


def look(paint, **other):
    result = {"sill": "trim", "door": paint, "shoulder": paint, "window": paint, "roof": paint, "floor": "trim"}
    result.update(other)
    return result


def fender(model, paint, side, z_axle, inner=0.55, outer=0.60, x_in=0.58, x_out=1.0, start=14.0, end=166.0, steps=9):
    """What covers a wheel: an arch around the axle, from the tub out past the tire. Round along
    the arch, so the light runs over it."""
    xa, xb = sorted((side * x_in, side * x_out))

    def at(radius, degrees, x):
        a = math.radians(degrees)
        return (x, WHEEL_Y + radius * math.sin(a), z_axle + radius * math.cos(a))

    def away(degrees):
        a = math.radians(degrees)
        return (0.0, math.sin(a), math.cos(a))

    def toward(degrees):
        a = math.radians(degrees)
        return (0.0, -math.sin(a), -math.cos(a))

    for i in range(steps):
        a0 = start + (end - start) * i / steps
        a1 = start + (end - start) * (i + 1) / steps
        mid = middle([at((inner + outer) / 2, (a0 + a1) / 2, xa), at((inner + outer) / 2, (a0 + a1) / 2, xb)])
        model.face(paint, [at(outer, a0, xa), at(outer, a0, xb), at(outer, a1, xb), at(outer, a1, xa)], mid,
                   [away(a0), away(a0), away(a1), away(a1)])
        model.face("trim", [at(inner, a0, xa), at(inner, a0, xb), at(inner, a1, xb), at(inner, a1, xa)], mid,
                   [toward(a0), toward(a0), toward(a1), toward(a1)])
        for x in (xa, xb):
            model.face(paint, [at(inner, a0, x), at(outer, a0, x), at(outer, a1, x), at(inner, a1, x)], mid)
    for degrees, toward_end in ((start, start + 1.0), (end, end - 1.0)):
        mid = middle([at((inner + outer) / 2, toward_end, xa), at((inner + outer) / 2, toward_end, xb)])
        model.face(paint, [at(inner, degrees, xa), at(inner, degrees, xb), at(outer, degrees, xb), at(outer, degrees, xa)], mid)


def fenders(model, paint, **shape):
    for side in (-1.0, 1.0):
        for z in (-AXLE_Z, AXLE_Z):
            fender(model, paint, side, z, **shape)


# ------------------------------------------------------------------------------------ the cars

def roadster():
    """A low coupe: a long hood, the cabin set back, a short tail with a wing."""
    paint = "paint_red"
    model = Model()
    low = (0.54, -0.24, 0.66, -0.16)  # the floor and the sill of the middle of the car
    rings = [
        ring(-1.76, 0.40, -0.10, 0.52, -0.04, 0.10, 0.50, 0.38, 0.16),
        ring(-1.62, 0.50, -0.22, 0.62, -0.14, 0.16, 0.60, 0.46, 0.24),
        ring(-1.10, *low, 0.22, 0.63, 0.50, 0.31, 0.02),
        ring(-0.50, *low, 0.26, 0.63, 0.52, 0.36, 0.02),
        ring(0.04, *low, 0.26, 0.63, 0.45, 0.80, 0.02),
        ring(0.76, *low, 0.26, 0.63, 0.45, 0.81, 0.02),
        ring(1.28, *low, 0.28, 0.63, 0.52, 0.42, 0.02),
        ring(1.66, 0.50, -0.20, 0.62, -0.12, 0.26, 0.60, 0.50, 0.37),
        ring(1.76, 0.42, -0.08, 0.54, -0.02, 0.18, 0.52, 0.42, 0.27),
    ]
    looks = [
        look(paint, sill=paint), look(paint), look(paint),
        look(paint, roof="glass"),     # the windshield
        look(paint, window="glass"),   # the windows of the doors
        look(paint, roof="glass"),     # the rear window
        look(paint), look(paint, sill=paint),
    ]
    loft(model, rings, looks)
    fenders(model, paint, start=22.0, end=160.0)
    model.box("trim", (-0.62, -0.17, -1.88), (0.62, -0.05, -1.74))       # the front bumper
    model.box("trim", (-0.60, -0.13, 1.74), (0.60, -0.02, 1.85))         # the rear one
    model.box("trim", (-0.20, -0.01, -1.785), (0.20, 0.09, -1.75))       # the grille
    model.both_sides("headlight", (0.25, 0.02, -1.79), (0.46, 0.115, -1.75))
    model.both_sides("taillight", (0.24, 0.07, 1.75), (0.48, 0.16, 1.79))
    model.both_sides("trim", (0.58, 0.30, -0.44), (0.75, 0.38, -0.35))    # the mirrors, on the doors
    model.both_sides(paint, (0.40, 0.36, 1.50), (0.44, 0.50, 1.60))       # the wing on its two feet
    model.box(paint, (-0.60, 0.50, 1.44), (0.60, 0.53, 1.70))
    return model


def pickup():
    """A small truck: a tall cab over the front axle and an open bed behind it."""
    paint = "paint_blue"
    model = Model()
    low = (0.54, -0.24, 0.66, -0.16)
    rings = [
        ring(-1.74, 0.46, -0.14, 0.60, -0.06, 0.16, 0.58, 0.48, 0.24),
        ring(-1.60, *low, 0.26, 0.64, 0.54, 0.36, 0.02),
        ring(-0.90, *low, 0.30, 0.64, 0.56, 0.42, 0.02),
        ring(-0.52, *low, 0.30, 0.64, 0.50, 0.92, 0.02),
        ring(0.28, *low, 0.30, 0.64, 0.50, 0.92, 0.02),
        ring(0.34, *low, 0.30, 0.64, 0.52, 0.86, 0.0),   # the back of the cab, with its window
        ring(0.36, *low, 0.30, 0.64, 0.56, 0.44, 0.0),
        ring(0.38, *low, 0.09, 0.64, 0.62, 0.12, 0.0),   # the floor of the bed
        ring(1.62, *low, 0.09, 0.64, 0.62, 0.12, 0.0),
        ring(1.74, 0.50, -0.18, 0.64, -0.10, 0.09, 0.62, 0.60, 0.12, 0.0),
    ]
    looks = [
        look(paint, sill=paint), look(paint),
        look(paint, roof="glass"),
        look(paint, window="glass"),
        look(paint),
        look(paint, roof="glass"),
        look(paint),
        look(paint, roof="trim"),
        look(paint, roof="trim", sill=paint),
    ]
    loft(model, rings, looks)
    fenders(model, paint, start=22.0, end=158.0, steps=3, inner=0.57, outer=0.63)  # flat-sided arches
    # The sides of the bed and its gate.
    model.both_sides(paint, (0.59, 0.11, 0.38), (0.66, 0.46, 1.70))
    model.box(paint, (-0.66, 0.11, 1.66), (0.66, 0.46, 1.74))
    model.box("trim", (-0.66, 0.46, 0.36), (0.66, 0.50, 0.44))            # the rail behind the cab
    model.box("trim", (-0.68, -0.20, -1.90), (0.68, -0.04, -1.72))        # the bumpers
    model.box("trim", (-0.68, -0.20, 1.72), (0.68, -0.06, 1.88))
    model.box("trim", (-0.30, 0.00, -1.765), (0.30, 0.14, -1.73))         # the grille
    model.both_sides("headlight", (0.34, 0.02, -1.775), (0.54, 0.15, -1.73))
    model.both_sides("taillight", (0.52, 0.16, 1.73), (0.64, 0.40, 1.765))
    model.both_sides("trim", (0.56, 0.48, -0.86), (0.78, 0.58, -0.77))    # the mirrors, on the pillars
    # The lights on the roof.
    model.box("trim", (-0.42, 0.94, -0.40), (0.42, 0.97, -0.32))
    for x in (-0.33, -0.11, 0.11, 0.33):
        model.box("headlight", (x - 0.08, 0.97, -0.42), (x + 0.08, 1.05, -0.33))
    return model


def wheel(sides=24, spokes=5):
    """A wheel around the X axis, the same from both sides: every wheel of a car is this one."""
    model = Model()

    def around(x, radius, turn):
        return (x, radius * math.sin(turn), radius * math.cos(turn))

    # The tire: its section from one bead over the tread to the other; round along the rim.
    section = [(-0.10, 0.205), (-0.12, 0.27), (-0.12, 0.315), (-0.085, 0.35), (0.085, 0.35), (0.12, 0.315), (0.12, 0.27), (0.10, 0.205)]
    for step in range(sides):
        t0 = 2 * math.pi * step / sides
        t1 = 2 * math.pi * (step + 1) / sides
        for (x0, r0), (x1, r1) in zip(section, section[1:]):
            inside = around((x0 + x1) / 2 * 0.2, 0.28, (t0 + t1) / 2)
            slope = unit((r1 - r0, -(x1 - x0), 0.0)) or (0.0, 1.0, 0.0)  # across the band: (along x, along the radius)
            if slope[1] < 0 or (abs(slope[1]) < 1e-6 and slope[0] * x0 < 0):
                slope = (-slope[0], -slope[1], 0.0)
            normal = lambda turn: (slope[0], slope[1] * math.sin(turn), slope[1] * math.cos(turn))
            model.face("rubber", [around(x0, r0, t0), around(x1, r1, t0), around(x1, r1, t1), around(x0, r0, t1)], inside,
                       [normal(t0), normal(t0), normal(t1), normal(t1)])
        # The barrel and the disc of the rim, on both sides.
        for side in (-1.0, 1.0):
            x = 0.082 * side
            model.face("rim_dark", [around(x, 0.0, t0), around(x, 0.205, t0), around(x, 0.205, t1)], (0.0, 0.0, 0.0))
            model.face("rim", [around(x, 0.205, t0), around(0.10 * side, 0.205, t0), around(0.10 * side, 0.205, t1), around(x, 0.205, t1)],
                       around(x, 0.30, (t0 + t1) / 2))
    # The spokes and the cap, on both sides.
    for side in (-1.0, 1.0):
        x0, x1 = sorted((0.082 * side, 0.108 * side))
        for spoke in range(spokes):
            turn = 2 * math.pi * spoke / spokes
            along = (0.0, math.sin(turn), math.cos(turn))
            across = (0.0, math.cos(turn), -math.sin(turn))

            def corner(x, radius, half):
                return (x, along[1] * radius + across[1] * half, along[2] * radius + across[2] * half)

            points = [corner(x, radius, half) for x in (x0, x1) for radius, half in ((0.04, 0.034), (0.20, 0.022), (0.20, -0.022), (0.04, -0.034))]
            inside = middle(points)
            near, far = points[:4], points[4:]
            model.face("rim", near, inside)
            model.face("rim", far, inside)
            for i in range(4):
                j = (i + 1) % 4
                model.face("rim", [near[i], near[j], far[j], far[i]], inside)
        cap_x0, cap_x1 = sorted((0.082 * side, 0.122 * side))
        for step in range(12):
            t0 = 2 * math.pi * step / 12
            t1 = 2 * math.pi * (step + 1) / 12
            inside = ((cap_x0 + cap_x1) / 2, 0.0, 0.0)
            outer_x = 0.122 * side
            model.face("rim", [around(cap_x0, 0.062, t0), around(cap_x1, 0.062, t0), around(cap_x1, 0.062, t1), around(cap_x0, 0.062, t1)], inside)
            model.face("rim", [around(outer_x, 0.0, t0), around(outer_x, 0.062, t0), around(outer_x, 0.062, t1)], inside)
    return model


# ------------------------------------------------------------------------------------ glTF

def gltf(model, name):
    blob = b""
    views, accessors, primitives, materials = [], [], [], []

    def view(data, target):
        nonlocal blob
        while len(blob) % 4:
            blob += b"\0"
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(data), "target": target})
        blob += data
        return len(views) - 1

    for material in sorted(model.parts):
        positions, normals = [], []
        for points, face_normals in model.parts[material]:
            positions.extend(points)
            normals.extend(unit(n) for n in face_normals)
        count = len(positions)
        lo = [min(p[i] for p in positions) for i in range(3)]
        hi = [max(p[i] for p in positions) for i in range(3)]
        base = len(accessors)
        accessors.append({"bufferView": view(b"".join(struct.pack("<3f", *p) for p in positions), 34962),
                          "componentType": 5126, "count": count, "type": "VEC3", "min": lo, "max": hi})
        accessors.append({"bufferView": view(b"".join(struct.pack("<3f", *n) for n in normals), 34962),
                          "componentType": 5126, "count": count, "type": "VEC3"})
        accessors.append({"bufferView": view(struct.pack("<%df" % (count * 2), *([0.0] * (count * 2))), 34962),
                          "componentType": 5126, "count": count, "type": "VEC2"})
        accessors.append({"bufferView": view(struct.pack("<%dH" % count, *range(count)), 34963),
                          "componentType": 5123, "count": count, "type": "SCALAR"})
        color, metallic, roughness, emissive, strength = MATERIALS[material]
        entry = {"name": material, "pbrMetallicRoughness": {"baseColorFactor": [color[0], color[1], color[2], 1.0],
                                                            "metallicFactor": metallic, "roughnessFactor": roughness}}
        if emissive:
            entry["emissiveFactor"] = list(emissive)
            entry["extensions"] = {"KHR_materials_emissive_strength": {"emissiveStrength": strength}}
        materials.append(entry)
        primitives.append({"attributes": {"POSITION": base, "NORMAL": base + 1, "TEXCOORD_0": base + 2},
                           "indices": base + 3, "material": len(materials) - 1, "mode": 4})
    while len(blob) % 4:
        blob += b"\0"
    return {
        "asset": {"version": "2.0", "generator": "PhysicsTest Tools/make_cars.py"},
        "extensionsUsed": ["KHR_materials_emissive_strength"],
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"name": name, "mesh": 0}],
        "meshes": [{"name": name, "primitives": primitives}],
        "materials": materials,
        "accessors": accessors,
        "bufferViews": views,
        "buffers": [{"byteLength": len(blob), "uri": "data:application/octet-stream;base64," + base64.b64encode(blob).decode("ascii")}],
    }


# ------------------------------------------------------------------------------------ the world

WORLD = os.path.join(HERE, "..", "Assets", "Vehicle.world")
CARS = {"Joint Car": "roadster", "Raycast Car": "pickup"}  # the entity of a chassis: the model of its body


class Raw(float):
    """A number of the world file with the text it was written with."""

    def __new__(cls, text):
        self = super().__new__(cls, text)
        self.text = text
        return self


def dump(value, depth=0):
    """JSON as the editor lays it out."""
    pad = "    " * depth
    if isinstance(value, dict):
        if not value:
            return "{}"
        return "{\n" + ",\n".join("%s    %s: %s" % (pad, json.dumps(k), dump(v, depth + 1)) for k, v in value.items()) + "\n" + pad + "}"
    if isinstance(value, list):
        if not value:
            return "[]"
        return "[\n" + ",\n".join("%s    %s" % (pad, dump(v, depth + 1)) for v in value) + "\n" + pad + "]"
    if isinstance(value, Raw):
        return value.text
    if isinstance(value, bool):
        return "true" if value else "false"
    if isinstance(value, float):
        return repr(value)
    return json.dumps(value, ensure_ascii=False)


def dress_cars():
    """Shows the models in the world: under a chassis the entity "Body", under a wheel the entity
    "Tire", each with a child per primitive of its model. What stood there before goes."""
    sidecars = {}
    for name in ("roadster", "pickup", "wheel"):
        path = os.path.join(MODELS, name + ".gltf.pmeta")
        if not os.path.isfile(path):
            print("The models are new to the editor: open the project once, then run the tool again for the world.")
            return
        with open(path) as f:
            sidecars[name] = json.load(f)
    with open(WORLD, encoding="utf-8") as f:
        text = f.read()
    world = json.loads(text, parse_float=Raw)
    entities = world["entities"]
    by_id = {entity["id"]: entity for entity in entities}
    taken = set(by_id)
    gone = set()

    def tag(entity):
        return entity["tagComponent"]["tag"]

    def drop(entity):
        gone.add(entity["id"])
        for child in entity["relationshipComponent"]["children"]:
            drop(by_id[child])

    def new_id(seed):
        number = 0
        for ch in seed:
            number = (number * 1000003 + ord(ch)) & 0xFFFFFFFF
        while number == 0 or number in taken:
            number = (number * 1664525 + 1013904223) & 0xFFFFFFFF
        taken.add(number)
        return number

    def bare(identifier, name, parent):
        return {
            "id": identifier,
            "relationshipComponent": {"parent": parent, "children": []},
            "tagComponent": {"tag": name},
            "transformComponent": {
                "position": {"x": 0.0, "y": 0.0, "z": 0.0},
                "rotation": {"x": 0.0, "y": 0.0, "z": 0.0, "w": 1.0},
                "scale": {"x": 1.0, "y": 1.0, "z": 1.0},
            },
        }

    added = []

    def show(holder, model, seed):
        """The primitives of the model as children of the holder."""
        sidecar = sidecars[model]
        materials = sidecar["meta"]["materials"]
        for primitive in sidecar["meta"]["primitiveMaterials"]:
            name = materials[primitive["materialIndex"]]["name"]
            child = bare(new_id("%s/%s" % (seed, name)), name, holder["id"])
            child["importedSubmeshComponent"] = {"importedMesh": sidecar["id"], "overrideMaterial": 0,
                                                 "submeshIndex": primitive["submeshIndex"], "primitiveIndex": primitive["primitiveIndex"]}
            child["scriptListComponent"] = {"scripts": []}
            holder["relationshipComponent"]["children"].append(child["id"])
            added.append(child)

    def holder_of(parent, name, seed):
        """The entity `name` under the parent, emptied; made when it is not there."""
        for child_id in list(parent["relationshipComponent"]["children"]):
            child = by_id[child_id]
            if tag(child) == name and child_id not in gone:
                for grandchild in child["relationshipComponent"]["children"]:
                    drop(by_id[grandchild])
                child["relationshipComponent"]["children"] = []
                child.pop("primitiveMeshComponent", None)
                rest = bare(child["id"], name, parent["id"])
                child["transformComponent"] = rest["transformComponent"]
                return child
        holder = bare(new_id(seed), name, parent["id"])
        holder["scriptListComponent"] = {"scripts": []}
        parent["relationshipComponent"]["children"].append(holder["id"])
        added.append(holder)
        return holder

    for car in entities:
        model = CARS.get(tag(car))
        if model is None or car["relationshipComponent"]["parent"] != 0:
            continue
        for child_id in list(car["relationshipComponent"]["children"]):
            child = by_id[child_id]
            if tag(child) == "Cabin":  # the box that stood for it
                drop(child)
            elif tag(child).startswith("Wheel"):
                show(holder_of(child, "Tire", "%s/%s/tire" % (tag(car), tag(child))), "wheel", "%s/%s" % (tag(car), tag(child)))
        show(holder_of(car, "Body", tag(car) + "/body"), model, tag(car))
        car["relationshipComponent"]["children"] = [c for c in car["relationshipComponent"]["children"] if c not in gone]
    world["entities"] = [entity for entity in entities if entity["id"] not in gone] + added
    with open(WORLD, "w", encoding="utf-8") as f:
        f.write(dump(world) + text[len(text.rstrip()):])
    print("Assets/Vehicle.world: %d entities of the models, %d taken away" % (len(added), len(gone)))


def main():
    os.makedirs(MODELS, exist_ok=True)
    for name, model in (("roadster", roadster()), ("pickup", pickup()), ("wheel", wheel())):
        path = os.path.join(MODELS, name + ".gltf")
        with open(path, "w") as f:
            json.dump(gltf(model, name), f, separators=(",", ":"))
            f.write("\n")
        triangles = sum(len(part) for part in model.parts.values())
        print("%s: %d triangles, materials %s" % (os.path.relpath(path, os.path.join(HERE, "..")), triangles, ", ".join(sorted(model.parts))))
    dress_cars()


if __name__ == "__main__":
    main()
