# Resident-Switch

Port Resident Evil 4: Wii Edition (USA, `RB4E08`) ke Nintendo Switch lewat rekompilasi statis.
Dasar runtime: [Basara2-Switch](https://github.com/ifrittrifi/Basara2-Switch). Perender: [MesaBO2-Switch](https://github.com/ifrittrifi/MesaBO2-Switch).
**Repo ini harus tetap privat: akan berisi kode game.**

Status: tahap 1 (mengenali bahan). Belum ada kode game yang diterjemahkan, belum ada NRO.

| Berkas | Guna |
|---|---|
| `tools/ambil_bahan.sh` | Termux: ekstrak RVZ, kemas kode game dan daftar berkas |
| `tools/kenali.py` | cari alamat SDK, buat peta fungsi, periksa modul REL |
| `tools/cari_simbol.py`, `buat_peta.py` | dipakai `kenali.py`, dari Basara2-Switch |

## Tahap

1. **Kenali bahan.** Lulus: alamat SDK untuk layar, thread, disc, suara, kontroler, dan alarm diketahui.
2. **Terjemahkan.** Lulus: 0 opcode tidak dikenal, 0 lompatan tidak terselesaikan, semua hook utuh.
3. **Simulasi PC** sampai gameplay.
4. **Boot di Switch**, lalu kontroler, save, suara, video.
5. **Ukur dan percepat.**

## Risiko utama: modul REL [D]

Versi GameCube game ini memecah kodenya menjadi `main.dol` dan 114 modul `.rel` (ruangan, musuh, senjata, pemain).
Bila versi Wii sama, runtime Basara2 belum cukup, karena hanya mengenal `main.dol`, dan WiiCompiled hanya menerima satu REL.

Rencana bila modulnya memang ada: beri tiap modul alamat tetap yang unik di celah MEM1-MEM2, gabungkan dengan
`main.dol` sebelum diterjemahkan, dan ganti pemuat modul (OSLink/OSUnlink) agar mengisi ulang data modul di alamat itu.
Belum diuji. Diputuskan sesudah `laporan.txt` ada.

## Akurasi pencarian alamat

Diuji pada `main.dol` Rune-Frontier: 30 dari 31 hook SDK ketemu di alamat yang benar. Yang beda (`80037910`)
adalah pembungkus milik game itu, bukan DVDGetDriveStatus. Versi SDK RE4 bisa berbeda, jadi hasilnya bisa lebih rendah.
