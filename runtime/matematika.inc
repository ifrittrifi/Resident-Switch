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
// vektor SDK: tambah, kurang, kali angka, kali silang, matriks x titik
struct Vek { float x, y, z; };
static inline Vek vbaca(const uint8_t *p) { return {mf(p), mf(p + 4), mf(p + 8)}; }
static inline void vtulis(uint8_t *p, const Vek &v) { mt(p, v.x); mt(p + 4, v.y); mt(p + 8, v.z); }
static bool vek_tambah(CpuContext *c) {
    const uint8_t *a = guest_ptr(c->gpr[3], 12), *b = guest_ptr(c->gpr[4], 12); uint8_t *d = mtulis(c->gpr[5], 12);
    if (!a || !b || !d) return false;
    const Vek p = vbaca(a), q = vbaca(b); vtulis(d, {p.x + q.x, p.y + q.y, p.z + q.z});
    return true;
}
static bool vek_kurang(CpuContext *c) {
    const uint8_t *a = guest_ptr(c->gpr[3], 12), *b = guest_ptr(c->gpr[4], 12); uint8_t *d = mtulis(c->gpr[5], 12);
    if (!a || !b || !d) return false;
    const Vek p = vbaca(a), q = vbaca(b); vtulis(d, {p.x - q.x, p.y - q.y, p.z - q.z});
    return true;
}
static bool vek_silang(CpuContext *c) {
    const uint8_t *a = guest_ptr(c->gpr[3], 12), *b = guest_ptr(c->gpr[4], 12); uint8_t *d = mtulis(c->gpr[5], 12);
    if (!a || !b || !d) return false;
    const Vek p = vbaca(a), q = vbaca(b);
    vtulis(d, {__builtin_fmaf(p.y, q.z, -(q.y * p.z)), -__builtin_fmaf(p.x, q.z, -(q.x * p.z)), -__builtin_fmaf(p.y, q.x, -(q.y * p.x))});
    return true;
}
static bool mat_titik(CpuContext *c) {                      // PSMTXMultVec: r5 = r3 x r4
    const uint8_t *m = guest_ptr(c->gpr[3], 48), *a = guest_ptr(c->gpr[4], 12); uint8_t *d = mtulis(c->gpr[5], 12);
    if (!m || !a || !d) return false;
    const Vek v = vbaca(a); float h[3];
    for (int i = 0; i < 3; i++, m += 16) h[i] = __builtin_fmaf(mf(m + 8), v.z, mf(m) * v.x) + __builtin_fmaf(mf(m + 12), 1.0f, mf(m + 4) * v.y);
    vtulis(d, {h[0], h[1], h[2]});
    return true;
}
// penClothAtCk(titik r3, induk r4, bentuk tabrakan r5): titik kain hampir selalu di luar semua bola, dan itu diputuskan di sini. Yang kena
// dikerjakan kode aslinya, jadi hasilnya sama persis.
static bool mat_bola(CpuContext *c) {
    if (!c->gpr[5]) { c->gpr[3] = 0; return true; }
    const uint8_t *q = guest_ptr(c->gpr[3], 12), *w = guest_ptr(c->gpr[5], 8);
    if (!q || !w) return false;
    const uint32_t n = mbe(w);
    const uint8_t *a = n <= 256 ? guest_ptr(mbe(w + 4), n * 0x84) : nullptr;
    if (!a) return false;
    const Vek p = vbaca(q);
    for (uint32_t i = 0; i < n; i++, a += 0x84) {
        const float R = mf(a + 0x7C), x = p.x - mf(a + 0x64), y = p.y - mf(a + 0x68), z = p.z - mf(a + 0x6C);
        if (__builtin_fmaf(z, z, __builtin_fmaf(x, x, y * y)) < R * R) return false;
    }
    c->gpr[3] = 0;
    return true;
}
// penClothAtCkParallel: r3 dan r4 = kedua ujung satu ruas kain, r5 = bentuk tabrakan tubuh. Gaun Ada memanggilnya ribuan kali per
// frame (68% CPU cutscene di simulasi). Bukan salinan bit demi bit: selisih pembulatannya jauh di bawah ukuran yang terlihat.
struct Bentuk { bool bola; Vek o; float R, tinggi, keluar[12], masuk[12]; };
static Bentuk g_bentuk[256];
// pusat dan batas luput tiap bentuk, empat sekaligus: jarak^2 pusat ke ujung ruas >= batas berarti pasti tidak kena
typedef float Empat __attribute__((vector_size(16)));
typedef int32_t EmpatI __attribute__((vector_size(16)));
static struct { Empat x, y, z, batas; } g_empat[64];
static uint32_t g_bentukDari;                               // alamat daftar yang sudah dibaca; dikosongkan di awal tiap perhitungan kain (8012F180)
static bool mat_kain(CpuContext *c) {
    if (!c->gpr[5]) return true;
    uint8_t *q0 = mtulis(c->gpr[3], 12), *q1 = mtulis(c->gpr[4], 12);
    const uint8_t *w = guest_ptr(c->gpr[5], 8);
    if (!q0 || !q1 || !w) return false;
    const uint32_t n = mbe(w);
    if (n > 256) return false;
    const uint8_t *a = guest_ptr(mbe(w + 4), n * 0x84);
    if (!a) return n == 0;
    using V = Vek;
    if (g_bentukDari != c->gpr[5]) {                     // sekali per perhitungan kain, bukan sekali per ruas
        for (uint32_t i = 0; i < n; i++, a += 0x84) {
            Bentuk &s = g_bentuk[i];
            s.bola = !mbe(a); s.o = vbaca(a + 0x64); s.R = mf(a + 0x7C); s.tinggi = mf(a + 0x80);
            for (int k = 0; k < 12; k++) { s.keluar[k] = mf(a + 4 + k * 4); s.masuk[k] = mf(a + 0x34 + k * 4); }
        }
        for (uint32_t i = 0; i < (n + 3 & ~3u); i++) {   // tabung selalu diperiksa penuh; sisa kelompok terakhir selalu luput
            const Bentuk &s = g_bentuk[i]; auto &e = g_empat[i / 4]; const int k = i & 3;
            if (i >= n) { e.x[k] = e.y[k] = e.z[k] = 0; e.batas[k] = -1; continue; }
            e.x[k] = s.o.x; e.y[k] = s.o.y; e.z[k] = s.o.z; e.batas[k] = s.bola ? s.R * s.R / 0.5625f * 1.0001f : INFINITY;
        }
        g_bentukDari = c->gpr[5];
#ifndef __SWITCH__
        if (static int k; k++ % 3000 == 0) { std::string b; for (uint32_t i = 0; i < n; i++) { char t[40]; snprintf(t, 40, " %c%.0f/%.0f", g_bentuk[i].bola ? 'o' : 't', g_bentuk[i].R, g_bentuk[i].tinggi); b += t; } host_log("[mat] bentuk kain: %u%s", n, b.c_str()); }
#endif
    }
    auto satuan = [](V v) { const float s = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); return V{v.x * s, v.y * s, v.z * s}; };
    auto kali = [](const float *m, const V &v) {
        V h; float *k = &h.x;
        for (int i = 0; i < 3; i++) k[i] = m[i * 4] * v.x + m[i * 4 + 1] * v.y + m[i * 4 + 2] * v.z + m[i * 4 + 3];
        return h;
    };
    V p0{mf(q0), mf(q0 + 4), mf(q0 + 8)}, p1{mf(q1), mf(q1 + 4), mf(q1 + 8)};
    V d{p0.x - p1.x, p0.y - p1.y, p0.z - p1.z};
    if (d.x == 0 && d.y == 0 && d.z == 0) d.y = 1;
    const float panjang = d.x * d.x + d.y * d.y + d.z * d.z;
    // Titik yang diuji bergeser dari p1 paling jauh |p1 - pusat| / panjang ruas. Untuk ruas 4 mm ke atas, jarak yang 4/3 kali jari-jari
    // pasti luput, jadi hampir semua bentuk selesai di situ tanpa akar dan pembagian.
    constexpr float LUPUT = 0.5625f, RUAS = 16.0f;
    V nd{}; float balik = 0;
    if (!(panjang > 0)) return false;
    bool ubah = false;
    const bool luput = panjang >= RUAS;
    for (const Bentuk *s = g_bentuk; s < g_bentuk + n; s++) {
        if (const uint32_t i = uint32_t(s - g_bentuk); luput && !(i & 3)) {     // lompati kelompok yang keempatnya luput
            uint32_t g = i / 4; const uint32_t akhir = (n + 3) / 4;
            for (; g < akhir; g++) {
                const Empat x = g_empat[g].x - p1.x, y = g_empat[g].y - p1.y, z = g_empat[g].z - p1.z;
                const EmpatI kena = x * x + y * y + z * z < g_empat[g].batas;
                uint64_t b[2]; std::memcpy(b, &kena, 16);
                if (b[0] | b[1]) break;
            }
            if (g == akhir) break;
            s = g_bentuk + g * 4;
        }
        const float R = s->R, rr = R * R;
        if (s->bola) {                                   // bola
            const V o = s->o, e{o.x - p1.x, o.y - p1.y, o.z - p1.z};
            if (panjang >= RUAS && (e.x * e.x + e.y * e.y + e.z * e.z) * LUPUT >= rr) continue;
            if (balik == 0) { nd = satuan(d); balik = 1.0f / panjang; }
            const float dot = e.x * d.x + e.y * d.y + e.z * d.z, t = dot * balik;
            V v{nd.x * t - e.x, nd.y * t - e.y, nd.z * t - e.z};
            const float j = v.x * v.x + v.y * v.y + v.z * v.z;
            if (j >= rr) continue;
            const V f{o.x - p0.x, o.y - p0.y, o.z - p0.z};
            if (e.x * e.x + e.y * e.y + e.z * e.z > rr && f.x * f.x + f.y * f.y + f.z * f.z > rr && (dot < 0 || dot >= panjang)) continue;
            const float dorong = R - __builtin_sqrtf(j);
            if (v.x == 0 && v.y == 0 && v.z == 0) v.y = 1;
            v = satuan(v);
            v = {v.x * dorong, v.y * dorong, v.z * dorong};
            p1 = {p1.x + v.x, p1.y + v.y, p1.z + v.z}; p0 = {p0.x + v.x, p0.y + v.y, p0.z + v.z};
        } else {                                         // tabung
            const float *m = s->masuk;
            const float ax = m[0] * p1.x + m[1] * p1.y + m[2] * p1.z + m[3], az = m[8] * p1.x + m[9] * p1.y + m[10] * p1.z + m[11];
            if ((ax * ax + az * az) * LUPUT >= rr) {
                const float ex = m[0] * d.x + m[1] * d.y + m[2] * d.z, ez = m[8] * d.x + m[9] * d.y + m[10] * d.z;
                if (ex * ex + ez * ez >= RUAS * 1.01f) continue;
            }
            V l1 = kali(m, p1), l0 = kali(s->masuk, p0);
            const V e{l0.x - l1.x, l0.y - l1.y, l0.z - l1.z};
            const float dot = -l1.x * e.x - l1.z * e.z, datar = e.x * e.x + e.z * e.z;
            if (l1.x * l1.x + l1.z * l1.z > rr && l0.x * l0.x + l0.z * l0.z > rr && (dot < 0 || dot >= datar)) continue;
            const float t = dot / datar;
            const V u = satuan(e);
            V q{u.x * t + l1.x, u.y * t + l1.y, u.z * t + l1.z};
            if (!(q.y >= 0) || q.y > s->tinggi) continue;
            q.y = 0;
            const float j = q.x * q.x + q.z * q.z;
            if (j >= rr || (q.x == 0 && q.z == 0)) continue;
            const float dorong = R - __builtin_sqrtf(j);
            q = satuan(q);
            l1.x += q.x * dorong; l1.z += q.z * dorong; l0.x += q.x * dorong; l0.z += q.z * dorong;
            p1 = kali(s->keluar, l1); p0 = kali(s->keluar, l0);
        }
        ubah = true;
    }
    if (ubah) { mt(q0, p0.x); mt(q0 + 4, p0.y); mt(q0 + 8, p0.z); mt(q1, p1.x); mt(q1 + 4, p1.y); mt(q1 + 8, p1.z); }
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
    if (++kali == 1000 || kali % 500000 == 0) host_log("[mat] %s: %llu kali, %llu beda", nama, (unsigned long long)kali, (unsigned long long)beda);
}
static const bool g_ujiMat = getenv("SIM_UJI_MAT");
// kain: bandingkan selisih terbesar, bukan bitnya
static void mat_uji_kain(CpuContext *c, void (*asli)(CpuContext *)) {
    static uint64_t kali, lebih, tertabrak; static float maks;
    uint8_t *p[2] = {mtulis(c->gpr[3], 12), mtulis(c->gpr[4], 12)}, semula[2][12], h[2][12];
    const CpuContext awal = *c;
    for (int i = 0; i < 2; i++) std::memcpy(semula[i], p[i], 12);
    mat_kain(c);
    for (int i = 0; i < 2; i++) { std::memcpy(h[i], p[i], 12); std::memcpy(p[i], semula[i], 12); }
    *c = awal; asli(c);
    float b = 0; for (int i = 0; i < 2; i++) for (int k = 0; k < 12; k += 4) b = std::max(b, std::fabs(mf(p[i] + k) - mf(h[i] + k)));
    if (std::memcmp(semula, p[0], 12)) tertabrak++;
    maks = std::max(maks, b); if (b > 0.5f) lebih++;
    if (++kali % 1000000 == 0) host_log("[mat] kain %llu kali, %llu tertabrak, selisih maks %.4f mm, lebih dari 0,5 mm: %llu", (unsigned long long)kali, (unsigned long long)tertabrak, maks, (unsigned long long)lebih);
}
#define MAT(alamat, nama, baru, hasil, n) ASLI(alamat) \
    extern "C" void __wrap_func_##alamat(CpuContext *c) { \
        if (g_ujiMat) mat_uji(nama, c, baru, __real_func_##alamat, hasil, n); \
        else if (!baru(c)) __real_func_##alamat(c); }
#else
#define MAT(alamat, nama, baru, hasil, n) ASLI(alamat) \
    extern "C" void __wrap_func_##alamat(CpuContext *c) { if (!baru(c)) __real_func_##alamat(c); }
#endif
