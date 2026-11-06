import glob
import math
import os
import struct
import wave

AUDIO_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data", "assets", "audio"))
BRIGHTNESS_LIMIT_HZ = 5500.0
CUTOFF_HZ = 4200.0
PEAK_TARGET = 0.82
FADE_SECONDS = 0.004
SKIP_FILES = ("sfx_hospital_ambience.wav",)

def read_mono(path):
    with wave.open(path, "rb") as handle:
        count = handle.getnframes()
        rate = handle.getframerate()
        channels = handle.getnchannels()
        raw = struct.unpack("<%dh" % (count * channels), handle.readframes(count))
    return [value / 32768.0 for value in raw[::channels]], rate

def crossing_rate(samples, rate):
    crossings = sum(1 for i in range(1, len(samples)) if (samples[i] > 0.0) != (samples[i - 1] > 0.0))
    return crossings * rate / (2.0 * len(samples))

def lowpass(samples, rate, cutoff):
    factor = 1.0 - math.exp(-2.0 * math.pi * cutoff / rate)
    output = samples
    for _ in range(2):
        state = 0.0
        filtered = []
        for value in output:
            state += factor * (value - state)
            filtered.append(state)
        output = filtered
    return output

def soften(samples, rate):
    source_peak = max(abs(value) for value in samples)
    shaped = [math.tanh(value * 1.4) for value in lowpass(samples, rate, CUTOFF_HZ)]
    fade = max(1, int(FADE_SECONDS * rate))
    for i in range(min(fade, len(shaped))):
        weight = i / fade
        shaped[i] *= weight
        shaped[-1 - i] *= weight
    peak = max(abs(value) for value in shaped) or 1.0
    return [value * min(PEAK_TARGET, source_peak) / peak for value in shaped]

def write_mono(path, samples, rate):
    with wave.open(path, "wb") as handle:
        handle.setnchannels(1)
        handle.setsampwidth(2)
        handle.setframerate(rate)
        handle.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, v)) * 32767.0)) for v in samples))

def main():
    for path in sorted(glob.glob(os.path.join(AUDIO_DIR, "*.wav"))):
        name = os.path.basename(path)
        samples, rate = read_mono(path)
        if name in SKIP_FILES or crossing_rate(samples, rate) <= BRIGHTNESS_LIMIT_HZ:
            continue
        write_mono(path, soften(samples, rate), rate)
        print(name)
    return 0

if __name__ == "__main__":
    main()
