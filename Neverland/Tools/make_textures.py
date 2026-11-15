#!/usr/bin/env python3
"""Paints the block atlases of Neverland: albedo (sRGB, alpha for leaves, flowers and glass) and
glow (sRGB), and the C++ header that names the tiles.

    python3 Tools/make_textures.py

The default painters use noise and simple shapes in a soft style with gentle variation.
A material that tiles (planks, plaster, roof, grass) is seamless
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

The game has several looks to choose from in its menu — packs (PACKS, below the painters). A pack
is the same atlas with some of its tiles in another way: painted here in the way of the pack, or
brought as pictures in its own folder, Tools/packs/<pack>/<tile>.png, exactly as Tools/tiles
brings them for the first one. A pixel-art pack takes the exact PNG colors and alpha with nearest
sampling. What a pack does not change it has as the first pack has it. The
first pack is Assets/Textures/blocks_albedo.png and blocks_glow.png; another is
Assets/Textures/Packs/<pack>_albedo.png — and <pack>_glow.png only when something of it glows
another way: a pack that glows as the first one does shows the glow atlas of the first, and the
game does not carry the same picture twice. Generated/Packs.hpp names the packs for the menu. A
new pack is opened in the editor once and given to the game by Tools/make_world.py, like every
new texture.
"""
import math
import os
import random
import struct
import subprocess
import tempfile
import zlib

from oldtown import PAINTERS as OLD_TOWN_DETAILS

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEXTURES = os.path.join(PROJECT, "Assets", "Textures")
PICTURES = os.path.join(PROJECT, "Tools", "tiles")  # tiles painted outside of this file
PACK_PICTURES = os.path.join(PROJECT, "Tools", "packs")  # the same for the other packs, a folder each
HEADER = os.path.join(PROJECT, "Scripts", "Neverland", "src", "Generated", "AtlasTiles.hpp")
PACKS_HEADER = os.path.join(PROJECT, "Scripts", "Neverland", "src", "Generated", "Packs.hpp")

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


# ------------------------------------------------------------------ packs

# Meadow's gouache. The color of the shadow, the base wash and the extra pigment in the
# darker brushstrokes. Whitewashed wood has cool grain, lime plaster is warm and pale,
# linen takes an ochre shadow. A nearly white wash quiets the broad veins on a marble wall.
MEADOW_WASHES = {
    "planks_white":    ("#416a74", 0.075, 3.8),
    "panel_vertical":  ("#875328", 0.11,  2.6),
    "plaster":         ("#a78351", 0.035, 1.8),
    "brick_white":     ("#775c75", 0.055, 2.6),
    "fabric":          ("#806241", 0.09,  2.9),
    "knit":            ("#9d6b68", 0.045, 1.6),
    "marble":          ("#f9f7f3", 0.87,  0.0),
    "smooth_stone":    ("#405761", 0.11,  2.2),
    "metal":           ("#304a58", 0.09,  2.1),
    "stone":           ("#514e50", 0.10,  2.1),
    "island_rock":     ("#5e4759", 0.06,  1.7),
    "path":            ("#80674e", 0.05,  1.4),
    "cobble":          ("#655952", 0.05,  1.5),
    "stone_brick":     ("#61544b", 0.03,  0.7),
    "floor_tiles":     ("#926748", 0.05,  1.1),
    "roof_light":      ("#ae7652", 0.045, 1.3),
    "planks_light":    ("#946232", 0.045, 1.2),
    "log_side":        ("#5a321d", 0.025, 0.75),
    "sand":            ("#ae824c", 0.025, 0.9),
    "grass_top":       ("#426737", 0.025, 0.85),
    "grass_side":      ("#68472e", 0.015, 0.45),
    "dirt":            ("#633c2a", 0.015, 0.45),
}


def meadow_wash(t):
    recipe = MEADOW_WASHES.get(t.name)
    if recipe is None:
        return
    pigment, wash, strength = recipe
    pigment = hexc(pigment)
    # Mix in perceptual color space. Anchor the wash to the highlight of each material
    # so a brush mark keeps its shape when the tile is reduced to a few pixels on screen.
    colors = [tuple(to_srgb(v) for v in c) for c in t.rgb]
    light = [0.2126 * r + 0.7152 * g + 0.0722 * b for r, g, b in colors]
    highlight = sorted(light)[int(0.95 * len(light))]
    for k, value in enumerate(light):
        depth = strength * max(0.0, highlight - value)
        amount = (wash + depth) / (1.0 + depth)
        t.rgb[k] = tuple(to_linear(v) for v in mix(colors[k], pigment, amount))


def timber_frame(seed, plaster, beam):
    """A field of plaster in a frame of dark beams: a wall of such blocks is a house of timber and
    clay. Half of a beam lies at every edge of the tile, so two blocks share one."""
    def paint(t):
        n = Field.fbm(seed, (4, 8, 16, 32))
        m = Field.fbm(seed + 1, (2, 4, 8))
        g = Field.value(seed + 2, 28)
        half = 0.085

        def f(x, y, k):
            u, v = (x + 0.5) / W, (y + 0.5) / W
            ex, ey = min(u, 1 - u), min(v, 1 - v)
            e = min(ex, ey)
            if e < half:
                # The grain runs along the beam: a post stands, a rail lies.
                along = v if ex < ey else u
                grain = 0.5 + 0.5 * math.sin((along * 5.0 + g[k] * 1.6 + n[k]) * math.pi * 6.0)
                c = scale(beam, 0.78 + grain * 0.26 + (n[k] - 0.5) * 0.3)
                return c, 0.75 + grain * 0.1
            # The clay is a little darker along the beams, where the rain runs.
            near = 1.0 - smooth(clamp((e - half) * 14.0))
            c = scale(plaster, 0.93 + (n[k] - 0.5) * 0.1 + (m[k] - 0.5) * 0.08 - near * 0.12)
            return c, 0.45 + n[k] * 0.2

        t.fill(f)
        t.bump = 2.0

    return paint


def clay(seed, color, blotch=0.08):
    """Plaster of a color, laid by hand: its tone wanders."""
    def paint(t):
        n = Field.fbm(seed, (4, 8, 16, 32))
        m = Field.fbm(seed + 1, (2, 4, 8))

        def f(x, y, k):
            return scale(color, 0.95 + (n[k] - 0.5) * 0.09 + (m[k] - 0.5) * blotch * 2.0), n[k] * 0.5 + m[k] * 0.3

        t.fill(f)
        t.bump = 0.8

    return paint


def veined(seed, base, vein, strength=0.5):
    """A stone with veins: marble."""
    def paint(t):
        n = Field.fbm(seed, (4, 8, 16, 32))
        m = Field.fbm(seed + 1, (2, 4, 8))

        def f(x, y, k):
            wave = abs(math.sin((x / W * 2.0 + y / W * 3.0 + n[k] * 2.9 + m[k] * 1.3) * math.pi * 2.0))
            line = 1.0 - smooth(clamp(wave * 7.0))
            c = mix(scale(base, 0.96 + m[k] * 0.07), vein, line * strength)
            return c, 0.3 - line * 0.1

        t.fill(f)
        t.bump = 0.5

    return paint


def checker(seed, light, dark, vein):
    """A floor of two marbles, a square of each to a block."""
    def paint(t):
        a, b = Tile("a"), Tile("b")
        veined(seed, light, vein, 0.35)(a)
        veined(seed + 5, dark, scale(light, 0.75), 0.3)(b)

        def f(x, y, k):
            fx, fy = x * 2.0 / W, y * 2.0 / W
            ix, iy = int(fx), int(fy)
            e = min(fx - ix, 1 - fx + ix, fy - iy, 1 - fy + iy)
            joint = 1.0 - smooth(clamp((e - 0.012) * 40.0))
            c = (a if (ix + iy) % 2 == 0 else b).rgb[k]
            return mix(c, scale(dark, 0.6), joint * 0.7), (1 - joint) * 0.8

        t.fill(f)
        t.bump = 1.0

    return paint


# Old Town: the materials of a house in an old European town — clay between dark beams, lime and
# ochre, brick burnt dark, slate on the roofs, worn stone. The garden and furnishings are in oldtown.py.
OLD_TOWN = {
    **OLD_TOWN_DETAILS,
    "planks_light": planks(1201, hexc("#c9a568"), hexc("#916c3d")),
    "planks_warm": planks(1202, hexc("#a56c3c"), hexc("#693f20")),
    "planks_dark": planks(1203, hexc("#523726"), hexc("#2d1d13"), boards=3),
    "planks_white": planks(1204, hexc("#e6dcc6"), hexc("#bdb091")),
    "panel_vertical": timber_frame(1205, hexc("#ead9b4"), hexc("#4f3524")),
    "plaster": clay(1211, hexc("#e9d3a2")),
    "brick": bricks(1221, hexc("#97463a"), hexc("#d9ccb6"), rows=7, columns=3, variation=0.17, mortar_width=0.06),
    "brick_white": bricks(1222, hexc("#d8c59c"), hexc("#a8976f"), rows=5, columns=2, variation=0.09),
    "stone_brick": bricks(1223, hexc("#8f897d"), hexc("#55514a"), rows=3, columns=2, variation=0.13, mortar_width=0.05),
    "roof_tiles": roof(1241, hexc("#56606c"), rows=6, columns=5),
    "roof_light": roof(1242, hexc("#b4533a")),
    "floor_tiles": grid_tiles(1271, hexc("#b9694a"), hexc("#6f3f2c"), 4, 0.08),
    "checker_tiles": checker(1272, hexc("#ece7dc"), hexc("#3b3a3f"), hexc("#8c8c98")),
    "marble": veined(1281, hexc("#eeeae2"), hexc("#7d7f8c"), 0.55),
    "smooth_stone": clay(1291, hexc("#c6b998"), 0.05),
}

# The looks of the game, in the order of the menu: (the name of the files, the name a player
# reads, the painters of its own tiles, whether its pictures are pixel art). The number
# of a pack is kept in a save: a new pack goes to the end.
PACKS = (
    ("meadow", "Meadow", {}, False),
    ("oldtown", "Old Town", OLD_TOWN, False),
    ("minecraft", "Minecraft", {}, True),
)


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


def picture_of(name, folder=PICTURES):
    """The picture that takes the place of a tile, or None."""
    for extension in PICTURE_KINDS:
        path = os.path.join(folder, name + "." + extension)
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


def scaled_picture(path):
    with tempfile.TemporaryDirectory() as folder:
        scaled = os.path.join(folder, "tile.png")
        done = subprocess.run(["sips", "-s", "format", "png", "-z", str(W), str(W), path, "--out", scaled],
                              stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
        if done.returncode != 0 or not os.path.isfile(scaled):
            raise SystemExit("sips could not read %s: %s" % (path, done.stderr.decode(errors="replace").strip()))
        rows = read_png(scaled)
    assert len(rows) == W and len(rows[0]) == W
    return rows


def pixel_picture(path):
    """Nearest-neighbour sampling at texel centres. A two-block door has a 16 by 32 source."""
    rows = read_png(path)
    height, width = len(rows), len(rows[0])
    return [[rows[(2 * y + 1) * height // (2 * W)][(2 * x + 1) * width // (2 * W)]
             for x in range(W)] for y in range(W)]


def take_picture(t, path, pixel_art=False):
    """The tile from a picture, with its own colors and the emission strength of the material."""
    rows = pixel_picture(path) if pixel_art else scaled_picture(path)
    # How much of its own color the painted tile glowed with (a crystal does, planks do not).
    lum = lambda c: 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]
    color = sum(lum(c) for c in t.rgb) or 1.0
    share = sum(lum(g) for g in t.glow) / color
    # The picture is seen through as the painted tile is: not at all, cut out (every texel is
    # there or is not: leaves, flowers), or as glass.
    opaque = min(t.alpha) >= 0.999
    cutout = not opaque and all(a <= 0.001 or a >= 0.999 for a in t.alpha)
    colors = close_seam(rows, *wraps(t)) if opaque and not pixel_art else rows
    for y in range(W):
        for x in range(W):
            k = y * W + x
            r, g, b = (clamp(v) for v in colors[y][x][:3])
            t.rgb[k] = (to_linear(r), to_linear(g), to_linear(b))
            t.alpha[k] = 1.0 if opaque and not pixel_art else rows[y][x][3]
    if cutout and not pixel_art:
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


def atlas_slots(values):
    # The old bookshelf picture was cell 46. Keep the UVs of every other material in Meadow.
    return values[:46] + [None] + values[46:]


def write_atlas(tiles, albedo_path, glow_path, first_glow=None):
    """Writes the two atlases of a pack and answers the rows of its glow. With the glow of the first
    pack given, a pack that glows the same gets no glow atlas of its own."""
    width, height = COLUMNS * CELL, ROWS * CELL
    albedo = [bytearray(width * 4) for _ in range(height)]
    glow = [bytearray(width * 3) for _ in range(height)]
    for index, t in enumerate(atlas_slots(tiles)):
        if t is None:
            continue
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
    os.makedirs(os.path.dirname(albedo_path), exist_ok=True)
    write_png(albedo_path, width, height, 4, albedo)
    if first_glow is not None and glow == first_glow:
        # What a run before left, when the pack did glow in its own way.
        for stale in (glow_path, glow_path + ".pmeta"):
            if os.path.isfile(stale):
                os.remove(stale)
    else:
        write_png(glow_path, width, height, 3, glow)
    return glow


def unknown_pictures(folder, names):
    return sorted(f for f in (os.listdir(folder) if os.path.isdir(folder) else [])
                  if os.path.splitext(f)[1][1:].lower() in PICTURE_KINDS and os.path.splitext(f)[0] not in names)


def write_if_changed(path, text):
    before = open(path).read() if os.path.isfile(path) else None
    if text != before:
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            f.write(text)
    return text != before


def main():
    # The first pack: every tile painted here, with the pictures of Tools/tiles over them.
    taken = []
    first = []
    for name, tiling, paint in TILES:
        t = Tile(name, tiling)
        paint(t)
        picture = picture_of(name)
        if picture:
            take_picture(t, picture)
            taken.append(name)
        meadow_wash(t)
        first.append(t)
        print("%s%s" % (name, "  <- " + os.path.relpath(picture, PROJECT) if picture else ""))
    by_name = {t.name: t for t in first}
    assert all(name in by_name for name in PAINTED), "a tile of PAINTED is not painted here"
    names = atlas_slots([t.name for t in first] + [name + "_paint" for name in PAINTED])
    assert len(names) <= COLUMNS * ROWS, "the atlas is full"

    first_glow = None
    for number, (pack, title, painters, pixel_art) in enumerate(PACKS):
        if number == 0:
            tiles, folder = first, PICTURES
            albedo, glow = os.path.join(TEXTURES, "blocks_albedo.png"), os.path.join(TEXTURES, "blocks_glow.png")
        else:
            # Another pack: its own pictures, then its own painters, and the first pack for the rest.
            folder = os.path.join(PACK_PICTURES, pack)
            tiles, own = [], []
            for (name, tiling, _), base in zip(TILES, first):
                picture = picture_of(name, folder)
                if picture or name in painters:
                    t = Tile(name, tiling)
                    # A picture is seen through as the tile of the first pack is, and glows as it does.
                    t.alpha, t.glow, t.rgb = list(base.alpha), list(base.glow), list(base.rgb)
                    if picture:
                        take_picture(t, picture, pixel_art=pixel_art)
                    else:
                        painters[name](t)
                    own.append(name)
                else:
                    t = base
                tiles.append(t)
            assert all(name in by_name for name in painters), "a painter of the pack %s paints no tile" % pack
            albedo = os.path.join(TEXTURES, "Packs", pack + "_albedo.png")
            glow = os.path.join(TEXTURES, "Packs", pack + "_glow.png")
            print("%s: %d tiles of its own (%s)" % (title, len(own), ", ".join(own)))
        named = {t.name: t for t in tiles}
        rows = write_atlas(tiles + [paint_twin(named[name]) for name in PAINTED], albedo, glow, first_glow)
        if number == 0:
            first_glow = rows
        elif rows == first_glow:
            print("%s glows as the first pack does: no glow atlas of its own" % title)
        unknown = unknown_pictures(folder, by_name)
        if unknown:
            print("no tile is named like these pictures of %s: %s" % (os.path.relpath(folder, PROJECT), ", ".join(unknown)))
    print("tiles from pictures: %d of %d, twins for the paint: %d, packs: %d" % (len(taken), len(TILES), len(PAINTED), len(PACKS)))

    header = "// Generated by Tools/make_textures.py: the tiles of the block atlases. Do not edit.\n"
    header += "#pragma once\n\n#include <cstdint>\n\nnamespace nl::Atlas {\n\n"
    header += "inline constexpr int COLUMNS = %d;\ninline constexpr int ROWS = %d;\n" % (COLUMNS, ROWS)
    header += "inline constexpr int CELL = %d;\ninline constexpr int GUTTER = %d;\n\n" % (CELL, GUTTER)
    header += "enum Tile : uint8_t {\n"
    for index, name in enumerate(names):
        if name is not None:
            header += "    %s = %d,\n" % (name.upper(), index)
    header += "    TILE_COUNT = %d,\n};\n\n" % len(names)
    header += "// The tile a painted block of a tile is drawn with — its twin for the paint — or the tile itself:\n"
    header += "// it does not take paint.\ninline constexpr uint8_t PAINT_TWIN[TILE_COUNT] = {\n"
    twins = [names.index(name + "_paint") if name in PAINTED else index for index, name in enumerate(names)]
    for start in range(0, len(twins), 16):
        header += "    " + ", ".join(str(v) for v in twins[start:start + 16]) + ",\n"
    header += "};\n\n} // namespace nl::Atlas\n"
    # New pictures change the atlas, not the names of its tiles: the scripts are not built again.
    changed = write_if_changed(HEADER, header)

    packs = "// Generated by Tools/make_textures.py: the looks of the blocks a player chooses from. Do not edit.\n"
    packs += "#pragma once\n\nnamespace nl::Packs {\n\n"
    packs += "// The atlases of a pack are the textures of that number in the `packAlbedo` and `packGlow` fields of\n"
    packs += "// the game script (Tools/make_world.py: a pack that glows as the first one does has the glow\n"
    packs += "// atlas of the first); the number is what a save keeps.\n"
    packs += "inline constexpr int COUNT = %d;\n" % len(PACKS)
    packs += "inline constexpr const char *NAMES[COUNT] = {%s};\n\n} // namespace nl::Packs\n" % ", ".join('"%s"' % title for _, title, _, _ in PACKS)
    changed = write_if_changed(PACKS_HEADER, packs) or changed
    print("written:", TEXTURES, "and the headers" if changed else "(the names of the tiles and of the packs did not change)")


if __name__ == "__main__":
    main()
