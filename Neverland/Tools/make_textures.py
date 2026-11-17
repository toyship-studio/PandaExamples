#!/usr/bin/env python3
"""Paints the block atlases of Neverland: albedo (sRGB, alpha for leaves, flowers and glass) and
glow (sRGB), and the C++ header that names the tiles.

    python3 Tools/make_textures.py

Every tile is painted by code from noise and simple shapes, in one soft style: warm light,
gentle variation, no pixel art. A material that tiles (planks, plaster, roof, grass) is seamless
inside its tile, so a wall of many blocks reads as one wall, not as a grid of cubes. Paintable
materials are light: the paint of a block is multiplied over them.

A tile painted by hand or by an image model takes the place of the one painted here: a picture
named after the tile in Tools/tiles (planks_warm.png, flower_rose.png — any size, square; png,
jpg or webp) is scaled to the tile and goes into the atlas instead. The names are those of the
@tile functions below. A material must tile seamlessly: the shapes an edge cuts have to go on at
the opposite edge; the slight step of tone an image model leaves between two opposite edges is
taken out here (close_seam). A plant or leaves bring their own transparency in a png, and only
where they are there matters: the color of the clear part of such a picture (its white or black
background) is not taken (bleed). Other files of the folder — notes on how a picture was made —
are not read. (The pictures are read with `sips`, which macOS has.)

A material that takes paint (PAINTED) gets a twin in the atlas, `<tile>_paint`: its light and dark
without its colors — the relief of the boards, the joints of the bricks — near white. A painted
block is drawn with the twin times the paint, so it has the color of the paint whatever the
color of the material is, and an unpainted one is the picture as it is.

The atlas is COLUMNS x ROWS cells of CELL pixels; a tile is INNER pixels in the middle of its cell
and the gutter around it repeats the tile (the mip levels do not bleed the neighbours in).
"""
import math
import os
import random
import struct
import subprocess
import tempfile
import zlib

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEXTURES = os.path.join(PROJECT, "Assets", "Textures")
PICTURES = os.path.join(PROJECT, "Tools", "tiles")  # tiles painted outside of this file
HEADER = os.path.join(PROJECT, "Scripts", "Neverland", "src", "Generated", "AtlasTiles.hpp")

COLUMNS, ROWS = 16, 8
CELL = 128
GUTTER = 8
W = CELL - 2 * GUTTER  # 112: the painted size of a tile


# ------------------------------------------------------------------ helpers

def clamp(v, lo=0.0, hi=1.0):
    return lo if v < lo else hi if v > hi else v


def lerp(a, b, t):
    return a + (b - a) * t


def mix(c1, c2, t):
    return (c1[0] + (c2[0] - c1[0]) * t, c1[1] + (c2[1] - c1[1]) * t, c1[2] + (c2[2] - c1[2]) * t)


def scale(c, k):
    return (c[0] * k, c[1] * k, c[2] * k)


def hexc(text):
    v = int(text.lstrip("#"), 16)
    return ((v >> 16 & 255) / 255.0, (v >> 8 & 255) / 255.0, (v & 255) / 255.0)


def smooth(t):
    return t * t * (3.0 - 2.0 * t)


class Field:
    """Tileable noise fields of the size of a tile."""

    @staticmethod
    def value(seed, period):
        rnd = random.Random(seed)
        lattice = [[rnd.random() for _ in range(period)] for _ in range(period)]
        axis = []
        for i in range(W):
            f = i * period / W
            i0 = int(f) % period
            axis.append((i0, (i0 + 1) % period, smooth(f - int(f))))
        out = [0.0] * (W * W)
        for y in range(W):
            y0, y1, sy = axis[y]
            row0, row1 = lattice[y0], lattice[y1]
            base = y * W
            for x in range(W):
                x0, x1, sx = axis[x]
                a = row0[x0] + (row0[x1] - row0[x0]) * sx
                b = row1[x0] + (row1[x1] - row1[x0]) * sx
                out[base + x] = a + (b - a) * sy
        return out

    @staticmethod
    def fbm(seed, periods=(4, 8, 16, 32), gain=0.5):
        total = [0.0] * (W * W)
        amp, norm = 1.0, 0.0
        for i, p in enumerate(periods):
            f = Field.value(seed * 31 + i * 7, p)
            for k in range(W * W):
                total[k] += f[k] * amp
            norm += amp
            amp *= gain
        return [v / norm for v in total]

    @staticmethod
    def cells(seed, grid, jitter=0.85):
        """Worley noise: per pixel (F1, F2, cell id) over `grid` x `grid` jittered points."""
        rnd = random.Random(seed)
        pts = [[(rnd.random() * jitter + (1 - jitter) / 2, rnd.random() * jitter + (1 - jitter) / 2) for _ in range(grid)] for _ in range(grid)]
        out = []
        cs = W / grid
        for y in range(W):
            gy = y / cs
            cy = int(gy)
            for x in range(W):
                gx = x / cs
                cx = int(gx)
                f1, f2, best = 9.0, 9.0, 0
                for oy in (-1, 0, 1):
                    yy = cy + oy
                    py = yy % grid
                    for ox in (-1, 0, 1):
                        xx = cx + ox
                        px = xx % grid
                        p = pts[py][px]
                        dx = xx + p[0] - gx
                        dy = yy + p[1] - gy
                        d = math.sqrt(dx * dx + dy * dy)
                        if d < f1:
                            f2, f1, best = f1, d, py * grid + px
                        elif d < f2:
                            f2 = d
                out.append((f1, f2, best))
        return out


class Tile:
    def __init__(self, name, tiling=True):
        self.name = name
        # What the gutter repeats: the tile (True), the tile along the row and the edge above and
        # below ("x": turf from the side is grass above and earth below), the edge (False).
        self.tiling = tiling
        self.rgb = [(1.0, 1.0, 1.0)] * (W * W)
        self.alpha = [1.0] * (W * W)
        self.height = [0.5] * (W * W)
        self.glow = [(0.0, 0.0, 0.0)] * (W * W)
        self.bump = 2.0  # the relief of the tile (height, bump): kept by the painters, read by nothing since the blocks lost their normal map

    def fill(self, fn):
        """fn(x, y, k) -> (rgb, height)"""
        for y in range(W):
            for x in range(W):
                k = y * W + x
                c, h = fn(x, y, k)
                self.rgb[k] = c
                self.height[k] = h


TILES = []

# The tiles that take paint: every one gets a twin for the paint (paint_twin). Nature stays as it
# is, and so does what is a picture of many colors (a quilt, a rug) or a color itself (brass).
PAINTED = (
    "planks_light", "planks_warm", "planks_dark", "planks_white", "panel_vertical", "plaster", "brick", "brick_white",
    "stone_brick", "roof_tiles", "roof_light", "shingles", "thatch", "floor_tiles", "checker_tiles", "marble",
    "smooth_stone", "glass", "cloud", "fabric", "knit", "terracotta", "metal",
    "door",  # the sides of the door (Tools/make_models.py): a door is painted too
)


def tile(name, tiling=True):
    def register(fn):
        TILES.append((name, tiling, fn))
        return fn

    return register


# ------------------------------------------------------------------ nature

GRASS = hexc("#79b04f")
GRASS_DARK = hexc("#4f8a3b")
GRASS_LIGHT = hexc("#a6cf66")
DIRT = hexc("#8a6447")
DIRT_DARK = hexc("#6b4a34")


@tile("grass_top")
def _(t):
    n = Field.fbm(11, (4, 8, 16, 28))
    d = Field.fbm(12, (14, 28, 56))
    rnd = random.Random(13)
    specks = set()
    for _ in range(26):
        x, y = rnd.randrange(W), rnd.randrange(W)
        col = rnd.choice([hexc("#fff8e6"), hexc("#ffe27a"), hexc("#ffc2d6")])
        for dy in (0, 1):
            for dx in (0, 1):
                specks.add((((y + dy) % W) * W + (x + dx) % W, col))
    speck = dict(specks)

    def f(x, y, k):
        v = n[k]
        c = mix(GRASS_DARK, GRASS, smooth(clamp(v * 1.4 - 0.15)))
        c = mix(c, GRASS_LIGHT, clamp((d[k] - 0.55) * 2.2))
        if k in speck:
            c = mix(c, speck[k], 0.85)
        return c, v * 0.6 + d[k] * 0.4

    t.fill(f)
    t.bump = 1.5


@tile("grass_side", "x")
def _(t):
    n = Field.fbm(21, (4, 8, 16, 28))
    edge = Field.value(22, 14)
    d = Field.fbm(23, (8, 16, 32))

    def f(x, y, k):
        e = 0.28 + (edge[x] - 0.5) * 0.18 + math.sin(x * 0.55) * 0.03
        ty = y / W
        if ty < e:
            c = mix(GRASS_DARK, GRASS, clamp(n[k] * 1.3 - 0.1))
            return c, 0.7 + n[k] * 0.2
        shade = clamp((ty - e) * 6.0)
        c = mix(DIRT, DIRT_DARK, clamp(d[k] * 1.2 - 0.2))
        c = mix(scale(c, 0.78), c, shade)
        return c, 0.35 + d[k] * 0.3

    t.fill(f)


@tile("dirt")
def _(t):
    d = Field.fbm(31, (6, 12, 24, 48))
    peb = Field.cells(32, 9)

    def f(x, y, k):
        c = mix(DIRT_DARK, DIRT, clamp(d[k] * 1.3 - 0.1))
        f1, f2, cid = peb[k]
        if cid % 5 == 0 and f1 < 0.22:
            c = mix(c, hexc("#a08a76"), 0.6)
            return c, 0.8
        return c, d[k] * 0.6

    t.fill(f)


@tile("stone")
def _(t):
    cel = Field.cells(41, 5)
    n = Field.fbm(42, (8, 16, 32))

    def f(x, y, k):
        f1, f2, cid = cel[k]
        edge = clamp((f2 - f1) * 5.0)
        base = 0.58 + ((cid * 37) % 11) / 110.0
        c = (base * 0.98, base, base * 1.04)
        c = scale(c, 0.82 + n[k] * 0.3)
        c = mix(scale(c, 0.6), c, smooth(edge))
        return c, edge * 0.7 + n[k] * 0.3

    t.fill(f)


@tile("island_rock")
def _(t):
    n = Field.fbm(51, (4, 8, 16, 32))
    w = Field.value(52, 7)
    bands = [hexc("#b98a6a"), hexc("#a8735a"), hexc("#c99e78"), hexc("#9a6b55"), hexc("#d4ad86"), hexc("#8f6150")]

    def f(x, y, k):
        yy = y / W * 6.0 + (w[k] - 0.5) * 1.2 + n[k] * 0.5
        i = int(math.floor(yy)) % 6
        fr = yy - math.floor(yy)
        c = mix(bands[i], bands[(i + 1) % 6], smooth(clamp((fr - 0.8) * 5.0)))
        c = scale(c, 0.85 + n[k] * 0.25)
        groove = 1.0 - clamp(abs(fr - 0.02) * 12.0)
        c = mix(c, scale(c, 0.7), groove * 0.5)
        return c, n[k] * 0.6 + (1 - groove) * 0.4

    t.fill(f)


@tile("sand")
def _(t):
    n = Field.fbm(61, (8, 16, 32, 56))

    def f(x, y, k):
        c = mix(hexc("#d9c49a"), hexc("#efe2bf"), clamp(n[k] * 1.4 - 0.2))
        return c, n[k] * 0.4

    t.fill(f)
    t.bump = 1.0


@tile("path")
def _(t):
    cel = Field.cells(71, 4, 0.7)
    n = Field.fbm(72, (8, 16, 32))

    def f(x, y, k):
        f1, f2, cid = cel[k]
        edge = clamp((f2 - f1) * 4.0)
        tone = [hexc("#b8ad98"), hexc("#a99f8a"), hexc("#c7bca5"), hexc("#9e9583")][cid % 4]
        c = scale(tone, 0.85 + n[k] * 0.3)
        c = mix(hexc("#7f7462"), c, smooth(clamp(edge * 1.6)))
        return c, smooth(edge) * 0.8 + n[k] * 0.2

    t.fill(f)
    t.bump = 3.0


def leaves(seed, greens, flowers=None, flower_share=0.0, coverage=0.86):
    def paint(t):
        rnd = random.Random(seed)
        acc = [None] * (W * W)
        hei = [0.0] * (W * W)
        for _ in range(300):
            cx, cy = rnd.random() * W, rnd.random() * W
            r = 5.0 + rnd.random() * 7.0
            ang = rnd.random() * math.pi
            col = rnd.choice(greens)
            lit = 0.8 + rnd.random() * 0.4
            is_flower = flowers is not None and rnd.random() < flower_share
            if is_flower:
                col = rnd.choice(flowers)
                r *= 0.6
            ca, sa = math.cos(ang), math.sin(ang)
            for oy in range(-int(r) - 1, int(r) + 2):
                for ox in range(-int(r) - 1, int(r) + 2):
                    px, py = int(cx + ox) % W, int(cy + oy) % W
                    u = (ox * ca + oy * sa) / r
                    v = (-ox * sa + oy * ca) / (r * (0.55 if not is_flower else 1.0))
                    dd = u * u + v * v
                    if dd > 1.0:
                        continue
                    k = py * W + px
                    hgt = (1.0 - dd) * lit
                    if hgt >= hei[k] * 0.98:
                        hei[k] = hgt
                        shade = 0.72 + 0.28 * (1.0 - dd) - 0.12 * u
                        acc[k] = scale(col, shade * lit)
        mean = [0.0, 0.0, 0.0]
        count = 0
        for k in range(W * W):
            if acc[k] is not None:
                mean[0] += acc[k][0]
                mean[1] += acc[k][1]
                mean[2] += acc[k][2]
                count += 1
        mean = (mean[0] / count, mean[1] / count, mean[2] / count)
        for k in range(W * W):
            if acc[k] is None:
                t.rgb[k] = mean
                t.alpha[k] = 0.0
                t.height[k] = 0.0
            else:
                t.rgb[k] = acc[k]
                t.alpha[k] = 1.0
                t.height[k] = hei[k]
        t.bump = 3.0

    return paint


tile("leaves")(leaves(81, [hexc("#5d9c45"), hexc("#6fae4f"), hexc("#4c8a3e"), hexc("#86bf5c")]))
tile("leaves_blossom")(leaves(82, [hexc("#f2b7c9"), hexc("#f6c8d6"), hexc("#e9a3bb"), hexc("#fbdbe4")], [hexc("#ffffff"), hexc("#fff0f5")], 0.25))
tile("leaves_autumn")(leaves(83, [hexc("#e48a3c"), hexc("#f0a94a"), hexc("#d4673a"), hexc("#f3c25b")]))
tile("hedge")(leaves(84, [hexc("#4f8f3f"), hexc("#5f9f48"), hexc("#457f37"), hexc("#6aa652")], coverage=1.0))


@tile("log_side")
def _(t):
    n = Field.fbm(91, (4, 8, 16))
    s = Field.value(92, 28)

    def f(x, y, k):
        streak = abs(math.sin((x / W) * math.pi * 14 + s[k] * 3.0 + n[k] * 2.0))
        c = mix(hexc("#5e4330"), hexc("#7d5b40"), streak)
        c = scale(c, 0.85 + n[k] * 0.3)
        return c, streak * 0.8 + n[k] * 0.2

    t.fill(f)
    t.bump = 3.0


@tile("log_top", tiling=False)
def _(t):
    n = Field.fbm(101, (4, 8))

    def f(x, y, k):
        dx, dy = (x + 0.5) / W - 0.5, (y + 0.5) / W - 0.5
        r = math.sqrt(dx * dx + dy * dy) * 2.0
        if r > 0.86:
            return hexc("#5e4330"), 0.6
        ring = 0.5 + 0.5 * math.sin(r * 26.0 + n[k] * 3.0)
        c = mix(hexc("#c79a68"), hexc("#a77a4e"), ring * 0.7)
        return c, 0.4 + ring * 0.2

    t.fill(f)


def sprite_cross(seed, draw):
    """A sprite for a cross shape (grass, flowers): transparent, standing on the bottom edge."""

    def paint(t):
        t.tiling = False
        canvas = [None] * (W * W)
        hei = [0.0] * (W * W)

        def put(x, y, c, h=0.5):
            if 0 <= x < W and 0 <= y < W:
                k = y * W + x
                canvas[k] = c
                hei[k] = h

        def disc(cx, cy, r, c, shade=True):
            for oy in range(-int(r) - 1, int(r) + 2):
                for ox in range(-int(r) - 1, int(r) + 2):
                    dd = (ox * ox + oy * oy) / (r * r)
                    if dd <= 1.0:
                        put(int(cx + ox), int(cy + oy), scale(c, 1.0 - 0.25 * dd if shade else 1.0), 1.0 - dd)

        def stem(x0, y0, x1, y1, c, width=2):
            steps = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
            for i in range(steps):
                tt = i / max(1, steps - 1)
                x = x0 + (x1 - x0) * tt
                y = y0 + (y1 - y0) * tt
                for wdt in range(width):
                    put(int(x) + wdt, int(y), c, 0.6)

        draw(random.Random(seed), put, disc, stem)
        colors = [c for c in canvas if c is not None]
        mean = tuple(sum(c[i] for c in colors) / len(colors) for i in range(3))
        for k in range(W * W):
            if canvas[k] is None:
                t.rgb[k] = mean
                t.alpha[k] = 0.0
                t.height[k] = 0.0
            else:
                t.rgb[k] = canvas[k]
                t.alpha[k] = 1.0
                t.height[k] = hei[k]
        t.bump = 1.0

    return paint


def draw_grass(rnd, put, disc, stem):
    for _ in range(26):
        x0 = rnd.randrange(8, W - 8)
        h = rnd.randrange(30, 92)
        lean = rnd.uniform(-14, 14)
        col = rnd.choice([hexc("#6fae4f"), hexc("#86bf5c"), hexc("#5d9c45"), hexc("#9ccc6a")])
        for i in range(h):
            tt = i / h
            x = x0 + lean * tt * tt
            width = 3 if tt < 0.6 else 2 if tt < 0.85 else 1
            for wdt in range(width):
                put(int(x) + wdt, W - 1 - i, scale(col, 0.75 + 0.35 * tt), 0.5)


tile("tall_grass", False)(sprite_cross(111, draw_grass))


def flower(petal, center, petals=6, size=11, tall=(58, 80), count=3, kind="round"):
    def draw(rnd, put, disc, stem):
        for i in range(count):
            x = int(W * (0.22 + 0.56 * i / max(1, count - 1))) + rnd.randrange(-6, 6)
            h = rnd.randrange(*tall)
            top = W - 1 - h
            stem(x, W - 1, x + rnd.randrange(-4, 5), top, hexc("#5d9c45"), 3)
            leaf_y = W - 1 - h // 3
            for s in (-1, 1):
                for j in range(9):
                    put(x + s * j, leaf_y - j // 2, hexc("#6fae4f"), 0.5)
                    put(x + s * j, leaf_y - j // 2 + 1, hexc("#5d9c45"), 0.5)
            cx = x + 1
            if kind == "round":
                for p in range(petals):
                    a = p / petals * math.tau + rnd.random() * 0.3
                    disc(cx + math.cos(a) * size * 0.65, top + math.sin(a) * size * 0.65, size * 0.55, petal)
                disc(cx, top, size * 0.38, center)
            elif kind == "tulip":
                for oy in range(-size, 4):
                    width = int(size * 0.75 * math.sqrt(max(0.0, 1 - (oy / size) ** 2)))
                    for ox in range(-width, width + 1):
                        put(cx + ox, top + oy, scale(petal, 0.85 + 0.25 * (abs(ox) / max(1, width))), 0.8)
                for ox in (-width // 2, 0, width // 2):
                    put(cx + ox, top - size, scale(petal, 1.1), 0.9)
            elif kind == "spike":
                for j in range(26):
                    disc(cx + math.sin(j * 1.3) * 2.0, top + j * 1.4 - 8, 3.2 - j * 0.07, mix(petal, center, j / 30))
            elif kind == "bell":
                for j in range(3):
                    bx, by = cx + (j - 1) * 9, top + 6 + abs(j - 1) * 6
                    stem(cx, top, bx, by - 4, hexc("#5d9c45"), 1)
                    disc(bx, by, 5.2, petal)
                    disc(bx, by + 4, 3.0, scale(petal, 0.8))

    return draw


tile("flower_daisy", False)(sprite_cross(121, flower(hexc("#fffaf0"), hexc("#ffd34d"), 8, 9)))
tile("flower_tulip", False)(sprite_cross(122, flower(hexc("#ef5b6b"), hexc("#ffd34d"), kind="tulip", size=12)))
tile("flower_sunny", False)(sprite_cross(123, flower(hexc("#ffcd3a"), hexc("#8a5a2b"), 12, 11)))
tile("flower_lavender", False)(sprite_cross(124, flower(hexc("#9b7fd6"), hexc("#c7b4f2"), kind="spike", count=4)))
tile("flower_rose", False)(sprite_cross(125, flower(hexc("#f48fb1"), hexc("#d9577f"), 7, 10)))
tile("flower_bluebell", False)(sprite_cross(126, flower(hexc("#7fa7f0"), hexc("#7fa7f0"), kind="bell")))


# ------------------------------------------------------------------ building

def planks(seed, light, dark, boards=4, vertical=False):
    def paint(t):
        n = Field.fbm(seed, (4, 8, 16))
        g = Field.value(seed + 1, 28)
        rnd = random.Random(seed + 2)
        offsets = [rnd.random() for _ in range(boards)]
        tones = [0.88 + rnd.random() * 0.18 for _ in range(boards)]

        def f(x, y, k):
            a, b = (y, x) if vertical else (x, y)
            board = int(b * boards / W)
            fb = b * boards / W - board
            u = (a / W + offsets[board]) % 1.0
            seam_end = abs(u - 0.5) < 0.006
            grain = 0.5 + 0.5 * math.sin((fb * 3.0 + g[k] * 1.4 + n[k]) * math.pi * 6.0)
            c = mix(dark, light, 0.55 + grain * 0.3 + (n[k] - 0.5) * 0.4)
            c = scale(c, tones[board])
            seam = 1.0 - clamp(min(fb, 1.0 - fb) * 18.0)
            if seam_end:
                seam = 1.0
            c = mix(c, scale(dark, 0.6), seam * 0.75)
            return c, 0.8 - seam * 0.6 + grain * 0.1

        t.fill(f)
        t.bump = 2.5

    return paint


tile("planks_light")(planks(201, hexc("#f2dcb3"), hexc("#d4b080")))
tile("planks_warm")(planks(202, hexc("#d9a46c"), hexc("#a8713f")))
tile("planks_dark")(planks(203, hexc("#8b5e3c"), hexc("#5c3a24")))
tile("planks_white")(planks(204, hexc("#f7f3ec"), hexc("#ddd6ca")))
tile("panel_vertical")(planks(205, hexc("#f4efe6"), hexc("#d8cfbf"), 5, True))


@tile("plaster")
def _(t):
    n = Field.fbm(211, (4, 8, 16, 32))
    m = Field.fbm(212, (16, 32, 56))

    def f(x, y, k):
        v = 0.9 + (n[k] - 0.5) * 0.08 + (m[k] - 0.5) * 0.05
        c = (v, v * 0.985, v * 0.955)
        return c, n[k] * 0.5 + m[k] * 0.3

    t.fill(f)
    t.bump = 0.8


def bricks(seed, base, mortar, rows=6, columns=3, variation=0.12, mortar_width=0.07):
    def paint(t):
        n = Field.fbm(seed, (8, 16, 32))
        rnd = random.Random(seed + 1)
        tones = {}

        def f(x, y, k):
            r = y * rows / W
            row = int(r)
            fr = r - row
            cc = x * columns / W + (0.5 if row % 2 else 0.0)
            col = int(cc) % columns
            fc = cc - int(cc)
            key = (row, col)
            if key not in tones:
                tones[key] = 1.0 + (rnd.random() - 0.5) * variation * 2
            mx = min(fr, 1 - fr) * rows / 1.0
            my = min(fc, 1 - fc) * columns / 1.0
            edge = min(mx / rows * 6.0, my / columns * 6.0)
            m = 1.0 - smooth(clamp((edge - mortar_width) * 12.0))
            c = scale(base, tones[key] * (0.88 + n[k] * 0.24))
            c = mix(c, mortar, m)
            return c, (1.0 - m) * 0.8 + n[k] * 0.2

        t.fill(f)
        t.bump = 3.0

    return paint


tile("brick")(bricks(221, hexc("#d98c6f"), hexc("#efe4d6")))
tile("brick_white")(bricks(222, hexc("#f1ece4"), hexc("#d9d1c4"), variation=0.05))
tile("stone_brick")(bricks(223, hexc("#b9b5ad"), hexc("#8f8a82"), rows=4, columns=2, variation=0.08))


@tile("cobble")
def _(t):
    cel = Field.cells(231, 5, 0.75)
    n = Field.fbm(232, (8, 16, 32))

    def f(x, y, k):
        f1, f2, cid = cel[k]
        edge = clamp((f2 - f1) * 4.5)
        tone = 0.62 + ((cid * 53) % 13) / 60.0
        c = (tone, tone * 0.98, tone * 0.95)
        c = scale(c, 0.85 + n[k] * 0.25)
        c = mix(scale(c, 0.45), c, smooth(clamp(edge * 2.0)))
        return c, smooth(clamp(edge * 2.0)) * 0.8 + n[k] * 0.2

    t.fill(f)
    t.bump = 3.5


def roof(seed, base, rows=5, columns=4):
    def paint(t):
        n = Field.fbm(seed, (8, 16, 32))
        rnd = random.Random(seed + 1)
        tones = {}

        def f(x, y, k):
            r = y * rows / W
            row = int(r)
            fr = r - row
            cc = x * columns / W + (0.5 if row % 2 else 0.0)
            col = int(cc) % columns
            fc = cc - int(cc)
            key = (row, col)
            if key not in tones:
                tones[key] = 0.9 + rnd.random() * 0.2
            # A tile is a rounded tongue: its lower edge is an arc, the upper part hides under the row above.
            arc = 0.82 - 0.35 * (2 * fc - 1) ** 2
            inside = fr < arc
            side = min(fc, 1 - fc)
            c = scale(base, tones[key] * (0.85 + n[k] * 0.25))
            shade = 0.75 + 0.25 * smooth(clamp(side * 6.0))
            c = scale(c, shade * (1.0 - 0.25 * fr))
            if not inside:
                c = scale(base, 0.55)
            hh = (0.4 + fr * 0.5) * (1.0 if inside else 0.1)
            return c, hh

        t.fill(f)
        t.bump = 3.0

    return paint


tile("roof_tiles")(roof(241, hexc("#d9734e")))
tile("roof_light")(roof(242, hexc("#f2ece2")))


@tile("shingles")
def _(t):
    n = Field.fbm(251, (8, 16, 32))
    rnd = random.Random(252)
    tones = {}

    def f(x, y, k):
        rows = 6
        r = y * rows / W
        row = int(r)
        fr = r - row
        cc = x * 5 / W + (0.5 if row % 2 else 0.0) + rnd.random() * 0.0
        col = int(cc) % 5
        fc = cc - int(cc)
        key = (row, col)
        if key not in tones:
            tones[key] = 0.85 + random.Random(row * 97 + col).random() * 0.25
        edge = min(fc, 1 - fc)
        c = scale(hexc("#6f7f95"), tones[key] * (0.88 + n[k] * 0.24))
        c = scale(c, 0.7 + 0.3 * smooth(clamp(edge * 10.0)))
        c = scale(c, 1.05 - 0.3 * fr)
        return c, 0.3 + 0.6 * fr

    t.fill(f)
    t.bump = 2.5


@tile("thatch")
def _(t):
    n = Field.fbm(261, (4, 8, 16))
    s = Field.value(262, 56)

    def f(x, y, k):
        strand = 0.5 + 0.5 * math.sin(x * 0.9 + s[k] * 6.0 + n[k] * 3.0)
        layer = (y * 4 / W) % 1.0
        c = mix(hexc("#b88b45"), hexc("#e2c27a"), strand * 0.7 + n[k] * 0.3)
        c = scale(c, 1.05 - 0.35 * layer)
        return c, strand * 0.5 + (1 - layer) * 0.5

    t.fill(f)
    t.bump = 3.0


def grid_tiles(seed, base, grout, count=4, variation=0.04, glaze=0.0):
    def paint(t):
        n = Field.fbm(seed, (8, 16, 32))
        rnd = random.Random(seed + 1)
        tones = [[1.0 + (rnd.random() - 0.5) * variation * 2 for _ in range(count)] for _ in range(count)]

        def f(x, y, k):
            fx, fy = x * count / W, y * count / W
            ix, iy = int(fx), int(fy)
            ex, ey = min(fx - ix, 1 - fx + ix), min(fy - iy, 1 - fy + iy)
            e = min(ex, ey)
            g = 1.0 - smooth(clamp((e - 0.03) * 25.0))
            c = scale(base, tones[iy % count][ix % count] * (0.96 + n[k] * 0.08))
            c = mix(c, grout, g)
            return c, (1 - g) * 0.8

        t.fill(f)
        t.bump = 2.0

    return paint


tile("floor_tiles")(grid_tiles(271, hexc("#f4f1ea"), hexc("#c9c2b5")))
tile("checker_tiles")(grid_tiles(272, hexc("#f4f1ea"), hexc("#c9c2b5"), 2, 0.02))


@tile("marble")
def _(t):
    n = Field.fbm(281, (4, 8, 16, 32))
    m = Field.fbm(282, (2, 4, 8))

    def f(x, y, k):
        vein = abs(math.sin((x / W * 3.0 + y / W * 2.0 + n[k] * 2.6 + m[k]) * math.pi * 2.0))
        v = 1.0 - (1.0 - smooth(clamp(vein * 8.0))) * 0.35
        c = scale((0.96, 0.95, 0.94), v * (0.97 + m[k] * 0.06))
        return c, v * 0.3

    t.fill(f)
    t.bump = 0.5


@tile("smooth_stone")
def _(t):
    n = Field.fbm(291, (8, 16, 32, 56))

    def f(x, y, k):
        v = 0.8 + (n[k] - 0.5) * 0.12
        return (v, v, v * 0.98), n[k] * 0.3

    t.fill(f)
    t.bump = 0.6


@tile("glass")
def _(t):
    n = Field.fbm(301, (2, 4, 8))

    def f(x, y, k):
        streak = 0.5 + 0.5 * math.sin((x + y) / W * math.pi * 3.0 + n[k] * 2.0)
        c = mix((0.86, 0.94, 1.0), (1.0, 1.0, 1.0), streak)
        return c, 0.5

    t.fill(f)
    for k in range(W * W):
        x = k % W
        y = k // W
        e = min(x, y, W - 1 - x, W - 1 - y)
        t.alpha[k] = 0.18 + (0.25 if e < 3 else 0.0) + n[k] * 0.06
    t.bump = 0.0


@tile("fabric")
def _(t):
    n = Field.fbm(311, (8, 16, 32))

    def f(x, y, k):
        weave = (0.5 + 0.5 * math.sin(x * 1.6)) * (0.5 + 0.5 * math.sin(y * 1.6 + math.pi * ((x // 4) % 2)))
        v = 0.86 + weave * 0.1 + (n[k] - 0.5) * 0.06
        return (v, v * 0.99, v * 0.97), weave * 0.6 + n[k] * 0.2

    t.fill(f)
    t.bump = 1.5


@tile("knit")
def _(t):
    def f(x, y, k):
        cx = (x % 8) / 8.0
        cy = (y % 10) / 10.0
        v_shape = abs(cx - 0.5) * 2.0
        stitch = smooth(clamp(1.0 - abs(cy - v_shape * 0.6 - 0.2) * 3.0))
        v = 0.78 + stitch * 0.2
        return (v, v * 0.99, v * 0.98), stitch

    t.fill(f)
    t.bump = 2.5


@tile("quilt")
def _(t):
    patches = [hexc("#f6c5c9"), hexc("#fbe3b5"), hexc("#c9e2c4"), hexc("#c6d8f2"), hexc("#f3d6ea"), hexc("#fff4e4")]
    rnd = random.Random(321)
    tone = [[rnd.choice(patches) for _ in range(4)] for _ in range(4)]
    n = Field.fbm(322, (8, 16, 32))

    def f(x, y, k):
        fx, fy = x * 4 / W, y * 4 / W
        ix, iy = int(fx), int(fy)
        e = min(fx - ix, 1 - fx + ix, fy - iy, 1 - fy + iy)
        stitch = 1.0 - smooth(clamp((e - 0.04) * 30.0))
        c = scale(tone[iy][ix], 0.95 + n[k] * 0.08)
        c = mix(c, hexc("#ffffff"), stitch * 0.5)
        puff = smooth(clamp(e * 4.0))
        return scale(c, 0.9 + puff * 0.1), puff * 0.8

    t.fill(f)
    t.bump = 2.0


@tile("metal")
def _(t):
    n = Field.fbm(331, (8, 16, 32))

    def f(x, y, k):
        v = 0.26 + n[k] * 0.08
        return (v, v * 0.98, v * 0.96), n[k] * 0.2

    t.fill(f)
    t.bump = 0.5


@tile("brass")
def _(t):
    n = Field.fbm(341, (8, 16, 32))

    def f(x, y, k):
        return scale(hexc("#c8a25a"), 0.85 + n[k] * 0.25), n[k] * 0.2

    t.fill(f)
    t.bump = 0.4


@tile("lamp_glow")
def _(t):
    n = Field.fbm(351, (4, 8))

    def f(x, y, k):
        return mix(hexc("#fff3d6"), hexc("#ffe3a8"), n[k]), 0.5

    t.fill(f)
    for k in range(W * W):
        t.glow[k] = scale(mix(hexc("#ffe2a6"), hexc("#fff1cf"), 0.5), 1.0)
    t.bump = 0.0


@tile("fire", False)
def _(t):
    n = Field.fbm(361, (4, 8, 16))
    m = Field.value(362, 12)

    def f(x, y, k):
        u = (x + 0.5) / W - 0.5
        v = 1.0 - (y + 0.5) / W
        flame = clamp(1.0 - (abs(u) * 2.2 + v * 1.1) + (n[k] - 0.5) * 0.6 + (m[k] - 0.5) * 0.4)
        c = mix(hexc("#2a1a14"), hexc("#ff8a2a"), smooth(clamp(flame * 2.0)))
        c = mix(c, hexc("#fff0a0"), smooth(clamp(flame * 2.0 - 1.0)))
        return c, 0.5

    t.fill(f)
    for k in range(W * W):
        lum = max(t.rgb[k][0] - 0.2, 0.0)
        t.glow[k] = scale(t.rgb[k], lum * 2.5)
    t.bump = 0.0


@tile("books", False)
def _(t):
    rnd = random.Random(371)
    spines = []
    for shelf in range(2):
        x = 6
        while x < W - 6:
            w = rnd.randrange(5, 11)
            h = rnd.randrange(30, 46)
            col = rnd.choice([hexc("#c95b5b"), hexc("#5b7fc9"), hexc("#6aa36f"), hexc("#e0b65a"), hexc("#a77fc9"), hexc("#e48f6a"), hexc("#f1e6d2")])
            spines.append((shelf, x, w, h, col))
            x += w + rnd.choice([0, 0, 1])
    wood = hexc("#8b5e3c")

    def f(x, y, k):
        shelf = 0 if y < W // 2 else 1
        base = (shelf + 1) * (W // 2) - 4
        if y >= base or x < 4 or x >= W - 4 or y < 4:
            return wood, 0.9
        for s, sx, sw, sh, col in spines:
            if s == shelf and sx <= x < sx + sw and base - sh <= y < base:
                band = (y - (base - sh)) in (5, 6) or (y - (base - sh)) in (sh - 7, sh - 6)
                c = scale(col, 0.8 if x in (sx, sx + sw - 1) else 1.0)
                if band:
                    c = mix(c, hexc("#f5e6b8"), 0.6)
                return c, 0.7
        return scale(wood, 0.45), 0.1

    t.fill(f)
    t.bump = 2.0


@tile("door", False)
def _(t):
    g = Field.value(381, 28)
    n = Field.fbm(382, (4, 8, 16))

    def f(x, y, k):
        c = mix(hexc("#b9824f"), hexc("#d29b63"), 0.5 + 0.5 * math.sin(x * 0.35 + g[k] * 4.0 + n[k]))
        frame = x < 8 or x >= W - 8 or y < 8 or y >= W - 8
        panel = (16 <= x < W - 16) and ((16 <= y < 52) or (60 <= y < W - 16))
        h = 0.8
        if not frame and not panel:
            c = scale(c, 0.9)
            h = 0.6
        if panel:
            h = 0.7
        if frame:
            c = scale(c, 0.8)
            h = 1.0
        if (x - (W - 22)) ** 2 + (y - 56) ** 2 < 14:
            c = hexc("#e8c46a")
            h = 1.0
        return c, h

    t.fill(f)
    t.bump = 3.0


@tile("painting", False)
def _(t):
    n = Field.fbm(391, (4, 8, 16))

    def f(x, y, k):
        if x < 6 or x >= W - 6 or y < 6 or y >= W - 6:
            return hexc("#c8a25a"), 1.0
        u, v = (x - 6) / (W - 12), (y - 6) / (W - 12)
        sky = mix(hexc("#ffcf9e"), hexc("#f39bb0"), v * 1.4)
        c = sky
        sun = (u - 0.68) ** 2 + (v - 0.42) ** 2
        if sun < 0.012:
            c = hexc("#fff4d1")
        hill1 = 0.62 + 0.08 * math.sin(u * 7.0) + (n[k] - 0.5) * 0.03
        hill2 = 0.74 + 0.06 * math.sin(u * 5.0 + 2.0)
        if v > hill1:
            c = hexc("#8bbf7a")
        if v > hill2:
            c = hexc("#5f9c5a")
        # a little house
        if 0.25 < u < 0.37 and 0.56 < v < hill1 + 0.02:
            c = hexc("#fff3e6")
        if 0.23 < u < 0.39 and 0.5 < v < 0.56 and abs(u - 0.31) < (v - 0.5) * 1.4:
            c = hexc("#d9734e")
        return scale(c, 0.95 + n[k] * 0.08), 0.5

    t.fill(f)
    t.bump = 0.5


@tile("cloud")
def _(t):
    n = Field.fbm(401, (4, 8, 16, 32))

    def f(x, y, k):
        v = 0.92 + n[k] * 0.08
        return (v, v, min(1.0, v * 1.03)), n[k]

    t.fill(f)
    t.bump = 1.0


@tile("crystal")
def _(t):
    cel = Field.cells(411, 4, 0.8)

    def f(x, y, k):
        f1, f2, cid = cel[k]
        facet = [hexc("#b9a7ff"), hexc("#d6c9ff"), hexc("#a6d8ff"), hexc("#ffc9f0")][cid % 4]
        edge = clamp((f2 - f1) * 6.0)
        return scale(facet, 0.8 + 0.2 * edge), edge

    t.fill(f)
    for k in range(W * W):
        t.glow[k] = scale(t.rgb[k], 0.6)
    t.bump = 2.0


@tile("terracotta")
def _(t):
    n = Field.fbm(421, (8, 16, 32))

    def f(x, y, k):
        return scale(hexc("#d38a63"), 0.9 + n[k] * 0.2), n[k] * 0.3

    t.fill(f)
    t.bump = 0.8


@tile("rug")
def _(t):
    n = Field.fbm(431, (8, 16, 32))

    def f(x, y, k):
        u, v = (x + 0.5) / W - 0.5, (y + 0.5) / W - 0.5
        d = max(abs(u), abs(v))
        ring = d > 0.42 or (0.3 < d < 0.34) or (abs(u) + abs(v) < 0.18)
        c = hexc("#f1e4cf") if not ring else hexc("#c96f5e")
        fluff = 0.9 + n[k] * 0.15
        return scale(c, fluff), n[k]

    t.fill(f)
    t.bump = 1.5


@tile("leaf_dark")
def _(t):
    n = Field.fbm(441, (8, 16, 32))

    def f(x, y, k):
        return mix(hexc("#3f7a33"), hexc("#5f9c45"), n[k]), n[k]

    t.fill(f)


@tile("white")
def _(t):
    def f(x, y, k):
        return (1.0, 1.0, 1.0), 0.5

    t.fill(f)
    t.bump = 0.0


@tile("pumpkin")
def _(t):
    n = Field.fbm(451, (4, 8, 16))

    def f(x, y, k):
        rib = 0.5 + 0.5 * math.cos(x / W * math.tau * 4)
        c = mix(hexc("#d66b1f"), hexc("#f2963a"), rib * 0.8 + n[k] * 0.2)
        return c, rib

    t.fill(f)
    t.bump = 3.0


# ------------------------------------------------------------------ the atlas

def write_png(path, width, height, channels, rows):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    color = {3: 2, 4: 6}[channels]
    raw = b"".join(b"\x00" + bytes(row) for row in rows)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, color, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(png)


def to_srgb(v):
    v = clamp(v)
    return v * 12.92 if v <= 0.0031308 else 1.055 * v ** (1 / 2.4) - 0.055


def to_linear(v):
    return v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4


def read_png(path):
    """The pixels of a png as rows of (r, g, b, a) in 0..1: 8 or 16 bits, gray or color, no interlace."""
    with open(path, "rb") as f:
        data = f.read()
    assert data[:8] == b"\x89PNG\r\n\x1a\n", "not a png: " + path
    at, packed, width, height, depth, kind = 8, b"", 0, 0, 8, 6
    while at < len(data):
        size, name = struct.unpack(">I4s", data[at:at + 8])
        body = data[at + 8:at + 8 + size]
        if name == b"IHDR":
            width, height, depth, kind, _, _, interlace = struct.unpack(">IIBBBBB", body)
            assert interlace == 0 and depth in (8, 16) and kind in (0, 2, 4, 6), "a png of a kind this tool does not read: " + path
        elif name == b"IDAT":
            packed += body
        at += 12 + size
    channels = {0: 1, 2: 3, 4: 2, 6: 4}[kind]
    step = channels * depth // 8
    raw = zlib.decompress(packed)
    stride = width * step
    rows, before = [], bytearray(stride)
    for y in range(height):
        o = y * (stride + 1)
        mode, line = raw[o], bytearray(raw[o + 1:o + 1 + stride])
        for i in range(stride):
            left = line[i - step] if i >= step else 0
            up = before[i]
            corner = before[i - step] if i >= step else 0
            if mode == 1:
                line[i] = (line[i] + left) & 255
            elif mode == 2:
                line[i] = (line[i] + up) & 255
            elif mode == 3:
                line[i] = (line[i] + (left + up) // 2) & 255
            elif mode == 4:
                p = left + up - corner
                pa, pb, pc = abs(p - left), abs(p - up), abs(p - corner)
                line[i] = (line[i] + (left if pa <= pb and pa <= pc else up if pb <= pc else corner)) & 255
        before = line
        row = []
        for x in range(width):
            v = [line[x * step + c * depth // 8] / 255.0 for c in range(channels)]  # the high byte of 16 bits
            if kind == 0:
                row.append((v[0], v[0], v[0], 1.0))
            elif kind == 4:
                row.append((v[0], v[0], v[0], v[1]))
            elif kind == 2:
                row.append((v[0], v[1], v[2], 1.0))
            else:
                row.append((v[0], v[1], v[2], v[3]))
        rows.append(row)
    return rows


PICTURE_KINDS = ("png", "jpg", "jpeg", "webp")


def picture_of(name):
    """The picture that takes the place of a tile, or None."""
    for extension in PICTURE_KINDS:
        path = os.path.join(PICTURES, name + "." + extension)
        if os.path.isfile(path):
            return path
    return None


def wraps(t):
    """Whether the tile goes on beyond its edge along x and along y."""
    return t.tiling in (True, "x"), t.tiling is True


def close_seam(rows, wrap_x, wrap_y):
    """The colors of a picture (sRGB, rows of [r, g, b]) with the step between its opposite edges
    taken out.

    No image model paints an exactly periodic picture: one edge comes out a shade off the opposite
    one, and a meadow of such tiles shows a faint line between every two blocks. The step, smoothed
    along the edge, is spread over the whole tile as a tilt too slight to see. Only a small step
    is taken out: a shape the edge cuts in two is not smeared over the tile."""
    LIMIT = 8.0 / 255.0
    SIGMA = 4.0
    reach = int(SIGMA * 3)
    kernel = [math.exp(-0.5 * (i / SIGMA) ** 2) for i in range(-reach, reach + 1)]

    def smoothed(values, wrap):
        out = []
        for i in range(W):
            total = weight = 0.0
            for j, k in enumerate(kernel):
                at = i + j - reach
                if wrap:
                    at %= W
                elif not 0 <= at < W:
                    continue
                total += values[at] * k
                weight += k
            out.append(clamp(total / weight, -LIMIT, LIMIT))
        return out

    pixels = [[list(p[:3]) for p in row] for row in rows]
    for c in range(3):
        if wrap_x:
            step = smoothed([pixels[y][0][c] - pixels[y][W - 1][c] for y in range(W)], wrap_y)
            for y in range(W):
                for x in range(W):
                    pixels[y][x][c] -= step[y] * (0.5 - x / (W - 1))
        if wrap_y:
            step = smoothed([pixels[0][x][c] - pixels[W - 1][x][c] for x in range(W)], wrap_x)
            for y in range(W):
                for x in range(W):
                    pixels[y][x][c] -= step[x] * (0.5 - y / (W - 1))
    return pixels


def bleed(t):
    """The color of the texels a cut-out tile does not show, from the ones it shows around them.

    A picture has the color of its background there, white or black, and the filtering of the
    texture mixes it into the edge of every leaf as a halo. Only the texels that are fully
    there are trusted; the ones at an edge are mixed with the background already."""
    SOLID = 0.9
    REACH = GUTTER  # as far as the mip levels the gutter serves look
    known = [a >= SOLID for a in t.alpha]
    solid = [t.rgb[k] for k in range(W * W) if known[k]]
    if not solid:
        return
    wrap_x, wrap_y = wraps(t)
    todo = [k for k in range(W * W) if not known[k]]
    for _ in range(REACH):
        found = {}
        for k in todo:
            x, y = k % W, k // W
            r = g = b = 0.0
            count = 0
            for dy in (-1, 0, 1):
                ny = y + dy
                if wrap_y:
                    ny %= W
                elif not 0 <= ny < W:
                    continue
                for dx in (-1, 0, 1):
                    nx = x + dx
                    if wrap_x:
                        nx %= W
                    elif not 0 <= nx < W:
                        continue
                    j = ny * W + nx
                    if known[j]:
                        c = t.rgb[j]
                        r += c[0]
                        g += c[1]
                        b += c[2]
                        count += 1
            if count:
                found[k] = (r / count, g / count, b / count)
        for k, c in found.items():
            t.rgb[k] = c
            known[k] = True
        todo = [k for k in todo if not known[k]]
        if not todo:
            return
    mean = tuple(sum(c[i] for c in solid) / len(solid) for i in range(3))
    for k in todo:
        t.rgb[k] = mean


def take_picture(t, path):
    """The tile from a picture: scaled to the tile, its glow following what the tile glowed with."""
    with tempfile.TemporaryDirectory() as folder:
        scaled = os.path.join(folder, "tile.png")
        done = subprocess.run(["sips", "-s", "format", "png", "-z", str(W), str(W), path, "--out", scaled],
                              stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
        if done.returncode != 0 or not os.path.isfile(scaled):
            raise SystemExit("sips could not read %s: %s" % (path, done.stderr.decode(errors="replace").strip()))
        rows = read_png(scaled)
    assert len(rows) == W and len(rows[0]) == W
    # How much of its own color the painted tile glowed with (a crystal does, planks do not).
    lum = lambda c: 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]
    color = sum(lum(c) for c in t.rgb) or 1.0
    share = sum(lum(g) for g in t.glow) / color
    # The picture is seen through as the painted tile is: not at all, cut out (every texel is
    # there or is not: leaves, flowers), or as glass.
    opaque = min(t.alpha) >= 0.999
    cutout = not opaque and all(a <= 0.001 or a >= 0.999 for a in t.alpha)
    colors = close_seam(rows, *wraps(t)) if opaque else rows
    for y in range(W):
        for x in range(W):
            k = y * W + x
            r, g, b = (clamp(v) for v in colors[y][x][:3])
            t.rgb[k] = (to_linear(r), to_linear(g), to_linear(b))
            t.alpha[k] = 1.0 if opaque else rows[y][x][3]
    if cutout:
        bleed(t)
    t.glow = [scale(c, share) for c in t.rgb]


def paint_twin(t):
    """The tile a painted block of the material is drawn with: the light and dark of the tile,
    near white, without its colors. The paint multiplies it.

    The brightest of the tile becomes white (but for a few sparks), so a painted wall is as bright
    as its paint; what is darker in the material — a joint, a grain, a shadow under a roof tile —
    stays that much darker, a little softened: a paint covers."""
    SOFTEN = 0.82
    lum = [0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2] for c in t.rgb]
    there = sorted(v for v, a in zip(lum, t.alpha) if a > 0.5) or [1.0]
    top = max(there[int(len(there) * 0.97)], 1e-4)
    twin = Tile(t.name + "_paint", t.tiling)
    twin.alpha = list(t.alpha)
    for k, v in enumerate(lum):
        g = 1.0 - SOFTEN * (1.0 - clamp(v / top))
        twin.rgb[k] = (g, g, g)
    return twin


def main():
    width, height = COLUMNS * CELL, ROWS * CELL
    albedo = [bytearray(width * 4) for _ in range(height)]
    glow = [bytearray(width * 3) for _ in range(height)]
    names = []
    taken = []
    tiles = []
    for name, tiling, paint in TILES:
        t = Tile(name, tiling)
        paint(t)
        picture = picture_of(name)
        if picture:
            take_picture(t, picture)
            taken.append(name)
        tiles.append((t, picture))
    by_name = {t.name: t for t, _ in tiles}
    assert all(name in by_name for name in PAINTED), "a tile of PAINTED is not painted here"
    tiles += [(paint_twin(by_name[name]), None) for name in PAINTED]
    assert len(tiles) <= COLUMNS * ROWS, "the atlas is full"
    for index, (t, picture) in enumerate(tiles):
        name = t.name
        names.append(name)
        wrap_x, wrap_y = wraps(t)
        cx, cy = (index % COLUMNS) * CELL, (index // COLUMNS) * CELL
        for py in range(CELL):
            for px in range(CELL):
                tx, ty = px - GUTTER, py - GUTTER
                tx = tx % W if wrap_x else int(clamp(tx, 0, W - 1))
                ty = ty % W if wrap_y else int(clamp(ty, 0, W - 1))
                k = ty * W + tx
                r, g, b = t.rgb[k]
                ax, ay = cx + px, cy + py
                row = albedo[ay]
                o = ax * 4
                row[o] = int(to_srgb(r) * 255 + 0.5)
                row[o + 1] = int(to_srgb(g) * 255 + 0.5)
                row[o + 2] = int(to_srgb(b) * 255 + 0.5)
                row[o + 3] = int(clamp(t.alpha[k]) * 255 + 0.5)
                o3 = ax * 3
                gr, gg, gb = t.glow[k]
                glow[ay][o3] = int(to_srgb(gr) * 255 + 0.5)
                glow[ay][o3 + 1] = int(to_srgb(gg) * 255 + 0.5)
                glow[ay][o3 + 2] = int(to_srgb(gb) * 255 + 0.5)
        print("%3d %s%s" % (index, name, "  <- " + os.path.relpath(picture, PROJECT) if picture else ""))
    write_png(os.path.join(TEXTURES, "blocks_albedo.png"), width, height, 4, albedo)
    write_png(os.path.join(TEXTURES, "blocks_glow.png"), width, height, 3, glow)
    unknown = [f for f in (os.listdir(PICTURES) if os.path.isdir(PICTURES) else [])
               if os.path.splitext(f)[1][1:].lower() in PICTURE_KINDS and os.path.splitext(f)[0] not in by_name]
    if unknown:
        print("no tile is named like these pictures of Tools/tiles:", ", ".join(sorted(unknown)))
    print("tiles from pictures: %d of %d, twins for the paint: %d" % (len(taken), len(TILES), len(PAINTED)))

    header = "// Generated by Tools/make_textures.py: the tiles of the block atlases. Do not edit.\n"
    header += "#pragma once\n\n#include <cstdint>\n\nnamespace nl::Atlas {\n\n"
    header += "inline constexpr int COLUMNS = %d;\ninline constexpr int ROWS = %d;\n" % (COLUMNS, ROWS)
    header += "inline constexpr int CELL = %d;\ninline constexpr int GUTTER = %d;\n\n" % (CELL, GUTTER)
    header += "enum Tile : uint8_t {\n"
    for index, name in enumerate(names):
        header += "    %s = %d,\n" % (name.upper(), index)
    header += "    TILE_COUNT = %d,\n};\n\n" % len(names)
    header += "// The tile a painted block of a tile is drawn with — its twin for the paint — or the tile itself:\n"
    header += "// it does not take paint.\ninline constexpr uint8_t PAINT_TWIN[TILE_COUNT] = {\n"
    twins = [names.index(name + "_paint") if name in PAINTED else index for index, name in enumerate(names)]
    for start in range(0, len(twins), 16):
        header += "    " + ", ".join(str(v) for v in twins[start:start + 16]) + ",\n"
    header += "};\n\n} // namespace nl::Atlas\n"
    # New pictures change the atlas, not the names of its tiles: the scripts are not built again.
    before = open(HEADER).read() if os.path.isfile(HEADER) else None
    if header != before:
        os.makedirs(os.path.dirname(HEADER), exist_ok=True)
        with open(HEADER, "w") as f:
            f.write(header)
    print("written:", TEXTURES, HEADER if header != before else "(the names of the tiles did not change)")


if __name__ == "__main__":
    main()
