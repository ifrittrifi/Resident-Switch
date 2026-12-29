# Resident-Switch

Port Resident Evil 4: Wii Edition (USA, `RB4E08`) ke Nintendo Switch lewat rekompilasi statis.
Dasar runtime: [Basara2-Switch](https://github.com/ifrittrifi/Basara2-Switch). Perender: [MesaBO2-Switch](https://github.com/ifrittrifi/MesaBO2-Switch).
**Repo ini harus tetap privat: akan berisi kode game.**

Status: tahap 3 (simulasi PC). Game boot, OS Wii, thread, grafis, dan pembacaan disc jalan, lalu berhenti karena
data game belum ada di simulasi. Belum pernah menampilkan gambar. NRO belum dibangun.

| Berkas | Guna |
|---|---|
| `main.dol`, `rel/`, `re4.yml` | kode game dan setelan penerjemah |
| `tools/gabung_rel.py` | menggabungkan `main.dol` dan 146 modul REL menjadi satu program |
| `runtime/` | pengganti perangkat Wii, dari Basara2-Switch; `alamat.h`, `hooks.inc`, `modul.inc` khusus game ini |
| `sim/`, `tools/sim_lokal.sh` | simulasi PC tanpa .NET |
| `tools/ambil_bahan.sh`, `ambil_uji.sh` | Termux: ekstrak RVZ, kemas kode, kemas data uji |
| `tools/kenali.py`, `cari_simbol.py`, `buat_peta.py` | cari alamat SDK, buat peta fungsi |

Workflow (semua manual, belum pernah dijalankan di repo ini): `translate`, `full-build`, `no-cache-build`.

## Tahap

1. **Kenali bahan.** Lulus: alamat SDK untuk layar, thread, disc, suara, kontroler, dan alarm diketahui.
2. **Terjemahkan.** Lulus: 0 opcode tidak dikenal, 0 lompatan tidak terselesaikan, semua hook utuh.
3. **Simulasi PC** sampai gameplay.
4. **Boot di Switch**, lalu kontroler, save, suara, video.
5. **Ukur dan percepat.**

## Modul REL

Kode game ini terbagi menjadi `main.dol` (2,7 MB) dan 146 modul `.rel` (11,5 MB): ruangan, musuh, senjata, pemain.
Tiap modul diberi alamat tetap sendiri sesudah MEM1 (0x81800000 ke atas), semua rujukannya diselesaikan sebelum
diterjemahkan, dan `OSLink`/`OSUnlink` diganti `runtime/modul.inc` yang hanya mengisi ulang data modul.

- [T] Seluruh 379.028 cabang di kode modul menuju alamat kode yang sah.
- [D] Pemasangan modul saat game berjalan belum pernah teruji: simulasi belum sampai ke sana.
- Hanya 2,7 MB kode modul yang unik. Musuh em10-em4f hampir kembar (sekitar 274 KB masing-masing), jadi NRO dan
  waktu build bisa dikecilkan banyak bila kodenya dipakai bersama. Belum dikerjakan.

## Akurasi pencarian alamat

Diuji pada `main.dol` Rune-Frontier: 30 dari 31 hook SDK ketemu di alamat yang benar. Yang beda (`80037910`)
adalah pembungkus milik game itu, bukan DVDGetDriveStatus. Versi SDK RE4 bisa berbeda, jadi hasilnya bisa lebih rendah.
