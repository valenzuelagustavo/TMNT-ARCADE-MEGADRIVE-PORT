# -*- coding: utf-8 -*-
"""
gen_motorcycle_sfx.py (30/11) -- motor de las MOTOS de la autopista (5-1), sintetico.
Reporte de testers (0.7.0): "Street Level Motorcycles need to have a sound effect". Las motos no tenian ningun sonido
(el auto si: car_highway). No hay una muestra del arcade, asi que esto es un EFECTO PROVISORIO sintetizado: un motor de
un cilindro (tren de pulsos con armonicos, ligera irregularidad de cada explosion y un poco de escape) que sube de
vuelta (rev) mientras pasa y se aleja, con la amplitud subiendo y bajando como un pasaje de izquierda a derecha.
Sale a 6650 Hz (XGM2 con halfRate), 16 bit mono, rms ~27 % (un poco mas que car_highway, 24 %) y pico <= 80 %.
Para cambiarlo por una muestra real basta reemplazar res/audio/6650/gen/motorcycle.wav (mismo nombre, 6650 Hz).
    python3 tools/gen_motorcycle_sfx.py
"""
import os, wave
import numpy as np
from scipy.signal import butter, lfilter

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
OUT = os.path.join(ROOT, 'res', 'audio', '6650', 'gen', 'motorcycle.wav')
SR = 6650
DUR = 1.45
TARGET_RMS = 0.27
PEAK = 0.80

rng = np.random.default_rng(1989)
n = int(SR * DUR)
t = np.arange(n) / SR

# frecuencia de las explosiones (Hz): sube de vuelta y se aleja (leve caida al final)
f = 62 + 70 * np.clip(t / 0.75, 0, 1) ** 0.8 - 14 * np.clip((t - 0.9) / 0.55, 0, 1)
f *= 1 + 0.025 * np.sin(2 * np.pi * 7.3 * t)            # vibracion del motor
ph = np.cumsum(f) / SR                                  # fase en ciclos

# cada ciclo es un pulso: onda con armonicos decrecientes, con amplitud irregular por ciclo
cyc = np.floor(ph).astype(int)
irr = 0.78 + 0.22 * rng.random(cyc.max() + 2)
x = np.zeros(n)
for h in range(1, 28):
    x += np.sin(2 * np.pi * h * ph + 0.4 * h) / (h ** 0.85)
x *= irr[cyc]
# el golpe seco de cada explosion (pulso corto al inicio del ciclo)
frac = ph - np.floor(ph)
x += 1.6 * np.exp(-frac * 9.0) * irr[cyc]

# escape: ruido pasa-banda que acompana
b, a = butter(2, [250 / (SR / 2), 1800 / (SR / 2)], btype='band')
x += 0.35 * lfilter(b, a, rng.standard_normal(n))

# pasaje: la amplitud sube, pasa y se va (asimetrico: llega mas rapido de lo que se aleja)
env = np.minimum(1.0, t / 0.55) ** 1.4 * np.exp(-np.clip(t - 0.62, 0, None) * 1.9)
env = np.maximum(env, 0) + 0.05
env[: int(0.01 * SR)] *= np.linspace(0, 1, int(0.01 * SR))
x *= env
nf = int(0.04 * SR)
x[-nf:] *= np.linspace(1, 0, nf)

# nivel: rms medido sobre lo que suena, rodilla suave para el pico
voice = np.abs(x) > 0.02 * np.abs(x).max()
x *= TARGET_RMS / np.sqrt((x[voice] ** 2).mean())
x = np.sign(x) * np.where(np.abs(x) > 0.6, 0.6 + (PEAK - 0.6) * np.tanh((np.abs(x) - 0.6) / (PEAK - 0.6)), np.abs(x))
x *= TARGET_RMS / np.sqrt((x[voice] ** 2).mean())
x = np.clip(x, -PEAK, PEAK)

os.makedirs(os.path.dirname(OUT), exist_ok=True)
w = wave.open(OUT, 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR)
w.writeframes(np.round(x * 32767).astype('<i2').tobytes()); w.close()
print('motorcycle.wav %.2f s  pico %.0f%%  rms(voz) %.1f%%  %d B en ROM' % (DUR, 100 * np.abs(x).max(), 100 * np.sqrt((x[voice] ** 2).mean()), n))
