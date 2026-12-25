#include "ortak.h"
void *tuketici(void *arg)
{
    Gorev *g = arg;
    // Veri giriş tamponundan okunur. Çıkış varsa aynı değer aktarılır.
    while (1) {
        if (!islem(g, 0)) break;
    }
    return NULL;
}
