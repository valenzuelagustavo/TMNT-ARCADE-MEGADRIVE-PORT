# -*- coding: utf-8 -*-
# =============================================================================
# gen_tiger_sfx.py (11/12) -- el rugido del tigre del dojo (SFX de Gustavo) a la convencion de la casa
# =============================================================================
# Fuente (NO se toca): res/audio/voice_over_es/tiger.wav (MONO 8 bit 8000 Hz, 0,77 s, pico 53%, rms 17%).
# Mismos pasos que tools/gen_voice_es.py: sin continua, puntas recortadas (10 ms antes / 20 ms despues, umbral 2% del pico),
# resample a 6650 Hz (kaiser), ganancia hasta rms 27% con rodilla suave tanh desde el 75% (pico <= 99%), fade de salida de 5 ms.
# Sale a res/audio/6650/tiger.wav (16 bit mono); el largo se completa con silencio a multiplo de 256 muestras
# (rescomp redondea cada WAV de XGM2 a 256 bytes: no se desperdicia relleno). Lo toca src/dojo_tiger.c (salto, embestida y muerte).
# Uso (desde la raiz): python3 tools/gen_tiger_sfx.py
# =============================================================================
import os, sys, wave
from fractions import Fraction
import numpy as np
from scipy.signal import resample_poly

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res', 'audio', 'voice_over_es', 'tiger.wav')
DST = os.path.join(ROOT, 'res', 'audio', '6650', 'tiger.wav')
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
    n, ch, sw, fr = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate()
    raw = w.readframes(n); w.close()
    x = ((np.frombuffer(raw, dtype=np.uint8).astype(np.float64) - 128.0) / 128.0) if sw == 1 \
        else np.frombuffer(raw, dtype='<i2').astype(np.float64) / 32768.0
    if ch > 1:
        x = x.reshape(-1, ch).mean(axis=1)
    x -= x.mean()
    pk0 = np.abs(x).max()
    thr = THRESH * pk0
    idx = np.where(np.abs(x) > thr)[0]
    s = max(0, idx[0] - fr * PRE_MS // 1000)
    e = min(len(x), idx[-1] + 1 + fr * POST_MS // 1000)
    f = Fraction(OUT_RATE, fr)
    y = resample_poly(x[s:e], f.numerator, f.denominator, window=('kaiser', 8.6))
    voice = np.abs(y) > thr
    g = TARGET_RMS / np.sqrt((y[voice] ** 2).mean())
    for _ in range(12):
        r = np.sqrt((soft(np.clip(y * g, -1, 1))[voice] ** 2).mean())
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
    o.writeframes(np.round(y * 32767.0).astype('<i2').tobytes()); o.close()
    rms = np.sqrt((y[np.abs(y) > thr] ** 2).mean())
    print('tiger.wav: %.3f s %d Hz pico %.1f%% -> %.3f s 6650 Hz pico %.1f%% rms %.1f%%  x%.2f  %d B en ROM' % (
        n / fr, fr, 100 * pk0, total / OUT_RATE, 100 * np.abs(y).max(), 100 * rms, g, total))

if __name__ == '__main__':
    main()
