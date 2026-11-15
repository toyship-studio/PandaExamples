"""Makes the sounds of the game out of sines and noise: Assets/Sounds/*.wav.

    python3 -I Tools/make_sounds.py
"""
import array
import math
import pathlib
import random
import wave

SOUNDS = pathlib.Path(__file__).parent.parent / "Assets" / "Sounds"
RATE = 32000


def silence(seconds):
    return [0.0] * int(seconds * RATE)


def struck(sound, at, pitch, loud, partials):
    """Something is struck `at` seconds: `partials` are (times the pitch, loudness, seconds it rings)."""
    start = int(at * RATE)
    for ratio, share, rings in partials:
        turn = math.tau * pitch * ratio / RATE
        for i in range(start, min(len(sound), start + int(rings * 7 * RATE))):
            t = (i - start) / RATE
            # Two milliseconds to rise: no click.
            sound[i] += loud * share * min(1, t / 0.002) * math.exp(-t / rings) * math.sin(turn * (i - start))


def slid(sound, seconds, pitch, loud):
    """A tone whose pitch and loudness are functions of the share of the way, from 0 to 1."""
    phase = 0
    count = int(seconds * RATE)
    for i in range(min(count, len(sound))):
        share = i / count
        phase += math.tau * pitch(share) / RATE
        sound[i] += loud(share) * (math.sin(phase) + 0.25 * math.sin(2 * phase))


def noise(count, low, high, seed):
    """A loop of noise between two pitches: each filter goes round twice, so the ends meet."""
    chance = random.Random(seed)
    values = [chance.uniform(-1, 1) for _ in range(count)]
    for pitch, passes_low in ((high, True), (high, True), (low, False)):
        share = 1 - math.exp(-math.tau * pitch / RATE)
        state, filtered = 0.0, values
        for _ in range(2):
            filtered = []
            for value in values:
                state += (value - state) * share
                filtered.append(state if passes_low else value - state)
        values = filtered
    return values


BELL = [(1, 1.0, 0.45), (2.01, 0.45, 0.28), (2.99, 0.25, 0.16), (5.4, 0.12, 0.07)]
GLASS = [(1, 1.0, 0.30), (2.76, 0.4, 0.14), (5.4, 0.2, 0.06)]
KALIMBA = [(1, 1.0, 0.55), (2.0, 0.18, 0.25), (6.3, 0.22, 0.035)]
C5, E5, G5, C6, E6 = 523.25, 659.26, 783.99, 1046.5, 1318.5


def knock():
    sound = silence(0.3)
    struck(sound, 0, 640, 0.8, [(1, 1, 0.035), (2.31, 0.6, 0.022), (4.1, 0.4, 0.012)])
    for i, value in enumerate(noise(int(0.006 * RATE), 1500, 9000, 1)):
        sound[i] += 0.5 * value
    return sound


def jump():
    sound = silence(0.22)
    slid(sound, 0.2, lambda x: 210 + 420 * x, lambda x: 0.6 * math.sin(math.pi * min(1, x * 4) / 2) * (1 - x) ** 2)
    return sound


def gem():
    sound = silence(1.4)
    struck(sound, 0, C6, 0.55, GLASS)
    struck(sound, 0.07, C6 * 1.5, 0.4, GLASS)
    return sound


def boost():
    sound = silence(0.75)
    rush = noise(len(sound), 500, 3800, 2)
    for i, value in enumerate(rush):
        share = i / len(rush)
        sound[i] += 1.5 * value * math.sin(math.pi * share ** 0.6) ** 2
    slid(sound, 0.6, lambda x: 180 + 700 * x * x, lambda x: 0.22 * math.sin(math.pi * x))
    return sound


def bumper():
    sound = silence(0.45)
    slid(sound, 0.42, lambda x: 170 + 190 * math.exp(-7 * x) + 26 * math.sin(60 * x), lambda x: 0.8 * math.exp(-4.5 * x))
    struck(sound, 0, 900, 0.25, [(1, 1, 0.03)])
    return sound


def checkpoint():
    sound = silence(1.9)
    for step, pitch in enumerate((G5, C6, E6)):
        struck(sound, 0.09 * step, pitch, 0.4, BELL)
    return sound


def fall():
    sound = silence(0.7)
    slid(sound, 0.65, lambda x: 520 * 0.24 ** x + 10 * math.sin(70 * x), lambda x: 0.45 * math.sin(math.pi * x ** 0.7))
    return sound


def goal():
    sound = silence(3.4)
    for step, pitch in enumerate((C5, E5, G5, C6)):
        struck(sound, 0.11 * step, pitch, 0.36, BELL)
    for pitch in (C5 / 2, E5, G5, C6, E6):
        struck(sound, 0.5, pitch, 0.26, [(ratio, share, rings * 1.8) for ratio, share, rings in BELL])
    return sound


def note():
    """A tongue of a kalimba, C5: the music plays every note of its tune with it."""
    sound = silence(2.4)
    struck(sound, 0, C5, 0.7, KALIMBA)
    return sound


def rolling():
    """A loop of two seconds: a low rumble with the grain of the tiles in it."""
    count = 2 * RATE
    low, grain = noise(count, 60, 380, 3), noise(count, 700, 2600, 4)
    return [2.6 * a + 0.7 * b * (0.55 + 0.45 * math.sin(math.tau * 14 * i / count)) for i, (a, b) in enumerate(zip(low, grain))]


def write(name, sound):
    loudest = max(map(abs, sound))
    scale = 0.89 / loudest
    fade = int(0.01 * RATE) if name != "rolling" else 0  # nothing ends with a click; a loop does not end
    samples = array.array("h", (round(32767 * scale * value * min(1, (len(sound) - i) / fade if fade else 1))
                                for i, value in enumerate(sound)))
    SOUNDS.mkdir(parents=True, exist_ok=True)
    with wave.open(str(SOUNDS / (name + ".wav")), "wb") as file:
        file.setnchannels(1)
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes(samples.tobytes())
    print("%-11s %.2f s" % (name, len(sound) / RATE))


for make in (knock, jump, gem, boost, bumper, checkpoint, fall, goal, note, rolling):
    write(make.__name__, make())
