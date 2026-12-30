// Cheat auto_puzzle. Puzzle game ini memakai menu pesan: SceMesSet menampilkan pilihan, SceMesGetSelection membaca jawaban.
// Untuk pemanggil yang dikenal (dari alamat kembali), menunya dilewati dan langkah yang benar dikembalikan, jadi animasi, suara,
// dan tanda "selesai" tetap dikerjakan kode game sendiri. Jawabannya dihitung dari tabel di modul versi Wii.
// Puzzle geser (r20e) punya fungsi "pasang susunan benar" sendiri. Disertakan dari hooks.inc.
extern "C" void func_8199E6D4(CpuContext *);   // r20e: semua keping ditaruh di susunan benar
static inline uint32_t bss_penuh(uint32_t a) { return a - 0x823AC000u + kModulBss; }   // alamat bss pada gabungan 146 modul
static inline int tk8(uint32_t a) { return int8_t(MemoryInline::Read8Slow(a)); }

// r105, lambang di pintu rumah kepala desa: putaran 90 derajat sampai tegak atau berbalik penuh terhadap sumbu Y
using Putar = std::array<int8_t, 9>;
static Putar putar_kali(const Putar &a, const Putar &b) {
    Putar r{};
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++) r[i * 3 + j] = int8_t(r[i * 3 + j] + a[i * 3 + k] * b[k * 3 + j]);
    return r;
}
static int lambang_langkah(const Putar &m0) {          // pilihan 1-4 = X+, X-, Y-, Y+
    static const Putar gerak[4] = {{1,0,0, 0,0,-1, 0,1,0}, {1,0,0, 0,0,1, 0,-1,0}, {0,0,-1, 0,1,0, 1,0,0}, {0,0,1, 0,1,0, -1,0,0}};
    static const Putar benar[2] = {{1,0,0, 0,1,0, 0,0,1}, {-1,0,0, 0,1,0, 0,0,-1}};
    std::vector<std::pair<Putar, int>> q;               // keadaan dan langkah pertamanya
    std::set<Putar> pernah;                             // keadaan awal sengaja tidak dianggap selesai: game baru memeriksa sesudah memutar
    for (int g = 0; g < 4; g++) { const Putar t = putar_kali(gerak[g], m0); if (pernah.insert(t).second) q.push_back({t, g + 1}); }
    for (size_t i = 0; i < q.size(); i++) {
        const auto [m, awal] = q[i];
        if (m == benar[0] || m == benar[1]) return awal;
        for (const Putar &g : gerak) { const Putar t = putar_kali(g, m); if (pernah.insert(t).second) q.push_back({t, awal}); }
    }
    return 0;
}
static int lambang_baca(uint32_t objek) {
    if (!objek) return 0;
    Putar m;
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
        const uint32_t w = MemoryInline::Read32Slow(objek + 12 + uint32_t(i * 16 + j * 4));
        float f; std::memcpy(&f, &w, 4);
        m[size_t(i * 3 + j)] = int8_t(f > 0.5f ? 1 : f < -0.5f ? -1 : 0);
    }
    return lambang_langkah(m);
}
// r117, tiga lampu gereja: tiap putaran mengurangi satu, 0 kembali ke 3
static int lampu_langkah(uint32_t penunjuk, int benar) {
    const uint32_t w = MemoryInline::Read32Slow(bss_penuh(penunjuk));
    if (!w) return 0;
    for (int i = 0; i < 3; i++) if (tk8(w + 3 + uint32_t(i)) != benar) return i + 1;
    return 4;                                           // semua pas: nyalakan
}

// Urutan tetap dari keadaan awal, yang selalu disetel ulang game tiap puzzle dibuka
struct Urutan { uint32_t mulai, menu, jawab; const char *nama, *langkah; };
static const Urutan kUrutan[] = {
    {0x81945640, 0x81945694, 0x8194569C, "simbol r108", "1112221"},
    {0x8195AB64, 0x8195ABB8, 0x8195ABC0, "simbol r118", "1112221"},
    {0x81A56DE0, 0x81A56E34, 0x81A56E3C, "simbol (bab Ada)", "1112221"},
    {0x81991B04, 0x81991B64, 0x81991B68, "panel lukisan r209", "12345"},
    {0x819E8A84, 0x819E8B38, 0x819E8B50, "terminal r307", "111223"},
};
static size_t g_langkah[std::size(kUrutan)];

static void teka_log(const char *nama, int pilih) { static int n; if (n++ < 60) host_log("[cheat] puzzle %s: pilihan %d", nama, pilih); }
// jawaban untuk pemanggil ini, 0 = biarkan pemain memilih
static int teka_jawab(uint32_t lr, bool pakai) {
    int r = 0; const char *nama = "";
    switch (lr) {
    case 0x819410CC: case 0x81941114: case 0x81941120: { nama = "lambang r105";
        const uint32_t w = MemoryInline::Read32Slow(bss_penuh(0x823AD000u)); r = w ? lambang_baca(MemoryInline::Read32Slow(w + 20)) : 0; break; }
    case 0x8195ED1C: case 0x8195ED20: nama = "lampu gereja r117"; r = lampu_langkah(0x823AD108u, 0); break;
    case 0x81A5A340: case 0x81A5A344: nama = "lampu gereja (bab Ada)"; r = lampu_langkah(0x823ADDA8u, 2); break;
    case 0x8195EE00: case 0x8195EE04: case 0x81A5A424: case 0x81A5A428: nama = "putar lampu"; r = 1; break;
    default:
        for (size_t i = 0; i < std::size(kUrutan); i++) {
            const Urutan &u = kUrutan[i];
            if (lr != u.menu && lr != u.jawab) continue;
            if (g_langkah[i] >= std::strlen(u.langkah)) return 0;      // habis tetapi belum selesai: serahkan ke pemain
            nama = u.nama; r = u.langkah[g_langkah[i]] - '0';
            if (pakai) g_langkah[i]++;
        }
    }
    if (r && pakai) teka_log(nama, r);
    return r;
}
static bool teka_menu(CpuContext *c) {                  // true = jangan tampilkan menunya
    if (!config().auto_puzzle || c->lr < kModulAwal) return false;
    for (size_t i = 0; i < std::size(kUrutan); i++) if (c->lr == kUrutan[i].mulai) g_langkah[i] = 0;
    return teka_jawab(c->lr, false) != 0;
}
static bool teka_pilih(CpuContext *c) {
    if (!config().auto_puzzle || c->lr < kModulAwal) return false;
    const int r = teka_jawab(c->lr, true);
    if (r) c->gpr[3] = uint32_t(r);
    return r != 0;
}
static void teka_geser(CpuContext *c, uint32_t papan) { // r3 = hasil pemeriksaan "sudah benar"
    if (!config().auto_puzzle || c->gpr[3]) return;
    panggil(c, func_8199E6D4, papan);
    c->gpr[3] = 1;
    teka_log("lukisan geser r20e", 1);
}

#ifndef __SWITCH__
// SIM_UJI_TEKA=1: puzzle tiruan di memori kosong, digerakkan dan diperiksa oleh fungsi asli game
extern "C" void func_8199E638(CpuContext *); extern "C" void func_8014E4A0(CpuContext *);
extern "C" void func_80181E70(CpuContext *); extern "C" void func_80181C5C(CpuContext *); extern "C" void func_81941450(CpuContext *);
static void teka_uji(CpuContext *c) {
    static const bool uji = getenv("SIM_UJI_TEKA"); static int tunggu;
    if (!uji || ++tunggu != 600) return;
    const CpuContext awal = *c;
    auto w32 = [](uint32_t a, uint32_t v) { MemoryInline::Write32Slow(a, v); };
    auto wf = [&](uint32_t a, float f) { uint32_t v; std::memcpy(&v, &f, 4); w32(a, v); };
    auto pilih = [&](uint32_t lr) { c->lr = lr; c->gpr[3] = 0; func_8014E4A0(c); return int(c->gpr[3]); };
    const uint32_t R = kModulRuang + 0x800;
    // papan geser
    for (uint32_t i = 0; i < 0x800; i += 4) w32(R + i, 0);
    static const int8_t acak[9] = {1, 4, 0, 2, -1, 3, 5, 7, 6}, benar[9] = {0, 3, 6, 1, 4, 7, 2, 5, -1};   // [x][y]
    for (uint32_t i = 0; i < 9; i++) MemoryInline::Write8Slow(R + 0x178 + i * 16 + 12, uint8_t(acak[i]));
    c->gpr[3] = R; func_8199E638(c); const uint32_t h1 = c->gpr[3];
    int pas = 0; for (uint32_t i = 0; i < 9; i++) pas += tk8(R + 0x178 + i * 16 + 12) == benar[i];
    c->gpr[3] = R; __real_func_8199E638(c);
    host_log("[teka] geser: hasil=%u, %d/9 keping benar, pemeriksaan asli game=%u", h1, pas, c->gpr[3]);
    // lambang: semua 24 arah
    const uint32_t tunjuk = bss_penuh(0x823AD000u), lama = MemoryInline::Read32Slow(tunjuk), W = R + 0x300, O = R + 0x400, M = R + 0x500, T = R + 0x540;
    std::vector<Putar> arah{{1,0,0, 0,1,0, 0,0,1}}; std::set<Putar> ada{arah[0]};
    const Putar px{1,0,0, 0,0,-1, 0,1,0}, py{0,0,1, 0,1,0, -1,0,0};
    for (size_t i = 0; i < arah.size(); i++) for (const Putar &g : {px, py}) { const Putar t = putar_kali(g, arah[i]); if (ada.insert(t).second) arah.push_back(t); }
    w32(tunjuk, W); w32(W + 20, O);
    int lulus = 0, terbanyak = 0;
    for (const Putar &a : arah) {
        for (uint32_t i = 0; i < 3; i++) for (uint32_t j = 0; j < 4; j++) wf(O + 12 + i * 16 + j * 4, j < 3 ? float(a[i * 3 + j]) : 0.0f);
        for (int n = 1; n <= 6; n++) {
            const int s = pilih(0x81941120u);
            if (s < 1 || s > 4) break;
            c->gpr[1] = awal.gpr[1]; c->gpr[3] = M; c->gpr[4] = s <= 2 ? 'x' : 'y'; c->fpr[1].d = (s == 1 || s == 4 ? 1 : -1) * double(90 * 0.017453292f);
            func_80181E70(c);
            c->gpr[3] = M; c->gpr[4] = O + 12; c->gpr[5] = T; func_80181C5C(c);
            for (uint32_t i = 0; i < 48; i += 4) w32(O + 12 + i, MemoryInline::Read32Slow(T + i));
            func_81941450(c);
            if (c->gpr[3]) { lulus++; terbanyak = std::max(terbanyak, n); break; }
        }
    }
    w32(tunjuk, lama);
    host_log("[teka] lambang: %d dari %zu arah selesai menurut game, paling banyak %d putaran", lulus, arah.size(), terbanyak);
    // lampu gereja
    struct { uint32_t p, menu, putar; int benar; } L[] = {{0x823AD108u, 0x8195ED20u, 0x8195EE04u, 0}, {0x823ADDA8u, 0x81A5A344u, 0x81A5A428u, 2}};
    for (auto &l : L) {
        const uint32_t t = bss_penuh(l.p), dulu = MemoryInline::Read32Slow(t); w32(t, W);
        int ok = 0;
        for (int k = 0; k < 64; k++) {
            int s[3] = {k & 3, k >> 2 & 3, k >> 4};
            for (int n = 0; n < 12; n++) {
                for (uint32_t i = 0; i < 3; i++) MemoryInline::Write8Slow(W + 3 + i, uint8_t(s[i]));
                const int g = pilih(l.menu);
                if (g == 4) { ok += s[0] == l.benar && s[1] == l.benar && s[2] == l.benar; break; }
                if (g < 1 || g > 3 || pilih(l.putar) != 1) break;
                s[g - 1] = (s[g - 1] + 3) & 3;
            }
        }
        w32(t, dulu);
        host_log("[teka] lampu %08X: %d dari 64 keadaan selesai", l.p, ok);
    }
    *c = awal;
}
#endif
