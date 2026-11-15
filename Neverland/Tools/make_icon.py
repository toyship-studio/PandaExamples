#!/usr/bin/env python3
"""Paints the icon of Neverland — a floating island at sunset with a little house, a tree and a
star over the roof — and writes the app icon sets of the export: one 1024 picture for iOS and
the ten sizes of macOS.

    python3 Tools/make_icon.py

Shapes are filled by spans: every pixel row is sampled at four heights and every span covers its
pixels by the exact share of their width, so the edges are smooth without a big picture.
"""
import json
import math
import os
import struct
import zlib

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NATIVE = os.path.join(PROJECT, "Export", "native")
SIZE = 1024
SUB = (0.125, 0.375, 0.625, 0.875)


def hexc(text):
    v = int(text.lstrip("#"), 16)
    return ((v >> 16 & 255) / 255.0, (v >> 8 & 255) / 255.0, (v & 255) / 255.0)


class Canvas:
    def __init__(self, size):
        self.size = size
        self.r = [0.0] * (size * size)
        self.g = [0.0] * (size * size)
        self.b = [0.0] * (size * size)

    def gradient(self, stops):
        for y in range(self.size):
            t = y / (self.size - 1)
            for i in range(len(stops) - 1):
                (t0, c0), (t1, c1) = stops[i], stops[i + 1]
                if t0 <= t <= t1:
                    k = (t - t0) / (t1 - t0)
                    c = [c0[j] + (c1[j] - c0[j]) * k for j in range(3)]
                    break
            row = y * self.size
            for x in range(self.size):
                self.r[row + x], self.g[row + x], self.b[row + x] = c

    def glow(self, cx, cy, radius, color, strength):
        x0, x1 = max(0, int(cx - radius)), min(self.size, int(cx + radius) + 1)
        y0, y1 = max(0, int(cy - radius)), min(self.size, int(cy + radius) + 1)
        for y in range(y0, y1):
            for x in range(x0, x1):
                d = math.hypot(x + 0.5 - cx, y + 0.5 - cy) / radius
                if d >= 1.0:
                    continue
                a = strength * (1.0 - d) ** 2
                i = y * self.size + x
                self.r[i] += (color[0] - self.r[i]) * a
                self.g[i] += (color[1] - self.g[i]) * a
                self.b[i] += (color[2] - self.b[i]) * a

    def fill(self, spans_at, y_range, color, alpha=1.0):
        """spans_at(y) -> [(x0, x1), ...] at a height; the pixels are covered by their share."""
        y0, y1 = y_range
        cover = {}
        for y in range(max(0, int(math.floor(y0))), min(self.size, int(math.ceil(y1)) + 1)):
            cover.clear()
            for s in SUB:
                for a, b in spans_at(y + s):
                    a, b = max(0.0, a), min(float(self.size), b)
                    if b <= a:
                        continue
                    ia, ib = int(a), int(b)
                    if ia == ib:
                        cover[ia] = cover.get(ia, 0.0) + (b - a)
                        continue
                    cover[ia] = cover.get(ia, 0.0) + (ia + 1 - a)
                    for x in range(ia + 1, ib):
                        cover[x] = cover.get(x, 0.0) + 1.0
                    if ib < self.size:
                        cover[ib] = cover.get(ib, 0.0) + (b - ib)
            row = y * self.size
            for x, c in cover.items():
                k = min(1.0, c / len(SUB)) * alpha
                i = row + x
                self.r[i] += (color[0] - self.r[i]) * k
                self.g[i] += (color[1] - self.g[i]) * k
                self.b[i] += (color[2] - self.b[i]) * k

    def ellipse(self, cx, cy, rx, ry, color, alpha=1.0):
        def spans(y):
            t = (y - cy) / ry
            if abs(t) >= 1.0:
                return []
            h = rx * math.sqrt(1.0 - t * t)
            return [(cx - h, cx + h)]
        self.fill(spans, (cy - ry, cy + ry), color, alpha)

    def circle(self, cx, cy, r, color, alpha=1.0):
        self.ellipse(cx, cy, r, r, color, alpha)

    def rect(self, x0, y0, x1, y1, color, alpha=1.0):
        self.fill(lambda y: [(x0, x1)] if y0 <= y < y1 else [], (y0, y1), color, alpha)

    def polygon(self, points, color, alpha=1.0):
        ys = [p[1] for p in points]

        def spans(y):
            xs = []
            n = len(points)
            for i in range(n):
                (xa, ya), (xb, yb) = points[i], points[(i + 1) % n]
                if (ya <= y < yb) or (yb <= y < ya):
                    xs.append(xa + (y - ya) * (xb - xa) / (yb - ya))
            xs.sort()
            return [(xs[i], xs[i + 1]) for i in range(0, len(xs) - 1, 2)]
        self.fill(spans, (min(ys), max(ys)), color, alpha)

    def png(self, size=None):
        """The picture, scaled down by a box filter to `size`."""
        size = size or self.size
        step = self.size / size
        raw = bytearray()
        for y in range(size):
            raw.append(0)
            ya, yb = int(y * step), max(int(y * step) + 1, int((y + 1) * step))
            for x in range(size):
                xa, xb = int(x * step), max(int(x * step) + 1, int((x + 1) * step))
                n = (yb - ya) * (xb - xa)
                acc = [0.0, 0.0, 0.0]
                for yy in range(ya, yb):
                    row = yy * self.size
                    for xx in range(xa, xb):
                        i = row + xx
                        acc[0] += self.r[i]
                        acc[1] += self.g[i]
                        acc[2] += self.b[i]
                for c in acc:
                    raw.append(int(max(0.0, min(1.0, c / n)) * 255 + 0.5))

        def chunk(kind, data):
            return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

        return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0)) +
                chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b""))


def star(cx, cy, r):
    pts = []
    for i in range(10):
        a = i * math.pi / 5
        d = r if i % 2 == 0 else r * 0.46
        pts.append((cx + math.sin(a) * d, cy - math.cos(a) * d))
    return pts


def sparkle(cx, cy, r):
    pts = []
    for i in range(8):
        a = i * math.pi / 4
        d = r if i % 2 == 0 else r * 0.28
        pts.append((cx + math.sin(a) * d, cy - math.cos(a) * d))
    return pts


def paint():
    c = Canvas(SIZE)
    c.gradient([(0.0, hexc("#7f8fd9")), (0.45, hexc("#d9a3d0")), (0.75, hexc("#ffb8a8")), (1.0, hexc("#ffd9b0"))])
    c.glow(512, 600, 420, hexc("#fff3dc"), 0.75)
    # The sea of clouds below.
    for x, y, r, col in [(60, 960, 150, "#f6e3f0"), (250, 1000, 170, "#f6e3f0"), (480, 990, 150, "#f6e3f0"), (720, 1000, 170, "#f6e3f0"),
                         (950, 960, 160, "#f6e3f0"), (140, 900, 120, "#fff6fb"), (390, 930, 130, "#fff6fb"), (640, 935, 125, "#fff6fb"),
                         (880, 905, 130, "#fff6fb")]:
        c.circle(x, y, r, hexc(col))
    # The island: a drop of rock under a disc of meadow.
    rock = [(205, 600), (250, 655), (310, 720), (370, 790), (430, 850), (490, 905), (525, 925), (560, 900), (620, 840), (690, 770),
            (760, 690), (819, 600)]
    c.polygon(rock, hexc("#a18cb3"))
    c.polygon([(512, 600), (819, 600), (760, 690), (690, 770), (620, 840), (560, 900), (525, 925), (512, 900)], hexc("#86739c"))
    for x0, y0, x1, y1 in [(300, 640, 360, 670), (420, 700, 470, 725), (560, 690, 620, 715), (650, 640, 700, 665), (480, 790, 520, 810)]:
        c.rect(x0, y0, x1, y1, hexc("#c3b0d0"), 0.6)
    c.ellipse(512, 598, 306, 92, hexc("#b9805a"))  # the soil
    c.ellipse(512, 578, 306, 92, hexc("#69b45f"))  # the side of the grass
    c.ellipse(512, 560, 300, 86, hexc("#93d37d"))  # the meadow
    # A tree on the right.
    c.rect(668, 450, 700, 565, hexc("#8a5a3c"))
    for x, y, r, col in [(684, 405, 78, "#6dbb63"), (640, 440, 56, "#7fc96f"), (730, 445, 56, "#5faa58"), (690, 360, 50, "#88d077")]:
        c.circle(x, y, r, hexc(col))
    # The house.
    c.rect(358, 392, 598, 568, hexc("#fff3e3"))
    c.rect(358, 392, 372, 568, hexc("#a26b4b"))
    c.rect(584, 392, 598, 568, hexc("#a26b4b"))
    c.rect(545, 268, 580, 350, hexc("#c76a5c"))  # the chimney
    c.polygon([(330, 404), (626, 404), (478, 262)], hexc("#e9727c"))  # the roof
    c.polygon([(330, 404), (626, 404), (610, 420), (346, 420)], hexc("#c95662"))
    c.rect(452, 470, 504, 568, hexc("#b9805a"))  # the door
    c.circle(478, 470, 26, hexc("#b9805a"))
    c.circle(493, 522, 5, hexc("#ffd36b"))
    for x in (390, 530):
        c.rect(x, 438, x + 44, 486, hexc("#ffd86b"))  # the windows, lit
        c.rect(x + 20, 438, x + 24, 486, hexc("#fff3e3"))
        c.rect(x, 460, x + 44, 464, hexc("#fff3e3"))
    # Flowers on the meadow.
    for x, y, col in [(300, 560, "#ff8fb1"), (330, 590, "#ffe07a"), (620, 590, "#ff8fb1"), (760, 560, "#ffe07a"), (250, 590, "#ffffff"),
                      (790, 595, "#ff8fb1"), (640, 610, "#ffffff"), (420, 600, "#ffe07a")]:
        c.circle(x, y, 9, hexc(col))
    # The star over the roof.
    c.glow(478, 160, 150, hexc("#fff3c4"), 0.55)
    c.polygon(star(478, 160, 92), hexc("#ffcf5c"))
    c.polygon(star(478, 160, 60), hexc("#ffe08a"))
    c.circle(458, 138, 10, hexc("#fff6d6"))
    for x, y, r in [(200, 190, 26), (830, 240, 30), (770, 120, 18), (150, 380, 16), (890, 420, 18)]:
        c.polygon(sparkle(x, y, r), hexc("#fffbea"))
    return c


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def write_json(path, document):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(document, f, indent=2)
        f.write("\n")


def main():
    canvas = paint()
    # iOS: one picture, the system makes the sizes.
    ios = os.path.join(NATIVE, "IOS", "Assets.xcassets")
    write_json(os.path.join(ios, "Contents.json"), {"info": {"author": "xcode", "version": 1}})
    write(os.path.join(ios, "AppIcon.appiconset", "icon_1024.png"), canvas.png())
    write_json(os.path.join(ios, "AppIcon.appiconset", "Contents.json"), {
        "images": [{"filename": "icon_1024.png", "idiom": "universal", "platform": "ios", "size": "1024x1024"}],
        "info": {"author": "xcode", "version": 1},
    })
    # macOS: every size of the set, from the same picture.
    mac = os.path.join(NATIVE, "OSX", "AssetsOSX.xcassets", "AppIcon.appiconset")
    images = []
    for points in (16, 32, 128, 256, 512):
        for scale in (1, 2):
            pixels = points * scale
            name = "icon_%d.png" % pixels
            write(os.path.join(mac, name), canvas.png(pixels))
            images.append({"filename": name, "idiom": "mac", "scale": "%dx" % scale, "size": "%dx%d" % (points, points)})
    write_json(os.path.join(mac, "Contents.json"), {"images": images, "info": {"author": "xcode", "version": 1}})
    print("Neverland: the icons are written")


if __name__ == "__main__":
    main()
