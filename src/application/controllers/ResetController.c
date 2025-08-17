#include "ResetController.h"
#include "StrategyManager.h"
#include <string.h>
#include <unistd.h>

extern StrategyManager *strategy;
extern STRAT_Metadata *metadata;

void handle_reset(int fd[2], SFIX_KeyValue pairs[256]) {
  /*#region*/
  (void)pairs;
  metadata->reset(metadata);
  strategy->reset(strategy);
  char response[83] = {0};
  SFIX_acknowledge(response);
  int response_len = strlen(response);
  write(fd[0], response, response_len);
  /*#endregion*/
}
