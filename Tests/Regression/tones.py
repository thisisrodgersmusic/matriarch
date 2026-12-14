import pathlib
import sys
import tempfile
import wave
import numpy as np

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[2] / "Simulation/Python"))
from compare import compare

with tempfile.TemporaryDirectory() as root:
    paths = [root + "/a.wav", root + "/b.wav"]
    for i, path in enumerate(paths):
        phase = np.arange(48000) * (2*np.pi * 440 * 2**(i*5/1200) / 48000)
        x = .5 * np.sin(phase) + .05 * np.sin(2 * phase)
        with wave.open(path, "wb") as out:
            out.setparams((1, 2, 48000, 0, "NONE", ""))
            out.writeframes((32767 * x).astype("<i2").tobytes())
    result = compare(*paths, 0, 440)
    print(result["cents"], result["model"]["thd_percent"])
    if abs(result["cents"] - 5) > .01 or abs(result["model"]["thd_percent"] - 10) > .01:
        raise AssertionError(result)
