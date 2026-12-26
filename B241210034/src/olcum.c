#include "olcum.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    long long adet, bas, bekleme, bloke, blokSayisi;
} Olcum;

static Olcum kayit[SINIR];
static Ayar *ayar;
static long long cpuBas, duvarBas;

static long long ns(clockid_t saat)
{
    struct timespec t;
    if (clock_gettime(saat, &t)) { perror("clock_gettime"); exit(1); }
    return t.tv_sec * 1000000000LL + t.tv_nsec;
}

void olcumBasla(Ayar *a)
{
    ayar = a;
    cpuBas = ns(CLOCK_PROCESS_CPUTIME_ID);
    duvarBas = ns(CLOCK_MONOTONIC);
}

// Planlı uyku bittiğinde başla. Yeniden denemeler aynı isteğe aittir.
void istekBasla(int i)
{
    kayit[i].bas = ns(CLOCK_MONOTONIC);
}

// Gerekli kilitler ve tampon koşulları hazır olduğunda çağrılır.
void tamamla(int i)
{
    kayit[i].bekleme += ns(CLOCK_MONOTONIC) - kayit[i].bas;
    kayit[i].adet++;
}

// Süre sonunda yarım kalan beklemeler de bloke süresine girer.
int kosulBekle(int i, pthread_cond_t *k, pthread_mutex_t *m, const struct timespec *son)
{
    long long bas = ns(CLOCK_MONOTONIC);
    int h = pthread_cond_timedwait(k, m, son);
    kayit[i].bloke += ns(CLOCK_MONOTONIC) - bas;
    kayit[i].blokSayisi++;
    return h;
}

// Hiç işlem yapmayan görevlerde sıfıra bölmeyi önle.
static double ortalama(long long sure, long long adet)
{
    if (adet == 0) return 0;
    return sure / 1000000.0 / adet;
}

void rapor(int kilitlenme, long long cekisme)
{
    double duvar = (ns(CLOCK_MONOTONIC)-duvarBas)/1e9;
    double cpu = (ns(CLOCK_PROCESS_CPUTIME_ID)-cpuBas)/1e9;
    long long toplam = 0, bekleme = 0, bloke = 0, uretim = 0, aktarim = 0, tuketim = 0;
    for (int i = 0; i < ayar->adet; i++) {
        Gorev g = ayar->gorev[i];
        Olcum o = kayit[i];
        if (g.tur == 'P') uretim += o.adet;
        else if (g.cikis >= 0) aktarim += o.adet;
        else tuketim += o.adet;
        toplam += o.adet;
        bekleme += o.bekleme;
        bloke += o.bloke;
        printf("GOREV,%c%d,%lld,%.6f,%.6f,%lld\n", g.tur, g.id, o.adet,
               ortalama(o.bekleme, o.adet), o.bloke/1e6, o.blokSayisi);
    }
    // Aktarımları nihai tüketimden ayır. Bir aktarım tek görev işlemidir.
    double sn = ayar->saniye;
    printf("OZET,%d,%.4f,%lld,%lld,%lld,%.4f,%.4f,%.6f,%.4f,%.3f,%d,%.3f,%lld\n",
           ayar->saniye, duvar, uretim, aktarim, tuketim, tuketim/sn, toplam/sn,
           ortalama(bekleme, toplam), bloke/1e6, 100*cpu/duvar,
           kilitlenme, 60*kilitlenme/sn, cekisme);
}
