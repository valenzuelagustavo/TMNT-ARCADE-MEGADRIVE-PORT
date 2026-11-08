# -*- coding: utf-8 -*-
"""
vgm_dacstream_to_8n.py (08/11) -- VGM con "DAC Stream Control" -> escrituras 0x8n
================================================================================
Algunos VGM (los exportados con streams de DAC, comandos 0x90-0x95 de VGM 1.60)
tocan la bateria sampleada con streams. Muchos reproductores no los soportan
y la bateria no suena (el juego si: xgm2tool los entiende). Este script los
"aplana" al formato clasico que leen todos: un banco de datos (0x67), 0xE0
(posicion en el banco) y 0x8n (escribe un byte al DAC del YM2612 y espera n).
Respeta el loop, la frecuencia de cada stream (0x92) y los cortes (0x94 / un
0x95 nuevo en el mismo stream). Solo streams al DAC del YM2612 (reg 0x2A).
Uso:  python3 tools/vgm_dacstream_to_8n.py ENTRADA.vgm SALIDA.vgm
"""
import struct, sys

LEN = {0x4F: 2, 0x50: 2, 0x51: 3, 0x52: 3, 0x53: 3, 0x54: 3, 0x61: 3, 0x62: 1, 0x63: 1,
       0x90: 5, 0x91: 5, 0x92: 6, 0x93: 11, 0x94: 2, 0x95: 5, 0xE0: 5}


def main(src, dst):
    d = open(src, 'rb').read()
    ver = struct.unpack_from('<I', d, 8)[0]
    start = 0x34 + struct.unpack_from('<I', d, 0x34)[0] if ver >= 0x150 else 0x40
    loop_abs = 0x1C + struct.unpack_from('<I', d, 0x1C)[0] if struct.unpack_from('<I', d, 0x1C)[0] else None
    gd3_rel = struct.unpack_from('<I', d, 0x14)[0]
    gd3 = d[0x14 + gd3_rel:] if gd3_rel else b''

    # 1) recorrer: eventos (tiempo, bytes) + bancos + streams
    bank = bytearray(); blocks = []
    events = []                      # (t, orden, bytes)
    streams = {}                     # id -> dict(freq, start, end, t0)
    plays = []                       # (t_ini, t_fin_max, freq, off, length, sid)
    t = 0; i = start; loop_t = None; n = 0
    while i < len(d):
        if loop_abs is not None and i == loop_abs: loop_t = t
        c = d[i]
        if c == 0x66: break
        if c == 0x67:
            typ = d[i + 2]; sz = struct.unpack_from('<I', d, i + 3)[0]
            if typ == 0: blocks.append((len(bank), sz)); bank += d[i + 7:i + 7 + sz]
            i += 7 + sz; continue
        if 0x70 <= c <= 0x7F: t += (c & 15) + 1; i += 1; continue
        if 0x80 <= c <= 0x8F: raise SystemExit('ya trae 0x8n: no hace falta')
        if c == 0x61: t += struct.unpack_from('<H', d, i + 1)[0]; i += 3; continue
        if c == 0x62: t += 735; i += 1; continue
        if c == 0x63: t += 882; i += 1; continue
        if c == 0x90:
            sid = d[i + 1]; assert d[i + 2] == 0x02 and d[i + 4] == 0x2A, 'stream que no va al DAC'
            streams.setdefault(sid, {'freq': 0, 'play': None})
        elif c == 0x92:
            streams[d[i + 1]]['freq'] = struct.unpack_from('<I', d, i + 2)[0]
        elif c in (0x94, 0x95):
            sid = d[i + 1]
            ids = list(streams) if sid == 0xFF else [sid]
            for s in ids:                       # corta lo que estaba sonando
                p = streams[s]['play']
                if p is not None and plays[p][1] > t: plays[p][1] = t
                streams[s]['play'] = None
            if c == 0x95:
                blk = struct.unpack_from('<H', d, i + 2)[0]; flags = d[i + 4]
                assert not (flags & 0x11), 'loop / reversa no soportados'
                off, ln = blocks[blk]; f = streams[sid]['freq']
                if ln:
                    dur = (ln * 44100 + f - 1) // f
                    plays.append([t, t + dur, f, off, ln, sid]); streams[sid]['play'] = len(plays) - 1
        elif c in (0x91, 0x93):
            pass
        else:
            events.append((t, n, d[i:i + LEN[c]])); n += 1
        i += LEN[c]
    total_t = t
    if loop_abs is not None and loop_t is None: raise SystemExit('no encontre el loop')

    # 2) bytes del DAC: (tiempo, offset en el banco); el ultimo stream gana
    dac = {}
    for (t0, t1, f, off, ln, sid) in plays:
        for k in range(ln):
            tk = t0 + (k * 44100) // f
            if tk >= t1 or tk >= total_t: break   # no se pasa del final (el loop)
            dac[tk] = off + k
    # 3) armar la salida: los eventos y los bytes del DAC por tiempo
    out = bytearray(d[:start])
    out += b'\x67\x66\x00' + struct.pack('<I', len(bank)) + bank
    tl = [(tt, 0, ('ev', b)) for tt, _, b in events] + [(tt, 1, ('dac', o)) for tt, o in dac.items()]
    tl.sort(key=lambda e: (e[0], e[1]))
    cur = 0; pos = None; new_loop = None
    def wait(nw):
        nonlocal out
        while nw > 0:
            if nw <= 16: out += bytes([0x70 + nw - 1]); nw = 0
            else:
                s = min(nw, 65535); out += b'\x61' + struct.pack('<H', s); nw -= s
    k = 0
    while k < len(tl):
        tt, _, (kind, v) = tl[k]
        if loop_t is not None and new_loop is None and tt >= loop_t:
            wait(loop_t - cur); cur = loop_t; new_loop = len(out); pos = None
        assert tt >= cur, (tt, cur, kind)
        wait(tt - cur); cur = tt
        if kind == 'ev':
            out += v
        else:
            if pos != v: out += b'\xE0' + struct.pack('<I', v)
            # 0x8n: escribe y espera n (hasta el proximo evento, max 15)
            nxt = tl[k + 1][0] if k + 1 < len(tl) else total_t
            if loop_t is not None and new_loop is None and cur < loop_t <= nxt: nxt = loop_t
            w = max(0, min(15, nxt - cur))
            out += bytes([0x80 + w]); cur += w; pos = v + 1
        k += 1
    if loop_t is not None and new_loop is None: wait(loop_t - cur); cur = loop_t; new_loop = len(out)
    wait(total_t - cur)
    out += b'\x66'
    gd3_pos = len(out); out += gd3
    struct.pack_into('<I', out, 0x04, len(out) - 4)
    struct.pack_into('<I', out, 0x14, (gd3_pos - 0x14) if gd3 else 0)
    if new_loop is not None: struct.pack_into('<I', out, 0x1C, new_loop - 0x1C)
    open(dst, 'wb').write(out)
    print('%d streams tocados, %d bytes al DAC, banco %d B, %d -> %d bytes' %
          (len(plays), len(dac), len(bank), len(d), len(out)))


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
