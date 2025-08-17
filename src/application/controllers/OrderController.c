#include "OrderController.h"
#include "StrategyManager.h"
#include <sfix/sfix.h>
#include <string.h>
#include <unistd.h>
#include <strat/strat.h>

extern StrategyManager *strategy;
extern STRAT_Metadata *metadata;

void handle_order(int fd[2], SFIX_KeyValue pairs[256]) {
  /*#region*/
  SFIX_Order order = SFIX_order_constructor(pairs);
  metadata->update_market_position(metadata, &order);
  char response[83] = {0};
  SFIX_acknowledge(response);
  int response_len = strlen(response);
  write(fd[0], response, response_len);
  /*#endregion*/
}
