#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_title_pcm.py (18/11) -- la intro cantada del arcade (res/music/title.wav)
pasada a PCM apto para el XGM2 de la Mega Drive.
==========================================================================
Entrada : res/music/title.wav (mono 16 bit 20000 Hz, ~13,1 s; el audio real
          dura ~11,9 s y el resto es silencio; viene con picos al 100%).
Salidas : res/audio/intro_title_pcm.wav   16 bit mono a RATE Hz con los
              valores YA cuantizados a 8 bit (multiplos de 256), asi rescomp
              (que lo baja a 8 bit signed) no agrega mas ruido ni lo re-muestrea.
          res/audio/intro_title_preview.wav   8 bit unsigned a RATE Hz: es
              exactamente lo que va a sonar en la consola (para oirlo en la PC).
Proceso : recorta la cola de silencio (fade de 0,15 s al final) -> pasa-bajos y
          resample a RATE con kaiser -> normaliza a 0,92 de pico (deja margen
          para el repique del filtro) -> cuantiza a 8 bit con dither TPDF y
          ruido empujado a agudos (error feedback de 1er orden, se oye menos).
RATE    : 13300 (el rate por defecto de XGM2, ancho de banda ~6,6 kHz) o
          6650 (la mitad de ROM pero ~3,3 kHz: la voz queda muy apagada).
Uso     : python3 tools/gen_title_pcm.py [13300|6650]
"""
import os
import sys
import wave
from fractions import Fraction

import numpy as np
from scipy.signal import resample_poly

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res', 'music', 'title.wav')
# (29/11) res/music/title.wav (el original 20 kHz) ya no esta en el proyecto: si falta se parte del PCM de 13300 Hz que se
# genero el 18/11 (respaldo en res/audio/originales_pre6650/). Se re-muestrea y re-cuantiza: un poco mas de ruido que desde el original.
if not os.path.exists(SRC):
    SRC = os.path.join(ROOT, 'res', 'audio', 'originales_pre6650', 'intro_title_pcm_13300.wav')
OUT = os.path.join(ROOT, 'res', 'audio', 'intro_title_pcm.wav')
PREV = os.path.join(ROOT, 'res', 'audio', 'intro_title_preview.wav')


def main():
    rate = int(sys.argv[1]) if len(sys.argv) > 1 else 13300
    w = wave.open(SRC, 'rb')
    sr, ch, sw = w.getframerate(), w.getnchannels(), w.getsampwidth()
    assert sw == 2, '16 bit esperado'
    x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(np.float64) / 32768.0
    w.close()
    if ch > 1:
        x = x.reshape(-1, ch).mean(axis=1)

    # recorte de la cola: ultimo instante con senal > -38 dB, + 0,15 s de fade
    thr = 10 ** (-38 / 20)
    last = int(np.nonzero(np.abs(x) > thr)[0][-1])
    n = min(len(x), last + int(0.05 * sr))
    x = x[:n]
    f = int(0.15 * sr)
    x[-f:] *= np.linspace(1, 0, f)

    fr = Fraction(rate, sr)
    y = resample_poly(x, fr.numerator, fr.denominator, window=('kaiser', 8.6))
    y *= 0.92 / max(1e-9, np.abs(y).max())

    # cuantizacion a 8 bit con dither TPDF + error feedback de 1er orden
    rng = np.random.default_rng(1)
    d = (rng.random(len(y)) - rng.random(len(y))) / 128.0     # +-1 LSB(8 bit) TPDF
    q = np.empty(len(y), np.int16)
    err = 0.0
    for i in range(len(y)):
        v = y[i] * 127.0 + d[i] * 127.0 - err * 0.7
        qi = int(round(v))
        qi = max(-128, min(127, qi))
        err = qi - (y[i] * 127.0)
        q[i] = qi
    # largo multiple de 256 (como lo deja rescomp)
    pad = (-len(q)) % 256
    q = np.concatenate([q, np.zeros(pad, np.int16)])

    for path, data, width in ((OUT, (q.astype('<i2') << 8), 2),
                              (PREV, (q + 128).astype(np.uint8), 1)):
        o = wave.open(path, 'wb')
        o.setnchannels(1); o.setsampwidth(width); o.setframerate(rate)
        o.writeframes(data.tobytes()); o.close()
    print('rate %d Hz, %d muestras = %.2f s, %d bytes en ROM, pico %d/127'
          % (rate, len(q), len(q) / rate, len(q), np.abs(q).max()))


if __name__ == '__main__':
    main()
