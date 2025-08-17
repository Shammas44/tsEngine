#include "CandleController.h"
#include "OrderManager.h"
#include "RiskManager.h"
#include "StrategyManager.h"
#include <logger/logger.h>
#include <stdio.h>
#include <unistd.h>

extern StrategyManager *strategy;
extern STRAT_Metadata *metadata;
extern RiskManager *risk;
extern OrderManager *order;

void handle_candle(int fd[2], SFIX_KeyValue pairs[256]) {
  /*#region*/
  (void)(fd);
  SFIX_Candle candle = SFIX_candle_constructor(pairs);
  STRAT_Signal signals[MAX_ORDERS];
  int signalCount = 0;
  strategy->run(strategy, &candle, signals, &signalCount);

  if (signalCount > MAX_ORDERS) {
    char msg[64] = {0};
    sprintf(msg, "Strategy send %d signals but limit is %d.", signalCount, MAX_ORDERS );
    LOG_WARNING(msg);
    signalCount = MAX_ORDERS;
  }

  // * 3 because each order can add also a takeProfit and a stopLoss
  ProcessedSignal processed[MAX_ORDERS * 3] = {0};
  risk->process(risk, processed, signals, signalCount);
  order->process(order, fd[0], processed, signalCount);
  /*#endregion*/
}
