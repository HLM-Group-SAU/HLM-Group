#ifndef TAMPON_H
#define TAMPON_H

typedef struct {
    int *veri;
    int kapasite;
    int giris;  // Sonraki yazma konumu
    int cikis;  // Sonraki okuma konumu
    int sayac;  // Tampondaki eleman sayısı
} Tampon;

int tamponOlustur(Tampon *t, int kapasite);
int ekle(Tampon *t, int deger);
int cikar(Tampon *t, int *deger);
void tamponSil(Tampon *t);

#endif
