#!/usr/bin/env python3
"""Draws the icons of the screens of Neverland: the tools, the buttons, the kinds of blocks, the
times of day, the animals a player can be.

    python3 Tools/make_icons.py [--preview <file.png>]

Writes Assets/Textures/icons.png — a sheet of cells, CELL pixels each — and
Scripts/Neverland/src/Generated/Icons.hpp with their order. The game cuts the sheet into the
pictures of its buttons (UI/IconRenderer).

An icon is drawn here from a few shapes: circles, boxes, strokes, polygons. A SIGN is white — the
game tints it: honey for what is chosen, a color of its own for a kind of blocks — and a PICTURE
keeps its colors (a star, the face of a fox). Both get a dark rim and a soft shadow, so that an
icon is seen without a plate under it over the sky, the grass and a white wall alike.

An icon may be a picture instead of what is drawn here — painted by hand or by an image model:
Tools/icons/<name>.png (square, a transparent background; for a sign, white on transparent)
takes its place at the next run, and taking the picture away brings the drawn icon back. Other
files of that folder (notes) are not read. (The pictures are read with `sips`, which macOS has.)

`--preview` also writes the icons at the sizes of the screen over a few grounds, to look at.
"""
import math
import os
import struct
import subprocess
import sys
import tempfile
import zlib

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SHEET = os.path.join(PROJECT, "Assets", "Textures", "icons.png")
HEADER = os.path.join(PROJECT, "Scripts", "Neverland", "src", "Generated", "Icons.hpp")
PICTURES = os.path.join(PROJECT, "Tools", "icons")
CELL = 128
COLUMNS = 8
WHITE = (1.0, 1.0, 1.0)


# ------------------------------------------------------------------ shapes
# A shape is a function of a point of the cell (0..CELL, y down) that gives the distance to its
# edge in pixels, negative inside.

def circle(cx, cy, r):
    return lambda x, y: math.hypot(x - cx, y - cy) - r


def ellipse(cx, cy, rx, ry):
    small = min(rx, ry)
    return lambda x, y: (math.hypot((x - cx) / rx, (y - cy) / ry) - 1.0) * small


def box(cx, cy, hw, hh, r=0.0):
    def d(x, y):
        qx, qy = abs(x - cx) - hw + r, abs(y - cy) - hh + r
        return math.hypot(max(qx, 0.0), max(qy, 0.0)) + min(max(qx, qy), 0.0) - r
    return d


def line(ax, ay, bx, by, w):
    """A stroke with round ends."""
    vx, vy = bx - ax, by - ay
    vv = vx * vx + vy * vy or 1e-9

    def d(x, y):
        px, py = x - ax, y - ay
        t = max(0.0, min(1.0, (px * vx + py * vy) / vv))
        return math.hypot(px - vx * t, py - vy * t) - w / 2
    return d


def path(points, w):
    """A stroke through the points."""
    return union(*(line(*points[i], *points[i + 1], w) for i in range(len(points) - 1)))


def polygon(points, r=0.0):
    """A polygon, grown by r: its corners are round."""
    n = len(points)

    def d(x, y):
        best, inside = 1e18, False
        for i in range(n):
            ax, ay = points[i]
            bx, by = points[(i + 1) % n]
            vx, vy, px, py = bx - ax, by - ay, x - ax, y - ay
            t = max(0.0, min(1.0, (px * vx + py * vy) / (vx * vx + vy * vy)))
            dx, dy = px - vx * t, py - vy * t
            best = min(best, dx * dx + dy * dy)
            if (ay > y) != (by > y) and x < ax + (y - ay) * vx / vy:
                inside = not inside
        return (-1.0 if inside else 1.0) * math.sqrt(best) - r
    return d


def arc(cx, cy, r, start, end, w):
    """A stroke along a circle from the angle `start` to `end`, in degrees clockwise from the
    right (the y axis looks down), with round ends."""
    sweep = end - start
    ends = [(cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a))) for a in (start, end)]

    def d(x, y):
        angle = (math.degrees(math.atan2(y - cy, x - cx)) - start) % 360.0
        if angle <= sweep:
            return abs(math.hypot(x - cx, y - cy) - r) - w / 2
        return min(math.hypot(x - ex, y - ey) for ex, ey in ends) - w / 2
    return d


def union(*shapes):
    return lambda x, y: min(s(x, y) for s in shapes)


def cut(shape, *holes):
    return lambda x, y: max(shape(x, y), *(-h(x, y) for h in holes))


def both(a, b):
    return lambda x, y: max(a(x, y), b(x, y))


def grow(shape, r):
    return lambda x, y: shape(x, y) - r


def ring(shape, w):
    """The edge of a shape as a stroke."""
    return lambda x, y: abs(shape(x, y)) - w / 2


def turn(shape, degrees, cx=CELL / 2, cy=CELL / 2):
    """The shape turned clockwise around a point."""
    c, s = math.cos(math.radians(degrees)), math.sin(math.radians(degrees))

    def d(x, y):
        px, py = x - cx, y - cy
        return shape(cx + px * c + py * s, cy - px * s + py * c)
    return d


def move(shape, dx, dy):
    return lambda x, y: shape(x - dx, y - dy)


def mirror(shape, cx=CELL / 2):
    return lambda x, y: shape(2 * cx - x, y)


def above(level):
    """Everything over a height of the cell."""
    return lambda x, y: y - level


# ------------------------------------------------------------------ the icons

ICONS = []  # (name, draw, sign)


def sign(name):
    """An icon of one white shape (or of a few): the game tints it."""
    def register(draw):
        ICONS.append((name, draw, True))
        return draw
    return register


def picture(name):
    """An icon of layers in their own colors: (shape, (r, g, b)) or (shape, (r, g, b, a))."""
    def register(draw):
        ICONS.append((name, draw, False))
        return draw
    return register


# ---- the tools

@sign("build")
def _build():
    # A hammer: the handle, and a head with a flat face and a peen.
    handle = line(64, 108, 64, 50, 13)
    head = union(box(52, 34, 20, 15, 5), polygon([(66, 24), (96, 30), (96, 38), (66, 44)], 3))
    return turn(union(handle, head), 42, 64, 66)


@sign("erase")
def _erase():
    # A pickaxe: the handle, and a head bent like a bow with two points.
    handle = line(64, 108, 64, 44, 12)
    head = both(cut(circle(64, 86, 58), circle(64, 100, 60)), box(64, 40, 48, 22))
    return turn(union(handle, grow(head, 1.5)), 42, 64, 68)


@sign("paint")
def _paint():
    # A brush: the handle, the band, and the hair that ends in a point.
    handle = line(64, 16, 64, 52, 13)
    band = box(64, 63, 13, 6, 2)
    hair = union(box(64, 80, 13, 10, 7), polygon([(54, 86), (74, 86), (66, 108)], 3))
    return turn(union(handle, band, hair), 42, 64, 62)


@sign("area")
def _area():
    # A box between two corners: its edge in dashes, the corners that were named as dots.
    lo, hi, w = 30, 98, 9
    a, b = 57, 71
    dashes = [line(a, lo, b, lo, w), line(a, hi, b, hi, w), line(lo, a, lo, b, w), line(hi, a, hi, b, w)]
    corners = [path([(hi - 10, lo), (hi, lo), (hi, lo + 10)], w), path([(lo + 10, hi), (lo, hi), (lo, hi - 10)], w)]
    return union(circle(lo + 2, lo + 2, 13), circle(hi - 2, hi - 2, 13), *dashes, *corners)


@sign("minus")
def _minus():
    return line(38, 64, 90, 64, 15)


@sign("plus")
def _plus():
    return union(line(38, 64, 90, 64, 15), line(64, 38, 64, 90, 15))


@sign("layers")
def _layers():
    # Sheets one over another: how high an area goes.
    top = polygon([(64, 28), (102, 47), (64, 66), (26, 47)], 4)
    return union(top, path([(24, 68), (64, 88), (104, 68)], 9), path([(24, 86), (64, 106), (104, 86)], 9))


@sign("undo")
def _undo():
    # An arrow that turns back.
    head = polygon([(24, 50), (46, 32), (46, 68)], 4)
    return union(head, line(44, 50, 74, 50, 12), arc(74, 73, 23, -90, 90, 12), line(74, 96, 50, 96, 12))


@sign("menu")
def _menu():
    return union(line(32, 40, 96, 40, 13), line(32, 64, 96, 64, 13), line(32, 88, 96, 88, 13))


@sign("blocks")
def _blocks():
    # All the blocks: four of them.
    return union(box(44, 44, 16, 16, 6), box(84, 44, 16, 16, 6), box(44, 84, 16, 16, 6), box(84, 84, 16, 16, 6))


@sign("up")
def _up():
    return path([(32, 80), (64, 46), (96, 80)], 16)


@sign("down")
def _down():
    return path([(32, 48), (64, 82), (96, 48)], 16)


@sign("close")
def _close():
    return union(line(40, 40, 88, 88, 14), line(88, 40, 40, 88, 14))


@sign("nopaint")
def _nopaint():
    # No paint: the material as it is.
    return union(ring(circle(64, 64, 32), 10), line(42, 86, 86, 42, 10))


# ---- the kinds of blocks

@sign("walls")
def _walls():
    # A wall of bricks.
    wall = box(64, 64, 40, 34, 7)
    joints = [line(24, 53, 104, 53, 5), line(24, 75, 104, 75, 5), line(64, 30, 64, 53, 5), line(44, 53, 44, 75, 5),
              line(84, 53, 84, 75, 5), line(64, 75, 64, 98, 5)]
    return cut(wall, *joints)


@sign("floors")
def _floors():
    # A floor of tiles in two colors.
    frame = ring(box(64, 64, 35, 35, 7), 8)
    tiles = union(*(box(42 + 22 * i, 42 + 22 * j, 11, 11) for i in range(3) for j in range(3) if (i + j) % 2 == 0))
    return union(frame, both(box(64, 64, 35, 35, 7), tiles))


@sign("roofs")
def _roofs():
    # A roof with its chimney, over the walls of a house.
    roof = union(polygon([(64, 26), (108, 66), (20, 66)], 5), box(90, 38, 6.5, 13, 2))
    tiles = union(line(46, 52, 82, 52, 4.5), line(56, 40, 72, 40, 4.5))
    walls = union(line(34, 80, 34, 102, 9), line(94, 80, 94, 102, 9), line(34, 102, 94, 102, 9))
    return union(cut(roof, tiles), walls)


@sign("nature")
def _nature():
    # A tree.
    crown = union(circle(64, 46, 24), circle(44, 60, 18), circle(84, 60, 18), circle(64, 66, 18))
    return union(crown, cut(box(64, 96, 7, 14, 3), grow(crown, 3)))


@sign("plants")
def _plants():
    # A flower.
    petals = union(*(circle(64 + 19 * math.cos(math.radians(a)), 44 + 19 * math.sin(math.radians(a)), 11.5) for a in range(-90, 270, 60)))
    head = union(cut(petals, circle(64, 44, 11.5)), circle(64, 44, 7.5))
    stem = cut(line(64, 62, 64, 108, 8), grow(petals, 3))
    leaf = turn(ellipse(82, 92, 15, 7), -35, 82, 92)
    return union(head, stem, leaf)


@sign("furniture")
def _furniture():
    # A chair.
    return union(box(42, 54, 6.5, 32, 5), box(64, 76, 28, 7.5, 5), line(42, 84, 42, 106, 10), line(86, 84, 86, 106, 10))


@sign("lights")
def _lights():
    # A lamp on its foot.
    shade = polygon([(46, 32), (82, 32), (96, 68), (32, 68)], 5)
    return union(shade, line(64, 76, 64, 98, 8), box(64, 102, 20, 5, 4))


@sign("decor")
def _decor():
    # A picture in a frame: a hill and the sun.
    frame = ring(box(64, 64, 36, 29, 5), 9)
    hill = both(polygon([(34, 88), (56, 62), (70, 78), (80, 68), (96, 88)], 2), box(64, 64, 32, 25))
    return union(frame, hill, circle(80, 50, 6.5))


# ---- the menu

@sign("music")
def _music():
    # Two notes under one beam.
    return union(turn(ellipse(44, 92, 14, 10.5), -20, 44, 92), turn(ellipse(88, 82, 14, 10.5), -20, 88, 82),
                 line(54, 90, 54, 40, 8), line(98, 80, 98, 30, 8), polygon([(51, 32), (101, 21), (101, 37), (51, 48)], 1))


@sign("photo")
def _photo():
    # A camera.
    body = union(box(64, 70, 40, 27, 9), box(50, 42, 13, 7, 4))
    return union(cut(body, circle(64, 70, 17)), circle(64, 70, 10))


def _sun(cx, cy, r, rays, near, far, w):
    return union(circle(cx, cy, r), *(line(cx + near * math.cos(math.radians(a)), cy + near * math.sin(math.radians(a)),
                                           cx + far * math.cos(math.radians(a)), cy + far * math.sin(math.radians(a)), w) for a in rays))


def _horizon(arrow):
    # The sun at the edge of the land, and where it goes.
    sun = both(_sun(64, 88, 21, (-150, -30), 31, 41, 9), above(82))
    sun = lambda x, y, sun=sun: max(sun(x, y), y - 82)
    return union(sun, line(22, 96, 106, 96, 9), arrow)


@sign("morning")
def _morning():
    return _horizon(union(line(64, 54, 64, 24, 9), path([(50, 38), (64, 24), (78, 38)], 9)))


@sign("day")
def _day():
    return _sun(64, 64, 18, range(0, 360, 45), 30, 42, 10)


@sign("evening")
def _evening():
    return _horizon(union(line(64, 24, 64, 54, 9), path([(50, 40), (64, 54), (78, 40)], 9)))


@sign("night")
def _night():
    # The moon and a star.
    moon = cut(circle(58, 68, 34), circle(76, 54, 30))
    star = polygon([(96, 24), (99, 35), (110, 38), (99, 41), (96, 52), (93, 41), (82, 38), (93, 35)], 1.5)
    return union(moon, star)


@sign("home")
def _home():
    # A house: the way home.
    roof = path([(22, 66), (64, 28), (106, 66)], 12)
    house = cut(box(64, 86, 28, 20, 4), box(64, 96, 9, 13, 3))
    return union(roof, cut(house, grow(roof, 3)))


@sign("visit")
def _visit():
    # An arrow: go there.
    return union(line(28, 64, 92, 64, 13), path([(68, 38), (94, 64), (68, 90)], 13))


@sign("island")
def _island():
    # An island in the sky: the meadow with a tree and a house, the rock under it.
    meadow = box(64, 64, 44, 6.5, 6.5)
    rock = both(ellipse(64, 70, 37, 38), lambda x, y: 76 - y)
    tree = union(circle(46, 36, 14), box(46, 52, 3.5, 6, 1))
    house = union(box(84, 50, 10, 8, 2), polygon([(70, 44), (84, 31), (98, 44)], 1.5))
    return union(meadow, rock, tree, house)


@sign("meadow")
def _meadow():
    # An island with nothing on it yet: the meadow and the rock under it.
    meadow = box(64, 46, 46, 7.5, 7.5)
    rock = both(ellipse(64, 52, 39, 48), lambda x, y: 58 - y)
    return union(meadow, rock)


@sign("sprout")
def _sprout():
    # Something new begins: a sprout with two leaves.
    stem = line(64, 100, 64, 60, 10)
    left = turn(ellipse(44, 52, 22, 12), 28, 44, 52)
    right = turn(ellipse(86, 42, 22, 12), -28, 86, 42)
    ground = both(ellipse(64, 108, 40, 16), lambda x, y: 106 - y)
    return union(stem, left, right, ground)


@sign("info")
def _info():
    # Who made what: the letter i in a ring.
    return union(ring(circle(64, 64, 42), 10), circle(64, 43, 7.5), box(64, 76, 5.5, 16, 3))


@sign("back")
def _back():
    # Back to the page before.
    return path([(78, 34), (48, 64), (78, 94)], 14)


# ---- pictures

GOLD = (1.0, 0.80, 0.30)
INK = (0.20, 0.17, 0.18)
NOSE = (0.26, 0.20, 0.20)


@picture("star")
def _star():
    # A star for what a friend built: five points, a little round at their tips.
    points = []
    for k in range(10):
        a = math.radians(-90 + 36 * k)
        r = 44 if k % 2 == 0 else 19.5
        points.append((64 + math.cos(a) * r, 67 + math.sin(a) * r))
    star = polygon(points, 4.5)
    shine = turn(ellipse(50, 56, 9, 4.5), -38, 50, 56)
    return [(star, GOLD), (shine, (1.0, 1.0, 1.0, 0.6))]


def _eyes(y, gap, r=5.0, color=INK):
    eyes = union(circle(64 - gap, y, r), circle(64 + gap, y, r))
    glints = union(circle(64 - gap + 1.6, y - 1.8, r * 0.36), circle(64 + gap + 1.6, y - 1.8, r * 0.36))
    return [(eyes, color), (glints, (1.0, 1.0, 1.0))]


@picture("bunny")
def _bunny():
    fur, inner = (0.97, 0.93, 0.92), (0.98, 0.72, 0.78)
    ears = union(turn(ellipse(48, 34, 10, 26), -8, 48, 56), turn(ellipse(80, 34, 10, 26), 8, 80, 56))
    inside = union(turn(ellipse(48, 36, 4.5, 18), -8, 48, 56), turn(ellipse(80, 36, 4.5, 18), 8, 80, 56))
    face = ellipse(64, 78, 32, 28)
    cheeks = union(circle(44, 86, 6), circle(84, 86, 6))
    mouth = union(arc(59.5, 88, 4.5, 20, 160, 2.6), arc(68.5, 88, 4.5, 20, 160, 2.6))
    return [(ears, fur), (inside, inner), (face, fur), (cheeks, (0.99, 0.80, 0.84)), *_eyes(76, 13),
            (ellipse(64, 85, 4, 3), (0.94, 0.55, 0.62)), (mouth, NOSE)]


@picture("fox")
def _fox():
    fur, cream, dark = (0.93, 0.52, 0.25), (1.0, 0.95, 0.88), (0.36, 0.24, 0.20)
    ears = union(polygon([(30, 50), (36, 20), (58, 40)], 4), polygon([(98, 50), (92, 20), (70, 40)], 4))
    tips = both(ears, lambda x, y: y - 33)
    inside = union(polygon([(38, 46), (40, 30), (52, 42)], 2), polygon([(90, 46), (88, 30), (76, 42)], 2))
    face = union(ellipse(64, 68, 36, 26), polygon([(36, 78), (92, 78), (64, 104)], 8))
    mask = both(face, union(turn(ellipse(40, 86, 20, 13), 28, 40, 86), turn(ellipse(88, 86, 20, 13), -28, 88, 86), circle(64, 98, 12)))
    return [(ears, fur), (tips, dark), (inside, (0.98, 0.86, 0.76)), (face, fur), (mask, cream), *_eyes(70, 15),
            (ellipse(64, 97, 5.5, 4.5), NOSE)]


@picture("bear")
def _bear():
    fur, light, ear = (0.58, 0.40, 0.28), (0.80, 0.64, 0.50), (0.46, 0.31, 0.21)
    ears = union(circle(36, 42, 14), circle(92, 42, 14))
    inside = union(circle(36, 42, 7), circle(92, 42, 7))
    face = ellipse(64, 72, 36, 32)
    muzzle = ellipse(64, 86, 16, 12)
    mouth = union(line(64, 86, 64, 91, 2.6), arc(59.5, 91, 4.5, 10, 150, 2.6), arc(68.5, 91, 4.5, 30, 170, 2.6))
    return [(ears, fur), (inside, ear), (face, fur), (muzzle, light), *_eyes(70, 15), (ellipse(64, 81, 6, 4.5), NOSE), (mouth, NOSE)]


@picture("cat")
def _cat():
    fur, cream, inner = (0.72, 0.70, 0.74), (0.96, 0.93, 0.90), (0.95, 0.70, 0.72)
    ears = union(polygon([(32, 56), (34, 24), (58, 44)], 4), polygon([(96, 56), (94, 24), (70, 44)], 4))
    inside = union(polygon([(39, 50), (39, 34), (51, 45)], 2), polygon([(89, 50), (89, 34), (77, 45)], 2))
    face = ellipse(64, 74, 36, 29)
    muzzle = both(face, union(circle(55, 90, 11), circle(73, 90, 11)))
    stripes = both(face, union(line(64, 44, 64, 54, 4), line(53, 46, 55, 54, 4), line(75, 46, 73, 54, 4)))
    whiskers = union(line(34, 84, 20, 80, 2.2), line(34, 90, 20, 92, 2.2), line(94, 84, 108, 80, 2.2), line(94, 90, 108, 92, 2.2))
    mouth = union(arc(59.5, 89, 4.5, 20, 160, 2.6), arc(68.5, 89, 4.5, 20, 160, 2.6))
    return [(whiskers, (1.0, 1.0, 1.0)), (ears, fur), (inside, inner), (face, fur), (stripes, (0.56, 0.54, 0.60)), (muzzle, cream),
            *_eyes(72, 15), (polygon([(60, 83), (68, 83), (64, 87.5)], 1.2), (0.94, 0.55, 0.62)), (mouth, NOSE)]


@picture("owl")
def _owl():
    fur, light, dark = (0.78, 0.66, 0.50), (0.97, 0.91, 0.78), (0.55, 0.43, 0.31)
    tufts = union(polygon([(30, 50), (30, 24), (54, 38)], 4), polygon([(98, 50), (98, 24), (74, 38)], 4))
    face = ellipse(64, 72, 38, 33)
    discs = union(circle(47, 68, 17), circle(81, 68, 17))
    eyes = union(circle(47, 68, 8), circle(81, 68, 8))
    glints = union(circle(49.8, 65.2, 2.8), circle(83.8, 65.2, 2.8))
    beak = polygon([(58, 79), (70, 79), (64, 91)], 2)
    brow = both(face, polygon([(40, 44), (64, 58), (88, 44), (64, 50)], 2))
    return [(tufts, dark), (face, fur), (brow, dark), (discs, light), (eyes, INK), (glints, (1.0, 1.0, 1.0)), (beak, (0.96, 0.66, 0.26))]


@picture("deer")
def _deer():
    fur, cream, ear = (0.80, 0.58, 0.38), (0.98, 0.92, 0.82), (0.95, 0.88, 0.75)
    horn = union(path([(46, 44), (40, 26), (30, 16)], 6), line(40, 28, 50, 16, 6), line(36, 22, 26, 26, 5))
    horns = union(horn, mirror(horn))
    ears = union(turn(ellipse(26, 56, 16, 8.5), 24, 26, 56), turn(ellipse(102, 56, 16, 8.5), -24, 102, 56))
    inside = union(turn(ellipse(28, 57, 10, 4.5), 24, 28, 57), turn(ellipse(100, 57, 10, 4.5), -24, 100, 57))
    face = union(ellipse(64, 64, 29, 24), ellipse(64, 86, 21, 22))
    muzzle = both(face, ellipse(64, 98, 17, 13))
    spots = union(circle(53, 49, 2.6), circle(64, 46, 2.6), circle(75, 49, 2.6))
    return [(horns, (0.62, 0.47, 0.34)), (ears, fur), (inside, ear), (face, fur), (muzzle, cream), (spots, cream), *_eyes(68, 15),
            (ellipse(64, 93, 6, 4.5), NOSE)]


# ---- the shapes of architecture

@sign("shapes")
def _shapes():
    # The front of a little temple: more shapes than the plain ones.
    gable = polygon([(64, 22), (110, 50), (18, 50)], 4)
    columns = union(*(line(x, 62, x, 94, 11) for x in (34, 64, 94)))
    return union(gable, columns, line(22, 104, 106, 104, 10))


# The sets of the shapes, in the order of their tabs.

@sign("fence")
def _fences():
    # A fence: three pales on two rails.
    pales = union(*(polygon([(x - 8, 98), (x - 8, 42), (x, 30), (x + 8, 42), (x + 8, 98)], 3) for x in (38, 64, 90)))
    return union(pales, line(24, 56, 104, 56, 8), line(24, 82, 104, 82, 8))


@sign("column")
def _columns():
    # A column: a slab on a cushion, a shaft, a foot.
    return union(box(64, 27, 30, 6, 3), box(64, 38, 20, 5, 3), box(64, 70, 12, 28), box(64, 99, 21, 5, 3), box(64, 108, 30, 5, 3))


@sign("molding")
def _moldings():
    # A cornice from its side: steps that come out of a wall under a roof.
    return polygon([(24, 24), (106, 24), (106, 40), (88, 40), (88, 55), (70, 55), (70, 70), (52, 70), (52, 104), (24, 104)], 4)


@sign("arch")
def _arches():
    # An arch in a wall.
    return cut(box(64, 64, 42, 38, 6), union(circle(64, 70, 23), box(64, 90, 23, 20)))


@sign("ornament")
def _ornaments():
    # An urn on its foot.
    body = union(ellipse(64, 68, 25, 20), box(64, 44, 11, 8), box(64, 33, 22, 5, 3))
    handles = union(ring(ellipse(36, 58, 9, 11), 6), ring(ellipse(92, 58, 9, 11), 6))
    return union(body, handles, box(64, 92, 6, 8), box(64, 103, 20, 5, 3))


@sign("dome")
def _domes():
    # A dome on its drum, a knob on top: the gables and the spires are with it.
    cap = both(circle(64, 70, 36), above(70))
    drum = cut(box(64, 94, 30, 13, 3), union(circle(64, 94, 8), box(64, 102, 8, 8)))
    return union(cap, box(64, 76, 42, 5, 3), drum, circle(64, 27, 6), box(64, 33, 2.5, 5))


@sign("round")
def _round():
    # A round tower from above: a ring of wall.
    return ring(circle(64, 64, 33), 17)


@sign("trash")
def _trash():
    # A bin with its lid: an island is given up.
    body = polygon([(38, 47), (90, 47), (84, 106), (44, 106)], 4)
    slits = union(line(53, 60, 55, 94, 5), line(64, 60, 64, 94, 5), line(75, 60, 73, 94, 5))
    return union(cut(body, slits), box(64, 37, 33, 5, 3), box(64, 27, 10, 5, 3))


@sign("check")
def _check():
    # Yes.
    return path([(30, 66), (54, 90), (100, 40)], 13)


@sign("play")
def _play():
    # Onto the island: the triangle of every player.
    return polygon([(46, 34), (46, 94), (96, 64)], 9)


@sign("friends")
def _friends():
    # Who is around: two heads over their shoulders, one a step behind the other.
    def figure(cx, cy, scale):
        head = circle(cx, cy - 20 * scale, 15 * scale)
        shoulders = both(ellipse(cx, cy + 34 * scale, 30 * scale, 34 * scale), lambda x, y: y - (cy + 36 * scale))
        return union(head, shoulders)
    behind = figure(84, 58, 0.86)
    front = figure(48, 66, 1.0)
    return union(cut(behind, grow(front, 6)), front)


@sign("leave")
def _leave():
    # Out of the island, to the first screen of the game: a doorway and the way out of it.
    frame = cut(box(50, 64, 30, 40, 6), box(54, 64, 18, 28, 2), box(80, 64, 12, 16, 0))
    arrow = union(line(58, 64, 104, 64, 11), path([(88, 46), (106, 64), (88, 82)], 11))
    return union(frame, arrow)


# ------------------------------------------------------------------ the sheet

RIM = 2.6          # pixels of the dark rim around an icon
RIM_ALPHA = 0.55
SHADOW = 3.5       # the blur of the shadow under it, in pixels
SHADOW_DROP = 2    # how far down it falls
SHADOW_ALPHA = 0.55


def clamp(v, lo=0.0, hi=1.0):
    return lo if v < lo else hi if v > hi else v


def blur(values, sigma):
    reach = int(sigma * 3)
    kernel = [math.exp(-0.5 * (i / sigma) ** 2) for i in range(-reach, reach + 1)]
    total = sum(kernel)
    kernel = [k / total for k in kernel]
    across = [[0.0] * CELL for _ in range(CELL)]
    for y in range(CELL):
        row = values[y]
        for x in range(CELL):
            across[y][x] = sum(kernel[i + reach] * row[x + i] for i in range(-reach, reach + 1) if 0 <= x + i < CELL)
    out = [[0.0] * CELL for _ in range(CELL)]
    for y in range(CELL):
        for x in range(CELL):
            out[y][x] = sum(kernel[i + reach] * across[y + i][x] for i in range(-reach, reach + 1) if 0 <= y + i < CELL)
    return out


def ground(rgb, alpha, edge):
    """The rim and the shadow under what is drawn: rows of (r, g, b, a) of the whole icon. `edge`
    is how far a pixel is from the icon, in pixels."""
    soft = blur(alpha, SHADOW)
    rows = []
    for y in range(CELL):
        row = []
        for x in range(CELL):
            a = alpha[y][x]
            rim = clamp(0.5 - (edge[y][x] - RIM)) * RIM_ALPHA
            shade = (soft[y - SHADOW_DROP][x] if y >= SHADOW_DROP else 0.0) * SHADOW_ALPHA
            under = 1.0 - (1.0 - rim) * (1.0 - shade)
            whole = a + under * (1.0 - a)
            r, g, b = rgb[y][x]
            row.append((r * a / whole, g * a / whole, b * a / whole, whole) if whole > 0 else (0.0, 0.0, 0.0, 0.0))
        rows.append(row)
    return rows


def draw(icon):
    """An icon as rows of (r, g, b, a), 0..1, not multiplied by the alpha."""
    name, make, is_sign = icon
    layers = make()
    if is_sign:
        layers = [(layers, WHITE)]
    rgb = [[(0.0, 0.0, 0.0)] * CELL for _ in range(CELL)]
    alpha = [[0.0] * CELL for _ in range(CELL)]
    edge = [[1e9] * CELL for _ in range(CELL)]
    for y in range(CELL):
        for x in range(CELL):
            r = g = b = a = 0.0
            nearest = 1e9
            for shape, color in layers:
                d = shape(x + 0.5, y + 0.5)
                nearest = min(nearest, d)
                cover = clamp(0.5 - d) * (color[3] if len(color) > 3 else 1.0)
                if cover <= 0.0:
                    continue
                # Over what is there.
                whole = cover + a * (1.0 - cover)
                r = (color[0] * cover + r * a * (1.0 - cover)) / whole
                g = (color[1] * cover + g * a * (1.0 - cover)) / whole
                b = (color[2] * cover + b * a * (1.0 - cover)) / whole
                a = whole
            rgb[y][x] = (r, g, b)
            alpha[y][x] = a
            edge[y][x] = nearest
    return ground(rgb, alpha, edge)


def write_png(path, width, height, rows):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    raw = b"".join(b"\x00" + bytes(row) for row in rows)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(png)


PICTURE_KINDS = ("png", "jpg", "jpeg", "webp")


def picture_of(name):
    for kind in PICTURE_KINDS:
        file = os.path.join(PICTURES, name + "." + kind)
        if os.path.isfile(file):
            return file
    return None


def take_picture(file, is_sign):
    """An icon from a picture: scaled to the cell; a sign keeps only how much of it is there, in
    white, and gets the rim and the shadow of the drawn ones."""
    from make_textures import read_png
    with tempfile.TemporaryDirectory() as folder:
        scaled = os.path.join(folder, "icon.png")
        done = subprocess.run(["sips", "-s", "format", "png", "-z", str(CELL), str(CELL), file, "--out", scaled],
                              stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
        if done.returncode != 0 or not os.path.isfile(scaled):
            raise SystemExit("sips could not read %s: %s" % (file, done.stderr.decode(errors="replace").strip()))
        rows = read_png(scaled)
    assert len(rows) == CELL and len(rows[0]) == CELL
    if not is_sign:
        return [[tuple(p) for p in row] for row in rows]
    alpha = [[p[3] for p in row] for row in rows]
    rgb = [[WHITE] * CELL for _ in range(CELL)]
    # How far from the sign: by its alpha, a pixel of the edge is half there.
    edge = [[(0.5 - a) if a > 0.0 else 1e9 for a in row] for row in alpha]
    return ground(rgb, alpha, edge)


def to_bytes(rows):
    return [[int(clamp(v) * 255.0 + 0.5) for p in row for v in p] for row in rows]


def write_header():
    lines = ["// Generated by Tools/make_icons.py: the icons of the sheet Assets/Textures/icons.png, in the order of",
             "// its cells. Do not edit.", "#pragma once", "", "#include <cstdint>", "", "namespace nl::Icon {", "",
             "inline constexpr int CELL = %d;" % CELL, "inline constexpr int COLUMNS = %d;" % COLUMNS, "", "enum Id : uint8_t {"]
    lines += ["    %s = %d," % (name.upper(), k) for k, (name, _, _) in enumerate(ICONS)]
    lines += ["    COUNT = %d," % len(ICONS), "};", "", "} // namespace nl::Icon", ""]
    text = "\n".join(lines)
    if os.path.isfile(HEADER) and open(HEADER).read() == text:
        return False
    os.makedirs(os.path.dirname(HEADER), exist_ok=True)
    with open(HEADER, "w") as f:
        f.write(text)
    return True


def preview(path, cells):
    """The icons as the screen shows them — small, over the sky, the grass, a white wall and a
    dark card — to look at."""
    grounds = [(0.55, 0.72, 0.93), (0.45, 0.72, 0.28), (0.96, 0.95, 0.93), (0.13, 0.14, 0.16), (0.99, 0.78, 0.42)]
    sizes = [28, 40]
    step = 48
    width = step * len(cells)
    rows = []
    for ground_color in grounds:
        for size in sizes:
            band = [[ground_color] * width for _ in range(step)]
            for k, cell in enumerate(cells):
                tint = (0.99, 0.78, 0.42) if ground_color == grounds[3] and size == sizes[1] and ICONS[k][2] else WHITE
                if ground_color == grounds[4]:
                    tint = WHITE
                # The cell shrunk to the size: each pixel is the mean of what it covers.
                ratio = CELL / size
                for py in range(size):
                    for px in range(size):
                        r = g = b = a = 0.0
                        y0, y1 = int(py * ratio), max(int(py * ratio) + 1, int((py + 1) * ratio))
                        x0, x1 = int(px * ratio), max(int(px * ratio) + 1, int((px + 1) * ratio))
                        count = (y1 - y0) * (x1 - x0)
                        for sy in range(y0, y1):
                            for sx in range(x0, x1):
                                p = cell[sy][sx]
                                r += p[0] * p[3]
                                g += p[1] * p[3]
                                b += p[2] * p[3]
                                a += p[3]
                        r, g, b, a = r / count, g / count, b / count, a / count
                        x, y = k * step + (step - size) // 2 + px, (step - size) // 2 + py
                        under = band[y][x]
                        band[y][x] = (r * tint[0] + under[0] * (1 - a), g * tint[1] + under[1] * (1 - a), b * tint[2] + under[2] * (1 - a))
            rows += band
    write_png(path, width, len(rows), [[int(clamp(v) * 255.0 + 0.5) for p in row for v in p + (1.0,)] for row in rows])


def main():
    arguments = sys.argv[1:]
    preview_path = arguments[arguments.index("--preview") + 1] if "--preview" in arguments else None
    names = [name for name, _, _ in ICONS]
    assert len(set(names)) == len(names), "two icons of one name"
    cells, taken = [], 0
    for icon in ICONS:
        file = picture_of(icon[0])
        if file:
            cells.append(take_picture(file, icon[2]))
            taken += 1
        else:
            cells.append(draw(icon))
    if os.path.isdir(PICTURES):
        unknown = sorted(f for f in os.listdir(PICTURES)
                         if f.rsplit(".", 1)[-1].lower() in PICTURE_KINDS and f.rsplit(".", 1)[0] not in names)
        if unknown:
            print("pictures of no icon (see the names in Generated/Icons.hpp):", ", ".join(unknown))
    rows_of_cells = (len(cells) + COLUMNS - 1) // COLUMNS
    width, height = COLUMNS * CELL, rows_of_cells * CELL
    sheet = [[(0.0, 0.0, 0.0, 0.0)] * width for _ in range(height)]
    for k, cell in enumerate(cells):
        ox, oy = (k % COLUMNS) * CELL, (k // COLUMNS) * CELL
        for y in range(CELL):
            sheet[oy + y][ox:ox + CELL] = cell[y]
    write_png(SHEET, width, height, to_bytes(sheet))
    changed = write_header()
    print("icons: %d in %s (%dx%d), from pictures: %d%s" % (len(cells), os.path.relpath(SHEET, PROJECT), width, height, taken,
                                                           "" if changed else " (the names of the icons did not change)"))
    if preview_path:
        preview(preview_path, cells)
        print("preview:", preview_path)


if __name__ == "__main__":
    main()
