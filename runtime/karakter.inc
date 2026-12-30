// Cheat character: tubuh pemain diganti karakter lain, sedangkan di dalamnya tetap Leon (pl_type 0).
// Mengganti pl_type membuat game macet: cutscene hanya mendaftarkan model Leon bila pl_type 0 (Event::ExeBeginEvt), dan tabel
// berkas senjata karakter lain hampir kosong. Di sini gerakan, senjata, menu, dan cutscene tetap milik Leon; yang dibelokkan
// hanya sumber model di tiga fungsi: setModel, setRightHand, setLeftHand. 26 tulang pertama semua karakter manusia sama.
// Berkas karakter dibaca ke 3 MB teratas arena MEM2 (memory.cpp menurunkan batas arenanya). Tidak bisa lebih tinggi: game
// menganggap penunjuk mulai 0x933E0000 tidak sah. Disertakan dari hooks.inc.
constexpr uint32_t kKarakter = kArenaKarakter, kKarakterMaks = 0x933E0000u - kArenaKarakter;
struct Bagian { uint8_t bin, tpl; char peran; };        // B tubuh, K kepala, W wajah (bisa berubah raut), R rambut, + tambahan
enum : uint8_t { KAIN_DIAM, KAIN_ADA, KAIN_ADA2, KAIN_LUIS, KAIN_ASHLEY };
struct Karakter {
    const char *nama, *berkas;
    Bagian bagian[8];
    uint8_t tanganTpl, kanan, genggam, genggamTpl, kiri[6]; // tanganTpl 0 = tangan sudah menyatu dengan tubuh
                                                        // genggam 0 = kerangka tangannya persis Leon: bentuk tangan milik Leon dan senjata,
                                                        // khusus tiap senjata, dengan gambar kulit karakter itu sendiri
    uint8_t kain, kostum;                               // perhitungan kain di main.dol; kostum hanya dipakai kain Ashley
    uint8_t jari;                                       // tangan menyatu dengan tulang jari: nomor tulang jempol kanan (15 tulang per tangan)
};
#define KIRI_ASHLEY {0x14, 0x15, 0x15, 0x15, 0x15, 0x15}
#define KIRI_ADA {0x12, 0x13, 0x14, 0x14, 0x15, 0x13}
static const Karakter kKarakterDaftar[] = {
    {"ada", "/Em/pl02.das", {{4, 5, 'B'}, {6, 7, 'W'}, {9, 10, 'R'}, {11, 5, '+'}}, 0, 0, 0, 0, {}, KAIN_ADA, 0, 34},
    {"ada2", "/Em/pl16.das", {{4, 5, 'B'}, {6, 7, 'K'}, {8, 7, 'W'}, {9, 10, 'R'}}, 0x10, 0x11, 0x18, 0x10, KIRI_ADA, KAIN_ADA2, 0, 0},
    {"ada3", "/Em/pl0b.das", {{4, 5, 'B'}, {6, 7, 'K'}, {8, 7, 'W'}, {9, 10, 'R'}}, 5, 0x11, 0x18, 0x10, KIRI_ADA, KAIN_ADA2, 0, 0},
    {"ada4", "/Em/pl0c.das", {{4, 5, 'B'}, {6, 7, 'K'}, {8, 7, 'W'}, {9, 10, 'R'}}, 5, 0x11, 0x18, 0x10, KIRI_ADA, KAIN_ADA2, 0, 0},
    {"ashley", "/Em/pl01.das", {{4, 5, 'B'}, {7, 9, 'W'}, {6, 11, 'K'}, {8, 5, 'R'}, {10, 5, '+'}}, 5, 0x11, 0x12, 5, KIRI_ASHLEY, KAIN_ASHLEY, 0, 0},
    {"ashley2", "/Em/pl05.das", {{4, 5, 'B'}, {7, 9, 'W'}, {6, 11, 'K'}, {8, 5, 'R'}, {10, 5, '+'}}, 5, 0x11, 0x12, 5, KIRI_ASHLEY, KAIN_ASHLEY, 1, 0},
    {"ashley3", "/Em/pl17.das", {{4, 5, 'B'}, {8, 11, '+'}}, 5, 0x11, 0x12, 5, KIRI_ASHLEY, KAIN_DIAM, 0, 0},
    {"luis", "/Em/pl14.das", {{4, 5, 'B'}, {6, 7, 'K'}, {8, 7, 'W'}, {9, 5, 'R'}}, 5, 0x0A, 0x0A, 5, {0x0B, 0x0B, 0x0B, 0x0B, 0x0B, 0x0B}, KAIN_LUIS, 0, 0},
    {"hunk", "/Em/pl06.das", {{4, 5, 'B'}, {6, 7, 'K'}}, 0x11, 0x12, 0, 0, {}, KAIN_DIAM, 0, 0},
    {"wesker", "/Em/pl0d.das", {{4, 5, 'B'}, {10, 5, '+'}, {8, 7, 'W'}, {6, 7, 'K'}}, 0x11, 0x12, 0, 0, {}, KAIN_DIAM, 0, 0},
    {"krauser", "/Em/pl0a.das", {{4, 5, 'B'}, {6, 7, 'W'}, {8, 9, '+'}, {0x0E, 0x0F, '+'}}, 0x11, 0x12, 0, 0, {}, KAIN_DIAM, 0, 0},
    {"leon2", "/Em/pl08.das", {{4, 5, 'B'}, {10, 5, '+'}, {8, 7, 'W'}, {6, 7, 'K'}, {9, 7, 'R'}, {0x10, 5, '+'}}, 0x11, 0x12, 0, 0, {}, KAIN_DIAM, 0, 0},
    {"leon3", "/Em/pl09.das", {{4, 5, 'B'}, {10, 5, '+'}, {8, 7, 'W'}, {6, 7, 'K'}, {9, 7, 'R'}, {0x10, 5, '+'}}, 0x11, 0x12, 0, 0, {}, KAIN_DIAM, 0, 0},
    {"police", "/Em/pl07.das", {{4, 6, 'B'}, {5, 6, 'W'}}, 0, 0, 0, 0, {}, KAIN_DIAM, 0, 34},
    {"police2", "/Em/pl07.das", {{7, 9, 'B'}, {8, 9, 'W'}}, 0, 0, 0, 0, {}, KAIN_DIAM, 0, 34},
#ifndef __SWITCH__
    {"x12", "/Em/pl12.das", {{4, 5, 'B'}}, 0},
#endif
};
extern "C" void func_80119884(CpuContext *);   // cModel::modelInit(bin, tpl)
extern "C" void func_8011B624(CpuContext *);   // ModInfoMgr.create(bin, tpl)
extern "C" void func_8011A628(CpuContext *);   // cModel::addModel(info)
extern "C" void func_8006386C(CpuContext *);   // setTevScaleGroup(1)
extern "C" void func_80066610(CpuContext *);   // cPlBody::setKnife(tampil)
extern "C" void func_8011A95C(CpuContext *);   // cModel::deleteModelInfo(info)
constexpr uint32_t kModInfoMgr = 0x8033B8F4u;

static uint32_t kar_isi(uint32_t n) { const uint32_t o = t32(kKarakter + n * 4); return o ? kKarakter + o : 0; }
// ruang sisa sesudah berkas karakter: 256 byte untuk daftar gambar, lalu salinan pisau
static uint32_t g_karSisa;
static const Karakter *kar_muat(const char *nama) {
    const Karakter *k = nullptr;
    for (const Karakter &x : kKarakterDaftar) if (!strcasecmp(nama, x.nama)) k = &x;
    if (!k) { if (strcasecmp(nama, "leon")) host_log("[karakter] \"%s\" tidak dikenal", nama); return nullptr; }
    FILE *f = std::fopen((g_gameDir + k->berkas).c_str(), "rb");
    uint8_t h[0x40]; uint32_t n = 0;
    if (f && std::fread(h, 1, sizeof h, f) == sizeof h) n = mbe(h + 0x24);
    uint8_t *p = n && n <= kKarakterMaks ? mtulis(kKarakter, n) : nullptr;
    if (!p || std::fseek(f, 0x400, SEEK_SET) || std::fread(p, 1, n, f) != n) { host_log("[karakter] %s gagal dibaca (%u byte)", k->berkas, n); k = nullptr; }
    else { g_karSisa = (kKarakter + n + 31) & ~31u; if (g_karSisa + 0x2000 > 0x933E0000u) g_karSisa = 0; host_log("[karakter] %s: %u byte dari %s", k->nama, n, k->berkas); }
    if (f) std::fclose(f);
    return k;
}
// karakter pilihan, berkasnya sudah termuat; nullptr = Leon
static const Karakter *g_karakter; static bool g_karakterDicoba;
static const Karakter *karakter() {
    if (!g_karakterDicoba) { g_karakterDicoba = true; g_karakter = kar_muat(config().character); }
    return g_karakter;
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
// Gambar tangan karakter kadang hanya satu, sedangkan model tangan Leon meminta dua. Susunan titik gambarnya sama,
// jadi yang kurang diisi gambar yang ada.
static uint32_t kar_tpl(uint32_t tpl, uint32_t perlu) {
    const uint32_t n = t32(tpl + 4);
    if (n >= perlu || !n || perlu > 16 || !g_karSisa) return tpl;
    uint32_t daftar = t32(tpl + 8); const bool jadi = daftar & 0x80000000u;
    if (!jadi) {                                         // belum pernah dipakai: ubah selisih menjadi alamat seperti calcTplAddr
        daftar += tpl; MemoryInline::Write32Slow(tpl + 8, daftar);
        for (uint32_t i = 0; i < n; i++) if (uint32_t h = t32(daftar + i * 8)) {
            h += tpl; MemoryInline::Write32Slow(daftar + i * 8, h);
            if (!MemoryInline::Read8Slow(h + 35)) { MemoryInline::Write32Slow(h + 8, t32(h + 8) + tpl); MemoryInline::Write8Slow(h + 35, 1); }
        }
    }
    MemoryInline::Write32Slow(g_karSisa, t32(tpl)); MemoryInline::Write32Slow(g_karSisa + 4, perlu); MemoryInline::Write32Slow(g_karSisa + 8, g_karSisa + 16);
    for (uint32_t i = 0; i < perlu * 2; i++) MemoryInline::Write32Slow(g_karSisa + 16 + i * 4, t32(daftar + (i / 2 < n ? i / 2 : n - 1) * 8 + (i & 1) * 4));
    return g_karSisa;
}
// Letak tulang tangan kanan pada pose dasar
static void kar_dasar(uint32_t bin, float *v) {
    const uint32_t o = t32(bin), tulang = o & 0x80000000u ? o : bin + o;
    v[0] = v[1] = v[2] = 0;
    for (uint32_t i = 10; i < 26; i = MemoryInline::Read8Slow(tulang + i * 16 + 1)) for (int k = 0; k < 3; k++) v[k] += tf(tulang + i * 16 + 4 + k * 4);
}
// Pisau Leon dibuat untuk letak tangan Leon; pada tubuh yang lebih kecil titiknya digeser supaya tetap di genggaman.
static uint32_t kar_pisau(uint32_t pisau, uint32_t tubuhLeon, uint32_t tubuhSendiri) {
    float a[3], b[3]; kar_dasar(tubuhLeon, a); kar_dasar(tubuhSendiri, b);
    const uint32_t n = t16(pisau + 0x38), baru = g_karSisa + 256;
    if ((std::fabs(a[0] - b[0]) < 1 && std::fabs(a[1] - b[1]) < 1) || !g_karSisa || baru + 0x80 + n * 8 > 0x933E0000u) return pisau;
    for (uint32_t i = 0; i < 0x80; i += 4) MemoryInline::Write32Slow(baru + i, t32(pisau + i));
    for (uint32_t o : {0x00u, 0x0Cu, 0x10u, 0x14u, 0x1Cu, 0x30u, 0x34u, 0x40u, 0x44u})
        if (const uint32_t v = t32(pisau + o); v && !(v & 0x80000000u) && !(o >= 0x40 && t32(pisau + 0x3C) <= 0x20030817u)) MemoryInline::Write32Slow(baru + o, pisau + v);
    const uint32_t dari = t32(baru + 0x30); const float skala = float(1u << MemoryInline::Read8Slow(pisau + 0x28));
    for (uint32_t i = 0; i < n; i++) {
        for (uint32_t k = 0; k < 3; k++) MemoryInline::Write16Slow(baru + 0x80 + i * 8 + k * 2, uint16_t(int16_t(std::lround(float(int16_t(t16(dari + i * 8 + k * 2))) + (b[k] - a[k]) * skala))));
        MemoryInline::Write16Slow(baru + 0x86 + i * 8, t16(dari + i * 8 + 6));
    }
    MemoryInline::Write32Slow(baru + 0x30, baru + 0x80);
    return baru;
}
static uint32_t kar_tulang(uint32_t pl, int n) { uint32_t p = t32(pl + 244); while (p && n--) p = t32(p + 244); return p; }   // cModel::getPartsPtr
// Gerakan Leon mengangkat pinggul 1140 mm. Karakter yang lebih pendek melayang, jadi selisihnya dibagi ke paha dan betis.
// Hanya letak tulangnya; pose dasar kulit (lt_inv_mat) tetap, sehingga modelnya memanjang halus sekitar 1-4%.
static void kar_kaki(uint32_t pl, uint32_t bin) {
    const uint32_t o = t32(bin), tulang = o & 0x80000000u ? o : bin + o;     // modelInit mengubah selisih menjadi alamat
    const float beda = 1140.0f - tf(tulang + 8);
    if (!(beda > 0.5f && beda < 120.0f)) return;
    for (int n : {19, 20, 23, 24}) if (const uint32_t p = kar_tulang(pl, n)) tsf(p + 0x98, tf(p + 0x98) - beda * 0.5f);
}
// tangan yang menyatu dengan tubuh tidak punya model kepalan: tulang jarinya ditekuk
static void kar_jari(uint32_t pl, int awal, float tekuk) {
    for (int i = 0; i < 15; i++) if (const uint32_t p = kar_tulang(pl, awal + i)) tsf(p + 0xA8, i < 3 ? tekuk * 0.3f : tekuk);
}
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
    const uint32_t pisau = kar_buat(c, pl, kar_pisau(leon + t32(leon + 0x0D * 4), leon + t32(leon + 4 * 4), kar_isi(k->bagian[0].bin)), leon + t32(leon + 5 * 4));
    tulis(44, pisau);
    if (pisau) panggil(c, func_80066610, tubuh, 0);
    panggil(c, func_8006386C, pl, 1);
    kar_tangan(c, true, 0); kar_tangan(c, false, 1);
    kar_kaki(pl, kar_isi(k->bagian[0].bin));
    host_log("[karakter] model %s terpasang, %u tulang", k->nama, MemoryInline::Read8Slow(kar_isi(k->bagian[0].bin) + 0x19));
    return true;
}
static bool kar_tangan(CpuContext *c, bool kanan, uint32_t jenis) {
    const Karakter *k = karakter();
    if (!k) return false;
    const uint32_t pl = c->gpr[3], tubuh = t32(pl + 1976), info = tubuh + (kanan ? 28 : 32), data = tubuh + (kanan ? 0 : 4);
    if (kanan && jenis == 11) return true;
    if (!kanan && jenis == 0x63) jenis = t32(tubuh + 52);
    const uint32_t khusus = jenis > 15 ? jenis : 0;      // alamat model tangan khusus senjata itu
    if (t32(info)) { panggil(c, func_8011A95C, pl, t32(info)); MemoryInline::Write32Slow(info, 0); MemoryInline::Write32Slow(data, 0); }
    if (!kanan) { MemoryInline::Write32Slow(tubuh + 52, t32(tubuh + 48)); MemoryInline::Write32Slow(tubuh + 48, jenis); }
    if (khusus) jenis = 1;
    if (k->jari) kar_jari(pl, k->jari + (kanan ? 0 : 15), kanan ? (jenis == 1 ? 1.0f : 0.25f) : (jenis ? -0.9f : -0.25f));
    if (!k->tanganTpl) return true;
    const uint32_t leon = t32(t32(kPG) + 80), senjata = t32(tubuh + 12);
    auto isi_leon = [&](uint32_t n) { return leon + t32(leon + n * 4); };
    uint32_t bin, tpl;
    if (!k->genggam) {                                   // bentuk milik Leon atau senjata, gambar kulit sendiri
        bin = kanan ? (jenis == 1 ? senjata : isi_leon(0x12)) : khusus ? khusus : isi_leon(0x14 + (jenis > 5 ? 1 : jenis));
        if (!kar_sah(bin)) bin = isi_leon(kanan ? 0x12 : 0x14);
        tpl = kar_tpl(kar_isi(k->tanganTpl), t32(bin + 0x24));
    } else if (kanan) {
        const bool kepal = jenis == 1 && senjata != isi_leon(0x12);     // tanpa senjata: tangan terbuka
        bin = kar_isi(kepal ? k->genggam : k->kanan); tpl = kar_isi(kepal ? k->genggamTpl : k->tanganTpl);
    } else { bin = kar_isi(k->kiri[khusus ? 4 : jenis > 5 ? 1 : jenis]); tpl = kar_isi(k->tanganTpl); }
    const uint32_t m = kar_buat(c, pl, bin, tpl);
    if (!m) host_log("[karakter] tangan %s %u gagal", kanan ? "kanan" : "kiri", jenis);
    MemoryInline::Write32Slow(info, m); MemoryInline::Write32Slow(data, m ? bin : 0);
    return true;
}

// Kain dan rambut: perhitungannya sudah ada di main.dol (dipakai game untuk cutscene dan Ashley), tinggal dipanggil untuk pemain.
// Tiga ruang kerja CLOTH_INFO milik Leon (r4-r6) dipakai karena ukurannya sama dan Leon tidak memakainya.
extern "C" void func_80135894(CpuContext *); extern "C" void func_801358D8(CpuContext *);   // PlClothSetAda / MoveAda
extern "C" void func_8013692C(CpuContext *); extern "C" void func_80136A08(CpuContext *);   // rambut Ada versi pemain
extern "C" void func_80135858(CpuContext *); extern "C" void func_8013585C(CpuContext *);   // Luis
extern "C" void func_801356F0(CpuContext *); extern "C" void func_8013579C(CpuContext *);   // Ashley
static bool kar_kain(CpuContext *c, bool pasang) {
    const Karakter *k = karakter();
    if (!k) return false;
    constexpr uint32_t A = 0x8034D068u, B = A + 96, C = B + 96;
    const uint32_t pl = c->gpr[3], g = t32(kPG);
    switch (k->kain) {
    case KAIN_ADA:  if (pasang) panggil(c, func_80135894, pl, A, B, C, 0); else panggil(c, func_801358D8, pl, A, B, C); break;
    case KAIN_ADA2: if (pasang) panggil(c, func_8013692C, pl, C); else panggil(c, func_80136A08, pl, C); break;
    case KAIN_LUIS: if (pasang) panggil(c, func_80135858, pl, A); else panggil(c, func_8013585C, pl, A); break;
    case KAIN_ASHLEY: {
        const uint8_t asli = MemoryInline::Read8Slow(g + 20427);
        MemoryInline::Write8Slow(g + 20427, k->kostum);
        if (pasang) panggil(c, func_801356F0, pl, A, B, C, 0); else panggil(c, func_8013579C, pl, A, B, C);
        MemoryInline::Write8Slow(g + 20427, asli);
        break; }
    }
    if (!pasang) MemoryInline::Write32Slow(pl, t32(pl) & ~0x00E00000u);
    return true;
}
#ifndef __SWITCH__
// perintah skrip "karakter NAMA": ganti di tengah permainan, hanya untuk pengujian
extern "C" void __wrap_func_800668B8(CpuContext *c);
// g_simSenjata: // perintah skrip "senjata ID": pasang senjata seperti sesudah menutup inventaris
extern "C" void func_80036A40(CpuContext *); extern "C" void func_80036A84(CpuContext *);   // nomor dan jenis senjata dari nomor barang
extern "C" void func_80138C94(CpuContext *); extern "C" void func_80138F78(CpuContext *); extern "C" void func_80138F94(CpuContext *);   // weaponRelease/Load/Init
static void kar_sim_senjata(CpuContext *c) {
    if (!g_simSenjata) return;
    const uint32_t id = uint32_t(g_simSenjata), pl = c->gpr[3], kini = t32(kItemMgr + 12); g_simSenjata = 0;
    static uint32_t butir, tanda;                       // granat dan roket habis sekali pakai: butirnya dihidupkan lagi
    if (kini) { butir = kini; tanda = MemoryInline::Read8Slow(kini + 4); }
    if (!butir) { host_log("[skrip] tidak ada butir terpasang"); return; }
    MemoryInline::Write8Slow(butir + 4, uint8_t(tanda));
    MemoryInline::Write16Slow(butir, uint16_t(id)); MemoryInline::Write16Slow(butir + 2, 1); MemoryInline::Write16Slow(butir + 6, 0);
    MemoryInline::Write16Slow(butir + 8, uint16_t(panggil(c, func_80036B1C, id, 1) & 0x1FFF));
    panggil(c, func_800357B8, kItemMgr, butir);
    const uint32_t no = panggil(c, func_80036A40, id) & 0xFF, jenis = panggil(c, func_80036A84, id) & 0xFF;
    host_log("[skrip] senjata 0x%02X nomor %u jenis %u", id, no, jenis);
    panggil(c, func_80138C94, pl); panggil(c, func_80138F78, pl, no, jenis); panggil(c, func_80138F94, pl);
    host_log("[skrip] senjata terpasang");
}
static void kar_sim(CpuContext *c) {
    kar_sim_senjata(c);
    if (!g_simKarakter[0]) return;
    const uint32_t pl = c->gpr[3], tubuh = t32(pl + 1976);
    for (uint32_t o : {0u, 4u, 16u, 28u, 32u, 36u, 40u, 44u}) MemoryInline::Write32Slow(tubuh + o, 0);
    g_karakter = kar_muat(g_simKarakter); g_simKarakter[0] = 0;
    panggil(c, __wrap_func_800668B8, pl);
    c->gpr[3] = pl; kar_kain(c, true); c->gpr[3] = pl;
}
#endif
