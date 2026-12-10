#!/usr/bin/env python3
"""The drums' samples: assets/drums/src/*.flac (CC0, see assets/drums/README.md) into app/dsp/drums.h.
Each hit: its microphones mixed, the start trimmed to the stroke, cut to length with a fade, 22.05 kHz,
8-bit mu-law. Needs ffmpeg, numpy and scipy."""
import os, subprocess, tempfile
import numpy as np
import scipy.io.wavfile as wf
import scipy.signal as sg

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "assets", "drums", "src")
SR = 22050
# name: the microphones and their levels, seconds kept, drive (tape-like saturation, 0 none)
HITS = [
    ("KICK", [("kick_close", 0.8), ("kick_oh", 0.5)], 0.32, 1.6),
    ("KICK_OPEN", [("kick_open", 1.0)], 0.42, 1.3),
    ("SNARE", [("snare_top", 1.0), ("snare_btm", 0.3), ("snare_oh", 0.9)], 0.30, 1.4),
    ("RIMSHOT", [("rimshot_top", 0.7), ("rimshot_oh", 0.7)], 0.28, 1.4),
    ("BRUSH", [("brush", 1.0)], 0.24, 0.0),
    ("STICK", [("sidestick", 1.0)], 0.14, 1.2),
    ("HAT", [("hat_closed", 1.0)], 0.12, 0.0),
    ("HAT_TIGHT", [("hat_tight", 1.0)], 0.07, 0.0),
    ("HAT_OPEN", [("hat_open", 1.0)], 0.45, 0.0),
    ("HAT_HALF", [("hat_half", 1.0)], 0.25, 0.0),
    ("TOM", [("tom", 1.0)], 0.35, 1.3),
    # hand percussion (VSCO 2 Community Edition, CC0): the Congas kit
    ("TUMBA", [("tumba", 1.0)], 0.25, 1.2),
    ("QUINTO", [("quinto", 1.0)], 0.18, 1.2),
    ("TAMB", [("tamb", 1.0)], 0.09, 0.0),
    ("TAMB_SHAKE", [("tamb_shake", 1.0)], 0.2, 0.0),
    ("CLAVES", [("claves", 1.0)], 0.08, 0.0),
]

def load(name):
    with tempfile.NamedTemporaryFile(suffix=".wav") as t:
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", os.path.join(SRC, name + ".flac"), "-ar", "44100", t.name], check=True)
        sr, x = wf.read(t.name)
    x = x.astype(np.float64)
    x /= float(np.iinfo(np.int32).max if x.dtype != np.int16 and np.abs(x).max() > 40000 else 32768)
    return x if x.ndim == 1 else x.mean(axis=1)

def mulaw(x):
    y = np.sign(x) * np.log1p(255.0 * np.abs(x)) / np.log(256.0)
    return np.clip(np.round(128.0 + 127.0 * y), 1, 255).astype(np.uint8)

data, table = [], []
for name, mics, secs, drive in HITS:
    parts = [load(m) * g for m, g in mics]
    n = min(len(p) for p in parts)
    x = sum(p[:n] for p in parts)
    start = max(int(np.argmax(np.abs(x) > 0.02 * np.abs(x).max())) - 8, 0)   # the stroke, a hair before it
    x = x[start:start + int(secs * 44100)]
    x = sg.resample_poly(x, 1, 2)
    x /= np.abs(x).max()
    if drive:
        x = np.tanh(x * drive) / np.tanh(drive)
    k = len(x) // 4                                                          # the last quarter fades
    x[-k:] *= np.linspace(1.0, 0.0, k) ** 2
    x[:2] *= (0.0, 0.5)
    table.append((name, len(data), len(x)))
    data.extend(mulaw(x * 0.98).tolist())
    data.extend([128, 128])                                                  # two of silence: the interpolation's

out = ["/* SPDX-License-Identifier: GPL-3.0-only */",
       "/* the drums' samples: written by tools/gen_drums.py from assets/drums/src (Big Rusty Drums by Karoryfer",
       " * Samples, CC0 1.0: assets/drums/README.md). 22.05 kHz, 8-bit mu-law, read in place from the flash. */",
       "enum { " + ", ".join("DRS_" + n for n, _, _ in table) + ", DRS_N };",
       "static const struct { uint32_t off, len; } DRS[DRS_N] = {",
       *("    {%d, %d},   /* %s: %.2f s */" % (o, l, n, l / SR) for n, o, l in table),
       "};",
       "static const float DRS_MU[256] = {"]
mu = [0.0 if i == 128 else float(np.sign(i - 128) * (256.0 ** (abs(i - 128) / 127.0) - 1.0) / 255.0) for i in range(256)]
out += ["    " + ", ".join("%.6ff" % v for v in mu[i:i + 8]) + "," for i in range(0, 256, 8)]
out += ["};", "static const uint8_t DRS_DATA[%d] = {" % len(data)]
out += ["    " + ",".join(str(v) for v in data[i:i + 32]) + "," for i in range(0, len(data), 32)]
out += ["};"]
path = os.path.join(HERE, "..", "app", "dsp", "drums.h")
open(path, "w").write("\n".join(out) + "\n")
print("wrote", os.path.normpath(path), len(data), "bytes of samples")
