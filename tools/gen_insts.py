#!/usr/bin/env python3
"""The instruments' samples: assets/insts/src/*.flac (see assets/insts/README.md for whose they are) into
app/dsp/insts.h. Each note: trimmed to its start, cut to length with a fade, brought to its own rate (a low
one where the instrument is dark anyway: a sampler's economy, and its sound), 8-bit mu-law. Needs ffmpeg,
numpy and scipy."""
import os, subprocess, tempfile
from fractions import Fraction
import numpy as np
import scipy.io.wavfile as wf
import scipy.signal as sg

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "assets", "insts", "src")
# instrument: its rate, then its notes: file, MIDI note it sounds, seconds kept, drive
INSTS = [
    ("WURLI", 14700, [("wurli_e3", 52, 1.0, 1.3), ("wurli_db4", 61, 0.95, 1.3), ("wurli_db5", 73, 0.6, 1.2)]),
    ("PIANO", 14700, [("piano_f3", 53, 0.75, 1.2), ("piano_a4", 69, 0.6, 1.2)]),
    ("GUITAR", 14700, [("guitar_d3", 50, 0.6, 1.2), ("guitar_a3", 57, 0.55, 1.2), ("guitar_d4", 62, 0.5, 1.2)]),
    ("HORN", 14700, [("trumpet_f4", 65, 0.42, 1.5), ("trumpet_d5", 74, 0.4, 1.5)]),
    ("FLUTE", 14700, [("flute_a5", 81, 0.6, 0.0)]),
    ("BASS", 11025, [("bass_a1", 33, 0.7, 1.4), ("bass_eb2", 39, 0.6, 1.4)]),
    ("STRINGS", 14700, [("strings_lo", 60, 0.75, 1.2), ("strings_hi", 67, 0.7, 1.2)]),
    ("MARIMBA", 14700, [("marimba_lo", 65, 0.4, 0.0), ("marimba_hi", 72, 0.35, 0.0)]),
    ("TROMBONE", 14700, [("trombone_lo", 58, 0.38, 1.4), ("trombone_hi", 62, 0.36, 1.4)]),
    ("PIZZ", 14700, [("pizz", 69, 0.4, 0.0)]),
    ("HARP", 14700, [("harp_g3", 55, 0.5, 0.0), ("harp_f4", 65, 0.45, 0.0)]),
    ("BELLS", 22050, [("bells_g6", 91, 0.3, 0.0)]),            # a glockenspiel: played two octaves and more under itself
    ("ORGAN", 11025, [("organ_gb3", 54, 0.45, 1.2), ("organ_gb4", 66, 0.45, 1.2)]),
    ("CLARINET", 14700, [("clarinet_f5", 77, 0.4, 1.2)]),
    ("VIOLIN", 14700, [("violin_a4", 69, 0.45, 1.2)]),
    ("FHORN", 14700, [("fhorn_d5", 74, 0.4, 1.4)]),
    ("TUBA", 11025, [("tuba_bb2", 46, 0.5, 1.4)]),
    ("XYLO", 14700, [("xylo_g5", 79, 0.3, 0.0)]),
    ("OBOE", 14700, [("oboe_f5", 77, 0.38, 1.2)]),
    ("BASSOON", 11025, [("bassoon_c3", 48, 0.5, 1.3)]),
]

def load(name):
    with tempfile.NamedTemporaryFile(suffix=".wav") as t:
        subprocess.run(["ffmpeg", "-nostdin", "-loglevel", "error", "-y", "-i", os.path.join(SRC, name + ".flac"), "-ac", "1",
                        "-ar", "44100", "-c:a", "pcm_s16le", t.name], check=True)
        sr, x = wf.read(t.name)
    return x.astype(np.float64) / 32768.0

def mulaw(x):
    y = np.sign(x) * np.log1p(255.0 * np.abs(x)) / np.log(256.0)
    return np.clip(np.round(128.0 + 127.0 * y), 1, 255).astype(np.uint8)

data, zones, insts = [], [], []
for iname, rate, notes in INSTS:
    insts.append((iname, len(zones), len(notes), rate))
    for name, root, secs, drive in notes:
        x = load(name)
        start = max(int(np.argmax(np.abs(x) > 0.03 * np.abs(x).max())) - 12, 0)
        x = x[start:start + int(secs * 44100)]
        fr = Fraction(rate, 44100)
        x = sg.resample_poly(x, fr.numerator, fr.denominator)
        x /= np.abs(x).max()
        if drive:
            x = np.tanh(x * drive) / np.tanh(drive)
        k = len(x) // 3                                                      # the last third fades
        x[-k:] *= np.linspace(1.0, 0.0, k) ** 1.5
        x[:3] *= (0.0, 0.4, 0.8)
        zones.append((name, len(data), len(x), rate, root))
        data.extend(mulaw(x * 0.98).tolist())
        data.extend([128, 128])

out = ["/* SPDX-License-Identifier: GPL-3.0-only */",
       "/* the instruments' samples: written by tools/gen_insts.py from assets/insts/src (whose they are, and under",
       " * what: assets/insts/README.md; the Wurlitzer is Greg Sullivan's, CC BY 3.0). 8-bit mu-law (drums.h's table). */",
       "typedef struct { uint32_t off, len; float rate; uint8_t root; } ins_zone_t;   /* rate: of 44.1 kHz; root: the MIDI note it sounds */",
       "enum { " + ", ".join("INS_" + n for n, _, _, _ in insts) + ", INS_N };",
       "static const struct { uint8_t first, n; } INS[INS_N] = {",
       *("    {%d, %d},   /* %s: %d Hz */" % (f, n, nm, r) for nm, f, n, r in insts),
       "};",
       "static const ins_zone_t INS_ZONE[%d] = {" % len(zones),
       *("    {%d, %d, %.6ff, %d},   /* %s: %.2f s */" % (o, l, r / 44100.0, root, n, l / r) for n, o, l, r, root in zones),
       "};",
       "static const uint8_t INS_DATA[%d] = {" % len(data)]
out += ["    " + ",".join(str(v) for v in data[i:i + 32]) + "," for i in range(0, len(data), 32)]
out += ["};"]
path = os.path.join(HERE, "..", "app", "dsp", "insts.h")
open(path, "w").write("\n".join(out) + "\n")
print("wrote", os.path.normpath(path), len(data), "bytes of samples")
