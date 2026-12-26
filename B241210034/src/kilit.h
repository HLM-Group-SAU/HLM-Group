#ifndef KILIT_H
#define KILIT_H
#include "ayar.h"
#include <time.h>
void kontrol(int hata);
int baslat(Ayar *a, int deney, struct timespec bitis);
int al(Gorev *g);
void birak(Gorev *g);
void kapat(void);
#endif
