"""The shapes the parts of a track are put together from."""
import math

from mesh import Mesh, minus, plus, times, unit


def creased(outline, crease=35):
    """An outline of (x, y) as smooth runs of (point, normal): it breaks where it turns sharply."""
    sides = [unit(minus(b, a)) for a, b in zip(outline, outline[1:])]
    normals = [(side[1], -side[0]) for side in sides]
    runs, run = [], [(outline[0], normals[0])]
    for index in range(1, len(sides)):
        turn = math.degrees(math.acos(max(-1, min(1, sum(a * b for a, b in zip(sides[index - 1], sides[index]))))))
        if turn > crease:
            runs.append(run + [(outline[index], normals[index - 1])])
            run = [(outline[index], normals[index])]
        else:
            run.append((outline[index], unit(plus(normals[index - 1], normals[index]))))
    return runs + [run + [(outline[-1], normals[-1])]]


def lathe(material, outline, segments=32):
    """An outline of (radius, height), from below to above, turned around the vertical."""
    mesh = Mesh()
    for run in creased(outline):
        rows = []
        for (radius, height), (across, up) in run:
            row = []
            for step in range(segments + 1):
                angle = math.tau * step / segments
                x, z = math.cos(angle), math.sin(angle)
                row.append(((radius * x, height, radius * z), (across * x, up, across * z), (step / segments, height)))
            rows.append(row)
        mesh[material].grid(rows)
    return mesh


def sphere(material, radius=1, segments=24, squash=1):
    outline = [(radius * math.cos(math.radians(angle)), squash * radius * math.sin(math.radians(angle)))
               for angle in range(-90, 91, 180 // (segments // 2))]
    return lathe(material, outline, segments)


def capsule(material, radius, half, segments=20):
    """Upright: from -half to half between the middles of its round ends."""
    arc = [math.radians(angle) for angle in range(-90, 1, 15)]
    lower = [(radius * math.cos(angle), radius * math.sin(angle) - half) for angle in arc]
    return lathe(material, lower + [(x, -y) for x, y in reversed(lower)], segments)


def ring(material, radius, thickness, segments=48, sides=16, sweep=360):
    """A ring that stands upright and looks along z; a part of it when `sweep` is less than a turn."""
    mesh = Mesh()
    rows = []
    for step in range(segments + 1):
        angle = math.radians(sweep * step / segments)
        out = (math.cos(angle), math.sin(angle), 0)
        row = []
        for side in range(sides + 1):
            around = math.tau * side / sides
            normal = plus(times(out, math.cos(around)), (0, 0, math.sin(around)))
            row.append((plus(times(out, radius), times(normal, thickness)), normal, (step / segments, side / sides)))
        rows.append(row)
    mesh[material].grid(rows)
    return mesh


def rounded_box(material, size, radius, steps=4):
    """A box with soft edges, its middle at zero."""
    mesh = Mesh()
    half = [value / 2 for value in size]
    ticks = []
    for value in half:
        corner = [radius * step / steps for step in range(steps + 1)]
        ticks.append([-value + step for step in corner] + [value - step for step in reversed(corner)])
    for axis in range(3):
        u, v = (axis + 1) % 3, (axis + 2) % 3
        for side in (-1, 1):
            rows = []
            for first in ticks[u]:
                row = []
                for second in ticks[v]:
                    point = [0, 0, 0]
                    point[axis], point[u], point[v] = side * half[axis], first, second
                    core = [max(radius - h, min(h - radius, p)) for p, h in zip(point, half)]
                    normal = unit(minus(point, core))
                    row.append((plus(core, times(normal, radius)), normal, (first / size[u] + 0.5, second / size[v] + 0.5)))
                rows.append(row)
            mesh[material].grid(rows)
    return mesh


def slab(material, outline, bottom, top):
    """A flat figure of (x, z), its corners counterclockwise seen from above, given a height."""
    mesh = Mesh()
    part = mesh[material]
    part.flat(*[(x, top, z) for x, z in outline])
    for (ax, az), (bx, bz) in zip(outline, outline[1:] + outline[:1]):
        part.flat((ax, bottom, az), (bx, bottom, bz), (bx, top, bz), (ax, top, az))
    return mesh
