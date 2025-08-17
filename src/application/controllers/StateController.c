#include "StateController.h"
#include "StrategyManager.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

extern StrategyManager *strategy;
extern STRAT_Metadata *metadata;

void handle_state(int fd[2], SFIX_KeyValue pairs[256]) {
  /*#region*/
  (void)pairs;
  char message[984] = {0};
  metadata->to_fix(metadata, message);
  int response_len = strlen(message);
  write(fd[0], message, response_len);
  /*#endregion*/
}
