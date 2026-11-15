"""Shapes of neon: a glass tube bent along a line that lies in a plane.

The texture of a tube runs from its underside (v = 0) to its top (v = 1), where it is hottest: the
picture of a color is white there and takes the color on the way down (make_pictures.py)."""
import math

from mesh import Mesh, cross, dot, minus, plus, times, unit

UP = (0, 1, 0)


def bent(points, radius, closed=True, steps=4):
    """A line of (x, y, z) with its corners rounded, as glass is bent."""
    count = len(points)
    line = []
    for index, corner in enumerate(points):
        if not closed and index in (0, count - 1):
            line.append(corner)
            continue
        before, after = points[index - 1], points[(index + 1) % count]
        start = plus(corner, times(unit(minus(before, corner)), radius))
        end = plus(corner, times(unit(minus(after, corner)), radius))
        for step in range(steps + 1):
            share = step / steps
            line.append(tuple((1 - share) ** 2 * a + 2 * share * (1 - share) * b + share ** 2 * c
                              for a, b, c in zip(start, corner, end)))
    return line


def circle(radius, segments=28):
    return [(radius * math.cos(math.tau * i / segments), 0, radius * math.sin(math.tau * i / segments)) for i in range(segments)]


def tube(material, line, thickness, closed=True, top=UP, sides=8):
    """A tube along a line; `top` is the normal of the plane the line lies in. An open one has round ends."""
    mesh = Mesh()
    part = mesh[material]
    count = len(line)
    rows = []
    for index in range(count + 1 if closed else count):
        here = line[index % count]
        ahead = minus(line[(index + 1) % count], here) if closed or index < count - 1 else minus(here, line[index - 1])
        behind = minus(here, line[(index - 1) % count]) if closed or index > 0 else ahead
        ahead, behind = unit(ahead), unit(behind)
        along = unit(plus(ahead, behind))
        side = unit(cross(along, top))
        wider = 1 / max(0.5, dot(along, ahead))  # the cut of a corner is longer than that of a straight tube
        row = []
        for step in range(sides + 1):
            angle = math.tau * step / sides
            normal = plus(times(side, math.cos(angle)), times(top, math.sin(angle)))
            offset = plus(times(side, wider * thickness * math.cos(angle)), times(top, thickness * math.sin(angle)))
            row.append((plus(here, offset), normal, _heat(normal, top)))
        rows.append(row)
    part.grid(rows)
    if not closed:
        for end in (line[0], line[-1]):
            _ball(part, end, thickness, top, sides)
    return mesh


def _heat(normal, top):
    return (0.5, 0.5 + 0.5 * dot(normal, top))


def _ball(part, middle, thickness, top, sides):
    rows = []
    for ring in range(sides // 2 + 1):
        height = math.pi * (ring / (sides // 2) - 0.5)
        row = []
        for step in range(sides + 1):
            angle = math.tau * step / sides
            normal = (math.cos(height) * math.cos(angle), math.sin(height), math.cos(height) * math.sin(angle))
            row.append((plus(middle, times(normal, thickness)), normal, _heat(normal, top)))
        rows.append(row)
    part.grid(rows)
