#!/usr/bin/env python3
"""Generates the game's sound effects as 16-bit mono 44.1 kHz WAV files.

The sounds are synthesized here, not recorded or downloaded, so they are original work
dedicated to the public domain (CC0 1.0), like everything else in assets/sounds/.
Output is deterministic: running it again rewrites byte-identical files.

Usage: python3 tools/make_sounds.py [output_directory]   (default: assets/sounds)
"""
import math
import random
import struct
import sys
import wave
from pathlib import Path

RATE = 44100


def tone(freq, seconds, decay, volume=1.0, overtone=0.0):
    """A sine with an exponential decay; `overtone` mixes in a partial at 2.4x for a woody ring."""
    count = int(RATE * seconds)
    out = []
    for i in range(count):
        t = i / RATE
        env = math.exp(-decay * t) * min(1.0, i / (0.002 * RATE))  # 2 ms attack avoids a click
        sample = math.sin(2 * math.pi * freq * t) + overtone * math.sin(2 * math.pi * freq * 2.4 * t)
        out.append(volume * env * sample / (1 + overtone))
    return out


def click(seconds, decay, volume, seed):
    """A short burst of noise: the contact of a piece on the board."""
    rng = random.Random(seed)
    count = int(RATE * seconds)
    previous = 0.0
    out = []
    for i in range(count):
        t = i / RATE
        previous = 0.55 * previous + 0.45 * rng.uniform(-1, 1)  # low-pass: duller, wooden
        out.append(volume * math.exp(-decay * t) * previous)
    return out


def mix(*parts):
    """Overlays sounds, each given as (start_seconds, samples)."""
    length = max(int(RATE * start) + len(samples) for start, samples in parts)
    out = [0.0] * length
    for start, samples in parts:
        offset = int(RATE * start)
        for i, value in enumerate(samples):
            out[offset + i] += value
    return out


def tock(freq, volume, seed):
    return mix((0, click(0.05, 90, volume, seed)), (0, tone(freq, 0.12, 38, volume * 0.9, 0.35)))


def fade_out(samples, seconds=0.01):
    n = min(len(samples), int(RATE * seconds))
    for i in range(n):
        samples[len(samples) - 1 - i] *= i / n
    return samples


SOUNDS = {
    # A single piece set down.
    "move": mix((0, tock(330, 0.55, 1))),
    # Two quick, lower contacts: the jumping piece and the one taken.
    "capture": mix((0, tock(250, 0.6, 2)), (0.075, tock(190, 0.6, 3))),
    # A short rising chime: a man becomes a king.
    "promotion": mix(
        (0.00, tone(523.25, 0.30, 9, 0.45, 0.15)),
        (0.09, tone(659.25, 0.30, 9, 0.45, 0.15)),
        (0.18, tone(783.99, 0.45, 7, 0.45, 0.15)),
    ),
    # A soft falling phrase that settles on a low note.
    "game_end": mix(
        (0.00, tone(523.25, 0.40, 6, 0.4, 0.15)),
        (0.18, tone(392.00, 0.40, 6, 0.4, 0.15)),
        (0.36, tone(261.63, 0.90, 4, 0.5, 0.15)),
    ),
}


def write(path, samples):
    peak = max(abs(s) for s in samples)
    scale = min(1.0, 0.8 / peak) if peak else 1.0  # headroom: the player scales volume down only
    fade_out(samples)
    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(RATE)
        wav.writeframes(b"".join(struct.pack("<h", int(max(-1, min(1, s * scale)) * 32767)) for s in samples))


def main():
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "assets/sounds")
    out.mkdir(parents=True, exist_ok=True)
    for name, samples in SOUNDS.items():
        write(out / f"{name}.wav", samples)
        print(f"wrote {out / (name + '.wav')}")


if __name__ == "__main__":
    main()
