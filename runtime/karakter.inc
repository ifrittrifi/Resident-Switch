// Cheat character: tubuh pemain diganti karakter lain, sedangkan di dalamnya tetap Leon (pl_type 0).
// Mengganti pl_type membuat game macet: cutscene hanya mendaftarkan model Leon bila pl_type 0 (Event::ExeBeginEvt), dan tabel
// berkas senjata karakter lain hampir kosong. Di sini gerakan, senjata, menu, dan cutscene tetap milik Leon; yang dibelokkan
// hanya sumber model di tiga fungsi: setModel, setRightHand, setLeftHand. 26 tulang pertama semua karakter manusia sama.
// Berkas karakter dibaca ke 3 MB teratas arena MEM2 (memory.cpp menurunkan batas arenanya). Tidak bisa lebih tinggi: game
// menganggap penunjuk mulai 0x933E0000 tidak sah. Disertakan dari hooks.inc.
constexpr uint32_t kKarakter = kArenaKarakter, kKarakterMaks = 0x933E0000u - kArenaKarakter;
struct Bagian { uint8_t bin, tpl; char peran; };        // B tubuh, K kepala, W wajah (bisa berubah raut), R rambut, + tambahan
struct Karakter {
    const char *nama, *berkas;
    Bagian bagian[8];
    uint8_t tanganTpl, kanan, genggam, kiri[6];         // tanganTpl 0 = tangan sudah menyatu dengan tubuh
                                                        // genggam 0 = tangan Leon dari berkas senjata, khusus tiap senjata
};
static const Karakter kKarakterDaftar[] = {
    {"ada", "/Em/pl02.das", {{4, 5, 'B'}, {6, 7, 'K'}, {8, 7, 'W'}, {9, 10, 'R'}}, 0, 0, 0, {}},
    {"luis", "/Em/pl14.das", {{4, 5, 'B'}, {6, 7, 'K'}, {8, 7, 'W'}, {9, 5, 'R'}}, 5, 0x0A, 0x0A, {0x0B, 0x0B, 0x0B, 0x0B, 0x0B, 0x0B}},
    {"hunk", "/Em/pl06.das", {{4, 5, 'B'}, {6, 7, 'K'}}, 0x11, 0x12, 0, {0x14, 0x15, 0x16, 0x17, 0x18, 0x19}},
    {"wesker", "/Em/pl0d.das", {{4, 5, 'B'}, {10, 5, '+'}, {8, 7, 'W'}, {6, 7, 'K'}}, 0x11, 0x12, 0, {0x14, 0x15, 0x16, 0x17, 0x18, 0x19}},
    {"krauser", "/Em/pl0a.das", {{4, 5, 'B'}, {6, 7, 'W'}, {8, 9, '+'}, {0x0F, 0x10, '+'}}, 0x11, 0x12, 0, {0x14, 0x15, 0x16, 0x17, 0x18, 0x19}},
};
extern "C" void func_80119884(CpuContext *);   // cModel::modelInit(bin, tpl)
extern "C" void func_8011B624(CpuContext *);   // ModInfoMgr.create(bin, tpl)
extern "C" void func_8011A628(CpuContext *);   // cModel::addModel(info)
extern "C" void func_8006386C(CpuContext *);   // setTevScaleGroup(1)
extern "C" void func_80066610(CpuContext *);   // cPlBody::setKnife(tampil)
extern "C" void func_8011A95C(CpuContext *);   // cModel::deleteModelInfo(info)
constexpr uint32_t kModInfoMgr = 0x8033B8F4u;

static uint32_t kar_isi(uint32_t n) { const uint32_t o = t32(kKarakter + n * 4); return o ? kKarakter + o : 0; }
// karakter pilihan, berkasnya sudah termuat; nullptr = Leon
static const Karakter *karakter() {
    static const Karakter *k; static bool dicoba;
    if (dicoba) return k;
    dicoba = true;
    for (const Karakter &x : kKarakterDaftar) if (!strcasecmp(config().character, x.nama)) k = &x;
    if (!k) { if (strcasecmp(config().character, "leon")) host_log("[karakter] \"%s\" tidak dikenal", config().character); return nullptr; }
    FILE *f = std::fopen((g_gameDir + k->berkas).c_str(), "rb");
    uint8_t h[0x40]; uint32_t n = 0;
    if (f && std::fread(h, 1, sizeof h, f) == sizeof h) n = mbe(h + 0x24);
    uint8_t *p = n && n <= kKarakterMaks ? mtulis(kKarakter, n) : nullptr;
    if (!p || std::fseek(f, 0x400, SEEK_SET) || std::fread(p, 1, n, f) != n) { host_log("[karakter] %s gagal dibaca (%u byte)", k->berkas, n); k = nullptr; }
    else host_log("[karakter] %s: %u byte dari %s", k->nama, n, k->berkas);
    if (f) std::fclose(f);
    return k;
}
// susunan berkas tiap karakter sedikit berbeda; nomor yang bukan model membuat perulangan kulit tak berujung
static bool kar_sah(uint32_t bin) { const uint32_t v = bin ? t32(bin + 0x3C) >> 16 : 0; return (v == 0x2001 || v == 0x2003) && t16(bin + 0x38); }
static uint32_t kar_buat(CpuContext *c, uint32_t pl, uint32_t bin, uint32_t tpl) {
    if (!kar_sah(bin) || !tpl) return 0;
    const uint32_t i = panggil(c, func_8011B624, kModInfoMgr, bin, tpl);
    if (i) panggil(c, func_8011A628, pl, i);
    return i;
}
static bool kar_tangan(CpuContext *c, bool kanan, uint32_t jenis);
static bool kar_model(CpuContext *c) {                  // pengganti cPlLeon::setModel
    const Karakter *k = karakter();
    if (!k) return false;
    const uint32_t pl = c->gpr[3], tubuh = t32(pl + 1976), leon = t32(t32(kPG) + 80);
    if (!tubuh || !panggil(c, func_80119884, pl, kar_isi(k->bagian[0].bin), kar_isi(k->bagian[0].tpl))) { host_log("[karakter] modelInit gagal"); return false; }
    auto tulis = [&](uint32_t o, uint32_t v) { MemoryInline::Write32Slow(tubuh + o, v); };
    tulis(8, 0); tulis(16, 0); tulis(36, 0); tulis(40, 0);
    for (int i = 1; i < 8 && k->bagian[i].bin; i++) {
        const Bagian &b = k->bagian[i];
        const uint32_t m = kar_buat(c, pl, kar_isi(b.bin), kar_isi(b.tpl));
        if (!m) { host_log("[karakter] bagian %u gagal", b.bin); continue; }
        if (b.peran == 'W') { tulis(16, m); tulis(8, kar_isi(b.bin)); }
        if (b.peran == 'K') tulis(36, m);
        if (b.peran == 'R') { tulis(40, m); MemoryInline::Write32Slow(m, t32(m) | 0x40); }
    }
    // pisau tetap milik Leon, disembunyikan sampai dipakai
    const uint32_t pisau = kar_buat(c, pl, leon + t32(leon + 0x0D * 4), leon + t32(leon + 5 * 4));
    tulis(44, pisau);
    if (pisau) panggil(c, func_80066610, tubuh, 0);
    panggil(c, func_8006386C, pl, 1);
    kar_tangan(c, true, 0); kar_tangan(c, false, 1);
    host_log("[karakter] model %s terpasang, %u tulang", k->nama, MemoryInline::Read8Slow(kar_isi(4) + 0x19));
    return true;
}
static bool kar_tangan(CpuContext *c, bool kanan, uint32_t jenis) {
    const Karakter *k = karakter();
    if (!k) return false;
    const uint32_t pl = c->gpr[3], tubuh = t32(pl + 1976), info = tubuh + (kanan ? 28 : 32), data = tubuh + (kanan ? 0 : 4);
    if (kanan && jenis == 11) return true;
    if (!kanan && jenis == 0x63) jenis = t32(tubuh + 52);
    if (jenis > 15) jenis = 1;                           // model tangan khusus Leon
    if (t32(info)) { panggil(c, func_8011A95C, pl, t32(info)); MemoryInline::Write32Slow(info, 0); MemoryInline::Write32Slow(data, 0); }
    if (!kanan) { MemoryInline::Write32Slow(tubuh + 52, t32(tubuh + 48)); MemoryInline::Write32Slow(tubuh + 48, jenis); }
    if (!k->tanganTpl) return true;
    const uint32_t leon = t32(t32(kPG) + 80), no = kanan ? (jenis == 1 ? k->genggam : k->kanan) : k->kiri[jenis > 5 ? 1 : jenis];
    uint32_t bin = no ? kar_isi(no) : 0, tpl = kar_isi(k->tanganTpl);
    if (!kar_sah(bin)) {
        tpl = leon + t32(leon + 0x11 * 4);
        bin = kanan ? (jenis == 1 ? t32(tubuh + 12) : leon + t32(leon + 0x12 * 4)) : leon + t32(leon + (0x14 + (jenis > 5 ? 1 : jenis)) * 4);
    }
    const uint32_t m = kar_buat(c, pl, bin, tpl);
    MemoryInline::Write32Slow(info, m); MemoryInline::Write32Slow(data, m ? bin : 0);
    return true;
}
