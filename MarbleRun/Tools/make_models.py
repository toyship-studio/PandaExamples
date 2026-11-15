"""Writes the models of the things on the track: Assets/Models/*.gltf.

    python3 -I Tools/make_models.py

A model names its materials, and the materials themselves are the .mat files next to it, made and
changed in the editor: a new model finds them by their names."""
import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from mesh import Mesh, rotated
from shapes import capsule, lathe, ring, rounded_box, slab, sphere

MODELS = pathlib.Path(__file__).parent.parent / "Assets" / "Models"


def gem():
    """A cut stone: eight facets around, a table on top, a point below."""
    mesh = Mesh()
    stone = mesh["gem"]

    def level(radius, height, turn=0.0):
        return [(radius * math.cos(math.radians(45 * i + turn)), height, radius * math.sin(math.radians(45 * i + turn)))
                for i in range(8)]

    table, crown, girdle = level(0.17, 0.30), level(0.30, 0.17, 22.5), level(0.34, 0.06)
    point = (0, -0.38, 0)
    stone.flat(*table, toward=(0, 1, 0))
    for i in range(8):
        j = (i + 1) % 8
        for corners in ((table[i], table[j], crown[i]), (crown[i], table[j], crown[j]), (crown[i], crown[j], girdle[j]),
                        (girdle[i], crown[i], girdle[j]), (girdle[i], girdle[j], point)):
            middle = [sum(axis) / 3 for axis in zip(*corners)]
            stone.flat(*corners, toward=middle)
    return mesh


def goal_ring():
    """A ring to roll through, with beads on it: its turning is seen by them."""
    mesh = ring("coral", 1.75, 0.2)
    for i in range(8):
        angle = math.radians(45 * i)
        mesh.add(sphere("gold", 0.3, 16), (1.75 * math.cos(angle), 1.75 * math.sin(angle), 0))
    return mesh


def pole():
    return lathe("white", [(0, 0), (0.34, 0), (0.34, 0.08), (0.12, 0.2), (0.06, 0.3), (0.06, 3.0), (0, 3.0)], 20).add(
        sphere("gold", 0.13, 16), (0, 3.06, 0))


def flag():
    """A cloth on the wind; it has two sides."""
    mesh = Mesh()
    for side in (1, -1):
        rows = []
        for i in range(13):
            x = i / 12
            bend, slope = 0.1 * math.sin(6.5 * x) * x, 0.65 * math.cos(6.5 * x) * x
            normal = rotated((0, 0, side), (0, -math.degrees(math.atan(slope)), 0))
            half = 0.36 * (1 - 0.75 * x)
            rows.append([((0.06 + 1.1 * x, y, bend + 0.004 * side), normal, (x, 0)) for y in (-half, half)])
        mesh["cloth"].grid(rows)
    return mesh


def spinner():
    """An arm with two ends on a hub: it turns around the vertical."""
    mesh = lathe("white", [(0, -0.5), (0.62, -0.5), (0.62, 0.24), (0.42, 0.42), (0, 0.42)], 28)
    mesh.add(capsule("coral", 0.26, 2.2), turn=(0, 0, 90))
    for side in (-1, 1):
        mesh.add(sphere("gold", 0.34, 20), (2.2 * side, 0, 0))
    return mesh


def bumper():
    outline = [(0, 0), (0.62, 0), (0.7, 0.06), (0.5, 0.18), (0.46, 0.55), (0.52, 0.66)]
    cap = [(0.52, 0.66), (0.74, 0.7), (0.78, 0.8), (0.7, 0.92), (0.45, 1.02), (0, 1.06)]
    return lathe("white", outline, 32).add(lathe("coral", cap, 32)).add(
        ring("glow", 0.5, 0.05), (0, 0.4, 0), turn=(90, 0, 0))


def chevron(width, depth, thickness):
    """An arrow head that points along -z."""
    half = width / 2
    return [(-half, depth / 2), (-half, depth / 2 + thickness), (0, -depth / 2 + thickness), (0, -depth / 2)], \
           [(0, -depth / 2), (0, -depth / 2 + thickness), (half, depth / 2 + thickness), (half, depth / 2)]


def boost_pad():
    mesh = rounded_box("ink", (2.6, 0.12, 3.2), 0.05)
    for step in range(3):
        for half in chevron(1.7, 0.6, 0.32):
            mesh.add(slab("glow", half, 0, 0.09), (0, 0, 0.85 - 0.85 * step))
    return mesh


def spring_pad():
    mesh = lathe("ink", [(0, -0.06), (1.2, -0.06), (1.25, 0), (1.2, 0.06), (0, 0.06)], 40)
    for radius in (0.95, 0.6, 0.25):
        mesh.add(ring("glow", radius, 0.05, sides=10), (0, 0.06, 0), turn=(90, 0, 0))
    return mesh


def platform():
    mesh = rounded_box("white", (4, 0.5, 4), 0.12)
    return mesh.add(rounded_box("teal", (3.3, 0.1, 3.3), 0.04), (0, 0.22, 0))


def falling_tile():
    mesh = rounded_box("white", (2.4, 0.4, 2.4), 0.1)
    return mesh.add(rounded_box("gold", (1.7, 0.1, 1.7), 0.04), (0, 0.17, 0))


def pin():
    outline = [(0, 0), (0.17, 0), (0.2, 0.05), (0.27, 0.3), (0.29, 0.5), (0.25, 0.78), (0.15, 1.02), (0.115, 1.15)]
    neck = [(0.115, 1.15), (0.115, 1.22)]
    head = [(0.115, 1.22), (0.15, 1.34), (0.165, 1.44), (0.14, 1.55), (0.08, 1.62), (0, 1.64)]
    return lathe("white", outline, 24).add(lathe("coral", neck, 24)).add(lathe("white", head, 24))


def pin_hull():
    """The pin as the physics has it: few points, for a hull is made of them."""
    return lathe("white", [(0, 0), (0.19, 0), (0.29, 0.5), (0.16, 1.05), (0.165, 1.45), (0.08, 1.62), (0, 1.62)], 10)


def cloud():
    mesh = Mesh()
    puffs = [(0, 0, 0, 3.0), (3.2, -0.5, 0.4, 2.3), (-3.1, -0.5, -0.3, 2.5), (1.4, 1.0, -1.0, 2.1), (-1.5, 0.8, 1.0, 2.2),
             (5.4, -1.1, 0.2, 1.4), (-5.4, -1.1, 0.3, 1.5), (0.3, -0.6, 2.2, 2.0), (-0.4, -0.6, -2.4, 1.9)]
    for x, y, z, radius in puffs:
        mesh.add(sphere("cloud", radius, 24, squash=0.8), (x, y, z))
    return mesh


for make in (gem, goal_ring, pole, flag, spinner, bumper, boost_pad, spring_pad, platform, falling_tile, pin, pin_hull, cloud):
    name = "".join(word.capitalize() for word in make.__name__.split("_"))
    mesh = make()
    mesh.write(MODELS / name)
    print("%-12s %5d triangles" % (name, sum(len(part.indices) // 3 for part in mesh.parts.values())))
