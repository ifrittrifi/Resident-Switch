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
    uint64_t mulai;
} static g_sk;
static uint32_t g_skJalan;      // cutscene yang sedang menjalankan langkahnya
constexpr double kLangkahMs = 1000.0 / 30;

static double sinkron_selisih() {       // ms suara mendahului gambar
    const double sejak = double(host_us() - g_sk.terakhir) / 1000;
    return g_sk.suara - (double(g_sk.frame) * kLangkahMs + std::min(sejak, kLangkahMs));
}
static void sinkron_lapor() {
    if (g_sk.evt && g_sk.bunyi && g_sk.frame > 30)
        host_log("[sinkron] %u langkah dalam %.0f ms; suara mendahului paling banyak %.0f ms, tertinggal %.0f ms, akhir %.0f ms, ditahan %.0f ms",
                 g_sk.frame, double(g_sk.terakhir - g_sk.mulai) / 1000, g_sk.maks, -g_sk.min, sinkron_selisih(), g_sk.ditahan);
}
static void sinkron_mulai() { sinkron_lapor(); g_sk = {}; g_sk.evt = g_skJalan; g_sk.terakhir = host_us(); }
static void sinkron_langkah(uint32_t evt) {
    if (evt != g_sk.evt) return;
    if (g_sk.bunyi) g_sk.frame++;
    g_sk.terakhir = host_us();
#ifndef __SWITCH__
    if (g_sk.frame % 150 == 1) host_log("[sinkron] langkah %u selisih %.0f ms", g_sk.frame, sinkron_selisih());
#endif
}
static void sinkron_habis(uint32_t evt) { if (evt == g_sk.evt) { sinkron_lapor(); g_sk = {}; } }

// Dipanggil tiap frame AX (3 ms): laju aliran untuk 3 ms berikutnya; 0 = tahan
static double sinkron_laju(bool ada) {
    if (!g_sk.evt) return 1;
    if (!g_sk.bunyi) { if (!ada) return 1; g_sk.bunyi = true; g_sk.mulai = g_sk.terakhir = host_us(); }
    if (g_sk.sela || host_us() - g_sk.terakhir > 3000000) { g_sk.tahan = false; g_sk.suara += 3; return 1; }     // naskah memang berhenti
    double d = sinkron_selisih();
    if (d < -500) { g_sk.suara -= d; d = 0; }            // adegan dilewati: naskah melompat ke ujung, tidak ada yang perlu dikejar
    g_sk.maks = std::max(g_sk.maks, d); g_sk.min = std::min(g_sk.min, d);
#ifndef __SWITCH__
    if (static const bool mati = getenv("SIM_SINKRON") && *getenv("SIM_SINKRON") == '0'; mati) { g_sk.suara += 3; return 1; }
#endif
    if (d > 120) g_sk.tahan = true; else if (d < 20) g_sk.tahan = false;
    if (g_sk.tahan) { g_sk.ditahan += 3; return 0; }
    const double lebih = d > 25 ? d - 25 : d < -25 ? d + 25 : 0, laju = 1 - std::clamp(lebih / 1500, -0.02, 0.02);
    g_sk.suara += 3 * laju;
    return laju;
}
