#!/usr/bin/env python3
"""Tahap 1: kenali kode game. Mencari alamat SDK, membuat peta fungsi, dan memeriksa modul REL.

  kenali.py <RE4-kode.zip atau folder hasil ekstrak> <Inazuma-Switch> <Basara2-Switch> <folder keluar>

Hasil di folder keluar:
  laporan.txt  ringkasan, daftar hook yang ketemu dan yang harus dicari manual
  map.txt      peta fungsi untuk WiiCompiled
  simbol.txt   semua simbol yang cocok (nama asli dari ELF Inazuma)
Skor 1.000 = kode sama persis selain alamat. Tanda ? = wajib diperiksa di disassembly.
"""
import contextlib, hashlib, io, os, re, struct, sys, tempfile, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import buat_peta, cari_simbol
u32 = lambda b, o: struct.unpack_from(">I", b, o)[0]


def baca(p):
    """{path relatif: isi} untuk sys/ dan modul kode."""
    if zipfile.is_zipfile(p):
        z = zipfile.ZipFile(p)
        return {n: z.read(n) for n in z.namelist() if not n.endswith("/")}
    h = {}
    for d, _, fs in os.walk(p):
        for f in fs:
            q = os.path.join(d, f); r = os.path.relpath(q, p).replace(os.sep, "/")
            if r.startswith("sys/") or r == "daftar_file.txt" or r.lower().endswith(".rel"): h[r] = open(q, "rb").read()
    return h


def rel(b):
    """Isi kepala modul REL, atau None bila bukan REL."""
    if len(b) < 0x40: return None
    mid, nx, pv, n, tab, _, _, ver, bss, reloc, imp, impz = struct.unpack_from(">12I", b)
    if not mid or nx or pv or not 1 <= n < 64 or not 1 <= ver <= 3 or tab + n*8 > len(b) or imp + impz > len(b) or impz % 8: return None
    bag = [struct.unpack_from(">2I", b, tab + i*8) for i in range(n)]
    if any((o & ~1) + z > len(b) for o, z in bag if o & ~1): return None
    jenis = {}
    impor = [struct.unpack_from(">2I", b, imp + i*8) for i in range(impz // 8)]
    for _, o in impor:
        while o + 8 <= len(b):
            t = b[o + 2]; o += 8
            if t == 203: break
            jenis[t] = jenis.get(t, 0) + 1
        else: return None
    return dict(id=mid, versi=ver, kode=sum(z for o, z in bag if o & 1), data=sum(z for o, z in bag if o and not o & 1),
                bss=bss, impor=[m for m, _ in impor], jenis=jenis)


def elf_buatan(fung, var):
    """ELF kecil berisi tabel simbol saja, agar cari_simbol bisa memakai acuan yang hanya punya daftar alamat."""
    st, sy = b"\0", b"\0" * 16
    for tabel, info in ((fung, 0x12), (var, 0x11)):
        for a, (z, n) in sorted(tabel.items()):
            sy += struct.pack(">IIIBBH", len(st), a, z, info, 0, 1); st += n.encode() + b"\0"
    o1 = 52; o2 = o1 + len(sy); sh = o2 + len(st)
    kep = b"\x7fELF\1\2\1" + b"\0"*9 + struct.pack(">HHIIIIIHHHHHH", 2, 20, 1, 0, 0, sh, 0, 52, 0, 0, 40, 3, 2)
    return kep + sy + st + b"\0"*40 + struct.pack(">10I", 0, 2, 0, 0, o1, len(sy), 2, 0, 4, 16) + struct.pack(">10I", 0, 3, 0, 0, o2, len(st), 0, 0, 1, 0)


def acuan_kedua(folder):
    """Hook dan alamat.h milik Basara2: {alamat: (ukuran, nama)}"""
    hook = open(f"{folder}/runtime/hooks.inc").read()
    nama = {int(a, 16): n for a, n in re.findall(r'^(?:TRACE|SKIP)\(([0-9A-F]{8}), "(\w+)"', hook, re.M)}
    for a, n in re.findall(r"__wrap_func_([0-9A-F]{8})\(CpuContext \*c?\).*// (AXFX\w+|AIInitDMA|OSRestoreInterrupts|DVDGetCommandBlockStatus)", hook):
        nama[int(a, 16)] = n
    konst = {n: int(a, 16) for n, a in re.findall(r"\b(k\w+) = (0x[0-9A-F]{8})", open(f"{folder}/runtime/alamat.h").read())}
    for a, n in re.findall(r"__wrap_func_([0-9A-F]{8})\(CpuContext \*c\) \{ (thread_save_context|thread_load_context)", hook):
        nama[int(a, 16)] = {"thread_save_context": "OSSaveContext", "thread_load_context": "OSLoadContext"}[n]
    pilih = konst["kPemanggilSaveContext"] - 0x100
    nama[pilih] = "SelectThread"
    peta = sorted(int(l.split()[0], 16) for l in open(f"{folder}/basara2-map.txt"))
    akhir = dict(zip(peta, peta[1:]))
    fung = {a: (akhir.get(a, a + 4) - a, "fn_%08X" % a) for a in peta if a >= konst["kAwalSdk"]}
    lain = ("kMulai", "kTumpukan", "kAwalSdk", "kPemanggilSaveContext")
    var = {}
    for n, a in konst.items():
        if n in lain: continue
        if a in akhir: nama.setdefault(a, n)
        else: var[a] = (4, n)
    for a, n in nama.items():
        if a in akhir and a >= konst["kAwalSdk"]: fung[a] = (akhir[a] - a, n)
    return fung, var, konst["kAwalSdk"]


def cari(acuan, elf, dol, batas, keluar):
    cari_simbol.BATAS = batas
    with contextlib.redirect_stdout(io.StringIO()): cari_simbol.main(acuan, elf, dol, keluar)
    h = {}
    for l in open(keluar):
        c = l.split(); h.setdefault(c[3], []).append((int(c[0], 16), c[1], float(c[2]), l.rstrip().endswith("?")))
    return h


def main(p, ina, bas, keluar):
    os.makedirs(keluar, exist_ok=True)
    isi = baca(p); dol = isi["sys/main.dol"]; L = []
    t = tempfile.mkdtemp(); fd = f"{t}/main.dol"; open(fd, "wb").write(dol)
    k = cari_simbol.Kode(dol)
    r1 = tinggi = None
    for a in sorted(x for x in k.w if x < k.rentang[0][1]):     # __init_registers
        x = k.w[a]
        if x >> 16 == 0x3C20: tinggi = (x & 0xFFFF) << 16
        elif x >> 16 == 0x6021 and tinggi is not None: r1 = tinggi | x & 0xFFFF; break
        elif x >> 16 == 0x3821 and tinggi is not None: r1 = tinggi + ((x & 0xFFFF) ^ 0x8000) - 0x8000; break
    L += [f"disc     {isi.get('sys/boot.bin', b'?')[:6].decode('latin1')}", f"sha256   {hashlib.sha256(dol).hexdigest()}",
          f"entri    {u32(dol, 0xE0):08X}", f"r1       {r1 or 0:08X}", f"r13      {k.r13:08X}", f"r2       {k.r2:08X}",
          f"bss      {u32(dol, 0xD8):08X}+{u32(dol, 0xDC):X}", f"kode     {sum(b - a for a, b in k.rentang)} byte"]

    s1 = cari(f"{ina}/game/sys/main.dol", f"{ina}/game/files/InazumaWii.elf", fd, 0x80286000, f"{keluar}/simbol.txt")
    fung, var, batas = acuan_kedua(bas)
    open(f"{t}/b.elf", "wb").write(elf_buatan(fung, var))
    s2 = cari(f"{bas}/main.dol", f"{t}/b.elf", fd, batas, f"{t}/s2.txt")
    with contextlib.redirect_stdout(io.StringIO()): buat_peta.main(fd, f"{keluar}/map.txt", f"{keluar}/simbol.txt")
    L += [f"fungsi   {sum(1 for _ in open(f'{keluar}/map.txt'))}", "", "== hook dan variabel yang dibutuhkan runtime =="]
    perlu = [(n, "F") for a, (z, n) in fung.items() if not n.startswith("fn_")] + [(n, "V") for z, n in var.values()]
    manual = 0
    for n, j in perlu:
        c1 = [x for x in s1.get(n, []) if x[1] == j]; c2 = [x for x in s2.get(n, []) if x[1] == j]
        c = [x for x in c1 + c2 if not x[3]] or c1 + c2
        c.sort(key=lambda x: -x[2])
        if not c: L.append(f"--------  0.000 ? {n}"); manual += 1; continue
        beda = {x[0] for x in c if not x[3]}
        ragu = c[0][3] or len(beda) > 1; manual += ragu
        L.append(f"{c[0][0]:08X}  {c[0][2]:.3f} {'?' if ragu else ' '} {n}" + (f"   calon lain: {' '.join('%08X' % x for x in sorted(beda - {c[0][0]}))}" if len(beda) > 1 else ""))
    L += [f"total {len(perlu)}, perlu diperiksa manual {manual}", "", "== modul REL =="]
    mod = {n: r for n, b in isi.items() if not n.startswith("sys/") for r in [rel(b)] if r}
    for n, r in sorted(mod.items()):
        L.append(f"{n} id={r['id']} v{r['versi']} kode={r['kode']} data={r['data']} bss={r['bss']} impor={r['impor']} relokasi={r['jenis']}")
    L.append(f"total {len(mod)} modul, kode {sum(r['kode'] for r in mod.values())} byte" if mod else "tidak ada modul REL di bahan ini")
    ganda = len(mod) - len({r["id"] for r in mod.values()})
    if ganda: L.append(f"PERHATIAN: {ganda} modul memakai id yang sama dengan modul lain")
    open(f"{keluar}/laporan.txt", "w").write("\n".join(L) + "\n")
    print("\n".join(L))


if __name__ == "__main__":
    if len(sys.argv) != 5: sys.exit(__doc__)
    main(*sys.argv[1:])
