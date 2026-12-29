#!/usr/bin/env bash
# Tahap 1, dijalankan di Termux. Mengekstrak disc, lalu mengemas kode game dan daftar isinya (bukan data gamenya).
#   bash ambil_bahan.sh [file.rvz]
# Hasil: Resident-Switch/game (untuk kartu SD nanti) dan Download/RE4-kode.zip (untuk dikirim ke Claude).
# Dari ambil_data.sh di Basara2-Switch.
set -euo pipefail
SD=${SD:-/storage/emulated/0}
DISC=${1:-"$SD/download/1DMP/Compressed/RVZ/Resident Evil 4 - Wii Edition (USA).rvz"}
IDGAME=RB4E08
GAME=$SD/Resident-Switch/game
ZIP=$SD/Download/RE4-kode.zip
NOD=${NOD:-$HOME/nodtool-re4}
URL=https://github.com/encounter/nod/releases/download/v2.0.0-alpha.12/nodtool-linux-aarch64
SHA=${SHA:-33e801c0e4aee7e714ad84e89521f50e2f79005571b9d4779b695e44ea21ff99}
gagal() { echo "GAGAL: $*"; exit 1; }

[ -r "$DISC" ] || gagal "file tidak ada, atau izin penyimpanan belum diberikan (termux-setup-storage): $DISC"
for p in curl zip; do command -v $p >/dev/null || pkg install -y $p; done
if ! echo "$SHA  $NOD" | sha256sum -c --status 2>/dev/null; then
  curl -fL -o "$NOD" "$URL"
  echo "$SHA  $NOD" | sha256sum -c --status || gagal "nodtool rusak saat diunduh, jalankan lagi"
fi
chmod +x "$NOD"

if [ -f "$GAME/.lengkap" ]; then
  echo "sudah pernah diekstrak, dilewati (hapus $GAME untuk mengulang)"
else
  [ ! -e "$GAME" ] || gagal "sisa ekstrak yang belum selesai ada di $GAME. Hapus folder itu, lalu jalankan lagi"
  mkdir -p "$GAME"
  echo "sisa penyimpanan $(df -Pk "$GAME" | awk 'NR==2 {print int($4 / 1024)}') MB; hasil ekstrak bisa sampai sekitar 4500 MB"
  "$NOD" extract "$DISC" "$GAME"
  [ -s "$GAME/sys/main.dol" ] && [ -s "$GAME/sys/fst.bin" ] || gagal "sys/main.dol atau sys/fst.bin tidak ada"
  touch "$GAME/.lengkap"
fi
id=$(head -c 6 "$GAME/sys/boot.bin")
[ "$id" = "$IDGAME" ] || echo "PERINGATAN: pengenal disc $id, seharusnya $IDGAME"

K=$(mktemp -d); trap 'rm -rf "$K"' EXIT
cp -r "$GAME/sys" "$K/"
cd "$GAME"
salin() { while IFS= read -r f; do mkdir -p "$K/$(dirname "$f")"; cp "$f" "$K/$f"; done; }
echo "menyusun daftar file..."
# ukuran, 16 byte pertama, nama
find files -type f | sort | while IFS= read -r f; do
  printf '%s %s %s\n' "$(stat -c %s "$f")" "$(head -c 16 "$f" | od -An -v -tx1 | tr -d ' \n')" "$f"
done > "$K/daftar_file.txt"
# kode tambahan dan peta simbol
find files -type f \( -iname '*.dol' -o -iname '*.rel' -o -iname '*.rso' -o -iname '*.elf' -o -iname '*.sel' \
  -o -iname '*.map' -o -iname '*.sym' -o -iname '*.str' \) -size -20480k | salin
# modul REL yang namanya lain: next = prev = 0, jumlah bagian 1-63
grep -E '^[0-9]+ 0000[0-9a-f]{4}0{16}000000[0-3][0-9a-f] ' "$K/daftar_file.txt" | grep -vE '^[0-9]+ 00000000' |
  awk '$1 < 8388608 && $1 > 256' | cut -d' ' -f3- | salin || true
( cd "$K" && zip -qr "$K.zip" . ) && mv -f "$K.zip" "$ZIP"
echo
echo "SELESAI: $id, $(wc -l < "$K/daftar_file.txt") file, REL $(find "$K/files" -iname '*.rel' 2>/dev/null | wc -l)"
ls -lh "$ZIP"
