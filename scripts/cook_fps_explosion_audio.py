import math
import os
import random
import struct
import sys
import wave

SAMPLE_RATE = 44100
PEAK = 0.92
OUTPUT_DIRECTORY = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data", "assets", "audio")

EXPLOSION_NAME = "sfx_explosion.wav"
EXPLOSION_SECONDS = 1.6
EXPLOSION_SEED = 1701
EXPLOSION_LOW_HZ = 52.0
EXPLOSION_BODY_HZ = 94.0
EXPLOSION_NOISE_DECAY = 5.5
EXPLOSION_TONE_DECAY = 3.2
EXPLOSION_CRACK_SECONDS = 0.012
EXPLOSION_NOISE_MIX = 0.55
EXPLOSION_SMOOTHING = 0.16

FLASH_NAME = "sfx_flashbang.wav"
FLASH_SECONDS = 2.0
FLASH_SEED = 2203
FLASH_BANG_DECAY = 22.0
FLASH_RING_HZ = 3150.0
FLASH_RING_SECOND_HZ = 4730.0
FLASH_RING_DECAY = 2.6
FLASH_RING_DELAY_SECONDS = 0.035
FLASH_RING_MIX = 0.32
FLASH_NOISE_MIX = 0.85


def smooth(samples, factor):
    output = []
    state = 0.0
    for value in samples:
        state += factor * (value - state)
        output.append(state)
    return output


def normalize(samples):
    peak = max(abs(value) for value in samples)
    scale = PEAK / peak if peak > 0.0 else 0.0
    return [value * scale for value in samples]


def build_explosion():
    generator = random.Random(EXPLOSION_SEED)
    count = int(EXPLOSION_SECONDS * SAMPLE_RATE)
    crack_count = int(EXPLOSION_CRACK_SECONDS * SAMPLE_RATE)
    noise = [generator.uniform(-1.0, 1.0) for _ in range(count)]
    rumble = smooth(noise, EXPLOSION_SMOOTHING)
    samples = []
    for index in range(count):
        time = index / SAMPLE_RATE
        noise_env = math.exp(-EXPLOSION_NOISE_DECAY * time)
        tone_env = math.exp(-EXPLOSION_TONE_DECAY * time)
        sweep = EXPLOSION_BODY_HZ * math.exp(-time * 2.0) + EXPLOSION_LOW_HZ
        tone = math.sin(2.0 * math.pi * sweep * time) * tone_env
        crack = noise[index] * (1.0 - index / crack_count) if index < crack_count else 0.0
        samples.append(rumble[index] * noise_env * EXPLOSION_NOISE_MIX * 4.0 + tone + crack)
    return normalize(samples)


def build_flashbang():
    generator = random.Random(FLASH_SEED)
    count = int(FLASH_SECONDS * SAMPLE_RATE)
    delay = int(FLASH_RING_DELAY_SECONDS * SAMPLE_RATE)
    samples = []
    for index in range(count):
        time = index / SAMPLE_RATE
        bang = generator.uniform(-1.0, 1.0) * math.exp(-FLASH_BANG_DECAY * time) * FLASH_NOISE_MIX
        ring = 0.0
        if index >= delay:
            ring_time = (index - delay) / SAMPLE_RATE
            ring_env = math.exp(-FLASH_RING_DECAY * ring_time) * FLASH_RING_MIX
            ring = (math.sin(2.0 * math.pi * FLASH_RING_HZ * ring_time) +
                    0.6 * math.sin(2.0 * math.pi * FLASH_RING_SECOND_HZ * ring_time)) * ring_env
        samples.append(bang + ring)
    return normalize(samples)


def write_wave(name, samples):
    path = os.path.normpath(os.path.join(OUTPUT_DIRECTORY, name))
    with wave.open(path, "wb") as handle:
        handle.setnchannels(1)
        handle.setsampwidth(2)
        handle.setframerate(SAMPLE_RATE)
        handle.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, value)) * 32767.0)) for value in samples))
    return path


def main():
    print(write_wave(EXPLOSION_NAME, build_explosion()))
    print(write_wave(FLASH_NAME, build_flashbang()))
    return 0


if __name__ == "__main__":
    sys.exit(main())
