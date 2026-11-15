"""Smooth noise: numbers from 0 to 1 that change slowly from place to place."""
import math


def noise(x, y, seed=0):
    left, top = math.floor(x), math.floor(y)
    across, down = smooth(x - left), smooth(y - top)
    above = mix(corner(left, top, seed), corner(left + 1, top, seed), across)
    below = mix(corner(left, top + 1, seed), corner(left + 1, top + 1, seed), across)
    return mix(above, below, down)


def rough(x, y, seed=0):
    """Noise with smaller noise on it."""
    return 0.6 * noise(x, y, seed) + 0.28 * noise(2.1 * x, 2.1 * y, seed + 1) + 0.12 * noise(4.3 * x, 4.3 * y, seed + 2)


def corner(x, y, seed):
    h = (x * 0x9E3779B1 ^ y * 0x85EBCA77 ^ seed * 0xC2B2AE3D) & 0xFFFFFFFF
    h = ((h ^ h >> 15) * 0x2C1B3C6D) & 0xFFFFFFFF
    h = ((h ^ h >> 12) * 0x297A2D39) & 0xFFFFFFFF
    return ((h ^ h >> 15) & 0xFFFF) / 0xFFFF


def smooth(share):
    return share * share * (3 - 2 * share)


def mix(a, b, share):
    return a + (b - a) * share
