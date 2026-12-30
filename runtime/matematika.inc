// Fungsi matematika terpanas dalam versi asli mesin. Hasil terjemahannya benar tetapi mahal: paired single satu per satu, dan
// matriks kulit karakter ada di locked cache, yang tiap bacaannya lewat jalur lambat. Urutan operasi dan pembulatannya sama
// dengan instruksi aslinya. Simulasi dengan SIM_UJI_MAT=1 menjalankan keduanya dan membandingkan hasilnya bit demi bit.
// Disertakan dari guest.cpp sebelum hooks.inc.
static inline uint32_t mbe(const uint8_t *p) { uint32_t w; std::memcpy(&w, p, 4); return __builtin_bswap32(w); }
static inline float mf(const uint8_t *p) { const uint32_t w = mbe(p); float f; std::memcpy(&f, &w, 4); return f; }
static inline void mt(uint8_t *p, float f) { uint32_t w; std::memcpy(&w, &f, 4); w = __builtin_bswap32(w); std::memcpy(p, &w, 4); }
static inline uint8_t *mtulis(uint32_t a, uint32_t n) { return const_cast<uint8_t *>(guest_ptr(a, n)); }

// PSMTXConcat: r5 = r3 x r4, matriks 3x4
static bool mat_kali(CpuContext *c) {
    const uint8_t *pa = guest_ptr(c->gpr[3], 48), *pb = guest_ptr(c->gpr[4], 48);
    uint8_t *pd = mtulis(c->gpr[5], 48);
    if (!pa || !pb || !pd) return false;
    float a[12], b[12], d[12];
    for (int i = 0; i < 12; i++) { a[i] = mf(pa + i * 4); b[i] = mf(pb + i * 4); }
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 4; j++) {
            float h = b[j] * a[4 * i];
            h = __builtin_fmaf(b[4 + j], a[4 * i + 1], h);
            h = __builtin_fmaf(b[8 + j], a[4 * i + 2], h);
            if (j >= 2) h = __builtin_fmaf(j == 3 ? 1.0f : 0.0f, a[4 * i + 3], h);
            d[4 * i + j] = h;
        }
    for (int i = 0; i < 12; i++) mt(pd + i * 4, d[i]);
    return true;
}
// PSVECNormalize: r4 = r3 / |r3|, satu langkah Newton seperti aslinya
static bool mat_satuan(CpuContext *c) {
    const uint8_t *p = guest_ptr(c->gpr[3], 12);
    uint8_t *q = mtulis(c->gpr[4], 12);
    if (!p || !q) return false;
    const float x = mf(p), y = mf(p + 4), z = mf(p + 8);
    const float s = __builtin_fmaf(z, z, x * x) + y * y;
    const double e = 1.0 / __builtin_sqrt(double(s));
    const float e2 = float(e * e), h = float(e * 0.5);
    const float k = -__builtin_fmaf(e2, s, -3.0f), r = k * h;
    mt(q, x * r); mt(q + 4, y * r); mt(q + 8, z * r);
    return true;
}
// kulit karakter: r5 butir dari r4, matriks 48 byte per tulang di 0xE0000000. PANJANG 2: titik s16, 1: normal s8
template <int PANJANG> static bool mat_kulit(CpuContext *c) {
    const uint32_t g = c->gqr[6], n = c->gpr[5];
    constexpr uint32_t JENIS = PANJANG == 2 ? 7 : 6;
    if ((g & 7) != JENIS || (g >> 16 & 7) != JENIS || !n || n > 65536) return false;
    const uint8_t *s = guest_ptr(c->gpr[4], n * 4 * PANJANG), *lc = guest_ptr(0xE0000000u, 0x4000);
    uint8_t *d = mtulis(c->gpr[3], n * 3 * PANJANG);
    if (!s || !d || !lc) return false;
    auto skala = [](uint32_t e) { return __builtin_ldexpf(1.0f, int(e & 63) - int((e & 32) << 1)); };
    const float masuk = 1.0f / skala(g >> 24), keluar = skala(g >> 8);
    auto baca = [](const uint8_t *p) -> int { if constexpr (PANJANG == 2) return int16_t(p[0] << 8 | p[1]); else return int8_t(p[0]); };
    auto tulang = [](const uint8_t *p) -> int { if constexpr (PANJANG == 2) return int16_t(p[6] << 8 | p[7]); else return p[3]; };   // lha dan lbz
    auto simpan = [keluar](uint8_t *p, float v) {
        constexpr float B = PANJANG == 2 ? 32767.0f : 127.0f;
        v *= keluar;
        const int k = v > B ? int(B) : v > -B - 1 ? int(v) : v <= -B - 1 ? -int(B) - 1 : 0;   // yang terakhir: NaN
        if constexpr (PANJANG == 2) { p[0] = uint8_t(k >> 8); p[1] = uint8_t(k); } else p[0] = uint8_t(k);
    };
    for (uint32_t i = 0; i < n; i++)   // periksa dulu: indeks di luar locked cache dikerjakan kode aslinya
        if (const int t = tulang(s + i * 4 * PANJANG); t < 0 || t * 48 + 48 > 0x4000) return false;
    int siap = -1;
    float m[12];
    for (uint32_t i = 0; i < n; i++, s += 4 * PANJANG, d += 3 * PANJANG) {
        const int t = tulang(s);
        if (t != siap) { for (int k = 0; k < 12; k++) m[k] = mf(lc + t * 48 + k * 4); siap = t; }
        const float x = baca(s) * masuk, y = baca(s + PANJANG) * masuk, z = baca(s + 2 * PANJANG) * masuk;
        for (int k = 0; k < 3; k++)
            simpan(d + k * PANJANG, __builtin_fmaf(m[6 + k], z, __builtin_fmaf(m[3 + k], y, __builtin_fmaf(m[k], x, m[9 + k]))));
    }
    return true;
}
// __ieee754_sqrt: pustaka C game menghitungnya bit demi bit. Keduanya dibulatkan benar, jadi hasilnya sama persis
static bool mat_akar(CpuContext *c) {
    const double x = c->fpr[1].d;
    if (!(x > 0.0) || x > 1.7976931348623157e308) return x == 0.0;   // negatif, NaN, tak hingga: kode asli (menulis errno)
    c->fpr[1].d = __builtin_sqrt(x);
    return true;
}

#ifndef __SWITCH__
// jalankan versi asli mesin, simpan hasilnya, pulihkan, jalankan kode game, bandingkan
static void mat_uji(const char *nama, CpuContext *c, bool (*baru)(CpuContext *), void (*asli)(CpuContext *), uint32_t hasil, uint32_t n) {
    static std::map<std::string, std::pair<uint64_t, uint64_t>> hitung;
    auto &[kali, beda] = hitung[nama];
    const CpuContext awal = *c;
    uint8_t *p = n ? mtulis(hasil, n) : nullptr;
    std::vector<uint8_t> semula, h;
    if (p) semula.assign(p, p + n);
    const bool ok = baru(c);
    const uint64_t f = c->fpr[1].raw;
    if (p) { h.assign(p, p + n); std::memcpy(p, semula.data(), n); }
    *c = awal;
    asli(c);
    if (!ok) { static std::map<std::string, int> g; if (g[nama]++ < 3) host_log("[mat] %s dikerjakan kode asli: r3=%08X r4=%08X r5=%08X gqr6=%08X", nama, awal.gpr[3], awal.gpr[4], awal.gpr[5], awal.gqr[6]); return; }
    const bool sama = p ? !std::memcmp(p, h.data(), n) : f == c->fpr[1].raw;
    if (!sama && beda++ < 3) { host_log("[mat] %s BEDA (n=%u gqr6=%08X)", nama, n, awal.gqr[6]); for (uint32_t i = 0; p && i < n; i++) if (p[i] != h[i]) { host_log("[mat]   byte %u asli %02X baru %02X", i, p[i], h[i]); break; } 
        if (n == 48 && p) { const uint8_t *x = guest_ptr(awal.gpr[3], 48), *y = guest_ptr(awal.gpr[4], 48); std::string s;
            for (int i = 0; i < 12; i++) { char b[12]; snprintf(b, 12, " %08X", mbe(x + i * 4)); s += b; } for (int i = 0; i < 12; i++) { char b[12]; snprintf(b, 12, " %08X", mbe(y + i * 4)); s += b; }
            for (int i = 0; i < 12; i++) { char b[12]; snprintf(b, 12, " %08X", mbe(p + i * 4)); s += b; } host_log("[matm]%s %08X %08X %08X", s.c_str(), awal.gpr[3], awal.gpr[4], awal.gpr[5]); } }
    if (++kali == 1000 || kali % 5000000 == 0) host_log("[mat] %s: %llu kali, %llu beda", nama, (unsigned long long)kali, (unsigned long long)beda);
}
static const bool g_ujiMat = getenv("SIM_UJI_MAT");
#define MAT(alamat, nama, baru, hasil, n) ASLI(alamat) \
    extern "C" void __wrap_func_##alamat(CpuContext *c) { \
        if (g_ujiMat) mat_uji(nama, c, baru, __real_func_##alamat, hasil, n); \
        else if (!baru(c)) __real_func_##alamat(c); }
#else
#define MAT(alamat, nama, baru, hasil, n) ASLI(alamat) \
    extern "C" void __wrap_func_##alamat(CpuContext *c) { if (!baru(c)) __real_func_##alamat(c); }
#endif
