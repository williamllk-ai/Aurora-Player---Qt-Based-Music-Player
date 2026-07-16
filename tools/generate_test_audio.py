#!/usr/bin/env python3
"""Generate an original public-domain WAV used for acceptance testing."""

import math
import pathlib
import struct
import wave


ROOT = pathlib.Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "test_media" / "Aurora Test Signal.wav"
SAMPLE_RATE = 44_100
DURATION = 18.0


def envelope(t: float) -> float:
    beat = t % 2.0
    attack = min(1.0, beat / 0.08)
    release = math.exp(-2.2 * beat)
    return attack * release


def sample(t: float) -> float:
    notes = (220.0, 277.18, 329.63, 440.0)
    section = min(len(notes) - 1, int(t // 4.5))
    fundamental = notes[section]
    tone = 0.52 * math.sin(2.0 * math.pi * fundamental * t)
    tone += 0.22 * math.sin(2.0 * math.pi * fundamental * 1.5 * t)
    tone += 0.10 * math.sin(2.0 * math.pi * fundamental * 2.0 * t)
    click_phase = t % 0.5
    click = math.sin(2.0 * math.pi * 880.0 * t) * math.exp(-35.0 * click_phase)
    return max(-1.0, min(1.0, (tone * (0.35 + 0.65 * envelope(t)) + click * 0.16) * 0.72))


def main() -> None:
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    with wave.open(str(OUTPUT), "wb") as wav:
        wav.setnchannels(2)
        wav.setsampwidth(2)
        wav.setframerate(SAMPLE_RATE)
        frames = bytearray()
        for index in range(int(SAMPLE_RATE * DURATION)):
            t = index / SAMPLE_RATE
            left = int(sample(t) * 32767)
            right = int(sample(t + 0.0007) * 32767)
            frames.extend(struct.pack("<hh", left, right))
        wav.writeframes(frames)
    print(OUTPUT)


if __name__ == "__main__":
    main()

