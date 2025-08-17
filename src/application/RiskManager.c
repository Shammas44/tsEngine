#include "RiskManager.h"
#include <logger/logger.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define T RiskManager

typedef struct {
  STRAT_Metadata *metadata;
} Private;

typedef bool (*OrderCheckFn)(T *self, ProcessedSignal *signal);

static int __process(T *self, ProcessedSignal dest[], STRAT_Signal src[],
                     size_t srcLength);
static void __destructor(T *self);

static bool __check_order_side(T *self, ProcessedSignal *signal);
static bool __check_available_funds(T *self, ProcessedSignal *signal);
static bool __check_size_limit(T *self, ProcessedSignal *signal);
static bool __check_market_position(T *self, ProcessedSignal *signal);

OrderCheckFn checks[] = {
    __check_order_side,
    __check_market_position,
    __check_available_funds,
    __check_size_limit,
};

T *riskManager_constructor(STRAT_Metadata *metadata) {
  /*#region*/
  T *self = malloc(sizeof(T));
  Private *private = malloc(sizeof(Private));
  private->metadata = metadata;
  self->__private = private;
  self->destructor = __destructor;
  self->process = __process;
  return self;
  /*#endregion*/
}

static void __destructor(T *self) {
  /*#region*/
  free(self->__private);
  free(self);
  /*#endregion*/
}

static int __process(T *self, ProcessedSignal dest[], STRAT_Signal src[],
                     size_t srcLength) {
  /*#region*/
  for (size_t i = 0; i < srcLength; i++) {
    memcpy(&dest[i], &src[i], sizeof(STRAT_Signal));
    dest[i].print(&dest[i]);
    bool status = true;
    size_t num_checks = sizeof(checks) / sizeof(checks[0]);

    for (size_t j = 0; j < num_checks; ++j) {
      if (!checks[j](self, &src[i])) {
        status = false;
        break;
      }
    }

    (&dest[i])->status =
        status ? STRAT_SIGNAL_STATUS_APPROVED : STRAT_SIGNAL_STATUS_REJECTED;
  }
  return 0;
  /*#endregion*/
}

static bool __check_available_funds(T *self, ProcessedSignal *signal) {
  /*#region*/
  bool status = false;
  Private *private = self->__private;
  STRAT_Metadata *metadata = private->metadata;
  double order_size = signal->size;
  double available_funds = metadata->get_available_funds(metadata);
  if (order_size < available_funds && order_size > 0) {
    status = true;
  }
  if (!status) {
    LOG_WARNING("Not enough available funds");
  }
  return status;
  /*#endregion*/
}

static bool __check_market_position(T *self, ProcessedSignal *signal) {
  /*#region*/
  bool status = true;
  Private *private = self->__private;
  STRAT_Metadata *metadata = private->metadata;
  double order_size = signal->size;
  SFIX_OrderSide order_side = signal->side;
  double extra = order_side == SFIX_ORDER_SIDE_BUY ? order_size : 0;
  double market_position = metadata->get_market_position(metadata) + extra;

  if (signal->stopLoss > 0 || signal->takeProfit > 0) {
    status = order_size <= market_position;
  } else if (order_side == SFIX_ORDER_SIDE_SELL) {
    status = order_size <= market_position;
  }

  if (!status) {
    LOG_WARNING("Not enough market position for the sell");
  }
  return status;
  /*#endregion*/
}

static bool __check_order_side(T *self, ProcessedSignal *signal) {
  /*#region*/
  (void)(self);
  SFIX_OrderSide side = signal->side;
  bool status = side > 0 && side < $SFIX_ORDER_SIDE_LAST;
  if (!status) {
    LOG_WARNING("Order side is invalid");
  }
  return status;
  /*#endregion*/
}

static bool __check_size_limit(T *self, ProcessedSignal *signal) {
  /*#region*/
  double percentage_limit = 2;
  bool status = true;
  Private *private = self->__private;
  STRAT_Metadata *metadata = private->metadata;
  double available_funds = metadata->get_available_funds(metadata);
  SFIX_OrderSide side = signal->side;
  if (side == SFIX_ORDER_SIDE_BUY) {
    double order_size = signal->size;
    double limit = available_funds * percentage_limit / 100;
    if (order_size >= limit || order_size <= 0) {
      status = false;
    }
  }
  if (!status)
    LOG_WARNING("Order size limit outbound");
  return status;
  /*#endregion*/
}

#undef T
