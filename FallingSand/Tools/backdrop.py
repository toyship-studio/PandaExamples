"""What is behind the grains: the sky with far hills, and under the ground the wall of the cave.

Alpha says which is which: 0 for the sky, which is as bright as it is, 1 for the wall, which the
light of the level falls on."""
import math

import picture
from noise import noise, rough
from picture import mix, smooth

HIGH, LOW = (0.36, 0.66, 0.90), (0.98, 0.90, 0.76)
CLOUD = (1.0, 0.98, 0.95)
# The color of the hills, how far above the ground they stand and how tall they are.
HILLS = [((0.64, 0.79, 0.88), 30, 40), ((0.50, 0.70, 0.76), 14, 28), ((0.33, 0.57, 0.53), 2, 14)]
MIST = (0.90, 0.90, 0.84)
WALL, WALL_LIGHT, MORTAR = (0.25, 0.17, 0.17), (0.34, 0.24, 0.22), (0.17, 0.115, 0.13)


def write(file, width, height, ground, is_open, seed):
    """`ground`: the row the ground begins at, for every column; `is_open`: for every row, the
    columns the sky is behind."""
    horizon = sum(ground) / len(ground) / height

    def color(x, y):
        column, row = int(x * width), int(y * height)
        if not is_open[row][column]:
            return (*wall(column, row, seed), 1.0)
        return (*sky(x, y, column, row, horizon, height, seed), 0.0)

    picture.write(file, width, height, color)


def sky(x, y, column, row, horizon, height, seed):
    color = mix(HIGH, LOW, (y / horizon) ** 1.4)
    puff = rough(column / 46 + 3, row / 13, seed + 11)
    fades = smooth(1.05, 0.5, y / horizon) * smooth(0, 40, row)         # the top row is seen above the field as well
    color = mix(color, CLOUD, 0.75 * smooth(0.56, 0.70, puff) * fades)
    for number, (hill, above, tall) in enumerate(HILLS):
        top = horizon * height - above - tall * rough(column / 60, number * 7, seed + 20 + number)
        if number == len(HILLS) - 1:
            top -= fir(column, seed)
        if row >= top:
            color = mix(hill, MIST, min(0.55, (row - top) / 70))
    return color


def fir(column, seed):
    """How tall the tree is that stands in the column of a hill."""
    tree = column // 9
    tall = 12 * noise(tree * 3.1, 2, seed + 24) - 3
    return max(0, tall - 2.2 * abs(column % 9 - 4))


def wall(column, row, seed):
    """Stones of different sizes, laid in rows."""
    tall = 15
    course = row // tall
    shift = 37 * course + 9 * noise(0, course, seed)
    wide = 22 + 9 * noise(5, course, seed)
    stone = math.floor((column + shift) / wide)
    aside = (column + shift) / wide - stone
    down = (row % tall) / tall
    edge = min(aside * wide, (1 - aside) * wide, down * tall, (1 - down) * tall)
    edge -= 1.6 * noise(column / 5, row / 5, seed + 30)
    color = mix(WALL, WALL_LIGHT, 0.75 * noise(stone * 3.7, course * 5.1, seed + 31) + 0.35 * rough(column / 7, row / 7, seed + 32))
    return mix(MORTAR, color, smooth(-0.6, 1.4, edge))
