import math
import os
import random
import struct
import wave

SAMPLE_RATE = 44100
PEAK = 0.92
OUTPUT_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data", "assets", "audio"))

def clamp_sample(value):
    return max(-1.0, min(1.0, value))

def normalize(samples, target_peak=PEAK):
    peak = max(abs(value) for value in samples)
    if peak <= 0.0:
        return [0.0 for _ in samples]
    scale = target_peak / peak
    return [value * scale for value in samples]

def smooth(samples, factor):
    output = []
    state = 0.0
    for value in samples:
        state += factor * (value - state)
        output.append(state)
    return output

def write_wave(filename, samples):
    os.makedirs(OUTPUT_DIR, exist_ok=True)
    target = os.path.join(OUTPUT_DIR, filename)
    with wave.open(target, "wb") as handle:
        handle.setnchannels(1)
        handle.setsampwidth(2)
        handle.setframerate(SAMPLE_RATE)
        data = b"".join(struct.pack("<h", int(clamp_sample(v) * 32767.0)) for v in samples)
        handle.writeframes(data)
    return target

def build_horror_ambience():
    generator = random.Random(6661)
    duration = 8.0
    count = int(duration * SAMPLE_RATE)
    raw_noise = [generator.uniform(-1.0, 1.0) for _ in range(count)]
    wind = smooth(raw_noise, 0.015)
    f_d1 = 36.7
    f_a1 = 55.0
    f_f2 = 87.3
    f_ab2 = 103.8
    f_cs3 = 138.6
    samples = []
    for index in range(count):
        t = index / SAMPLE_RATE
        phase = (t / duration) * 2.0 * math.pi
        lfo1 = 0.5 + 0.5 * math.sin(phase * 1.0)
        lfo2 = 0.5 + 0.5 * math.cos(phase * 2.0)
        sub = math.sin(2.0 * math.pi * f_d1 * t) * 0.45
        fifth = math.sin(2.0 * math.pi * f_a1 * t) * 0.35
        pad_min = math.sin(2.0 * math.pi * f_f2 * t) * 0.28 * lfo1
        pad_dim = math.sin(2.0 * math.pi * f_ab2 * t) * 0.22 * lfo2
        pad_lead = math.sin(2.0 * math.pi * f_cs3 * t) * 0.18 * (1.0 - lfo1 * 0.5)
        chime1 = math.sin(2.0 * math.pi * 370.0 * t) * math.exp(-((t % 2.66) * 3.5)) * 0.12
        chime2 = math.sin(2.0 * math.pi * 740.0 * t) * math.exp(-(((t + 1.33) % 2.66) * 4.0)) * 0.08
        air = wind[index] * (0.20 + 0.15 * lfo2)
        samples.append(sub + fifth + pad_min + pad_dim + pad_lead + chime1 + chime2 + air)
    fade_len = int(0.08 * SAMPLE_RATE)
    for i in range(fade_len):
        w = i / fade_len
        samples[i] = samples[i] * w + samples[count - fade_len + i] * (1.0 - w)
        samples[count - fade_len + i] = samples[i]
    return normalize(samples, 0.88)

def lowpass(samples, cutoff_hz, passes=2):
    factor = 1.0 - math.exp(-2.0 * math.pi * cutoff_hz / SAMPLE_RATE)
    output = samples
    for _ in range(passes):
        output = smooth(output, factor)
    return output

def build_zombie_growl():
    generator = random.Random(4040)
    duration = 1.4
    count = int(duration * SAMPLE_RATE)
    noise = lowpass([generator.uniform(-1.0, 1.0) for _ in range(count)], 700.0)
    samples = []
    phase = 0.0
    for index in range(count):
        t = index / SAMPLE_RATE
        rel = t / duration
        attack = min(1.0, t / 0.18)
        env = attack * math.pow(1.0 - rel, 1.3)
        vibrato = 1.0 + 0.035 * math.sin(2.0 * math.pi * 4.5 * t)
        f0 = (74.0 - 16.0 * rel) * vibrato
        phase += 2.0 * math.pi * f0 / SAMPLE_RATE
        rough = 0.72 + 0.28 * math.sin(2.0 * math.pi * 17.0 * t)
        body = math.sin(phase) + 0.55 * math.sin(2.0 * phase) + 0.32 * math.sin(3.0 * phase) + 0.18 * math.sin(4.0 * phase)
        vowel = 0.30 * math.sin(2.0 * math.pi * 280.0 * t) + 0.16 * math.sin(2.0 * math.pi * 540.0 * t)
        breath = noise[index] * 0.9 * (0.5 + 0.5 * rough)
        samples.append((body * rough + vowel * rough + breath) * env)
    return normalize(lowpass(samples, 1500.0, 3), 0.78)
def build_zombie_attack():
    generator = random.Random(5050)
    duration = 0.85
    count = int(duration * SAMPLE_RATE)
    noise = [generator.uniform(-1.0, 1.0) for _ in range(count)]
    samples = []
    snap_point = int(0.32 * SAMPLE_RATE)
    snap_len = int(0.04 * SAMPLE_RATE)
    for index in range(count):
        t = index / SAMPLE_RATE
        if index < snap_point:
            rel = index / snap_point
            env = math.pow(rel, 1.8)
            f0 = 55.0 + 40.0 * rel
            snarl = math.sin(2.0 * math.pi * f0 * t) * 0.55
            formant = math.sin(2.0 * math.pi * 600.0 * t) * 0.40
            hiss = noise[index] * 0.45 * rel
            val = (snarl + formant + hiss) * env
        else:
            rel_snap = (index - snap_point) / (count - snap_point)
            decay = math.exp(-7.5 * rel_snap)
            jaw_snap = 0.0
            if index < (snap_point + snap_len):
                s_rel = (index - snap_point) / snap_len
                jaw_snap = noise[index] * (1.0 - s_rel) * 1.8 + math.sin(2.0 * math.pi * 140.0 * t) * 1.2
            crunch = noise[index] * decay * 0.55
            growl_tail = math.sin(2.0 * math.pi * 50.0 * t) * decay * 0.60
            val = (jaw_snap + crunch + growl_tail)
        samples.append(val)
    return normalize(lowpass(samples, 2200.0, 2), 0.82)

def build_zombie_hit():
    generator = random.Random(6060)
    duration = 0.65
    count = int(duration * SAMPLE_RATE)
    noise = [generator.uniform(-1.0, 1.0) for _ in range(count)]
    samples = []
    thud_len = int(0.08 * SAMPLE_RATE)
    for index in range(count):
        t = index / SAMPLE_RATE
        rel = t / duration
        decay = math.exp(-6.0 * t)
        thud = 0.0
        if index < thud_len:
            thud_env = 1.0 - (index / thud_len)
            sweep_f = 95.0 * math.exp(-25.0 * t) + 38.0
            thud = math.sin(2.0 * math.pi * sweep_f * t) * thud_env * 1.5
        bone_crunch = noise[index] * math.exp(-18.0 * t) * 0.85
        grunt_f = 110.0 - 50.0 * rel
        grunt = math.sin(2.0 * math.pi * grunt_f * t) * 0.70 * decay
        rasp = noise[index] * 0.25 * decay
        samples.append(thud + bone_crunch + grunt + rasp)
    return normalize(lowpass(samples, 2500.0, 2), 0.82)

def main():
    print(write_wave("sfx_hospital_ambience.wav", build_horror_ambience()))
    print(write_wave("sfx_creature_growl.wav", build_zombie_growl()))
    print(write_wave("sfx_creature_attack.wav", build_zombie_attack()))
    print(write_wave("sfx_creature_hit.wav", build_zombie_hit()))
    return 0

if __name__ == "__main__":
    main()
