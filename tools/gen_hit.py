#!/usr/bin/env python3
"""The orchestra hit: assets/insts/src/orch_hit.flac, stacked from staccato notes of VSCO 2 Community Edition
(CC0 1.0, https://github.com/sgossner/VSCO-2-CE): give its checkout's path. Each note is brought to a note of C
(by its measured pitch), levelled and summed with a timpani stroke. Needs ffmpeg, numpy and scipy."""
import os, subprocess, sys, tempfile
import numpy as np
import scipy.io.wavfile as wf
import scipy.signal as sg

HERE = os.path.dirname(os.path.abspath(__file__))
PARTS = [("Brass/Trumpet/stac/Sum_SHTrumpet_stac_C3_v3_rr1.wav", 261.63, 1.0), ("Brass/Trumpet/stac/Sum_SHTrumpet_stac_G3_v3_rr1.wav", 392.0, 0.7),
         ("Brass/Trumpet/stac/Sum_SHTrumpet_stac_C5_v3_rr1.wav", 523.25, 0.8), ("Brass/F Horn/stac/MOHorn_stac_C3_v3_rr1.wav", 196.0, 0.8),
         ("Brass/Tenor Trombone/stac/tenortbn_stac_D3_v4_rr1.wav", 130.81, 1.0), ("Brass/Tuba/stac/Tuba3_stac_A#0_v2_rr1_Sum.wav", 65.41, 1.0)]
TIMP = "Percussion/Timpani/Timpani1_Hit_v3_rr1_Sum.wav"

def load(path):
    with tempfile.NamedTemporaryFile(suffix=".wav") as t:
        subprocess.run(["ffmpeg", "-nostdin", "-loglevel", "error", "-y", "-i", path, "-ac", "1", "-ar", "44100", "-c:a", "pcm_s16le", t.name], check=True)
        _, x = wf.read(t.name)
    x = x.astype(np.float64) / 32768.0
    st = max(int(np.argmax(np.abs(x) > 0.05 * np.abs(x).max())) - 20, 0)
    return x[st:st + 44100]

def pitch(x):                                    # the lowest strong partial
    sp = np.abs(np.fft.rfft(x[2000:2000 + 16384] * np.hanning(16384), 65536))
    f = np.fft.rfftfreq(65536, 1 / 44100)
    for i in range(1, len(f) - 1):
        if f[i] > 40 and sp[i] > 0.25 * sp.max() and sp[i] >= sp[i - 1] and sp[i] >= sp[i + 1]:
            return f[i]

src = sys.argv[1]
n = int(0.7 * 44100)
mix = np.zeros(n)
for path, hz, g in PARTS:
    x = load(os.path.join(src, path))
    y = sg.resample(x, int(len(x) * pitch(x) / hz))
    k = min(n, len(y))
    mix[:k] += g * y[:k] / np.abs(y).max()
t = load(os.path.join(src, TIMP))
k = min(n, len(t))
mix[:k] += 0.9 * t[:k] / np.abs(t).max()
with tempfile.NamedTemporaryFile(suffix=".wav") as w:
    wf.write(w.name, 44100, (mix / np.abs(mix).max() * 30000).astype(np.int16))
    subprocess.run(["ffmpeg", "-nostdin", "-loglevel", "error", "-y", "-i", w.name, os.path.join(HERE, "..", "assets", "insts", "src", "orch_hit.flac")], check=True)
