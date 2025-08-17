#include "tcpServer.h"
#include "wsServer.h"
#include <sfix/sfix.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h> // for sleep()

#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

int WS_SERVER_PORT = 8081;
int TCP_SERVER_PORT = 8080;
SFIX_OrderFactory factory;

void *timestamp_broadcaster(void *arg) {
  (void)(arg);
  while (1) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    char timestamp[64];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);

    char sfixMsg[904] = {0};
    SFIX_Order order;
    factory.init(&factory, &order)
        ->generateId(&factory)
        ->setType(&factory, SFIX_ORDER_TYPE_LIMIT)
        ->setStatus(&factory, SFIX_ORDER_STATUS_PENDING)
        ->setSide(&factory, SFIX_ORDER_SIDE_BUY)
        ->setSize(&factory, 100.5)
        ->setPrice(&factory, 1500.75)
        ->build(&factory);
    order.toSfix(&order, sfixMsg);
    char jsonMsg[904] = {0};
    SFIX_toJson(sfixMsg, true,jsonMsg, sizeof(sfixMsg));
    broadcast_message(jsonMsg); // your function
    sleep(10);
  }
  return NULL;
}


void *tcp_broadcaster(void *arg) {
  (void)(arg);
  tcp_server_start(TCP_SERVER_PORT);
  return NULL;
}

int main() {
  factory = SFIX_orderFactory_constructor("BTCUSD");
  pthread_t thread_id;
  pthread_create(&thread_id, NULL, tcp_broadcaster, NULL);

  // Now start your WebSocket server (which blocks the main thread)
  ws_server_start(WS_SERVER_PORT);

  // Optionally join the thread (not strictly necessary if server blocks
  // forever)
  pthread_join(thread_id, NULL);

  return 0;
}
