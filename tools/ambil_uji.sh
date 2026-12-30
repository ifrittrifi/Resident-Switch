#!/usr/bin/env bash
# Tahap 3, dijalankan di Termux sesudah ambil_bahan.sh. Mengemas data game secukupnya untuk simulasi:
#   bash ambil_uji.sh      paket 1: layar judul, menu, ruangan r100 dan r101  -> Download/RE4-uji1.zip
#   bash ambil_uji.sh 3    paket 3: ruangan puzzle r105 r108 r117 r209 r20e r307 dan dua film pendek bersuara -> Download/RE4-uji3.zip
#   bash ambil_uji.sh 4    paket 4: karakter yang belum ada (HUNK, Wesker, Krauser, Ada lain, kostum Leon dan Ashley) -> Download/RE4-uji4.zip
#   bash ambil_uji.sh 5    paket 5: semua senjata -> Download/RE4-uji5.zip
#   bash ambil_uji.sh 6    paket 6: jurus Ada, HUNK, Wesker, dan Krauser (berkas musuh versi mereka) -> Download/RE4-uji6.zip
#   bash ambil_uji.sh semua    paket 3, 4, dan 5 sekaligus
#   bash ambil_uji.sh 2    paket 2: prolog r120, r102, dan jalur batu menggelinding r10a -> Download/RE4-uji2.zip
set -euo pipefail
SD=${SD:-/storage/emulated/0}
F=$SD/Resident-Switch/game/files
PAKET=${1:-1}
if [ "$PAKET" = semua ]; then for p in 3 4 5; do bash "$0" $p; done; exit 0; fi
ZIP=$SD/Download/RE4-uji$PAKET.zip
[ -d "$F" ] || { echo "GAGAL: $F tidak ada, jalankan ambil_bahan.sh dulu"; exit 1; }
command -v zip >/dev/null || pkg install -y zip
cd "$F"
case $PAKET in
1) POLA='^\./(dummy\.dat|opening\.bnr|debug/|Etc/|op/|Font/|Wii/|SS/cmn/|SS/eng/|Bgm/.*\.(hed|dat)$|movie/dmy\.sfd$|St1/r10[01]|Evd/r10[01]|Em/(pl0[0-5]|wep0[0-3]|em1[0-3]|em15|em2[1-6])\.)' ;;
2) POLA='^\./(SS/item/|St1/r(102|103|10a|10b|120)|Evd/r(102|10a|10b|120)|Em/(em14|em16|em17|em18|em20|pl1[0-9])\.)' ;;
3) POLA='^\./(St1/r(105|108|117)|St2/r(209|20e)|St3/r307|movie/(r100s30|r104s20)\.sfd$)' ;;
4) POLA='^\./Em/pl(06|07|08|09|0a|0b|0c|0d|1a|21)\.das$' ;;
5) POLA='^\./Em/wep[0-9]+\.drs$' ;;
6) POLA='^\./Em/em(46|56|66)\.drs$' ;;
*) echo "GAGAL: paket $PAKET tidak dikenal"; exit 1 ;;
esac
D=$(mktemp); trap 'rm -f "$D"' EXIT
find . -type f | grep -E "$POLA" | sort > "$D"
[ -s "$D" ] || { echo "GAGAL: tidak ada berkas yang cocok di $F"; exit 1; }
[ ! -e "$ZIP" ] || mv -f "$ZIP" "$ZIP.lama"
echo "mengemas $(wc -l < "$D") file..."
zip -q "$ZIP" -@ < "$D"
echo; echo "SELESAI. Kirim file ini ke chat:"; ls -lh "$ZIP"
