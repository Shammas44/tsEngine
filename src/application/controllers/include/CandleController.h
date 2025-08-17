#ifndef CANDLE_CONTROLLER_H
#define CANDLE_CONTROLLER_H
#include <sfix/sfix.h>
#define MAX_ORDERS 10

void handle_candle(int fd[2], SFIX_KeyValue pairs[256]);

#endif
