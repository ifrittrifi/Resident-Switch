// Perpindahan thread game. Penjadwal asli game (SelectThread) tetap dipakai; yang diganti hanya
// OSLoadContext: tiap OSThread punya thread host sendiri dan register CPU disimpan per thread.
// Disertakan dari guest.cpp.
#include <setjmp.h>
extern "C" void __real_func_8017725C(CpuContext *);   // OSSaveContext

namespace {
struct GuestThread {
    Fiber *fiber;
    CpuContext cpu;
    uint32_t context;      // alamat OSContext (= OSThread); 0 = belum diketahui
    uint32_t entry, exit;
    bool ulang;            // dipakai ulang untuk thread game lain: kembali ke awal thread_main
    jmp_buf awal;
};
std::vector<GuestThread *> g_luang;                           // thread host yang thread game-nya sudah dibuang
int g_hostN;
GuestThread *g_me;                                            // thread yang sedang berjalan
std::vector<std::pair<uint32_t, GuestThread *>> g_threads;    // OSContext -> thread
}

static uint32_t be32_at(const uint8_t *p) { return (uint32_t(p[0]) << 24) | (p[1] << 16) | (p[2] << 8) | p[3]; }

static GuestThread *thread_find(uint32_t context) {
    for (auto &t : g_threads)
        if (t.first == context) return t.second;
    return nullptr;
}
static void thread_forget(uint32_t context) {   // struct OSThread dipakai ulang oleh OSCreateThread
    for (size_t i = 0; i < g_threads.size(); i++)
        if (g_threads[i].first == context) {
            GuestThread *t = g_threads[i].second;
            g_threads.erase(g_threads.begin() + i);
            // Horizon membatasi jumlah thread: inventaris dan pemuatan ruangan membuat thread baru terus, jadi thread host-nya dipakai lagi
            if (t != g_me && t->entry && t->context == context) g_luang.push_back(t);
            return;
        }
}
static GuestThread *thread_current() {
    if (!g_me) { g_me = new GuestThread{}; g_me->fiber = fiber_adopt(); }
    return g_me;
}

static void thread_save_context(CpuContext *c) {
    // hanya panggilan dari SelectThread yang menandai pemilik konteks
    if (c->lr == kPemanggilSaveContext) {
        GuestThread *me = thread_current();
        if (me->context != c->gpr[3]) { thread_forget(c->gpr[3]); g_threads.push_back({c->gpr[3], me}); }
        me->context = c->gpr[3];
    }
    __real_func_8017725C(c);
}

// rantai pemanggil (alamat di kode game) dari rangka tumpukan guest: menunjukkan thread menunggu di mana
static void thread_chain(const char *who, uint32_t context, uint32_t sp) {
    char line[200];
    int at = snprintf(line, sizeof line, "[posisi] %s 0x%08X:", who, context);
    for (int i = 0; i < 14 && at < 180; i++) {
        const uint8_t *p = guest_ptr(sp, 4);
        if (!p) break;
        const uint32_t up = be32_at(p);
        const uint8_t *q = up > sp ? guest_ptr(up + 4, 4) : nullptr;
        if (!q) break;
        at += snprintf(line + at, sizeof line - at, " %08X", be32_at(q));
        sp = up;
    }
    host_log("%s", line);
}
static void thread_report(uint32_t sp_now) {
    thread_chain("aktif", g_me ? g_me->context : 0, sp_now);
    for (auto &t : g_threads)
        if (t.second != g_me) thread_chain("tidur", t.first, t.second->cpu.gpr[1]);
}

static void thread_main(void *arg) {
    GuestThread *const t = static_cast<GuestThread *>(arg);
    setjmp(t->awal);           // titik kembali saat thread host ini dipakai ulang
    pasang_dasar();
    g_me = t;
    g_cpu = t->cpu;
    CpuContextScope scope(&g_cpu);
    for (uint32_t pc : {t->entry, t->exit}) {   // fungsi thread, lalu OSExitThread
        const TranslatedFunctionInfo *f = TranslatedFunctionRegistry::FindByAddressPtr(pc);
        if (!f) { host_log("[thread] fungsi 0x%08X tidak ada", pc); break; }
        f->rawCpuInvoker(&g_cpu);
    }
    host_log("[thread] thread 0x%08X selesai tanpa berpindah", t->context);
    host_guest_halt();
}

static void thread_load_context(CpuContext *c) {
    const uint32_t ctx = c->gpr[3];
    GuestThread *me = thread_current();
    if (ctx == me->context) return;
    GuestThread *next = thread_find(ctx);
    if (!next) {
        auto reg = [ctx](uint32_t off) { return MemoryInline::Read32Slow(ctx + off); };
        const bool pakai = !g_luang.empty();
        if (pakai) { next = g_luang.back(); g_luang.pop_back(); next->ulang = true; }
        else next = new GuestThread{};
        next->cpu = *c; next->context = ctx; next->entry = reg(0x198); next->exit = reg(0x84);
        for (int i = 0; i < 32; i++) next->cpu.gpr[i] = reg(i * 4);
        next->cpu.cr = reg(0x80);
        next->cpu.lr = next->exit;
        next->cpu.ctr = reg(0x88);
        next->cpu.xer = reg(0x8C);
        next->cpu.msr = reg(0x19C) | 0x2000;
        if (!pakai) { next->fiber = fiber_new(thread_main, next); g_hostN++; }
        if (!next->fiber) { host_log("[thread] gagal membuat thread host ke-%d", g_hostN); host_guest_halt(); }
        g_threads.push_back({ctx, next});
        host_log("[thread] baru 0x%08X: mulai 0x%08X r1=0x%08X (host %d)", ctx, next->entry, next->cpu.gpr[1], g_hostN);
    }
    static int n;
    if (n++ < 40) host_log("[thread] pindah 0x%08X -> 0x%08X", me->context, ctx);
    me->cpu = *c;
    g_me = next;
    fiber_switch(me->fiber, next->fiber);
    if (me->ulang) { me->ulang = false; longjmp(me->awal, 1); }
    g_me = me;
    *c = me->cpu;
}
