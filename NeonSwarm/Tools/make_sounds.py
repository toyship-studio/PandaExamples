"""Writes the sounds of the game: Assets/Sounds/*.wav.

    python3 -I Tools/make_sounds.py
"""
import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from synth import add, fading, filtered, noise, pulse, saw, silence, sine, tone, write

SOUNDS = pathlib.Path(__file__).parent.parent / "Assets" / "Sounds"


def shot():
    """Heard ten times a second: short and soft."""
    sound = tone(0.11, lambda t: 260 + 900 * math.exp(-t / 0.022), fading(0.03), pulse)
    return filtered(sound, lambda t: 3200 - 14000 * t, 0.3)


def blast():
    sound = silence(0.5)
    add(sound, filtered(noise(0.5, fading(0.11), 2), lambda t: 300 + 4200 * math.exp(-t / 0.06), 0.35), loud=1.3)
    return add(sound, tone(0.35, lambda t: 46 + 210 * math.exp(-t / 0.05), fading(0.1)))


def boom(seconds=1.7):
    """The bomb, and the end of a well."""
    sound = silence(seconds)
    add(sound, filtered(noise(seconds, fading(0.42), 3), lambda t: 120 + 3800 * math.exp(-t / 0.18), 0.3), loud=1.2)
    add(sound, tone(seconds, lambda t: 34 + 120 * math.exp(-t / 0.12), fading(0.4)), loud=1.2)
    return add(sound, tone(0.3, lambda t: 1800 * math.exp(-t / 0.05) + 60, fading(0.06), saw), loud=0.3)


def shard():
    return tone(0.13, lambda t: 1320 if t < 0.035 else 1980, fading(0.04))


def warp():
    """Something comes out of nowhere."""
    sound = tone(0.42, lambda t: 140 + 1500 * t * t, lambda t: 0.5 * math.sin(math.pi * t / 0.42) ** 2, saw)
    return filtered(sound, lambda t: 500 + 3000 * t, 0.6)


def dash():
    sound = filtered(noise(0.5, lambda t: math.sin(math.pi * min(1, t / 0.5)) ** 2, 4), lambda t: 600 + 5000 * t, 0.7, "band")
    return add(sound, tone(0.5, lambda t: 170 + 700 * t, lambda t: 0.4 * math.sin(math.pi * t / 0.5) ** 2, saw), loud=0.6)


def hit():
    return add(tone(0.09, lambda t: 480 - 1500 * t, fading(0.02), pulse), noise(0.05, fading(0.012), 5), loud=0.7)


def death():
    sound = boom(1.9)
    fall = tone(1.5, lambda t: 760 * math.exp(-t / 0.45) + 40, lambda t: 0.8 * math.exp(-t / 0.5), saw)
    return add(sound, filtered(fall, lambda t: 2600 * math.exp(-t / 0.5) + 200, 0.5))


def rise(notes, step=0.075, rings=0.3):
    sound = silence(step * len(notes) + 4 * rings)
    for index, pitch in enumerate(notes):
        note = tone(4 * rings, lambda t: pitch, fading(rings), pulse)
        add(sound, filtered(note, lambda t: 700 + 3800 * math.exp(-t / 0.09), 0.3), step * index, 0.6)
        add(sound, tone(4 * rings, lambda t: 2 * pitch, fading(rings)), step * index, 0.3)
    return sound


A3, C4, E4, G4, A4, C5, E5, A5, C6 = 220.0, 261.63, 329.63, 392.0, 440.0, 523.25, 659.26, 880.0, 1046.5

SOUND_OF = {
    "shot": shot, "blast": blast, "boom": boom, "shard": shard, "warp": warp, "dash": dash, "hit": hit, "death": death,
    "start": lambda: rise((A3, E4, A4, C5, E5, A5), 0.07, 0.35),
    "power": lambda: rise((A4, C5, E5, A5), 0.05, 0.22),
    "over": lambda: rise((A4, G4, E4, C4, A3), 0.17, 0.5),
}

if __name__ == "__main__":
    for name, make in SOUND_OF.items():
        write(SOUNDS / (name + ".wav"), make())
