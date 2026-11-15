"""Additional Old Town tiles. Ochre soil, etched limestone, orchard leaves and cottage crafts.

The drawing coordinates are on the 112-pixel atlas tile. Repeating shapes are drawn through
the opposite edge; the pressed flowers and framed pictures use clipped paper instead.
"""

import math
import random
from functools import cache

SIZE = 112
TAU = math.tau


class Print:
    def __init__(self, tile, ground, *, clear=False):
        self.tile = tile
        self.colors = [ground] * (SIZE * SIZE)
        self.alpha = [0.0 if clear else 1.0] * len(self.colors)
        self.wrap_x = bool(tile.tiling)
        self.wrap_y = tile.tiling is True

    def ink(self, x, y, color, alpha=1.0):
        if self.wrap_x:
            x %= SIZE
        if self.wrap_y:
            y %= SIZE
        if 0 <= x < SIZE and 0 <= y < SIZE:
            i = y * SIZE + x
            self.colors[i], self.alpha[i] = color, alpha

    def stroke(self, points, color, width=1):
        for i in range(1, len(points)):
            x0, y0 = points[i - 1]
            x1, y1 = points[i]
            steps = max(1, math.ceil(max(abs(x1 - x0), abs(y1 - y0))))
            for step in range(steps + 1):
                f = step / steps
                x, y = round(x0 + (x1 - x0) * f), round(y0 + (y1 - y0) * f)
                for dy in range(width):
                    for dx in range(width):
                        self.ink(x + dx, y + dy, color)

    def shape(self, points, color):
        for y in range(math.floor(min(y for _, y in points)), math.ceil(max(y for _, y in points))):
            scan = y + 0.5
            edges = sorted(
                x0 + (scan - y0) * (x1 - x0) / (y1 - y0)
                for (x0, y0), (x1, y1) in zip(points, points[1:] + points[:1])
                if (y0 <= scan < y1) or (y1 <= scan < y0)
            )
            for a, b in zip(edges[::2], edges[1::2]):
                for x in range(math.ceil(a - 0.5), math.ceil(b - 0.5)):
                    self.ink(x, y, color)

    def oval(self, x, y, rx, ry, color):
        for row in range(math.floor(y - ry), math.ceil(y + ry)):
            v = (row + 0.5 - y) / ry
            half = rx * math.sqrt(max(0, 1 - v * v))
            for col in range(math.ceil(x - half - 0.5), math.ceil(x + half - 0.5)):
                self.ink(col, row, color)

    def rect(self, x0, y0, x1, y1, color):
        for y in range(y0, y1):
            for x in range(x0, x1):
                self.ink(x, y, color)

    def leaf(self, x, y, dx, dy, breadth, color, vein=None):
        """Pointed leaf with the midrib at the fold."""
        length = math.hypot(dx, dy)
        nx, ny = -dy * breadth / length, dx * breadth / length
        self.shape(
            [
                (x, y),
                (x + dx * 0.28 + nx, y + dy * 0.28 + ny),
                (x + dx * 0.68 + nx * 0.75, y + dy * 0.68 + ny * 0.75),
                (x + dx, y + dy),
                (x + dx * 0.57 - nx, y + dy * 0.57 - ny),
                (x + dx * 0.2 - nx * 0.7, y + dy * 0.2 - ny * 0.7),
            ],
            color,
        )
        if vein:
            self.stroke([(x, y), (x + dx * 0.8, y + dy * 0.8)], vein)

    def finish(self, seed=1, emission=None):
        # Fine paper/stone grain in sRGB; the atlas writer takes linear colors.
        rng = random.Random(seed)
        self.tile.rgb = [linear(c, rng.randrange(-3, 4)) for c in self.colors]
        self.tile.alpha = self.alpha
        if emission:
            self.tile.glow = [tuple(v * emission.get(c, 0) for v in rgb) for c, rgb in zip(self.colors, self.tile.rgb)]


@cache
def linear(color, grain):
    channels = (max(0, min(255, int(color[i : i + 2], 16) + grain)) / 255 for i in (0, 2, 4))
    return tuple(c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in channels)


def earth(p):
    rng = random.Random(201)
    for _ in range(640):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        r = rng.uniform(0.7, 4.1)
        c = rng.choice(("95674a", "a57a50", "b78c62", "856146", "9d7656"))
        p.oval(x, y, r, r * 0.52, c)
        if r > 3.55:
            p.stroke([(x - r * 0.6, y - 1), (x, y - 1.5)], "c69b72")


def turf(p):
    rng = random.Random(510)
    # Dense low cuts of grass. Each tuft has a shadow, a folded blade and a sun-facing edge.
    for _ in range(1050):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        slope = rng.choice((-1, 1, 1))
        h = rng.randrange(3, 9)
        c = rng.choice(("788146", "989950", "b2ab64", "737e46", "959e57", "a4a55f"))
        p.shape([(x - 2, y), (x + slope * 2, y - h), (x + 2, y - 1), (x + slope * 5, y - h * 0.55), (x + 2, y + 1)], c)
        if h > 6:
            p.stroke([(x + 1, y - 1), (x + slope * 2, y - h + 2)], "b9b775")


def ground(t):
    p = Print(t, "86914f" if t.name == "grass_top" else "a57b55")
    if t.name == "dirt":
        earth(p)
    elif t.name == "grass_top":
        turf(p)
    else:
        earth(p)
        edge = [19 + 4 * math.sin(TAU * x / SIZE * 3) + 3 * math.cos(TAU * x / SIZE * 7) for x in range(SIZE)]
        grass = Print(t, "86914f")
        turf(grass)
        for x in range(SIZE):
            for y in range(int(edge[x])):
                p.ink(x, y, grass.colors[y * SIZE + x])
            p.stroke([(x, edge[x]), (x, edge[x] + 2)], "675d36")
        rng = random.Random(202)
        for _ in range(64):
            x = rng.randrange(SIZE)
            y = edge[x]
            length = rng.randrange(4, 13)
            p.stroke([(x, y + 2), (x - 1, y + length * 0.65), (x + 1, y + length)], rng.choice(("7b633c", "c09b6a")))
    p.finish()


def rock(t):
    p = Print(t, "a6a092")
    rng = random.Random(17)
    bedding = t.name == "island_rock"
    bands = ("999486", "aba997", "b8b19b", "aaa491", "8d8a80", "aca896", "a29d8d", "b6ad99")
    for y in range(SIZE):
        for x in range(SIZE):
            if bedding:
                # Long horizontal beds fold and pinch out along the face of the island.
                drift = (
                    5.7 * math.sin(TAU * x / SIZE + 0.9 * math.sin(TAU * y / SIZE))
                    + 3.2 * math.cos(TAU * (3 * x + y) / SIZE)
                    + 0.9 * math.cos(TAU * (6 * x - y) / SIZE)
                )
                phase = (y + drift) / 14
                f = phase % 1
                c = bands[math.floor(phase) % 8]
                if f < 0.085:
                    c = "89867c"
                elif f < 0.15:
                    c = "c5bdab"
            else:
                # Fractured limestone with wisps of white calcite across the broad planes.
                ridge = math.sin(TAU * (x - y) / SIZE + 0.9 * math.sin(TAU * (x + y) / SIZE))
                faults = math.cos(TAU * (x + 2 * y) / SIZE * 2 + 0.8 * math.sin(TAU * x / SIZE))
                c = "b8b7a8" if ridge + 0.38 * faults > 0.3 else "afaea1" if ridge + 0.38 * faults < -0.44 else "c2bfb0"
                if abs(ridge + 0.3 * faults) < 0.055:
                    c = "d6d2c2"
            p.ink(x, y, c)
    for _ in range(160):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        n = rng.randrange(1, 7)
        p.stroke([(x, y), (x + n, y + n * 0.65)], rng.choice(("aaa697", "a29e92", "c4c1b0")))
    p.finish()


def sand(t):
    p = Print(t, "cfb789")
    rng = random.Random(963)
    for y in range(SIZE):
        for x in range(SIZE):
            wave = (y + 3.4 * math.sin(x * TAU / SIZE * 2) + x * 0.25) % 14
            c = "dcc699" if wave < 3 else "c9af81" if wave < 5 else "d5bb8b"
            # One turn in X adds exactly two ripple periods.
            p.ink(x, y, c)
    for _ in range(700):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        p.ink(x, y, rng.choice(("ead3a5", "b59c74", "c8ad7e")))
    p.finish()


def paving(t):
    """Fans of radial setts on the path; broad rounded river pebbles for the cobble."""
    p = Print(t, "746f59")
    rng = random.Random(313)
    if t.name == "path":
        p.wrap_x = p.wrap_y = False
        for row in range(11):
            for col in range(-1, 4):
                cx, cy = col * 56 + (row % 2) * 28, row * 14
                for band in range(4):
                    inner, outer = band * 7 + 1, (band + 1) * 7 - 0.65
                    pieces = 2 * (band + 1)
                    for j in range(pieces):
                        a, b = math.pi * j / pieces + 0.014, math.pi * (j + 1) / pieces - 0.014
                        corners = ((a, inner), (a, outer), ((a + b) / 2, outer), (b, outer), (b, inner))
                        shape = [
                            (cx + math.cos(angle) * radius, cy - math.sin(angle) * radius) for angle, radius in corners
                        ]
                        # Seed by the stone's repeated position, including the half-shifted fans.
                        c = ("b9aa91", "a49d8c", "b3a797", "a09986", "c0b19c")[
                            (col % 2 + row % 2 + band * 5 + j * 3) % 5
                        ]
                        p.shape(shape, c)
                        p.stroke(shape[1:3], "c9bda6")

    else:
        for row in range(7):
            for col in range(6):
                x, y = (col + (row % 2) * 0.42) * SIZE / 6 + rng.uniform(-1, 1), row * 16
                w = rng.uniform(8.4, 10.2)
                c = rng.choice(("a49b8a", "b5aa92", "aa9881", "b7ae99", "a5a08e"))
                p.oval(x, y + 1, w + 1, 7.6, "676755")
                p.oval(x, y, w, 7.3, c)
                p.stroke([(x - w + 2, y - 2), (x - w / 2, y - 5), (x, y - 5)], "cec3a9")
    p.finish()


def orchard(t):
    palettes = {
        "leaves": ("465c3b", "627748", "819555", "9ba866", "b5bd77"),
        "leaves_autumn": ("784c39", "a66a36", "bd8642", "cf9d55", "e3b970"),
        "leaves_blossom": ("6e6355", "a3777a", "bc8d90", "d6a7a0", "f0cabe"),
        "hedge": ("344e41", "4c6950", "67825c", "819767", "a3ac77"),
        "leaf_dark": ("344a3d", "435d46", "557453", "688860", "8ba17c"),
    }
    shades = palettes[t.name]
    p = Print(t, shades[1], clear=t.name != "leaf_dark")
    rng = random.Random(610 + list(palettes).index(t.name))
    for j in range(153 if t.name == "hedge" else 77):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        angle = rng.uniform(-math.pi, math.pi)
        dx, dy = math.cos(angle), math.sin(angle)
        span = rng.uniform(15, 29)
        p.stroke([(x, y), (x + dx * span, y + dy * span)], "72634b", 2)
        for i in range(1, 4):
            for side in (-1, 1):
                root = (i - 0.45) * span / 4
                length = rng.uniform(5, 10)
                if t.name == "hedge":
                    length *= 0.8
                vx, vy = dx * length - dy * side * length * 0.75, dy * length + dx * side * length * 0.75
                c = shades[rng.randrange(1, 4)]
                p.leaf(x + dx * root, y + dy * root, vx, vy, length * 0.42, c, shades[4] if j % 8 == 0 else None)
        if t.name == "leaves_blossom" and j % 3 == 0:
            bx, by = x + dx * span, y + dy * span
            for i in range(5):
                a = TAU * i / 5
                p.oval(bx + math.cos(a) * 2.6, by + math.sin(a) * 2.6, 2.5, 2.5, "f5dfc9")
            p.oval(bx, by, 1.4, 1.2, "be8859")
    p.finish()


def trunk(t):
    p = Print(t, "5f5141")
    for y in range(SIZE):
        for x in range(SIZE):
            if t.name == "log_side":
                phase = x / 14 + 0.23 * math.sin(TAU * (x + y) / SIZE) + 0.12 * math.sin(TAU * (2 * x - y) / SIZE)
                f = phase % 1
                c = "655742" if f < 0.18 else "78664c" if f < 0.67 else "938468" if f < 0.76 else "584d3d"
                if (x + 2 * y) % 19 < 2 and 0.25 < f < 0.58:
                    c = "a29170"
            else:
                dx, dy = (x - 51) / 55, (y - 58) / 56
                ang = math.atan2(dy, dx)
                radius = math.hypot(dx, dy) + 0.027 * math.sin(ang * 5) + 0.019 * math.cos(ang * 8)
                ring = (radius * 10) % 1
                c = "765d45" if radius > 0.93 else "897053" if ring < 0.13 else "b1956e" if ring < 0.45 else "c1a980"
                if radius > 0.38 and abs(math.sin(ang - 1.75)) < 0.015:
                    c = "725b43"
            p.ink(x, y, c)
    p.finish()


def flowers(t):
    kind = t.name
    p = Print(t, "748956", clear=True)
    rng = random.Random(sum(map(ord, kind)))
    for i in range(15 if kind == "tall_grass" else 4):
        root = rng.uniform(39, 73)
        x = (i + 0.65) * SIZE / 4.6 if kind != "tall_grass" else rng.uniform(9, 100)
        y = rng.uniform(18, 53) if kind != "tall_grass" else rng.uniform(27, 74)
        mid = root * 0.55 + x * 0.45
        p.stroke([(root, 112), (mid, 78), (x, y + 11), (x + 1, y)], "4d694c", 2)
        p.stroke([(root + 1, 112), (mid + 1, 81), (x + 2, y + 9)], "86935b")
        for side in (-1, 1):
            length = rng.uniform(8, 15)
            p.leaf(mid + 1, 79 + side * 6, side * length, -length, 3.5, "617d52", "91a068")
        if kind == "tall_grass":
            for h in range(5):
                p.leaf(x, y + 3 * h, (-1) ** h * 4, -6, 1.7, rng.choice(("a39758", "beae68", "cab978")))
        elif kind in ("flower_daisy", "flower_sunny"):
            sunny = kind == "flower_sunny"
            petals = 5 if sunny else 10
            for j in range(petals):
                a = j * TAU / petals + 0.22
                p.leaf(
                    x,
                    y,
                    math.cos(a) * 12,
                    math.sin(a) * 9,
                    4 if sunny else 2.9,
                    ("f0bc4d", "edce64")[j % 2] if sunny else ("e8e4cd", "fff1d8")[j % 2],
                )
            p.oval(x, y, 4, 3.5, "a2793b")
            p.oval(x - 1, y - 1, 2.8, 1.8, "e3b057")
        elif kind == "flower_tulip":
            p.shape(
                [
                    (x - 7, y - 10),
                    (x - 4, y - 6),
                    (x, y - 13),
                    (x + 3, y - 7),
                    (x + 7, y - 11),
                    (x + 6, y - 1),
                    (x + 3, y + 3),
                    (x, y + 5),
                    (x - 5, y + 2),
                ],
                "ad5146",
            )
            p.leaf(x - 1, y + 3, -3, -11, 2, "d87c60", "eaa382")
        elif kind == "flower_rose":
            p.oval(x, y, 8, 6, "944951")
            for j in range(8):
                a = j * 2.4
                r = 6 - j * 0.67
                bx, by = x + r * math.cos(a), y + 0.72 * r * math.sin(a)
                p.oval(bx, by, 4 - j * 0.24, 3 - j * 0.18, ("c96a67", "9e4d57", "df8b79", "b85c61")[j % 4])
        elif kind == "flower_lavender":
            for j in range(11):
                p.leaf(
                    x,
                    y + 13 - j * 2.5,
                    (-1) ** j * (5 - j * 0.25),
                    -6,
                    2.5,
                    ("827092", "ad98b9", "776582", "a08aae")[j % 4],
                )
        else:  # Bell-shaped corollas hanging from the sides of one arching stem.
            for j in range(4):
                side = (-1) ** j
                bx, by = x + side * 8, y + j * 5
                p.stroke([(x, by + 4), (bx, by - 3), (bx + side * 2, by)], "698058")
                p.shape(
                    [
                        (bx - 2, by),
                        (bx + 2, by),
                        (bx + 3, by + 4),
                        (bx + 6, by + 8),
                        (bx + 2, by + 7),
                        (bx, by + 9),
                        (bx - 2, by + 7),
                        (bx - 5, by + 8),
                    ],
                    "788baa",
                )
                p.stroke([(bx, by + 1), (bx + 1, by + 5)], "aec0c7")
    p.finish()


def roofing(t):
    p = Print(t, "736b50")
    rng = random.Random(504)
    if t.name == "thatch":
        for _ in range(2600):
            x, y = rng.randrange(SIZE), rng.randrange(SIZE)
            length = rng.randrange(6, 19)
            c = rng.choice(("a88756", "b89964", "ceb27b", "867549", "d7c28e"))
            p.stroke([(x, y), (x - 1, y + length * 0.6), (x - 2, y + length)], c)
        for y in (23, 79):
            p.stroke([(0, y), (28, y + 1), (56, y), (84, y - 1), (112, y)], "86754f", 2)
    else:
        for row in range(6):
            for col in range(4):
                x = 28 * col + (row % 2) * 14
                y = round(row * SIZE / 6)
                c = rng.choice(("62727a", "77878b", "828b8a", "63767c"))
                # Rounded cut at the foot of each fish-scale slate.
                p.shape(
                    [
                        (x, y),
                        (x + 27, y),
                        (x + 27, y + 10),
                        (x + 22, y + 16),
                        (x + 15, y + 19),
                        (x + 11, y + 19),
                        (x + 4, y + 16),
                        (x, y + 10),
                    ],
                    c,
                )
                p.stroke([(x + 2, y + 11), (x + 6, y + 15), (x + 12, y + 17), (x + 16, y + 17)], "a6b1ad")
                p.stroke([(x + 26, y + 11), (x + 21, y + 16), (x + 16, y + 18)], "4a6069")
    p.finish()


def glass(t):
    p = Print(t, "c3d1bc")
    for y in range(SIZE):
        for x in range(SIZE):
            a, b = (2 * x + y) % 56, (2 * x - y) % 56
            lead = min(a, b, 56 - a, 56 - b)
            if lead < 2:
                c, opacity = "626e65", 0.8
            elif lead < 4:
                c, opacity = "b0bdaf", 0.54
            else:
                pane = ((2 * x + y) // 56 + (2 * x - y) // 56) % 4
                c = ("d8dec9", "c6d9cc", "cedbc6", "d4dbc4")[pane]
                opacity = 0.15 + 0.045 * (1 + math.cos(TAU * (x + y) / SIZE * 3))
            p.ink(x, y, c, opacity)
    p.finish()


def textiles(t):
    p = Print(t, "a09880")
    for y in range(SIZE):
        for x in range(SIZE):
            if t.name == "fabric":
                # Natural herringbone linen.
                twill = (x + (y if (x // 14) % 2 else -y)) % 7
                c = ("ac9f82", "b6a98f", "c9bc9d", "d5c8aa", "d5c8aa", "beaf92", "b4a589")[twill]
            elif t.name == "knit":
                xx, yy = x % 14, y % 14
                cable = min(abs(yy - (xx if xx < 7 else 14 - xx) * 1.35 - 2), 13)
                c = "c9b798" if cable < 2 else "b6a284" if cable < 4 else "9a8a73"
            elif t.name == "quilt":
                # Indigo and madder eight-point patchwork star surrounded by small calico squares.
                xx, yy = (x % 56 + 0.5) / 28 - 1, (y % 56 + 0.5) / 28 - 1
                a, b = sorted((abs(xx), abs(yy)))
                star = b < 0.76 - 0.43 * a or b < 1 - 1.8 * (b - a)
                light = (xx * yy > 0) != (abs(xx) > abs(yy))
                c = ("cc957c" if light else "994f4b") if star else ("f0d9b0" if light else "d1b78e")
                if b < 0.32:
                    c = "536c79" if light else "718b92"
                if (x + y) % 8 == 0 and abs(abs(xx) - abs(yy)) < 0.055:
                    c = "e5ccb1"
            else:
                xx, yy = abs(x + 0.5 - 56), abs(y + 0.5 - 56)
                frame = 56 - max(xx, yy)
                if frame < 2 or 4 <= frame < 6 or 13 < frame < 15:
                    c = "d4b083"
                elif frame < 13:
                    c = "a69069" if (int(xx + yy) // 4) % 2 else "425b60"
                else:
                    diamond = (xx + yy) % 23
                    c = "c49c66" if diamond < 2 else "994f42" if diamond < 9 else "ab6753"
                    if xx + yy < 23:
                        c = "cab184" if xx + yy < 5 or abs(xx - yy) < 2 else "52676a"
            p.ink(x, y, c)
    p.finish()


def metal(t):
    p = Print(t, "62706d")
    rng = random.Random(180)
    brass = t.name == "brass"
    palettes = ("9b884f", "a28e51", "ae9856", "b4a267") if brass else ("657173", "677575", "727d7d", "6f797b")
    for _ in range(2400):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        r = rng.uniform(1, 6)
        p.oval(x, y, r, r * 0.71, rng.choice(palettes))
        if r > 5.4:
            p.stroke([(x - r * 0.6, y + 1), (x, y + 2)], "c3b27b" if brass else "939a96")
    p.finish()


def terracotta(t):
    p = Print(t, "b56e50")
    # Glazed corner flourishes surround a small heraldic rosette on a fired-clay floor.
    for y in range(SIZE):
        for x in range(SIZE):
            lx, ly = x % 56, y % 56
            frame = min(lx, ly, 55 - lx, 55 - ly)
            if frame < 1:
                c = "886d56"
            elif frame < 4:
                c = "d6a27b"
            elif frame == 5:
                c = "aa6245"
            else:
                c = "b87957"
            p.ink(x, y, c)
    for x in (28, 84):
        for y in (28, 84):
            for a in range(8):
                angle = a * TAU / 8
                p.leaf(
                    x + math.cos(angle) * 4,
                    y + math.sin(angle) * 4,
                    math.cos(angle) * 13,
                    math.sin(angle) * 13,
                    3,
                    "e5bc8e" if a % 2 else "975c48",
                )
            p.oval(x, y, 4, 4, "e4bd91")
    p.finish()


def door(t):
    p = Print(t, "926c4f")
    for y in range(SIZE):
        for x in range(SIZE):
            seam = (x + 2) % 18
            grain = math.sin(x * 0.86 + math.sin(y * 0.08 + x * 0.25) * 1.6)
            c = "79583e" if seam < 2 else "a9835f" if grain > 0.68 else "977251"
            if min(x, 111 - x) < 5 or min(y, 111 - y) < 4:
                c = "6d5540"
            p.ink(x, y, c)
    for y in (20, 83):
        p.shape([(4, y - 2), (32, y - 2), (46, y), (32, y + 3), (4, y + 3)], "51554d")
        for x in (11, 26):
            p.oval(x, y, 1.9, 1.3, "9b9b85")
        for side in (-1, 1):
            p.stroke([(28, y), (33, y + side * 3), (34, y + side * 5), (31, y + side * 6)], "51554d", 2)
    p.oval(85, 54, 4, 4, "4e5047")
    p.oval(84, 53, 2, 2, "b9a574")
    p.finish()


def townscape(t):
    p = Print(t, "d7c69e")
    p.oval(78, 25, 12, 12, "eee0b6")
    for i in range(5):
        p.stroke([(8 + i * 17, 29 - i * 2), (15 + i * 17, 28 - i * 2), (20 + i * 17, 28 - i * 2)], "c9b795")
    p.shape(
        [(0, 59), (17, 53), (30, 54), (46, 46), (63, 49), (77, 42), (92, 46), (112, 39), (112, 92), (0, 92)], "a2a38a"
    )
    p.shape([(0, 69), (19, 62), (38, 66), (52, 57), (77, 62), (93, 55), (112, 57), (112, 92), (0, 92)], "808c77")
    rng = random.Random(171)
    for x, y, w in ((12, 74, 22), (33, 65, 20), (53, 71, 18), (74, 65, 19), (94, 72, 15)):
        top = y - rng.randrange(8, 13)
        p.rect(x, y, x + w, 89, "d9c7a0")
        p.shape([(x - 3, y), (x + w * 0.5, top), (x + w + 2, y)], "995f4a")
        p.stroke([(x + w * 0.5, top), (x + w + 2, y)], "6e5946")
        for wx in range(x + 4, x + w - 1, 6):
            p.rect(wx, y + 3, wx + 2, y + 7, "697168")
    p.rect(57, 41, 66, 74, "c9ba95")
    p.shape([(55, 42), (61.5, 27), (68, 42)], "596f6e")
    p.rect(60, 45, 63, 49, "657268")
    p.shape([(0, 85), (23, 79), (53, 84), (76, 78), (112, 83), (112, 112), (0, 112)], "637a70")
    for x in range(0, 112, 7):
        p.stroke([(x, 93 + round(2 * math.cos(x))), (x + 4, 93 + round(2 * math.cos(x)))], "9da391")
    for pos, c in enumerate(("65503d", "94754a", "c5a773", "e1c08b", "b0976e", "655844")):
        p.stroke([(pos, pos), (111 - pos, pos), (111 - pos, 111 - pos), (pos, 111 - pos), (pos, pos)], c)
    p.finish()


def hearth(t):
    p = Print(t, "433b34")
    rng = random.Random(625)
    for x, y in ((6, 81), (50, 86), (24, 98), (63, 97)):
        p.shape([(x, y), (x + 35, y - 5), (x + 39, y + 3), (x + 4, y + 8)], "694633")
        p.stroke([(x + 4, y + 1), (x + 25, y - 2)], "b56d3e", 2)
    for x, y, h, w in (
        (21, 89, 38, 11),
        (76, 89, 45, 14),
        (42, 90, 61, 15),
        (60, 87, 72, 18),
        (32, 94, 32, 11),
        (81, 91, 29, 8),
    ):
        lean = rng.randrange(-9, 9)
        for factor, c in ((1, "b95333"), (0.77, "e89449"), (0.53, "f6c575"), (0.29, "fce3a7")):
            a, b = w * factor, h * factor
            p.shape(
                [
                    (x - a, y),
                    (x - a * 0.85, y - b * 0.35),
                    (x - a * 0.2, y - b * 0.62),
                    (x + lean, y - b),
                    (x + a * 0.57, y - b * 0.65),
                    (x + a * 0.36, y - b * 0.45),
                    (x + a, y - b * 0.22),
                    (x + a * 0.6, y),
                ],
                c,
            )
    for _ in range(12):
        x, y = rng.randrange(29, 84), rng.randrange(15, 56)
        p.oval(x, y, 1.1, 2.3, "e89449")
    p.finish(emission={"b95333": 0.32, "e89449": 0.67, "f6c575": 0.87, "fce3a7": 1.0, "b56d3e": 0.25})


def cloud(t):
    p = Print(t, "d6d8cb")
    rng = random.Random(780)
    for _ in range(68):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        radius = rng.uniform(8, 20)
        p.oval(x, y, radius, radius * 0.48, "bcc9c2")
        p.oval(x, y - 2, radius, radius * 0.45, "dce0cf")
        p.oval(x - 2, y - 3, radius * 0.76, radius * 0.32, "e9e8d6")
    p.finish()


def amber(t):
    p = Print(t, "b8853f")
    rng = random.Random(840)
    sites = [(x * 16 + rng.uniform(0, 16), y * 28 + rng.uniform(0, 28)) for y in range(4) for x in range(7)]
    tones = ("a96e34", "c89448", "d3a257", "e2b36b", "f4ca7e", "edbb67")
    for y in range(SIZE):
        for x in range(SIZE):
            distances = sorted(
                (abs((x - cx + 56) % 112 - 56) * 0.74 + abs((y - cy + 56) % 112 - 56), i)
                for i, (cx, cy) in enumerate(sites)
            )
            (d, site), (other, _) = distances[:2]
            c = "f4cf86" if other - d < 1.05 else tones[site % len(tones)]
            p.ink(x, y, c)
    p.finish(emission={c: 0.59 for c in (*tones, "f4cf86")})


def pumpkin(t):
    p = Print(t, "b36c3e")
    rng = random.Random(845)
    for y in range(SIZE):
        for x in range(SIZE):
            phase = x / 28 + 0.05 * math.sin(TAU * y / SIZE) + 0.036 * math.cos(TAU * (x + y) / SIZE)
            f = phase % 1
            c = "92633c" if f < 0.15 else "b17a44" if f < 0.32 else "d49c5b" if f < 0.7 else "bd874b"
            p.ink(x, y, c)
    for _ in range(160):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        p.stroke([(x, y), (x, y + rng.randrange(1, 5))], rng.choice(("c99658", "ba894f")))
    p.finish()


PAINTERS = {}
for painter, names in (
    (ground, "grass_top grass_side dirt"),
    (rock, "stone island_rock"),
    (sand, "sand"),
    (paving, "path cobble"),
    (orchard, "leaves leaves_blossom leaves_autumn hedge leaf_dark"),
    (trunk, "log_side log_top"),
    (flowers, "tall_grass flower_daisy flower_tulip flower_sunny flower_lavender flower_rose flower_bluebell"),
    (roofing, "shingles thatch"),
    (glass, "glass"),
    (textiles, "fabric knit quilt rug"),
    (metal, "metal brass"),
    (terracotta, "terracotta"),
    (door, "door"),
    (townscape, "painting"),
    (hearth, "fire"),
    (cloud, "cloud"),
    (amber, "crystal"),
    (pumpkin, "pumpkin"),
):
    PAINTERS.update(dict.fromkeys(names.split(), painter))
