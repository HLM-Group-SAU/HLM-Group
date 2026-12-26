#!/bin/bash
set -eu
mkdir -p logs
klasor=$(mktemp -d "logs/deney_XXXXXX")
echo "Sonuç klasörü: $klasor"
echo 'deney,sure_sn,gercek_sn,uretim,aktarma,nihai_tuketim,verim_oge_sn,islem_sn,ort_bekleme_ms,toplam_bloke_ms,cpu_yuzde,kilitlenme,kilitlenme_dk,cekisme' > "$klasor/ozet.csv"
echo 'deney,gorev,islem,ort_bekleme_ms,bloke_ms,bekleme_cagrisi' > "$klasor/gorev.csv"
for i in 1 2 3 4 5; do
    ayar="src/config/deney$i.txt"
    if [ "$1" = kisa ]; then
        sed 's/^t:60$/t:3/' "$ayar" > "$klasor/deney$i.txt"
    else
        cp "$ayar" "$klasor/"
    fi
    ek=""
    if [ "$i" = 3 ]; then ek="--deadlock"; fi
    echo "Deney $i başladı"
    log="$klasor/deney$i.log"
    ./proje "$klasor/deney$i.txt" $ek > "$log"
    grep '^OZET,' "$log" | sed "s/^OZET,/$i,/" >> "$klasor/ozet.csv"
    grep '^GOREV,' "$log" | sed "s/^GOREV,/$i,/" >> "$klasor/gorev.csv"
    awk -F, -v i="$i" '/^OZET,/{printf "Deney %d | %.2f öğe/sn | %.3f ms bekleme | %d kilitlenme\n", i,$7,$9,$12; ok=1} END{if(!ok)exit 1}' "$log"
done
echo "Sonuçlar: $klasor/ozet.csv ve $klasor/gorev.csv"
# Doğrulamayı ölçümler bittikten sonra yap.
for i in 1 2 3 4 5; do
    beklenen=0
    if [ "$i" = 3 ]; then beklenen=1; fi
    echo "Deney $i"
    awk -v beklenen="$beklenen" -f src/kontrol.awk "$klasor/deney$i.txt" "$klasor/deney$i.log"
done
