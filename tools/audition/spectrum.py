#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 swtdr34mz (DR34MLESS)
"""Brightness of audition WAVs: spectral centroid, the share over 5 kHz, the low end under 120 Hz, the
'honk' (1-3 kHz) - over the played part (the first argument's seconds), averaged.   spectrum.py secs a.wav b.wav"""
import sys, wave, numpy as np
secs = float(sys.argv[1])
for path in sys.argv[2:]:
    w = wave.open(path); sr = w.getframerate()
    x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, 2).astype(float).mean(axis=1) / 32768
    x = x[:int(secs * sr)]
    N = 8192; P = np.zeros(N // 2 + 1)
    for s in range(0, len(x) - N, N // 2):
        P += np.abs(np.fft.rfft(x[s:s + N] * np.hanning(N))) ** 2
    f = np.fft.rfftfreq(N, 1 / sr)
    tot = P.sum()
    band = lambda a, b: 10 * np.log10(P[(f >= a) & (f < b)].sum() / tot + 1e-12)
    print(f"{path:24s} centroid {np.sum(f * P) / tot:6.0f} Hz  <120 {band(0,120):6.1f}  1-3k {band(1000,3000):6.1f}  >5k {band(5000,24000):6.1f} dB")
