#!/usr/bin/env python3
"""Models the furniture of Neverland — low-poly, a few flat colors each — and writes them as glTF.

    python3 Tools/make_models.py

Every model is a function below, built with Tools/modelkit.py in the space of its cell (sixteenths,
the front at z = 0). The files go to Assets/Models/<name>.gltf; the list of the models, in the
order the game knows them by, goes to Scripts/Neverland/src/Generated/ModelList.hpp (the `models`
field of the game script lists the meshes in the same order: Tools/make_world.py writes it).

A face of a model may show a tile of the block atlas instead of a flat color — the canvas of the
painting, the front of the door, the fire of the hearth, the rug, the picnic blanket: PICTURES
names those tiles, and a picture of Tools/tiles that takes the place of such a tile is seen on
the furniture too. A tile on a face that takes paint is listed in PAINTED of
Tools/make_textures.py: it needs its twin for the paint.

A model may be redrawn in a modeling tool: keep its place in the cell, its front toward +Z of the
file, the part of every face in the alpha of COLOR_0 and the tile of a picture in TEXCOORD_0
(modelkit.py tells both).
"""
import math
import os

from modelkit import FIRE, FIXED, GLASS, GLOW, PAINT, Mesh, rgb, write

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(PROJECT, "Assets", "Models")
LIST = os.path.join(PROJECT, "Scripts", "Neverland", "src", "Generated", "ModelList.hpp")

WOOD_LIGHT, WOOD, WOOD_DARK = rgb("#dcbf93"), rgb("#b98a5a"), rgb("#6e4c36")
WHITE, CREAM, LINEN = rgb("#f4f1ea"), rgb("#efe3cf"), rgb("#ddd0ba")
CHARCOAL, METAL, STEEL, BRASS = rgb("#3d3839"), rgb("#8f959b"), rgb("#c9ccd0"), rgb("#c9a24b")
STONE, STONE_DARK, MARBLE = rgb("#aaa69d"), rgb("#807c75"), rgb("#e6e2dc")
TERRACOTTA, SOIL = rgb("#c8734d"), rgb("#5a4332")
LEAF, LEAF_DARK, LEAF_LIGHT = rgb("#5fa24a"), rgb("#3f7d3a"), rgb("#8cc36a")
PINK, ROSE, YELLOW, RED, BLUE, SKY = rgb("#f4a7ba"), rgb("#e2607a"), rgb("#f2cf55"), rgb("#d2564a"), rgb("#6c9bd1"), rgb("#a9d0f0")
GLASS_TINT, LIGHT, FLAME, FLAME_CORE = rgb("#d6ecf5"), rgb("#fff0cc"), rgb("#ff9d3c"), rgb("#ffd76a")
STRAW, TAN = rgb("#cfa565"), rgb("#c9a273")
IRON, WAX, STEM = rgb("#4b4a50"), rgb("#efe6d2"), rgb("#4d6a34")
CHAIN_STEEL = rgb("#74777f")  # lighter than the iron of a lantern: a chain is thin, and is seen on a dark tray too
BOOKS = [rgb(c) for c in ("#b5534a", "#4a7fb5", "#5a9a6a", "#d9a441", "#8a5aa8", "#e8e0d0", "#c97b5a", "#3f6f7a")]

# The tiles of the atlas the faces of the models show (Mesh.picture), in the order of their
# numbers in the files: add new ones at the end.
# Slot 2 used to show a bookshelf. Keep the picture numbers encoded in existing meshes.
PICTURES = ("door", "white", "painting", "fire", "rug", "quilt")


def shade(color, k):
    return tuple(min(1.0, c * k) for c in color)


def leg(m, x, z, y0, y1, color, bottom=0.7, top=1.0):
    m.prism(x, z, bottom * 1.4142, y0, y1, 4, color, r1=top * 1.4142)


def circle(cx, cy, r, sides, turn=0.0):
    return [(cx + r * math.cos(turn + 2 * math.pi * i / sides), cy + r * math.sin(turn + 2 * math.pi * i / sides)) for i in range(sides)]


def pot(m, cx, cz, r, height, color, part=FIXED):
    """A flower pot with a rim, the soil a little below it."""
    m.lathe(cx, cz, [(0, 0), (r * 0.72, 0), (r, height - 1), (r + 0.4, height - 1), (r + 0.4, height), (r - 0.3, height),
                     (r - 0.45, height - 0.7), (0, height - 0.7)], 8, color, part)
    m.prism(cx, cz, r - 0.45, height - 1.0, height - 0.6, 8, SOIL)


# ------------------------------ furniture

def table():
    m = Mesh()
    m.box(0.5, 13.6, 0.5, 15.5, 15.6, 15.5, WOOD)
    m.box(2, 11.8, 2, 14, 13.6, 14, shade(WOOD, 0.8))
    for x, z in ((2.7, 2.7), (13.3, 2.7), (2.7, 13.3), (13.3, 13.3)):
        leg(m, x, z, 0, 11.8, WOOD, 0.6, 1.0)
    return m


def chair():
    m = Mesh()
    for x in (3.6, 12.4):
        leg(m, x, 3.6, 0, 7.5, WOOD, 0.55, 0.75)
        leg(m, x, 12.4, 0, 16, WOOD, 0.55, 0.7)
    m.box(3, 7.5, 3, 13, 9, 13, WOOD)
    m.pillow(3.5, 9, 3.4, 12.5, 10.4, 11.4, LINEN, PAINT, 0.7)
    m.box(3.3, 13.4, 11.8, 12.7, 15.7, 13, WOOD)
    m.box(4.4, 10.6, 12, 11.6, 12.2, 12.8, WOOD)
    return m


def stool():
    m = Mesh()
    m.lathe(8, 8, [(0, 8.6), (4.3, 8.6), (4.7, 9.2), (4.7, 10), (4.2, 10.5), (0, 10.5)], 8, WOOD_LIGHT)
    for a in (90, 210, 330):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        m.rod((8 + 2.4 * c, 8.7, 8 + 2.4 * s), (8 + 4.6 * c, 0, 8 + 4.6 * s), 0.55, WOOD_LIGHT, sides=5)
    return m


def armchair():
    m = Mesh()
    for x, z in ((2.6, 2.8), (13.4, 2.8), (2.6, 13.2), (13.4, 13.2)):
        leg(m, x, z, 0, 2.2, WOOD_DARK, 0.6, 0.9)
    m.pillow(1.5, 2, 1.5, 14.5, 7.4, 14.5, LINEN, PAINT, 0.6)
    m.pillow(3.9, 7.1, 1.9, 12.1, 9.4, 11, shade(LINEN, 1.07), PAINT, 0.8)
    m.pillow(1.5, 6.8, 10.8, 14.5, 15.4, 14.5, LINEN, PAINT, 1.0)
    m.pillow(1.5, 6.8, 1.5, 4.1, 11.4, 11.2, LINEN, PAINT, 0.7)
    m.pillow(11.9, 6.8, 1.5, 14.5, 11.4, 11.2, LINEN, PAINT, 0.7)
    return m


def sofa():
    m = Mesh()
    for x, z in ((1.4, 2.8), (14.6, 2.8), (1.4, 13.2), (14.6, 13.2)):
        leg(m, x, z, 0, 2.2, WOOD_DARK, 0.6, 0.9)
    m.pillow(0, 2, 1.5, 16, 7.4, 14.5, LINEN, PAINT, 0.5)
    m.pillow(2.9, 7.1, 1.9, 7.9, 9.3, 11, shade(LINEN, 1.07), PAINT, 0.7)
    m.pillow(8.1, 7.1, 1.9, 13.1, 9.3, 11, shade(LINEN, 1.07), PAINT, 0.7)
    m.pillow(0, 6.8, 10.8, 16, 15, 14.5, LINEN, PAINT, 1.0)
    m.pillow(0, 6.8, 1.5, 2.8, 11, 11.2, LINEN, PAINT, 0.6)
    m.pillow(13.2, 6.8, 1.5, 16, 11, 11.2, LINEN, PAINT, 0.6)
    return m


def bed():
    """Two cells long: the foot in the cell it was put in, the head in the cell behind (z 16..32)."""
    m = Mesh()
    for x, z in ((1.3, 1.3), (14.7, 1.3), (1.3, 30.7), (14.7, 30.7)):
        leg(m, x, z, 0, 2.6, WOOD_LIGHT, 0.7, 0.9)
    m.box(0.3, 2.5, 0.4, 15.7, 6, 31.6, WOOD_LIGHT)
    m.pillow(1, 6, 1.3, 15, 9, 30.8, WHITE, FIXED, 0.5)
    m.pillow(0.6, 6.5, 1, 15.4, 9.8, 21.6, rgb("#e9c3b0"), PAINT, 0.6)
    m.box(0.6, 9.3, 20.4, 15.4, 10.1, 22.6, WHITE)
    m.pillow(2, 9, 24.4, 7.7, 11.3, 29.6, WHITE, FIXED, 0.9)
    m.pillow(8.3, 9, 24.4, 14, 11.3, 29.6, WHITE, FIXED, 0.9)
    m.box(0.3, 2.5, 30.6, 15.7, 15, 31.9, WOOD_LIGHT)
    m.box(0, 15, 30.3, 16, 16, 32, shade(WOOD_LIGHT, 0.85))
    m.box(0.3, 2.5, 0.1, 15.7, 9.4, 1.3, WOOD_LIGHT)
    return m


def bookshelf():
    """A case of wood with three shelves, and the books on them one by one: no two rows alike."""
    m = Mesh()
    m.box(0, 0, 2, 1, 16, 16, WOOD)
    m.box(15, 0, 2, 16, 16, 16, WOOD)
    m.box(1, 15, 2, 15, 16, 16, WOOD)
    m.box(1, 0, 2, 15, 1.2, 16, WOOD)
    m.box(1, 1.2, 15, 15, 15, 16, shade(WOOD, 0.75))
    for y in (5.6, 10.4):
        m.box(1, y, 2.5, 15, y + 0.8, 15, WOOD)
    widths = [1.3, 1.7, 1.1, 1.9, 1.4, 1.6, 1.2, 1.8, 1.5, 1.0]
    for row, base in enumerate((1.2, 6.4, 11.2)):
        x, i = 1.4, row * 3
        while x + widths[i % 10] < 14.6:
            w = widths[i % 10]
            height = 2.9 + ((i * 7 + row * 3) % 5) * 0.22
            m.box(x, base, 3.6 + (i % 3) * 0.3, x + w - 0.15, base + height, 13.5, BOOKS[(i + row) % len(BOOKS)])
            x += w
            i += 1
    return m


def counter():
    m = Mesh()
    m.box(0, 0, 1.2, 16, 14, 16, WHITE, PAINT)
    for x0, x1, knob in ((1, 7.6, 6.3), (8.4, 15, 9.0)):
        m.box(x0, 2, 0.6, x1, 13, 1.2, shade(WHITE, 0.93), PAINT)
        m.box(knob, 7.4, 0.2, knob + 0.7, 8.4, 0.6, BRASS)
    m.box(0, 14, 0, 16, 16, 16, MARBLE)
    return m


def desk():
    m = Mesh()
    m.box(0, 12.5, 1, 16, 14.5, 15, WOOD_LIGHT)
    m.box(9.5, 3.5, 2, 15, 12.5, 14, shade(WOOD_LIGHT, 0.9))
    for y in (4.3, 8.5):
        m.box(10.1, y, 1.5, 14.4, y + 3.4, 2, WOOD_LIGHT)
        m.box(11.6, y + 1.4, 1.1, 12.9, y + 2.0, 1.5, BRASS)
    for x, z in ((1.4, 2.6), (1.4, 13.4)):
        leg(m, x, z, 0, 12.5, WOOD_LIGHT, 0.6, 0.9)
    for x, z in ((10.3, 2.8), (14.2, 2.8), (10.3, 13.2), (14.2, 13.2)):
        leg(m, x, z, 0, 3.5, WOOD_LIGHT, 0.5, 0.7)
    return m


def fireplace():
    m = Mesh()
    m.box(0, 0, 2, 3.5, 10.5, 16, STONE)
    m.box(12.5, 0, 2, 16, 10.5, 16, STONE)
    m.box(0, 10.5, 2, 16, 13.5, 16, STONE_DARK)
    m.box(0, 13.5, 1, 16, 15, 16, WOOD_DARK)
    m.box(1.5, 15, 5, 14.5, 16, 16, STONE)
    m.box(3.5, 0, 13, 12.5, 10.5, 16, CHARCOAL)
    m.box(2, 0, 1, 14, 0.8, 13, STONE_DARK)
    m.rod((5, 1.7, 8), (11, 1.7, 9.6), 1.0, WOOD_DARK, sides=6)
    m.rod((5.6, 1.9, 10.6), (10.6, 1.9, 7.4), 0.9, shade(WOOD_DARK, 1.2), sides=6)
    # The fire is a picture behind the logs; put out, it is the dark of the hearth.
    m.picture([(12.5, 0.8, 12), (3.5, 0.8, 12), (3.5, 10.5, 12), (12.5, 10.5, 12)], "fire", CHARCOAL, GLOW)
    return m


def bench():
    m = Mesh()
    side = Mesh()
    side.box(1, 0, 3, 2.4, 7, 4.4, CHARCOAL)
    side.box(1, 0, 11.6, 2.4, 15.6, 13, CHARCOAL)
    side.box(0.7, 10, 3, 2.7, 10.9, 12.5, CHARCOAL)
    side.box(1, 7, 3, 2.4, 10, 4.4, CHARCOAL)
    m.add(side).add(side.mirrored_x())
    for z0, z1 in ((2.6, 5.4), (5.9, 8.7), (9.2, 11.4)):
        m.box(0.4, 7, z0, 15.6, 8, z1, WOOD)
    m.box(0.4, 10.2, 12, 15.6, 12.2, 12.9, WOOD)
    m.box(0.4, 13.2, 12.2, 15.6, 15.2, 13.1, WOOD)
    return m


def pouf():
    m = Mesh()
    m.lathe(8, 8, [(0, 0), (4.7, 0), (5.8, 2.2), (5.8, 5), (4.7, 7.2), (0, 7.2)], 8, rgb("#d9cbb8"), PAINT)
    m.prism(8, 8, 0.8, 7.2, 7.6, 6, shade(rgb("#d9cbb8"), 0.8), PAINT)
    return m


def pet_bed():
    m = Mesh()
    m.lathe(8, 8, [(0, 0), (6.8, 0), (7.4, 2), (7.2, 4.6), (6, 5), (5.2, 3.6), (5, 1.6), (0, 1.6)], 10, rgb("#cdbba0"), PAINT, sz=0.85)
    m.lathe(8, 8, [(0, 1.6), (4.8, 1.6), (4.5, 2.7), (0, 3.0)], 10, CREAM, FIXED, sz=0.85)
    return m


def nightstand():
    m = Mesh()
    for x, z in ((3.5, 4), (12.5, 4), (3.5, 13), (12.5, 13)):
        leg(m, x, z, 0, 2, WOOD_DARK, 0.5, 0.7)
    m.box(2.5, 2, 3, 13.5, 10, 14, WOOD)
    m.box(2, 10, 2.5, 14, 11, 14.5, shade(WOOD, 0.82))
    m.box(3.5, 5.5, 2.5, 12.5, 9, 3, WOOD_LIGHT)
    m.box(3.5, 2.8, 2.6, 12.5, 4.9, 3, WOOD_LIGHT)
    m.box(7.4, 6.9, 2.1, 8.6, 7.7, 2.5, BRASS)
    m.box(8.5, 11, 6, 12.5, 11.8, 11, BOOKS[0])
    m.box(9, 11.8, 6.5, 12.4, 12.5, 10.6, BOOKS[1])
    return m


def wardrobe():
    m = Mesh()
    m.box(0.5, 1, 2, 15.5, 15, 16, WOOD)
    m.box(0, 0, 1.5, 16, 1, 16, WOOD_DARK)
    m.box(0, 15, 1.2, 16, 16, 16, WOOD_DARK)
    for x0, x1, knob in ((1.2, 7.8, 6.9), (8.2, 14.8, 8.5)):
        m.box(x0, 2, 1.4, x1, 14, 2, WOOD_LIGHT, PAINT)
        m.box(x0 + 1, 3, 1.15, x1 - 1, 13, 1.4, shade(WOOD_LIGHT, 0.9), PAINT)
        m.box(knob, 7.4, 0.8, knob + 0.6, 9, 1.4, BRASS)
    return m


def piano():
    dark = rgb("#3b2a22")
    m = Mesh()
    m.box(0, 0, 7, 16, 15, 15.5, dark)
    m.box(0, 15, 6.5, 16, 16, 16, shade(dark, 1.25))
    m.box(0, 7.5, 2.5, 16, 9, 7, dark)
    m.box(0, 7.5, 2.5, 1, 10.5, 7, dark)
    m.box(15, 7.5, 2.5, 16, 10.5, 7, dark)
    m.box(1, 9, 3, 15, 9.7, 6.6, WHITE)
    x = 1.9
    for i in range(10):
        if i % 5 not in (2,):
            m.box(x, 9.7, 4.8, x + 0.6, 10.2, 6.6, CHARCOAL)
        x += 1.33
    m.box(1, 9.7, 6.6, 15, 11, 7, shade(dark, 1.25))
    m.box(3, 11.5, 6.4, 13, 14, 6.9, shade(dark, 1.5))
    m.box(0.2, 0, 3, 1.2, 7.5, 4.2, dark)
    m.box(14.8, 0, 3, 15.8, 7.5, 4.2, dark)
    m.box(6.6, 0, 5.8, 7.4, 0.5, 7, BRASS)
    m.box(8.6, 0, 5.8, 9.4, 0.5, 7, BRASS)
    return m


def stove():
    m = Mesh()
    m.box(0, 0, 1, 16, 14, 16, WHITE, PAINT)
    m.box(2, 2.5, 0.4, 14, 10.5, 1, CHARCOAL)
    m.box(4, 4.5, 0.2, 12, 8.5, 0.4, rgb("#2b3a44"))
    m.rod((3, 11.3, 0.2), (13, 11.3, 0.2), 0.35, METAL, sides=5)
    for x in (2.5, 5.5, 9.5, 12.5):
        m.box(x, 12.2, 0.5, x + 1, 13.2, 1, CHARCOAL)
    m.box(0, 14, 0, 16, 14.8, 16, STEEL)
    for x, z in ((4.5, 4.5), (11.5, 4.5), (4.5, 11.2), (11.5, 11.2)):
        m.prism(x, z, 2.2, 14.8, 15.3, 8, CHARCOAL)
    m.box(0, 14.8, 14.8, 16, 16, 16, STEEL)
    return m


def sink():
    m = Mesh()
    m.box(0, 0, 1.2, 16, 12, 16, WHITE, PAINT)
    for x0, x1, knob in ((1, 7.6, 6.3), (8.4, 15, 9.0)):
        m.box(x0, 2, 0.6, x1, 11, 1.2, shade(WHITE, 0.93), PAINT)
        m.box(knob, 6.4, 0.2, knob + 0.7, 7.4, 0.6, BRASS)
    m.box(0, 12, 0, 16, 14, 3.2, MARBLE)
    m.box(0, 12, 12.5, 16, 14, 16, MARBLE)
    m.box(0, 12, 3.2, 3, 14, 12.5, MARBLE)
    m.box(13, 12, 3.2, 16, 14, 12.5, MARBLE)
    m.box(3, 12, 3.2, 13, 12.5, 12.5, STEEL)
    m.prism(8, 14.2, 0.6, 14, 15.6, 6, METAL)
    m.rod((8, 15.3, 14.4), (8, 15.3, 10.4), 0.45, METAL, sides=5)
    m.box(7.6, 14.5, 10.2, 8.4, 15.2, 10.9, METAL)
    return m


def fridge():
    body = rgb("#eef0ee")
    m = Mesh()
    for x, z in ((2.6, 3.4), (13.4, 3.4), (2.6, 13.8), (13.4, 13.8)):
        m.box(x - 0.7, 0, z - 0.7, x + 0.7, 0.6, z + 0.7, CHARCOAL)
    m.box(1.5, 0.6, 2.6, 14.5, 16, 15, body, PAINT)
    m.pillow(1.5, 11, 1.9, 14.5, 15.9, 2.6, body, PAINT, 0.3)
    m.pillow(1.5, 0.8, 1.9, 14.5, 10.6, 2.6, body, PAINT, 0.3)
    m.box(12.2, 11.8, 1.1, 13, 14.8, 1.9, METAL)
    m.box(12.2, 4.6, 1.1, 13, 9.6, 1.9, METAL)
    return m


def bathtub():
    m = Mesh()
    m.lathe(8, 8, [(0, 2.2), (5.2, 2.2), (7.2, 5), (7.8, 10.2), (7.2, 10.7), (6.5, 10.2), (5.7, 5.4), (4.6, 4.2), (0, 4.2)], 10, WHITE, PAINT, sz=0.72)
    for x, z in ((3.6, 5.2), (12.4, 5.2), (3.6, 10.8), (12.4, 10.8)):
        m.ball(x, 1.2, z, 1.2, BRASS, sides=6, rings=2)
    m.rod((14.3, 10.2, 8), (14.3, 13.2, 8), 0.4, METAL, sides=5)
    m.rod((14.3, 13.0, 8), (12, 12.5, 8), 0.4, METAL, sides=5)
    return m


# ------------------------------ lights

def floor_lamp():
    m = Mesh()
    m.lathe(8, 8, [(0, 0), (3, 0), (3, 0.6), (1, 1.2), (0, 1.2)], 8, BRASS)
    m.prism(8, 8, 0.45, 1.2, 11.5, 6, BRASS)
    m.lathe(8, 8, [(4.8, 10.6), (3, 15.6)], 8, LIGHT, GLOW)
    return m


def table_lamp():
    m = Mesh()
    m.lathe(8, 8, [(0, 0), (2.2, 0), (2.6, 0.8), (1.6, 2.8), (1, 4.2), (0.5, 5), (0, 5)], 8, rgb("#dfe7e2"), PAINT)
    m.prism(8, 8, 0.35, 5, 6.2, 6, BRASS)
    m.lathe(8, 8, [(3.6, 5.8), (2.2, 9.8)], 8, LIGHT, GLOW)
    return m


def lantern():
    iron = rgb("#4b4a50")
    m = Mesh()
    m.box(5, 0, 5, 11, 0.8, 11, iron)
    for x in (5, 10.3):
        for z in (5, 10.3):
            m.box(x, 0.8, z, x + 0.7, 8, z + 0.7, iron)
    m.box(5.9, 0.8, 5.9, 10.1, 8, 10.1, LIGHT, GLOW)
    m.prism(8, 8, 4.7, 8, 10.6, 4, iron, r1=1.3)
    m.prism(8, 8, 0.9, 10.6, 11.4, 4, iron)
    m.rod((7, 11.4, 8), (8, 12.9, 8), 0.25, iron)
    m.rod((8, 12.9, 8), (9, 11.4, 8), 0.25, iron)
    return m


def garden_lamp():
    iron = rgb("#4b4a50")
    m = Mesh()
    m.prism(8, 8, 1.7, 0, 0.8, 6, iron)
    m.prism(8, 8, 0.6, 0.8, 10.5, 6, iron)
    m.prism(8, 8, 2.7, 10.5, 11, 6, iron)
    m.prism(8, 8, 2.2, 11, 14.2, 6, LIGHT, GLOW)
    m.lathe(8, 8, [(3.3, 14.2), (0.3, 16)], 6, iron)
    return m


def fairy_lights():
    m = Mesh()
    pts = [(0, 13.6), (4, 12.4), (8, 12.0), (12, 12.4), (16, 13.6)]
    for (xa, ya), (xb, yb) in zip(pts, pts[1:]):
        m.rod((xa, ya, 15.3), (xb, yb, 15.3), 0.18, CHARCOAL)
    for i, x in enumerate((1.6, 4.6, 8, 11.4, 14.4)):
        y = 12.0 + (x - 8) ** 2 * 0.025 - 0.9
        m.ball(x, y, 15.0, 0.8, (LIGHT, rgb("#ffd9b8"), rgb("#ffe6ee"))[i % 3], GLOW, sides=6, rings=2)
    return m


# ------------------------------ decor

def flower_pot():
    m = Mesh()
    pot(m, 8, 8, 3.2, 5.4, TERRACOTTA)
    for (x, y, z), color in (((6.1, 10.6, 7.1), PINK), ((9.7, 11.6, 8.6), YELLOW), ((8.3, 12.8, 6.4), ROSE)):
        m.rod((8, 4.8, 8), (x, y, z), 0.22, LEAF)
        m.ball(x, y + 0.6, z, 1.3, color, sides=6, rings=2)
    for a in (20, 140, 260):
        c, s = math.cos(math.radians(a)), math.sin(math.radians(a))
        m.sheet([(8, 5, 8), (8 + 2.2 * c - 0.9 * s, 7, 8 + 2.2 * s + 0.9 * c), (8 + 3.9 * c, 7.6, 8 + 3.9 * s),
                 (8 + 2.2 * c + 0.9 * s, 7, 8 + 2.2 * s - 0.9 * c)], LEAF_DARK)
    return m


def potted_fern():
    m = Mesh()
    pot(m, 8, 8, 3.4, 5.6, TERRACOTTA)
    for i in range(9):
        a = math.radians(i * 40 + 10)
        c, s = math.cos(a), math.sin(a)
        reach = 1.0 if i % 2 == 0 else 0.8
        line = [(0.3, 5.2, 0.5), (2.6 * reach, 9.5 * reach + 1, 1.1), (5.2 * reach, 10.6 * reach + 0.6, 0.9), (7.2 * reach, 8.4 * reach + 0.4, 0.1)]
        for (ra, ya, wa), (rb, yb, wb) in zip(line, line[1:]):
            m.sheet([(8 + ra * c - wa * s, ya, 8 + ra * s + wa * c), (8 + rb * c - wb * s, yb, 8 + rb * s + wb * c),
                     (8 + rb * c + wb * s, yb, 8 + rb * s - wb * c), (8 + ra * c + wa * s, ya, 8 + ra * s - wa * c)],
                    LEAF if i % 2 == 0 else LEAF_LIGHT)
    return m


def big_plant():
    m = Mesh()
    pot(m, 8, 8, 4.0, 6.2, CREAM, PAINT)
    m.rod((8, 5.6, 8), (8, 10.4, 8), 0.5, WOOD_DARK, sides=5)
    m.ball(8, 11.4, 8, 4.3, LEAF_DARK, sides=7, rings=3)
    m.ball(9.9, 13.1, 6.9, 2.6, LEAF, sides=6, rings=3)
    m.ball(6.2, 13.2, 9.3, 2.4, LEAF_LIGHT, sides=6, rings=3)
    return m


def vase():
    m = Mesh()
    m.lathe(8, 8, [(0, 0), (2.0, 0), (2.3, 0.5), (3.6, 3.2), (3.7, 4.6), (2.6, 7), (1.5, 8.6), (1.5, 9.4), (2.2, 10.2),
                   (1.7, 10.2), (1.2, 9.3), (0, 9.3)], 8, rgb("#cfdfe8"), PAINT)
    for (x, y, z), color, r in (((6.2, 13.8, 7.2), ROSE, 1.1), ((9.8, 13.2, 8.9), PINK, 1.1), ((8.3, 14.9, 8.3), YELLOW, 0.9)):
        m.rod((8, 9.2, 8), (x, y, z), 0.2, LEAF)
        m.ball(x, y + 0.4, z, r, color, sides=6, rings=2)
    return m


def painting():
    """A square canvas in a frame, on the wall behind its cell: the canvas is a picture."""
    frame = rgb("#a8824a")
    m = Mesh()
    m.box(1.5, 2, 15, 14.5, 3.2, 16, frame)
    m.box(1.5, 13.8, 15, 14.5, 15, 16, frame)
    m.box(1.5, 3.2, 15, 2.7, 13.8, 16, frame)
    m.box(13.3, 3.2, 15, 14.5, 13.8, 16, frame)
    m.picture([(13.3, 3.2, 15.4), (2.7, 3.2, 15.4), (2.7, 13.8, 15.4), (13.3, 13.8, 15.4)], "painting")
    return m


def wall_clock():
    m = Mesh()
    m.extrude_z(circle(8, 8, 5.3, 12), 14.6, 16, BRASS)
    m.extrude_z(circle(8, 8, 4.6, 12), 14.3, 14.6, WHITE)
    m.box(7.7, 8, 14.05, 8.3, 11.2, 14.3, CHARCOAL)
    m.box(8, 7.7, 14.05, 11.6, 8.3, 14.3, CHARCOAL)
    m.extrude_z(circle(8, 8, 0.6, 6), 13.9, 14.3, BRASS)
    for x, y in ((8, 11.9), (8, 4.1), (11.9, 8), (4.1, 8)):
        m.box(x - 0.3, y - 0.3, 14.15, x + 0.3, y + 0.3, 14.3, CHARCOAL)
    return m


def curtains():
    cloth = rgb("#e7d9c6")
    m = Mesh()
    m.rod((0, 15.2, 14.2), (16, 15.2, 14.2), 0.35, BRASS, sides=6)
    side = Mesh()
    for i, x0 in enumerate((0.3, 1.9, 3.5)):
        z = 13.3 + 0.55 * (i % 2)
        side.box(x0, 0.5, z, x0 + 1.6, 15, z + 1.0, cloth if i % 2 == 0 else shade(cloth, 0.93), PAINT)
    side.box(0.2, 6, 13.1, 5.2, 6.8, 15.0, BRASS)
    m.add(side).add(side.mirrored_x())
    return m


def rug():
    """A woven rug: its top is a picture."""
    m = Mesh()
    m.box(0.5, 0, 0.5, 15.5, 0.5, 15.5, rgb("#ecd6b4"), faces="xXyzZ")
    m.picture([(15.5, 0.5, 0.5), (0.5, 0.5, 0.5), (0.5, 0.5, 15.5), (15.5, 0.5, 15.5)], "rug")
    return m


def wall_shelf():
    m = Mesh()
    m.box(0.5, 7, 10.5, 15.5, 8, 16, WOOD)
    for x in (2.5, 12.7):
        m.extrude_x([(16, 7), (16, 3.5), (11.5, 7)], x, x + 0.8, WOOD_DARK)
    m.lathe(4, 13, [(0, 8), (1.3, 8), (1.7, 10), (0, 10)], 6, TERRACOTTA)
    m.ball(4, 11.2, 13, 1.5, LEAF, sides=6, rings=2)
    m.box(7, 8, 11.5, 7.9, 11.4, 15, BOOKS[0])
    m.box(7.9, 8, 11.5, 8.7, 11, 15, BOOKS[1])
    m.box(8.7, 8, 11.5, 9.7, 11.8, 15, BOOKS[3])
    m.box(11.4, 8, 14, 14.6, 12, 14.6, WOOD_LIGHT)
    m.face([(11.9, 8.5, 13.98), (14.1, 8.5, 13.98), (14.1, 11.5, 13.98), (11.9, 11.5, 13.98)], (0, 0, -1), PINK)
    return m


def teddy():
    m = Mesh()
    m.ball(8, 3.7, 8.6, 3.4, TAN, PAINT, sides=7, rings=3)
    m.ball(8, 8.7, 8.2, 2.7, TAN, PAINT, sides=7, rings=3)
    m.ball(6, 10.9, 8.4, 1.0, TAN, PAINT, sides=5, rings=2)
    m.ball(10, 10.9, 8.4, 1.0, TAN, PAINT, sides=5, rings=2)
    m.ball(8, 8.0, 5.9, 1.2, CREAM, FIXED, sides=6, rings=2)
    m.box(7.6, 8.3, 4.6, 8.4, 8.8, 5.0, CHARCOAL)
    m.box(6.8, 9.3, 5.7, 7.3, 9.8, 6.0, CHARCOAL)
    m.box(8.7, 9.3, 5.7, 9.2, 9.8, 6.0, CHARCOAL)
    m.ball(4.9, 5.1, 8, 1.3, TAN, PAINT, sides=5, rings=2)
    m.ball(11.1, 5.1, 8, 1.3, TAN, PAINT, sides=5, rings=2)
    m.ball(6, 1.3, 6.4, 1.5, TAN, PAINT, sides=5, rings=2)
    m.ball(10, 1.3, 6.4, 1.5, TAN, PAINT, sides=5, rings=2)
    return m


def cake():
    m = Mesh()
    m.lathe(8, 8, [(0, 0), (5.6, 0), (5.9, 0.5), (0, 0.5)], 10, WHITE)
    m.prism(8, 8, 4.4, 0.5, 5, 10, rgb("#f1dcb8"))
    m.lathe(8, 8, [(4.6, 4.2), (4.7, 5.4), (4.2, 5.9), (0, 5.9)], 10, rgb("#f6b8c8"), PAINT)
    for i in range(6):
        a = math.radians(i * 60)
        m.ball(8 + 3.2 * math.cos(a), 6.4, 8 + 3.2 * math.sin(a), 0.7, RED, sides=5, rings=2)
    m.prism(8, 8, 0.35, 5.9, 8.2, 6, WHITE)
    m.lathe(8, 8, [(0, 8.2), (0.45, 8.7), (0, 9.6)], 5, FLAME_CORE, FIRE, caps=False)
    return m


def mailbox():
    body = rgb("#e1e6ea")
    m = Mesh()
    m.box(7.2, 0, 7.2, 8.8, 9, 8.8, WOOD_DARK)
    arch = [(4.5, 9), (11.5, 9), (11.5, 12), (10.6, 13.6), (8, 14.4), (5.4, 13.6), (4.5, 12)]
    m.extrude_z(arch, 3.5, 12.5, body, PAINT)
    m.face([(x * 0.86 + 8 * 0.14, y * 0.86 + 11.6 * 0.14, 3.44) for x, y in arch], (0, 0, -1), shade(body, 0.82), PAINT)
    m.box(6.5, 11.5, 3.3, 9.5, 11.9, 3.46, CHARCOAL)
    m.box(11.5, 10, 7, 11.8, 13.4, 7.5, RED)
    m.box(11.5, 12.4, 7.5, 11.8, 13.4, 9.3, RED)
    return m


def birdhouse():
    roof = rgb("#a8523f")
    m = Mesh()
    m.box(7.3, 0, 7.3, 8.7, 9.5, 8.7, WOOD_DARK)
    m.box(4, 9.5, 4, 12, 10.2, 12, WOOD_DARK)
    m.box(4.8, 10.2, 4.8, 11.2, 13.6, 11.2, WOOD_LIGHT, PAINT)
    m.extrude_z([(4.8, 13.6), (11.2, 13.6), (8, 15.2)], 4.8, 11.2, WOOD_LIGHT, PAINT)
    m.extrude_z([(3.7, 13.0), (8, 15.6), (8, 16), (3.4, 13.5)], 4.2, 11.8, roof)
    m.extrude_z([(12.3, 13.0), (12.6, 13.5), (8, 16), (8, 15.6)], 4.2, 11.8, roof)
    m.face([(x, y, 4.76) for x, y in circle(8, 12, 1.1, 8)], (0, 0, -1), CHARCOAL)
    m.rod((8, 10.9, 4.8), (8, 10.9, 3.4), 0.25, WOOD_DARK)
    return m


def swing():
    rope = rgb("#d8cdb4")
    m = Mesh()
    m.box(0.3, 0, 7.2, 1.7, 14.6, 8.8, WOOD)
    m.box(14.3, 0, 7.2, 15.7, 14.6, 8.8, WOOD)
    m.box(0, 14.6, 7.1, 16, 16, 8.9, WOOD)
    m.rod((4.2, 14.6, 8), (4.2, 5.2, 8), 0.2, rope)
    m.rod((11.8, 14.6, 8), (11.8, 5.2, 8), 0.2, rope)
    m.box(3.2, 4.5, 5.6, 12.8, 5.2, 10.4, WOOD_LIGHT)
    return m


def picnic():
    m = Mesh()
    # The blanket is a quilt: a picture.
    m.box(0, 0, 0, 16, 0.3, 16, CREAM, faces="xXyzZ")
    m.picture([(16, 0.3, 0), (0, 0.3, 0), (0, 0.3, 16), (16, 0.3, 16)], "quilt")
    ring = lambda x0, z0, x1, z1, y: [(x1, y, z1), (x0, y, z1), (x0, y, z0), (x1, y, z0)]
    m.loft([ring(9.6, 9.1, 14.4, 13.4, 0.3), ring(9, 8.5, 15, 14, 4)], STRAW)
    m.box(8.8, 4, 8.3, 15.2, 4.5, 14.2, shade(STRAW, 0.85))
    pts = [(12, 4.4, 8.7), (12, 6.6, 9.6), (12, 7.5, 11.25), (12, 6.6, 12.9), (12, 4.4, 13.8)]
    for a, b in zip(pts, pts[1:]):
        m.rod(a, b, 0.3, shade(STRAW, 0.85))
    m.ball(4, 1.2, 5, 0.95, RED, sides=6, rings=2)
    m.ball(5.7, 1.2, 4.1, 0.95, rgb("#9cc24b"), sides=6, rings=2)
    m.lathe(4.6, 10.6, [(0, 0.3), (2.1, 0.3), (2.3, 0.65), (0, 0.65)], 8, WHITE)
    return m


def rose_arch():
    """Three cells high: two posts as tall as a door and an arc over them — one walks under it —,
    with roses climbing both posts and the arc."""
    m = Mesh()
    spring = 31.0  # where the posts end and the arc begins
    m.box(0.3, 0, 7.1, 1.7, spring, 8.9, WHITE)
    m.box(14.3, 0, 7.1, 15.7, spring, 8.9, WHITE)
    arc = [(8 + 7 * math.cos(math.radians(a)), spring + 7 * math.sin(math.radians(a))) for a in range(0, 181, 30)]
    for (xa, ya), (xb, yb) in zip(arc, arc[1:]):
        m.rod((xa, ya, 8), (xb, yb, 8), 0.7, WHITE)
    # The roses: up the posts by turns before and behind them, then along the arc.
    spots = [(1, 3.2, 6.9), (1, 8.6, 9.2), (1, 14.4, 6.9), (1, 20.2, 9.2), (1, 26.0, 6.9),
             (15, 4.4, 9.1), (15, 10.0, 6.9), (15, 15.8, 9.1), (15, 21.6, 6.9), (15, 27.4, 9.1)]
    spots += [(x, y, 8 + (0.9 if i % 2 else -0.9)) for i, (x, y) in enumerate(arc)]
    for i, (x, y, z) in enumerate(spots):
        m.ball(x, y, z, 1.25, LEAF_DARK if i % 2 else LEAF, sides=6, rings=2)
        m.ball(x + (0.5 if i % 2 else -0.5), y + 0.5, z + (0.7 if z < 8 else -0.7) * -1, 0.75, ROSE if i % 3 else PINK, sides=5, rings=2)
    return m


# ------------------------------ the small things of a house and a garden

def gate():
    """A garden gate across its cell, the hinge at x = 0: the game swings it open around there, as
    it does a door. Its rails are at the heights of the rails of a fence: a fence runs into it."""
    m = Mesh()
    m.box(0, 0.6, 7, 1.7, 15.4, 9, WOOD, PAINT)
    m.box(14.3, 0.6, 7, 16, 15.4, 9, WOOD, PAINT)
    for y in (4.8, 11.2):
        m.box(1.7, y, 7.1, 14.3, y + 2.4, 8.9, WOOD, PAINT, faces="yYzZ")
    for i, x in enumerate((2.5, 5.5, 8.5, 11.5)):
        m.box(x, 1.6, 7.5, x + 2, 14.7 if i in (1, 2) else 13.8, 8.5, shade(WOOD, 0.9), PAINT)
    m.box(13.6, 8.6, 6.5, 16, 9.8, 7, IRON)
    for y in (5.3, 11.7):
        m.box(0, y, 6.7, 3.4, y + 1.4, 7, IRON)
    return m


SHUTTER_THICK = 3.0  # World/Shapes.hpp has the same number: SHUTTER_THICK


def shutter():
    """A shutter of slats in a frame. It is modeled lying on the floor of its cell, the hinge along
    its back edge: so it is a hatch, and the game stands it up against the back of the cell — the
    shutter beside a window — and lifts it under the ceiling when it was put up there. Its two
    faces are alike: either may look into the room."""
    t = SHUTTER_THICK
    m = Mesh()
    m.box(0, 0, 0, 2, t, 16, WOOD, PAINT)
    m.box(14, 0, 0, 16, t, 16, WOOD, PAINT)
    for z0, z1 in ((0, 2), (7.1, 8.9), (14, 16)):
        m.box(2, 0, z0, 14, t, z1, WOOD, PAINT, faces="yYzZ")
    m.box(2, 0.9, 2, 14, t - 0.9, 14, shade(WOOD, 0.7), PAINT, faces="yY")
    for z0 in (2.375, 3.95, 5.525, 9.275, 10.85, 12.425):
        m.box(2, t - 0.9, z0, 14, t - 0.4, z0 + 1.2, shade(WOOD, 0.88), PAINT, faces="YzZ")
        m.box(2, 0.4, z0, 14, 0.9, z0 + 1.2, shade(WOOD, 0.88), PAINT, faces="yzZ")
    return m


def ladder():
    """Two rails and four rungs on the wall behind its cell; the rungs go on evenly from a ladder
    into the one over it."""
    m = Mesh()
    for x in (2.2, 12.2):
        m.box(x, 0, 14.2, x + 1.6, 16, 16, WOOD, PAINT)
    for y in (2, 6, 10, 14):
        m.box(3.8, y - 0.6, 14.6, 12.2, y + 0.6, 15.6, shade(WOOD, 0.9), PAINT, faces="yYzZ")
    return m


def chain():
    """Four links through the middle of the cell, each across the next. They reach a little past
    the floor and the ceiling of the cell: into the links of a chain over and under it, and to the
    ring of a lantern that hangs there."""
    m = Mesh()
    for i, y in enumerate((2, 6, 10, 14)):
        link = Mesh()
        color = CHAIN_STEEL if i % 2 == 0 else shade(CHAIN_STEEL, 1.3)
        for x in (6.8, 8.65):
            link.box(x, y - 2.8, 7.725, x + 0.55, y + 2.8, 8.275, color)
        for y0 in (y - 2.8, y + 2.25):
            link.box(7.35, y0, 7.725, 8.65, y0 + 0.55, 8.275, color, faces="yYzZ")
        m.add(link if i % 2 == 0 else link.turned(90))
    return m


def chain_across():
    """The chain put on the side of a block: it runs from the back of its cell to its front."""
    return chain().tilted(90, 8, 8)


def flame(m, x, y, z, size=1.0):
    """A flame over a point: orange below, its tip yellow."""
    m.lathe(x, z, [(0.9 * size, y), (1.45 * size, y + 1.1 * size), (0.95 * size, y + 2.6 * size)], 6, FLAME, FIRE, caps=False)
    m.lathe(x, z, [(0.95 * size, y + 2.6 * size), (0, y + 4.4 * size)], 6, FLAME_CORE, FIRE, caps=False)


def candle():
    """A candle in a little holder with a handle."""
    m = Mesh()
    m.lathe(8, 8, [(0, 0), (2.7, 0), (3.0, 0.5), (2.5, 0.9), (0, 0.9)], 8, BRASS)
    m.box(10.4, 0.2, 7.4, 12.3, 0.9, 8.6, BRASS)
    m.prism(8, 8, 1.15, 0.9, 6.4, 8, WAX, PAINT)
    m.box(7.85, 6.4, 7.85, 8.15, 7.1, 8.15, CHARCOAL)
    m.lathe(8, 8, [(0.1, 6.9), (0.62, 7.6), (0.42, 8.5), (0, 9.6)], 5, FLAME_CORE, FIRE, caps=False)
    return m


TORCH_LENGTH = 11.4  # from its foot to the top of what burns


def torch_stick():
    m = Mesh()
    m.prism(8, 8, 0.75 * 1.4142, 0, 9.6, 4, WOOD_DARK, r1=0.95 * 1.4142)
    m.prism(8, 8, 1.5, 8.8, 9.8, 6, IRON)
    m.prism(8, 8, 1.35, 9.8, TORCH_LENGTH, 6, CHARCOAL, r1=1.1)
    return m


def torch():
    """A torch standing on the floor."""
    m = torch_stick()
    flame(m, 8, TORCH_LENGTH - 0.4, 8)
    return m


def torch_wall():
    """The torch on the wall behind its cell: it leans out of an iron ring there into the room,
    and its flame stands upright."""
    lean = math.radians(24)
    foot_y, foot_z = 1.4, 15.3
    m = torch_stick().moved(0, foot_y, foot_z - 8).tilted(-math.degrees(lean), foot_y, foot_z)
    head = TORCH_LENGTH - 0.4
    flame(m, 8, foot_y + head * math.cos(lean), foot_z - head * math.sin(lean))
    m.box(6.8, 4.3, 12.9, 9.2, 5.3, 16, IRON)
    return m


def ivy_leaf(m, x, y, turn, size, light, dark):
    """A leaf of ivy that hangs from a point of the wall behind the cell: its tip down — turned
    aside by `turn` — and out of the wall; one half of it lighter than the other."""
    ca, sa = math.cos(turn), math.sin(turn)

    def at(across, down):
        return (x + (across * ca + down * sa) * size, y - (down * ca - across * sa) * size, 15.5 - 0.55 * down * size)

    base, tip = at(0, 0), at(0, 2.6)
    m.sheet([base, at(1.0, 0.55), at(0.75, 1.7), tip], light)
    m.sheet([base, tip, at(-0.75, 1.7), at(-1.0, 0.55)], dark)


def vine():
    """Ivy on the wall behind its cell: three stems from the top of the cell to its foot — they go
    on into a vine over and under it — and leaves along them, by turns to the left and the right."""
    m = Mesh()
    greens = ((LEAF, LEAF_DARK), (LEAF_LIGHT, LEAF), (LEAF, LEAF_DARK), (LEAF_DARK, shade(LEAF_DARK, 0.8)), (LEAF_LIGHT, LEAF))
    count = 0
    for s, x0 in enumerate((3.6, 8.1, 12.5)):
        # A stem wanders a little and ends where it began: the stem of the next cell is there.
        points = [(x0 + (0.0 if k in (0, 4) else 0.9 * math.sin((k + s) * 2.1)), 16.0 - 4 * k) for k in range(5)]
        for (xa, ya), (xb, yb) in zip(points, points[1:]):
            m.face([(xa - 0.2, ya, 15.7), (xa + 0.2, ya, 15.7), (xb + 0.2, yb, 15.7), (xb - 0.2, yb, 15.7)], (0, 0, -1), STEM)
        for k in range(8):
            along = (k + 0.35) / 8 * 4
            part = min(3, int(along))
            x = points[part][0] + (points[part + 1][0] - points[part][0]) * (along - part)
            side = 1 if (k + s) % 2 == 0 else -1
            size = (1.25, 1.0, 1.4, 1.1)[(k + 3 * s) % 4]
            turn = side * math.radians((38, 55, 24)[(k + s) % 3])
            light, dark = greens[count % 5]
            ivy_leaf(m, x + side * 0.15, 16.0 - 4 * along, turn, size, light, dark)
            count += 1
    return m


# ------------------------------ parts of the house

def window():
    m = Mesh()
    m.box(0, 0, 6.5, 16, 1.6, 9.5, WHITE, PAINT)
    m.box(0, 14.4, 6.5, 16, 16, 9.5, WHITE, PAINT)
    m.box(0, 1.6, 6.5, 1.6, 14.4, 9.5, WHITE, PAINT)
    m.box(14.4, 1.6, 6.5, 16, 14.4, 9.5, WHITE, PAINT)
    m.box(7.4, 1.6, 7.2, 8.6, 14.4, 8.8, WHITE, PAINT)
    m.box(1.6, 7.4, 7.2, 14.4, 8.6, 8.8, WHITE, PAINT)
    m.box(0, 0, 5.2, 16, 0.9, 6.5, WHITE, PAINT)
    m.box(1.6, 1.6, 7.7, 14.4, 14.4, 8.3, GLASS_TINT, GLASS)
    return m


def door():
    """Two cells high; the hinge at x = 0: the game swings it open around there. Its two sides are
    a picture, the handle away from the hinge on both."""
    wood = rgb("#d2703a")
    m = Mesh()
    m.box(0.6, 0, 6.2, 15.4, 31.6, 8.8, wood, PAINT, faces="xXyY")
    m.picture([(15.4, 0, 6.2), (0.6, 0, 6.2), (0.6, 31.6, 6.2), (15.4, 31.6, 6.2)], "door", part=PAINT, rect=(1, 0, 0, 1))
    m.picture([(0.6, 0, 8.8), (15.4, 0, 8.8), (15.4, 31.6, 8.8), (0.6, 31.6, 8.8)], "door", part=PAINT)
    m.ball(14.05, 15.2, 5.5, 0.8, BRASS, sides=6, rings=2)
    m.ball(14.05, 15.2, 9.5, 0.8, BRASS, sides=6, rings=2)
    return m


# The order is the order of the game's list: add new models at the end.
# ------------------------------ figures of stone: in a niche, on a pedestal, under a beam, on a wall

def _folds(cx, cz, r, y, sides, depth, sx=1.0, sz=1.0):
    """A ring of a dress: every other point lies deeper — a fold."""
    return [(cx + r * (1 - depth * (i % 2)) * sx * math.cos(2 * math.pi * i / sides), y,
             cz + r * (1 - depth * (i % 2)) * sz * math.sin(2 * math.pi * i / sides)) for i in range(sides)]


def _figure(m, top, bowl):
    """A standing figure in a long dress on a low plinth, the top of its head at `top`: a dress in
    folds to the waist, a body, a head with its hair. `bowl` — its right arm is bent and holds a
    bowl out; else both arms hang. All of it takes the paint of its cell: marble as it is, bronze
    when painted."""
    foot = 1.5
    h = top - foot
    waist, chest, shoulders, neck = foot + h * 0.50, foot + h * 0.66, foot + h * 0.775, foot + h * 0.80
    head = foot + h * 0.915
    stone, dress, hair, base = MARBLE, shade(MARBLE, 0.94), shade(MARBLE, 0.84), shade(MARBLE, 0.88)
    m.box(3.6, 0, 4.2, 12.4, foot, 11.8, base, PAINT)
    rings = []
    for k in range(7):
        t = k / 6
        rings.append(_folds(8, 8, 3.5 - 1.2 * t, foot + (waist - foot) * t, 16, 0.14 * (1 - t), sz=0.82))
    m.loft(rings, dress, PAINT, cap_start=True, cap_end=False)
    m.lathe(8, 8, [(2.3, waist), (2.55, waist + 0.6), (2.9, chest), (3.2, shoulders - 0.7), (2.5, shoulders), (1.05, neck), (0.95, neck + 0.9)],
            10, stone, PAINT, sz=0.64, caps=False)
    m.box(5.9, waist - 0.25, 6.2, 10.1, waist + 0.45, 9.8, hair, PAINT)  # a belt
    m.ball(8, head, 8, 1.95, stone, PAINT, sides=8, rings=4, sy=1.13)
    m.ball(8, head + 0.3, 8.5, 2.05, hair, PAINT, sides=8, rings=4, sy=1.02)
    m.ball(8, head + 0.2, 10.3, 1.0, hair, PAINT, sides=6, rings=2)
    m.rod((4.7, shoulders - 0.5, 8), (4.3, waist - 0.6, 7.6), 0.72, stone, PAINT, sides=5)
    if bowl:
        m.rod((11.3, shoulders - 0.5, 8), (11.8, chest - 1.9, 7.7), 0.72, stone, PAINT, sides=5)
        m.rod((11.8, chest - 1.9, 7.7), (10.6, chest - 1.1, 4.7), 0.66, stone, PAINT, sides=5)
        m.lathe(10.5, 4.2, [(0, chest - 0.9), (1.25, chest - 0.55), (1.35, chest - 0.3), (0, chest - 0.3)], 8, hair, PAINT)
    else:
        m.rod((11.3, shoulders - 0.5, 8), (11.7, waist - 0.6, 7.6), 0.72, stone, PAINT, sides=5)
    return m


def statue():
    """Two cells high: a figure that holds a bowl out, for a niche and a garden."""
    return _figure(Mesh(), 27.6, True)


def caryatid():
    """Two cells high, to the very top of the second: a figure that carries a beam — a cushion and
    a slab on its head, where a column has its capital."""
    m = _figure(Mesh(), 27.0, False)
    m.lathe(8, 8, [(1.6, 26.6), (2.5, 27.5), (3.6, 29.1), (3.95, 29.8)], 10, shade(MARBLE, 0.92), PAINT, caps=False)
    m.box(3.3, 29.8, 3.3, 12.7, 32, 12.7, shade(MARBLE, 0.88), PAINT)
    return m


def bust():
    """A head and shoulders on a turned foot: for a pedestal, a niche, a shelf."""
    m = Mesh()
    stone, hair, base = MARBLE, shade(MARBLE, 0.84), shade(MARBLE, 0.88)
    m.lathe(8, 8, [(0, 0), (2.7, 0), (2.8, 0.6), (1.6, 1.5), (1.5, 3.2), (2.3, 4.2), (0, 4.2)], 10, base, PAINT)
    m.lathe(8, 8, [(2.5, 4.2), (3.5, 5.2), (3.75, 7.0), (3.0, 8.0), (1.1, 8.7), (1.0, 9.8)], 10, stone, PAINT, sz=0.62, caps=False)
    m.ball(8, 11.9, 8, 2.15, stone, PAINT, sides=8, rings=4, sy=1.13)
    m.ball(8, 12.2, 8.55, 2.25, hair, PAINT, sides=8, rings=4, sy=1.02)
    m.ball(8, 12.1, 10.5, 1.05, hair, PAINT, sides=6, rings=2)
    return m


def gargoyle():
    """A beast that leans out of the wall behind its cell: a long neck, a head with an open
    mouth, two ears, two wings laid back, paws that hold on to the wall."""
    m = Mesh()
    stone, dark = STONE, shade(STONE, 0.82)
    m.rod((8, 9.2, 16), (8, 10.4, 6.6), 2.2, stone, PAINT, sides=6)
    m.ball(8, 10.9, 5.4, 2.4, stone, PAINT, sides=7, rings=3)
    m.box(6.9, 9.9, 1.6, 9.1, 11.2, 4.4, stone, PAINT)
    m.box(7.1, 8.5, 2.2, 8.9, 9.2, 4.6, dark, PAINT)
    for x in (6.5, 9.5):
        m.prism(x, 6.0, 0.55, 12.6, 14.5, 4, dark, PAINT, r1=0.05)
        m.box(x - 0.8, 6.0, 12.4, x + 0.8, 8.4, 16, dark, PAINT)
    for side in (-1, 1):
        m.sheet([(8 + side * 1.6, 10.8, 12.6), (8 + side * 6.8, 15.2, 14.6), (8 + side * 5.2, 8.6, 15.8)], dark, PAINT)
    return m


MODELS = [
    ("table", table), ("chair", chair), ("stool", stool), ("armchair", armchair), ("sofa", sofa), ("bed", bed),
    ("bookshelf", bookshelf), ("counter", counter), ("desk", desk), ("fireplace", fireplace), ("bench", bench), ("pouf", pouf),
    ("pet_bed", pet_bed), ("nightstand", nightstand), ("wardrobe", wardrobe), ("piano", piano), ("stove", stove), ("sink", sink),
    ("fridge", fridge), ("bathtub", bathtub), ("floor_lamp", floor_lamp), ("table_lamp", table_lamp), ("lantern", lantern),
    ("garden_lamp", garden_lamp), ("fairy_lights", fairy_lights), ("flower_pot", flower_pot), ("potted_fern", potted_fern),
    ("big_plant", big_plant), ("vase", vase), ("painting", painting), ("wall_clock", wall_clock), ("curtains", curtains),
    ("rug", rug), ("wall_shelf", wall_shelf), ("teddy", teddy), ("cake", cake), ("mailbox", mailbox), ("birdhouse", birdhouse),
    ("swing", swing), ("picnic", picnic), ("rose_arch", rose_arch), ("window", window), ("door", door),
    ("gate", gate), ("shutter", shutter), ("ladder", ladder), ("chain", chain), ("chain_across", chain_across),
    ("candle", candle), ("torch", torch), ("torch_wall", torch_wall), ("vine", vine),
    ("statue", statue), ("caryatid", caryatid), ("bust", bust), ("gargoyle", gargoyle),
]


def main():
    os.makedirs(OUT, exist_ok=True)
    total = 0
    painted = []
    for name, make in MODELS:
        mesh = make()
        write(os.path.join(OUT, name + ".gltf"), mesh, name, PICTURES)
        painted.append(mesh.painted())
        total += len(mesh.tris)
        xs = [p[i] for t in mesh.tris for p in t[:3] for i in (0,)]
        ys = [p[1] for t in mesh.tris for p in t[:3]]
        zs = [p[2] for t in mesh.tris for p in t[:3]]
        print("%-13s %4d triangles   x %5.1f..%5.1f  y %5.1f..%5.1f  z %5.1f..%5.1f" % (name, len(mesh.tris), min(xs), max(xs), min(ys), max(ys), min(zs), max(zs)))
    lines = ["#pragma once", "", '#include "Generated/AtlasTiles.hpp"', "", "#include <cstdint>", "",
             "// Generated by Tools/make_models.py: the models of the furniture, in the order of the `models`",
             "// field of the game script. Do not edit by hand.", "namespace nl::Model {", "", "enum Id : int16_t {", "    NONE = -1,"]
    lines += ["    %s = %d," % (name.upper(), i) for i, (name, _) in enumerate(MODELS)]
    lines += ["    COUNT = %d," % len(MODELS), "};", "", "inline constexpr const char *NAMES[COUNT] = {"]
    lines += ["    " + ", ".join('"%s"' % name for name, _ in MODELS[i:i + 6]) + "," for i in range(0, len(MODELS), 6)]
    lines += ["};", "", "// Whether a model has faces that take the paint of its cell.", "inline constexpr bool PAINTED[COUNT] = {"]
    lines += ["    " + ", ".join("true" if v else "false" for v in painted[i:i + 10]) + "," for i in range(0, len(painted), 10)]
    lines += ["};", "", "// The tiles of the atlas the faces of the models show: a face names its tile by its number here —",
              "// the whole part of the u of its vertices —, 0 is a face of a flat color.",
              "inline constexpr uint8_t PICTURES[] = {"]
    lines += ["    Atlas::WHITE, " + ", ".join("Atlas::" + name.upper() for name in PICTURES) + ","]
    lines += ["};", "inline constexpr int PICTURE_COUNT = %d;" % (len(PICTURES) + 1), "", "} // namespace nl::Model", ""]
    with open(LIST, "w") as f:
        f.write("\n".join(lines))
    print("Neverland: %d models, %d triangles" % (len(MODELS), total))


if __name__ == "__main__":
    main()
