#!/usr/bin/env python3
"""Synthesizes the sounds of Neverland: the hands (a block set down, taken away, painted, a door
and a lamp used), the buttons, the star sent to the others and the chime of a friend who comes, the air of the day
and of the night, the phrases of the birds and the crickets. (Recordings, not made here: the
steps — Assets/Sounds/step_left.wav and step_right.wav — and the music, the files of
Assets/Music; Tools/make_world.py gives both to the game.)

    python3 Tools/make_sounds.py

Everything here is made from sines and noise and written as 16-bit mono WAV to Assets/Sounds.
The loops repeat without a seam. The birds and the crickets are single phrases:
the game plays one now and then, from somewhere around the player (Game/Sounds.cpp), so they
never repeat the way a loop does.
"""
import math
import os
import random
import struct

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(PROJECT, "Assets", "Sounds")
TAU = 2 * math.pi
BIRDS = 5     # phrases of birds: bird1.wav … (Tools/make_world.py gives each a source)
CRICKETS = 2  # crickets: cricket1.wav …


def write_wav(name, samples, rate, peak=0.7):
    top = max(1e-9, max(abs(s) for s in samples))
    gain = peak / top
    data = b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s * gain)) * 32767)) for s in samples)
    header = b"RIFF" + struct.pack("<I", 36 + len(data)) + b"WAVE"
    header += b"fmt " + struct.pack("<IHHIIHH", 16, 1, 1, rate, rate * 2, 2, 16)
    header += b"data" + struct.pack("<I", len(data))
    os.makedirs(OUT, exist_ok=True)
    with open(os.path.join(OUT, name), "wb") as f:
        f.write(header + data)
    print("written", name, "%.2f s" % (len(samples) / rate))


def lowpass(samples, cutoff, rate):
    a = 1.0 - math.exp(-TAU * cutoff / rate)
    out, y = [], 0.0
    for s in samples:
        y += a * (s - y)
        out.append(y)
    return out


def highpass(samples, cutoff, rate):
    low = lowpass(samples, cutoff, rate)
    return [s - l for s, l in zip(samples, low)]


def noise(n, rnd):
    return [rnd.uniform(-1.0, 1.0) for _ in range(n)]


def envelope(i, rate, attack, decay):
    t = i / rate
    if t < attack:
        return t / attack
    return math.exp(-(t - attack) / decay)


def midi(note):
    return 440.0 * 2 ** ((note - 69) / 12.0)


# ------------------------------ the hands ------------------------------

def knock(rate=44100):
    """A block set down: a soft wooden knock, low and short."""
    rnd = random.Random(1)
    n = int(0.2 * rate)
    click = lowpass(noise(n, rnd), 1800, rate)
    out = []
    phase1 = phase2 = 0.0
    for i in range(n):
        t = i / rate
        f = 300 - 60 * min(1.0, t / 0.05)
        phase1 += TAU * f / rate
        phase2 += TAU * f * 2.9 / rate
        body = math.sin(phase1) * envelope(i, rate, 0.002, 0.045) + 0.35 * math.sin(phase2) * envelope(i, rate, 0.001, 0.012)
        out.append(body + 0.5 * click[i] * envelope(i, rate, 0.0005, 0.006))
    return out


def puff(rate=44100):
    """A block taken away: a soft pop of air."""
    rnd = random.Random(2)
    n = int(0.25 * rate)
    raw = noise(n, rnd)
    out, y = [], 0.0
    phase = 0.0
    for i in range(n):
        t = i / rate
        cutoff = 2600 * math.exp(-t / 0.05) + 300
        a = 1.0 - math.exp(-TAU * cutoff / rate)
        y += a * (raw[i] - y)
        phase += TAU * (160 - 60 * min(1.0, t / 0.08)) / rate
        out.append(0.9 * y * envelope(i, rate, 0.003, 0.05) + 0.6 * math.sin(phase) * envelope(i, rate, 0.002, 0.035))
    return out


def swish(rate=44100):
    """Paint on a block: a brush stroke."""
    rnd = random.Random(3)
    n = int(0.32 * rate)
    band = lowpass(highpass(noise(n, rnd), 1400, rate), 5200, rate)
    out = []
    for i in range(n):
        t = i / rate
        e = math.sin(math.pi * min(1.0, t / 0.3)) ** 2
        out.append(band[i] * e)
    return out


def clack(rate=44100):
    """A door or a lamp used: a little click and its echo."""
    rnd = random.Random(4)
    n = int(0.2 * rate)
    out = [0.0] * n
    for start, f, level in ((0.0, 1700, 1.0), (0.055, 1250, 0.7)):
        s0 = int(start * rate)
        tick = lowpass(noise(int(0.03 * rate), rnd), 4000, rate)
        for i in range(int(0.06 * rate)):
            if s0 + i >= n:
                break
            v = math.sin(TAU * f * i / rate) * envelope(i, rate, 0.0005, 0.01)
            if i < len(tick):
                v += 0.6 * tick[i] * envelope(i, rate, 0.0003, 0.004)
            out[s0 + i] += level * v
    return out


def pip(rate=44100):
    """A button of the screen."""
    n = int(0.09 * rate)
    return [math.sin(TAU * 1046.5 * i / rate) * envelope(i, rate, 0.003, 0.022) + 0.25 * math.sin(TAU * 2093 * i / rate) * envelope(i, rate, 0.002, 0.01)
            for i in range(n)]


# ------------------------------ the bells ------------------------------

def bell(out, start, frequency, level, rate, decay=0.9):
    """A tine of a music box: a bright attack and a long soft tone, a little detuned."""
    s0 = int(start * rate)
    length = int(decay * 5 * rate)
    partials = ((1.0, 1.0, decay), (1.003, 0.35, decay * 0.8), (3.0, 0.22, decay * 0.25), (5.4, 0.12, decay * 0.1), (8.9, 0.05, decay * 0.05))
    n = len(out)
    for i in range(length):
        t = i / rate
        attack = min(1.0, t / 0.002)
        v = 0.0
        for ratio, amp, d in partials:
            v += amp * math.sin(TAU * frequency * ratio * t) * math.exp(-t / d)
        out[(s0 + i) % n] += level * attack * v


def chime(notes, gap, rate=44100, decay=0.35, tail=0.9):
    n = int((gap * len(notes) + tail) * rate)
    out = [0.0] * (n + int(decay * 5 * rate))
    for k, note in enumerate(notes):
        bell(out, k * gap, midi(note), 1.0 - 0.1 * k, rate, decay)
    out = out[:n]
    fade = int(0.15 * rate)
    for i in range(fade):
        out[n - fade + i] *= 1.0 - i / fade
    return out


# ------------------------------ the loops ------------------------------

def looped(samples, n):
    """The first n samples with what follows them faded in under their start: the end of the loop
    goes on into its beginning."""
    over = len(samples) - n
    out = samples[:n]
    for i in range(over):
        t = i / over
        out[i] = out[i] * math.sqrt(t) + samples[n + i] * math.sqrt(1.0 - t)
    return out


def breeze(rate=32000, seconds=16.0):
    """The air of the day: low noise breathing slowly, a loop."""
    rnd = random.Random(21)
    n = int(seconds * rate)
    wind = looped(lowpass(lowpass(noise(n + rate // 2, rnd), 500, rate), 500, rate), n)
    # The breath is periodic over the loop.
    return [wind[i] * (0.55 + 0.45 * math.sin(TAU * i / n * 3) * math.sin(TAU * i / n * 2 + 1.0)) for i in range(n)]


def bird(seed, rate=32000):
    """One phrase of a bird: a few chirps that rise or fall. The game plays the phrases one at a
    time, now and then, from somewhere around the player (Game/Sounds.cpp)."""
    rnd = random.Random(100 + seed)
    base = (2500, 3300, 2900, 3700, 2300)[seed % 5]
    notes = (3, 2, 4, 3, 5)[seed % 5]
    style = (0.2, 0.6, 0.85, 0.4, 0.75)[seed % 5]
    out = [0.0] * int(1.2 * rate)
    at = 0.01
    for k in range(notes):
        dur = rnd.uniform(0.05, 0.11)
        s0 = int(at * rate)
        f0 = base * (1.0 + (0.08 * k if style < 0.5 else -0.05 * k))
        phase = 0.0
        for i in range(int(dur * rate)):
            u = i / (dur * rate)
            f = f0 * (1.0 + (0.25 * u if style < 0.7 else -0.2 * u)) + 120 * math.sin(TAU * 38 * i / rate)
            phase += TAU * f / rate
            out[s0 + i] += math.sin(phase) * math.sin(math.pi * u) ** 2
        at += dur + rnd.uniform(0.02, 0.07)
    return lowpass(out[:int((at + 0.02) * rate)], 7000, rate)


def night_air(rate=32000, seconds=12.0):
    """The air of the night: a soft steady noise, a loop."""
    rnd = random.Random(31)
    n = int(seconds * rate)
    return looped(lowpass(lowpass(noise(n + rate // 2, rnd), 300, rate), 300, rate), n)


def cricket(seed, rate=32000):
    """A cricket for a while: a few chirps, each a row of short pulses, coming up and dying away.
    The game lets one sing now and then in the grass around the player."""
    rnd = random.Random(300 + seed)
    f = (4300, 4750)[seed % 2]
    period = (0.62, 0.74)[seed % 2]
    chirps = (5, 4)[seed % 2]
    out = [0.0] * int((chirps * period + 0.2) * rate)
    for c in range(chirps):
        # The first and the last chirp are softer: it does not start and stop like a switch.
        level = 0.55 if c in (0, chirps - 1) else 1.0
        t = 0.01 + c * period * rnd.uniform(0.96, 1.04)
        for p in range(rnd.randint(3, 4)):
            s0 = int((t + p * 0.028) * rate)
            for i in range(int(0.018 * rate)):
                u = i / (0.018 * rate)
                out[s0 + i] += level * math.sin(TAU * f * i / rate) * math.sin(math.pi * u)
    return out


def main():
    write_wav("place.wav", knock(), 44100, peak=0.8)
    write_wav("erase.wav", puff(), 44100, peak=0.8)
    write_wav("paint.wav", swish(), 44100, peak=0.6)
    write_wav("use.wav", clack(), 44100, peak=0.7)
    write_wav("click.wav", pip(), 44100, peak=0.5)
    write_wav("cheer.wav", chime([88, 92, 95, 100], 0.07, decay=0.3), 44100, peak=0.6)
    write_wav("hello.wav", chime([72, 76, 79, 84], 0.12, decay=0.45, tail=1.2), 44100, peak=0.6)
    # The air is a bed under everything: quiet, so that it is felt more than heard.
    write_wav("breeze.wav", breeze(), 32000, peak=0.07)
    write_wav("night.wav", night_air(), 32000, peak=0.05)
    for k in range(BIRDS):
        write_wav("bird%d.wav" % (k + 1), bird(k), 32000, peak=0.5)
    for k in range(CRICKETS):
        write_wav("cricket%d.wav" % (k + 1), cricket(k), 32000, peak=0.4)


if __name__ == "__main__":
    main()
