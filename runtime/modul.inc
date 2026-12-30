// Modul REL. Kodenya sudah diterjemahkan pada alamat tetap (tools/gabung_rel.py, modul_tetap.h), jadi OSLink tidak
// merelokasi apa pun: ia hanya mengisi data dan bss modul di alamat tetap, lalu mengarahkan prolog dan epilog di
// kepala modul ke sana. Disertakan dari guest.cpp.
// Game juga melepas modul lalu menautkannya lagi dari penampung yang sama (80142654, 801426CC); di Wii isi data dan
// bss-nya bertahan. Karena itu saat dilepas isinya disimpan per penampung.
namespace {
std::map<uint32_t, uint32_t> g_modulAktif;                  // id -> alamat kepala modul yang memakai alamat tetapnya
std::map<uint32_t, std::vector<uint8_t>> g_modulSimpan;     // alamat kepala -> data + bss saat dilepas
constexpr uint32_t kTandaLepas = 0x4C455041u;               // ditulis di +4 (tautan antrean) saat dilepas; berkas baru menimpanya
}
static const ModulTetap *modul_cari(uint32_t id) {
    for (const ModulTetap &m : kModul)
        if (m.id == id) return &m;
    return nullptr;
}
static void modul_link(CpuContext *c) {
    const uint32_t h = c->gpr[3];
    auto rd = [](uint32_t a) { return MemoryInline::Read32Slow(a); };
    auto wr = [](uint32_t a, uint32_t v) { MemoryInline::Write32Slow(a, v); };
    const uint32_t id = rd(h);
    const ModulTetap *m = modul_cari(id);
    // berkas .drs dan .das juga membawa salinan modul: harus versi yang sama dengan yang diterjemahkan
    if (m && (rd(h + 36) ^ rd(h + 32)) != m->tanda) host_log("[modul] PERHATIAN: isi %s di 0x%08X berbeda dari berkas .rel", m->nama, h);
    if (!m) { host_log("[modul] id %u di 0x%08X tidak dikenal, lr=0x%08X", id, h, c->lr); c->gpr[3] = 0; return; }
    if (const auto it = g_modulAktif.find(id); it != g_modulAktif.end() && it->second != h)
        host_log("[modul] PERHATIAN: %s ditautkan lagi di 0x%08X, padahal masih dipakai dari 0x%08X", m->nama, h, it->second);
    uint8_t *data = const_cast<uint8_t *>(guest_ptr(m->data, m->dataN)), *bss = const_cast<uint8_t *>(guest_ptr(m->bss, m->bssN));
    const auto lama = g_modulSimpan.find(h);
    const bool ulang = lama != g_modulSimpan.end() && rd(h + 4) == kTandaLepas && lama->second.size() == m->dataN + m->bssN;
    if (ulang) {
        std::memcpy(data, lama->second.data(), m->dataN);
        std::memcpy(bss, lama->second.data() + m->dataN, m->bssN);
    } else {
        std::memcpy(data, guest_modul_asli(m->data), m->dataN);
        std::memset(bss, 0, m->bssN);
    }
    g_modulSimpan.erase(h);
    g_modulAktif[id] = h;
    wr(h + 4, 0); wr(h + 8, 0);
    wr(h + 52, m->prolog); wr(h + 56, m->epilog); wr(h + 60, m->unresolved);
    static int n;
    if (n++ < 400) host_log("[modul] pasang %s id=%u dari 0x%08X%s", m->nama, id, h, ulang ? " (isi lama)" : "");
    c->gpr[3] = 1;
}
static void modul_unlink(CpuContext *c) {
    const uint32_t h = c->gpr[3], id = MemoryInline::Read32Slow(h);
    const ModulTetap *m = modul_cari(id);
    if (!m) { c->gpr[3] = 0; return; }
    if (const auto it = g_modulAktif.find(id); it != g_modulAktif.end() && it->second == h) {
        const uint8_t *data = guest_ptr(m->data, m->dataN), *bss = guest_ptr(m->bss, m->bssN);
        std::vector<uint8_t> &s = g_modulSimpan[h];
        s.assign(data, data + m->dataN);
        s.insert(s.end(), bss, bss + m->bssN);
        g_modulAktif.erase(it);
        MemoryInline::Write32Slow(h + 4, kTandaLepas);
    }
    static int n;
    if (n++ < 400) host_log("[modul] lepas %s id=%u dari 0x%08X", m->nama, id, h);
    c->gpr[3] = 1;
}
