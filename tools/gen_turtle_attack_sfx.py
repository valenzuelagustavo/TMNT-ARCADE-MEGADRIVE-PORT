#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_turtle_attack_sfx.py (14/12) -- el sonido del golpe de CADA tortuga, el del arcade (sacado del port de PC)
=====================================================================================
En el port de PC (tmnt-port-1.0.5, src/objects/turtles.c, turtle_set_attack / el combo) el golpe manda el comando de sonido
turtle_attack_sounds_by_move[ataque] (tabla de la ROM en 01D526; ataque = movimiento + turtle_attack_firsts[tortuga]):
    Leonardo     0x27 (movimientos 0, 1, 5..10)  y  0x2F (2, 3, 4, 11)      -> leo1 / leo3
    Michelangelo 0x3B                                                          -> mike
    Donatello    0xA1                                                          -> don
    Raphael      0xA0                                                          -> raph
Se renderizaron con tools/arcade_sfx/snd.c (la placa de sonido emulada del port) a 55930 Hz y se recortaron a la parte activa en
res/audio/arcade_attack_{leo1,leo3,mike,don,raph}.wav. Aca quedan en la convencion de los SFX del arcade (gen_traag_taunt_sfx.py):
sin continua, puntas recortadas (10 ms / 20 ms), 6650 Hz, ganancia hasta rms 27 % (rodilla suave tanh desde 75 %, pico 97 %), fade de
salida de 5 ms y relleno a multiplo de 256 muestras. Salida: res/audio/6650/attack_{leo1,leo3,mike,don,raph}.wav
Uso (desde la raiz): python3 tools/gen_turtle_attack_sfx.py
"""
import os, wave
from fractions import Fraction
import numpy as np
from scipy.signal import resample_poly

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
NAMES = ('leo1', 'leo3', 'mike', 'don', 'raph')
OUT_RATE = 6650
THRESH, PRE_MS, POST_MS = 0.02, 10, 20
TARGET_RMS, KNEE, PEAK, FADE_MS = 0.27, 0.75, 0.97, 5


def soft(x):
    y = x.copy()
    m = np.abs(y) > KNEE
    span = PEAK - KNEE
    y[m] = np.sign(y[m]) * (KNEE + span * np.tanh((np.abs(y[m]) - KNEE) / span))
    return y


def conv(name):
    src = os.path.join(ROOT, 'res', 'audio', 'arcade_attack_%s.wav' % name)
    dst = os.path.join(ROOT, 'res', 'audio', '6650', 'attack_%s.wav' % name)
    w = wave.open(src, 'rb')
    n, fr = w.getnframes(), w.getframerate()
    assert w.getnchannels() == 1 and w.getsampwidth() == 2
    x = np.frombuffer(w.readframes(n), dtype='<i2').astype(np.float64) / 32768.0
    w.close()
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
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    o = wave.open(dst, 'wb')
    o.setnchannels(1); o.setsampwidth(2); o.setframerate(OUT_RATE)
    o.writeframes(np.round(y * 32767.0).astype('<i2').tobytes()); o.close()
    print('%-5s %.3fs -> %.3fs  ganancia x%.1f  pico %.0f%%  %d B en ROM' % (name, n / fr, total / OUT_RATE, g, 100 * np.abs(y).max(), total))
    return total


if __name__ == '__main__':
    tot = sum(conv(n) for n in NAMES)
    print('total', tot, 'B')
