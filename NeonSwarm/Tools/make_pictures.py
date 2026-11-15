"""Writes the pictures of the game: the glow of the tubes and the soft point of a spark.

    python3 -I Tools/make_pictures.py
"""
import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from picture import mix, smooth, write

ASSETS = pathlib.Path(__file__).parent.parent / "Assets"

# The colors of the tubes. Scripts/NeonSwarm/src/game/palette.zig gives the same ones to the
# sparks and the lamps.
COLORS = {
    "Ship/hull": (0.55, 0.95, 1.0),
    "Ship/cockpit": (1.0, 0.75, 0.25),
    "Shots/shot": (1.0, 0.72, 0.16),
    "Shots/shard": (0.75, 1.0, 0.2),
    "Swarm/drifter": (0.62, 0.22, 1.0),
    "Swarm/hunter": (0.08, 0.55, 1.0),
    "Swarm/dodger": (0.12, 1.0, 0.42),
    "Swarm/splitter": (1.0, 0.16, 0.62),
    "Swarm/dasher": (1.0, 0.38, 0.08),
    "Swarm/well": (1.0, 0.10, 0.12),
    "Arena/frame": (0.42, 0.24, 1.0),
    "Sign/sign-neon": (0.10, 0.85, 1.0),
    "Sign/sign-swarm": (1.0, 0.14, 0.60),
}


def glow(color):
    """From the underside of a tube (the first row) to its top (the last): deep, clear, nearly white."""
    def at(_, height):
        deep = mix((0, 0, 0), color, 0.35 + 0.65 * smooth(0.1, 0.6, height))
        return mix(deep, (1, 1, 1), 0.6 * smooth(0.88, 1.0, height))
    return at


if __name__ == "__main__":
    for path, color in COLORS.items():
        write(ASSETS / (path + ".png"), 4, 64, glow(color))
    print("%d pictures" % len(COLORS))
