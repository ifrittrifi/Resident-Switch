// Meratakan jarak antarframe. Game 30 fps, layar 60 Hz: frame yang selesai sekitar batas penyegaran kadang telat satu penyegaran, lalu
// frame berikutnya tampil terlalu cepat (3x lalu 1x). Frame yang terlalu cepat itu ditahan satu penyegaran; sejak itu selalu ada
// cadangan waktu satu penyegaran, jadi keterlambatan kecil tidak terlihat. Tidak ada frame yang dilewati.
#pragma once
#include <stdint.h>
struct Irama {
    uint32_t riwayat[4] = {1, 1, 1, 1}; unsigned i = 0;
    // lama = penyegaran sejak frame terakhir diambil; umur_us = sudah berapa lama frame baru ini siap
    bool tahan(uint32_t lama, uint64_t umur_us) const {
        if (lama >= 2 || riwayat[0] + riwayat[1] + riwayat[2] + riwayat[3] < 7) return false;    // menu 60 fps tidak pernah ditahan
        return umur_us < 13500;    // sudah siap sejak frame lalu diambil: game menunggu kita (60 fps, atau cadangan menumpuk), jadi lepas
    }
    void ambil(uint32_t lama) { riwayat[i++ & 3] = lama < 4 ? lama : 4; }
};
