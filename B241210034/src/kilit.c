#include "olcum.h"
#include "kilit.h"
#include <pthread.h>
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

// İş parçacığı hatalarını tek yerde kontrol et.
void kontrol(int hata)
{
    if (hata) { fprintf(stderr,"%s\n", strerror(hata)); exit(1); }
}

// Her tamponun gerçek mutex'i ayrı. Yönetim kilidi sahip ve istek
// tablolarını korur. Bekleme sırasında yönetim kilidi serbest kalır.
static pthread_mutex_t kaynak[2] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};
static pthread_mutex_t yonetim = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t haber;
static struct timespec son;
static Ayar *ayar;
static int sahip[2] = {-1, -1}, istek[SINIR], ozel[SINIR];
static int bulusma, sayac;
static long long cekisme;

static void ad(int i)
{
    Gorev g = ayar->gorev[i];
    printf("%c%d", g.tur, g.id);
}

int baslat(Ayar *a, int deney, struct timespec bitis)
{
    ayar = a;
    son = bitis;
    for (int i = 0; i < a->adet; i++) {
        istek[i] = -1;
        Gorev g = a->gorev[i];
        int ilk = g.id == 1 && g.giris == 0 && g.cikis == 1;
        int ikinci = g.id == 2 && g.giris == 1 && g.cikis == 0;
        if (deney && g.tur == 'C' && (ilk || ikinci)) {
            ozel[i] = 1;
            bulusma++;
        }
    }
    if (deney && bulusma != 2) {
        fprintf(stderr,"Deney için A>C1>B ve B>C2>A gerekli.\n");
        return 0;
    }
    pthread_condattr_t attr;
    kontrol(pthread_condattr_init(&attr));
    kontrol(pthread_condattr_setclock(&attr, CLOCK_MONOTONIC));
    kontrol(pthread_cond_init(&haber, &attr));
    kontrol(pthread_condattr_destroy(&attr));
    return 1;
}

// Wait-for Graph: i'nin istediği kaynağın sahibine bir ok gider.
// Her görev aynı anda en fazla bir kaynak için bekler.
static int sonraki(int i)
{
    if (istek[i] < 0) return -1;
    return sahip[istek[i]];
}

static int dongu(int bas)
{
    int i = bas;
    for (int n = 0;n < ayar->adet;n++) {
        i = sonraki(i);
        if (i < 0) return 0;
        if (i == bas) return 1;
    }
    return 0;
}

static int bekle(int i)
{
    int h = kosulBekle(i, &haber, &yonetim, &son);
    if (h == ETIMEDOUT) return 0;
    kontrol(h);
    return 1;
}

static int iste(int i, int k)
{
    if (sahip[k] >= 0) {
        cekisme++;
        istek[i] = k;
        flockfile(stdout);
        ad(i); printf(" bekliyor %c, sahibi ",'A'+k); ad(sahip[k]); puts("");
        funlockfile(stdout);
    }
    while (sahip[k] >= 0) {
        if (dongu(i)) {
            sayac++;
            flockfile(stdout);
            printf("DEADLOCK #%d | ", sayac);
            int j = i;
            do {
                ad(j); printf(" --%c--> ",'A'+istek[j]);
                j = sonraki(j);
            } while (j != i);
            ad(i); printf(" | Geri çekilen: "); ad(i); puts("");
            funlockfile(stdout);
            return 0;
        }
        if (!bekle(i)) return 0;
    }
    istek[i] = -1;
    kontrol(pthread_mutex_lock(&kaynak[k]));
    sahip[k] = i;
    printf("%c%d %c kilidini aldı\n", ayar->gorev[i].tur, ayar->gorev[i].id,'A'+k);
    return 1;
}

// Yalnızca çağıran iş parçacığının kendi kilitlerini bırakır.
static void sal(int i)
{
    istek[i] = -1;
    for (int k = 0; k < 2; k++) if (sahip[k] == i) {
        kontrol(pthread_mutex_unlock(&kaynak[k]));
        sahip[k] = -1;
        printf("%c%d %c kilidini bıraktı\n", ayar->gorev[i].tur, ayar->gorev[i].id,'A'+k);
    }
    kontrol(pthread_cond_broadcast(&haber));
}

// Normal sırada önce A alınır. Deneyde C2 ilk kez B ile başlar.
static int kilitleriAl(Gorev *g)
{
    int i = g->sira;
    int ilk = g->giris;
    int ikinci = g->cikis;

    if (ilk < 0) ilk = ikinci;
    if (!ozel[i] && ikinci >= 0 && ilk > ikinci) {
        ilk = 0;
        ikinci = 1;
    }
    if (!iste(i, ilk)) return 0;

    // İki görev de ilk kilidini alana kadar ikinciyi istemez.
    if (ozel[i]) {
        ozel[i] = 0;
        bulusma--;
        kontrol(pthread_cond_broadcast(&haber));
        while (bulusma > 0) {
            if (!bekle(i)) return 0;
        }
    }

    if (ikinci < 0 || ikinci == ilk) return 1;
    return iste(i, ikinci);
}

int al(Gorev *g)
{
    int i = g->sira;
    kontrol(pthread_mutex_lock(&yonetim));
    int basarili = kilitleriAl(g);
    if (!basarili) {
        // Tekrar denemeden önce diğer göreve ilerleme fırsatı ver.
        int diger = sonraki(i);
        sal(i);
        while (diger >= 0 && istek[diger] >= 0) {
            if (!bekle(i)) break;
        }
    }
    kontrol(pthread_mutex_unlock(&yonetim));
    return basarili;
}

void birak(Gorev *g)
{
    kontrol(pthread_mutex_lock(&yonetim));
    sal(g->sira);
    kontrol(pthread_mutex_unlock(&yonetim));
}

void kapat(void)
{
    rapor(sayac, cekisme);
    printf("Kilitlenme = %d | Kilit çekişmesi = %lld\n", sayac, cekisme);
    kontrol(pthread_cond_destroy(&haber));
    kontrol(pthread_mutex_destroy(&yonetim));
    for (int k = 0; k < 2; k++) kontrol(pthread_mutex_destroy(&kaynak[k]));
}
