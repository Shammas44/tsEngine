#ifndef ORDERMANAGER_H
#define ORDERMANAGER_H
#include "RiskManager.h"
#include <strat/strat.h>
#define T OrderManager

typedef struct T T;

typedef struct T {
  void (*destructor)(T *self);
  int (*process)(T *self, int client_fd, ProcessedSignal src[],
                 size_t srcLength);
  void *__private;
} T;

T *orderManager_constructor(STRAT_Metadata *metadata);

#endif
#undef T
