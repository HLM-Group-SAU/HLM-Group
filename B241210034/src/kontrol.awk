# İlk dosya deney ayarı, ikinci dosya olay günlüğüdür.
function hata(m) {print "Hata: " m " (satır " FNR ")" > "/dev/stderr"; sorun=1; exit 1}
NR==FNR {
    if ($0 ~ /^[AB]\[/) kapasite[substr($0,1,1)] = substr($0,3)+0
    if ($0 ~ /^t:/) sure=substr($0,3)+0
    if ($0 ~ /^[PC][0-9]+:/) {split($0,v,":"); gorev[v[1]]=1}
    if ($0 ~ /^[AB]>C[0-9]+>[AB]/) {split($0,v,">"); kopru[v[2]]=1}
    next
}
$3=="kilidini" {
    if ($4=="aldı") {
        if (sahip[$2]!="") hata("Kilit zaten kullanımda")
        sahip[$2]=$1
    } else if ($4=="bıraktı") {
        if (sahip[$2]!=$1) hata("Kilit sahibi farklı")
        sahip[$2]=""
    }
}
$3=="ekledi" || $3=="aldı" {
    k=$2
    if (sahip[k]!=$1) hata("Tampon kilidi eksik")
    if ($3=="ekledi") {
        kuyruk[k,++giren[k]]=$4
        if ($1 ~ /^P/) u++
        else {
            if (!kopru[$1] || ara[$1]!=$4) hata("Aktarım uyuşmazlığı")
            delete ara[$1]
            a++
        }
    } else {
        cikan[k]++
        if (cikan[k]>giren[k] || kuyruk[k,cikan[k]]!=$4) hata("FIFO sırası bozuk")
        delete kuyruk[k,cikan[k]]
        if (kopru[$1]) ara[$1]=$4
        else t++
    }
    kalan=giren[k]-cikan[k]
    if (kalan<0 || kalan>kapasite[k] || kalan!=$NF) hata("Sayaç veya kapasite")
    if ($3=="aldı" || $1 ~ /^P/) islem[$1]++
}
/^DEADLOCK #/ {d++}
/^[AB] \|/ {
    if ($5!=giren[$1]+0 || $9!=cikan[$1]+0 || $13!=giren[$1]-cikan[$1]) hata("Tampon özeti")
    ozet[$1]=1
    toplam+=$13
}
/^GOREV,/ {
    split($0,v,",")
    if (!gorev[v[2]] || v[3]!=islem[v[2]]+0) hata("Görev sayacı")
    delete gorev[v[2]]
}
/^OZET,/ {
    split($0,v,",")
    if (v[2]!=sure || v[4]!=u+0 || v[5]!=a+0 || v[6]!=t+0 || v[12]!=d+0 || d+0!=beklenen) hata("Deney özeti")
    bitti=1
}
END {
    if (sorun) exit 1
    if (!bitti || u-t!=toplam) hata("Öğe dengesi veya eksik günlük")
    for (k in kapasite) if (!ozet[k] || sahip[k]!="") hata("Eksik özet veya bırakılmayan kilit")
    for (k in gorev) hata("Eksik görev")
    for (k in ara) hata("Yarım aktarım")
    print "Kontrol geçti | Üretim " u+0 " | Nihai tüketim " t+0 " | Kalan " toplam
}
