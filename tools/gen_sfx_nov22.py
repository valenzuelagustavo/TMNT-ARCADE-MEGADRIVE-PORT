# -*- coding: utf-8 -*-
# (22/11) Tanda de SFX nuevos de Gustavo -> convencion de la casa (XGM2 6650 Hz):
#   refill_life.wav              -> la barrita de vida que se rellena en los titulos de nivel
#   hydrant_water.wav            -> el chorro de agua del hidrante roto
#   foot_soldier_explode_v2.wav  -> explosion de los foot soldiers (reemplaza a foot_soldier_explode)
#   mouser_landing.wav (27/11)   -> el Mouser que sale de un hueco del sewer toca el piso (baxter.c, RAT_FALL)
#   little_mouse.wav (27/11)     -> chillido de las ratitas decorativas del sewer (level3_1.c, swRatsUpdate)
#   flame_thrower.wav (27/11)    -> el chorro del lanzallamas de Granitor, se repite durante la rafaga (granitor.c, GRAN_FIRE)
#   boss_hit_v2.wav (27/11)      -> golpe a los jefes (reemplaza a boss_hit en Rocksteady, Bebop, Tora, Shogun, Granitor, Traag, Krang y Shredder)
#   wall_crack.wav (27/11)       -> la pared de la cloaca se raja antes de salir los Mouser (level3_1.c, swHoleStart); SINTETICO provisorio, ver tools/gen_wall_crack.py
# Llegaron MONO 16-bit 13300 Hz y BAJOS (pico 12% / 37% / 23%). Pasos: puntas recortadas (umbral GATE del pico, 10 ms
# antes / 20 ms despues), fade de salida de 5 ms, normalizado a pico 96,9% (como baxter_hit), pasa-bajos + resample a
# 6650 Hz (kaiser, igual que tools/gen_wav_6650.py), 16 bit mono. Los originales quedan en res/audio/<nombre>.wav.
# Uso (desde la raiz): python3 tools/gen_sfx_nov22.py
import os, wave
import numpy as np
from fractions import Fraction
from scipy.signal import resample_poly

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
SRC = os.path.join(ROOT, 'res', 'audio')
DST = os.path.join(SRC, '6650')
OUT_RATE = 6650
PEAK = 0.969
GATE = 0.03
PRE_MS, POST_MS, FADE_MS = 10, 20, 5
# (27/11) flame_thrower llega con mucho cuerpo (ruido: pico 12% pero rms 3,5%) y suena 3 veces seguidas sobre la
# musica: con pico 96,9% quedaria rms ~28%. Se normaliza a pico 60% (rms 20,9%, el nivel de los VO y de la explosion).
PEAK_OF = {'flame_thrower': 0.60}
NAMES = ['refill_life', 'hydrant_water', 'foot_soldier_explode_v2', 'little_mouse', 'mouser_landing', 'wall_crack', 'flame_thrower', 'boss_hit_v2']


def main():
    for n in NAMES:
        w = wave.open(os.path.join(SRC, n + '.wav'), 'rb')
        assert w.getsampwidth() == 2 and w.getnchannels() == 1
        fr, nf = w.getframerate(), w.getnframes()
        x = np.frombuffer(w.readframes(nf), dtype='<i2').astype(np.float64) / 32768.0
        w.close()
        pk0 = np.abs(x).max()
        idx = np.nonzero(np.abs(x) >= GATE * pk0)[0]
        a = max(0, idx[0] - int(fr * PRE_MS / 1000))
        b = min(len(x), idx[-1] + 1 + int(fr * POST_MS / 1000))
        x = x[a:b]
        f = int(fr * FADE_MS / 1000)
        x[-f:] *= np.linspace(1.0, 0.0, f)
        fq = Fraction(OUT_RATE, fr)
        y = resample_poly(x, fq.numerator, fq.denominator, window=('kaiser', 8.6))
        y *= PEAK_OF.get(n, PEAK) / np.abs(y).max()
        pcm = np.round(y * 32767.0).astype('<i2')
        os.makedirs(DST, exist_ok=True)
        o = wave.open(os.path.join(DST, n + '.wav'), 'wb')
        o.setnchannels(1); o.setsampwidth(2); o.setframerate(OUT_RATE)
        o.writeframes(pcm.tobytes()); o.close()
        rms = float(np.sqrt((y ** 2).mean()))
        print('%-26s %.3fs -> %.3fs  pico %.1f%% -> %.1f%%  rms %.1f%%  %d bytes' %
              (n, nf / fr, len(y) / OUT_RATE, pk0 * 100, PEAK_OF.get(n, PEAK) * 100, rms * 100, len(pcm) * 2))


if __name__ == '__main__':
    main()
