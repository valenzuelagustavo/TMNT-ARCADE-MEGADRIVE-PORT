#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_vo_boost.py (19/12) -- sube el volumen de dos voice over que se escuchaban muy bajos en la consola
=====================================================================================================
  shell_brain.wav (Rocksteady, "...shell-brain", cutscene del Sewer): el 6650 tenia pico 33% y rms(voz) 7,6% (el original llego a
      8 kHz / 8 bits muy bajo); come_and_get_them, que suena justo antes, tiene rms 21% y pico 82%. Se lo deja a ese nivel.
  thats_final_insult_baxter.wav (Baxter-mosca, garage Mega Mode): estaba en rms 20,5% / pico 78% como el resto, pero en el garage
      compite con la musica y los golpes y se perdia: se sube a rms ~29% / pico ~96% (parecido a "Yippee-I-Ay!", pico 100%).
Mismo tratamiento que gen_shell_shock.py (puntas recortadas 10 ms antes / 20 ms despues, resample_poly a 6650 Hz, rodilla suave
tanh, fade de 5 ms, 16 bit mono) pero con la rodilla / pico / rms de la tabla. Los originales (res/audio/*.wav) no se tocan.

Uso (desde la raiz):  python tools/gen_vo_boost.py
"""
import os
import wave
from fractions import Fraction

import numpy as np
from scipy.signal import resample_poly

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
OUT_RATE = 6650
THRESH = 0.02
PRE_MS, POST_MS = 10, 20
FADE_MS = 5
# nombre: (rms objetivo sobre la voz, rodilla, pico)
TABLA = {
    'shell_brain':                   (0.21, 0.60, 0.82),
    'thats_final_insult_baxter':     (0.29, 0.70, 0.96),
}


def soft(x, knee, peak):
    y = x.copy()
    m = np.abs(y) > knee
    span = peak - knee
    y[m] = np.sign(y[m]) * (knee + span * np.tanh((np.abs(y[m]) - knee) / span))
    return y


def leer(path):
    w = wave.open(path, 'rb')
    assert w.getnchannels() == 1
    fr, n, sw = w.getframerate(), w.getnframes(), w.getsampwidth()
    d = w.readframes(n); w.close()
    if sw == 1:
        x = (np.frombuffer(d, np.uint8).astype(np.float64) - 128.0) / 128.0
    else:
        x = np.frombuffer(d, '<i2').astype(np.float64) / 32768.0
    return fr, x


def main():
    for nombre, (target, knee, peak) in TABLA.items():
        fr, x = leer(os.path.join(ROOT, 'res', 'audio', nombre + '.wav'))
        idx = np.where(np.abs(x) > THRESH)[0]
        s = max(0, idx[0] - fr * PRE_MS // 1000)
        e = min(len(x), idx[-1] + 1 + fr * POST_MS // 1000)
        x = x[s:e]
        f = Fraction(OUT_RATE, fr)
        y = np.clip(resample_poly(x, f.numerator, f.denominator, window=('kaiser', 8.6)), -1.0, 1.0)
        voice = np.abs(y) > THRESH
        g = target / np.sqrt((y[voice] ** 2).mean())
        for _ in range(20):
            b = soft(y * g, knee, peak)
            r = np.sqrt((b[voice] ** 2).mean())
            if abs(r - target) < 0.002:
                break
            g *= target / r
        y = soft(y * g, knee, peak)
        nf = FADE_MS * OUT_RATE // 1000
        y[-nf:] *= np.linspace(1, 0, nf)
        pcm = np.round(y * 32767.0).astype('<i2')
        dst = os.path.join(ROOT, 'res', 'audio', '6650', nombre + '.wav')
        o = wave.open(dst, 'wb')
        o.setnchannels(1); o.setsampwidth(2); o.setframerate(OUT_RATE)
        o.writeframes(pcm.tobytes()); o.close()
        print('%-28s %.3fs  pico %.0f%%  rms(voz) %.1f%%  ganancia x%.2f  %d B'
              % (nombre, len(y) / OUT_RATE, 100 * np.abs(y).max(), 100 * np.sqrt((y[voice] ** 2).mean()), g, len(y)))


if __name__ == '__main__':
    main()
