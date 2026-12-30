#!/usr/bin/env bash
# Tahap 3, dijalankan di Termux sesudah ambil_bahan.sh. Mengemas data game secukupnya untuk simulasi:
#   bash ambil_uji.sh      paket 1: layar judul, menu, ruangan r100 dan r101  -> Download/RE4-uji1.zip
#   bash ambil_uji.sh 2    paket 2: prolog r120, r102, dan jalur batu menggelinding r10a -> Download/RE4-uji2.zip
set -euo pipefail
SD=${SD:-/storage/emulated/0}
F=$SD/Resident-Switch/game/files
PAKET=${1:-1}
ZIP=$SD/Download/RE4-uji$PAKET.zip
[ -d "$F" ] || { echo "GAGAL: $F tidak ada, jalankan ambil_bahan.sh dulu"; exit 1; }
command -v zip >/dev/null || pkg install -y zip
cd "$F"
case $PAKET in
1) POLA='^\./(dummy\.dat|opening\.bnr|debug/|Etc/|op/|Font/|Wii/|SS/cmn/|SS/eng/|Bgm/.*\.(hed|dat)$|movie/dmy\.sfd$|St1/r10[01]|Evd/r10[01]|Em/(pl0[0-5]|wep0[0-3]|em1[0-3]|em15|em2[1-6])\.)' ;;
2) POLA='^\./(SS/item/|St1/r(102|103|10a|10b|120)|Evd/r(102|10a|10b|120)|Em/(em14|em16|em17|em18|em20|pl1[0-9])\.)' ;;
*) echo "GAGAL: paket $PAKET tidak dikenal"; exit 1 ;;
esac
D=$(mktemp); trap 'rm -f "$D"' EXIT
find . -type f | grep -E "$POLA" | sort > "$D"
[ -s "$D" ] || { echo "GAGAL: tidak ada berkas yang cocok di $F"; exit 1; }
[ ! -e "$ZIP" ] || mv -f "$ZIP" "$ZIP.lama"
echo "mengemas $(wc -l < "$D") file..."
zip -q "$ZIP" -@ < "$D"
echo; echo "SELESAI. Kirim file ini ke chat:"; ls -lh "$ZIP"
