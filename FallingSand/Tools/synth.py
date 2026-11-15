"""A small synthesizer. A sound is a list of samples; time is in seconds, pitch in hertz."""
import array
import math
import pathlib
import random
import wave

RATE = 22050


def silence(seconds):
    return [0.0] * round(seconds * RATE)


def sine(turn):
    return math.sin(math.tau * turn)


def saw(turn):
    return 2 * (turn % 1) - 1


def pulse(turn):
    """A narrow square: up for 28 hundredths of a turn. Its middle is at zero."""
    return 1.44 if turn % 1 < 0.28 else -0.56


def tone(seconds, pitch, loud, shape=sine):
    """`pitch` and `loud` are functions of the time."""
    sound, turn = [], 0.0
    for index in range(round(seconds * RATE)):
        t = index / RATE
        turn += pitch(t) / RATE
        sound.append(loud(t) * shape(turn))
    return sound


def noise(seconds, loud, seed=1):
    chance = random.Random(seed)
    return [loud(index / RATE) * chance.uniform(-1, 1) for index in range(round(seconds * RATE))]


def filtered(sound, cutoff, resonance=0.2, keep="low"):
    """A filter of two poles whose cutoff is a function of the time; `keep`: "low", "band" or "high".
    Its state is kept by trapezoids: it is stable at any cutoff."""
    first = second = 0.0
    damping = 2 * (1 - resonance)
    result = []
    for index, value in enumerate(sound):
        g = math.tan(math.pi * min(cutoff(index / RATE), 0.45 * RATE) / RATE)
        share = 1 / (1 + g * (g + damping))
        rest = value - second
        band = share * (first + g * rest)
        low = second + g * band
        first, second = 2 * band - first, 2 * low - second
        result.append({"low": low, "band": band, "high": value - damping * band - low}[keep])
    return result


def fading(seconds, rise=0.002):
    """A loudness that rises at once and rings out."""
    return lambda t: min(1.0, t / rise) * math.exp(-t / seconds)


def add(target, sound, at=0.0, loud=1.0, around=False):
    """Puts a sound into another at a time; `around`: what does not fit goes on from its start, as in a loop."""
    first = round(at * RATE)
    for index, value in enumerate(sound):
        place = first + index
        if around:
            place %= len(target)
        elif place >= len(target):
            break
        target[place] += loud * value
    return target


def echoed(loop, delay, share):
    """A loop with its echo: it goes round twice, so that the echo of its end is heard at its start."""
    result = [0.0] * len(loop)
    behind = round(delay * RATE)
    for _ in range(2):
        for index, value in enumerate(loop):
            result[index] = value + share * result[index - behind]
    return result


def write(file, sound, loudest=0.89, loop=False):
    peak = max(map(abs, sound))
    fade = 0 if loop else round(0.008 * RATE)
    samples = array.array("h", (
        round(32767 * loudest / peak * value * (min(1.0, (len(sound) - index) / fade) if fade else 1))
        for index, value in enumerate(sound)))
    file = pathlib.Path(file)
    file.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(file), "wb") as out:
        out.setnchannels(1)
        out.setsampwidth(2)
        out.setframerate(RATE)
        out.writeframes(samples.tobytes())
    print("%-10s %5.2f s" % (file.stem, len(sound) / RATE))
