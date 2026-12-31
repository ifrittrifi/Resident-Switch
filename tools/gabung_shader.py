#!/usr/bin/env python3
"""Gabungkan daftar susunan shader menjadi runtime/shader_awal.bin, yang disiapkan di awal agar cutscene tidak tersendat.

Pakai: gabung_shader.py KELUARAN MASUKAN...
Masukan: shader_switch.bin dari simulasi, atau shaders/daftar.bin dari Switch (sdmc:/switch/Resident-Switch/shaders).
Isinya hanya nilai register GX, tidak ada data game. Urutan masukan = urutan penyiapan.
"""
import struct, sys
TANDA, KATA = 0x31584749, 24 + 87 + 5
KABUT = 24 + 118 - 32
hasil, ada = [], set()
for path in sys.argv[2:]:
    b = open(path, 'rb').read()
    if len(b) < 8 or struct.unpack('<2I', b[:8]) != (TANDA, KATA * 4):
        print('dilewati, bukan daftar shader:', path); continue
    for at in range(8, len(b) - KATA * 4 + 1, KATA * 4):
        k = list(struct.unpack_from('<%dI' % KATA, b, at))
        if k[KABUT]: k[KABUT] = 1 | k[KABUT] & 8        # sama dengan rapikan_pipa
        k = struct.pack('<%dI' % KATA, *k)
        if k not in ada: ada.add(k); hasil.append(k)
open(sys.argv[1], 'wb').write(struct.pack('<2I', TANDA, KATA * 4) + b''.join(hasil))
print(len(hasil), 'susunan ->', sys.argv[1])
