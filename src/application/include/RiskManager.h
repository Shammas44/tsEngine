#ifndef RISKMANAGER_H
#define RISKMANAGER_H
#include <strat/strat.h>
#define T RiskManager

typedef struct T T;
typedef struct STRAT_Signal ProcessedSignal;

typedef struct T {
  void (*destructor)(T *self);
  int (*process)(T *self, ProcessedSignal dest[], STRAT_Signal src[],
                  size_t srcLength);
  void *__private;
} T;

T *riskManager_constructor(STRAT_Metadata *metadata);

#endif
#undef T
