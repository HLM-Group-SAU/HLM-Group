#include <stdlib.h>
#include "tampon.h"

static void sifirla(Tampon *t)
{
    t->veri = NULL;
    t->kapasite = 0;
    t->giris = 0;
    t->cikis = 0;
    t->sayac = 0;
}

int tamponOlustur(Tampon *t, int kapasite)
{
    if (kapasite <= 0) return 0;

    // İndisler ve sayaç başlangıçta sıfırdır.
    sifirla(t);
    t->veri = calloc(kapasite, sizeof(int));
    if (t->veri == NULL) return 0;

    t->kapasite = kapasite;
    return 1;
}

int ekle(Tampon *t, int deger)
{
    if (t->sayac == t->kapasite) return 0;

    t->veri[t->giris] = deger;
    // Son hücreden sonra dizinin başına dön.
    t->giris = (t->giris + 1) % t->kapasite;
    t->sayac++;
    return 1;
}

int cikar(Tampon *t, int *deger)
{
    if (t->sayac == 0) return 0;

    // En eski değeri çağıran fonksiyona aktar.
    *deger = t->veri[t->cikis];
    t->cikis = (t->cikis + 1) % t->kapasite;
    t->sayac--;
    return 1;
}

void tamponSil(Tampon *t)
{
    free(t->veri);
    sifirla(t);
}
