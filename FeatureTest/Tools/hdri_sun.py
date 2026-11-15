#!/usr/bin/env python3
"""Where the sun is in a picture of the sky (.hdr), so that the Sun of the world shines from there:

    python3 Tools/hdri_sun.py Assets/Environment/kloofendal_48d_partly_cloudy_puresky.hdr

prints the Rotation of the Sun, in the degrees of the inspector, and its color.
"""
import math
import sys


def read_hdr(path):
    """The rows of a Radiance picture (run-length encoded RGBE), four planes of bytes each."""
    with open(path, "rb") as file:
        data = file.read()
    at = data.index(b"\n\n") + 2
    line = data.index(b"\n", at)
    size = data[at:line].split()
    height, width = int(size[1]), int(size[3])
    at = line + 1
    rows = []
    for _ in range(height):
        if data[at] != 2 or data[at + 1] != 2:
            raise SystemExit("only run-length encoded .hdr files are read")
        at += 4
        planes = []
        for _ in range(4):
            plane = bytearray()
            while len(plane) < width:
                count = data[at]
                if count > 128:
                    plane += bytes([data[at + 1]]) * (count - 128)
                    at += 2
                else:
                    plane += data[at + 1:at + 1 + count]
                    at += 1 + count
            planes.append(plane)
        rows.append(planes)
    return width, height, rows


def brightest(width, height, rows, share=0.0002):
    """The brightest pixels of the picture: its sun and the glare around it."""
    top = max(max(e) for _, _, _, e in rows) - 6  # nothing darker by a factor of 64 is a part of it
    pixels = []
    for y, (r, g, b, e) in enumerate(rows):
        for x in range(width):
            if e[x] > top:
                scale = math.ldexp(1.0, e[x] - 136)
                color = (r[x] * scale, g[x] * scale, b[x] * scale)
                pixels.append((0.2126 * color[0] + 0.7152 * color[1] + 0.0722 * color[2], x, y, color))
    pixels.sort(reverse=True)
    return pixels[:max(8, int(width * height * share))]


def sun_of(path):
    """The direction to the sun and its color, the brightest channel 1."""
    width, height, rows = read_hdr(path)
    direction, color = [0.0] * 3, [0.0] * 3
    for light, x, y, rgb in brightest(width, height, rows):
        around = ((x + 0.5) / width - 0.5) * 2 * math.pi
        up = (0.5 - (y + 0.5) / height) * math.pi
        to = (math.cos(up) * math.cos(around), math.sin(up), math.cos(up) * math.sin(around))
        for i in range(3):
            direction[i] += to[i] * light * math.cos(up)  # a row near the zenith is a smaller part of the sky
            color[i] += rgb[i] * light
    length = math.sqrt(sum(c * c for c in direction))
    return [c / length for c in direction], [c / max(color) for c in color]


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    (x, y, z), color = sun_of(sys.argv[1])
    print("Rotation: X %.1f, Y %.1f, Z 0" % (-math.degrees(math.asin(y)), math.degrees(math.atan2(x, z))))
    print("Color: #%02X%02X%02X" % tuple(round(255 * c ** (1 / 2.2)) for c in color))
