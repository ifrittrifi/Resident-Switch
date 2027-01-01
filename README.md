# Resident-Switch

Port Resident Evil 4: Wii Edition (USA, `RB4E08`) ke Nintendo Switch lewat rekompilasi statis.
Dasar runtime: [Basara2-Switch](https://github.com/ifrittrifi/Basara2-Switch). Perender: [MesaBO2-Switch](https://github.com/ifrittrifi/MesaBO2-Switch).
**Repo ini harus tetap privat: akan berisi kode game.**

Status: tahap 3 selesai di **simulasi PC**: judul, menu, New Game, adegan mobil, gameplay r100 dengan HUD, dan QTE batu
menggelinding r10a sampai selesai. **NRO belum pernah dibangun dan belum pernah dicoba di Switch.**

| Berkas | Guna |
|---|---|
| `main.dol`, `rel/`, `re4.yml` | kode game dan setelan penerjemah |
| `tools/gabung_rel.py` | menggabungkan `main.dol` dan 146 modul REL menjadi satu program |
| `runtime/` | pengganti perangkat Wii, dari Basara2-Switch; `alamat.h`, `hooks.inc`, `modul.inc` khusus game ini |
| `runtime/cheat.inc` | cheat, diatur lewat `config.ini` |
| `runtime/matematika.inc` | fungsi matematika terpanas versi asli mesin |
| `sim/`, `tools/sim_lokal.sh` | simulasi PC tanpa .NET |
| `tools/ambil_bahan.sh`, `ambil_uji.sh` | Termux: ekstrak RVZ, kemas kode, kemas data uji |
| `tools/kenali.py`, `cari_simbol.py`, `buat_peta.py` | cari alamat SDK, buat peta fungsi |

Workflow (semua manual): `translate` (lulus dengan peta lama 38.142 fungsi; peta baru 39.211 fungsi), `full-build` (lulus), `no-cache-build`
(memakai cache objek; belum pernah dijalankan).

## Pasang di Switch

    sdmc:/switch/Resident-Switch/Resident-Switch.nro
    sdmc:/switch/Resident-Switch/game/sys/      (dari tools/ambil_bahan.sh)
    sdmc:/switch/Resident-Switch/game/files/    (seluruh isi disc milik sendiri)

Buka lewat title takeover (tahan R saat membuka sebuah game), bukan lewat album. `config.ini` dibuat sendiri saat pertama
dijalankan. Tahan + dan - selama 1 detik untuk keluar. Log: `Resident-Switch.log`.

## Layar lebar

Game selalu mendapat jawaban "TV 16:9" (`SCGetAspectRatio`, 801C80F4). Proyeksinya 4:3 di 448 baris, yang ditampilkan 336 baris
tengah: 1,3333 / 0,75 = 1,7778, tepat 16:9 tanpa peregangan. Diperiksa: judul, Options, adegan mobil, gameplay, QTE batu,
inventaris, peta, dan pemutar film (dengan film pola uji buatan sendiri, tanpa suara). `SIM_43=1` di simulasi mengembalikan mode 4:3 untuk pembanding.

## Cheat (`config.ini`, bagian `[cheat]`, bawaan mati)

| Kunci | Hasil | Uji di simulasi |
|---|---|---|
| `unlock_everything` | Professional, kostum, mode ekstra | Professional dan pilihan kostum muncul; mode ekstra belum dilihat |
| `unlimited_ammo` | peluru cadangan tidak habis, tetap harus reload | 0 ke 10 dan 6 ke 10 |
| `all_weapon_in_shop` | 25 senjata di pedagang | data pedagang benar; layar toko belum dilihat |
| `money` | jumlah uang | 0 ke 5.000.000 |
| `regen_health` | darah pulih sekian persen dari maksimum tiap detik; `false` = mati | 20: 100 ke 1200 dengan laju 240 per detik; berhenti di maksimum; pemain mati tetap mati |
| `regen_ashley_health` | sama, untuk Ashley yang dikawal; `false` = mati | nilai darahnya pulih sesuai laju dan batas; belum dilihat dengan Ashley di layar |
| `auto_qte` | tombol QTE tertekan sendiri, sekali atau berulang | batu r10a lolos; QTE lain belum dicoba |
| `auto_puzzle` | puzzle menyelesaikan dirinya begitu dibuka | logika lulus; belum dilihat di ruangan aslinya |
| `weapon_swap` | barang yang sedang diangkat di inventaris (X) berganti menjadi senjata: R3 berikutnya, L3 sebelumnya, B batal | spray menjadi Riot Gun, Handgun menjadi Red9; tetap ada sesudah simpan, mulai ulang, dan Load; Red9 menembak |
| `character` | tubuh pemain, lihat daftar di bawah | 13 karakter x 22 senjata: tembak, isi ulang, granat, roket, pisau; QTE batu 12 karakter; cutscene mobil Ada dan Ashley; simpan sebagai Krauser |

Busur Krauser (`runtime/busur.inc`, barang 0x52) ikut dalam giliran `weapon_swap` dan bisa dipakai semua karakter di mode cerita, dengan
anak panah tak terbatas. Simulasi: 16 karakter membidik dan memanah; Ganado 800 ke 0 dengan satu panah; inventaris (Leon, Krauser, Ada);
simpan, mulai ulang, dan Load (Krauser, Leon). Belum dicoba: Switch, Mercenaries, bos, dan lawan besar.

`character` (`runtime/karakter.inc`) hanya mengganti sumber model di `cPlLeon::setModel`, `setRightHand`, dan `setLeftHand`; `pl_type`
tetap 0. Mengganti `pl_type` memang membuat macet: `Event::ExeBeginEvt` hanya mendaftarkan model Leon ke cutscene bila `pl_type` 0,
dan tabel berkas senjata karakter lain hampir kosong. Tubuh di layar inventaris dan radio ikut karakter (`kar_layar`); nama di layar, teks radio, suara, dan film `.sfd` tetap Leon, dan bibir diam saat berbicara di radio maupun cutscene.

Cutscene langsung (`Evd/*.evd`) ikut berganti: `SetObj18` (8012869C) diberi tubuh karakter, dan potongan Leon dari `SetPartsSub`
(800F3D94) tetap dibuat tetapi tidak digambar. Naskah cutscene hanya menggerakkan tulang 0-63, yang nomornya sama di semua karakter
kecuali HUNK (tanpa jari). Bibir tidak bergerak karena bentuk wajahnya khusus Leon. Dilihat di simulasi: r100s03 untuk semua karakter
kecuali wesker dan police2, r101s21 (wesker), cutscene mobil r100 (ada, krauser, hunk). Perintah skrip: `evt r100s03`.

| Nilai | Karakter | Nilai | Karakter |
|---|---|---|---|
| `ada` | gaun merah, kain bergerak | `ashley` | pakaian biasa |
| `ada2` | gaun merah berpita | `ashley2` | pakaian kedua |
| `ada3` | pakaian misi, tali kulit | `ashley3` | baju zirah |
| `ada4` | seragam hitam | `luis` | Luis |
| `hunk`, `wesker`, `krauser` | karakter Mercenaries | `leon2`, `leon3` | Leon tanpa jaket, dengan rompi |
| `police`, `police2` | dua polisi di awal cerita (jarinya ditekuk) | `leon` | mati |

Pertarungan jarak dekat: cekikan depan, pegangan belakang (leon, ada3), dua tendangan, dan kepala terpenggal dilihat di desa r101.
`ada`, `ashley*`, `luis`, dan `police*` tidak punya potongan leher, jadi kepalanya tetap terpasang di adegan itu. Kepala meleleh
(Novistador) diuji dengan model pengganti. Perintah skrip: `musuh cekik|belakang|tendang|lutut|penggal|leleh`.

Jurus: Ada, HUNK, Wesker, dan Krauser memakai jurus Mercenaries mereka (`em46`, `em56`, `em66`, butir 0x25 berkas karakter); yang tidak
punya data (ashley*, luis, police*, leon2, leon3) memakai jurus Leon. Diuji di simulasi PC (desa r101, Ganado em15): jurus berdiri lewat
tombol A beserta tulisannya untuk ada, ada2, ada3, ada4, hunk, wesker, krauser; jurus ke musuh berlutut untuk ada, ada3, hunk, wesker; lutut
Krauser. Jenis musuh lain memakai tabel yang sama tetapi belum diuji satu per satu, dan belum ada uji di Switch.

Rangka semua karakter memakai ukuran aslinya (hanya Ada dan Ashley yang berbeda dari Leon); lengan musuh yang digeser ke lehernya (`kar_cekik`), pinggul Ashley diturunkan 32 mm supaya kakinya menapak (`kar_turun`), bola mata tidak dipindah ke letak mata Leon (`kar_mata`), gambar wajah polisi diambil dari cutscene r100 (`kar_wajah`), pisau digeser ke genggaman, dan kain memakai perhitungan yang sudah ada di `main.dol`.
Perintah skrip simulasi: `karakter NAMA` dan `senjata ID` (heksadesimal).

`auto_puzzle` (`runtime/teka_teki.inc`): lambang pintu r105, simbol r108/r118, lampu gereja r117, panel lukisan r209, lukisan geser
r20e, terminal r307, serta dua versinya di bab Ada (lampunya berjawaban lain). Puzzle yang meminta barang (pedang r207, cawan r211,
lambang Salazar) atau aksi (derek r30b, lift, saklar) tidak termasuk. `SIM_UJI_TEKA=1` menjalankan uji logikanya.

## Optimasi

- Panggilan fungsi langsung ke tujuan: 0 panggilan tetap lewat tabel; 27.481 panggilan lewat batu loncatan diluruskan.
  Panggilan virtual (tujuannya baru diketahui saat jalan) tetap mencari alamat.
- Kali matriks, normalisasi vektor, akar, dan kulit karakter memakai kode asli mesin. `SIM_UJI_MAT=1` membandingkannya bit
  demi bit dengan kode game: 0 beda dari puluhan juta panggilan.

## Tahap

1. **Kenali bahan.** Lulus: alamat SDK untuk layar, thread, disc, suara, kontroler, dan alarm diketahui.
2. **Terjemahkan.** Lulus: 0 opcode tidak dikenal, 0 lompatan tidak terselesaikan, semua hook utuh.
3. **Simulasi PC** sampai gameplay.
   Hasil Switch pertama (31-12-2026, log versi fc73f6b): judul, menu, New Game, dan film jalan; menu 30-60 fps tanpa suara putus. Macet
   sesudah film pembuka dengan `character = krauser`: data karakter tertimpa pemutar film. Diperbaiki, diulang di simulasi, belum di Switch.
   Hasil Switch kedua (31-12-2026, log versi 40b0b28): 5 menit main, r100 sampai rumah pertama, sekitar 30 fps. Tiga temuan, diperbaiki dan
   diulang di simulasi, belum di Switch: macet di panggilan radio bila dering masih berbunyi (hook 8015145C); cutscene memakai Leon dengan
   kostum Special 2 (tubuh dikenali dari jenis objek, bukan berkas); melewati film pembuka ikut membatalkan adegan mobil (naskah asli).
   Silau (31-12-2026): empat efek game (matahari, lampu, 800D6158, jejak) membaca kedalaman layar lewat GXPeekZ, yang tadinya selalu
   terjawab "terhalang". Sekarang dijawab dari frame GPU yang sudah selesai, tanpa menunggu GPU dan tanpa jeda pass tambahan (hook 801A2A0C).
   Simulasi: silau ranjau tampil dan padam saat terhalang; matahari belum pernah diuji, dan belum ada yang diuji di Switch.
   Fitur GX yang belum ditiru dicatat sekali di log sebagai "fitur belum didukung dipakai" (r100, r105, r117, r20e: tidak ada).
   Hasil Switch ketiga (31-12-2026, log versi 431cc6d): radio, cutscene karakter, dan silau normal; adegan mobil tersendat sampai 1,6 detik
   karena sekitar 80 shader dirakit di tengah adegan. Perbaikan, lulus di simulasi dan belum di Switch: register yang tidak dibaca shader
   dan jenis kabut tidak lagi menggandakan shader (`rapikan_pipa`); 357 susunan dari simulasi ikut di NRO dan disiapkan sejak layar
   judul (`runtime/shader_awal.bin`, dibuat `tools/gabung_shader.py`); yang masih kurang dirakit bersama dua thread pembantu.
   Cutscene dan suara (31-12-2026): naskah cutscene maju per frame, suaranya menurut waktu nyata. Gaun Ada dihitung 10 putaran, bukan 2
   seperti cutscene aslinya, sehingga gambarnya tertinggal 2-3 detik; sudah diperbaiki, dan tabrakan kain kini versi asli mesin.
   `runtime/sinkron.inc` menahan suara bila gambar tetap tersendat (tanpa melewati frame) dan mencatat `[sinkron]` di log.
   Hasil Switch keempat (31-12-2026, log versi 65f8336, Ada): 8 menit main sampai r101; adegan mobil selisih suara paling banyak 121 ms;
   busur Krauser terpasang pada Ada. Berhenti di `gagal membuat thread host`: tiap inventaris, radio, dan pemuatan ruangan membuat thread
   game baru dan thread host lamanya tidak pernah dilepas (85 buah). Sekarang dipakai ulang (`threads.inc`; simulasi: 184 thread game, 12
   thread host). Pertempuran r100 berjalan 24-28 fps; di simulasi beban lebih Ada berasal dari kain gaunnya (10 putaran x 35 bola), yang
   sekarang ditolak empat bola sekaligus (`mat_kain`, `mat_bola`): selisih CPU thread utama terhadap Leon 58% menjadi 7-17%. Belum diuji di Switch.
   Hasil Switch kelima (01-01-2027, log versi a9793fd, Ada): 4 menit, inventaris dan r100 awal; thread host berhenti di 13, akses salah 0,
   29,1-30 fps (pertempuran desa belum terulang). Jarak antarframe di hutan belum rata (sampai 1x=35 2x=80 3x=35) karena jam game dan
   layar terpisah; `runtime/irama.h` menahan frame yang terlalu cepat satu penyegaran, tanpa melewati frame. Baru diuji dengan model waktu;
   di log Switch lihat `1x`, `3x`, dan `ditahan` pada baris `[irama]`.
   Kesalahan pada cf73177 sampai 738f711: penyelaras memakai cutscene pertama sejak game menyala sebagai pemilik semua aliran, jadi mulai
   cutscene kedua suara ditahan sekitar 2,85 detik dan tertinggal sampai adegan habis. Angka "121 ms" pada hasil keempat hanya untuk adegan
   mobil; kedua log itu tidak memuat laporan untuk `aliran 2` dan `9`, dan itu seharusnya dibaca sebagai tanda kesalahan. Sekarang
   pemiliknya dicari dari nama cutscene (EventMgr::GetEvt), suara tidak pernah ditahan sebelum langkah naskahnya terlihat, dan tiap aliran
   melapor tiap 10 detik dan saat selesai (`TIDAK TERUKUR` bila langkahnya tidak ada). Simulasi: 13 aliran berurutan dalam satu sesi,
   selisih paling jauh 19 ms. `aliran 9` dan `31` belum terukur sampai habis. Belum diuji di Switch.
   Simulasi: 15 karakter di adegan mobil selisih paling banyak 0,1 detik tanpa penahan. Belum di Switch.
4. **Boot di Switch**, lalu kontroler, save, suara, video.
5. **Ukur dan percepat.**

## Modul REL

Kode game ini terbagi menjadi `main.dol` (2,7 MB) dan 146 modul `.rel` (11,5 MB): ruangan, musuh, senjata, pemain.
Tiap modul diberi alamat tetap sendiri sesudah MEM1 (0x81800000 ke atas), semua rujukannya diselesaikan sebelum
diterjemahkan, dan `OSLink`/`OSUnlink` diganti `runtime/modul.inc` yang hanya mengisi ulang data modul.

- [T] Seluruh 379.028 cabang di kode modul menuju alamat kode yang sah.
- Pemasangan dan pelepasan modul saat game berjalan: lulus di simulasi (ruangan, musuh, senjata).
- Hanya 2,7 MB kode modul yang unik. Musuh em10-em4f hampir kembar (sekitar 274 KB masing-masing), jadi NRO dan
  waktu build bisa dikecilkan banyak bila kodenya dipakai bersama. Belum dikerjakan.

## Akurasi pencarian alamat

Diuji pada `main.dol` Rune-Frontier: 30 dari 31 hook SDK ketemu di alamat yang benar. Yang beda (`80037910`)
adalah pembungkus milik game itu, bukan DVDGetDriveStatus. Versi SDK RE4 bisa berbeda, jadi hasilnya bisa lebih rendah.
