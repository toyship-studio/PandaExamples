"""Writes the music of the game: four loops that are played at once, Assets/Music/*.wav.

    python3 -I Tools/make_music.py

They are of one tempo and of 2, 4 and 8 bars, so they stay together however long they go on. The
game turns each louder and softer: the pad is always there, the bass, the drums and the lead come
in as the swarm grows (Scripts/NeonSwarm/src/sound/Music.zig)."""
import math
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
from synth import RATE, add, echoed, fading, filtered, noise, pulse, saw, silence, tone, write

MUSIC = pathlib.Path(__file__).parent.parent / "Assets" / "Music"

# 126 beats a minute: a beat is a whole number of samples, so the loops are cut exactly.
BEAT = 60 / 126
STEP = BEAT / 4
BAR = 4 * BEAT

# A minor, F, C, G: the root of a bar and the notes of its chord, in half tones from A.
CHORDS = [(0, (0, 3, 7)), (-4, (-4, 0, 3)), (3, (3, 7, 10)), (-2, (-2, 2, 5))]


def pitch(half_tones, octave=0):
    return 220.0 * 2 ** (half_tones / 12 + octave)


def ducked(sound, depth):
    """Makes room for the kick at every beat."""
    beat = round(BEAT * RATE)
    gains = []
    for index in range(beat):
        t = index / RATE
        gains.append(1 - depth * min(1, t / 0.006) * math.exp(-t / 0.09))
    return [value * gains[index % beat] for index, value in enumerate(sound)]


def drums():
    loop = silence(2 * BAR)
    kick = add(tone(0.3, lambda t: 44 + 150 * math.exp(-t / 0.028), fading(0.11)), noise(0.01, fading(0.003), 1), loud=0.3)
    clap = silence(0.3)
    for late in (0.0, 0.011, 0.022):
        add(clap, filtered(noise(0.25, fading(0.012 if late < 0.02 else 0.075), 7), lambda t: 1500, 0.55, "band"), late)
    hat = filtered(noise(0.06, fading(0.014), 8), lambda t: 3300, 0.1, "high")
    open_hat = filtered(noise(0.25, fading(0.07), 9), lambda t: 3300, 0.1, "high")
    for beat in range(8):
        add(loop, kick, beat * BEAT, 1.0, around=True)
        if beat % 2:
            add(loop, clap, beat * BEAT, 0.9, around=True)
        for step in range(4):
            add(loop, hat, beat * BEAT + step * STEP, 0.30 if step % 2 else 0.18, around=True)
        add(loop, open_hat, beat * BEAT + 2 * STEP, 0.32, around=True)
    add(loop, kick, 7 * BEAT + 3 * STEP, 0.6, around=True)
    add(loop, clap, 7 * BEAT + 2.5 * STEP, 0.4, around=True)
    return loop


def bass():
    """It rolls between the beats of the kick."""
    loop = silence(4 * BAR)
    for bar, (root, _) in enumerate(CHORDS):
        for step in range(16):
            if step % 4 == 0:
                continue
            octave = -1 if step in (7, 14) else -2
            note = tone(STEP * 0.95, lambda t: pitch(root, octave), fading(0.12, 0.003), saw)
            add(loop, filtered(note, lambda t: 180 + 1500 * math.exp(-t / 0.05), 0.45), bar * BAR + step * STEP, around=True)
    return ducked(loop, 0.35)


def lead():
    """Eight bars of broken chords, the second four an octave higher at their ends."""
    loop = silence(8 * BAR)
    order = (0, 1, 2, 3, 2, 1, 2, 4, 3, 2, 1, 2, 3, 4, 2, 1)
    for bar in range(8):
        root, chord = CHORDS[bar % 4]
        ladder = [*chord, chord[0] + 12, chord[1] + 12]
        for step, rung in enumerate(order):
            if (bar * 16 + step) % 7 == 5:
                continue  # a breath now and then
            height = 2 if bar >= 4 and step >= 8 else 1
            note = tone(0.26, lambda t: pitch(ladder[rung], height), fading(0.075, 0.003), pulse)
            add(loop, filtered(note, lambda t: 900 + 3600 * math.exp(-t / 0.045), 0.35), bar * BAR + step * STEP, around=True)
    return ducked(echoed(loop, 3 * STEP, 0.42), 0.25)


def pad():
    """The chords themselves, soft and wide."""
    loop = silence(4 * BAR)
    for bar, (_, chord) in enumerate(CHORDS):
        for half_tones in chord:
            for apart in (-0.7, 0.8):
                swell = lambda t: min(1, t / 0.35) * min(1, max(0.0, BAR + 0.5 - t) / 0.5)
                add(loop, tone(BAR + 0.5, lambda t: pitch(half_tones) + apart, swell, saw), bar * BAR, 0.2, around=True)
    # Twice through the filter: its state at the end is the one its start needs.
    softened = filtered(loop + loop, lambda t: 620 + 260 * math.sin(math.tau * t / (4 * BAR)), 0.15)
    return ducked(softened[len(loop):], 0.3)


if __name__ == "__main__":
    for name, make in {"drums": drums, "bass": bass, "lead": lead, "pad": pad}.items():
        write(MUSIC / (name + ".wav"), make(), 0.8, loop=True)
