// Alamat di main.dol Resident Evil 4 Wii Edition (RB4E08), dicari tools/kenali.py. Semua skor 1.000.
#pragma once
#include <stdint.h>

enum : uint32_t {
    // mulai
    kMulai = 0x8000403C,            // __start
    kTumpukan = 0x80452E68,         // __init_registers: r1
    kAwalSdk = 0x80174000,          // kode main.dol sebelum ini milik game, sesudahnya SDK dan pustaka

    // penjadwal
    kRunQueueBits = 0x8043E4E8,
    kRunQueueHint = 0x8043E4E4,
    kReschedule = 0x8043E4E0,
    kRuangKarakter = 0x300000u,     // ruang data cheat character sesudah modul REL, di luar RAM Wii (memory.cpp, karakter.inc)
    kPemanggilSaveContext = 0x8017E9F4,   // alamat kembali OSSaveContext di dalam SelectThread (8017E8F4)
    kOSWakeupThread = 0x8017F6B4,

    // alarm
    kAlarmQueue = 0x8043E460,       // head, tail
    kGetTime = 0x8017F994,
    kInsertAlarm = 0x80175A8C,
    kAlarmTidur = 0x8017F89C,       // SleepAlarmHandler, dipasang OSSleepTicks (8017F8C0)

    // layar
    kRetraceCount = 0x8043E6FC,
    kPreRetrace = 0x8043E6D0,
    kPostRetrace = 0x8043E6CC,
    kRetraceQueue = 0x8043E6D8,
    kFlushFlag = 0x8043E6F8,

    // grafis
    kBreakPointCB = 0x8043E94C,

    // suara
    kAXSiap = 0x8043E790,
    kAXPB = 0x8043E898,
    kAXJumlahVoice = 0x8043E8A4,
    kAXOutNewFrame = 0x80192D68,
    kAXOutAiCallback = 0x80192FC8,
    kAIDCallback = 0x8043E788,

    // keadaan game (cheat.inc)
    kPG = 0x8043D580,               // penunjuk: +20382 u16 tamat, +20392 u32 uang, +20396 u16 ruangan
    kPSys = 0x8043D584,             // penunjuk: +4 u32 pembuka konten
    kDataPedagang = 0x8031F7B0,
    kKey = 0x80332E80,              // tombol: +16 u64 ditahan, +24 u64 baru ditekan

    // kontroler
    kJenisEkstensi = 0x8033E594,
};
