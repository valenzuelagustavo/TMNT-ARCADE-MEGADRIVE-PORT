#!/usr/bin/env python3
# =============================================================================
# extract_boss_data.py - datos de los jefes del arcade, directo de la ROM
# =============================================================================
# Lee el programa 68000 de tmnt.zip (MAME "tmnt", World 4 Players) y vuelca las
# tablas, estadisticas y animaciones de Granitor, Traag y Krang que documenta
# arcade_reverse_eng/BOSSES_ARCADE_DATA.md. Las direcciones salen de
# symbols.txt de tmnt-port (decompilacion de cheviman, verificada contra MAME).
#
# Uso:  python3 tools/extract_boss_data.py [ruta/a/tmnt.zip]
# Formato de un registro de la ROM (el port de PC lo da vuelta byte a byte):
#   object_stats (10 bytes): attack, hit, health_bars, health, damage(2), depth(2), hit_sound(2)
#   frame de animacion (10 bytes; 18 si tiene ataque): time, last_sprite, sprites(4), body_box(2),
#     attack_depth(2) [>= 0 => lleva ataque] y, si lo lleva: attack_x, attack_y, attack_width, attack_height (2 c/u)
# =============================================================================
import struct
import sys
import zipfile

ZIP = sys.argv[1] if len(sys.argv) > 1 else r"G:\mame\roms\tmnt.zip"
z = zipfile.ZipFile(ZIP)
prog = bytearray(0x60000)
for a, e, o in [(0, "963-x23.j17", "963-x24.k17"), (0x40000, "963-x21.j15", "963-x22.k15")]:
    E, O = z.read(e), z.read(o)
    for i in range(len(E)):
        prog[a + 2 * i], prog[a + 2 * i + 1] = E[i], O[i]
prog = bytes(prog)


def u8(a): return prog[a]
def u16(a): return struct.unpack(">H", prog[a:a + 2])[0]
def s16(a): return struct.unpack(">h", prog[a:a + 2])[0]
def u32(a): return struct.unpack(">I", prog[a:a + 4])[0]
def blk(a, n): return list(prog[a:a + n])


def frame_at(a):
    ad = s16(a + 8)
    d = dict(time=u8(a), last=u8(a + 1), spr=u32(a + 2), adepth=ad, size=0xA)
    if ad >= 0:
        d.update(ax=s16(a + 10), ay=s16(a + 12), aw=s16(a + 14), ah=s16(a + 16), size=0x12)
    return d


def anim(ptr):
    out, a = [], ptr
    for _ in range(80):
        f = frame_at(a)
        out.append(f)
        n = a + f["size"]
        nf = frame_at(n)
        if nf["time"] != 0:
            a = n
            continue
        return out, ("hold" if nf["last"] == 0 else "loop->%06X" % nf["spr"])
    return out, "?"


def stats(a):
    return dict(attack=u8(a), hit=u8(a + 1), bars=u8(a + 2), health=u8(a + 3),
                damage="%04X" % u16(a + 4), depth=u16(a + 6), hit_sound="%04X" % u16(a + 8))


def pairs(a, n): return [(s16(a + 4 * i), s16(a + 4 * i + 2)) for i in range(n)]


print("== stats")
for nm, a in [("granitor", 0x181CC), ("traag", 0x18226), ("krang", 0x182D0), ("gun_blast", 0x181D6),
              ("krang_laser", 0x182DA), ("krang_fist", 0x182E4), ("missile", 0x18230),
              ("wall_slab", 0x1823A), ("shock_bars_hit", 0x18244)]:
    print(nm, stats(a))

print("== tablas")
print("site_attack_reaches", blk(0x1175A, 40))
print("techno_reaches", blk(0x12338, 20), "techno_reaches_2", blk(0x1234C, 20))
print("site_moves (anim)", [b // 4 for b in blk(0x11D1A, 20)])
print("techno_moves (anim)", [b // 4 for b in blk(0x1255E, 20)])
print("site_move_chances", [blk(0x11C42 + 4 * i, 4) for i in range(7)])
print("techno_move_chances", [blk(0x12486 + 4 * i, 4) for i in range(7)])
print("krang_move_chances", [blk(0xE4FE + 4 * i, 4) for i in range(8)])
print("move_times", blk(0x11DF2, 8), blk(0x12628, 8), blk(0xE700, 8))
print("site_waits", blk(0x11DEE, 4))
print("site_speeds", pairs(0x11EB2, 16))
print("boss_speeds", pairs(0x11EF2, 16))
print("krang_walk_speeds", pairs(0xE750, 16))
print("krang_charge_speeds", pairs(0xE790, 16))
print("krang_laser place_x/h, speeds x/h (3 angulos)",
      [(s16(0xEA9E + 4 * i), s16(0xEAA0 + 4 * i), s16(0xEB1E + 4 * i), s16(0xEB20 + 4 * i)) for i in range(3)])

print("== animaciones: indice, direccion, tiempos por frame, total, fin, ventanas de ataque")
for nm, ptr, n in [("granitor", 0x14DA0, 11), ("traag", 0x153D8, 12), ("krang", 0xEC98, 16)]:
    print("--", nm)
    for i in range(n):
        p = u32(ptr + 4 * i)
        fr, end = anim(p)
        cum, win = 0, []
        for f in fr:
            if f["adepth"] >= 0:
                win.append((cum, cum + f["time"], f["ax"], f["ay"], f["aw"], f["ah"], f["adepth"]))
            cum += f["time"]
        print(i, "%06X" % p, [f["time"] for f in fr], "total", cum, end, win or "")
