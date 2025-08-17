#include "OrderManager.h"
#include "CandleController.h"
#include <sfix/sfix.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define T OrderManager

typedef struct {
  STRAT_Metadata *metadata;
  SFIX_OrderFactory factory;
} Private;

typedef bool (*Filter)(const ProcessedSignal *);

static int __process(T *self, int client_fd, ProcessedSignal src[],
                     size_t srcLength);
static void __destructor(T *self);
static bool __is_approved(const ProcessedSignal *p);
static size_t filter(const ProcessedSignal *src, size_t src_size,
                     ProcessedSignal *dest, size_t dest_capacity,
                     Filter predicate);

T *orderManager_constructor(STRAT_Metadata *metadata) {
  /*#region*/
  T *self = malloc(sizeof(T));
  Private *private = malloc(sizeof(Private));
  private->metadata = metadata;
  private->factory = SFIX_orderFactory_constructor("BTC");
  self->__private = private;
  self->destructor = __destructor;
  self->process = __process;
  return self;
  /*#endregion*/
}

static int __process(T *self, int client_fd, ProcessedSignal src[],
                     size_t srcLength) {
  /*#region*/
  (void)(self);
  Private *private = self->__private;
  SFIX_OrderFactory factory = private->factory;
  size_t responseLength;

  ProcessedSignal dest[MAX_ORDERS];

  size_t approvedCount =
      filter(src, srcLength, dest, MAX_ORDERS, __is_approved);
  int msgLengthEstimation =
      SFIX_estimateMessageSize(SFIX_ORDER_PROPERTY_LEN * approvedCount) * 3;
  char msg[msgLengthEstimation];
  memset(msg, 0x00, msgLengthEstimation);
  int size = 0;
  for (size_t i = 0; i < approvedCount; i++) {
    SFIX_Order order = {0};
    factory.init(&factory, &order)
        ->setType(&factory, SFIX_ORDER_TYPE_MARKET)
        ->setStatus(&factory, SFIX_ORDER_STATUS_PENDING)
        ->setSide(&factory, src[i].side)
        ->setCandleDate(&factory, src[i].candleDate)
        ->setCandleTime(&factory, src[i].candleTime)
        ->setSize(&factory, src[i].size)
        ->setPrice(&factory, src[i].price)
        ->setSymbol(&factory, src[i].symbol)
        ->build(&factory);
    size += order.toSfix(&order, &msg[i * size]);

    if (src[i].takeProfit > 0) {
      order.type = SFIX_ORDER_TYPE_LIMIT;
      order.side = SFIX_ORDER_SIDE_SELL;
      order.price = src[i].takeProfit;
      size += order.toSfix(&order, &msg[i * size]);
    }

    if (src[i].stopLoss > 0) {
      order.type = SFIX_ORDER_TYPE_STOP_LIMIT;
      order.side = SFIX_ORDER_SIDE_SELL;
      order.price = src[i].stopLoss;
      size += order.toSfix(&order, &msg[i * size]);
    }
  }

  if (approvedCount > 0) {
    puts(msg);
    write(client_fd, msg, size);
    return 0;
  }

  char response[83] = {0};
  SFIX_acknowledge(response);
  responseLength = strlen(response);
  write(client_fd, response, responseLength);
  return 0;
  /*#endregion*/
}

static void __destructor(T *self) {
  /*#region*/
  free(self->__private);
  free(self);
  /*#endregion*/
}

static size_t filter(const ProcessedSignal *src, size_t src_len,
                     ProcessedSignal *dest, size_t dest_capacity,
                     Filter predicate) {
  /*#region*/
  size_t filtered_count = 0;

  for (size_t i = 0; i < src_len; ++i) {
    if (predicate(
            &src[i])) { // Check if the current item satisfies the condition
      if (filtered_count < dest_capacity) {
        dest[filtered_count] = src[i]; // Copy the entire struct
        filtered_count++;
      } else {
        fprintf(stderr, "Warning: Destination array capacity reached. Not all "
                        "matching elements copied.\n");
        break;
      }
    }
  }
  return filtered_count;
  /*#endregion*/
}

static bool __is_approved(const ProcessedSignal *p) {
  /*#region*/
  return p->status == STRAT_SIGNAL_STATUS_APPROVED;
  /*#endregion*/
}
