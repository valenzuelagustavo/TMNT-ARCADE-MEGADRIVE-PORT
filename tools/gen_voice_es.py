#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gen_voice_es.py (04/12) -- voice over en ESPANOL para la ROM -DTMNT_LANG=1
===========================================================================
Fuentes (las que graba Gustavo, NO se tocan): res/audio/voice_over_es/*.wav
Salida: res/audio/6650/es/<mismo nombre>.wav  (mono 16 bit 6650 Hz, el rate de XGM2 con halfRate)

Mismo tratamiento que los otros voice over (ver res/audio.res, "dinne_turtle" y "i_owe_you_one"):
  1. puntas recortadas: 10 ms antes de la voz y 20 ms despues (voz = muestras > 2% del pico);
  2. a 6650 Hz con resample_poly (kaiser, pasa-bajos);
  3. ganancia hasta rms 27% (04/12: +~20% sobre el 22% del resto, a pedido) medido SOLO sobre la voz, con rodilla suave tanh desde el 75%
     hasta un pico de 99%;
  4. fade de 5 ms al final.

Que WAV reemplaza a cual en la ROM en espanol lo dice tools/gen_lang_res.py (LANG_ASSETS):
  cenare_tortuga.wav -> dinne_turtle_vo  ("Tonight I dine on turtle soup", 2-1, la tele)
  tedebouna.wav      -> i_owe_you_vo     ("I owe you one", April en la cutscene del beso)
  ayuda_april.wav    -> help_me_april_vo ("Help me!" de April: la tele del 2-1 y el arranque de la 2da parte del 1-1)
  recen_su_plegaria.wav -> say_your_p_sfx ("Say your prayers!" de Rocksteady al abrirse la capsula del 1-2)
  technodrome_vo.wav -> there_is_vo      ("There it is": globo de la cutscene antes del Technodrome; 16 bit 24 kHz, de ComfyUI)
  caida_hueco.wav    -> who_put_light_vo ("Duuuh, who put the light out": la tortuga al caer en un hueco de la cloaca; 16 bit 24 kHz, de ComfyUI)
  gracias_tortugas.wav -> thank_you_vo   ("Thank you, my turtles!" de Splinter, cutscene despues de la fabrica)
  ven_por_ella.wav   -> come_get_vo      ("Come and get her" de Rocksteady, cutscene despues de The Sewer; shell_brain_vo sigue en ingles)
  estas_muerto.wav   -> youre_dead_vo    (Bebop en la pelea del 2-1: "You're dead, shell-brain")
  cuida_tu_boca_baboso.wav -> shut_your_mouth_vo (Bebop en la pelea del 2-1: "Watch your mouth, slime ball")
  y_no_se_ponen.wav  -> any_prettier_vo  (la tortuga en la pelea con Bebop del 2-1: "They ain't getting any prettier!")
Agregar un VO nuevo: ponerlo en voice_over_es/, sumarlo a la lista de abajo, correr este script y
agregar su linea en LANG_ASSETS.

Uso (desde la raiz):  python tools/gen_voice_es.py
"""
import os
import wave
from fractions import Fraction

import numpy as np
from scipy.signal import resample_poly

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC_DIR = os.path.join(ROOT, 'res', 'audio', 'voice_over_es')
DST_DIR = os.path.join(ROOT, 'res', 'audio', '6650', 'es')
OUT_RATE = 6650
THRESH = 0.02
PRE_MS, POST_MS = 10, 20
TARGET_RMS = 0.27
KNEE, PEAK = 0.75, 0.99
FADE_MS = 5


def soft(x):
    y = x.copy()
    m = np.abs(y) > KNEE
    span = PEAK - KNEE
    y[m] = np.sign(y[m]) * (KNEE + span * np.tanh((np.abs(y[m]) - KNEE) / span))
    return y


def read(path):
    w = wave.open(path, 'rb')
    n, ch, sw, fr = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate()
    raw = w.readframes(n)
    w.close()
    if sw == 1:
        x = (np.frombuffer(raw, dtype=np.uint8).astype(np.float64) - 128.0) / 128.0
    elif sw == 2:
        x = np.frombuffer(raw, dtype='<i2').astype(np.float64) / 32768.0
    else:
        raise ValueError('ancho de muestra %d no soportado' % sw)
    if ch > 1:
        x = x.reshape(-1, ch).mean(axis=1)
    x = x - x.mean()                      # los WAV de 8 bit suelen traer un poco de continua
    return x, fr


def convert(name):
    x, fr = read(os.path.join(SRC_DIR, name))
    n0 = len(x)
    pk0 = np.abs(x).max()
    thr = THRESH * pk0                    # umbral relativo al pico (la fuente es baja)
    idx = np.where(np.abs(x) > thr)[0]
    s = max(0, idx[0] - fr * PRE_MS // 1000)
    e = min(len(x), idx[-1] + 1 + fr * POST_MS // 1000)
    x = x[s:e]
    f = Fraction(OUT_RATE, fr)
    y = resample_poly(x, f.numerator, f.denominator, window=('kaiser', 8.6))
    voice = np.abs(y) > thr
    g = TARGET_RMS / np.sqrt((y[voice] ** 2).mean())
    for _ in range(12):                   # la rodilla baja el rms: se corrige
        b = soft(np.clip(y * g, -1, 1))
        r = np.sqrt((b[voice] ** 2).mean())
        if abs(r - TARGET_RMS) < 0.002:
            break
        g *= TARGET_RMS / r
    y = soft(np.clip(y * g, -1, 1))
    nf = FADE_MS * OUT_RATE // 1000
    y[-nf:] *= np.linspace(1, 0, nf)
    os.makedirs(DST_DIR, exist_ok=True)
    o = wave.open(os.path.join(DST_DIR, name), 'wb')
    o.setnchannels(1); o.setsampwidth(2); o.setframerate(OUT_RATE)
    o.writeframes(np.round(y * 32767.0).astype('<i2').tobytes()); o.close()
    print('%-20s %5.3fs %5d Hz pico %4.1f%% -> %5.3fs 6650 Hz pico %4.1f%% rms(voz) %4.1f%%  x%.2f  %d B en ROM' % (
        name, n0 / fr, fr, 100 * pk0, len(y) / OUT_RATE, 100 * np.abs(y).max(),
        100 * np.sqrt((y[voice] ** 2).mean()), g, len(y)))


if __name__ == '__main__':
    for nm in ('cenare_tortuga.wav', 'tedebouna.wav', 'ayuda_april.wav', 'recen_su_plegaria.wav', 'ven_por_ella.wav', 'gracias_tortugas.wav', 'caida_hueco.wav', 'technodrome_vo.wav', 'estas_muerto.wav', 'cuida_tu_boca_baboso.wav', 'y_no_se_ponen.wav'):
        convert(nm)
