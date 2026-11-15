"""Writes the shapes of the game: Assets/{Arena,Ship,Swarm,Shots,Sign}/*.gltf.

    python3 -I Tools/make_shapes.py

A shape names its materials, and the materials are the .mat files next to it, made and changed in
the editor: a new shape finds them by their names. Everything lies on the floor, its nose to -z."""
import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from letters import word
from mesh import Mesh
from tubes import bent, circle, tube

ASSETS = pathlib.Path(__file__).parent.parent / "Assets"
THICK, THIN = 0.075, 0.045

# The arena, in meters: Scripts/NeonSwarm/src/game/Arena.zig has the same numbers.
WIDTH, DEPTH = 44, 28


def flat(*points, y=0.0):
    return [(x, y, z) for x, z in points]


def outline(material, *points, thickness=THICK, bend=0.1, y=0.0, closed=True):
    return tube(material, bent(flat(*points, y=y), bend, closed), thickness, closed)


# ---------------------------------------------------------------- the ship and what it shoots

def ship():
    """A claw with two prongs, a spark of a cockpit in it."""
    hull = outline("hull", (0, -0.85), (0.3, -0.15), (0.72, 0.5), (0.26, 0.32), (0, 0.55), (-0.26, 0.32), (-0.72, 0.5), (-0.3, -0.15))
    return hull.add(outline("cockpit", (0, -0.3), (0.12, 0.12), (-0.12, 0.12), thickness=THIN, bend=0.04, y=0.05))


def shot():
    return tube("shot", flat((0, -0.32), (0, 0.32)), 0.07, closed=False)


def shard():
    """What is left of an enemy: a small stone to pick up."""
    return outline("shard", (0, -0.24), (0.16, 0), (0, 0.24), (-0.16, 0), thickness=THIN, bend=0.03)


# ---------------------------------------------------------------- the swarm

def drifter():
    """A pinwheel of four blades."""
    mesh = Mesh()
    for blade in range(4):
        mesh.add(outline("drifter", (0.04, 0), (0.66, 0), (0.42, 0.42), thickness=0.06, bend=0.05), turn=(0, 90 * blade, 0))
    return mesh


def hunter():
    """A diamond with a smaller one in it."""
    return outline("hunter", (0, -0.78), (0.52, 0), (0, 0.78), (-0.52, 0)).add(
        outline("hunter", (0, -0.36), (0.22, 0), (0, 0.36), (-0.22, 0), thickness=THIN, bend=0.04, y=0.06))


def dodger():
    """A square turned in a square."""
    square = [(0.6, 0.6), (-0.6, 0.6), (-0.6, -0.6), (0.6, -0.6)]
    return outline("dodger", *square).add(
        outline("dodger", (0.42, 0), (0, 0.42), (-0.42, 0), (0, -0.42), thickness=THIN, bend=0.04, y=0.05))


def splitter(size=1.0):
    """A box with crossed bars: it breaks into three small ones."""
    half = 0.62 * size
    thickness = THICK * (0.6 + 0.4 * size)
    mesh = outline("splitter", (half, half), (-half, half), (-half, -half), (half, -half), thickness=thickness, bend=0.14 * size)
    for side in (-1, 1):
        mesh.add(tube("splitter", flat((-half * 0.8, -half * 0.8 * side), (half * 0.8, half * 0.8 * side)), thickness * 0.6, closed=False))
    return mesh


def dasher():
    """An arrow: it aims, and flies where it aimed."""
    return outline("dasher", (0, -0.9), (0.55, 0.5), (0, 0.2), (-0.55, 0.5), bend=0.08).add(
        tube("dasher", flat((0, -0.5), (0, 0.0), y=0.05), THIN, closed=False))


def well():
    """A mouth of two rings with teeth between them."""
    mesh = tube("well", circle(0.95, 30), 0.09).add(tube("well", circle(0.42, 20), 0.06))
    for tooth in range(6):
        angle = math.tau * tooth / 6
        mesh.add(tube("well", flat(*[(r * math.cos(angle + turn), r * math.sin(angle + turn)) for r, turn in
                                     ((0.42, 0.0), (0.68, 0.16), (0.95, 0.5))]), THIN, closed=False))
    return mesh


# ---------------------------------------------------------------- the arena and the sign over it

def frame():
    """The border: two lines around the floor."""
    mesh = Mesh()
    for out, thickness in ((0.25, 0.13), (0.95, 0.06)):
        x, z = WIDTH / 2 + out, DEPTH / 2 + out
        corner = [(x, z), (-x, z), (-x, -z), (x, -z)]
        mesh.add(tube("frame", bent(flat(*corner), 1.6 + out, steps=10), thickness))
    return mesh


def floor(cell=0.25, margin=1.0):
    """A sheet fine enough to be bent by the shader: its texture coordinates are meters."""
    mesh = Mesh()
    across, along = round((WIDTH + 2 * margin) / cell), round((DEPTH + 2 * margin) / cell)
    mesh["floor"].grid([
        [((x * cell - WIDTH / 2 - margin, 0, z * cell - DEPTH / 2 - margin), (0, 1, 0),
          (x * cell - WIDTH / 2 - margin, z * cell - DEPTH / 2 - margin)) for x in range(across + 1)]
        for z in range(along + 1)])
    return mesh


def sign(material, text, thickness=0.07):
    """A word of tubes that stands and is looked at from +z."""
    mesh = Mesh()
    for points, closed in word(text):
        mesh.add(tube(material, bent(points, 0.24, closed), thickness, closed, top=(0, 0, 1)))
    return mesh


SHAPES = {
    "Ship/ship": ship, "Shots/shot": shot, "Shots/shard": shard,
    "Swarm/drifter": drifter, "Swarm/hunter": hunter, "Swarm/dodger": dodger, "Swarm/splitter": splitter,
    "Swarm/splinter": lambda: splitter(0.5), "Swarm/dasher": dasher, "Swarm/well": well,
    "Arena/frame": frame, "Arena/floor": floor,
    "Sign/neon": lambda: sign("sign-neon", "NEON"), "Sign/swarm": lambda: sign("sign-swarm", "SWARM"),
}

if __name__ == "__main__":
    for path, make in SHAPES.items():
        mesh = make()
        mesh.write(ASSETS / path)
        print("%-16s %6d triangles" % (path, sum(len(part.indices) for part in mesh.parts.values()) // 3))
