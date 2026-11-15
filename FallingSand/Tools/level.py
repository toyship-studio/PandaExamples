"""A level in the making: a grid of matters, drawn with rough shapes, and the pictures it becomes."""
import math
import pathlib

import backdrop
import picture
from noise import rough

WIDTH, HEIGHT = 480, 272
LEVELS = pathlib.Path(__file__).parent.parent / "Assets" / "Levels"

# The color of every matter in the picture of a level: `ink` in Scripts/FallingSand/src/grains.
INKS = {
    "air": (0, 0, 0, 0),
    "wall": (40, 42, 54, 255),
    "stone": (122, 128, 144, 255),
    "earth": (138, 90, 54, 255),
    "grass": (124, 200, 74, 255),
    "sand": (230, 196, 106, 255),
    "water": (58, 141, 222, 255),
    "oil": (96, 44, 110, 255),
    "lava": (255, 106, 31, 255),
    "acid": (150, 255, 60, 255),
    "ice": (190, 232, 255, 255),
    "wood": (200, 140, 70, 255),
    "vine": (40, 150, 80, 255),
    "powder": (70, 60, 74, 255),
    "glass": (230, 255, 240, 255),
    "spring": (20, 60, 200, 255),
    "lamp": (255, 236, 170, 255),
    "goal": (255, 79, 216, 255),  # the inside of the bowl: read in level/map.rs
}


class Level:
    def __init__(self, name, seed):
        self.name = name
        self.seed = seed
        self.grid = [["air"] * WIDTH for _ in range(HEIGHT)]
        self.surface = [HEIGHT] * WIDTH

    # ------------------------------------------------------------ the ground

    def ground(self, *points):
        """Earth under a line that goes through the points, grass on it, walls around."""
        for x in range(WIDTH):
            line = along(points, x) + 5 * (rough(x / 26, 0, self.seed) - 0.5) + 2 * (rough(x / 6, 3, self.seed) - 0.5)
            self.surface[x] = round(line)
            blade = round(1.5 + 2.5 * rough(x / 2.0, 9, self.seed))
            for y in range(max(0, self.surface[x]), HEIGHT):
                self.grid[y][x] = "grass" if y < self.surface[x] + blade else "earth"
        for y in range(HEIGHT):
            for x in range(WIDTH):
                edge = min(x, WIDTH - 1 - x, HEIGHT - 1 - y)
                if y >= self.surface[x] and edge < 5 + 5 * rough(x / 14, y / 14, self.seed + 5):
                    self.grid[y][x] = "wall"

    def stones(self, places):
        """Boulders: (x, y, size)."""
        for number, (x, y, size) in enumerate(places):
            self.blob("stone", x, y, size, size * 0.75, seed=number + 40)

    # ------------------------------------------------------------ shapes

    def blob(self, matter, x, y, wide, high, seed=0, over=None):
        """A rough ellipse; `over`: only where one of these matters was."""
        for j in range(int(y - high * 1.4), int(y + high * 1.4) + 1):
            for i in range(int(x - wide * 1.4), int(x + wide * 1.4) + 1):
                if not (0 <= i < WIDTH and 0 <= j < HEIGHT) or self.grid[j][i] == "wall":
                    continue
                far = math.hypot((i - x) / wide, (j - y) / high)
                if far < 0.8 + 0.4 * rough(i / 13, j / 13, self.seed + seed) and (over is None or self.grid[j][i] in over):
                    self.grid[j][i] = matter

    def line(self, matter, points, thick):
        """A thick line through the points."""
        for (ax, ay), (bx, by) in zip(points, points[1:]):
            for j in range(int(min(ay, by) - thick), int(max(ay, by) + thick) + 1):
                for i in range(int(min(ax, bx) - thick), int(max(ax, bx) + thick) + 1):
                    if 0 <= i < WIDTH and 0 <= j < HEIGHT and off_line(i, j, ax, ay, bx, by) <= thick / 2:
                        self.grid[j][i] = matter

    def box(self, matter, left, top, right, bottom):
        for y in range(top, bottom + 1):
            for x in range(left, right + 1):
                self.grid[y][x] = matter

    def pool(self, matter, x, y, top):
        """Fills the hollow around a place up to a row."""
        waiting = [(x, y)]
        while waiting:
            i, j = waiting.pop()
            if 0 <= i < WIDTH and top <= j < HEIGHT and self.grid[j][i] == "air":
                self.grid[j][i] = matter
                waiting += [(i + 1, j), (i - 1, j), (i, j + 1), (i, j - 1)]

    def tub(self, matter, left, top, right, bottom, thick):
        """Two sides and a bottom; what is inside becomes air."""
        self.box("air", left, top, right, bottom)
        self.line(matter, [(left, top), (left, bottom), (right, bottom), (right, top)], thick)

    def bowl(self, x, floor):
        """The bowl of the fish, its middle and the row it stands on."""
        half, high = 38, 40
        for j in range(floor - high, floor + 1):
            for i in range(x - half, x + half + 1):
                # Round corners at the bottom.
                corner = 12
                aside = max(0, abs(i - x) - (half - corner))
                below = max(0, j - (floor - corner))
                out = math.hypot(aside, below) - corner if aside and below else max(abs(i - x) - half, j - floor)
                if out <= -4:
                    self.grid[j][i] = "goal"
                elif out <= 0:
                    self.grid[j][i] = "glass"
        self.box("stone", x - 24, floor + 1, x + 24, floor + 4)

    def lamp(self, x, y):
        """A lantern on a chain, which hangs from the ceiling over the place."""
        top = y
        while top > 0 and self.grid[top - 1][x] == "air":
            top -= 1
        self.box("wall", x, top, x, y)
        self.box("wall", x - 2, y, x + 2, y)
        self.box("lamp", x - 2, y + 1, x + 2, y + 5)
        self.box("wall", x - 1, y + 6, x + 1, y + 6)

    # ------------------------------------------------------------ the pictures

    def write(self):
        picture.write(LEVELS / (self.name + ".png"), WIDTH, HEIGHT, lambda x, y: self.ink(int(x * WIDTH), int(y * HEIGHT)))
        backdrop.write(LEVELS / (self.name + "-back.png"), WIDTH, HEIGHT, self.surface, self.open(), self.seed)

    def open(self):
        """The places the sky is behind: where it is reached from above through air, and through the
        water of a pond as well. What is closed is a cave."""
        reached = [[False] * WIDTH for _ in range(HEIGHT)]
        waiting = [(x, 0) for x in range(WIDTH)]
        while waiting:
            x, y = waiting.pop()
            if 0 <= x < WIDTH and y < HEIGHT and not reached[y][x] and self.grid[y][x] in ("air", "water", "ice"):
                reached[y][x] = True
                waiting += [(x + 1, y), (x - 1, y), (x, y + 1)]
        return reached

    def ink(self, x, y):
        return tuple(channel / 255 for channel in INKS[self.grid[y][x]])


def along(points, x):
    """The height of a line through the points at `x`, with smooth turns."""
    for (ax, ay), (bx, by) in zip(points, points[1:]):
        if x <= bx:
            share = max(0, (x - ax) / (bx - ax))
            return ay + (by - ay) * (1 - math.cos(math.pi * share)) / 2
    return points[-1][1]


def off_line(x, y, ax, ay, bx, by):
    length = (bx - ax) ** 2 + (by - ay) ** 2 or 1
    share = max(0, min(1, ((x - ax) * (bx - ax) + (y - ay) * (by - ay)) / length))
    return math.hypot(x - ax - share * (bx - ax), y - ay - share * (by - ay))
