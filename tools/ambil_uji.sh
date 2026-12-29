#!/usr/bin/env bash
# Tahap 3, dijalankan di Termux sesudah ambil_bahan.sh. Mengemas data game secukupnya untuk simulasi:
# layar judul, menu, dan ruangan pertama (r100, r101).
#   bash ambil_uji.sh
# Hasil: Download/RE4-uji1.zip
set -euo pipefail
SD=${SD:-/storage/emulated/0}
F=$SD/Resident-Switch/game/files
ZIP=$SD/Download/RE4-uji1.zip
[ -d "$F" ] || { echo "GAGAL: $F tidak ada, jalankan ambil_bahan.sh dulu"; exit 1; }
command -v zip >/dev/null || pkg install -y zip
cd "$F"
POLA='^\./(dummy\.dat|opening\.bnr|debug/|Etc/|op/|Font/|Wii/|SS/cmn/|SS/eng/|Bgm/.*\.(hed|dat)$|movie/dmy\.sfd$|St1/r10[01]|Evd/r10[01]|Em/(pl0[0-5]|wep0[0-3]|em1[0-3]|em15|em2[1-6])\.)'
D=$(mktemp); trap 'rm -f "$D"' EXIT
find . -type f | grep -E "$POLA" | sort > "$D"
[ -s "$D" ] || { echo "GAGAL: tidak ada berkas yang cocok di $F"; exit 1; }
[ ! -e "$ZIP" ] || mv -f "$ZIP" "$ZIP.lama"
echo "mengemas $(wc -l < "$D") file..."
zip -q "$ZIP" -@ < "$D"
echo; echo "SELESAI. Kirim file ini ke chat:"; ls -lh "$ZIP"
