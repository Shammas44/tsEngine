#ifndef STRATEGYMANAGER_H
#define STRATEGYMANAGER_H
#include <strat/strat.h>

#define T StrategyManager

typedef struct T T;

typedef struct T {
  void (*destructor)(T *self);
  int (*set_strategy)(T *self, char name[64]);
  void (*run)(T *self, SFIX_Candle *candle, STRAT_Signal *out, int *out_count);
  void (*reset)(T *self);
  void *__private;
} T;

T *strategyManager_constructor(STRAT_Metadata *metadata);

#undef T
#endif
