"""Draws the levels: python3 Tools/make_levels.py [name…]

A level is two pictures in Assets/Levels: `<name>.png`, where the color of a pixel says what matter
is there, and `<name>-back.png`, what is behind it. Any editor of pictures changes them as well."""
import multiprocessing
import sys

from level import Level


def pond():
    level = Level("1-pond", 3)
    level.ground((0, 60), (70, 62), (180, 66), (300, 88), (400, 96), (480, 92))
    level.blob("air", 122, 74, 74, 34, seed=1)
    level.pool("water", 122, 76, 70)
    level.blob("air", 196, 176, 34, 20, seed=2)                         # a cave that would drink the water
    level.blob("air", 372, 204, 62, 34, seed=3)
    level.bowl(372, 238)
    level.lamp(330, 190)
    level.stones([(150, 138, 22), (252, 128, 26), (292, 190, 15), (90, 190, 20), (330, 142, 13), (430, 142, 18), (238, 226, 20), (52, 140, 13)])
    level.write()


def ice():
    level = Level("2-ice", 8)
    level.ground((0, 78), (110, 74), (220, 62), (330, 60), (420, 92), (480, 96))
    # The ice in its tub, and the pan under it.
    level.tub("stone", 222, 60, 318, 112, 6)
    level.box("ice", 226, 46, 314, 108)
    level.tub("stone", 222, 116, 318, 128, 6)
    level.box("earth", 218, 116, 226, 124)                              # the way into the pan
    level.box("earth", 314, 94, 322, 107)                               # the way out of the tub
    # The lava.
    level.blob("air", 92, 104, 46, 17, seed=1)
    level.pool("lava", 92, 108, 93)
    level.blob("air", 386, 208, 58, 32, seed=3)
    level.bowl(386, 238)
    level.lamp(428, 192)
    level.stones([(150, 148, 16), (60, 176, 22), (190, 196, 24), (268, 176, 20), (330, 158, 14), (446, 150, 17), (128, 232, 18), (300, 232, 17)])
    level.write()


def fuse():
    level = Level("3-fuse", 15)
    level.ground((0, 88), (90, 84), (150, 58), (340, 58), (400, 84), (480, 80))
    # The lake over a floor of stone, and the powder in it.
    level.blob("air", 245, 76, 88, 38, seed=1)
    level.line("stone", [(138, 62), (160, 118), (330, 118), (350, 62)], 14)
    level.box("stone", 160, 112, 330, 140)
    level.pool("water", 245, 80, 66)
    level.box("powder", 226, 116, 264, 134)
    level.box("earth", 140, 122, 228, 129)                              # the hole for the fuse
    # The oil, and the lava under it.
    level.blob("air", 66, 116, 36, 16, seed=2)
    level.pool("oil", 66, 118, 106)
    level.blob("air", 70, 192, 34, 14, seed=4)
    level.pool("lava", 70, 194, 188)
    level.blob("air", 246, 212, 64, 30, seed=3)
    level.bowl(246, 240)
    level.lamp(204, 192)
    level.stones([(120, 164, 13), (150, 214, 20), (356, 172, 22), (420, 130, 24), (400, 226, 22), (28, 156, 11), (322, 226, 12), (448, 184, 14)])
    level.write()


def garden():
    level = Level("4-garden", 21)
    level.ground((0, 66), (150, 64), (230, 80), (330, 72), (480, 66))
    # The pond is in a shell of stone: the only way out of it is the pipe, and vines have filled it.
    pipe = [(118, 100), (176, 128), (222, 152), (300, 160), (330, 168), (330, 184)]
    level.line("stone", pipe, 40)
    level.blob("stone", 80, 90, 74, 42, seed=1, over=("earth",))
    level.blob("air", 80, 84, 56, 28, seed=2)
    level.line("vine", pipe[1:], 24)
    level.line("earth", [(130, 106), (176, 128)], 24)
    level.pool("water", 80, 86, 74)
    # Lava under the vines; a lid of earth is between them.
    level.blob("stone", 252, 190, 26, 18, seed=6)
    level.box("earth", 240, 168, 264, 182)
    level.box("lava", 240, 180, 264, 192)
    # A plug at the end of the pipe, and over it acid in a jar with a stopper of sand.
    level.blob("air", 330, 220, 62, 28, seed=3)
    level.box("stone", 312, 184, 348, 196)
    level.tub("glass", 310, 88, 350, 112, 4)
    level.box("acid", 313, 96, 347, 109)
    level.box("sand", 326, 106, 334, 115)
    level.bowl(330, 244)
    level.lamp(374, 202)
    level.stones([(60, 170, 20), (130, 206, 24), (206, 224, 20), (414, 160, 22), (440, 112, 16), (398, 104, 13), (30, 226, 14), (430, 222, 20)])
    level.write()


def sandbox():
    level = Level("5-sandbox", 30)
    level.ground((0, 190), (120, 196), (240, 214), (360, 198), (480, 186))
    level.box("wall", 0, 246, 479, 271)                                 # the palette stands on it
    level.write()


LEVELS = {"pond": pond, "ice": ice, "fuse": fuse, "garden": garden, "sandbox": sandbox}

if __name__ == "__main__":
    with multiprocessing.Pool() as pool:
        for work in [pool.apply_async(LEVELS[name]) for name in sys.argv[1:] or LEVELS]:
            work.get()
