#ifndef OLCUM_H
#define OLCUM_H
#include "ayar.h"
#include <pthread.h>
#include <time.h>

// İş parçacığı yalnız kendi ölçümünü günceller. Ana program join sonrası okur.
void olcumBasla(Ayar *a);
void istekBasla(int i);
void tamamla(int i);
int kosulBekle(int i, pthread_cond_t *k, pthread_mutex_t *m, const struct timespec *son);
void rapor(int kilitlenme, long long cekisme);
#endif
