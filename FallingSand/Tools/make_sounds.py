"""Writes the sounds of the game, Assets/Sounds/*.wav: python3 -I Tools/make_sounds.py

Nothing is recorded: a stream is a great many little bubbles, a fire is a rumble with sparks."""
import math
import multiprocessing
import pathlib
import random
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from synth import add, fading, filtered, noise, silence, tone, write

SOUNDS = pathlib.Path(__file__).parent.parent / "Assets" / "Sounds"


def crumbs(seconds, count, pitch, length, seed):
    """Many short grains of noise, one after another at random."""
    chance = random.Random(seed)
    sound = silence(seconds)
    for number in range(count):
        height = pitch * chance.uniform(0.7, 1.5)
        grain = filtered(noise(length * 5, fading(length), seed + number), lambda t: height, 0.5, "band")
        add(sound, grain, chance.uniform(0, 0.7) * seconds, chance.uniform(0.3, 1.0))
    return sound


def dig():
    """A spade in dry ground."""
    return crumbs(0.16, 14, 1100, 0.008, 1)


def pour():
    """Sand that runs out of a hand."""
    return crumbs(0.2, 40, 3200, 0.004, 90)


def hiss():
    """Lava in water, acid on stone."""
    loud = lambda t: min(1, t / 0.03) * math.exp(-t / 0.16)
    return filtered(noise(0.7, loud, 3), lambda t: 5200 - 3500 * min(1, t / 0.6), 0.3, "band")


def blast():
    """A thump, and the ground that comes down after it."""
    sound = silence(1.3)
    add(sound, tone(0.6, lambda t: 38 + 110 * math.exp(-t / 0.05), fading(0.16)))
    add(sound, filtered(noise(1.2, fading(0.22), 5), lambda t: 200 + 3000 * math.exp(-t / 0.09), 0.2), loud=1.5)
    return add(sound, crumbs(0.9, 60, 900, 0.012, 200), 0.25, 0.25)


def bell(pitch, seconds):
    """A bar of wood that is struck."""
    note = tone(seconds * 4, lambda t: pitch, fading(seconds))
    return add(note, tone(seconds, lambda t: pitch * 3.93, fading(seconds / 5)), loud=0.35)


def melody(notes, seconds, apart):
    """Notes in half tones from D, one after another."""
    sound = silence(apart * len(notes) + seconds * 4)
    for number, half_tones in enumerate(notes):
        add(sound, bell(587.33 * 2 ** (half_tones / 12), seconds), number * apart)
    return sound


def won():
    return melody((0, 4, 7, 12, 16, 19, 24), 0.28, 0.085)


def lost():
    return melody((7, 3, 0, -5), 0.22, 0.17)


def click():
    return bell(880, 0.018)


def water():
    """A stream: a loop of bubbles, each a note that rises."""
    chance = random.Random(12)
    loop = silence(4)
    for _ in range(420):
        low, length = chance.uniform(300, 1100), chance.uniform(0.012, 0.045)
        rise = chance.uniform(0.4, 1.6) * low
        bubble = tone(length * 3, lambda t: low + rise * t / length, fading(length, 0.004))
        add(loop, bubble, chance.uniform(0, 4), chance.uniform(0.1, 0.8), around=True)
    # Under them the water itself. Twice through the filter: the loop is cut where it is the same.
    rush = noise(4, lambda t: 1, 13)
    return add(loop, filtered(rush + rush, lambda t: 750, 0.1, "band")[len(rush):], loud=0.35)


def fire():
    """A rumble that flickers, and sparks."""
    chance = random.Random(31)
    air = noise(4, lambda t: 1 + 0.5 * math.sin(math.tau * 1.5 * t) * math.sin(math.tau * 0.75 * t), 32)
    loop = filtered(air + air, lambda t: 330, 0.1)[len(air):]
    for number in range(70):
        height = chance.uniform(1500, 4500)
        spark = filtered(noise(0.03, fading(chance.uniform(0.001, 0.005)), 300 + number), lambda t: height, 0.4, "band")
        add(loop, spark, chance.uniform(0, 4), chance.uniform(0.4, 2.2), around=True)
    return loop


ONCE = [dig, pour, hiss, blast, won, lost, click]
LOOPS = [water, fire]


def make(sound):
    write(SOUNDS / (sound.__name__ + ".wav"), sound(), loop=sound in LOOPS)


if __name__ == "__main__":
    with multiprocessing.Pool() as pool:
        pool.map(make, ONCE + LOOPS)
