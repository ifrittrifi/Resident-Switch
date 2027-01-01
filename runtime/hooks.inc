// Fungsi SDK yang diganti atau dicatat (lewat -Wl,--wrap). Alamat dari tools/kenali.py.
#define ASLI(addr) extern "C" void __real_func_##addr(CpuContext *);
TRACE(80175584, "OSExceptionInit")
TRACE(8017B194, "__OSInterruptInit")
TRACE(8017E334, "__OSThreadInit")
// modul REL (modul.inc)
SKIP(8017BE38, "OSLink", modul_link(c))
SKIP(8017C060, "OSUnlink", modul_unlink(c))
// perpindahan thread (threads.inc)
ASLI(8017EB34)
SKIP(8017EB34, "OSCreateThread", (thread_forget(c->gpr[3]), __real_func_8017EB34(c)))
extern "C" void __wrap_func_8017725C(CpuContext *c) { thread_save_context(c); }
extern "C" void __wrap_func_801772DC(CpuContext *c) { thread_load_context(c); }
// tempat menyela thread yang berputar tanpa tidur (vi.inc)
ASLI(8017B14C)
extern "C" void __wrap_func_8017B14C(CpuContext *c) { __real_func_8017B14C(c); sela(c); }   // OSRestoreInterrupts
// disc
ASLI(801831C4)
static void dvd_open_catat(uint32_t nama) {
    static int n;
    if (n++ < 400) host_log("[dvd] open \"%s\"", guest_str(nama).c_str());
}
SKIP(801831C4, "DVDOpen", (dvd_open_catat(c->gpr[3]), __real_func_801831C4(c)))
SKIP(80183654, "DVDReadAsyncPrio", dvd_read_async(c))
SKIP(8018373C, "DVDReadPrio", c->gpr[3] = dvd_read(c->gpr[3], c->gpr[4], c->gpr[5], c->gpr[6]))
ASLI(80187468)
extern "C" void __wrap_func_80187468(CpuContext *c) { while (dvd_deliver(c)) {} __real_func_80187468(c); }   // DVDGetCommandBlockStatus
// pemuat berkas game (80094620) berputar menanyakan ini tanpa pernah tidur: hasil baca disc dan sinyal layar diantar dari sini
static void status_drive(CpuContext *c) { while (dvd_deliver(c)) {} sela(c); c->gpr[3] = 0; }
SKIP(80187530, "DVDGetDriveStatus", status_drive(c))
SKIP(80187980, "DVDCancel", ([](CpuContext *x) { while (dvd_deliver(x)) {} x->gpr[3] = 0; }(c)))
// loop tunggu berkas yang lain (80093CAC) hanya memeriksa status berkasnya sendiri lewat fungsi ini, juga tanpa tidur
ASLI(800962C4)
extern "C" void __wrap_func_800962C4(CpuContext *c) { while (dvd_deliver(c)) {} sela(c); __real_func_800962C4(c); }
// grafis
TRACE(801A00CC, "GXInit")
ASLI(801A36FC)
SKIP(801A36FC, "GXCopyDisp", (__real_func_801A36FC(c), gx_flush()))
SKIP(801A2834, "GXDrawDone", gx_draw_done())
ASLI(801A2780)
SKIP(801A2780, "GXSetDrawSync", (gx_token_tulis(c->gpr[3] & 0xFFFF), __real_func_801A2780(c)))
// suara: chip DSP tidak ada, pencampurannya di ax.inc
SKIP(801767E4, "__OSInitAudioSystem", (void)0)
SKIP(8019128C, "__AI_SRC_INIT", (void)0)
SKIP(801930E0, "__AXOutInitDSP", (void)0)
extern "C" void __wrap_func_80195678(CpuContext *) {}   // AXFXReverbHiExpCallback: kiriman aux belum dicampur ax.inc
extern "C" void __wrap_func_80190F38(CpuContext *c) { g_aiAlamat = c->gpr[3] & 0x3FFFFFFF; g_aiPanjang = c->gpr[4]; }   // AIInitDMA
// IOS
SKIP(801C2DB8, "IOS_Open", c->gpr[3] = ios_open_path(c->gpr[3]))
SKIP(801C2CA0, "IOS_OpenAsync", ios_open_async(c))
SKIP(801C2F98, "IOS_Close", ios_close(c, false))
SKIP(801C2ED8, "IOS_CloseAsync", ios_close(c, true))
SKIP(801C3668, "IOS_Ioctl", ios_ioctl(c))
SKIP(801C3530, "IOS_IoctlAsync", ios_ioctl_async(c))
SKIP(801C39B8, "IOS_Ioctlv", ios_ioctlv(c))
SKIP(801C38D4, "IOS_IoctlvAsync", ios_ioctlv_async(c))
SKIP(801C3040, "IOS_ReadAsync", ios_rw(c, true, false))
SKIP(801C3140, "IOS_Read", ios_rw(c, false, false))
SKIP(801C3248, "IOS_WriteAsync", ios_rw(c, true, true))
SKIP(801C3348, "IOS_Write", ios_rw(c, false, true))
SKIP(801C3450, "IOS_SeekAsync", ios_seek_async(c))
// Wii Remote: Bluetooth tidak ada, Classic Controller selalu terpasang di kanal 1 (pad.inc)
SKIP(801DDE74, "WUD_tunggu_bluetooth", c->gpr[3] = 0)
SKIP(801D7858, "WPADGetStatus", c->gpr[3] = 3)   // WPAD_STATE_SETUP; KPADInit (8020BDEC) menunggunya
SKIP(801CC2B0, "WPADProbe", wpad_probe(c))
SKIP(8020B6DC, "KPADRead", kpad_read(c))
SKIP(801CC72C, "WPADControlMotor", (void)0)
// pesan game: OSReport dicatat sekali tiap jenis (di Wii eceran tidak tampil di mana pun)
static void pesan_game(const char *jenis, uint32_t fmt, uint32_t lr) {
    static uint32_t sudah[60], n;
    for (uint32_t i = 0; i < n; i++)
        if (sudah[i] == fmt) return;
    if (n >= 60) return;
    sudah[n++] = fmt;
    std::string teks = guest_str(fmt);
    for (char &ch : teks)
        if (ch == '\n' || ch == '\r') ch = ' ';
    host_log("[game] %s lr=0x%08X: %s", jenis, lr, teks.c_str());
}
SKIP(80177828, "OSReport", pesan_game("OSReport", c->gpr[3], c->lr))
// cheat (cheat.inc)
#include "cheat.inc"
ASLI(80032070)
extern "C" void __wrap_func_80032070(CpuContext *c) { cheat_unlock(); __real_func_80032070(c); }   // ExtFlagChk
ASLI(8003590C)
extern "C" void __wrap_func_8003590C(CpuContext *c) { if (cheat_bisa_reload(c)) c->gpr[3] = 1; else __real_func_8003590C(c); }   // cItemMgr::reloadable
ASLI(80035A64)
extern "C" void __wrap_func_80035A64(CpuContext *c) { if (cheat_reload(c)) c->gpr[3] = 1; else __real_func_80035A64(c); }   // cItemMgr::reload
ASLI(8003AD98)
extern "C" void __wrap_func_8003AD98(CpuContext *c) { __real_func_8003AD98(c); cheat_ruangan(c); }   // MerchantRoomInit
static void kar_jurus_tombol(CpuContext *c);            // karakter.inc
ASLI(8007DF3C)
extern "C" void __wrap_func_8007DF3C(CpuContext *c) {   // cActionButton::set
    const uint32_t daftar = c->gpr[3], jenis = c->gpr[4], fungsi = c->gpr[6], tanda = c->gpr[8];
    kar_jurus_tombol(c);
    __real_func_8007DF3C(c);
    cheat_qte_pasang(daftar, jenis, fungsi, tanda);
}
ASLI(8007D838)
extern "C" void __wrap_func_8007D838(CpuContext *c) { if (cheat_qte_jawab(c->gpr[4])) c->gpr[3] = 1; else __real_func_8007D838(c); }   // cActionButton::checkButton
ASLI(8199E638)
#include "teka_teki.inc"
#include "tukar_senjata.inc"
ASLI(8012A46C)
extern "C" void __wrap_func_8012A46C(CpuContext *c) {
    __real_func_8012A46C(c); cheat_qte_tekan();
#ifndef __SWITCH__
    teka_uji(c); tukar_sim(c);
#endif
}   // PadRead
// matematika terpanas (matematika.inc)
MAT(80181C5C, "PSMTXConcat", mat_kali, c->gpr[5], 48)
MAT(80182824, "PSVECNormalize", mat_satuan, c->gpr[4], 12)
MAT(80167D54, "kulit titik", mat_kulit<2>, c->gpr[3], c->gpr[5] * 6)
MAT(80167DC8, "kulit normal", mat_kulit<1>, c->gpr[3], c->gpr[5] * 3)
MAT(801B612C, "akar", mat_akar, 0, 0)
MAT(801827C0, "PSVECAdd", vek_tambah, c->gpr[5], 12)
MAT(801827E4, "PSVECSubtract", vek_kurang, c->gpr[5], 12)
MAT(801828E4, "PSVECCrossProduct", vek_silang, c->gpr[5], 12)
MAT(80182480, "PSMTXMultVec", mat_titik, c->gpr[5], 12)
ASLI(8012F180)
extern "C" void __wrap_func_8012F180(CpuContext *c) { g_bentukDari = 0; __real_func_8012F180(c); }   // penClothMove: bentuk tabrakan dibuat ulang
ASLI(801307CC)
extern "C" void __wrap_func_801307CC(CpuContext *c) {   // penClothAtCk
#ifndef __SWITCH__
    if (g_ujiMat) {
        static uint64_t kali, luar, beda;
        const uint32_t r3 = c->gpr[3]; const bool diLuar = mat_bola(c);
        c->gpr[3] = r3; __real_func_801307CC(c);
        luar += diLuar; if (diLuar && c->gpr[3]) beda++;
        if (++kali % 200000 == 0) host_log("[mat] bola kain: %llu kali, %llu di luar, %llu beda", (unsigned long long)kali, (unsigned long long)luar, (unsigned long long)beda);
        return;
    }
#endif
    if (!mat_bola(c)) __real_func_801307CC(c);
}
ASLI(80131094)
extern "C" void __wrap_func_80131094(CpuContext *c) {   // penClothAtCkParallel
#ifndef __SWITCH__
    if (g_ujiMat) { mat_uji_kain(c, __real_func_80131094); return; }
#endif
    if (!mat_kain(c)) __real_func_80131094(c);
}

// SCGetAspectRatio: layar Switch selalu 16:9 dan perender mengisi seluruh layar. Setelan Wii tidak ada di port, jadi tanpa ini
// game mengira TV-nya 4:3, menggambar dengan proyeksi 4:3, lalu gambarnya tertarik 1,33x ke samping.
#ifndef __SWITCH__
SKIP(801C80F4, "SCGetAspectRatio", c->gpr[3] = getenv("SIM_43") ? 0 : 1)
#else
SKIP(801C80F4, "SCGetAspectRatio", c->gpr[3] = 1)
#endif

// cheat auto_puzzle (teka_teki.inc)
ASLI(8014E2A0)
extern "C" void __wrap_func_8014E2A0(CpuContext *c) { if (!teka_menu(c)) __real_func_8014E2A0(c); }     // SceMesSet
ASLI(8003E5D0)
extern "C" void __wrap_func_8003E5D0(CpuContext *c) { if (!teka_menu(c)) __real_func_8003E5D0(c); }     // MessageControl::MesSet
ASLI(8014E4A0)
extern "C" void __wrap_func_8014E4A0(CpuContext *c) { if (!teka_pilih(c)) __real_func_8014E4A0(c); }    // SceMesGetSelection
extern "C" void __wrap_func_8199E638(CpuContext *c) { const uint32_t p = c->gpr[3]; __real_func_8199E638(c); teka_geser(c, p); }   // r20e_checkSolved

// cheat weapon_swap (tukar_senjata.inc)
ASLI(8013ECBC)
extern "C" void __wrap_func_8013ECBC(CpuContext *c) { tukar_senjata(c); __real_func_8013ECBC(c); }      // pzlPlayer::movePiece
ASLI(8013EA30)
extern "C" void __wrap_func_8013EA30(CpuContext *c) { tukar_batal(c); __real_func_8013EA30(c); }        // pzlPlayer::relPiece
ASLI(8013E990)
extern "C" void __wrap_func_8013E990(CpuContext *c) { __real_func_8013E990(c); if (c->gpr[3]) g_tukarKeping = 0; }   // pzlPlayer::putPiece

// cheat character (karakter.inc): sumber model pemain dibelokkan, logikanya tetap Leon
#include "karakter.inc"
// busur Krauser (busur.inc)
#include "busur.inc"
ASLI(80141590)
extern "C" void __wrap_func_80141590(CpuContext *c) { busur_berkas(c->gpr[3]); __real_func_80141590(c); }   // ReadWepData
ASLI(80138F94)
extern "C" void __wrap_func_80138F94(CpuContext *c) { busur_pasang(); __real_func_80138F94(c); }            // cPlayer::weaponInit
ASLI(818236B4)
extern "C" void __wrap_func_818236B4(CpuContext *c) {   // weaponFilename (Sscrn): model busur di layar inventaris hanya terdaftar untuk Krauser
    const bool ganti = c->gpr[4] == kNoBusur && busur_cerita();
    const uint32_t a = t32(kPG) + 20424;
    if (ganti) MemoryInline::Write8Slow(a, 4);
    __real_func_818236B4(c);
    if (ganti) MemoryInline::Write8Slow(a, 0);
}
ASLI(81827BD8)
extern "C" void __wrap_func_81827BD8(CpuContext *c) { if (!busur_pratinjau(c)) __real_func_81827BD8(c); }  // wep02Init, juga untuk nomor yang tidak dikenal
ASLI(80035D58)
extern "C" void __wrap_func_80035D58(CpuContext *c) { if (busur_butir(c->gpr[4])) c->gpr[3] = 1; else __real_func_80035D58(c); }     // cItemMgr::trigger(butir)
ASLI(800361EC)
extern "C" void __wrap_func_800361EC(CpuContext *c) { if (busur_butir(c->gpr[4])) c->gpr[3] = 99; else __real_func_800361EC(c); }    // cItemMgr::bulletNum(butir)
ASLI(800668B8)
extern "C" void __wrap_func_800668B8(CpuContext *c) { if (!kar_model(c)) __real_func_800668B8(c); }                        // cPlLeon::setModel
ASLI(80066B68)
extern "C" void __wrap_func_80066B68(CpuContext *c) { if (!kar_tangan(c, true, c->gpr[4])) __real_func_80066B68(c); }      // setRightHand
ASLI(80066C40)
extern "C" void __wrap_func_80066C40(CpuContext *c) {   // setLeftHand
    if (kar_tangan(c, false, c->gpr[4])) return;
    if (c->gpr[4] > 5 && c->gpr[4] < 16) c->gpr[4] = 1;    // 7 = genggaman busur milik Krauser; bagi Leon angka di atas 5 berarti alamat model
    __real_func_80066C40(c);
}
ASLI(80066B10)
extern "C" void __wrap_func_80066B10(CpuContext *c) { if (!karakter()) __real_func_80066B10(c); }   // setWound: luka di lengan Leon
ASLI(80066DA8)
extern "C" void __wrap_func_80066DA8(CpuContext *c) { if (!karakter()) __real_func_80066DA8(c); }   // setFace: raut wajah Leon
ASLI(80066E50)
extern "C" void __wrap_func_80066E50(CpuContext *c) { if (!karakter()) __real_func_80066E50(c); else if (!c->gpr[4]) kar_kepala(c, 0, 0); }   // setHead(0): terpenggal
ASLI(80066F08)
extern "C" void __wrap_func_80066F08(CpuContext *c) { if (!karakter()) __real_func_80066F08(c); else kar_kepala(c, c->gpr[4], c->gpr[5]); }   // setHead(bin, tpl): meleleh
ASLI(80119884)
extern "C" void __wrap_func_80119884(CpuContext *c) { if (g_layar.aktif) kar_layar_badan(c); if (kar_kepala_putus(c)) __real_func_80119884(c); }   // cModel::modelInit
ASLI(80067120)
extern "C" void __wrap_func_80067120(CpuContext *c) { if (!kar_kain(c, true)) __real_func_80067120(c); }   // kain Leon (jaket, rambut): pasang
ASLI(80137230)
extern "C" void __wrap_func_80137230(CpuContext *c) { if (!kar_jurus_pasang(c)) __real_func_80137230(c); }     // SetPlDamage
ASLI(8011C310)
extern "C" void __wrap_func_8011C310(CpuContext *c) { kar_jurus_gerak(c); __real_func_8011C310(c); }           // MotionSetCore
ASLI(80072B00)
extern "C" void __wrap_func_80072B00(CpuContext *c) {   // cPlayer::move: jurus membaca pl_type untuk waktu, jangkauan, dan efeknya
    cheat_regen();
    kar_cekik(c->gpr[3]);
    const uint8_t t = kar_tipe();
    if (!t || !kar_jurus_jalan(c->gpr[3])) { __real_func_80072B00(c); return; }
    const uint32_t a = t32(kPG) + 20424;
    g_tipeTimpa = true; MemoryInline::Write8Slow(a, t);
    __real_func_80072B00(c);
    MemoryInline::Write8Slow(a, 0); g_tipeTimpa = false;
}
ASLI(8012869C)
extern "C" void __wrap_func_8012869C(CpuContext *c) { const bool ganti = kar_evt_tubuh(c); __real_func_8012869C(c); if (ganti) kar_evt_pasang(c); }   // SetObj18
ASLI(800F3D94)
extern "C" void __wrap_func_800F3D94(CpuContext *c) { kar_evt_potongan(c, __real_func_800F3D94); }      // Event::ExePacket_SetPartsSub
ASLI(8011A628)
extern "C" void __wrap_func_8011A628(CpuContext *c) { if (g_karTangkap) { g_karTempel[0] = c->gpr[3]; g_karTempel[1] = c->gpr[4]; } __real_func_8011A628(c); }   // cModel::addModel
ASLI(80119AE4)
extern "C" void __wrap_func_80119AE4(CpuContext *c) { if (!g_karTangkap || !kar_milik(c->gpr[3])) __real_func_80119AE4(c); }   // cModel::setPartsOffset: letak tulang kepala Leon
ASLI(801355B4)
extern "C" void __wrap_func_801355B4(CpuContext *c) {   // PlClothSetLeon
    if (kar_milik(c->gpr[3])) { for (int i = 0; i < 3; i++) g_karKain[i] = c->gpr[4 + i]; return; }
    __real_func_801355B4(c);
}
ASLI(8013564C)
extern "C" void __wrap_func_8013564C(CpuContext *c) {   // PlClothMoveLeon
    if (kar_milik(c->gpr[3])) { kar_evt_tangan(c->gpr[3], kar_jari_ada(karakter())); kar_kain_jalan(c, false, c->gpr[4], c->gpr[5], c->gpr[6]); } else __real_func_8013564C(c);
}
// SceSleep/TaskSleep: di thread layar tambahan (radio, inventaris, toko) fungsi ini langsung kembali tanpa tidur, jadi menunggu suara,
// disc, atau layar di sana adalah putaran murni; di Wii interupsi tetap berjalan. Di sini pekerjaan interupsi harus disisipkan sendiri,
// kalau tidak seluruh game berhenti (macet di panggilan radio pertama, 31-12-2026).
ASLI(8015145C)
extern "C" void __wrap_func_8015145C(CpuContext *c) { __real_func_8015145C(c); sela(c); }
// Simulasi tanpa berkas suara: aliran yang 5 detik tidak siap dianggap siap. Di Switch fungsi aslinya dipakai apa adanya.
// Pembungkusnya harus selalu ada: daftar --wrap dibaca dari teks berkas ini tanpa melihat #ifndef.
ASLI(800F9844)
extern "C" void __wrap_func_800F9844(CpuContext *c) {
    __real_func_800F9844(c);
#ifndef __SWITCH__
    static uint64_t sejak; static bool tunggu;
    if (!c->gpr[3]) { if (tunggu) host_log("[sim] aliran suara siap sesudah %llu ms", (unsigned long long)((host_us() - sejak) / 1000)); tunggu = false; }
    else if (!tunggu) { tunggu = true; sejak = host_us(); }
    else if (host_us() - sejak > 5000000) { c->gpr[3] = 0; tunggu = false; host_log("[sim] aliran suara tidak siap, dilewati"); }
#endif
}
// Film pembuka (st1 r120, 81934750): naskah aslinya menganggap melewati film = membatalkan semua pembuka, jadi adegan mobil dan
// panggilan radio pertama ikut hilang. Di sini tombol lewati hanya berlaku untuk filmnya. Panggilan ini hanya terjadi bila dibatalkan.
ASLI(801159B0)
extern "C" void __wrap_func_801159B0(CpuContext *c) {
    if (c->lr == 0x8193483Cu) {
        const uint32_t a = t32(kPG) + 0x52CC + 4;            // Scenario_flg[1], SCF_R120_EVENT_CANCEL = 59
        MemoryInline::Write32Slow(a, t32(a) & ~0x10u);
        host_log("[film] pembuka dilewati, adegan mobil tetap diputar");
        return;
    }
    __real_func_801159B0(c);
}
// GXPeekZ membaca kedalaman satu piksel langsung dari EFB (0xC8000000). Dipakai empat efek untuk tahu apakah sumber cahaya
// terhalang: silau matahari (800CF354), lampu (800E1324), 800D6158, dan jejak cahaya (800CD4B0). Di Wii game menunggu GPU; di sini
// titiknya dititipkan ke urutan perintah dan jawabannya diambil dari frame yang sudah selesai, jadi tidak ada yang menunggu.
// Tiap titik dikenali dari benda dan nomor titiknya, bukan letaknya, supaya tetap cocok saat kamera bergerak. Lampu yang berkedip
// (ranjau) dibuat baru tiap kedip dan hanya hidup 5 frame: jawabannya diwarisi dari titik lain yang belum lama ada di dekatnya.
// Tanpa itu pun dianggap terlihat sampai GPU menjawab; benda yang terhalang langsung dipadamkan game begitu jawabannya datang.
ASLI(801A2A0C)
extern "C" void __wrap_func_801A2A0C(CpuContext *c) {
    struct Titik { uint32_t kunci; uint64_t dipakai; int x, y; };
    constexpr uint32_t BELUM = ~0u;
    static Titik t[GX_INTIP_MAKS];
    const bool jejak = c->lr == 0x800CD630u;
    const uint32_t kunci = (c->lr == 0x800E149Cu ? c->gpr[31] : jejak ? c->gpr[29] : c->gpr[26]) ^ (jejak ? 63 : c->gpr[25] & 63) << 24;
    const int x = int(c->gpr[3] & 0x3FF), y = int(c->gpr[4] & 0x3FF);
    const uint32_t awal = (kunci * 0x9E3779B1u) >> 24;
    uint32_t no = awal; bool ada = false;
    for (uint32_t i = 0; i < 24 && !ada; i++) {
        const uint32_t k = (awal + i) % GX_INTIP_MAKS;
        if (t[k].kunci == kunci) { no = k; ada = true; }
        else if (t[k].dipakai < t[no].dipakai) no = k;
    }
    if (!ada || g_retrace - t[no].dipakai > 20) {       // benda baru, atau alamatnya dipakai lagi oleh benda lain
        uint32_t z = BELUM; int dekat = 25;
        for (uint32_t k = 0; k < GX_INTIP_MAKS; k++) {
            const int d = std::abs(t[k].x - x) + std::abs(t[k].y - y);
            const uint32_t v = __atomic_load_n(&g_intip[k], __ATOMIC_RELAXED);
            if (d < dekat && t[k].kunci && v != BELUM && g_retrace - t[k].dipakai <= 180) { dekat = d; z = v; }
        }
        t[no].kunci = kunci;
        __atomic_store_n(&g_intip[no], z, __ATOMIC_RELAXED);
    }
    t[no].dipakai = g_retrace; t[no].x = x; t[no].y = y;
    gx_tulis(uint8_t(0x61)); gx_tulis(uint32_t(__builtin_bswap32(0x7A000000u | no)));
    gx_tulis(uint8_t(0x61)); gx_tulis(uint32_t(__builtin_bswap32(0x7B000000u | uint32_t(x) | uint32_t(y) << 10)));
    const uint32_t z = __atomic_load_n(&g_intip[no], __ATOMIC_RELAXED);
    MemoryInline::Write32Slow(c->gpr[5], z == BELUM ? 0xFFFFFFu : z);
}
ASLI(80067150)
extern "C" void __wrap_func_80067150(CpuContext *c) {
#ifndef __SWITCH__
    kar_sim(c);
#endif
    if (!kar_kain(c, false)) __real_func_80067150(c);
}   // kain Leon: gerakkan
// penyelaras cutscene (sinkron.inc)
ASLI(800F5704)
extern "C" void __wrap_func_800F5704(CpuContext *c) {   // Event::CalNextFrame
    sinkron_langkah(c->gpr[3]);
#ifndef __SWITCH__
    // SIM_JEDA=1: buat game tersendat dengan sengaja (1 detik sekali, lalu 100 frame yang terlambat) untuk menguji penyelarasnya
    if (static const bool jeda = getenv("SIM_JEDA"); jeda && g_sk.bunyi) {
        const uint64_t sampai = host_us() + (g_sk.frame == 300 ? 1000000 : g_sk.frame >= 900 && g_sk.frame < 1000 ? 38000 : 0);
        while (host_us() < sampai) sela(c);
    }
#endif
    __real_func_800F5704(c);
}
ASLI(800F7724)
extern "C" void __wrap_func_800F7724(CpuContext *c) { sinkron_habis(c->gpr[4]); __real_func_800F7724(c); }        // EventMgr::DelEvt
ASLI(800F816C)
extern "C" void __wrap_func_800F816C(CpuContext *c) {   // EventMgr::EvtSndStrPlay: kembali saat alirannya siap dan dimulai
    host_log("[sinkron] aliran %d blok %d cara %d", int(c->gpr[6]), int(c->gpr[5]), int(c->gpr[7]));
    const uint32_t evtMgr = c->gpr[3], nama = c->gpr[4], blok = c->gpr[5], cara = c->gpr[7];
    g_sk.sela++; __real_func_800F816C(c); g_sk.sela = 0;
    if (!blok || !cara) return;                       // musik ruangan, atau suara yang memang tidak mengikuti gambar
    const uint32_t r1 = c->gpr[1], keluar = r1 - 0x20;
    c->gpr[1] = r1 - 0x40;                            // EventMgr::GetEvt(nama, &evt): pemilik alirannya
    MemoryInline::Write32Slow(keluar, 0);
    const bool ada = panggil(c, func_800F771C, evtMgr, nama, keluar) == 1;
    c->gpr[1] = r1;
    sinkron_mulai(ada ? t32(keluar) : 0);
}
ASLI(8011A158)
extern "C" void __wrap_func_8011A158(CpuContext *c) { kar_matriks(c, __real_func_8011A158); }     // cModel::partsWorldCalc: pinggul karakter dan lengan musuh yang memegangnya
// tubuh pemain di layar inventaris dan radio (karakter.inc, kar_layar)
ASLI(818274D8)
extern "C" void __wrap_func_818274D8(CpuContext *c) { kar_layar(c, __real_func_818274D8, false); }     // leonModelInit
ASLI(818239C4)
extern "C" void __wrap_func_818239C4(CpuContext *c) { kar_layar(c, __real_func_818239C4, true); }     // tel00ModelInit
ASLI(8011B624)
extern "C" void __wrap_func_8011B624(CpuContext *c) {   // ModInfoMgr.create
    if (!g_layar.aktif || !g_layar.model) { __real_func_8011B624(c); return; }
    const bool tutup = kar_layar_potong(c);
    __real_func_8011B624(c);
    if (tutup && c->gpr[3] && g_layar.n < 12) g_layar.sembunyi[g_layar.n++] = c->gpr[3];
}
