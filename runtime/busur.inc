// Busur Krauser (barang 0x52, modul wep28) untuk semua karakter. Aslinya hanya ada di Mercenaries: tabel berkas senjata milik Leon
// kosong di nomor 28, sehingga game tetap memegang senjata sebelumnya. Gerakan membidik dan memanah ada di berkas busurnya sendiri;
// yang diambil dari berkas Krauser hanya anak panahnya: butir 0x89 model, 0x8A gambar, 0x8C gerakan. Disertakan dari hooks.inc.
constexpr uint32_t kBusur = 0x52, kNoBusur = 28;
constexpr uint32_t kBerkasSenjata = 0x802DDCE0u, kBerkasSenjataKrauser = 0x802DE300u;      // wep_data_leon / krauser, 8 byte tiap nomor
constexpr uint32_t kPanah = kKarakterUjung - 0x4000;    // ujung ruang karakter; berkas dan jurus terbesar berhenti jauh sebelumnya
static bool busur_cerita() { const uint32_t g = t32(kPG); return g && !MemoryInline::Read8Slow(g + 20424); }   // pl_type 0; Mercenaries dibiarkan asli

static bool busur_muat() {                              // anak panah ke kPanah; sekali saja
    static int hasil = -1; if (hasil >= 0) return hasil;
    hasil = 0;
    if (g_gerakUjung > kPanah) { host_log("[busur] ruang karakter penuh"); return false; }
    FILE *f = std::fopen((g_gameDir + "/Em/pl0a.das").c_str(), "rb");
    if (!f) { host_log("[busur] pl0a.das tidak ada"); return false; }
    uint8_t t[0x98 * 4]; uint32_t a = kPanah + 0x40; bool baik = !std::fseek(f, 0x400, SEEK_SET) && std::fread(t, 1, sizeof t, f) == sizeof t;
    static const uint8_t butir[3] = {0x89, 0x8A, 0x8C};
    for (uint32_t i = 0; i < 3 && baik; i++) {
        const uint32_t o = mbe(t + butir[i] * 4), u = mbe(t + butir[i] * 4 + 4);
        baik = o >= 0x40 && u > o && a + (u - o) <= kKarakterUjung && !std::fseek(f, long(0x400 + o), SEEK_SET) && std::fread(mtulis(a, u - o), 1, u - o, f) == u - o;
        if (baik) MemoryInline::Write32Slow(kPanah + i * 4, a);
        a = (a + (u - o) + 31) & ~31u;
    }
    std::fclose(f);
    host_log("[busur] anak panah %s", baik ? "siap" : "gagal dibaca");
    return hasil = baik;
}
// sebelum berkas senjata dibaca: beri nomor 28 di tabel Leon isi milik Krauser
static void busur_berkas(uint32_t no) {
    if (no == kNoBusur && busur_cerita() && busur_muat())
        MemoryInline::Write32Slow(kBerkasSenjata + kNoBusur * 8, t32(kBerkasSenjataKrauser + kNoBusur * 8));
}
// sebelum senjata dipasang: berkas Leon hanya punya 0x85 butir, jadi 0x89-0x8C bebas (berisi nama jenis yang tidak dibaca game)
static void busur_pasang() {
    if (!busur_cerita() || MemoryInline::Read8Slow(t32(kPG) + 20416) != kNoBusur || !busur_muat()) return;
    const uint32_t arsip = t32(t32(kPG) + 80);
    if (t32(arsip) > 0x86) return;
    static const uint8_t butir[3] = {0x89, 0x8A, 0x8C};
    for (uint32_t i = 0; i < 3; i++) MemoryInline::Write32Slow(arsip + butir[i] * 4, t32(kPanah + i * 4) - arsip);
}
// Anak panah tidak dijual dan tidak ada di cerita, jadi busurnya tidak pernah habis. Butir: r4
static bool busur_butir(uint32_t butir) { return butir && t16(butir) == kBusur && busur_cerita(); }

// Pratinjau 3D di inventaris: pemasang busurnya aslinya hanya dipanggil untuk Krauser. Nomor senjata ada di r26 pemanggil, r3 = jenis.
extern "C" void func_81825C70(CpuContext *);            // wep28Init (Sscrn)
static bool busur_pratinjau(CpuContext *c) {
    if (c->gpr[26] != kNoBusur || !busur_cerita()) return false;
    func_81825C70(c);
    return true;
}
