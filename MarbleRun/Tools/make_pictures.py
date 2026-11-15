"""Draws the pictures of the game: the tiles of the three tracks, the marble, a spark.

    python3 -I Tools/make_pictures.py
"""
import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from picture import mix, smooth, write

ASSETS = pathlib.Path(__file__).parent.parent / "Assets"
SIZE = 512
GAP = 0.022    # between two tiles, in shares of a tile
CORNER = 0.12  # the round corner of a tile
BEVEL = 0.03   # its slanting edge

# The two colors of the tiles of a level.
TILES = {
    "Morning": ((0.97, 0.95, 0.90), (0.36, 0.72, 0.86)),
    "Sunset": ((1.00, 0.86, 0.68), (0.93, 0.47, 0.36)),
    "Night": ((0.42, 0.44, 0.72), (0.20, 0.20, 0.42)),
}


def tile(x, y):
    """Which of the two tiles a point is on, how deep inside it, and the way to its nearest edge."""
    column, row = int(x * 2), int(y * 2)
    u, v = x * 2 % 1 - 0.5, y * 2 % 1 - 0.5
    reach = 0.5 - GAP - CORNER
    a, b = abs(u) - reach, abs(v) - reach
    if a > 0 and b > 0:
        out = math.hypot(a, b)
        inside, way = CORNER - out, (a / out, b / out)
    else:
        inside, way = CORNER - max(a, b), (1, 0) if a > b else (0, 1)
    return (column + row) % 2, inside, (math.copysign(way[0], u), math.copysign(way[1], v))


def tiles(light, dark):
    def color(x, y):
        which, inside, _ = tile(x, y)
        base = dark if which else light
        # The middle of a tile is a shade lighter than its edge, the gap is dark.
        shade = mix(base, tuple(min(1, channel * 1.06) for channel in base), smooth(0.05, 0.3, inside))
        return mix(tuple(channel * 0.45 for channel in base), shade, smooth(-0.006, 0.006, inside))
    return color


def tiles_normal(x, y):
    """The edges of the tiles slant: the light catches them."""
    _, inside, way = tile(x, y)
    slant = 0.55 * smooth(-0.004, 0.004, inside) * (1 - smooth(BEVEL * 0.6, BEVEL, inside))
    length = math.sqrt(1 + slant * slant)
    # The picture goes down where the normal goes up: y is turned over.
    return (0.5 + 0.5 * way[0] * slant / length, 0.5 - 0.5 * way[1] * slant / length, 0.5 + 0.5 / length)


def marble(x, y):
    """Ribbons in a deep blue glass, wound from pole to pole."""
    around, down = math.tau * x, math.pi * (y - 0.5)
    wound = 2 * around + 3.2 * math.sin(down) + 0.5 * math.sin(3 * around + 4 * down)
    ribbon = math.sin(wound)
    blue, sky = (0.04, 0.16, 0.55), (0.10, 0.50, 0.92)
    color = mix(blue, sky, 0.5 + 0.5 * math.sin(wound * 0.5 + 1.3))
    color = mix(color, (1.0, 0.98, 0.94), smooth(0.55, 0.72, ribbon))
    color = mix(color, (1.0, 0.45, 0.30), smooth(0.86, 0.93, ribbon))
    return color


def spark(x, y):
    """A soft round dot."""
    return (1, 1, 1, 1 - smooth(0.3, 1.0, 2 * math.hypot(x - 0.5, y - 0.5)))


for level, (light, dark) in TILES.items():
    write(ASSETS / "Levels" / level / "tiles.png", SIZE, SIZE, tiles(light, dark))
write(ASSETS / "Levels" / "tiles-normal.png", SIZE, SIZE, tiles_normal)
write(ASSETS / "Marble" / "marble.png", 1024, SIZE, marble)
write(ASSETS / "Effects" / "spark.png", 64, 64, spark)
print("The pictures are drawn.")
