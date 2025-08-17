#include "ChangeStrategyController.h"
#include "StrategyManager.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

extern StrategyManager *strategy;
extern STRAT_Metadata *metadata;

void handle_change_strategy(int fd[2], SFIX_KeyValue pairs[256]) {
  /*#region*/
  (void)pairs;
  char *strat = pairs[SFIX_Tag_Strategy].value;
  int error = strategy->set_strategy(strategy, strat);
  if (error) {
    printf("error: %d\n", error);
    char response[SFIX_MSG_SIZE(2)] = {0};
    SFIX_error(404, "Strategy not found", response);
    int response_len = strlen(response);
    write(fd[0], response, response_len);
    return;
  }
  char response[248];
  SFIX_acknowledge(response);
  int response_len = strlen(response);
  write(fd[0], response, response_len);
  /*#endregion*/
}
