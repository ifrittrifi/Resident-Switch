#!/usr/bin/env python3
"""Pastikan semua fungsi di runtime/hooks.inc tetap dipanggil lewat namanya, bukan disalin ke pemanggilnya.
  periksa_terjemahan.py <folder functions>"""
import os, re, sys
from collections import Counter
hook = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "runtime", "hooks.inc")
kait = set(re.findall(r"(?:^(?:TRACE|SKIP|MAT)\(|__wrap_func_)([0-9A-F]{8})", open(hook).read(), re.M))
salah, ada = Counter(), set()
for nama in os.listdir(sys.argv[1]):
    if not nama.endswith(".cpp"): continue
    ada.add(nama[5:13])
    isi = open(os.path.join(sys.argv[1], nama)).read()
    salah.update(a for a in re.findall(r"// inline leaf 0x([0-9A-F]{8})|func_([0-9A-F]{8})_statefree", isi) for a in a if a in kait)
for a in sorted(kait - ada): salah[a + " (tidak diterjemahkan)"] += 1
for a, n in sorted(salah.items()): print(f"hook {a} terlewati di {n} tempat")
if salah: sys.exit("terjemahan salah: hook di atas tidak akan bekerja")
print(f"terjemahan: {len(kait)} hook utuh")
