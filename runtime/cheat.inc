// Cheat, diatur di config.ini. Disertakan dari hooks.inc. Nama fungsi asli mengikuti dekompilasi versi GameCube.
extern "C" void func_80036BE8(CpuContext *);   // itemType(id): 1 = senjata, 9 = perlengkapan senjata
extern "C" void func_80036C18(CpuContext *);   // cItem::getBulletLevel() + 1
extern "C" void func_80036B1C(CpuContext *);   // WeaponId2ChargeNum(id, tingkat); 32768 = tidak terbatas
extern "C" void func_80035E98(CpuContext *);   // cItemMgr::weaponId(mgr, item)
extern "C" void func_8001EF78(CpuContext *);   // StaFlagChk(bit)
extern "C" void func_8003B77C(CpuContext *);   // stockDataAdd(data, tabel, jenis)

// panggil fungsi game dari hook tanpa mengubah register pemanggilnya
static uint32_t panggil(CpuContext *c, void (*f)(CpuContext *), uint32_t a, uint32_t b = 0, uint32_t d = 0, uint32_t e = 0, uint32_t g = 0) {
    const CpuContext saved = *c;
    c->gpr[3] = a; c->gpr[4] = b; c->gpr[5] = d; c->gpr[6] = e; c->gpr[7] = g;
    f(c);
    const uint32_t r = c->gpr[3];
    *c = saved;
    return r;
}

// ---- buka semua: bit 0 kostum, 1 Professional, 2 Handcannon, 3 Chicago Typewriter, 4-7 karakter Mercenaries, 8 Assignment Ada,
// 9 Mercenaries, 12-15 tambahan Wii (Separate Ways, P.R.L. 412, senjata Ada, film) ----
static void cheat_unlock() {
    if (!config().unlock_everything) return;
    const uint32_t s = MemoryInline::Read32Slow(kPSys);
    if (!s) return;
    const uint32_t v = MemoryInline::Read32Slow(s + 4);
    if ((v & 0xFFFF0000u) != 0xFFFF0000u) MemoryInline::Write32Slow(s + 4, v | 0xFFFF0000u);
}

// ---- amunisi: reload mengisi penuh. Butir: +0 u16 id, +8 u16 isi (13 bit bawah) ----
// kapasitas senjata, atau 0 bila bukan senjata yang bisa diisi
static uint32_t cheat_kapasitas(CpuContext *c, uint32_t mgr, uint32_t p) {
    if (!p) return 0;
    const uint32_t id = panggil(c, func_80035E98, mgr, p) & 0xFFFF;
    if (id == 82 || id == 16 || (panggil(c, func_80036BE8, id) & 0xFF) != 1) return 0;   // peluncur roket: sekali pakai
    const uint32_t n = panggil(c, func_80036B1C, id, uint32_t(int32_t(int8_t(panggil(c, func_80036C18, p))))) & 0xFFFF;
    return n >= 0x2000 ? 0 : n;
}
static uint32_t cheat_kurang(CpuContext *c, uint32_t mgr, uint32_t p) {   // kapasitas bila isinya belum penuh
    const uint32_t n = cheat_kapasitas(c, mgr, p);
    return n && (MemoryInline::Read16Slow(p + 8) & 0x1FFF) < n ? n : 0;
}
static bool cheat_bisa_reload(CpuContext *c) { return config().unlimited_ammo && cheat_kurang(c, c->gpr[3], c->gpr[4]); }
static bool cheat_reload(CpuContext *c) {
    if (!config().unlimited_ammo || panggil(c, func_8001EF78, 13)) return false;   // bit 13: reload sedang dilarang game
    const uint32_t p = c->gpr[4], n = cheat_kurang(c, c->gpr[3], p);
    if (!n) return false;
    const uint16_t lama = MemoryInline::Read16Slow(p + 8);
    MemoryInline::Write16Slow(p + 8, uint16_t((lama & 0xE000) | n));
    static int kali;
    if (kali++ < 20) host_log("[cheat] reload senjata %u: %u -> %u", MemoryInline::Read16Slow(p), lama & 0x1FFF, n);
    return true;
}

// ---- tiap masuk ruangan: stok pedagang dan uang ----
static void cheat_ruangan(CpuContext *c) {
    const uint32_t g = MemoryInline::Read32Slow(kPG);
    if (!g) return;
    const uint32_t uang = uint32_t(config().money);
    if (uang && MemoryInline::Read32Slow(g + 20392) < uang) {
        host_log("[cheat] uang %u -> %u", MemoryInline::Read32Slow(g + 20392), uang);
        MemoryInline::Write32Slow(g + 20392, uang);
    }
    if (!config().all_weapon_in_shop || panggil(c, func_8001EF78 , 19)) return;   // bit 19: Ada, daftar jualnya sendiri
    // semua yang dijual kepada Leon sepanjang permainan dan sesudah tamat; yang bukan senjata disaring lewat itemType
    static const uint16_t calon[] = {0x23, 0x2C, 0x2E, 0x30, 0x35, 0x44, 0x43, 0x25, 0x42, 0x21, 0x40, 0x27, 0x29, 0x2F, 0x36, 0x94, 0x45,
                                     0xAA, 0x2D, 0x2A, 0x03, 0x6D, 0x37, 0x34, 0x41};
    uint32_t t = kModulRuang, n = 0;
    for (uint16_t id : calon) {
        const uint32_t jenis = panggil(c, func_80036BE8, id) & 0xFF;
        if (jenis != 1 && jenis != 9 && id != 0x35 && id != 0x6D) continue;
        MemoryInline::Write16Slow(t, id); MemoryInline::Write16Slow(t + 2, 1); MemoryInline::Write32Slow(t + 4, 0);
        t += 8; n++;
    }
    MemoryInline::Write16Slow(t, 0xFFFF);
    panggil(c, func_8003B77C, kDataPedagang, kModulRuang, 2);
    static int kali;
    if (kali++ < 3) host_log("[cheat] %u senjata ditambahkan ke pedagang", n);
}

// ---- darah pulih sendiri. Dipanggil dari cPlayer::move, jadi berhenti selama inventaris, jeda, dan muat ruangan.
// pG: +20404 s16 darah pemain, +20406 s16 maksimum (juga saat memainkan Ashley atau Ada); +20408 dan +20410 Ashley yang dikawal.
// Yang sudah mati tidak dihidupkan.
static void cheat_pulih(uint32_t at, float persen, uint32_t lewat, float &sisa) {
    const int darah = int16_t(MemoryInline::Read16Slow(at)), maks = int16_t(MemoryInline::Read16Slow(at + 2));
    if (persen <= 0 || darah <= 0 || darah >= maks) { sisa = 0; return; }
    sisa += float(maks) * persen / 100.0f * float(lewat) / 60.0f;
    const int tambah = int(sisa);
    if (!tambah) return;
    sisa -= float(tambah);
    MemoryInline::Write16Slow(at, uint16_t(std::min(darah + tambah, maks)));
}
static void cheat_regen() {
    const Config &k = config();
    if (k.regen_health <= 0 && k.regen_ashley_health <= 0) return;
    static uint32_t lalu; static float sisa[2];
    const uint32_t kini = uint32_t(g_retrace), lewat = kini - lalu;      // 60 per detik
    lalu = kini;
    const uint32_t g = MemoryInline::Read32Slow(kPG);
    if (!g || lewat > 12) { sisa[0] = sisa[1] = 0; return; }             // baru mulai atau sesudah jeda
    cheat_pulih(g + 20404, k.regen_health, lewat, sisa[0]);
    cheat_pulih(g + 20408, k.regen_ashley_health, lewat, sisa[1]);
}

// ---- QTE. Prompt bertanda 2 (ACTCTR_ENFORCE_EXEC) adalah adegan yang harus dijawab pemain; prompt biasa (pintu, tendang,
// bicara) tidak memilikinya. Ada 87 prompt QTE di main.dol dan modul, dan jawabannya dibaca dengan tiga cara: checkButton,
// pemeriksa tombol umum, atau keadaan tombol langsung (melepaskan cengkeraman, beberapa adegan st2 dan st3). Karena itu
// tombol yang diminta ditulis ke keadaan tombol game sesudah PadRead, tiap frame selama promptnya terpasang: cukup untuk
// tekan berulang maupun sekali. Prompt yang punya fungsi juga langsung dijawab checkButton, tanpa menunggu frame berikutnya. ----
static uint64_t g_qteSampai;
static uint32_t g_qteTombol;
// operasi alat, bukan adegan cepat: berenang, derek, meluncur, jetski, menembak, kemudi
static bool qte_alat(uint32_t jenis) { return jenis == 17 || jenis == 20 || jenis == 27 || jenis == 49 || jenis == 65 || jenis == 66; }
// kode tombol prompt (tabel 802CC63C milik checkButton) -> bit di separuh bawah keadaan tombol
static uint32_t qte_bit(uint32_t tombol) {
    switch (tombol) {
        case 1: case 2: case 14: return 0x00080000u;   // A
        case 3: return 0x00C00000u;                    // L + R
        case 4: return 0x000C0000u;                    // A + B
        case 5: return 0x00040000u;                    // B
        case 6: return 0x00020000u;                    // X
        case 7: return 0x00010000u;                    // Y
        case 9: return 0x08000000u;
        case 10: return 0x04000000u;
        case 11: return 0xC008000Fu;                   // goyang stik (80136E34): arah, dan dua tombol yang juga dihitung
        default: return 0;
    }
}
// sesudah cActionButton::set: kode tombolnya sudah disesuaikan game dengan jenis kontroler
static void cheat_qte_pasang(uint32_t daftar, uint32_t jenis, uint32_t fungsi, uint32_t tanda) {
    const uint32_t n = MemoryInline::Read8Slow(daftar + 64);
    if (!(tanda & 2) || !n || n > 8) return;
    const uint32_t tombol = MemoryInline::Read8Slow(daftar + 68 + (n - 1) * 24 + 15), bit = qte_alat(jenis) ? 0 : qte_bit(tombol);
    static uint32_t lalu;
    const uint32_t kini = jenis << 8 | tombol;
    if (kini != lalu || g_retrace > g_qteSampai + 60) host_log("[qte] prompt jenis=%u tombol=%u fungsi=0x%08X tanda=0x%X%s", jenis, tombol, fungsi, tanda, bit ? "" : " (tidak dijawab otomatis)");
    lalu = kini;
    g_qteSampai = g_retrace + 5;
    g_qteTombol = bit;
}
static bool cheat_qte_jawab(uint32_t kerja) {
    return config().auto_qte && (MemoryInline::Read32Slow(kerja + 20) & 2) && MemoryInline::Read32Slow(kerja + 4) &&
           !qte_alat(MemoryInline::Read8Slow(kerja + 12)) && qte_bit(MemoryInline::Read8Slow(kerja + 15));
}
static void cheat_qte_tekan() {
    if (!config().auto_qte || !g_qteTombol || g_retrace > g_qteSampai) return;
    // beberapa prompt menolak bila tombol aksi lain ikut tertekan
    MemoryInline::Write32Slow(kKey + 16, MemoryInline::Read32Slow(kKey + 16) & ~0x00050000u);
    MemoryInline::Write32Slow(kKey + 20, (MemoryInline::Read32Slow(kKey + 20) & ~0x0CCF0000u) | g_qteTombol);
    MemoryInline::Write32Slow(kKey + 28, (MemoryInline::Read32Slow(kKey + 28) & ~0x0CCF0000u) | g_qteTombol);
}
