#include "olcum.h"
#include "ortak.h"
#include "kilit.h"
#include "common/tampon.h"
#include <pthread.h>
#include <errno.h>
#include <time.h>
#include <stdio.h>
#include "ayar.h"

static Tampon tampon[2];
static pthread_mutex_t kilit = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t degisim;
static struct timespec son;
static long long eklenen[2], alinan[2];

static struct timespec simdi(void)
{
    struct timespec s;
    if (clock_gettime(CLOCK_MONOTONIC, &s) != 0) kontrol(errno);
    return s;
}

static int once(struct timespec a, struct timespec b)
{
    if (a.tv_sec == b.tv_sec)
        return a.tv_nsec < b.tv_nsec;
    return a.tv_sec < b.tv_sec;
}

// Zaman aralığını milisaniyeden saniye ve nanosaniyeye çevir.
// Uzun aralıklar programın bitiş zamanını geçemez.
static void bekle(int ms)
{
    struct timespec s = simdi();
    s.tv_sec += ms / 1000;
    s.tv_nsec += (ms % 1000) * 1000000L;
    if (s.tv_nsec >= 1000000000L) {
        s.tv_sec++;
        s.tv_nsec -= 1000000000L;
    }
    if (once(son, s)) s = son;
    int hata;
    do { hata = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &s, NULL); }
    while (hata == EINTR);
    kontrol(hata);
}

// Aktarımda iki koşul da sağlanmadan öğeyi çıkarma.
static int hazir(int giris, int cikis)
{
    if (giris >= 0 && tampon[giris].sayac == 0) return 0;
    if (cikis >= 0 && cikis != giris && tampon[cikis].sayac == tampon[cikis].kapasite)
        return 0;
    return 1;
}

// Üretici sadece yazar, tüketici okur, aktarım yapan görev ikisini de yapar.
static void veriIsle(Gorev *g, int veri)
{
    int giris = g->giris;
    int cikis = g->cikis;
    if (giris >= 0) {
        cikar(&tampon[giris], &veri);
        alinan[giris]++;
        printf("C%d %c aldı %d | Sayaç = %d\n", g->id,'A'+giris, veri, tampon[giris].sayac);
    }
    if (cikis >= 0) {
        ekle(&tampon[cikis], veri);
        eklenen[cikis]++;
        printf("%c%d %c ekledi %d | Sayaç = %d\n", g->tur, g->id,'A'+cikis, veri, tampon[cikis].sayac);
    }
}

int islem(Gorev *g, int veri)
{
    bekle(g->ms);
    istekBasla(g->sira);
    while (once(simdi(), son)) {
        // Kaynak beklerken ortak koşul kilidini tutma.
        if (!al(g)) continue;
        kontrol(pthread_mutex_lock(&kilit));
        if (!once(simdi(), son)) {
            birak(g);
            kontrol(pthread_mutex_unlock(&kilit));
            return 0;
        }
        if (hazir(g->giris, g->cikis)) {
            tamamla(g->sira);
            veriIsle(g, veri);
            birak(g);
            // Tek koşulda farklı görevler beklediği için hepsi yeniden kontrol eder.
            kontrol(pthread_cond_broadcast(&degisim));
            kontrol(pthread_mutex_unlock(&kilit));
            return 1;
        }
        // Koşul beklerken A veya B kilidi tutulmaz.
        birak(g);
        int hata = kosulBekle(g->sira, &degisim, &kilit, &son);
        kontrol(pthread_mutex_unlock(&kilit));
        if (hata == ETIMEDOUT) break;
        kontrol(hata);
    }
    return 0;
}

int main(int argc, char **argv)
{
    Ayar a;
    int deney;
    if (!ayarlariOku(argc, argv, &a, &deney)) return 1;
    int p = 0;
    for (int i = 0; i < a.adet; i++) {
        if (a.gorev[i].tur == 'P') p++;
    }
    printf("%d üretici, %d tüketici, %d saniye\n", p, a.adet-p, a.saniye);
    for (int k = 0; k < 2; k++)
        if (a.kapasite[k] && !tamponOlustur(&tampon[k], a.kapasite[k])) {
            fprintf(stderr,"Tampon oluşturulamadı.\n");
            return 1;
        }

    // Koşul ve süre hesabı aynı saati kullanır.
    pthread_condattr_t ozellik;
    kontrol(pthread_condattr_init(&ozellik));
    kontrol(pthread_condattr_setclock(&ozellik, CLOCK_MONOTONIC));
    kontrol(pthread_cond_init(&degisim, &ozellik));
    kontrol(pthread_condattr_destroy(&ozellik));
    pthread_t isler[SINIR];
    olcumBasla(&a);
    son = simdi();
    son.tv_sec += a.saniye;
    if (!baslat(&a, deney, son)) return 1;
    for (int i = 0; i < a.adet; i++) {
        Gorev *g = &a.gorev[i];
        if (g->tur == 'P')
            kontrol(pthread_create(&isler[i], NULL, uretici, g));
        else
            kontrol(pthread_create(&isler[i], NULL, tuketici, g));
    }
    for (int i = 0; i < a.adet; i++) kontrol(pthread_join(isler[i], NULL));
    for (int k = 0; k < 2; k++) {
        if (a.kapasite[k] == 0) continue;
        printf("%c | Eklenen = %lld | Alınan = %lld | Kalan = %d\n",
               'A'+k, eklenen[k], alinan[k], tampon[k].sayac);
        tamponSil(&tampon[k]);
    }
    kapat();
    kontrol(pthread_cond_destroy(&degisim));
    kontrol(pthread_mutex_destroy(&kilit));
    return 0;
}
