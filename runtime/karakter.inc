// Cheat character: tubuh pemain diganti karakter lain, sedangkan di dalamnya tetap Leon (pl_type 0).
// Mengganti pl_type membuat game macet: cutscene hanya mendaftarkan model Leon bila pl_type 0 (Event::ExeBeginEvt), dan tabel
// berkas senjata karakter lain hampir kosong. Di sini gerakan, senjata, dan menu tetap milik Leon; yang dibelokkan
// hanya sumber model di tiga fungsi: setModel, setRightHand, setLeftHand. 26 tulang pertama semua karakter manusia sama.
// Berkas karakter dibaca ke ruang 3 MB sesudah modul REL, di luar RAM Wii. Jangan memakai MEM2: game membaginya dengan alamat
// tetap tanpa bertanya batas arena (80115BCC); heap 5 = 0x92C1FB00-0x932E0000 dipakai pemutar film. Dulu ditaruh di 0x930E0000
// dan tertimpa film pembuka: New Game macet di Switch. Game menganggap penunjuk 0x80000000-0x933DFFFF sah. Disertakan dari hooks.inc.
constexpr uint32_t kKarakter = kModulUjung, kKarakterMaks = kRuangKarakter, kKarakterUjung = kKarakter + kKarakterMaks;
constexpr uint32_t kPPL = 0x8043DEA0u;                 // pPL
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
    uint8_t tipe;                                       // pl_type karakter ini di Mercenaries, untuk jurusnya: 2 Ada, 3 HUNK, 4 Krauser, 5 Wesker; 0 = Leon
    uint8_t leher, putus, putusTpl;                     // potongan leher dan kepala untuk adegan terpenggal; 0 = kepalanya tetap terpasang
};
#define KIRI_ASHLEY {0x14, 0x15, 0x15, 0x15, 0x15, 0x15}
#define KIRI_ADA {0x12, 0x13, 0x14, 0x14, 0x15, 0x13}
static const Karakter kKarakterDaftar[] = {
    {"ada", "/Em/pl02.das", {{4, 5, 'B'}, {6, 7, 'W'}, {9, 10, 'R'}, {11, 5, '+'}}, 0, 0, 0, 0, {}, KAIN_ADA, 0, 34, 2},
    {"ada2", "/Em/pl16.das", {{4, 5, 'B'}, {6, 7, 'K'}, {8, 7, 'W'}, {9, 10, 'R'}}, 0x10, 0x11, 0x18, 0x10, KIRI_ADA, KAIN_ADA2, 0, 0, 2, 0x0B, 0x0C, 0x0D},
    {"ada3", "/Em/pl0b.das", {{4, 5, 'B'}, {6, 7, 'K'}, {8, 7, 'W'}, {9, 10, 'R'}}, 5, 0x11, 0x18, 0x10, KIRI_ADA, KAIN_ADA2, 0, 0, 2, 0x0B, 0x0C, 0x0D},
    {"ada4", "/Em/pl0c.das", {{4, 5, 'B'}, {6, 7, 'K'}, {8, 7, 'W'}, {9, 10, 'R'}}, 5, 0x11, 0x18, 0x10, KIRI_ADA, KAIN_ADA2, 0, 0, 2, 0x0B, 0x0C, 0x0D},
    {"ashley", "/Em/pl01.das", {{4, 5, 'B'}, {7, 9, 'W'}, {6, 11, 'K'}, {8, 5, 'R'}, {10, 5, '+'}}, 5, 0x11, 0x12, 5, KIRI_ASHLEY, KAIN_ASHLEY, 0, 0},
    {"ashley2", "/Em/pl05.das", {{4, 5, 'B'}, {7, 9, 'W'}, {6, 11, 'K'}, {8, 5, 'R'}, {10, 5, '+'}}, 5, 0x11, 0x12, 5, KIRI_ASHLEY, KAIN_ASHLEY, 1, 0},
    {"ashley3", "/Em/pl17.das", {{4, 5, 'B'}, {8, 11, '+'}}, 5, 0x11, 0x12, 5, KIRI_ASHLEY, KAIN_DIAM, 0, 0},
    {"luis", "/Em/pl14.das", {{4, 5, 'B'}, {6, 7, 'K'}, {8, 7, 'W'}, {9, 5, 'R'}}, 5, 0x0A, 0x0A, 5, {0x0B, 0x0B, 0x0B, 0x0B, 0x0B, 0x0B}, KAIN_LUIS, 0, 0},
    {"hunk", "/Em/pl06.das", {{4, 5, 'B'}, {6, 7, 'K'}}, 0x11, 0x12, 0, 0, {}, KAIN_DIAM, 0, 0, 3, 0x0B, 0x0C, 7},
    {"wesker", "/Em/pl0d.das", {{4, 5, 'B'}, {10, 5, '+'}, {8, 7, 'W'}, {6, 7, 'K'}}, 0x11, 0x12, 0, 0, {}, KAIN_DIAM, 0, 0, 5, 0x0B, 0x0C, 7},
    {"krauser", "/Em/pl0a.das", {{4, 5, 'B'}, {6, 7, 'W'}, {8, 9, '+'}, {0x0E, 0x0F, '+'}}, 0x11, 0x12, 0, 0, {}, KAIN_DIAM, 0, 0, 4, 0x0B, 0x0C, 7},
    {"leon2", "/Em/pl08.das", {{4, 5, 'B'}, {10, 5, '+'}, {8, 7, 'W'}, {6, 7, 'K'}, {9, 7, 'R'}, {0x10, 5, '+'}}, 0x11, 0x12, 0, 0, {}, KAIN_DIAM, 0, 0, 0, 0x0B, 0x0C, 7},
    {"leon3", "/Em/pl09.das", {{4, 5, 'B'}, {10, 5, '+'}, {8, 7, 'W'}, {6, 7, 'K'}, {9, 7, 'R'}, {0x10, 5, '+'}}, 0x11, 0x12, 0, 0, {}, KAIN_DIAM, 0, 0, 0, 0x0B, 0x0C, 7},
    {"police", "/Em/pl07.das", {{4, 6, 'B'}, {5, 2, 'W'}}, 0, 0, 0, 0, {}, KAIN_DIAM, 0, 34},
    {"police2", "/Em/pl07.das", {{7, 9, 'B'}, {8, 2, 'W'}}, 0, 0, 0, 0, {}, KAIN_DIAM, 0, 34},
#ifndef __SWITCH__
    {"x12", "/Em/pl12.das", {{4, 5, 'B'}}, 0},
#endif
};
extern "C" void func_80119884(CpuContext *);   // cModel::modelInit(bin, tpl)
extern "C" void func_8011B624(CpuContext *);   // ModInfoMgr.create(bin, tpl)
extern "C" void func_8011A628(CpuContext *);   // cModel::addModel(info)
extern "C" void func_800F771C(CpuContext *);   // EventMgr::GetEvt(nama, &evt)
extern "C" void func_8006386C(CpuContext *);   // setTevScaleGroup(1)
extern "C" void func_80066610(CpuContext *);   // cPlBody::setKnife(tampil)
extern "C" void func_8011A95C(CpuContext *);   // cModel::deleteModelInfo(info)
constexpr uint32_t kModInfoMgr = 0x8033B8F4u;

static uint32_t kar_isi(uint32_t n) { const uint32_t o = t32(kKarakter + n * 4); return o ? kKarakter + o : 0; }
// ruang sisa sesudah berkas karakter: 256 byte untuk daftar gambar, lalu salinan pisau
static uint32_t g_karSisa;
static void kar_jurus_muat(const Karakter *k);
// berkas polisi tidak memuat gambar wajahnya; gambar itu ada di cutscene r100 (ev0701.tpl dan ev0701a.tpl). Disalin ke ujung berkas
// karakter dan dicatat sebagai isi nomor 2, yang kosong di semua berkas. Mengembalikan panjang tambahannya.
static uint32_t kar_wajah(const char *evd, uint32_t letak, uint32_t n) {
    FILE *f = std::fopen((g_gameDir + "/Evd/" + evd).c_str(), "rb");
    uint8_t h[0x400]; uint32_t ujung = 0;
    if (f && !std::fseek(f, letak, SEEK_SET) && std::fread(h, 1, sizeof h, f) == sizeof h && mbe(h) == 0x20AF30 && mbe(h + 4) <= 16)
        for (uint32_t i = 0; i < mbe(h + 4); i++) {
            const uint32_t a = mbe(h + 8) + i * 8, g = a + 4 <= sizeof h ? mbe(h + a) : sizeof h;
            if (g + 12 > sizeof h) { ujung = 0; break; }
            const uint32_t luas = (mbe(h + g) >> 16) * (mbe(h + g) & 0xFFFF), jenis = mbe(h + g + 4);
            ujung = std::max(ujung, mbe(h + g + 8) + luas * (jenis == 14 || jenis == 0 ? 1 : 4) / (jenis == 14 || jenis == 0 ? 2 : 1));
        }
    n = (n + 31) & ~31u;
    uint8_t *p = ujung && ujung < 0x80000 && n + ujung + 0x2000 <= kKarakterMaks ? mtulis(kKarakter + n, ujung) : nullptr;
    const bool ok = p && !std::fseek(f, letak, SEEK_SET) && std::fread(p, 1, ujung, f) == ujung;
    if (ok) { uint8_t *t = p + mbe(p + 8) + (mbe(p + 4) - 3) * 8; std::rotate(t, t + 8, t + 24); }    // cutscene: wajah, rambut, tembus rambut; model ini: wajah terakhir
    if (f) std::fclose(f);
    host_log("[karakter] gambar wajah dari %s: %u byte", evd, ok ? ujung : 0);
    MemoryInline::Write32Slow(kKarakter + 8, ok ? n : t32(kKarakter + (letak == 0x1B3C0 ? 6 : 9) * 4));
    return ok ? n + ujung : 0;
}
static const Karakter *kar_muat(const char *nama) {
    const Karakter *k = nullptr;
    for (const Karakter &x : kKarakterDaftar) if (!strcasecmp(nama, x.nama)) k = &x;
    if (!k) { if (strcasecmp(nama, "leon")) host_log("[karakter] \"%s\" tidak dikenal", nama); return nullptr; }
    FILE *f = std::fopen((g_gameDir + k->berkas).c_str(), "rb");
    uint8_t h[0x40]; uint32_t n = 0;
    if (f && std::fread(h, 1, sizeof h, f) == sizeof h) n = mbe(h + 0x24);
    uint8_t *p = n && n <= kKarakterMaks ? mtulis(kKarakter, n) : nullptr;
    if (!p || std::fseek(f, 0x400, SEEK_SET) || std::fread(p, 1, n, f) != n) { host_log("[karakter] %s gagal dibaca (%u byte)", k->berkas, n); k = nullptr; }
    else {
        if (!strcmp(k->nama, "police")) n = std::max(n, kar_wajah("r100s44.evd", 0x1B3C0, n));
        if (!strcmp(k->nama, "police2")) n = std::max(n, kar_wajah("r100s41.evd", 0x723E0, n));
        g_karSisa = (kKarakter + n + 31) & ~31u; if (g_karSisa + 0x2000 > kKarakterUjung) g_karSisa = 0; host_log("[karakter] %s: %u byte dari %s", k->nama, n, k->berkas); }
    if (f) std::fclose(f);
    kar_jurus_muat(k);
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
// Letak satu tulang (10 = tangan kanan) pada pose dasar
static void kar_dasar(uint32_t bin, float *v, uint32_t awal = 10) {
    const uint32_t o = t32(bin), tulang = o & 0x80000000u ? o : bin + o;
    v[0] = v[1] = v[2] = 0;
    for (uint32_t i = awal; i < 26; i = MemoryInline::Read8Slow(tulang + i * 16 + 1)) for (int k = 0; k < 3; k++) v[k] += tf(tulang + i * 16 + 4 + k * 4);
}
// Pisau Leon dibuat untuk letak tangan Leon; pada tubuh yang lebih kecil titiknya digeser supaya tetap di genggaman.
static uint32_t kar_pisau(uint32_t pisau, uint32_t tubuhLeon, uint32_t tubuhSendiri, uint32_t awal = 10, uint32_t tempat = 256) {
    float a[3], b[3]; kar_dasar(tubuhLeon, a, awal); kar_dasar(tubuhSendiri, b, awal);
    const uint32_t n = t16(pisau + 0x38), baru = g_karSisa + tempat;
    if ((std::fabs(a[0] - b[0]) < 1 && std::fabs(a[1] - b[1]) < 1) || !g_karSisa || baru + 0x80 + n * 8 > kKarakterUjung) return pisau;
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
// Senjata menempel ke tulang 10 pada jarak yang pas untuk telapak Leon. Telapak Ada dan Ashley lebih kecil, sehingga gagangnya
// jatuh di luar kepalan. Tulang 10 digeser ke arah pergelangan; kulit dan tulang jarinya dibalas supaya bentuk tangannya tetap.
static void kar_telapak(uint32_t pl, uint32_t bin) {
    const uint32_t o = t32(bin), tulang = o & 0x80000000u ? o : bin + o, p = kar_tulang(pl, 10);
    const float beda = 1140.0f - tf(tulang + 8);
    if (!p || beda < 5.0f) return;
    const float d[3] = {beda > 30.0f ? 30.0f : 24.0f, beda > 30.0f ? 6.0f : 0.0f, beda > 30.0f ? 0.0f : -8.0f};
    for (uint32_t j = 0; j < 3; j++) {
        tsf(p + 0x94 + j * 4, tf(p + 0x94 + j * 4) + d[j]);
        tsf(p + 0x104 + j * 16, tf(p + 0x104 + j * 16) - d[j]);      // lt_inv_mat, kolom geser
    }
    for (uint32_t q = t32(pl + 244); q; q = t32(q + 244)) if (t32(q + 0x6C) == p) for (uint32_t j = 0; j < 3; j++) tsf(q + 0x94 + j * 4, tf(q + 0x94 + j * 4) - d[j]);
}
// Pegangan musuh dipatok ke leher Leon. Selama musuh memegang karakter lain, kedua lengan musuh digeser sejauh selisih lehernya dengan letak
// leher Leon dalam pose yang sama, perlahan supaya tidak melompat. Tangan musuh diletakkan oleh inverse kinematics, jadi yang digeser
// matriks akhir lengannya (kar_cekik_matriks); naskah gerakan dan data musuh tidak berubah. Berlaku untuk semua musuh berangka manusia lewat penunjuk pEmCatch.
// Tulang (cCoord): +0x0C matriks dunia, +0x3C matriks terhadap induk, +0x6C induk, +0x94 letak terhadap induk.
static float g_karPinggul;                              // kaki karakter lebih pendek dari kaki Leon sebanyak ini (Ashley 32 mm, Ada 3 mm)
static void kar_ukur() {                                // panjang kaki dari pose dasar: tulang 18 sampai 20
    const Karakter *k = karakter(); const uint32_t lb = t32(t32(kPG) + 80); g_karPinggul = 0;
    if (!k || !lb) return;
    auto kaki = [](uint32_t bin) { const uint32_t o = t32(bin), b = o & 0x80000000u ? o : bin + o; float y = 0; for (int i = 18; i <= 20; i++) y -= tf(b + uint32_t(i) * 16 + 8); return y; };
    g_karPinggul = std::clamp(kaki(lb + t32(lb + 4 * 4)) - kaki(kar_isi(k->bagian[0].bin)), 0.0f, 100.0f);
}
static float kar_turun(uint32_t m) {                    // pinggul mengikuti gerakan Leon; tanpa ini kaki yang lebih pendek melayang
    const uint32_t p = kar_tulang(m, 0);
    return p ? g_karPinggul * std::clamp(tf(p + 0x58) / 1140.0f, 0.0f, 1.0f) : 0;
}
static uint32_t g_cekikMusuh; static float g_cekikGeser[3], g_cekikKuat;     // geseran dalam koordinat dunia
static void kar_cekik(uint32_t pl) {
    constexpr uint32_t kPemegang = 0x3BC;                // cEm::pEmCatch, diisi EmCatchPLSet dan SetPlDamage di kedua pihak
    const Karakter *k = karakter();
    uint32_t em = k && MemoryInline::Read8Slow(pl + 0xFC) == 4 ? t32(pl + kPemegang) : 0;
    if (em && (em == pl || !(t32(em) & 1) || t32(em + kPemegang) != pl)) em = 0;
    if (!em) { if (g_cekikMusuh && (g_cekikKuat -= 0.15f) <= 0) g_cekikMusuh = 0; return; }
    const uint32_t dada = kar_tulang(em, 2), kanan = kar_tulang(em, 5), kiri = kar_tulang(em, 11);
    if (!kanan || !kiri || t32(kanan + 0x6C) != dada || t32(kiri + 0x6C) != dada || std::fabs(tf(kanan + 0x94) + tf(kiri + 0x94)) > 5.0f) return;     // bukan rangka manusia
    if (g_cekikMusuh != em) { g_cekikMusuh = em; g_cekikKuat = 0; }
    g_cekikKuat = std::min(g_cekikKuat + 0.15f, 1.0f);
    const uint32_t lb = t32(t32(kPG) + 80), lt = lb + t32(lb + 4 * 4), o = t32(lt), leon = o & 0x80000000u ? o : lt + o;
    float d[3] = {};                                     // leher karakter dikurangi leher Leon, koordinat dunia; tulang 0 digerakkan naskah gerakan
    for (int i = 1; i <= 3; i++) {
        const uint32_t q = kar_tulang(pl, i), induk = kar_tulang(pl, i - 1);
        for (uint32_t b = 0; b < 3; b++) for (uint32_t j = 0; j < 3; j++) d[b] += tf(induk + 0x0C + b * 16 + j * 4) * (tf(q + 0x94 + j * 4) - tf(leon + uint32_t(i) * 16 + 4 + j * 4));
    }
    if (const uint32_t p = kar_tulang(pl, 0)) for (uint32_t b = 0; b < 3; b++) d[b] -= tf(t32(p + 0x6C) + 0x10 + b * 16) * kar_turun(pl);
    for (int j = 0; j < 3; j++) g_cekikGeser[j] = std::clamp(d[j], -150.0f, 150.0f);
}
static bool kar_milik(uint32_t m);
static void kar_cekik_matriks(CpuContext *c, void (*asli)(CpuContext *));
static void kar_matriks(CpuContext *c, void (*asli)(CpuContext *)) {           // cModel::partsWorldCalc
    if (g_karPinggul > 5 && kar_milik(c->gpr[3])) {
        const uint32_t p = kar_tulang(c->gpr[3], 0);
        const float y = tf(p + 0x58);
        tsf(p + 0x58, y - kar_turun(c->gpr[3]));
        asli(c);
        tsf(p + 0x58, y);
        return;
    }
    kar_cekik_matriks(c, asli);
}
static void kar_cekik_matriks(CpuContext *c, void (*asli)(CpuContext *)) {
    struct Lengan { uint32_t p; float asal[3], tulis[3]; };
    static Lengan l[48]; static int n; static uint32_t siapa;
    const uint32_t m = c->gpr[3], lr = uint32_t(c->lr);
    if (!g_cekikMusuh || m != g_cekikMusuh || !(t32(m) & 1)) { asli(c); return; }
#ifndef __SWITCH__
    if (static const bool mati = getenv("SIM_TANPA_GESER"); mati) { asli(c); return; }
#endif
    // Tulang yang dikerjakan IK dilewati fungsi ini, jadi geseran yang lalu dilepas dulu supaya tidak menumpuk
    if (siapa == m) for (int i = 0; i < n; i++) if (tf(l[i].p + 0x18) == l[i].tulis[0] && tf(l[i].p + 0x28) == l[i].tulis[1] && tf(l[i].p + 0x38) == l[i].tulis[2])
        for (uint32_t j = 0; j < 3; j++) { tsf(l[i].p + 0x18 + j * 16, l[i].asal[j]); tsf(l[i].p + 0x70 + j * 4, l[i].asal[j]); }
    n = 0; siapa = m;
    asli(c);
    if (lr == 0x8011F380u) return;                       // panggilan di MotionMove sebelum IK: letak bahunya harus asli
    const uint32_t bahu[2] = {kar_tulang(m, 5), kar_tulang(m, 11)};
    int batas = 80;
    for (uint32_t q = t32(m + 244); q && batas-- && n < 48; q = t32(q + 244)) {
        uint32_t i = q; int dalam = 12;
        while (i && i != m && i != bahu[0] && i != bahu[1] && dalam--) i = t32(i + 0x6C);
        if (i != bahu[0] && i != bahu[1]) continue;
        Lengan &x = l[n++]; x.p = q;
        for (uint32_t j = 0; j < 3; j++) {
            x.asal[j] = tf(q + 0x18 + j * 16); x.tulis[j] = x.asal[j] + g_cekikGeser[j] * g_cekikKuat;
            tsf(q + 0x18 + j * 16, x.tulis[j]); tsf(q + 0x70 + j * 4, x.tulis[j]);
        }
    }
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
    kar_telapak(pl, kar_isi(k->bagian[0].bin)); kar_ukur();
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
static bool kar_kain_jalan(CpuContext *c, bool pasang, uint32_t A, uint32_t B, uint32_t C, uint32_t cutscene) {
    const Karakter *k = karakter();
    if (!k) return false;
    const uint32_t pl = c->gpr[3], g = t32(kPG);
    switch (k->kain) {
    case KAIN_ADA:  if (pasang) panggil(c, func_80135894, pl, A, B, C, cutscene); else panggil(c, func_801358D8, pl, A, B, C); break;
    case KAIN_ADA2: if (pasang) panggil(c, func_8013692C, pl, C); else panggil(c, func_80136A08, pl, C); break;
    case KAIN_LUIS: if (pasang) panggil(c, func_80135858, pl, A); else panggil(c, func_8013585C, pl, A); break;
    case KAIN_ASHLEY: {
        const uint8_t asli = MemoryInline::Read8Slow(g + 20427);
        MemoryInline::Write8Slow(g + 20427, k->kostum);
        if (pasang) panggil(c, func_801356F0, pl, A, B, C, cutscene); else panggil(c, func_8013579C, pl, A, B, C);
        MemoryInline::Write8Slow(g + 20427, asli);
        break; }
    }
    if (!pasang) MemoryInline::Write32Slow(pl, t32(pl) & ~0x00E00000u);
    return true;
}
static bool kar_kain(CpuContext *c, bool pasang) { constexpr uint32_t A = 0x8034D068u; return kar_kain_jalan(c, pasang, A, A + 96, A + 192, 0); }

// ---- jurus jarak dekat ----
// Kode jurus Ada, HUNK, Krauser, dan Wesker ada di setiap modul Ganado, dipilih dari pl_type; gerakannya di berkas musuh versi
// mereka (em46, em56, em66) dan di butir 0x25 berkas karakter. pl_type tetap 0; yang dibelokkan hanya pilihan fungsinya,
// pl_type selama jurus berjalan, dan sumber gerakannya. Tanpa berkasnya, jurus itu tetap milik Leon.
extern "C" void func_80099280(CpuContext *);            // cDmgInfo::set(jenis, waktu)
constexpr uint32_t kFungsiPemain = 0x802CC384u;         // Pl_func_tbl; [4] = rutin yang dipasang SetPlDamage
constexpr uint8_t kGerak[] = {0x9D, 0x9E, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB};     // butir 0x200 + n di berkas musuh
static uint32_t g_gerak[sizeof kGerak], g_gerak25, g_gerakUjung;
static void kar_jurus_muat(const Karakter *k) {
    std::memset(g_gerak, 0, sizeof g_gerak); g_gerak25 = 0;
    uint32_t a = g_gerakUjung = (g_karSisa ? g_karSisa : kKarakterUjung - 0x4000) + 0x4000;
    if (!k || !k->tipe || !g_karSisa) return;
    int n = 0;
    auto baca = [&](const char *berkas, uint32_t butir) -> uint32_t {
        FILE *f = std::fopen((g_gameDir + berkas).c_str(), "rb");
        if (!f) return 0;
        uint8_t t[0x2C0 * 4]; uint32_t h = 0;
        if (!std::fseek(f, 0x400, SEEK_SET) && std::fread(t, 1, sizeof t, f) == sizeof t) {
            const uint32_t o = mbe(t + butir * 4); uint32_t u = o + 0x8000;     // sampai butir berikutnya, paling banyak 32 KB
            for (uint32_t i = 4; i < sizeof t / 4; i++) if (const uint32_t v = mbe(t + i * 4); v > o && v < u) u = v;
            if (o >= 0x40 && a + (u - o) <= kKarakterUjung && !std::fseek(f, long(0x400 + o), SEEK_SET) && std::fread(mtulis(a, u - o), 1, u - o, f) == u - o && t16(a)) { h = a; a = (a + (u - o) + 31) & ~31u; n++; }
        }
        std::fclose(f);
        return h;
    };
    const char *musuh = k->tipe == 2 ? "/Em/em46.drs" : k->tipe == 4 ? "/Em/em66.drs" : "/Em/em56.drs";
    for (size_t i = 0; i < sizeof kGerak; i++) g_gerak[i] = baca(musuh, 0x200u + kGerak[i]);
    g_gerak25 = !strcmp(k->berkas, "/Em/pl02.das") ? baca("/Em/pl16.das", 0x25) : kar_isi(0x25);
    g_gerakUjung = a;
    host_log("[karakter] jurus %s: %d gerakan dari %s", k->nama, n, musuh);
}
static uint32_t kar_gerak(uint32_t butir) { for (size_t i = 0; i < sizeof kGerak; i++) if (0x200u + kGerak[i] == butir) return g_gerak[i]; return 0; }
static bool g_tipeTimpa;                                // pl_type sedang ditimpa selama cPlayer::move
static uint8_t kar_tipe() { const Karakter *k = karakter(); return k && (g_tipeTimpa || !MemoryInline::Read8Slow(t32(kPG) + 20424)) ? k->tipe : 0; }
// jurus berdiri karakter ini punya semua gerakannya?
static bool kar_berdiri(uint8_t t) { return t == 2 ? kar_gerak(0x29D) : t == 3 ? kar_gerak(0x2B9) && kar_gerak(0x2BA) : t == 4 ? kar_gerak(0x29D) && kar_gerak(0x29E) : t == 5 ? kar_gerak(0x2B4) : 0; }
static bool kar_jurus_jalan(uint32_t pl) {              // pemain sedang menjalankan salah satu jurus?
    if (MemoryInline::Read8Slow(pl + 0xFC) != 4) return false;
    const uint32_t f = t32(kFungsiPemain + 16);
    for (const JurusTetap &j : kJurus) if (f == j.tendang || f == j.dua || f == j.lutut || f == j.leher || f == j.tapak) return f != 0;
    return false;
}
static bool kar_jurus_pasang(CpuContext *c) {           // SetPlDamage(musuh, rutin); true = sudah ditangani
    const uint8_t t = kar_tipe();
    if (!t) return false;
    const uint32_t em = c->gpr[3], f = c->gpr[4], dari = c->lr;
    for (const JurusTetap &j : kJurus) {
        if (!j.tendang) continue;
        const bool berdiri = f == j.tendang && dari > j.aksiBerdiri && dari < j.aksiBerdiri + 256, rebah = f == j.tendang && dari > j.aksiRebah && dari < j.aksiRebah + 176;
        if (berdiri && kar_berdiri(t)) {
            if (t == 3) { MemoryInline::Write32Slow(em + 0xFC, 0x02150000); panggil(c, func_80099280, em + 808, 0, 30); return true; }   // patah leher: dijalankan musuhnya
            if (t == 4) c->gpr[4] = j.dua;
            if (t == 5) c->gpr[4] = j.tapak;
        } else if (rebah && t == 4 && kar_berdiri(4)) c->gpr[4] = j.dua;
        else if (t == 4 && dari > j.aksiBanting && dari < j.aksiBanting + 312 && kar_gerak(0x2B4) && kar_gerak(0x2B7)) {
            MemoryInline::Write32Slow(em + 0xFC, 0x02140000); c->gpr[4] = j.lutut;
        }
        if (c->gpr[4] != f || berdiri || rebah) { host_log("[karakter] jurus tipe %u %s", t, berdiri ? "berdiri" : rebah ? "rebah" : "dekat"); break; }
    }
    return false;
}
static void kar_jurus_tombol(CpuContext *c) {           // cActionButton::set(jenis, slot, rutin, musuh, ...): tulisan dan jurusnya
    const uint8_t t = kar_tipe();
    if (!t || (c->gpr[4] != 7 && c->gpr[4] != 44)) return;
    for (const JurusTetap &j : kJurus) {
        if (!j.tendang) continue;
        if (c->gpr[6] == j.aksiBanting) {               // suplex hanya milik Leon
            if (t == 4) { if (kar_gerak(0x2B4) && kar_gerak(0x2B7)) c->gpr[4] = 58; return; }
            if (!kar_berdiri(t)) return;
            c->gpr[6] = j.aksiBerdiri;
        }
        if (c->gpr[6] == j.aksiBerdiri) { if (kar_berdiri(t)) c->gpr[4] = t == 2 ? 56 : t == 3 ? 59 : t == 5 ? 60 : 7; return; }
        if (c->gpr[6] == j.aksiRebah) { if (g_gerak25) c->gpr[4] = t == 2 ? 57 : t == 5 ? 61 : 7; return; }
    }
}
static void kar_jurus_gerak(CpuContext *c) {            // MotionSetCore(model, kerja, gerakan, urutan, ...)
    const uint8_t t = kar_tipe();
    if (!t) return;
    const uint32_t m = c->gpr[3], lb = t32(t32(kPG) + 80), arsip = t32(m + 892);
    const bool pemain = m == t32(kPPL);
    if (pemain ? !kar_jurus_jalan(m) : (t32(m + 0xFC) >> 16) < 0x0212 || (t32(m + 0xFC) >> 16) > 0x0215) return;
    if (pemain && g_gerak25 && c->gpr[5] == lb + t32(lb + 0x25 * 4)) { c->gpr[5] = g_gerak25; return; }
    if (!(arsip & 0x80000000u)) return;
    // Di berkas musuh biasa butir 0x2B4-0x2BB menunjuk satu gerakan kosong yang sama, jadi butirnya ditentukan dari rutin yang berjalan
    uint32_t satu = 0, dua = 0;
    if (pemain) {
        const uint32_t f = t32(kFungsiPemain + 16);
        for (const JurusTetap &j : kJurus) if (f == j.tendang || f == j.dua) { satu = 0x29D; dua = 0x29E; } else if (f == j.lutut || f == j.tapak) satu = 0x2B4; else if (f == j.leher) satu = 0x2B9;
    } else switch (MemoryInline::Read8Slow(m + 0xFD)) {
        case 0x12: satu = MemoryInline::Read8Slow(m + 0xFE) == 0 ? 0x2B5 : 0x2B6; break;
        case 0x13: case 0x14: satu = 0x2B7; dua = 0x2B8; break;
        case 0x15: satu = 0x2BA; dua = 0x2BB; break;
    }
    auto ganti = [&](int r, uint32_t butir) {
        if (butir && kar_gerak(butir) && c->gpr[r] == arsip + t32(arsip + butir * 4)) c->gpr[r] = kar_gerak(butir);
    };
    ganti(5, satu); ganti(6, dua);
}

// ---- adegan mati: kepala terpenggal (gergaji, sabit, gigitan) atau meleleh (Novistador) ----
static void kar_kepala(CpuContext *c, uint32_t bin, uint32_t tpl) {
    const Karakter *k = karakter();
    const uint32_t pl = c->gpr[3], tubuh = t32(pl + 1976), lb = t32(t32(kPG) + 80);
    if (!bin) { if (!k->leher) return; bin = kar_isi(k->leher); tpl = kar_isi(7); }
    else bin = kar_pisau(bin, lb + t32(lb + 4 * 4), kar_isi(k->bagian[0].bin), 4, 0x800);
    if (!tubuh || !(t32(tubuh + 16) | t32(tubuh + 36) | t32(tubuh + 40))) return;     // sudah lepas
    for (uint32_t o : {16u, 36u, 40u}) if (const uint32_t i = t32(tubuh + o)) { panggil(c, func_8011A95C, pl, i); MemoryInline::Write32Slow(tubuh + o, 0); }
    if (!kar_buat(c, pl, bin, tpl)) host_log("[karakter] potongan leher gagal");
    c->gpr[3] = pl;
}
// kepala yang terlempar dibuat dari berkas Leon butir 0xC; false = jangan dibuat
static bool kar_kepala_putus(CpuContext *c) {
    const Karakter *k = karakter();
    const uint32_t lb = k ? t32(t32(kPG) + 80) : 0;
    if (!lb || c->gpr[4] != lb + t32(lb + 0x0C * 4)) return true;
    if (!k->putus) { c->gpr[3] = 0; return false; }
    c->gpr[4] = kar_isi(k->putus); c->gpr[5] = kar_isi(k->putusTpl);
    return true;
}

// ---- cutscene langsung (bukan film) ----
// Leon di cutscene adalah objek tersendiri: SetObj18 membuat tubuhnya dari berkas Leon, lalu SetPartsSub menempelkan wajah, rambut,
// dan tangan khusus cutscene. Tubuhnya diganti di SetObj18; potongan Leon tetap dibuat karena naskah cutscene menggerakkannya, tetapi
// tidak digambar. Gerakan cutscene hanya memakai tulang 0-63 (tubuh, mata, jari), yang nomornya sama di semua karakter kecuali HUNK.
constexpr uint32_t kInfoModel = 348;                    // cModel::pModelInfo; cModelInfo: +0 tanda (8 = digambar), +12 model, +20 berikutnya
static uint32_t g_karKain[3];                           // ruang kerja kain dari SetObj18
static bool kar_milik(uint32_t m) {                     // apakah model ini tubuh karakter pilihan?
    const Karakter *k = karakter();
    const uint32_t i = k && m ? t32(m + kInfoModel) : 0;
    return i && t32(i + 12) == kar_isi(k->bagian[0].bin);
}
static bool kar_jari_ada(const Karakter *k) {           // tulang 34-63 benar-benar jari (induk jempol = telapak kanan)
    const uint32_t bin = kar_isi(k->bagian[0].bin), o = t32(bin), tulang = o & 0x80000000u ? o : bin + o;
    return MemoryInline::Read8Slow(bin + 0x19) >= 64 && MemoryInline::Read8Slow(tulang + 34 * 16 + 1) == 10;
}
static bool kar_kain_jalan(CpuContext *c, bool pasang, uint32_t A, uint32_t B, uint32_t C, uint32_t cutscene = 0);   // cutscene 1: gaun dihitung 2 putaran, bukan 10, seperti cutscene aslinya
static bool kar_evt_tubuh(CpuContext *c) {              // sebelum SetObj18: ganti sumber tubuh
    const Karakter *k = karakter();
    const uint32_t leon = k ? t32(t32(kPG) + 80) : 0;
    // Tubuh Leon dikenali dari jenisnya (r7 = 1: nama model "pl00..", Event::ExePacket_SetOm), bukan dari berkasnya: dengan kostum
    // Special 2 game mengambil tubuh cutscene dari berkas Leon kedua (pl00), bukan dari kostum yang dipakai (pl19).
    if (!leon || MemoryInline::Read8Slow(t32(kPG) + 20424) || c->gpr[7] != 1) return false;
    c->gpr[3] = kar_isi(k->bagian[0].bin); c->gpr[4] = kar_isi(k->bagian[0].tpl);
    g_karKain[0] = 0;
    return true;
}
// Tangan yang tidak berjari punya dua bentuk, terbuka dan mengepal; dipilih tiap frame dari tekukan jari di naskah cutscene.
struct KarTangan { uint32_t obj, info[4]; };            // kanan terbuka, kanan mengepal, kiri terbuka, kiri mengepal
static KarTangan g_karTangan[4]; static int g_karTanganN;
static void kar_evt_tangan(uint32_t obj, bool jari) {
    for (const KarTangan &t : g_karTangan) if (t.obj == obj) for (int s = 0; s < 2; s++) {
        const uint32_t buka = t.info[s * 2], tutup = t.info[s * 2 + 1];
        if (!buka || !tutup) continue;
        float tekuk = 0;                                // jari tengah, manis, kelingking: jumlah tekukan pangkal dan ruas tengah
        for (int n : {40, 41, 43, 44, 46, 47}) if (const uint32_t p = kar_tulang(obj, n + s * 15)) tekuk += std::fabs(tf(p + 0xA8)) / 3.0f;
        const bool kepal = !jari || tekuk > 1.1f;       // HUNK tidak punya tulang jari: selalu mengepal
        MemoryInline::Write32Slow(buka, (t32(buka) & ~8u) | (kepal ? 0 : 8)); MemoryInline::Write32Slow(tutup, (t32(tutup) & ~8u) | (kepal ? 8 : 0));
#ifndef __SWITCH__
        static int kali; if (++kali % 240 < 2) host_log("[karakter] tekukan jari %s %.2f", s ? "kiri" : "kanan", tekuk);
#endif
    }
}
// gerakan cutscene dan radio memindahkan bola mata (tulang 32, 33) ke letak mata Leon; bila letaknya berbeda, tulang wajah didiamkan
static void kar_mata(uint32_t obj, uint32_t bin) {
    const uint32_t l = t32(t32(kPG) + 80), lb = l + t32(l + 4 * 4);
    auto letak = [](uint32_t b, int sumbu) { const uint32_t o = t32(b); return tf((o & 0x80000000u ? o : b + o) + 33 * 16 + 4 + uint32_t(sumbu) * 4); };
    float beda = 0; for (int i = 0; i < 3; i++) beda = std::max(beda, std::fabs(letak(bin, i) - letak(lb, i)));
    host_log("[karakter] letak mata berbeda %.0f mm dari Leon", beda);
    if (beda > 4) for (int i : {26, 27, 28, 32, 33}) if (const uint32_t p = kar_tulang(obj, i)) MemoryInline::Write32Slow(p + 0x1C0, t32(p + 0x1C0) | 0x20000000u);
}
static void kar_evt_pasang(CpuContext *c) {             // sesudah SetObj18: r3 = objek
    const Karakter *k = karakter();
    const uint32_t obj = c->gpr[3];
    if (!obj) return;
    kar_telapak(obj, kar_isi(k->bagian[0].bin));
    for (int i = 1; i < 8 && k->bagian[i].bin; i++) kar_buat(c, obj, kar_isi(k->bagian[i].bin), kar_isi(k->bagian[i].tpl));
    // tulang di atas 63 milik jaket dan rambut Leon; pada karakter lain itu kain atau alat, jadi gerakannya diabaikan
    const bool jari = kar_jari_ada(k);
    const int n = MemoryInline::Read8Slow(kar_isi(k->bagian[0].bin) + 0x19);
    kar_mata(obj, kar_isi(k->bagian[0].bin));
    for (int i = jari ? 64 : 26; i < n; i++) if (const uint32_t p = kar_tulang(obj, i)) MemoryInline::Write32Slow(p + 0x1C0, t32(p + 0x1C0) | 0x20000000u);
    if (k->tanganTpl && (k->genggam || !jari)) {         // tangan dari berkasnya sendiri; yang lain memakai tangan cutscene Leon (berjari)
        KarTangan &t = g_karTangan[g_karTanganN++ % 4];
        const uint32_t tpl = kar_isi(k->tanganTpl), leonA = t32(t32(kPG) + 80), pemain = t32(kPPL), senjata = pemain ? t32(t32(pemain + 1976) + 12) : 0;
        t.obj = obj;
        t.info[0] = kar_buat(c, obj, kar_isi(k->kanan), tpl);
        t.info[1] = k->genggam ? (k->genggam != k->kanan ? kar_buat(c, obj, kar_isi(k->genggam), kar_isi(k->genggamTpl)) : 0)
                               : kar_sah(senjata) && senjata != leonA + t32(leonA + 0x12 * 4) ? kar_buat(c, obj, senjata, kar_tpl(tpl, t32(senjata + 0x24))) : 0;
        const uint32_t buka = k->genggam ? k->kiri[0] : 0x14, tutup = k->genggam ? k->kiri[1] : 0x15;
        t.info[2] = kar_buat(c, obj, kar_isi(buka), tpl);
        t.info[3] = tutup != buka ? kar_buat(c, obj, kar_isi(tutup), tpl) : 0;
        kar_evt_tangan(obj, jari);
    }
    if (g_karKain[0]) { c->gpr[3] = obj; kar_kain_jalan(c, true, g_karKain[0], g_karKain[1], g_karKain[2], 1); c->gpr[3] = obj; }
    static int kali; if (kali++ < 20) host_log("[karakter] tubuh cutscene %s", k->nama);
}
static uint32_t g_karTempel[2]; static bool g_karTangkap;   // model dan potongan terakhir yang ditempel SetPartsSub
static void kar_evt_potongan(CpuContext *c, void (*asli)(CpuContext *)) {
    const Karakter *k = karakter();
    if (!k) { asli(c); return; }
    char nama[8]; for (int i = 0; i < 8; i++) nama[i] = char(MemoryInline::Read8Slow(c->gpr[4] + uint32_t(i)));
    g_karTempel[0] = 0; g_karTangkap = true;
    asli(c);
    g_karTangkap = false;
    const uint32_t m = g_karTempel[0], info = g_karTempel[1];
    if (!m || !info || !kar_milik(m) || (strncmp(nama, "pl00", 4) && strncmp(nama, "ev00", 4))) return;     // benda yang dipegang tetap tampil
    MemoryInline::Write32Slow(info, t32(info) & ~8u);
    if (!strncmp(nama + 4, "03", 3) && k->tanganTpl && !k->genggam && kar_jari_ada(k)) {
        const uint32_t bin = t32(info + 12);
        kar_buat(c, m, bin, kar_tpl(kar_isi(k->tanganTpl), t32(bin + 0x24)));
    }
}
// ---- layar inventaris dan radio (modul Sscrn) ----
// Kedua layar merakit tubuh pemain dari berkas Leon: modelInit untuk badan, lalu create dan addModel untuk tiap potongan. Selama
// perakitan itu (kar_layar) potongannya ditukar satu per satu; potongan Leon yang tidak punya padanan tetap dibuat tetapi tidak digambar.
static struct { bool aktif, radio; uint32_t model, mgr, leon, sembunyi[12]; int bagian, n; } g_layar;
static void kar_layar_badan(CpuContext *c) {            // sebelum cModel::modelInit(model, bin, tpl)
    if (!g_layar.aktif || g_layar.model || c->gpr[4] != g_layar.leon + t32(g_layar.leon + 4 * 4)) return;
    const Karakter *k = karakter();
    g_layar.model = c->gpr[3];
    c->gpr[4] = kar_isi(k->bagian[0].bin); c->gpr[5] = kar_isi(k->bagian[0].tpl);
}
static bool kar_layar_potong(CpuContext *c) {           // sebelum ModInfoMgr.create(mgr, bin, tpl); true = sembunyikan hasilnya
    const Karakter *k = karakter(); const uint32_t L = g_layar.leon, bin = c->gpr[4];
    g_layar.mgr = c->gpr[3];
    auto isi = [L](uint32_t n) { return L + t32(L + n * 4); };
    if (c->gpr[5] == isi(17)) {                         // tangan: milik Leon atau senjatanya, dengan gambar kulit Leon
        if (!k->tanganTpl || !kar_sah(bin)) return true;
        const uint32_t o = t32(bin), tulang = o & 0x80000000u ? o : bin + o;
        const bool kanan = MemoryInline::Read8Slow(tulang) < 13;
        uint32_t jenis = 1; for (uint32_t n = 20; n <= 25; n++) if (bin == isi(n)) jenis = n - 20;
        if (!k->genggam) { c->gpr[5] = kar_tpl(kar_isi(k->tanganTpl), t32(bin + 0x24)); return false; }
        const bool kepal = bin != isi(18);
        const uint32_t b = kar_isi(kanan ? kepal ? k->genggam : k->kanan : k->kiri[jenis]), t = kar_isi(kanan && kepal ? k->genggamTpl : k->tanganTpl);
        if (!kar_sah(b)) return true;
        c->gpr[4] = b; c->gpr[5] = t;
        return false;
    }
    if (c->gpr[5] != isi(5) && c->gpr[5] != isi(7)) return g_layar.radio && bin != kar_isi(k->bagian[0].bin);   // senjata dan badan pengganti dibiarkan; wajah bicara Leon di radio disembunyikan
    for (; g_layar.bagian < 8 && k->bagian[g_layar.bagian].bin; ) {
        const Bagian &b = k->bagian[g_layar.bagian++];
        if (!kar_sah(kar_isi(b.bin))) continue;
        c->gpr[4] = kar_isi(b.bin); c->gpr[5] = kar_isi(b.tpl);
        return false;
    }
    return true;
}
static void kar_layar(CpuContext *c, void (*asli)(CpuContext *), bool radio) {
    const Karakter *k = karakter(); const uint32_t g = t32(kPG);
    if (!k || MemoryInline::Read8Slow(g + 20424)) { asli(c); return; }
    g_layar = {}; g_layar.aktif = true; g_layar.radio = radio; g_layar.leon = t32(g + 80); g_layar.bagian = 1;
    asli(c);
    g_layar.aktif = false;
    const uint32_t m = g_layar.model, bin = kar_isi(k->bagian[0].bin);
    if (!m || !g_layar.mgr) return;
    for (; g_layar.bagian < 8 && k->bagian[g_layar.bagian].bin; g_layar.bagian++) {     // karakter dengan potongan lebih banyak dari Leon
        const Bagian &b = k->bagian[g_layar.bagian];
        if (kar_sah(kar_isi(b.bin))) if (const uint32_t i = panggil(c, func_8011B624, g_layar.mgr, kar_isi(b.bin), kar_isi(b.tpl))) panggil(c, func_8011A628, m, i);
    }
    for (int i = 0; i < g_layar.n; i++) MemoryInline::Write32Slow(g_layar.sembunyi[i], t32(g_layar.sembunyi[i]) & ~8u);
    kar_ukur(); kar_telapak(m, bin);
    const int n = MemoryInline::Read8Slow(bin + 0x19);
    for (int i = kar_jari_ada(k) ? 64 : 26; i < n; i++) if (const uint32_t p = kar_tulang(m, i)) MemoryInline::Write32Slow(p + 0x1C0, t32(p + 0x1C0) | 0x20000000u);   // seperti di cutscene
    kar_mata(m, bin);
    if (k->jari) { kar_jari(m, k->jari, 1.0f); kar_jari(m, k->jari + 15, -0.9f); }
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
// g_simEvt: perintah skrip "evt r100s03": putar cutscene dari Evd/ di mana saja
extern "C" void func_800F7430(CpuContext *);            // EventMgr::SetEvt(data, 0)
extern "C" void func_801512C8(CpuContext *);         // SceExec
static void kar_sim_evt(CpuContext *c) {
    int no;                                             // "evt radio1": panggilan radio nomor 1, seperti naskah ruangan
    if (sscanf(g_simEvt, "radio%d", &no) == 1) { g_simEvt[0] = 0; host_log("[skrip] radio %d", no); const uint32_t r8 = c->gpr[8]; c->gpr[8] = 0; panggil(c, func_801512C8, 0x14, 0x8007CECCu, uint32_t(no), 0, 2); c->gpr[8] = r8; return; }
    if (!g_simEvt[0]) return;
    const std::string nama = g_gameDir + "/Evd/" + g_simEvt + ".evd"; g_simEvt[0] = 0;
    FILE *f = std::fopen(nama.c_str(), "rb");
    if (!f) { host_log("[skrip] %s tidak ada", nama.c_str()); return; }
    std::fseek(f, 0, SEEK_END); const uint32_t n = uint32_t(std::ftell(f)), a = g_karSisa ? g_gerakUjung : kKarakter;
    if (a + n > kKarakterUjung) { host_log("[skrip] cutscene terlalu besar"); std::fclose(f); return; }
    std::fseek(f, 0, SEEK_SET); const size_t b = std::fread(mtulis(a, n), 1, n, f); std::fclose(f);
    host_log("[skrip] cutscene %zu byte: %u", b, panggil(c, func_800F7430, 0x8032F83Cu, a, 0));
}
// g_simMusuh: perintah skrip "musuh cekik|belakang|tendang|lutut|dekat|tombol|penggal|leleh": Ganado terdekat (em15, desa r101) didatangkan ke pemain lalu rutinnya dijalankan
extern "C" void func_81C7635C(CpuContext *); extern "C" void func_81C7645C(CpuContext *); extern "C" void func_81C7C204(CpuContext *); extern "C" void func_81C77120(CpuContext *); extern "C" void func_81C75E50(CpuContext *);
static void kar_sim_musuh(CpuContext *c) {
    static uint32_t tombol; static int sisa;             // "musuh tombol": tawaran tendang ditampilkan terus, lalu ditekan lewat tombol A
    if (sisa > 0) { sisa--; if (kar_jurus_jalan(c->gpr[3])) sisa = 0; else panggil(c, func_81C75E50, tombol); }
    if (MemoryInline::Read8Slow(c->gpr[3] + 0xFC) == 4) if (const uint32_t em = t32(c->gpr[3] + 0x3BC); em && em != c->gpr[3] && t32(em + 0x3BC) == c->gpr[3]) {     // jarak tangan musuh ke leher
        static int kali; const uint32_t leher = kar_tulang(c->gpr[3], 3); float j[2];
        for (int i = 0; i < 2; i++) { const uint32_t t = kar_tulang(em, i ? 16 : 10); float s = 0; for (uint32_t k = 0x70; k < 0x7C; k += 4) s += (tf(t + k) - tf(leher + k)) * (tf(t + k) - tf(leher + k)); j[i] = std::sqrt(s); }
        if (kali++ % 6 == 0) host_log("[jarak] rutin %02X gerakan %.0f: tangan kanan %.0f mm, kiri %.0f mm", MemoryInline::Read8Slow(em + 0xFD), tf(em + 0x1D8), j[0], j[1]);
    }
    if (static const bool ukur = getenv("SIM_KAKI"); ukur) {                  // tinggi pinggul dan pergelangan kaki terhadap lantai
        static int kali; const uint32_t p = c->gpr[3]; auto y = [&](int n) { return tf(kar_tulang(p, n) + 0x74) - tf(p + 0x98); };
        if (kali++ % 30 == 0) host_log("[kaki] pinggul %.0f, kaki %.0f %.0f, jari %.0f %.0f, letak tulang 0 %.0f", y(0), y(20), y(24), y(21), y(25), tf(kar_tulang(p, 0) + 0x98));
    }
    static uint32_t sasaran; static int amati; static uint16_t dulu[0x100];   // "musuh jauh": 2,5 m di depan, angka yang berkurang dicatat
    if (amati > 0) {
        const bool awal = amati-- == 600;
        for (uint32_t i = 0; i < 0x100; i++) {
            const uint16_t v = t16(sasaran + 0x2C0 + i * 2);
            if (!awal && dulu[i] >= 100 && dulu[i] < 5000 && int16_t(v) < dulu[i] && int16_t(v) > -3000 && dulu[i] - int16_t(v) < 3000) host_log("[skrip] musuh +%X: %u -> %d", 0x2C0 + i * 2, dulu[i], int16_t(v));
            dulu[i] = v;
        }
    }
    if (!g_simMusuh[0]) return;
    const std::string apa = g_simMusuh; g_simMusuh[0] = 0;
    const uint32_t pl = c->gpr[3];
    uint32_t mgr = 0, em = 0; float dekat = 1e30f;
    for (uint32_t a = 0x80300000u; a < 0x80450000u && !mgr; a += 4) if (t32(a) == pl && t32(a + 4) >= 8 && t32(a + 4) <= 200 && t32(a + 8) >= 0x800 && t32(a + 8) <= 0x4000) mgr = a;
    if (!mgr) { host_log("[skrip] EmMgr tidak ketemu"); return; }
    for (uint32_t i = 1; i < t32(mgr + 4); i++) {
        const uint32_t e = pl + i * t32(mgr + 8);
        if ((t32(e) & 1) && MemoryInline::Read8Slow(e + 0x100) == 0x15 && MemoryInline::Read8Slow(e + 0xFC) == 1) {
            const float dx = tf(e + 0x94) - tf(pl + 0x94), dz = tf(e + 0x9C) - tf(pl + 0x9C);
            if (dx * dx + dz * dz < dekat) { dekat = dx * dx + dz * dz; em = e; }
        }
    }
    host_log("[skrip] musuh %s: %08X jarak %.0f", apa.c_str(), em, std::sqrt(dekat));
    if (apa == "leleh") {                                // model lelehnya ada di berkas em2d; di sini kepala Leon sebagai pengganti
        const uint32_t lb = t32(t32(kPG) + 80); c->gpr[4] = lb + t32(lb + 0x0C * 4 - 6 * 4); c->gpr[5] = lb + t32(lb + 7 * 4);
        if (karakter()) kar_kepala(c, c->gpr[4], c->gpr[5]);
        c->gpr[3] = pl; return;
    }
    if (apa == "penggal") { panggil(c, func_81C7C204, 0); return; }
    if (!em) return;
    const float a = tf(pl + 0xA4), arah = apa == "belakang" ? -1.0f : 1.0f, jarak = apa == "jauh" ? 2500.0f : apa != "cekik" && apa != "belakang" ? 900.0f : 470.0f;
    const float x = tf(pl + 0x94) + std::sin(a) * jarak * arah, z = tf(pl + 0x9C) + std::cos(a) * jarak * arah;
    for (uint32_t o : {0x94u, 0x110u}) { tsf(em + o, x); tsf(em + o + 4, tf(pl + 0x98)); tsf(em + o + 8, z); }
    tsf(em + 0xA4, apa == "belakang" ? a : a + 3.1415926f);
    if (apa == "jauh") { sasaran = em; amati = 600; }
    else if (apa == "cekik") MemoryInline::Write32Slow(em + 0xFC, 0x01340000);
    else if (apa == "belakang") MemoryInline::Write32Slow(em + 0xFC, 0x01370000);
    else if (apa == "dekat") panggil(c, func_81C77120, em);
    else if (apa == "tombol") { tombol = em; sisa = 150; MemoryInline::Write32Slow(em + 0xFC, 0x02020000); }
    else panggil(c, apa == "tendang" ? func_81C7635C : func_81C7645C, em);
}
static void kar_sim(CpuContext *c) {
    kar_sim_musuh(c);
    kar_sim_evt(c);
    kar_sim_senjata(c);
    if (!g_simKarakter[0]) return;
    const uint32_t pl = c->gpr[3], tubuh = t32(pl + 1976);
    for (uint32_t o : {0u, 4u, 16u, 28u, 32u, 36u, 40u, 44u}) MemoryInline::Write32Slow(tubuh + o, 0);
    g_karakter = kar_muat(g_simKarakter); g_simKarakter[0] = 0;
    panggil(c, __wrap_func_800668B8, pl);
    c->gpr[3] = pl; kar_kain(c, true); c->gpr[3] = pl;
}
#endif
