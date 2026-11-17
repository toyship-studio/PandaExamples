#!/usr/bin/env python3
"""Paints the skies of Neverland: equirectangular environment maps — the sky the world shows and
the light it gives (the top of the image is the zenith; u = atan2(z, x) / 2pi + 0.5).

    python3 Tools/make_sky.py

The island floats above a sea of clouds, so below the horizon there is no ground: a soft floor
of clouds lit by the sky. Each sky has the glow of the air where the game puts the sun at that
time of day (Game/Sky.cpp). The sun and the moon themselves are not painted: the shader of the
sky (Assets/Shaders/sky) draws their disc where the light of the world comes from, so it moves
when the time of day changes.

The tool prints how bright each map is — the light of the open sky it gives, with the day as 1:
Game/Sky.cpp has these numbers (Look::skyLight) to carry the light of the island smoothly from
one map to the next.
"""
import math
import os
import random
import struct
import zlib

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(PROJECT, "Assets", "Textures")
W, H = 1024, 512


def clamp(v, lo=0.0, hi=1.0):
    return lo if v < lo else hi if v > hi else v


def mix(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def smooth(t):
    t = clamp(t)
    return t * t * (3 - 2 * t)


def hexc(text):
    v = int(text.lstrip("#"), 16)
    return ((v >> 16 & 255) / 255.0, (v >> 8 & 255) / 255.0, (v & 255) / 255.0)


class Noise:
    def __init__(self, seed, cells):
        rnd = random.Random(seed)
        self.cells = cells
        self.v = [[rnd.random() for _ in range(cells)] for _ in range(cells)]

    def at(self, u, v):
        x, y = u * self.cells, v * self.cells
        ix, iy = int(math.floor(x)), int(math.floor(y))
        fx, fy = smooth(x - ix), smooth(y - iy)
        c = self.cells
        a = self.v[iy % c][ix % c]
        b = self.v[iy % c][(ix + 1) % c]
        cc = self.v[(iy + 1) % c][ix % c]
        d = self.v[(iy + 1) % c][(ix + 1) % c]
        return (a + (b - a) * fx) + ((cc + (d - cc) * fx) - (a + (b - a) * fx)) * fy


def fbm(noises, u, v):
    s, amp, norm = 0.0, 1.0, 0.0
    for n in noises:
        s += n.at(u, v) * amp
        norm += amp
        amp *= 0.5
    return s / norm


def sun_direction(azimuth_deg, elevation_deg):
    a, e = math.radians(azimuth_deg), math.radians(elevation_deg)
    return (math.cos(a) * math.cos(e), math.sin(e), math.sin(a) * math.cos(e))


def paint(name, zenith, high, horizon, below, floor, sun_azimuth, sun_elevation, sun_color, glow, stars=0.0, cloud_tint=(1, 1, 1),
          cloud_amount=0.55, seed=1, scale=1):
    # A starry sky is painted finer: a star is a pixel, and a pixel of a 1024 map is a blot on the screen.
    W, H = 1024 * scale, 512 * scale
    sun = sun_direction(sun_azimuth, sun_elevation)
    clouds = [Noise(seed * 10 + i, c) for i, c in enumerate((6, 12, 24, 48))]
    floor_noise = [Noise(seed * 20 + i, c) for i, c in enumerate((8, 16, 32, 64))]
    rnd = random.Random(seed * 99)
    light, light_weight = 0.0, 0.0
    star_set = {}
    if stars > 0:
        for _ in range(int(2600 * stars * scale)):
            x, y = rnd.randrange(W), rnd.randrange(int(H * 0.47))
            # Most stars are faint, a few are bright.
            star_set[(x, y)] = 0.15 + rnd.random() ** 3 * 0.85
    rows = []
    for y in range(H):
        v = (y + 0.5) / H
        dy = -math.sin((v - 0.5) * math.pi)
        horiz = math.cos((v - 0.5) * math.pi)
        row = bytearray()
        for x in range(W):
            u = (x + 0.5) / W
            phi = (u - 0.5) * 2 * math.pi
            d = (math.cos(phi) * horiz, dy, math.sin(phi) * horiz)
            if dy >= 0:
                t = dy
                c = mix(horizon, high, smooth(t / 0.35))
                c = mix(c, zenith, smooth((t - 0.3) / 0.7))
                # Soft streaks of cloud in the upper sky, lit warm toward the sun. The streaks
                # slant (v grows with u), so the last tenth of the map goes over into the streaks
                # of its first one: the sky has no seam behind the island (azimuth 180).
                n = fbm(clouds, u * 2.0, v * 1.2 + u * 0.15)
                if u > 0.9:
                    joined = fbm(clouds, u * 2.0, v * 1.2 + (u - 1.0) * 0.15)
                    n += (joined - n) * smooth((u - 0.9) / 0.1)
                cloud = smooth((n - (1.0 - cloud_amount * 0.62)) * 3.0) * smooth(t / 0.08) * (1.0 - smooth((t - 0.6) / 0.4))
                c = mix(c, mix(cloud_tint, c, 0.35), cloud * 0.7)
            else:
                t = -dy
                c = mix(horizon, below, smooth(t / 0.05))
                c = mix(c, floor, smooth((t - 0.03) / 0.25))
                # The sea of clouds: puffy, brighter on top of each puff.
                n = fbm(floor_noise, u * 3.0, v * 2.0)
                c = mix(c, mix(floor, (1.0, 1.0, 1.0), 0.6), smooth((n - 0.45) * 3.0) * 0.5 * smooth(t / 0.06))
            # The glow of the air around the sun: a wide halo. (The disc is the shader's.)
            cos_angle = d[0] * sun[0] + d[1] * sun[1] + d[2] * sun[2]
            halo = max(0.0, cos_angle) ** 6 * glow
            c = tuple(c[i] + sun_color[i] * halo * 0.55 for i in range(3))
            if (x, y) in star_set and dy > 0.05:
                s = star_set[(x, y)] * stars * smooth(dy / 0.2)
                c = mix(c, (1.0, 0.97, 0.9), s)
            for i in range(3):
                row.append(int(clamp(c[i]) ** (1 / 2.2) * 255 + 0.5))
            if dy > 0:
                # The light of the open sky on the ground: every direction by how steep it comes
                # down (dy) and by the piece of the sphere its pixel is (horiz).
                weight = dy * horiz
                light += (0.2126 * clamp(c[0]) + 0.7152 * clamp(c[1]) + 0.0722 * clamp(c[2])) * weight
                light_weight += weight
        rows.append(row)

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    raw = b"".join(b"\x00" + bytes(r) for r in rows)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b"")
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, name), "wb") as f:
        f.write(png)
    print("written", name)
    return light / light_weight


def linear(c):
    return tuple(v ** 2.2 for v in c)


def main():
    # The colors are given as sRGB and painted in linear light.
    day = dict(zenith=linear(hexc("#6f9fe0")), high=linear(hexc("#9cc2f2")), horizon=linear(hexc("#fde2cc")),
               below=linear(hexc("#f7d3d6")), floor=linear(hexc("#eae4f6")))
    lights = {}
    lights["day"] = paint("sky_day.png", sun_azimuth=-152, sun_elevation=28, sun_color=linear(hexc("#ffd9a8")), glow=0.9,
                          cloud_tint=linear(hexc("#fff4ec")), seed=3, **day)
    morning = dict(zenith=linear(hexc("#6d9ae0")), high=linear(hexc("#a8bdec")), horizon=linear(hexc("#ffd0b8")),
                   below=linear(hexc("#f4bfcc")), floor=linear(hexc("#e2d4ee")))
    lights["morning"] = paint("sky_morning.png", sun_azimuth=30, sun_elevation=12, sun_color=linear(hexc("#ffcfa8")), glow=1.15,
                              cloud_tint=linear(hexc("#ffe9e0")), cloud_amount=0.6, seed=11, **morning)
    sunset = dict(zenith=linear(hexc("#5b6fb8")), high=linear(hexc("#b49ad8")), horizon=linear(hexc("#ffb98a")),
                  below=linear(hexc("#f59aa0")), floor=linear(hexc("#d7b4d8")))
    lights["evening"] = paint("sky_sunset.png", sun_azimuth=-160, sun_elevation=5, sun_color=linear(hexc("#ffb070")), glow=1.4,
                              cloud_tint=linear(hexc("#ffc6a0")), cloud_amount=0.7, seed=5, **sunset)
    night = dict(zenith=linear(hexc("#0d1433")), high=linear(hexc("#1c2856")), horizon=linear(hexc("#3c3f74")),
                 below=linear(hexc("#2f2f5c")), floor=linear(hexc("#272a52")))
    lights["night"] = paint("sky_night.png", sun_azimuth=20, sun_elevation=35, sun_color=linear(hexc("#cfd8ff")), glow=0.25, stars=1.0,
                            cloud_tint=linear(hexc("#3a4277")), cloud_amount=0.35, seed=7, scale=2, **night)
    print("the light of the skies, the day as 1 (Game/Sky.cpp, Look::skyLight):",
          ", ".join("%s %.2f" % (name, lights[name] / lights["day"]) for name in ("morning", "day", "evening", "night")))


if __name__ == "__main__":
    main()
