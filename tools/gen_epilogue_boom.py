# -*- coding: utf-8 -*-
# (17/12) Rugido de la explosion del Technodrome del EPILOGO del arcade (src/ending.c, epxIntro).
#
# Fuente: la grabacion del epilogo completo del arcade que paso Gustavo (el audio del video: de la ventana 1,45 s a 9,20 s es SOLO
# efecto; la musica "25 - Epilogue" entra a los 9,25 s). Se corta esa ventana, se pasa a mono y 6650 Hz (la convencion de
# res/audio.res: XGM2 con halfRate) y se normaliza al pico de la casa (96,9 %, puntas suaves con tanh desde el 80 %; ver
# tools/gen_sfx_arcade.py). Salida: res/audio/6650/gen/epilogue_boom.wav (16 bit mono; rescomp lo baja a 8 bit).
#
# Uso:  python3 tools/gen_epilogue_boom.py  <video.mp4>      (desde la raiz del proyecto; necesita ffmpeg y numpy)
import os
import subprocess
import sys
import tempfile
import wave

import numpy as np

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
OUT = os.path.join(ROOT, "res", "audio", "6650", "gen", "epilogue_boom.wav")
RATE = 6650
T0, DUR = 1.45, 7.75          # segundos dentro del video
PEAK, KNEE = 0.969, 0.80
TARGET_RMS = 0.20


def main():
    if len(sys.argv) < 2:
        print(__doc__ or "uso: gen_epilogue_boom.py <video.mp4>")
        sys.exit(1)
    tmp = os.path.join(tempfile.mkdtemp(), "raw.wav")
    subprocess.check_call(["ffmpeg", "-v", "error", "-y", "-ss", str(T0), "-t", str(DUR), "-i", sys.argv[1],
                           "-vn", "-ac", "1", "-ar", str(RATE), "-c:a", "pcm_s16le", tmp])
    w = wave.open(tmp, "rb")
    a = np.frombuffer(w.readframes(w.getnframes()), "<i2").astype(np.float64) / 32768.0
    w.close()
    a -= a.mean()
    n = int(0.02 * RATE)                                   # 20 ms de entrada / salida suaves (sin clic)
    a[:n] *= np.linspace(0, 1, n)
    a[-n:] *= np.linspace(1, 0, n)
    pk = np.abs(a).max()
    rms = np.sqrt((a ** 2).mean())
    g = min(4.0, max(PEAK / pk, 0.0))                      # primero al pico
    a *= g
    rms2 = np.sqrt((a ** 2).mean())
    if rms2 < TARGET_RMS:                                  # si queda bajo, ganancia hasta TARGET_RMS con rodilla tanh
        a *= min(TARGET_RMS / rms2, 4.0)
    over = np.abs(a) > KNEE
    a[over] = np.sign(a[over]) * (KNEE + (PEAK - KNEE) * np.tanh((np.abs(a[over]) - KNEE) / (PEAK - KNEE)))
    pcm = np.round(a * 32767.0).astype("<i2")
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    w = wave.open(OUT, "wb")
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(RATE)
    w.writeframes(pcm.tobytes())
    w.close()
    print("epilogue_boom.wav: %d muestras (%.2f s), pico original %.3f rms %.3f -> rms %.3f" %
          (len(pcm), len(pcm) / RATE, pk, rms, np.sqrt(((pcm / 32768.0) ** 2).mean())))


if __name__ == "__main__":
    main()
