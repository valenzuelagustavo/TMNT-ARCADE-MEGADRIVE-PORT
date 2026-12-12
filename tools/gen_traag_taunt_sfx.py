# -*- coding: utf-8 -*-
# =============================================================================
# gen_traag_taunt_sfx.py (12/12) -- el sonido del gesto de Traag (6-1, traag.c TRAAG_TAUNT), sacado del port de PC
# =============================================================================
# Reemplaza el "clic-CLAC" sintetizado (gun_cock) por el sonido REAL del arcade: en el port de PC (tmnt-port-1.0.5,
# src/objects/rock_soldiers.c, rock_soldier_technodrome_taunt_start) el gesto de Traag manda el comando de sonido 0xA6.
# Fuente: res/audio/traag_taunt_arcade.wav = salida de tools/arcade_sfx/snd.c (./snd tmnt.zip assets 0xA6 4 x.wav), MONO 16 bit
# 55930 Hz, recortada a la parte activa. Aca: sin continua, puntas recortadas, resample a 6650 Hz, ganancia hasta rms 27 %
# (rodilla suave tanh desde 75 %), fade de salida de 5 ms y relleno a multiplo de 256 muestras (convencion de gen_tiger_sfx.py).
# Salida: res/audio/6650/traag_taunt.wav.   Uso (desde la raiz): python3 tools/gen_traag_taunt_sfx.py
# =============================================================================
import os, sys, wave
from fractions import Fraction
import numpy as np
from scipy.signal import resample_poly

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res', 'audio', 'traag_taunt_arcade.wav')
DST = os.path.join(ROOT, 'res', 'audio', '6650', 'traag_taunt.wav')
OUT_RATE = 6650
THRESH, PRE_MS, POST_MS = 0.02, 10, 20
TARGET_RMS, KNEE, PEAK, FADE_MS = 0.27, 0.75, 0.99, 5


def soft(x):
    y = x.copy()
    m = np.abs(y) > KNEE
    span = PEAK - KNEE
    y[m] = np.sign(y[m]) * (KNEE + span * np.tanh((np.abs(y[m]) - KNEE) / span))
    return y


def main():
    src = sys.argv[1] if len(sys.argv) > 1 else SRC
    w = wave.open(src, 'rb')
    n, ch, fr = w.getnframes(), w.getnchannels(), w.getframerate()
    x = np.frombuffer(w.readframes(n), dtype='<i2').astype(np.float64) / 32768.0
    w.close()
    if ch > 1:
        x = x.reshape(-1, ch).mean(axis=1)
    x -= x.mean()
    thr = THRESH * np.abs(x).max()
    idx = np.where(np.abs(x) > thr)[0]
    s = max(0, idx[0] - fr * PRE_MS // 1000)
    e = min(len(x), idx[-1] + 1 + fr * POST_MS // 1000)
    f = Fraction(OUT_RATE, fr)
    y = resample_poly(x[s:e], f.numerator, f.denominator, window=('kaiser', 8.6))
    on = np.abs(y) > thr
    g = TARGET_RMS / np.sqrt((y[on] ** 2).mean())
    for _ in range(12):
        r = np.sqrt((soft(np.clip(y * g, -1, 1))[on] ** 2).mean())
        if abs(r - TARGET_RMS) < 0.002:
            break
        g *= TARGET_RMS / r
    y = soft(np.clip(y * g, -1, 1))
    nf = FADE_MS * OUT_RATE // 1000
    y[-nf:] *= np.linspace(1, 0, nf)
    total = (len(y) + 255) // 256 * 256
    y = np.concatenate([y, np.zeros(total - len(y))])
    os.makedirs(os.path.dirname(DST), exist_ok=True)
    o = wave.open(DST, 'wb')
    o.setnchannels(1); o.setsampwidth(2); o.setframerate(OUT_RATE)
    o.writeframes(np.round(y * 32767.0).astype('<i2').tobytes())
    o.close()
    print('%s: %d muestras (%.2f s), %d B, pico %.0f%%, rms %.1f%%' % (
        os.path.relpath(DST, ROOT), total, total / OUT_RATE, total * 2, np.abs(y).max() * 100, np.sqrt((y[on[:len(y)] if len(on) >= len(y) else slice(None)] ** 2).mean()) * 100))


main()
