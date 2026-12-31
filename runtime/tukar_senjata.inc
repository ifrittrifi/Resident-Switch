// Cheat weapon_swap: di inventaris, senjata atau barang yang sedang diangkat diganti senjata dengan R3 (berikutnya) atau L3
// (sebelumnya). Barang semula ikut dalam giliran, jadi bisa kembali tanpa membatalkan.
// Yang diubah butir inventarisnya sendiri; bentuk dan modelnya dipasang fungsi game yang juga dipakai saat menggabung barang.
// Semua model senjata sudah termuat selama layar inventaris terbuka. Disertakan dari hooks.inc.
// pzlPlayer: +8 daftar keping, +16 di tangan, +20 barang baru, +48 papan aktif. pzlPiece: +4 bentuk, +12/+16 pusat, +20/+24 letak,
// +32 arah, +33 tempat (2 = di tangan), +36 butir, +40 model. Butir: +0 id, +2 jumlah, +6 tingkat, +8 peluru.
extern "C" void func_8013C888(CpuContext *);   // searchItemPieceData(id, tabel)
extern "C" void func_8013CC30(CpuContext *);   // pzlPiece::init(bentuk)
extern "C" void func_8013C920(CpuContext *);   // pzlPiece::orientation(arah)
extern "C" void func_8182BF68(CpuContext *);   // pieceModelSet(keping)
extern "C" void func_800357B8(CpuContext *);   // cItemMgr::arm(butir)
extern "C" void func_80033F04(CpuContext *);   // cItemMgr::searchAt(butir)
extern "C" void func_800779AC(CpuContext *);   // SndCall
constexpr uint32_t kItemMgr = 0x8031F600u, kTabelKeping = 0x802DBBC8u;
struct Senjata { uint16_t id, jumlah, tingkat, peluru; };
static uint32_t g_tukarKeping;                  // keping yang sedang diangkat
static Senjata g_tukarAsli;                     // keadaannya saat diangkat

static uint16_t t16(uint32_t a) { return MemoryInline::Read16Slow(a); }
static uint32_t t32(uint32_t a) { return MemoryInline::Read32Slow(a); }
static float tf(uint32_t a) { const uint32_t v = t32(a); float f; std::memcpy(&f, &v, 4); return f; }
static void tsf(uint32_t a, float f) { uint32_t v; std::memcpy(&v, &f, 4); MemoryInline::Write32Slow(a, v); }

static void tukar_bunyi(CpuContext *c, uint32_t no) {
    const CpuContext s = *c;
    c->gpr[3] = 0; c->gpr[4] = no; for (int i = 5; i < 9; i++) c->gpr[i] = 0;
    func_800779AC(c);
    *c = s;
}
// senjata Leon, urut jenis: pistol, magnum, shotgun, senapan, otomatis, peledak; 0x52 busur Krauser (busur.inc)
static const std::vector<uint16_t> &tukar_daftar(CpuContext *c) {
    static std::vector<uint16_t> v;
    if (v.empty()) {
        for (uint16_t id : {0x23, 0x25, 0x27, 0x21, 0x03, 0x29, 0x2A, 0x37, 0x2C, 0x94, 0x2D, 0x2E, 0x2F, 0x30, 0x34, 0x41, 0x36, 0x35, 0x52, 0x6D})
            if (panggil(c, func_8013C888, id, kTabelKeping)) v.push_back(id);
        host_log("[cheat] %zu senjata bisa digilir di inventaris", v.size());
    }
    return v;
}
static void tukar_pasang(CpuContext *c, uint32_t pl, uint32_t p, const Senjata &s) {
    const uint32_t butir = t32(p + 36), bentuk = panggil(c, func_8013C888, s.id, kTabelKeping), papan = t32(pl + 48);
    if (!bentuk) return;
    MemoryInline::Write16Slow(butir, s.id); MemoryInline::Write16Slow(butir + 2, s.jumlah);
    MemoryInline::Write16Slow(butir + 6, s.tingkat); MemoryInline::Write16Slow(butir + 8, s.peluru);
    const uint32_t arah = MemoryInline::Read8Slow(p + 32);
    const float x = tf(p + 20), y = tf(p + 24);        // letak = tengah keping, dalam kotak
    panggil(c, func_8013CC30, p, bentuk);
    panggil(c, func_8013C920, p, arah);
    MemoryInline::Write8Slow(p + 33, 2);
    // tengahnya dipertahankan, tetapi keping tetap utuh di dalam papan dan pas dengan kotak
    int w = tk8(bentuk), h = tk8(bentuk + 1);
    if (arah & 1) std::swap(w, h);
    auto pas = [](float t, int n, int papanN) { const float s = float(n - 1) * 0.5f; return std::clamp(std::floor(t - s + 0.5f), 0.0f, float(std::max(0, papanN - n))) + s; };
    tsf(p + 20, pas(x, w, papan ? tk8(papan + 4) : 10)); tsf(p + 24, pas(y, h, papan ? tk8(papan + 5) : 6));
    panggil(c, func_8182BF68, p);
    if (t32(kItemMgr + 12) == butir) panggil(c, func_800357B8, kItemMgr, butir);    // yang sedang dipakai: pasang ulang
}
static void tukar_senjata(CpuContext *c) {              // tiap frame selama ada keping di tangan
    const uint32_t pl = c->gpr[3], p = t32(pl + 16);
    if (!config().weapon_swap || !p) return;
    const uint32_t butir = t32(p + 36);
    if (p != g_tukarKeping) {
        g_tukarKeping = p; g_gulir = 0;
        g_tukarAsli = {t16(butir), t16(butir + 2), t16(butir + 6), t16(butir + 8)};
    }
    const int geser = g_gulir; g_gulir = 0;
    if (!geser) return;
    const uint32_t g = t32(kPG);
    std::vector<uint16_t> d = tukar_daftar(c);
    if (std::find(d.begin(), d.end(), g_tukarAsli.id) == d.end()) d.insert(d.begin(), g_tukarAsli.id);
    const uint16_t kini = t16(butir);
    const auto di = std::find(d.begin(), d.end(), kini);
    if (di == d.end()) return;
    // bukan Leon, barang yang baru diambil atau dibeli, atau sedang dipasangi popor/teropong
    if (!g || MemoryInline::Read8Slow(g + 20424) || p == t32(pl + 20) || int32_t(panggil(c, func_80033F04, kItemMgr, butir)) < 0 ||
        (panggil(c, func_80035E98, kItemMgr, butir) & 0xFFFF) != kini) { tukar_bunyi(c, 11); return; }
    const int n = int(d.size()), i = int(di - d.begin());
    Senjata s{d[size_t(((i + geser) % n + n) % n)], 1, 0, 0};
    if (s.id == g_tukarAsli.id) s = g_tukarAsli;        // kembali ke senjata semula: tingkat dan pelurunya utuh
    else if ((panggil(c, func_80036BE8, s.id) & 0xFF) == 1) s.peluru = uint16_t(panggil(c, func_80036B1C, s.id, 1) & 0x1FFF);
    tukar_pasang(c, pl, p, s);
    tukar_bunyi(c, 10);
    static int kali; if (kali++ < 60) host_log("[cheat] senjata 0x%02X -> 0x%02X, peluru %u", kini, s.id, s.peluru);
}
static void tukar_batal(CpuContext *c) {                // tombol B: senjata semula kembali ke tempatnya
    const uint32_t pl = c->gpr[3], p = t32(pl + 16);
    if (!p || p != g_tukarKeping) return;
    if (t16(t32(p + 36)) != g_tukarAsli.id) tukar_pasang(c, pl, p, g_tukarAsli);
}

#ifndef __SWITCH__
// perintah skrip simulasi: "simpan" membuka layar simpan persis seperti mesin tik (CardSave 80022998), "isitas" menulis isi inventaris
int g_simSimpan, g_simIsi, g_simSenjata; char g_simKarakter[24], g_simEvt[24], g_simMusuh[24];
extern "C" void func_80151FF4(CpuContext *);   // TaskExec(slot, fungsi, argumen)
static void tukar_sim(CpuContext *c) {
    if (g_simSimpan) { g_simSimpan = 0; MemoryInline::Write8Slow(t32(kPG) + 20386, 0); panggil(c, func_80151FF4, 1, 0x8002278Cu, 1); host_log("[skrip] layar simpan"); }
    if (g_simIsi) {
        g_simIsi = 0;
        const uint32_t a = t32(kItemMgr + 20), n = t32(kItemMgr + 28), pakai = t32(kItemMgr + 12);
        for (uint32_t i = 0; i < n && i < 400; i++) {
            const uint32_t p = a + i * 14;
            if (MemoryInline::Read8Slow(p + 4) & 1) host_log("[tas] #%u id=0x%02X jumlah=%u tingkat=%04X peluru=%u letak=%d,%d arah=%u%s", i, t16(p), t16(p + 2), t16(p + 6), t16(p + 8) & 0x1FFF, tk8(p + 10), tk8(p + 11), MemoryInline::Read8Slow(p + 12), p == pakai ? " DIPAKAI" : "");
        }
        host_log("[tas] senjata aktif: id=0x%02X", t16(kItemMgr + 16));
    }
}
#endif
