"""Writes the music of the game, Assets/Sounds/music.wav: python3 -I Tools/make_music.py

Eight bars that go round: a wooden melody over plucked chords, with a soft echo."""
import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from synth import add, echoed, fading, filtered, silence, tone, write

MUSIC = pathlib.Path(__file__).parent.parent / "Assets" / "Sounds" / "music.wav"
STEP = 60 / 80 / 2  # eighths, 80 beats a minute
BAR = 8 * STEP

# Half tones from D. A bar: the root, the chord and the melody; a dot is a rest.
BARS = [
    (-12, (0, 4, 9), "7 . 12 . 14 . 16 ."),
    (-15, (-3, 0, 4), "14 . . 12 9 . . ."),
    (-19, (-7, 0, 4), "4 . 9 . 12 . 14 ."),
    (-17, (-5, 2, 7), "16 . . 14 11 . 7 ."),
    (-12, (0, 4, 9), "7 . 12 . 14 . 19 ."),
    (-15, (-3, 0, 4), "16 . . 14 12 . 9 ."),
    (-19, (-7, 0, 4), "9 . 12 . 11 . 9 ."),
    (-17, (-5, 2, 7), "7 . . . 11 . 14 ."),
]


def pitch(half_tones):
    return 293.66 * 2 ** (half_tones / 12)


def wood(half_tones, seconds):
    """A bar of wood: the note, and a short high ring of the stroke."""
    note = tone(seconds * 4, lambda t: pitch(half_tones), fading(seconds, 0.004))
    return add(note, tone(seconds, lambda t: pitch(half_tones) * 3.93, fading(seconds / 6)), loud=0.22)


def string(half_tones, seconds):
    """A soft pluck: the note with its octave, which goes first."""
    note = tone(seconds * 3, lambda t: pitch(half_tones), fading(seconds, 0.006))
    return add(note, tone(seconds * 2, lambda t: pitch(half_tones + 12), fading(seconds / 3, 0.006)), loud=0.4)


def air(chord):
    """The chord as a breath that comes and goes over the bar."""
    swell = lambda t: math.sin(math.pi * min(1, t / (1.5 * BAR))) ** 2
    sound = silence(1.5 * BAR)
    for half_tones in chord:
        for apart in (-0.5, 0.6):
            add(sound, tone(1.5 * BAR, lambda t: pitch(half_tones) + apart, swell), loud=0.5)
    return filtered(sound, lambda t: 900, 0.1)


def music():
    loop = silence(len(BARS) * BAR)
    for number, (root, chord, melody) in enumerate(BARS):
        start = number * BAR
        for step, note in enumerate(melody.split()):
            if note != ".":
                add(loop, wood(int(note), 0.32), start + step * STEP, 0.55, around=True)
        for step, half_tones in ((1, chord[0]), (3, chord[1]), (5, chord[2]), (7, chord[1])):
            add(loop, string(half_tones, 0.2), start + step * STEP, 0.2, around=True)
        for step, seconds in ((0, 0.5), (5, 0.25)):
            add(loop, string(root, seconds), start + step * STEP, 0.5, around=True)
        add(loop, air(chord), start - 0.25 * BAR, 0.07, around=True)
    return echoed(loop, 3 * STEP, 0.3)


if __name__ == "__main__":
    write(MUSIC, music(), 0.7, loop=True)
