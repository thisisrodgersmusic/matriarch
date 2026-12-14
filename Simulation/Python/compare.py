"""Compare aligned 16-bit PCM sustained tones. Use one channel per run."""
import argparse
import json
import wave
import numpy as np


def analyse(path, channel, nominal):
    with wave.open(path, "rb") as f:
        if f.getsampwidth() != 2 or channel not in range(f.getnchannels()):
            raise ValueError("Select an existing PCM16 channel")
        fs = f.getframerate()
        samples = np.frombuffer(f.readframes(f.getnframes()), dtype="<i2")
        x = samples[channel::f.getnchannels()].astype(float) / 32768
    if len(x) * nominal / fs < 20 or not 0 < nominal < fs / 24:
        raise ValueError("Need >=20 cycles and room for 10 harmonics")
    x -= x.mean()
    rms = np.sqrt(np.mean(x**2))
    if rms < 1e-7:
        raise ValueError("Silent input")
    bins = 4 * len(x)
    spectrum = np.abs(np.fft.rfft(x * np.hanning(len(x)), bins))
    centre = nominal * bins / fs
    lo, hi = int(.94 * centre), int(1.06 * centre)
    peak = lo + int(np.argmax(spectrum[lo:hi]))
    if peak in (lo, hi - 1) or spectrum[peak] < spectrum.max() * .001:
        raise ValueError("No reliable fundamental near expected frequency")
    a, b, c = np.log(spectrum[peak - 1:peak + 2] + 1e-20)
    f0 = (peak + .5 * (a - c) / (a - 2 * b + c)) * fs / bins
    window = np.hanning(len(x))
    phase = np.arange(len(x)) * (2j * np.pi * f0 / fs)
    amps = np.array([abs(np.dot(x * window, np.exp(h * phase)))
                     for h in range(1, 11)]) * 2 / window.sum()
    return dict(hz=f0, rms_dbfs=20*np.log10(rms),
                harmonics_dbfs=20*np.log10(np.maximum(amps, 1e-10)),
                thd_percent=100*np.linalg.norm(amps[1:])/amps[0])


def compare(ref, model, channel, nominal):
    a, b = [analyse(path, channel, nominal) for path in (ref, model)]
    return dict(reference=a, model=b, cents=1200*np.log2(b["hz"]/a["hz"]),
                delta_db=b["harmonics_dbfs"] - a["harmonics_dbfs"])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ref")
    parser.add_argument("model")
    parser.add_argument("nominal", type=float)
    parser.add_argument("--channel", type=int, default=0)
    print(json.dumps(compare(**vars(parser.parse_args())), indent=2,
                     default=lambda x: x.tolist()))
