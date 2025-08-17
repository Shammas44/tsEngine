#include "ExitController.h"
#include "StrategyManager.h"
#include <logger/logger.h>
#include <sfix/sfix.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern StrategyManager *strategy;
extern STRAT_Metadata *metadata;
void handle_exit(int fd[2], SFIX_KeyValue pairs[256]) {
  /*#region*/
  (void)pairs;
  char response[83];
  SFIX_acknowledge(response);
  int response_len = strlen(response);
  write(fd[0], response, response_len);
  LOG_INFO("server has been terminated by the user");
  // Raise signal to trigger unified shutdown logic
  raise(SIGINT);
  /*#endregion*/
}
