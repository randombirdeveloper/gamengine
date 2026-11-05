import math
import os
import random
import struct
import sys
import wave

SAMPLE_RATE = 44100
PEAK = 0.92
OUTPUT_DIRECTORY = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data", "assets", "audio"))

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

def write_wave(name, samples):
    path = os.path.join(OUTPUT_DIRECTORY, name)
    os.makedirs(OUTPUT_DIRECTORY, exist_ok=True)
    with wave.open(path, "wb") as handle:
        handle.setnchannels(1)
        handle.setsampwidth(2)
        handle.setframerate(SAMPLE_RATE)
        handle.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, value)) * 32767.0)) for value in samples))
    return path

def build_sniper_shot():
    generator = random.Random(1337)
    duration = 1.8
    count = int(duration * SAMPLE_RATE)
    crack_count = int(0.025 * SAMPLE_RATE)
    noise = [generator.uniform(-1.0, 1.0) for _ in range(count)]
    rumble = smooth(noise, 0.22)
    samples = []
    for index in range(count):
        t = index / SAMPLE_RATE
        noise_env = math.exp(-4.2 * t)
        tone_env = math.exp(-3.0 * t)
        sweep = 120.0 * math.exp(-t * 3.5) + 40.0
        tone = math.sin(2.0 * math.pi * sweep * t) * tone_env
        crack = noise[index] * (1.0 - index / crack_count) if index < crack_count else 0.0
        samples.append(rumble[index] * noise_env * 3.5 + tone * 1.5 + crack * 2.0)
    return normalize(samples)

def build_sniper_bolt():
    generator = random.Random(2442)
    duration = 0.45
    count = int(duration * SAMPLE_RATE)
    samples = []
    for index in range(count):
        t = index / SAMPLE_RATE
        click1 = math.exp(-45.0 * abs(t - 0.08)) * math.sin(2.0 * math.pi * 1800.0 * t)
        slide = math.exp(-12.0 * abs(t - 0.22)) * (generator.uniform(-0.4, 0.4))
        click2 = math.exp(-50.0 * abs(t - 0.38)) * math.sin(2.0 * math.pi * 2200.0 * t)
        samples.append(click1 + slide + click2)
    return normalize(samples)

def build_scope_in():
    generator = random.Random(3553)
    duration = 0.25
    count = int(duration * SAMPLE_RATE)
    samples = []
    for index in range(count):
        t = index / SAMPLE_RATE
        env = math.sin(math.pi * (t / duration))
        click = math.exp(-70.0 * abs(t - 0.15)) * math.sin(2.0 * math.pi * 3200.0 * t)
        swish = generator.uniform(-0.3, 0.3) * env
        samples.append(click * 0.8 + swish * 0.4)
    return normalize(samples)

def build_scope_out():
    generator = random.Random(4664)
    duration = 0.20
    count = int(duration * SAMPLE_RATE)
    samples = []
    for index in range(count):
        t = index / SAMPLE_RATE
        env = math.sin(math.pi * (t / duration))
        click = math.exp(-60.0 * abs(t - 0.08)) * math.sin(2.0 * math.pi * 2400.0 * t)
        swish = generator.uniform(-0.25, 0.25) * env
        samples.append(click * 0.6 + swish * 0.4)
    return normalize(samples)

def build_breath_in():
    generator = random.Random(5775)
    duration = 0.8
    count = int(duration * SAMPLE_RATE)
    noise = [generator.uniform(-1.0, 1.0) for _ in range(count)]
    filtered = smooth(noise, 0.06)
    samples = []
    for index in range(count):
        t = index / SAMPLE_RATE
        env = math.sin(math.pi * (t / duration))
        samples.append(filtered[index] * env)
    return normalize(samples)

def build_breath_out():
    generator = random.Random(6886)
    duration = 0.9
    count = int(duration * SAMPLE_RATE)
    noise = [generator.uniform(-1.0, 1.0) for _ in range(count)]
    filtered = smooth(noise, 0.08)
    samples = []
    for index in range(count):
        t = index / SAMPLE_RATE
        env = math.exp(-2.5 * t)
        samples.append(filtered[index] * env)
    return normalize(samples)

def main():
    names_and_builders = [
        ("sfx_sniper_shot.wav", build_sniper_shot),
        ("sfx_sniper_bolt.wav", build_sniper_bolt),
        ("sfx_scope_in.wav", build_scope_in),
        ("sfx_scope_out.wav", build_scope_out),
        ("sfx_breath_in.wav", build_breath_in),
        ("sfx_breath_out.wav", build_breath_out),
    ]
    for name, builder in names_and_builders:
        path = write_wave(name, builder())
        print("COOK_AUDIO: {}".format(path))

if __name__ == "__main__":
    main()
