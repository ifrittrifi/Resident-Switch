// Sinkronisasi frame game ini (80338FBC, 8033841C, 803385F8): tiga penampung layar tanpa GXDrawDone. Tiap akhir frame
// game mencatat ujung FIFO, memasang breakpoint di sana, lalu menulis token dan salinan layar. GPU Wii berhenti di
// breakpoint dan menyela; penangannya melepas frame dan membangunkan game, sesudah itu token terbaca.
// Di sini ujung FIFO diganti nomor urut (memory.cpp, 0xCC003014), dan "GPU sampai di breakpoint" berarti pengurai
// sudah selesai membaca semua data sebelum nomor itu, sehingga vertex dan tekstur boleh ditimpa game.
// Disertakan dari guest.cpp.
namespace {
struct Token { uint32_t nomor, nilai; };
std::deque<Token> g_token;
uint32_t g_tokenTampil, g_bpNomor;
bool g_bpPasang, g_bpSudah;
}
static void gx_bp_pasang(uint32_t alamat) {   // GXEnableBreakPt
    g_bpNomor = (alamat & 0x1FFFFFFF) >> 5;
    g_bpPasang = true;
    g_bpSudah = false;
}
static void gx_bp_lepas() { g_bpPasang = g_bpSudah = false; }   // GXDisableBreakPt
static void gx_token_tulis(uint32_t nilai) {
    if (g_token.size() > 256) g_token.pop_front();
    g_token.push_back({gx_nomor_kini(), nilai});
}
static uint32_t gx_token_baca() {   // GXReadDrawSync: token terakhir yang sudah dilewati GPU
    while (!g_token.empty() && (!g_bpPasang || g_token.front().nomor < g_bpNomor)) {
        g_tokenTampil = g_token.front().nilai;
        g_token.pop_front();
    }
    return g_tokenTampil;
}
static bool gx_bp_tunggu() { return g_bpPasang && !g_bpSudah; }
static void gx_bp_antar(CpuContext *c) {
    if (!gx_bp_tunggu() || !gx_nomor_selesai(g_bpNomor)) return;
    g_bpSudah = true;
    ios_reply(c, MemoryInline::Read32Slow(kBreakPointCB), 0, 0);
}
