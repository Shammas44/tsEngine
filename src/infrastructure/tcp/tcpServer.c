#include "tcpServer.h"
#include "Controllers.h"
#include "Metadata.h"
#include "OrderManager.h"
#include "RiskManager.h"
#include "StrategyManager.h"
#include "wsServer.h"
#include <logger/logger.h>
#include <memd/memd.h>
#include <netinet/in.h>
#include <sfix/sfix.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <strat/strat.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int PORT;
int server_fd = -1;
int client_fd = -1;
StrategyManager *strategy;
RiskManager *risk;
STRAT_Metadata *metadata;
OrderManager *order;

static void __handle_unknown(int fd[2], SFIX_KeyValue pairs[256]) {
  /*#region*/
  (void)pairs;
  char response[SFIX_MSG_SIZE(2)] = {0};
  SFIX_error(400, "Bad request", response);
  int response_len = strlen(response);
  write(fd[0], response, response_len);
  return;
  /*#endregion*/
}

static void __send_to_monitoring(char *sfixMsg) {
  /*#region*/
  char jsonMsg[2000] = {0};
  SFIX_toJson(sfixMsg, true, jsonMsg, sizeof(jsonMsg));
  broadcast_message(jsonMsg);
  /*#endregion*/
}

static void __init() {
  /*#region*/
  STRAT_State state = {
      .symbol = "BTC",
      .strategy = "lastkiss",
      .spread = 1,
      .capital = 1000,
      .broker_commision_dpm = 1,
  };
  metadata = metadata_constructor(state);
  strategy = strategyManager_constructor(metadata);
  risk = riskManager_constructor(metadata);
  order = orderManager_constructor(metadata);
  strategy->set_strategy(strategy, "lastkiss");
  /*#endregion*/
}
static void __cleanup() {
  /*#region*/
  // TODO cleanup stuff
  if (client_fd != -1) {
    close(client_fd);
  }
  if (server_fd != -1) {
    close(server_fd);
  }
  /*#endregion*/
}

static void __segfault_handler(int signum, siginfo_t *info, void *context) {
  /*#region*/
  (void)(signum);
  (void)(info);
  (void)(context);
  char msg[64] = {};
  sprintf(msg, "Caught Sefgault. Cleaning up...");
  LOG_ERROR(msg);
  __cleanup();
  exit(0);
  /*#endregion*/
}

static void __handle_sigint(int sig) {
  /*#region*/
  char msg[64] = {};
  sprintf(msg, "Caught signal %d. Cleaning up...", sig);
  LOG_INFO(msg);
  __cleanup();
  exit(0);
  /*#endregion*/
}

static void __setup_sigsegv_handler() {
  /*#region*/
  struct sigaction sa;
  sa.sa_flags = SA_SIGINFO;
  sa.sa_sigaction = __segfault_handler;
  sigemptyset(&sa.sa_mask);
  sigaction(SIGSEGV, &sa, NULL);
  /*#endregion*/
}

void tcp_server_start(int port) {
  /*#region*/
  PORT = port;
  __init();
  struct sockaddr_in server_addr, client_addr;
  socklen_t client_addr_len = sizeof(client_addr);
  // Register normal exit cleanup
  atexit(__cleanup);
  // Register SIGINT (Ctrl+C) handler
  signal(SIGINT, __handle_sigint);
  // handle SIGTERM
  signal(SIGTERM, __handle_sigint);
  // Register SIGSEGV handler
  __setup_sigsegv_handler();
  // Create socket
  if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
    perror("socket error");
    exit(EXIT_FAILURE);
  }

  // Bind socket to address
  memset(&server_addr, 0, sizeof(server_addr));
  server_addr.sin_family = AF_INET;
  server_addr.sin_addr.s_addr = INADDR_ANY;
  server_addr.sin_port = htons(PORT);

  int opt = 1;

  // Enable SO_REUSEADDR to allow binding to the same port after a crash or
  // restart, even if the socket is still in TIME_WAIT state.
  if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) ==
      -1) {
    perror("setsockopt SO_REUSEADDR failed");
    close(server_fd);
    exit(EXIT_FAILURE);
  }

  // Enable SO_REUSEPORT to allow multiple sockets (in the same process or
  // across processes) to bind to the same port. Useful for graceful restarts or
  // multi-threaded servers.
  if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt)) ==
      -1) {
    perror("setsockopt SO_REUSEPORT failed");
    close(server_fd);
    exit(EXIT_FAILURE);
  }

  // Set SO_LINGER with l_onoff = 1 and l_linger = 0 to force the socket to
  // close immediately on close(), without entering the TIME_WAIT state. NOTE:
  // Use with caution — this discards unsent data and can cause connection
  // resets.
  struct linger sl = {.l_onoff = 1, .l_linger = 0};

  if (setsockopt(server_fd, SOL_SOCKET, SO_LINGER, &sl, sizeof(sl)) == -1) {
    perror("setsockopt SO_LINGER failed");
    close(server_fd);
    exit(EXIT_FAILURE);
  }

  // Bind the socket to the specified address and port.
  // If this fails, the port may still be in use or the address is invalid.
  if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) ==
      -1) {
    perror("bind failed");
    close(server_fd);
    exit(EXIT_FAILURE);
  }

  // Listen for connections
  if (listen(server_fd, 5) == -1) {
    perror("listen error");
    close(server_fd);
    exit(EXIT_FAILURE);
  }

  char msg[100] = {0};
  snprintf(msg, 100, "Server ready, waiting for connections on port %d...",
           PORT);
  LOG_INFO(msg);

  while (1) {
    // Accept a connection
    if ((client_fd = accept(server_fd, (struct sockaddr *)&client_addr,
                            &client_addr_len)) == -1) {
      perror("accept error");
      close(server_fd);
      exit(EXIT_FAILURE);
    }

    // Communicate with the client
    char buffer[2024];
    int fd[2] = {client_fd, server_fd};
    while (1) {
      memset(buffer, 0, sizeof(buffer));
      int bytes_read = read(client_fd, buffer, sizeof(buffer) - 1);
      if (bytes_read <= 0) {
        close(client_fd);
        break;
      }

      SFIX_KeyValue out[256] = {0};
      SFIX_parse(buffer, out);
      char type = out[35].value[0];

      __send_to_monitoring(buffer);

      switch ((int)type) {
      case (int)'C':
        handle_candle(fd, out);
        break;
      case (int)'O':
        handle_order(fd, out);
        break;
      case (int)'R':
        handle_reset(fd, out);
        break;
      case (int)'E':
        handle_exit(fd, out);
        break;
      case (int)'S':
        handle_state(fd, out);
        break;
      case (int)'T':
        handle_change_strategy(fd, out);
        break;
      default:
        __handle_unknown(fd, out);
      }
    }
  }
  /*#endregion*/
}
