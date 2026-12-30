#!/usr/bin/env python3
"""Langkah akhir WiiCompiled yang tidak dijalankan perintah translate: panggilan antarfungsi dibuat langsung.
  susun_panggilan.py <folder functions> [gabung.dol]
Dengan gabung.dol, panggilan lewat batu loncatan (tools/gabung_rel.py) diarahkan langsung ke tujuannya: batas 32 MB
instruksi bl tidak berlaku untuk kode Switch.
Tanpa ini tiap panggilan mencari alamat lewat tabel lalu menyimpan dan memulihkan 18 register pecahan.
Register yang perlu dijaga per fungsi dihitung penerjemah (fpr_mask di baris RECOMP_REGISTRATION)."""
import os, re, struct, sys
F = sys.argv[1]
isi, mask = {}, {}
for n in sorted(os.listdir(F)):
    if n.endswith(".cpp"):
        isi[n] = open(os.path.join(F, n)).read()
        m = re.search(r"// RECOMP_REGISTRATION base 0x([0-9A-F]{8}) \w+ preserves=\w+ fpr_mask=0x([0-9A-F]{8})", isi[n])
        if not m: sys.exit(f"{n}: tidak ada RECOMP_REGISTRATION")
        mask[m[1]] = int(m[2], 16)
LONCAT = {}
if len(sys.argv) > 2:
    d = open(sys.argv[2], "rb").read(); u = lambda o: struct.unpack_from(">I", d, o)[0]
    o = next(u(i*4) for i in range(7) if u(0x48 + i*4) == 0x81800000)
    for i in range(0, 0x10000, 4):
        x = u(o + i)
        if not x: break
        LONCAT["%08X" % (0x81800000 + i)] = "%08X" % ((0x81800000 + i + (x & 0x3FFFFFC) - ((x & 0x2000000) << 1)) & 0xFFFFFFFF)
lewat = 0
# r2 dan r13 (basis data kecil) diisi sekali oleh __init_registers lalu tidak pernah berubah
R2, R13 = 0x80446B60, 0x80444A20
if (x := isi.get("func_800041A8.cpp")) and not all(t in x for t in ("r2 = 0x80440000u;", "(r2 | 27488)", "r13 = 0x80440000u;", "(r13 | 18976)")):
    sys.exit("nilai r2/r13 di __init_registers berubah")


def alamat(s):
    for r, v in ((2, R2), (13, R13)):
        lain = [x for x in re.findall(rf"^\s*(?:uint32_t )?r{r} = (.*);$", s, re.M) if x != f"ctx->gpr[{r}]"]
        if not lain: s = re.sub(rf"^(\s*(?:uint32_t )?r{r} = )ctx->gpr\[{r}\];$", rf"\g<1>0x{v:08X}u;", s, flags=re.M)
        s = s.replace(f"cached_r{r} = native_r{r};", f"cached_r{r} = 0x{v:08X}u;")
    # penulisan "pasti RAM" hanya dipercaya kalau basisnya r1: jejak tumpukan penerjemah mengabaikan urutan program,
    # sehingga register yang di tempat lain berisi 0xE0000000 (locked cache) ikut dianggap tumpukan (0x80054894)
    s = re.sub(r"\bFlatWriteRam(\w*(?:<[^>]*>)?\((?!(?:cached_)?r1\b))", r"FlatWrite\1", s)
    s = re.sub(r"\bFlatRead((?:8|16|32|Float32|Float64)D<[^>]*>\((?:cached_)?r1\b)", r"FlatReadRam\1", s)
    return re.sub(r"ResolveStackRangeHost\((\((?!r1 |r11 )[^()]*\)), (\w+)\)", r"ResolveRangeHost(\1, 0, \2, true, true)", s)


panggil, tetap = re.compile(r"InvokeDirectCpu<0x([0-9A-F]{8})u>\(ctx\);"), 0
for n, s in isi.items():
    if "// susun_panggilan" in s: continue
    pakai, s = set(), alamat(s)
    def ganti(m):
        global lewat
        a = m[1]
        if a in LONCAT and LONCAT[a] in mask: a = LONCAT[a]; lewat += 1
        if a not in mask: return m[0]
        pakai.add(a)
        return f"func_{a}(ctx);" if not mask[a] else f"{{ PpcFixedNonvolatileFprGuard<0x{mask[a]:08X}u> jaga(ctx); func_{a}(ctx); }}"
    s = panggil.sub(ganti, s)
    sifat = {a for a in re.findall(r"KnownTranslatedCpuCall<0x([0-9A-F]{8})u>", s) if a in mask}
    s = re.sub(r"IsBaseTranslatedCpuTargetActive<0x[0-9A-F]{8}u>\(\)", "true", s)
    tetap += len(panggil.findall(s))
    kepala = "// susun_panggilan\n" + "".join(f"MKW_TRANSLATED_TRAIT({a}, func_{a}, 0x{mask[a]:08X}u);\n" for a in sorted(sifat)) \
        + "".join(f'extern "C" void func_{a}(CpuContext* ctx);\n' for a in sorted(pakai - sifat))
    s = s.replace('#include "guest_abi/guest_abi.h"\n', '#include "guest_abi/guest_abi.h"\n' + kepala, 1)
    if kepala not in s: sys.exit(f"{n}: header tidak ditemukan")
    open(os.path.join(F, n), "w").write(s)
# pembungkus untuk panggilan tidak langsung ke fungsi yang registernya perlu dijaga (dipakai tabel fungsi saat link)
with open(os.path.join(F, "jaga_panggilan.cpp"), "w") as f:
    f.write('#include "guest_abi/guest_abi.h"\n')
    for a, m in sorted(mask.items()):
        if m: f.write(f'extern "C" void func_{a}(CpuContext*);\nextern "C" void jaga_{a}(CpuContext* c) {{ PpcFixedNonvolatileFprGuard<0x{m:08X}u> jaga(c); func_{a}(c); }}\n')
print(f"susun_panggilan: {lewat} panggilan melewati batu loncatan diluruskan, {len(mask)} fungsi, {sum(1 for m in mask.values() if m)} dijaga, {tetap} panggilan tetap lewat tabel")
