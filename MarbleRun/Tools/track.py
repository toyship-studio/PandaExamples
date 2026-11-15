"""The pen that draws a track. It walks through the air, and a floor is laid where it went:

    pen = Pen(width=6)
    pen.go(12)                          # straight ahead
    pen.go(20, turn=90, bank=15)        # to the left along an arc, leaning into it
    pen.go(16, rise=-4, curl=0.8)       # down, the floor bending into a chute
    pen.jump(5, rise=-1)                # no floor here

Whatever changes along a piece — the height, the width, the bend — eases from what it was, so the
pieces meet without a kink and a marble rolls over the joint as over a floor.
"""
import math
from dataclasses import dataclass

from mesh import Mesh, cross, plus, times
from shapes import lathe

STEP = 0.5       # metres between two cross-sections
COLUMNS = 12     # quads across the floor
THICKNESS = 0.5  # of the floor
CURB = 0.3       # the width of the curb along each side
TILES = 3.0      # metres of the floor a repeat of its picture covers


@dataclass
class Section:
    """The track cut across: where its middle is, where it goes and what it is like there."""
    position: tuple
    heading: float  # degrees: 0 looks along -z, 90 to the left of it
    slope: float    # metres up for a metre ahead
    along: float    # metres from the start
    width: float
    curl: float     # 0 a flat floor, 1 half a pipe
    bank: float     # degrees it leans to the left
    curb: float     # the height of the curb

    def frame(self):
        """The directions of the section: to the right, up, ahead."""
        heading, bank = math.radians(self.heading), math.radians(self.bank)
        flat = 1 / math.hypot(1, self.slope)
        ahead = (-math.sin(heading) * flat, self.slope * flat, -math.cos(heading) * flat)
        right = (math.cos(heading), 0, -math.sin(heading))
        up = cross(right, ahead)
        return (plus(times(right, math.cos(bank)), times(up, math.sin(bank))),
                plus(times(up, math.cos(bank)), times(right, -math.sin(bank))), ahead)

    def surface(self, side, lift=0):
        """A point over the floor `side` metres to the right of its middle, and the normal there."""
        right, up, _ = self.frame()
        angle = side * math.pi * self.curl / self.width
        if abs(angle) < 1e-6:
            x, y = side, 0
        else:
            radius = side / angle
            x, y = radius * math.sin(angle), radius * (1 - math.cos(angle))
        normal = plus(times(right, -math.sin(angle)), times(up, math.cos(angle)))
        point = plus(self.position, plus(times(right, x), times(up, y)))
        return plus(point, times(normal, lift)), normal

    def edge(self, side):
        """The end of the floor at one side (-1, 1): its corner, the way out of it and up."""
        point, normal = self.surface(side * self.width / 2)
        ahead = self.frame()[2]
        return point, times(cross(normal, ahead), -side), normal


class Pen:
    def __init__(self, width=6, curb=0.65, heading=0):
        self.end = Section((0, 0, 0), heading, 0, 0, width, 0, 0, curb)
        self.pieces = []  # (sections, has a floor)

    def go(self, metres, turn=0, rise=0, floor=True, **becomes):
        """`becomes`: width, curl, bank, curb at the end of the piece."""
        start = self.end
        count = max(2, round(metres / STEP))
        sections = [start]
        x, y, z = start.position
        for step in range(1, count + 1):
            share = step / count
            eased = share * share * (3 - 2 * share)
            middle = math.radians(start.heading + turn * (step - 0.5) / count)
            x -= math.sin(middle) * metres / count
            z -= math.cos(middle) * metres / count
            section = Section((x, y + rise * eased, z), start.heading + turn * share,
                              rise * 6 * share * (1 - share) / metres, start.along + metres * share,
                              start.width, start.curl, start.bank, start.curb)
            for name, value in becomes.items():
                setattr(section, name, getattr(start, name) + (value - getattr(start, name)) * eased)
            sections.append(section)
        self.end = sections[-1]
        self.pieces.append((sections, floor))
        return self

    def jump(self, metres, turn=0, rise=0, **becomes):
        return self.go(metres, turn, rise, floor=False, **becomes)

    def at(self, share):
        """A section of the last piece: 0 its start, 1 its end."""
        sections = self.pieces[-1][0]
        return sections[round(share * (len(sections) - 1))]

    def path(self, every=4.0):
        """Points along the whole track, for what follows it."""
        sections = [section for piece, _ in self.pieces for section in piece[1:]]
        points = [self.pieces[0][0][0]]
        for section in sections:
            if section.along - points[-1].along >= every or section is sections[-1]:
                points.append(section)
        return points

    def runs(self):
        """The stretches of floor between the jumps."""
        runs, run = [], []
        for sections, floor in self.pieces:
            if floor:
                run += sections[1:] if run else sections
            elif run:
                runs.append(run)
                run = []
        return runs + [run] if run else runs


def build(pen, pillars=16, depth=70):
    """The mesh of a track: its floor, its rim (the curbs and the sides), what is under it."""
    mesh = Mesh()
    for run in pen.runs():
        mesh["floor"].grid([_floor(section) for section in run])
        mesh["under"].grid([_under(section) for section in run])
        for side in (-1, 1):
            mesh["rim"].grid([_curb(section, side) for section in run])
        _close(mesh["rim"], run[0], -1)
        _close(mesh["rim"], run[-1], 1)
    for section in _standing(pen, pillars):
        mesh.add(_pillar(min(2.2, section.width / 2), depth), plus(section.position, (0, -THICKNESS, 0)))
    return mesh


def _across(section):
    return [section.width * (column / COLUMNS - 0.5) for column in range(COLUMNS + 1)]


def _floor(section):
    return [section.surface(side) + ((side / TILES, section.along / TILES),) for side in _across(section)]


def _under(section):
    row = []
    for side in _across(section):
        point, normal = section.surface(side, -THICKNESS)
        row.append((point, times(normal, -1), (side / TILES, section.along / TILES)))
    # As far as the outer faces of the curbs.
    for side, index in ((-1, 0), (1, -1)):
        point, normal, uv = row[index]
        row[index] = (plus(point, times(section.edge(side)[1], CURB)), normal, uv)
    return row


def _curb_outline(height):
    """A curb cut across, from the floor over its top and down its outer face: (out, up), normal."""
    outer = CURB / 2
    inner = min(outer, height)
    outline = [((0, 0), (-1, 0))]
    for degrees in range(180, 89, -15):
        x, y = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
        outline.append(((inner + inner * x, height - inner + inner * y), (x, y)))
    for degrees in range(90, -1, -15):
        x, y = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))
        outline.append(((CURB - outer + outer * x, height - outer + outer * y), (x, y)))
    return outline + [((CURB, -THICKNESS), (1, 0))]


def _curb(section, side):
    corner, out, up = section.edge(side)
    row = []
    for index, ((x, y), (a, b)) in enumerate(_curb_outline(section.curb)):
        point = plus(corner, plus(times(out, x), times(up, y)))
        row.append((point, plus(times(out, a), times(up, b)), (section.along / TILES, index / 16)))
    return row


def _close(part, section, way):
    """The face at the end of a run: it looks ahead (1) or back (-1)."""
    ahead = times(section.frame()[2], way)
    top = [section.surface(side)[0] for side in _across(section)]
    bottom = [section.surface(side, -THICKNESS)[0] for side in _across(section)]
    for index in range(COLUMNS):
        part.flat(top[index], top[index + 1], bottom[index + 1], bottom[index], toward=ahead)
    for side in (-1, 1):
        corner, out, up = section.edge(side)
        outline = [plus(corner, plus(times(out, x), times(up, y))) for (x, y), _ in _curb_outline(section.curb)]
        part.flat(plus(corner, times(up, -THICKNESS)), *outline, toward=ahead)


def _standing(pen, every):
    """Where a pillar stands: every so often, and never through a floor below."""
    floors = [section for run in pen.runs() for section in run]
    chosen = []
    for section in floors:
        if section.curl > 0.05 or section.width < 2 or (chosen and section.along - chosen[-1].along < every):
            continue
        x, y, z = section.position
        if any(other.position[1] < y - 1.5 and math.hypot(other.position[0] - x, other.position[2] - z) < other.width / 2 + 2
               for other in floors):
            continue
        chosen.append(section)
    return chosen


def _pillar(top, depth):
    foot = 0.45 * top
    outline = [(foot, -depth), (foot, -2.6), (foot * 1.15, -1.7), (foot * 1.5, -0.9), (top * 0.92, -0.25), (top, 0)]
    return lathe("under", outline, 24)
