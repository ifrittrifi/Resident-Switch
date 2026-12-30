#!/usr/bin/env python3
"""Gabungkan main.dol dan semua modul REL menjadi satu DOL, supaya penerjemah melihat satu program.

  gabung_rel.py <main.dol> <folder rel> <gabung.dol> <modul.inc> [modul yang dipakai, dipisah koma]

Tiap modul mendapat alamat tetap sendiri di celah sesudah MEM1 (0x81800000), jadi tidak pernah saling menimpa dan
semua rujukannya sudah pasti saat diterjemahkan. Di Wii alamatnya ditentukan heap saat game berjalan; di sini OSLink
diganti (runtime/modul.inc): hanya mengisi ulang data modul di alamat tetap itu.
Susunan: batu loncatan | kode semua modul | data semua modul | bss semua modul.
Batu loncatan = satu `b tujuan` untuk panggilan yang jaraknya lebih dari 32 MB (batas instruksi bl).
"""
import glob, os, struct, sys
AWAL = 0x81800000
RATA = lambda x, n=32: (x + n - 1) & -n
u32 = lambda b, o: struct.unpack_from(">I", b, o)[0]


class Modul:
    def __init__(s, p):
        s.nama = os.path.basename(p)[:-4]; b = s.b = open(p, "rb").read()
        s.id, s.n, tab, s.versi, s.bss = u32(b, 0), u32(b, 12), u32(b, 16), u32(b, 28), u32(b, 32)
        s.imp, s.impz, s.sek = u32(b, 40), u32(b, 44), list(b[48:51])
        s.off = [u32(b, 52), u32(b, 56), u32(b, 60)]
        s.bag = [(u32(b, tab + i*8) & ~1, u32(b, tab + i*8 + 4), u32(b, tab + i*8) & 1) for i in range(s.n)]
        s.rumah = [0] * s.n
        if sum(z for o, z, _ in s.bag if not o) != s.bss: sys.exit(f"{s.nama}: ukuran bss tidak cocok")

    def relokasi(s):
        for i in range(s.imp, s.imp + s.impz, 8):
            m, o = u32(s.b, i), u32(s.b, i + 4); sek = p = 0
            while True:
                d, t, ts, a = struct.unpack_from(">HBBI", s.b, o); o += 8
                if t == 203: break
                if t == 202: sek, p = ts, 0; continue
                p += d
                if t != 201: yield sek, p, t, m, ts, a


def main(p_dol, p_rel, p_out, p_inc, pilih=None):
    dol = bytearray(open(p_dol, "rb").read())
    pilih = set(pilih.split(",")) if pilih else None
    semua = [Modul(p) for p in sorted(glob.glob(p_rel + "/*.rel"))]
    # modul besar yang kembar ditaruh terakhir: hanya mereka yang perlu batu loncatan
    semua.sort(key=lambda m: (len(m.b) > 340000 and m.nama[:2] == "em", m.nama))
    mod = [m for m in semua if not pilih or m.nama in pilih]
    ids = {m.id: m for m in mod}
    if len(ids) != len(mod): sys.exit("ada modul dengan id kembar")

    teks = AWAL + 0x10000                     # 64 KB untuk batu loncatan
    a = teks
    for m in mod:
        for i, (o, z, kode) in enumerate(m.bag):
            if o and z and kode: m.rumah[i] = a; a = RATA(a + z)
    a = RATA(a, 0x1000); data = a
    for m in mod:
        m.data = a
        for i, (o, z, kode) in enumerate(m.bag):
            if o and z and not kode: m.rumah[i] = a; a = RATA(a + z)
        m.dataz = a - m.data
    a = RATA(a, 0x1000); bss = a
    for m in mod:
        m.bssa = a
        for i, (o, z, kode) in enumerate(m.bag):
            if not o and z: m.rumah[i] = a; a = RATA(a + z)
        m.bssz = a - m.bssa
    ruang = RATA(a, 0x1000)                   # 4 KB untuk tabel buatan runtime (cheat.inc)
    ujung = RATA(ruang + 0x1000, 0x10000)

    isi = bytearray(bss - AWAL)
    for m in mod:
        for (o, z, _), r in zip(m.bag, m.rumah):
            if o and z: isi[r - AWAL:r - AWAL + z] = m.b[o:o + z]
    batu, kosong = {}, set()
    for m in mod:
        for sek, p, t, mid, ts, add in m.relokasi():
            if mid and mid not in ids: kosong.add((m.nama, mid)); continue
            s = (ids[mid].rumah[ts] + add if mid else add) & 0xFFFFFFFF
            q = m.rumah[sek] + p; k = q - AWAL
            if t == 1: struct.pack_into(">I", isi, k, s)
            elif t == 4: struct.pack_into(">H", isi, k, s & 0xFFFF)
            elif t == 6: struct.pack_into(">H", isi, k, (s + 0x8000) >> 16 & 0xFFFF)
            elif t == 10:
                if not -0x2000000 <= s - q < 0x2000000:
                    s = batu.setdefault(s, AWAL + 4 * len(batu))
                    if s >= teks: sys.exit("batu loncatan penuh")
                x = u32(isi, k)
                struct.pack_into(">I", isi, k, x & 0xFC000003 | (s - q) & 0x3FFFFFC)
            else: sys.exit(f"{m.nama}: jenis relokasi {t} belum didukung")
    for s, q in batu.items():
        if not -0x2000000 <= s - q < 0x2000000: sys.exit(f"batu loncatan ke {s:08X} terlalu jauh")
        struct.pack_into(">I", isi, q - AWAL, 0x48000000 | (s - q) & 0x3FFFFFC)

    def jurus(m):
        """Fungsi jurus jarak dekat di modul Ganado, dikenali dari nomor gerakan yang dibacanya (lwz nomor*4)."""
        r = {}
        for i, (o, z, kode) in enumerate(m.bag):
            if not (kode and o and z): continue
            lo, hi = m.rumah[i], m.rumah[i] + z
            w = struct.unpack_from(">%dI" % (z // 4), isi, lo - AWAL)
            awal = [k for k, x in enumerate(w) if x >> 16 == 0x9421] + [len(w)]
            baca, alamat = {}, {}
            for k, n in zip(awal, awal[1:]):
                f, hi16 = lo + k * 4, {}
                baca[f] = {x & 0xFFFF for x in w[k:n] if x >> 26 == 32}; alamat[f] = set()
                for x in w[k:n]:
                    if x >> 26 == 15 and not x >> 16 & 31: hi16[x >> 21 & 31] = (x & 0xFFFF) << 16
                    elif x >> 26 == 14 and x >> 16 & 31 in hi16: alamat[f].add((hi16[x >> 16 & 31] + ((x & 0xFFFF) ^ 0x8000) - 0x8000) & 0xFFFFFFFF)
            def cari(ya, tidak=()):
                v = [f for f, b in baca.items() if all(n * 4 in b for n in ya) and not any(n * 4 in b for n in tidak)]
                return v
            tendang, dua, leher = cari([0x29D, 0x25]), cari([0x29D, 0x29E]), cari([0x2B9])
            b4 = cari([0x2B4])
            if not (len(tendang) == len(dua) == len(leher) == 1 and len(b4) == 2): continue
            t, d = tendang[0], dua[0]
            aksi = [f for f, v in alamat.items() if t in v and d in v and f not in (t, d)]
            tapak = [x for x in b4 if any(x in alamat[f] for f in aksi)]
            if len(aksi) != 2 or len(tapak) != 1: continue
            lutut = next(x for x in b4 if x != tapak[0])
            fs = [f for f, v in alamat.items() if lutut in v]
            berdiri = next(f for f in aksi if tapak[0] in alamat[f]); rebah = next(f for f in aksi if f != berdiri)
            if len(fs) != 1: continue
            r = (t, d, lutut, leher[0], tapak[0], berdiri, rebah, fs[0])
        return r

    def bagian(rentang, alamat, b):
        i = next((i for i in rentang if not u32(dol, 0x90 + i*4)), None)
        if i is None: sys.exit("tidak ada tempat bagian kosong di DOL")
        while len(dol) & 31: dol.append(0)
        for o, v in ((0, len(dol)), (0x48, alamat), (0x90, len(b))): struct.pack_into(">I", dol, o + i*4, v)
        dol.extend(b)
    bagian(range(7), AWAL, isi[:data - AWAL]); bagian(range(7, 18), data, isi[data - AWAL:])
    open(p_out, "wb").write(dol)
    with open(p_inc, "w") as f:
        f.write("// Dibuat tools/gabung_rel.py. Alamat tetap tiap modul REL.\n#pragma once\n#include <stdint.h>\n")
        f.write(f"constexpr uint32_t kModulAwal = {AWAL:#x}, kModulData = {data:#x}, kModulBss = {bss:#x}, kModulRuang = {ruang:#x}, kModulUjung = {ujung:#x};\n")
        f.write("struct ModulTetap { uint32_t id, data, dataN, bss, bssN, prolog, epilog, unresolved, tanda; const char *nama; };\n")
        f.write("constexpr ModulTetap kModul[] = {\n")
        for m in sorted(mod, key=lambda m: m.id):
            e = [m.rumah[k] + o if k else 0 for k, o in zip(m.sek, m.off)]
            f.write("    {%d, %#x, %#x, %#x, %#x, %#x, %#x, %#x, %#x, \"%s\"},\n" % (m.id, m.data, m.dataz, m.bssa, m.bssz, *e, u32(m.b, 36) ^ m.bss, m.nama))
        f.write("};\n")
        f.write("// jurus jarak dekat tiap modul Ganado (karakter.inc)\nstruct JurusTetap { uint32_t tendang, dua, lutut, leher, tapak, aksiBerdiri, aksiRebah, aksiBanting; };\nconstexpr JurusTetap kJurus[] = {\n")
        n = 0
        for m in sorted(mod, key=lambda m: m.id):
            if v := jurus(m): n += 1; f.write("    {" + ", ".join(f"{x:#x}" for x in v) + "},    // %s\n" % m.nama)
        if not n: f.write("    {},\n")
        f.write("};\n")
    print(f"{n} modul punya jurus jarak dekat")
    print(f"{len(mod)} modul, kode sampai {data:08X}, data sampai {bss:08X}, bss sampai {ujung:08X}, {len(batu)} batu loncatan")
    if kosong: print("rujukan ke modul yang tidak disertakan:", *(f"{a}->{b}" for a, b in sorted(kosong)))


if __name__ == "__main__":
    if len(sys.argv) not in (5, 6): sys.exit(__doc__)
    main(*sys.argv[1:])
