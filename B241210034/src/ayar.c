#include "ayar.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

// Yalnızca pozitif tam sayı kabul ediyoruz.
static int sayi(const char *metin)
{
    if (!isdigit((unsigned char)metin[0])) return 0;
    char *son;
    errno = 0;
    long deger = strtol(metin, &son, 10);
    if (errno || *son != 0 || deger < 1 || deger > INT_MAX) return 0;
    return (int)deger;
}

// P1 ve C1 farklı görevlerdir. Süre önce yazılsa da aynı kayıt kullanılır.
static Gorev *gorevBul(Ayar *ayar, char *ad)
{
    char tur = ad[0];
    if (tur != 'P' && tur != 'C') return NULL;
    int id = sayi(ad + 1);
    if (id == 0) return NULL;

    for (int i = 0; i < ayar->adet; i++) {
        Gorev *g = &ayar->gorev[i];
        if (g->tur == tur && g->id == id) return g;
    }

    if (ayar->adet == SINIR) return NULL;
    Gorev *yeni = &ayar->gorev[ayar->adet];
    yeni->sira = ayar->adet;
    yeni->tur = tur;
    yeni->id = id;
    yeni->giris = -1;
    yeni->cikis = -1;
    ayar->adet++;
    return yeni;
}

// A[5], t:60 ve P1:10 gibi satırlarda aynı değer iki kez yazılamaz.
static int degerYaz(int *alan, char *metin)
{
    if (*alan != 0) return 0;
    *alan = sayi(metin);
    return *alan > 0;
}

static int tamponMu(char c)
{
    return c == 'A' || c == 'B';
}

// Üç olasılık var: P1>A, A>C1 veya A>C1>B.
static int baglanti(char *ad, Ayar *ayar)
{
    int giris = -1;
    int cikis = -1;

    if (tamponMu(ad[0]) && ad[1] == '>') {
        giris = ad[0] - 'A';
        ad += 2;
    }

    char *ok = strchr(ad, '>');
    if (ok != NULL) {
        if (!tamponMu(ok[1]) || ok[2] != 0) return 0;
        cikis = ok[1] - 'A';
        *ok = 0;
    }

    Gorev *g = gorevBul(ayar, ad);
    if (g == NULL || g->giris >= 0 || g->cikis >= 0) return 0;
    if (g->tur == 'P' && (giris >= 0 || cikis < 0)) return 0;
    if (g->tur == 'C' && giris < 0) return 0;
    g->giris = giris;
    g->cikis = cikis;
    return 1;
}

static int satir(char *s, Ayar *ayar)
{
    int son = strlen(s) - 1;
    if (tamponMu(s[0]) && s[1] == '[' && s[son] == ']') {
        s[son] = 0;
        int no = s[0] - 'A';
        return degerYaz(&ayar->kapasite[no], s + 2);
    }

    char *ayrac = strchr(s, ':');
    if (ayrac == NULL) return baglanti(s, ayar);

    *ayrac = 0;
    char *sure = ayrac + 1;
    if (strcmp(s, "t") == 0) return degerYaz(&ayar->saniye, sure);

    Gorev *g = gorevBul(ayar, s);
    if (g == NULL) return 0;
    return degerYaz(&g->ms, sure);
}

int ayarlariOku(int argc, char **argv, Ayar *a, int *deney)
{
    // Dosya adı verilmezse varsayılan ayarları kullan.
    const char *yol = "src/config/ayar.txt";
    if (argc > 1) yol = argv[1];
    *deney = 0;
    if (argc > 2 && strcmp(argv[2], "--deadlock") == 0)
        *deney = 1;

    *a = (Ayar){0};
    FILE *f = fopen(yol,"r");
    if (!f) { perror(yol); return 0; }
    char s[1024];
    int no = 0;
    while (fgets(s, sizeof s, f)) {
        no++;
        if (!strchr(s, '\n') && !feof(f)) {
            fprintf(stderr, "Satır %d çok uzun.\n", no);
            fclose(f);
            return 0;
        }
        char *p = s, *yorum = strstr(s,"//");
        if (yorum) *yorum = 0;
        if (no == 1 && !strncmp(p,"\xef\xbb\xbf", 3)) p += 3;
        // Baştaki ve sondaki boşluklar ile Windows satır sonlarını temizle.
        while (isspace((unsigned char)*p)) p++;
        size_t n = strlen(p);
        while (n && isspace((unsigned char)p[n-1])) p[--n] = 0;
        if (*p && !satir(p, a)) {
            fprintf(stderr, "%s satır %d hatalı veya tekrarlı.\n", yol, no);
            fclose(f);
            return 0;
        }
    }
    if (ferror(f)) {
        perror(yol);
        fclose(f);
        return 0;
    }
    fclose(f);
    if (!a->saniye || a->adet < 3) {
        fprintf(stderr,"Pozitif t ve en az 3 görev gerekli.\n");
        return 0;
    }
    for (int i = 0; i < a->adet; i++) {
        Gorev g = a->gorev[i];
        if (!g.ms || (g.giris < 0 && g.cikis < 0) ||
            (g.giris >= 0 && !a->kapasite[g.giris]) ||
            (g.cikis >= 0 && !a->kapasite[g.cikis])) {
            fprintf(stderr,"%c%d için süre, bağlantı veya tampon eksik.\n", g.tur, g.id);
            return 0;
        }
    }
    return 1;
}
