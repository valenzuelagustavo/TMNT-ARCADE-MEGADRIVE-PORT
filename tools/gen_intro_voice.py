#!/usr/bin/env python3
# ============================================================================
# gen_intro_voice.py -- Prepara la voz cantada de la intro (12/10; 18/11: samples nuevos)
# ============================================================================
# ENTRADA  res/music/teenage_mutant_ninja_turtles.wav, heroes_in_a_half_shell.wav,
#          turtle_power.wav   (los samples de Gustavo, 11025 Hz 8 bit; no se tocan)
# SALIDA   res/audio/intro_voice/{tmnt,heroes,power}.wav   (los que declara audio.res)
#          8 bit sin signo, mono, a RATE Hz (13300 = el rate por defecto de XGM2, asi
#          rescomp no re-muestrea).
#
# Dos arreglos:
#   1. VOLUMEN: los WAV vienen bajos (picos de 59-83 sobre 128 en 8 bits): encima de la
#      musica no se escuchan bien. Se normalizan a PEAK.
#   2. TEMPO: el tema del arcade va mas lento que nuestro vgm. Medido en el video de la
#      intro del arcade (gameplayARCADE/videoplayback.mp4): compas de 2,595 s contra
#      2,133 s del vgm. Las voces se COMPRIMEN en el tiempo a 2,133/2,595 SIN cambiar el
#      tono (WSOLA: se pegan pedacitos de 30 ms solapados, buscando el empalme que mejor
#      calza), asi las silabas caen sobre las notas del vgm. Cambiar la velocidad
#      resampleando subiria el tono ~3,4 semitonos y desafinaria con el tema.
#      Con STRETCH = 1 (argumento "notempo") no se toca el tempo.
#
# Correr desde la raiz:  python3 tools/gen_intro_voice.py [6650|13300] [notempo]
# (6650 = la mitad de ROM, pero hay que reproducirlas con halfRate = TRUE)
# ============================================================================
import os, sys, wave
from fractions import Fraction
import numpy as np
from scipy.signal import resample_poly

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC  = os.path.join(ROOT, "res", "music")
DST  = os.path.join(ROOT, "res", "audio", "intro_voice")

FILES = (("teenage_mutant_ninja_turtles.wav", "tmnt.wav"),
         ("heroes_in_a_half_shell.wav",       "heroes.wav"),
         ("turtle_power.wav",                 "power.wav"))

RATE    = 13300
STRETCH = 2.133 / 2.595         # duracion nueva / vieja
PEAK    = 118                   # pico de salida (8 bits sin signo, +-127)


def read(path):
    w = wave.open(path)
    n, sr, sw, ch = w.getnframes(), w.getframerate(), w.getsampwidth(), w.getnchannels()
    raw = w.readframes(n)
    a = (np.frombuffer(raw, np.uint8).astype(np.float64) - 128.0) if sw == 1 \
        else np.frombuffer(raw, np.int16).astype(np.float64) / 256.0
    if ch > 1:
        a = a.reshape(-1, ch).mean(1)
    a = a - a.mean()
    if sr != RATE:                                   # resample con filtro (kaiser)
        fr = Fraction(RATE, sr)
        a = resample_poly(a, fr.numerator, fr.denominator, window=('kaiser', 8.6))
    return a


def wsola(x, alpha):
    WIN = int(0.030 * RATE)         # 30 ms
    HOP_OUT = WIN // 2
    TOL = int(0.010 * RATE)         # +-10 ms de busqueda del empalme
    hop_in = HOP_OUT / alpha
    win = np.hanning(WIN)
    n_out = int(len(x) * alpha) + WIN
    y = np.zeros(n_out); norm = np.zeros(n_out)
    xp = np.concatenate([np.zeros(TOL), x, np.zeros(WIN + TOL + int(hop_in) + 2)])
    prev = None
    k = 0
    while True:
        out_pos = k * HOP_OUT
        in_pos = int(round(k * hop_in))
        if in_pos >= len(x) or out_pos + WIN > n_out:
            break
        base = in_pos + TOL
        if prev is None:
            best = base
        else:
            # empalme: el segmento que mejor continua al anterior
            target = xp[prev + HOP_OUT: prev + HOP_OUT + WIN]
            best, bestv = base, -1e18
            for d in range(-TOL, TOL + 1, 4):
                s = xp[base + d: base + d + WIN]
                v = float(np.dot(s, target))
                if v > bestv:
                    bestv, best = v, base + d
        y[out_pos:out_pos + WIN] += xp[best:best + WIN] * win
        norm[out_pos:out_pos + WIN] += win
        prev = best
        k += 1
    norm[norm < 1e-6] = 1.0
    return (y / norm)[:int(len(x) * alpha)]


def main():
    global RATE
    stretch = STRETCH
    for a in sys.argv[1:]:
        if a == "notempo": stretch = 1.0
        elif a.isdigit():  RATE = int(a)
    os.makedirs(DST, exist_ok=True)
    total = 0
    for src, dst in FILES:
        x = read(os.path.join(SRC, src))
        y = wsola(x, stretch) if stretch != 1.0 else x
        y = y * (PEAK / max(1e-6, np.abs(y).max()))
        # largo multiple de 256 (como lo deja rescomp), con silencio al final
        pad = (-len(y)) % 256
        y = np.concatenate([y, np.zeros(pad)])
        out = np.clip(np.round(y) + 128, 0, 255).astype(np.uint8)
        w = wave.open(os.path.join(DST, dst), "wb")
        w.setnchannels(1); w.setsampwidth(1); w.setframerate(RATE)
        w.writeframes(out.tobytes()); w.close()
        total += len(out)
        print("%-34s -> %-10s %.2f s, %d bytes" % (src, dst, len(out) / RATE, len(out)))
    print("rate %d Hz, total %d bytes en ROM" % (RATE, total))


if __name__ == "__main__":
    main()
