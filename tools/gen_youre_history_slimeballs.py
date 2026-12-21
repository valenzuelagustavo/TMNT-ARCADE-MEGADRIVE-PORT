#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_youre_history_slimeballs.py (15/12) -- deja youre_history_slimeballs.wav como los demas voice over (6650 Hz)
=====================================================================================
Original: res/audio/youre_history_slimeballs.wav (Slash, MONO float32 24000 Hz, 2,24 s, pico 106% (recortado en el original)). Mismo
tratamiento que there_is / hang_on_guys / baxter_insult (ver res/audio.res):
  1. puntas recortadas: 10 ms antes de la voz y 20 ms despues (voz = muestras > 2% de pico);
  2. a 6650 Hz con resample_poly (kaiser, pasa-bajos) -- el rate de XGM2 con halfRate;
  3. ganancia hasta rms ~21% medido SOLO sobre la voz (sin los silencios), con la rodilla suave
     tanh desde el 60% hasta un pico de 78%;
  4. fade de 15 ms al final y 16 bit mono en res/audio/6650/youre_history_slimeballs.wav.
  5. largo a multiplo de 256 muestras (XGM2 / rescomp rellenan hasta ahi): si sobran pocas (<= 64, ~10 ms) se
     cortan en el fade, si no se deja tal cual.
El original no se toca.

Uso (desde la raiz):  python tools/gen_youre_history_slimeballs.py
"""
import os
import wave
from fractions import Fraction

import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res', 'audio', 'youre_history_slimeballs.wav')
DST = os.path.join(ROOT, 'res', 'audio', '6650', 'youre_history_slimeballs.wav')
OUT_RATE = 6650
THRESH = 0.02          # umbral de "hay voz"
PRE_MS, POST_MS = 10, 20
TARGET_RMS = 0.21
KNEE, PEAK = 0.60, 0.78
FADE_MS = 15
MAX_CUT = 64           # muestras que se pueden cortar para quedar en multiplo de 256


def soft(x):
    y = x.copy()
    m = np.abs(y) > KNEE
    span = PEAK - KNEE
    y[m] = np.sign(y[m]) * (KNEE + span * np.tanh((np.abs(y[m]) - KNEE) / span))
    return y


def main():
    import warnings
    with warnings.catch_warnings():
        warnings.simplefilter('ignore')
        fr, x = wavfile.read(SRC)
    if x.dtype == np.int16:
        x = x / 32768.0
    elif x.dtype == np.uint8:
        x = (x.astype(np.float64) - 128.0) / 128.0
    x = np.asarray(x, dtype=np.float64)
    assert x.ndim == 1, 'se espera MONO'
    n = len(x)
    x = x - x.mean()                          # sin corriente continua
    idx = np.where(np.abs(x) > THRESH)[0]
    s = max(0, idx[0] - fr * PRE_MS // 1000)
    e = min(len(x), idx[-1] + 1 + fr * POST_MS // 1000)
    x = x[s:e]
    f = Fraction(OUT_RATE, fr)
    y = resample_poly(x, f.numerator, f.denominator, window=('kaiser', 8.6))
    y = np.clip(y, -1.0, 1.0)
    extra = len(y) % 256
    if 0 < extra <= MAX_CUT:
        y = y[:len(y) - extra]
    voice = np.abs(y) > THRESH
    rms = np.sqrt((y[voice] ** 2).mean())
    g = TARGET_RMS / rms
    for _ in range(10):                      # la rodilla baja el rms: se corrige
        b = soft(y * g)
        r = np.sqrt((b[voice] ** 2).mean())
        if abs(r - TARGET_RMS) < 0.002:
            break
        g *= TARGET_RMS / r
    y = soft(y * g)
    nf = FADE_MS * OUT_RATE // 1000
    y[-nf:] *= np.linspace(1, 0, nf)
    pcm = np.round(y * 32767.0).astype('<i2')
    os.makedirs(os.path.dirname(DST), exist_ok=True)
    o = wave.open(DST, 'wb')
    o.setnchannels(1); o.setsampwidth(2); o.setframerate(OUT_RATE)
    o.writeframes(pcm.tobytes()); o.close()
    print('original: %.3fs pico %.0f%%  rms(voz) %.1f%%' % (n / fr, 100 * np.abs(x).max(), 100 * rms))
    print('salida  : %.3fs pico %.0f%%  rms(voz) %.1f%%  ganancia x%.2f  %d muestras (%d B en ROM de 8 bit)'
          % (len(y) / OUT_RATE, 100 * np.abs(y).max(), 100 * np.sqrt((y[voice] ** 2).mean()), g, len(y), (len(y) + 255) // 256 * 256))


if __name__ == '__main__':
    main()
