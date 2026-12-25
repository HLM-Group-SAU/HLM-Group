#include "ortak.h"
void *uretici(void *arg)
{
    Gorev *g = arg;
    // Her üretici kendi sıra numarasını üretir.
    int sira = 1;
    while (islem(g, sira)) {
        if (sira == 1000000000) sira = 1;
        else sira++;
    }
    return NULL;
}
