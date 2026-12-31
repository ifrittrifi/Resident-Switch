// Simulasi di PC (x86-64): pengganti runtime/main.cpp milik Switch.
// Pakai: sim <main.dol> <detik> <fst.bin> <folder files> [skrip tombol]. Config dan save di SIM_DIR.
//
// Skrip, satu perintah per baris:
//   wait MS | press TOMBOL MS | potret NAMA.ppm | poke ALAMAT KATA | ruang NOMOR MS | quit
#include "alamat.h"
#include "config.h"
#include "gx_frame.h"
#include "host.h"
#include "layar.h"
#include "gpu.h"
#include <execinfo.h>
#include <initializer_list>
#include <map>
#include <pthread.h>
#include <signal.h>
#include <ucontext.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <algorithm>
#include <vector>

static pthread_mutex_t g_logLock = PTHREAD_MUTEX_INITIALIZER;
extern "C" void host_log(const char *fmt, ...) {
    pthread_mutex_lock(&g_logLock);
    static const uint64_t awal = host_us();
    printf("%7.2f ", double(host_us() - awal) / 1e6);
    va_list ap; va_start(ap, fmt); vprintf(fmt, ap); va_end(ap);
    putchar('\n'); fflush(stdout);
    pthread_mutex_unlock(&g_logLock);
}
static void stack_dump(const char *why) {
    void *f[24];
    int n = backtrace(f, 24);
    printf("----- %s: tumpukan panggilan\n", why); fflush(stdout);
    backtrace_symbols_fd(f, n, STDOUT_FILENO);
}
void sim_tumpukan(const char *s) { stack_dump(s); }
static void dump_mem() {   // SIM_DIR/mem.bin: MEM1 lalu MEM2, untuk membaca keadaan game
    const std::string p = bas_path("mem.bin");
    if (FILE *f = fopen(p.c_str(), "wb")) {
        fwrite(guest_ptr(0x80000000u, 0x1800000), 1, 0x1800000, f);
        fwrite(guest_ptr(0x90000000u, 0x4000000), 1, 0x4000000, f);
        fclose(f);
    }
}
extern "C" void host_guest_halt(void) { stack_dump("berhenti"); fflush(stdout); dump_mem(); _exit(0); }

// ---- suara: pemutar tiruan menghabiskan 32000 sampel per detik; mentahannya ke SIM_SUARA ----
static uint64_t g_audioIn, g_audioStart, g_audioNyaring;
extern "C" void host_audio(const int16_t *lr, int frames) {
    static FILE *f = getenv("SIM_SUARA") ? fopen(getenv("SIM_SUARA"), "wb") : nullptr;
    if (f) fwrite(lr, 4, frames, f);
    for (int i = 0; i < frames * 2; i++) if (lr[i] > 300 || lr[i] < -300) { g_audioNyaring++; break; }
    if (!g_audioStart) g_audioStart = host_us();
    g_audioIn += frames;
}
extern "C" int host_audio_level(void) {
    if (!g_audioStart) return 0;
    const int64_t left = (int64_t)g_audioIn - (int64_t)((host_us() - g_audioStart) * 32 / 1000);
    if (left < 0) { g_audioStart = host_us(); g_audioIn = 0; return 0; }
    return (int)left;
}

// ---- catatan pembacaan AFS: nomor dan nama file di dalamnya, dan apakah datanya ada (tools/susun_uji.py) ----
struct Arsip { std::vector<std::pair<uint32_t, uint32_t>> isi; std::vector<std::string> nama; std::vector<std::pair<uint64_t, uint64_t>> ada; };
static std::map<std::string, Arsip> g_arsip;
static void muat_arsip(const std::string &dir) {
    for (const char *n : {"linkData.afs", "linkDt01.afs", "linkDt02.afs"}) {
        const std::string p = dir + "/" + n;
        FILE *f = fopen(p.c_str(), "rb");
        if (!f) continue;
        Arsip &a = g_arsip[std::string("/") + n];
        uint32_t h[2] = {};
        (void)!fread(h, 4, 2, f);
        std::vector<uint32_t> t(h[1] * 2 + 2);
        (void)!fread(t.data(), 4, t.size(), f);
        for (uint32_t i = 0; i < h[1]; i++) a.isi.push_back({t[i * 2], t[i * 2 + 1]});
        fseek(f, long(t[h[1] * 2]), SEEK_SET);
        char b[48];
        for (uint32_t i = 0; i < h[1] && fread(b, 1, 48, f) == 48; i++) a.nama.push_back(std::string(b, strnlen(b, 32)));
        fclose(f);
        if ((f = fopen((p + ".ada").c_str(), "r"))) {
            unsigned long long x, y;
            while (fscanf(f, "%llu %llu", &x, &y) == 2) a.ada.push_back({x, y});
            fclose(f);
        }
    }
}
void sim_baca(const char *path, uint32_t at, uint32_t len) {
    const auto it = g_arsip.find(path);
    if (it == g_arsip.end()) { host_log("[dvd] baca %s offset=0x%X len=0x%X", path, at, len); return; }
    const Arsip &a = it->second;
    static std::map<std::string, int> kali;
    for (size_t i = 0; i < a.isi.size(); i++) {
        const auto [o, z] = a.isi[i];
        if (!z || at >= uint64_t(o) + z || uint64_t(at) + len <= o) continue;
        const uint64_t x = std::max(at, o), y = std::min<uint64_t>(uint64_t(at) + len, uint64_t(o) + z);
        bool ada = a.ada.empty();
        for (const auto &r : a.ada) if (r.first <= x && y <= r.second) { ada = true; break; }
        const std::string k = std::string(path) + ":" + std::to_string(i) + (ada ? "" : " KURANG");
        if (kali[k]++ == 0) host_log("[afs] %s %s ukuran=%u", k.c_str(), i < a.nama.size() ? a.nama[i].c_str() : "?", z);
        return;
    }
    if (kali[std::string(path) + "*"]++ < 5) host_log("[dvd] baca %s offset=0x%X len=0x%X (daftar isi)", path, at, len);
}

// Film dan suara yang datanya belum ada diganti berkas sejenis yang ada, supaya pemutarnya tetap punya isi yang sah.
void sim_ganti(const char *path, FILE *f, uint64_t at, uint8_t *buf, uint32_t n) {
    const auto it = g_arsip.find(path);
    if (it == g_arsip.end()) return;
    const bool data = !strcmp(path, "/linkData.afs");
    const Arsip &a = it->second;
    auto lengkap = [&](size_t i) { for (const auto &r : a.ada) if (r.first <= a.isi[i].first && uint64_t(a.isi[i].first) + a.isi[i].second <= r.second) return true; return false; };
    if (data) {
        // susunan semu: berkas yang kurang diganti berkas berpola nama sama yang ada, ukurannya ikut. CRI menghitung letak
        // berkas dari jumlah ukuran, jadi seluruh letak dihitung ulang dan tiap bacaan dipetakan ke berkas aslinya.
        struct Semu { uint64_t o; uint32_t z; int k; };
        static std::vector<Semu> semu;
        if (semu.empty()) {
            auto pola = [](const std::string &m) { std::string r; for (char c : m) { if (isdigit((unsigned char)c)) c = '#'; if (c != '#' || r.empty() || r.back() != '#') r += c; } return r; };
            std::map<std::string, std::vector<int>> ada;
            for (size_t k = 0; k < a.isi.size() && k < a.nama.size(); k++) if (a.isi[k].second && lengkap(k)) { ada[pola(a.nama[k])].push_back(int(k)); const size_t t = a.nama[k].find('.'); if (t != std::string::npos && a.nama[k].size() > t + 2) ada[a.nama[k].substr(t)].push_back(int(k)); }
            uint64_t o = a.isi[0].first;
            for (size_t k = 0; k < a.isi.size(); k++) {
                int r = int(k);
                if (a.isi[k].second && k < a.nama.size() && !lengkap(k)) {
                    auto v = ada[pola(a.nama[k])];
                    if (const size_t t = a.nama[k].find('.'); v.empty() && t != std::string::npos && a.nama[k].size() > t + 2) v = ada[a.nama[k].substr(t)];
                    int t = -1;
                    for (int c : v) if (t < 0 || std::abs(c - int(k)) < std::abs(t - int(k))) t = c;
                    if (t >= 0) r = t;
                }
                // stage turnamen (067) tidak lengkap: semua berkas stage-nya diambil dari satu stage lain yang lengkap
                const std::string &m = a.nama[k];
                if (const size_t t = m.find("067."); t != std::string::npos && !lengkap(k) && (m.rfind("st067.s", 0) == 0 || m.rfind("r067.", 0) == 0 || m.rfind("est067.", 0) == 0)) {
                    const std::string g = m.substr(0, t) + "050" + m.substr(t + 3);
                    for (size_t q = 0; q < a.nama.size(); q++) if (a.nama[q] == g && lengkap(q)) r = int(q);
                }
                semu.push_back({o, a.isi[r].second, r});
                o += (uint64_t(a.isi[r].second) + 2047) & ~2047ull;
            }
        }
        for (uint32_t w = 0; w < n; w++) {
            const uint64_t x = at + w;
            if (x >= 8 && x < 8 + semu.size() * 8) { const Semu &e = semu[(x - 8) / 8]; const int b = (x - 8) % 8; buf[w] = uint8_t((b < 4 ? uint32_t(e.o) : e.z) >> (b % 4 * 8)); }
        }
        auto it2 = std::upper_bound(semu.begin(), semu.end(), at + n - 1, [](uint64_t x, const Semu &e) { return x < e.o; });
        if (at >= semu[0].o) {
            memset(buf, 0, n);
            while (it2 != semu.begin()) {
                --it2;
                const Semu &e = *it2;
                if (e.o + ((uint64_t(e.z) + 2047) & ~2047ull) <= at && e.z) break;
                const uint64_t b = std::max<uint64_t>(e.o, at), z = std::min<uint64_t>(e.o + e.z, at + n);
                if (b < z) {
                    (void)!pread(fileno(f), buf + (b - at), z - b, off_t(a.isi[e.k].first + (b - e.o)));
                    static std::map<int, int> kali;
                    const int i = int(&e - &semu[0]);
                    if (kali[i]++ < 1) host_log("[isi] %d %s <- %d %s%s ukuran=%u", i, a.nama[i].c_str(), e.k, a.nama[e.k].c_str(), lengkap(e.k) ? "" : " KOSONG", e.z);
                }
            }
        }
        return;
    }
    for (size_t i = 0; i < a.isi.size(); i++) {
        const auto [o, z] = a.isi[i];
        if (!z || at >= uint64_t(o) + z || at + n <= o) continue;
        static std::map<const Arsip *, std::map<size_t, int>> ingat;
        auto &g = ingat[&a];
        if (!g.count(i)) {
            const std::string akhir = i < a.nama.size() && a.nama[i].find('.') != std::string::npos ? a.nama[i].substr(a.nama[i].find('.'), 3) : "";
            int p = -1;
            if (data) {   // berkas sejenis terbesar yang muat: cukup untuk mengetahui berkas apa lagi yang diminta sesudahnya
                auto jenis = [&](const std::string &n) { const size_t t = n.find('.'); return t != std::string::npos ? n.substr(t, 3) : n.substr(0, n.find_first_of("0123456789")); };
                if (!lengkap(i))
                    for (size_t k = 0; k < a.isi.size() && k < a.nama.size(); k++)
                        if (a.isi[k].second && a.isi[k].second <= z && jenis(a.nama[k]) == jenis(a.nama[i]) && (p < 0 || a.isi[k].second > a.isi[p].second) && lengkap(k)) p = int(k);
            } else if (!lengkap(i))
                for (size_t k = 0; k < a.isi.size() && p < 0; k++)
                    if (a.isi[k].second && k < a.nama.size() && (!strcmp(path, "/linkDt01.afs") || (!akhir.empty() && a.nama[k].find(akhir) != std::string::npos)) && lengkap(k)) p = int(k);
            if (p >= 0) host_log("[ganti] %s:%zu %s memakai isi nomor %d", path, i, a.nama[i].c_str(), p);
            g[i] = p;
        }
        if (g[i] < 0) continue;
        const uint64_t dari = a.isi[g[i]].first, ada = a.isi[g[i]].second;
        for (uint32_t k = 0; k < n; k++) if (at + k >= o && at + k < uint64_t(o) + z) buf[k] = 0;
        const uint64_t b = std::max<uint64_t>(o, at), e = std::min<uint64_t>(uint64_t(o) + ada, at + n);
        if (b < e) (void)!pread(fileno(f), buf + (b - at), e - b, off_t(dari + (b - o)));
    }
}

void profil_mulai(); void profil_tulis();   // profil_sim.cpp
// ---- skrip tombol ----
static volatile uint32_t g_tombol;
static volatile bool g_simLukis;
static volatile float g_stik[2], g_kanan[2];
static pthread_mutex_t g_potretLock = PTHREAD_MUTEX_INITIALIZER;
static std::string g_potret;        // nama berkas yang diminta
static volatile sig_atomic_t g_done;
extern "C" void host_pad_get(HostPad *out) { *out = HostPad{}; out->buttons = g_tombol; out->lx = g_stik[0]; out->ly = g_stik[1]; out->rx = g_kanan[0]; out->ry = g_kanan[1]; }

static uint32_t word(uint32_t a) {
    const uint8_t *p = guest_ptr(a, 4);
    return p && a >= 0x80000000u ? uint32_t(p[0]) << 24 | p[1] << 16 | p[2] << 8 | p[3] : 0;
}
static void poke(uint32_t a, uint32_t v) {
    uint8_t *p = const_cast<uint8_t *>(guest_ptr(a, 4));
    if (p) for (int i = 0; i < 4; i++) p[i] = uint8_t(v >> (24 - 8 * i));
}
static uint32_t tombol(const char *s) {
    static const struct { const char *n; uint32_t b; } T[] = {{"UP", 1}, {"LEFT", 2}, {"ZR", 4}, {"X", 8}, {"A", 0x10}, {"Y", 0x20}, {"B", 0x40},
        {"ZL", 0x80}, {"R", 0x200}, {"PLUS", 0x400}, {"MINUS", 0x1000}, {"L", 0x2000}, {"DOWN", 0x4000}, {"RIGHT", 0x8000}, {"L3", 0x10000}, {"R3", 0x20000}};
    for (const auto &t : T) if (!strcmp(t.n, s)) return t.b;
    return 0;
}
static void ms(long n) { usleep(useconds_t(n) * 1000); }
static uint32_t g_dasar;   // tombol yang ditahan perintah "tahan" selama perintah lain berjalan
static void ketuk(const char *w, long lama, long jeda) { g_tombol = g_dasar | tombol(w); ms(lama); g_tombol = g_dasar; ms(jeda); }
static void *skrip_thread(void *path) {
    FILE *f = fopen(static_cast<const char *>(path), "r");
    char b[256], w[100];
    while (f && fgets(b, sizeof b, f)) {
        long a = 0, c = 0; float fx, fy, fz;
        if (sscanf(b, " press %99s %ld", w, &a) == 2) ketuk(w, a, 60);
        else if (sscanf(b, " wait %ld", &a) == 1) ms(a);
        else if (float x, y; sscanf(b, " stik %f %f %ld", &x, &y, &a) == 3) { g_stik[0] = x; g_stik[1] = y; ms(a); g_stik[0] = g_stik[1] = 0; }
        else if (sscanf(b, " tahan %99s", w) == 1) g_tombol = g_dasar = tombol(w);   // sampai "tahan" berikutnya; "tahan LEPAS" melepas
        else if (float x, y; sscanf(b, " kanan %f %f", &x, &y) == 2) { g_kanan[0] = x; g_kanan[1] = y; }
        else if (float x, y; sscanf(b, " arah %f %f", &x, &y) == 2) { g_stik[0] = x; g_stik[1] = y; }
        else if (sscanf(b, " poke %lx %lx", &a, &c) == 2) poke(uint32_t(a), uint32_t(c));
        else if (sscanf(b, " ruang %lx %ld", &a, &c) == 2) {   // selama C milidetik: tujuan ruangan 120 (prolog) diganti A
            for (long i = 0; i < c; i += 2) {
                const uint32_t g = word(0x8043D580u);   // keadaan game; +20396 = nomor ruangan tujuan
                if (g && word(g + 20396) >> 16 == 0x120) { poke(g + 20396, uint32_t(a) << 16 | (word(g + 20396) & 0xFFFF)); host_log("[skrip] ruangan 120 -> %lx", a); }
                ms(2);
            }
        } else if (sscanf(b, " titik %ld", &a) == 1) {   // pindahkan pemain ke titik ruangan (EMI) pertama berjenis A
            const uint32_t g = word(0x8043D580u), pl = word(0x8043DEA0u), emi = word(g + 20272);
            const uint32_t n = word(emi);
            host_log("[skrip] pemain 0x%08X di %08X %08X %08X, EMI 0x%08X isi %08X %08X", pl, word(pl + 148), word(pl + 152), word(pl + 156), emi, n, word(emi + 4));
            for (uint32_t i = 0; i < 64 && i < n; i++) {
                const uint32_t e = emi + 8 + i * 64;
if (word(e) >> 24 != uint32_t(a)) continue;
                for (int k = 0; k < 3; k++) poke(pl + 148 + k * 4, word(e + 4 + k * 4));
                float f[3]; for (int k = 0; k < 3; k++) { const uint32_t v = word(e + 4 + k * 4); memcpy(f + k, &v, 4); }
                host_log("[skrip] pemain dipindah ke titik %u: %.0f %.0f %.0f", i, f[0], f[1], f[2]);
                break;
            }
        } else if (sscanf(b, " posisi %f %f %f", &fx, &fy, &fz) == 3) {
            const uint32_t pl = word(0x8043DEA0u);
            uint32_t v[3]; memcpy(v, &fx, 4); memcpy(v + 1, &fy, 4); memcpy(v + 2, &fz, 4);
            for (int i = 0; i < 3; i++) poke(pl + 148 + i * 4, v[i]);
            host_log("[skrip] pemain dipindah ke %.0f %.0f %.0f", fx, fy, fz);
        } else if (sscanf(b, " potret %99s", w) == 1) {
            pthread_mutex_lock(&g_potretLock); g_potret = w; pthread_mutex_unlock(&g_potretLock);
            for (int i = 0; i < 600; i++) {
                ms(50);
                pthread_mutex_lock(&g_potretLock); const bool beres = g_potret.empty(); pthread_mutex_unlock(&g_potretLock);
                if (beres) break;
            }
        } else if (int id; sscanf(b, " senjata %x", &id) == 1) { extern int g_simSenjata; g_simSenjata = id; ms(1800);
        } else if (sscanf(b, " evt %23s", w) == 1) { extern char g_simEvt[24]; snprintf(g_simEvt, 24, "%s", w); ms(200);
        } else if (sscanf(b, " musuh %23s", w) == 1) { extern char g_simMusuh[24]; snprintf(g_simMusuh, 24, "%s", w); ms(150);
        } else if (sscanf(b, " karakter %23s", w) == 1) { extern char g_simKarakter[24]; snprintf(g_simKarakter, 24, "%s", w); ms(600);
        } else if (strstr(b, "lukis")) { g_simLukis = !strstr(b, "mati");   // "lukis" / "lukis mati": gambar semua frame, bukan hanya yang dipotret
        } else if (long d, e; sscanf(b, " darah %ld %ld", &d, &e) == 2) {   // setel darah pemain dan Ashley, lalu catat 7 detik
            const uint32_t at = word(0x8043D580u) + 20404;
            poke(at, uint32_t(d) << 16 | (word(at) & 0xFFFF)); poke(at + 4, uint32_t(e) << 16 | (word(at + 4) & 0xFFFF));
            for (int i = 0; i <= 14; i++) { host_log("[skrip] darah %d / %d, ashley %d / %d, retrace %u", int16_t(word(at) >> 16), int16_t(word(at)), int16_t(word(at + 4) >> 16), int16_t(word(at + 4)), word(kRetraceCount)); ms(500); }
        } else if (strstr(b, "simpan")) { extern int g_simSimpan; g_simSimpan = 1; ms(300);   // buka layar simpan seperti mesin tik
        } else if (strstr(b, "isitas")) { extern int g_simIsi; g_simIsi = 1; ms(300);         // tulis isi inventaris ke log
        } else if (strstr(b, "rekam")) { extern int g_simRekam; g_simRekam = 1; ms(300); }
        else if (strstr(b, "dump")) { dump_mem(); host_log("[skrip] dump"); }
        else if (strstr(b, "quit")) { g_done = 1; break; }
    }
    if (f) fclose(f);
    return nullptr;
}

extern pthread_t g_fiberRunning;
static void on_crash(int sig, siginfo_t *si, void *uc) {
    signal(sig, SIG_DFL);
    extern uint8_t *g_basBlokDasar;
    printf("[crash] sinyal %d alamat game 0x%llX\n", sig, (unsigned long long)((uint8_t *)si->si_addr - g_basBlokDasar));
    for (int i = 0; i < 16; i++) printf("%llx ", (unsigned long long)((ucontext_t *)uc)->uc_mcontext.gregs[i]);
    putchar('\n');
    stack_dump("crash");
    guest_status();
    _exit(0);
}
static void on_sample(int) { stack_dump("posisi sekarang"); }
static void *guest_thread(void *) {
    static char alt[1 << 17];
    stack_t ss{}; ss.ss_sp = alt; ss.ss_size = sizeof alt; sigaltstack(&ss, nullptr);
    guest_run();
    g_done = 1;
    return nullptr;
}

// Semua susunan shader yang diminta game, dengan kunci seperti di Switch -> shader_switch.bin (tools/gabung_shader.py)
static std::vector<GxPipe> g_pipaSwitch;
static pthread_mutex_t g_pipaLock = PTHREAD_MUTEX_INITIALIZER;
void sim_catat_pipa(const GxPipe &p) {
    static GxPipe lalu;
    if (lalu == p) return;
    lalu = p;
    pthread_mutex_lock(&g_pipaLock);
    if (std::find(g_pipaSwitch.rbegin(), g_pipaSwitch.rend(), p) == g_pipaSwitch.rend()) g_pipaSwitch.push_back(p);
    pthread_mutex_unlock(&g_pipaLock);
}
static void simpan_pipa_switch() {
    pthread_mutex_lock(&g_pipaLock);
    if (FILE *f = fopen(bas_path("shader_switch.bin").c_str(), "wb")) {
        const uint32_t kepala[2] = {0x31584749, sizeof(GxPipe)};
        fwrite(kepala, 4, 2, f); fwrite(g_pipaSwitch.data(), sizeof(GxPipe), g_pipaSwitch.size(), f); fclose(f);
    }
    pthread_mutex_unlock(&g_pipaLock);
}

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "pakai: sim <main.dol> <detik> <fst.bin> <folder files> [skrip]\n"); return 2; }
    const int seconds = atoi(argv[2]);
    void *warm[1]; backtrace(warm, 1);   // muat libgcc sebelum dipakai di signal handler
    struct sigaction sa{};
    sa.sa_sigaction = on_crash; sa.sa_flags = SA_ONSTACK | SA_SIGINFO;
    for (int s : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT}) sigaction(s, &sa, nullptr);
    sa.sa_handler = on_sample; sa.sa_flags = SA_ONSTACK | SA_RESTART;
    sigaction(SIGUSR1, &sa, nullptr);
    gx_reset();
    config();
    muat_arsip(argv[4]);
    if (guest_load_dol(argv[1]) != 0 || guest_load_fst(argv[3], argv[4]) != 0) return 1;
    const bool gambar = layar_init(getenv("SIM_SKALA") ? atoi(getenv("SIM_SKALA")) : 1);
    if (const char *awal = getenv("SIM_AWAL"); awal && gambar) { pthread_t b; pthread_create(&b, nullptr, [](void *p) -> void * { gpu_siapkan_shader((const char *)p); return nullptr; }, (void *)awal); }
    for (int i = 0; i < 2 && gambar; i++) { pthread_t b; pthread_create(&b, nullptr, [](void *) -> void * { gpu_bantu_shader(); return nullptr; }, nullptr); }
    pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 256u << 20);
    pthread_t t, s;
    if (pthread_create(&t, &at, guest_thread, nullptr)) { perror("thread"); return 1; }
    if (argc > 5) pthread_create(&s, nullptr, skrip_thread, argv[5]);
    const uint64_t mulai = host_us();
    uint64_t lapor = mulai + 10000000;
    uint32_t frame = 0, dilukis = 0, sisa = 0;
    GxFrame fr;
    const double profilMulai = getenv("SIM_PROFIL") ? atof(getenv("SIM_PROFIL")) : -1;   // detik mulai mengambil sampel
    bool profil = false;
    while (!g_done && host_us() - mulai < uint64_t(seconds) * 1000000) {
        if (!profil && profilMulai >= 0 && host_us() - mulai > profilMulai * 1e6) { profil = true; profil_mulai(); }
        if (host_us() >= lapor) {
            host_log("[sim] frame=%u dilukis=%u suara_nyaring=%llu", frame, dilukis, (unsigned long long)g_audioNyaring);
            gpu_catat_berat();
            guest_status();
            pthread_kill(g_fiberRunning ? g_fiberRunning : t, SIGUSR1);
            lapor += 10000000;
            static uint32_t diam;
            const uint32_t retrace = word(kRetraceCount);
            static uint32_t lalu;
            diam = retrace == lalu ? diam + 1 : 0;
            lalu = retrace;
            if (diam >= 3) { host_log("[sim] macet, dihentikan"); usleep(300000); break; }
        }
        if (!gx_take_frame(fr)) { usleep(1000); continue; }
        frame++;
        if (gambar) { gpu_catat_shader(fr); if (frame % 300 == 0) { gpu_simpan_shader(); simpan_pipa_switch(); } }
        pthread_mutex_lock(&g_potretLock); const std::string nama = g_potret; pthread_mutex_unlock(&g_potretLock);
        // hanya melukis menjelang potret: 12 frame dulu agar salinan EFB terisi
        if (nama.empty()) { sisa = 0; if (!getenv("SIM_LUKIS") && !g_simLukis) continue; }
        else if (!sisa) sisa = g_simLukis ? 1 : 13;
        const bool ambil = !nama.empty() && --sisa == 0;
        dilukis++;
        const bool ok = gambar && layar_gambar(&fr, ambil ? bas_path(nama.c_str()).c_str() : nullptr);
        if (ambil) {
            size_t n = 0;
            for (const GxPerintah &p : fr.perintah) n += p.jenis == GX_GAMBAR;
            host_log("[potret] %s %s: %zu gambar, %zu vertex byte, %zu register byte, %zu pipeline", nama.c_str(), ok ? "ok" : "GAGAL", n, fr.vertex.size(), fr.reg.size(), fr.pipa.size());
            pthread_mutex_lock(&g_potretLock); g_potret.clear(); pthread_mutex_unlock(&g_potretLock);
        }
    }
    simpan_pipa_switch();
    if (profil) profil_tulis();
    guest_status();
    host_log("SIMULASI selesai: %u frame, %u dilukis", frame, dilukis);
    fflush(stdout);
    _exit(0);
}
