#ifndef AYAR_H
#define AYAR_H
#define SINIR 256
// Tamponlar için A = 0, B = 1, bağlantı yok = -1.
typedef struct {
    int sira;  // Görev dizisindeki yer. P1 ve C1 için farklıdır.
    char tur;
    int id, giris, cikis, ms;
} Gorev;
typedef struct {
    int kapasite[2], saniye, adet;
    Gorev gorev[SINIR];
} Ayar;
int ayarlariOku(int argc, char **argv, Ayar *a, int *deney);
#endif
