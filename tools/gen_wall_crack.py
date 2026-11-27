# -*- coding: utf-8 -*-
# (27/11) SFX PROVISORIO sintetizado: la pared de la cloaca se raja antes de que salgan los Mouser
# (level3_1.c, swHoleStart): 3 "tic" secos, el ultimo mas fuerte y con un poco de escombro.
# Los tics caen cada ~0.1 s = lo que dura cada paso de la rajadura (SW_CRACK_T = 6 cuadros) y el
# sonido entero dura lo que la rajadura (18 cuadros). Cuando Gustavo consiga el SFX real se
# reemplaza res/audio/wall_crack.wav y se vuelve a correr tools/gen_sfx_nov22.py.
# Sale MONO 16 bit 13300 Hz, como llegan los otros; despues lo pasa a 6650 gen_sfx_nov22.py.
# Uso (desde la raiz): python3 tools/gen_wall_crack.py
import os, wave
import numpy as np
from scipy.signal import butter, sosfilt

RATE = 13300
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
rng = np.random.default_rng(2711)


def tick(dur, f0, noise_ms, body_ms, amp):
    n = int(RATE * dur)
    t = np.arange(n) / RATE
    # chasquido: ruido filtrado (pasa-banda) con caida muy rapida
    nz = rng.standard_normal(n)
    sos = butter(2, [900, 3200], btype='band', fs=RATE, output='sos')
    nz = sosfilt(sos, nz) * np.exp(-t / (noise_ms / 1000.0))
    # cuerpo: seno corto que cae de tono (el "toc" de la piedra)
    ph = 2 * np.pi * np.cumsum(f0 * (1.0 - 0.35 * np.minimum(t / 0.03, 1.0))) / RATE
    body = np.sin(ph) * np.exp(-t / (body_ms / 1000.0))
    y = 0.8 * nz / np.abs(nz).max() + 0.55 * body
    y[:int(RATE * 0.0006)] *= np.linspace(0, 1, int(RATE * 0.0006))   # sin click de DC
    return amp * y


def rubble(dur, amp):
    n = int(RATE * dur)
    t = np.arange(n) / RATE
    nz = rng.standard_normal(n)
    sos = butter(2, [1200, 3000], btype='band', fs=RATE, output='sos')
    nz = sosfilt(sos, nz)
    env = np.zeros(n)
    for k in range(5):                               # piedritas que caen
        c = int(n * (0.08 + 0.16 * k + 0.05 * rng.random()))
        m = min(n - c, int(RATE * 0.006))
        env[c:c + m] += (0.5 ** k) * np.exp(-np.arange(m) / (RATE * 0.002))
    return amp * nz / np.abs(nz).max() * env


def main():
    total = 0.40
    out = np.zeros(int(RATE * total))
    # (inicio s, tono Hz, ruido ms, cuerpo ms, fuerza)
    for st, f0, nm, bm, a in [(0.000, 820, 5, 14, 0.75),
                              (0.095, 700, 5, 16, 0.85),
                              (0.195, 560, 7, 26, 1.00)]:
        y = tick(0.12, f0, nm, bm, a)
        i = int(RATE * st)
        out[i:i + len(y)] += y
    r = rubble(0.15, 0.30)
    i = int(RATE * 0.215)
    out[i:i + len(r)] += r
    out *= 0.5 / np.abs(out).max()                   # pico 50% (los demas llegan bajos; la tanda lo normaliza)
    pcm = np.round(out * 32767.0).astype('<i2')
    p = os.path.join(ROOT, 'res', 'audio', 'wall_crack.wav')
    w = wave.open(p, 'wb')
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
    w.writeframes(pcm.tobytes()); w.close()
    print('wall_crack.wav %.3f s %d Hz' % (len(pcm) / RATE, RATE))


if __name__ == '__main__':
    main()
