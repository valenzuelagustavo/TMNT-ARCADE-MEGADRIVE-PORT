#!/usr/bin/env python3
# ============================================================================
# vgm_strip_dac.py -- Saca el PCM (DAC) de un vgm: queda solo FM + PSG   (18/11)
# ============================================================================
# Para aislar un problema de audio: "17 - The Technodrome.vgm" es el UNICO tema de
# la serie 15/16/17 que lleva muestras de bateria PCM dentro (bloque de datos de
# 7.922 B + 307 saltos 0xE0 + comandos 0x8n que mandan el byte al DAC). El driver
# XGM2 las convierte en un bloque de muestras (SDAT) que toca por su canal PCM.
# Este script deja el vgm identico pero SIN esas muestras:
#   - 0x8n (DAC desde el banco + espera n)  -> solo la espera
#   - 0xE0 (saltar en el banco), 0x90-0x95 (streams del DAC)  -> se borran
#   - 0x52 0x2A (byte al DAC) y 0x52 0x2B (DAC on/off)         -> se borran
#   - el bloque de datos 0x67 se borra
# y recalcula los offsets de la cabecera (fin, GD3, punto de loop y datos).
#
# USO:  python3 tools/vgm_strip_dac.py "res/music/17 - The Technodrome.vgm" \
#                                      "res/music/_sin_usar/16 - The Technodrome (sin PCM).vgm"
# ============================================================================
import struct, sys
sys.path.insert(0, __import__('os').path.dirname(__file__))
from vgm_free_fm6 import cmd_len


def main(src, dst):
    d = bytearray(open(src, 'rb').read())
    rel = struct.unpack('<I', d[0x34:0x38])[0]
    start = 0x34 + rel if rel else 0x40
    eof = 4 + struct.unpack('<I', d[4:8])[0]
    gd3rel = struct.unpack('<I', d[0x14:0x18])[0]
    gd3 = 0x14 + gd3rel if gd3rel else 0
    loop = struct.unpack('<I', d[0x1C:0x20])[0]
    loopabs = 0x1C + loop if loop else 0

    out = bytearray(d[:start])
    pos_map = {}                      # offset viejo -> offset nuevo
    i = start
    stats = dict(dac8=0, seek=0, stream=0, dacw=0, block=0)
    pend = 0                          # muestras de espera acumuladas (se juntan en 0x61)

    def flush():
        nonlocal pend
        while pend > 0:
            n = min(pend, 0xFFFF)
            out.extend((0x61, n & 0xFF, n >> 8))
            pend -= n

    while i < len(d):
        c = d[i]
        n = cmd_len(d, i)
        cm = d[i:i + n]
        is_wait = (c in (0x61, 0x62, 0x63)) or (0x70 <= c <= 0x7F) or (0x80 <= c <= 0x8F)
        if i == loopabs or not is_wait:
            flush()                                   # el loop siempre cae en un comando entero
        pos_map[i] = len(out)
        if c == 0x66:
            out += cm
            i += n
            break
        if 0x80 <= c <= 0x8F:                         # DAC + espera n -> solo la espera
            pend += c & 0x0F
            stats['dac8'] += 1
        elif c == 0x61:
            pend += cm[1] | (cm[2] << 8)
        elif c == 0x62:
            pend += 735
        elif c == 0x63:
            pend += 882
        elif 0x70 <= c <= 0x7F:
            pend += (c & 0x0F) + 1
        elif c == 0xE0:
            stats['seek'] += 1
        elif 0x90 <= c <= 0x95:
            stats['stream'] += 1
        elif c == 0x52 and cm[1] in (0x2A, 0x2B):
            stats['dacw'] += 1
        elif c == 0x67:
            stats['block'] += 1
        else:
            out += cm
        i += n
    pos_map[i] = len(out)
    # fin de datos y resto (GD3): se copia tal cual
    tail_start_new = len(out)
    out += d[i:]
    shift_tail = tail_start_new - i

    def newpos(p):
        return pos_map[p] if p in pos_map else p + shift_tail

    struct.pack_into('<I', out, 4, len(out) - 4)
    if gd3:
        struct.pack_into('<I', out, 0x14, newpos(gd3) - 0x14)
    if loopabs:
        struct.pack_into('<I', out, 0x1C, newpos(loopabs) - 0x1C)
    open(dst, 'wb').write(out)
    print('%d B -> %d B  %s' % (len(d), len(out), stats))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
