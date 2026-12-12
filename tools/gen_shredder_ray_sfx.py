# -*- coding: utf-8 -*-
# =============================================================================
# gen_shredder_ray_sfx.py (12/12) -- el rayo de Shredder: electric_shock MAS FUERTE
# =============================================================================
# electric_shock.wav (el chisporroteo electrico de Krang / techno_bolt / robot) sale con rms 7,6 % y pico 26 %: en el juego casi no
# se oye. Para el rayo de la mano de Shredder (shredder_boss.c) se usa el MISMO sonido con ganancia hasta rms 22 % (como los demas
# SFX), rodilla suave tanh desde el 75 % (pico <= 99 %). Sale a res/audio/6650/shredder_ray.wav (MONO 16 bit 6650 Hz, largo
# multiplo de 256 muestras). Uso (desde la raiz): python3 tools/gen_shredder_ray_sfx.py
# =============================================================================
import os, wave
import numpy as np

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res', 'audio', '6650', 'electric_shock.wav')
DST = os.path.join(ROOT, 'res', 'audio', '6650', 'shredder_ray.wav')
TARGET_RMS, KNEE, PEAK = 0.22, 0.75, 0.99


def soft(x):
    y = x.copy()
    m = np.abs(y) > KNEE
    span = PEAK - KNEE
    y[m] = np.sign(y[m]) * (KNEE + span * np.tanh((np.abs(y[m]) - KNEE) / span))
    return y


def main():
    w = wave.open(SRC, 'rb')
    assert w.getnchannels() == 1 and w.getsampwidth() == 2 and w.getframerate() == 6650
    x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(np.float64) / 32768.0
    w.close()
    x -= x.mean()
    g = TARGET_RMS / np.sqrt((x ** 2).mean())
    for _ in range(12):
        r = np.sqrt((soft(np.clip(x * g, -1, 1)) ** 2).mean())
        if abs(r - TARGET_RMS) < 0.002:
            break
        g *= TARGET_RMS / r
    y = soft(np.clip(x * g, -1, 1))
    total = (len(y) + 255) // 256 * 256
    y = np.concatenate([y, np.zeros(total - len(y))])
    o = wave.open(DST, 'wb')
    o.setnchannels(1); o.setsampwidth(2); o.setframerate(6650)
    o.writeframes(np.round(y * 32767.0).astype('<i2').tobytes())
    o.close()
    print('%s: %d muestras (%.2f s), ganancia x%.2f, pico %.0f%%, rms %.1f%%' % (
        os.path.relpath(DST, ROOT), total, total / 6650.0, g, np.abs(y).max() * 100, np.sqrt((y ** 2).mean()) * 100))


main()
