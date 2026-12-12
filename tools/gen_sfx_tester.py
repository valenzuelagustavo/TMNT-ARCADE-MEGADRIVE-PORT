# -*- coding: utf-8 -*-
# =============================================================================
# gen_sfx_tester.py (11/12) -- SFX PROVISORIOS sintetizados (reporte de testers: "missing SFX")
# =============================================================================
# Tres efectos que el juego no tenia y de los que no hay muestra del arcade a mano. Salen directo en el formato de la
# casa (MONO, 16 bit, 6650 Hz, largo multiplo de 256 muestras porque rescomp redondea cada WAV de XGM2 a 256 bytes) en
# res/audio/6650/. Cuando haya muestras reales se reemplazan los .wav con el mismo nombre y listo.
#   missile_launch.wav  0,50 s  el misil que sale de la nariz de un snowman (3-1, frosty.c): golpe de ignicion + siseo
#                               de cohete que sube de tono
#   slash_swing.wav     0,19 s  el tajo de la lanza de Shogun (dojo, shogun.c): "fiuuu" de aire que baja de tono
#   gun_cock.wav        0,27 s  Traag cargando el arma (6-1, traag.c): "clic-CLAC" metalico
#   dojo_door_slide.wav 0,31 s  (11/12) las puertas de MADERA del dojo (dojo_props.c): corrediza japonesa; roce de madera sobre el
#                               riel que se acelera y topa con el marco (golpe hueco y un rebote chico). Antes sonaba la del
#                               ascensor (de metal)
# Uso (desde la raiz): python3 tools/gen_sfx_tester.py
# =============================================================================
import os, wave
import numpy as np
from scipy.signal import butter, sosfilt

RATE = 6650
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
DST = os.path.join(ROOT, 'res', 'audio', '6650')
PEAK = 0.9


def bp(x, lo, hi):
    sos = butter(2, [lo, hi], btype='band', fs=RATE, output='sos')
    return sosfilt(sos, x)


def lp(x, fc, order=2):
    sos = butter(order, fc, btype='low', fs=RATE, output='sos')
    return sosfilt(sos, x)


def swept_noise(n, f_start, f_end, q=0.5, seed=0):
    """Ruido con un pasa-banda que barre de f_start a f_end (en bloques cortos, empalmados con solape)."""
    rng = np.random.default_rng(seed)
    nz = rng.standard_normal(n)
    out = np.zeros(n)
    blk = 128
    nb = (n + blk - 1) // blk
    for b in range(nb):
        f = f_start + (f_end - f_start) * (b / max(1, nb - 1))
        lo, hi = max(120.0, f * (1 - q)), min(3200.0, f * (1 + q))
        a, c = b * blk, min(n, (b + 2) * blk)           # solape de un bloque
        seg = bp(nz[a:c], lo, hi)
        w = np.hanning(c - a)
        out[a:c] += seg * w
    return out


def finish(y, n_samples, fade, name, drive=1.0):
    y = np.concatenate([y, np.zeros(max(0, n_samples - len(y)))])[:n_samples]
    y[-fade:] *= np.linspace(1, 0, fade)
    y /= np.abs(y).max()
    if drive > 1.0:                                      # rodilla suave: sube el nivel medio sin pasar el pico
        y = np.tanh(drive * y) / np.tanh(drive)
    y *= PEAK / np.abs(y).max()
    pcm = np.round(y * 32767.0).astype('<i2')
    os.makedirs(DST, exist_ok=True)
    w = wave.open(os.path.join(DST, name + '.wav'), 'wb')
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(RATE)
    w.writeframes(pcm.tobytes()); w.close()
    rms = np.sqrt(np.mean(y ** 2))
    print('%-16s %.3f s  %d B  pico %.0f%%  rms %.1f%%' % (name, len(pcm) / RATE, len(pcm), 100 * PEAK, 100 * rms))


def missile_launch():
    n = 13 * 256                                         # 0,50 s
    t = np.arange(n) / RATE
    # golpe de ignicion: thump grave que cae de tono + chasquido
    thump = np.sin(2 * np.pi * np.cumsum(140 - 90 * np.minimum(t / 0.09, 1.0)) / RATE) * np.exp(-t / 0.055)
    # siseo del cohete: ruido que sube de tono, sube rapido y cae lento
    hiss = swept_noise(n, 500, 2200, q=0.55, seed=11)
    hiss /= np.abs(hiss).max()
    env = np.minimum(t / 0.03, 1.0) * np.exp(-np.maximum(t - 0.05, 0) / 0.20)
    y = 0.9 * thump + 0.75 * hiss * env
    return y, n, 600, 1.8


def slash_swing():
    n = 5 * 256                                          # 0,19 s
    t = np.arange(n) / RATE
    sw = swept_noise(n, 2600, 800, q=0.5, seed=23)       # el aire corta: baja de tono
    sw /= np.abs(sw).max()
    env = np.sin(np.pi * np.minimum(t / 0.17, 1.0)) ** 1.5 * (0.35 + 0.65 * (t / 0.17 < 0.5))   # sube rapido, cae
    env = np.minimum(t / 0.035, 1.0) * np.exp(-np.maximum(t - 0.035, 0) / 0.06)
    y = sw * env
    return y, n, 200, 2.2


def click(dur, f0, f_hi, noise_ms, body_ms, amp, seed):
    n = int(RATE * dur)
    t = np.arange(n) / RATE
    rng = np.random.default_rng(seed)
    nz = bp(rng.standard_normal(n), 900, f_hi) * np.exp(-t / (noise_ms / 1000.0))
    body = np.sin(2 * np.pi * f0 * t) * np.exp(-t / (body_ms / 1000.0))
    body += 0.5 * np.sin(2 * np.pi * f0 * 2.7 * t) * np.exp(-t / (body_ms / 1500.0))      # resonancia metalica
    y = 0.8 * nz / np.abs(nz).max() + 0.6 * body
    return amp * y


def gun_cock():
    n = 7 * 256                                          # 0,27 s
    out = np.zeros(n)
    for st, f0, fh, nm, bm, a, sd in [(0.000, 1500, 3200, 3, 9, 0.70, 31),       # clic: el cerrojo atras
                                       (0.140, 800, 2600, 5, 18, 1.00, 32)]:      # CLAC: vuelve y traba, mas grave y fuerte
        y = click(0.10, f0, fh, nm, bm, a, sd)
        i = int(RATE * st)
        out[i:i + len(y)] += y[:n - i]
    return out, n, 300, 3.5


def dojo_door_slide():
    """Puerta japonesa de madera (fusuma/shoji) que se desliza por su riel y topa con el marco."""
    n = 8 * 256                                          # 0,31 s
    t = np.arange(n) / RATE
    rng = np.random.default_rng(41)
    T_HIT = 0.175                                        # el choque contra el marco
    # velocidad de la hoja: arranca con un tiron, se acelera y llega al tope a velocidad (frena de golpe)
    v = np.clip((t - 0.015) / 0.050, 0, 1) ** 0.8
    v = v * (0.85 + 0.15 * np.clip((t - 0.06) / 0.11, 0, 1)) * (t < T_HIT)
    v = lp(v, 120, 1)
    # roce grave de la madera sobre la madera (ruido tipo marron) + irregularidad del riel (modulacion lenta e irregular)
    rumble = lp(rng.standard_normal(n), 380, 2)
    irr = 0.65 + 0.35 * np.abs(lp(rng.standard_normal(n), 35, 2)) / 0.5
    rumble = rumble / np.abs(rumble).max() * irr
    # raspado agudo del riel (mas fuerte cuanto mas rapido)
    scrape = bp(rng.standard_normal(n), 1100, 2600)
    scrape = scrape / np.abs(scrape).max() * (0.5 + 0.5 * np.abs(lp(rng.standard_normal(n), 60, 2)) / 0.5)
    # los topes de madera del riel: golpecitos que se aceleran con la velocidad
    ticks = np.zeros(n)
    ph = 0.0
    for i in range(n):
        ph += v[i] * (46 + 6 * np.sin(i * 0.013)) / RATE
        if ph >= 1.0:
            ph -= 1.0
            L = min(26, n - i)
            tt = np.arange(L) / RATE
            ticks[i:i + L] += (0.5 + 0.5 * rng.random()) * np.sin(2 * np.pi * (520 + 140 * rng.random()) * tt) * np.exp(-tt / 0.004)
    slide = (0.95 * rumble + 0.40 * scrape) * v ** 1.2 + 0.45 * ticks * v
    # tiron inicial: la hoja se despega (un "tac" seco y chico)
    tt = t[:int(0.04 * RATE)]
    tac = (bp(rng.standard_normal(len(tt)), 500, 1800) * np.exp(-tt / 0.006)) * 0.9
    slide[:len(tac)] += tac * 0.6
    # choque contra el marco: golpe de madera hueca (dos modos) + chasquido, con un rebote chico
    def knock(a, f1, f2, dec1, dec2, ns):
        m = int(0.10 * RATE); tk = np.arange(m) / RATE
        y = np.sin(2 * np.pi * f1 * tk) * np.exp(-tk / dec1) + 0.55 * np.sin(2 * np.pi * f2 * tk) * np.exp(-tk / dec2)
        y += 0.7 * bp(rng.standard_normal(m), 400, 2400) * np.exp(-tk / 0.007) * ns
        return a * y
    hit = np.zeros(n)
    for st, a, f1, f2 in ((T_HIT, 1.0, 310, 690), (T_HIT + 0.050, 0.38, 360, 760)):
        k = knock(a, f1, f2, 0.032, 0.018, 1.0)
        i = int(st * RATE); hit[i:i + len(k)] += k[:n - i]
    y = 0.55 * slide / max(np.abs(slide).max(), 1e-9) + 1.0 * hit / np.abs(hit).max()
    return y, n, 250, 2.4

def main():
    for name, fn in (('missile_launch', missile_launch), ('slash_swing', slash_swing), ('gun_cock', gun_cock),
                     ('dojo_door_slide', dojo_door_slide)):
        y, n, fade, drive = fn()
        finish(y, n, fade, name, drive)


if __name__ == '__main__':
    main()
