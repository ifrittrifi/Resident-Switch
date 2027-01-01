// Penyelaras cutscene. Naskah cutscene maju satu langkah per frame (30 per detik), sedangkan dialog dan musiknya aliran suara yang
// berjalan menurut waktu nyata, dan game hanya menyamakannya saat suara dimulai. Satu jeda saja membuat gambar tertinggal sampai
// adegan habis. Di sini suaranya yang menunggu gambar: selisih kecil dikejar dengan mengubah laju aliran paling banyak 2%, selisih
// besar dengan menahan aliran sampai gambar menyusul. Tidak ada frame yang dilewati. Disertakan dari guest.cpp sebelum ax.inc.
struct Sinkron {
    uint32_t evt;               // cutscene pemilik aliran; 0 = tidak ada
    uint32_t frame;             // langkah naskah sejak aliran mulai
    double suara;               // ms aliran yang sudah diputar sejak itu
    uint64_t terakhir;          // host_us langkah naskah terakhir
    bool bunyi, tahan;          // aliran sudah berbunyi; sedang ditahan
    int sela;                   // sedang menunggu aliran berikutnya siap
    double maks, min, ditahan;  // untuk log
    uint32_t lompat;            // langkah yang dilewati sekaligus saat pemain menekan tombol lewati
    uint64_t catat;
} static g_sk;
constexpr double kLangkahMs = 1000.0 / 30;

static double sinkron_selisih() {       // ms suara mendahului gambar
    const double sejak = double(host_us() - g_sk.terakhir) / 1000;
    return g_sk.suara - (double(g_sk.frame) * kLangkahMs + std::min(sejak, kLangkahMs));
}
static void sinkron_lapor(const char *kapan) {
    if (!g_sk.evt || !g_sk.bunyi) return;
    host_log("[sinkron] %s: %u langkah (%u dilewati), suara %.0f ms; selisih kini %.0f ms (suara paling mendahului %.0f, paling tertinggal %.0f), ditahan %.0f ms%s",
             kapan, g_sk.frame, g_sk.lompat, g_sk.suara, sinkron_selisih(), g_sk.maks, -g_sk.min, g_sk.ditahan, g_sk.frame ? "" : " TIDAK TERUKUR");
}
static void sinkron_mulai(uint32_t evt) {
    sinkron_lapor("diganti");
    g_sk = {}; g_sk.evt = evt; g_sk.terakhir = g_sk.catat = host_us();
}
static void sinkron_langkah(uint32_t evt) {
    if (evt != g_sk.evt) return;
    const uint64_t kini = host_us();
    if (g_sk.bunyi) { if (kini - g_sk.terakhir < 3000) g_sk.lompat++; else g_sk.frame++; }   // satu langkah biasa selalu menunggu layar
    g_sk.terakhir = kini;
    if (g_sk.bunyi && kini - g_sk.catat > 10000000) { g_sk.catat = kini; sinkron_lapor("jalan"); }
}
static void sinkron_habis(uint32_t evt) { if (evt == g_sk.evt) { sinkron_lapor("selesai"); g_sk = {}; } }

// Dipanggil tiap frame AX (3 ms): laju aliran untuk 3 ms berikutnya; 0 = tahan
static double sinkron_laju(bool ada) {
    if (!g_sk.evt) return 1;
    if (!g_sk.bunyi) { if (!ada) return 1; g_sk.bunyi = true; g_sk.terakhir = host_us(); }
    if (g_sk.sela || host_us() - g_sk.terakhir > 3000000) { g_sk.tahan = false; g_sk.suara += 3; return 1; }     // naskah memang berhenti
    const double d = sinkron_selisih();
    g_sk.maks = std::max(g_sk.maks, d); g_sk.min = std::min(g_sk.min, d);
#ifndef __SWITCH__
    if (static const bool mati = getenv("SIM_SINKRON") && *getenv("SIM_SINKRON") == '0'; mati) { g_sk.suara += 3; return 1; }
#endif
    if (!g_sk.frame) { g_sk.tahan = false; g_sk.suara += 3; return 1; }     // naskah belum terlihat berjalan: jangan pernah menahan suaranya
    if (d > 120) g_sk.tahan = true; else if (d < 20) g_sk.tahan = false;
    if (g_sk.tahan) { g_sk.ditahan += 3; return 0; }
    const double lebih = d > 25 ? d - 25 : d < -25 ? d + 25 : 0, laju = 1 - std::clamp(lebih / 1500, -0.02, 0.02);
    g_sk.suara += 3 * laju;
    return laju;
}
