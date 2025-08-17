#ifndef ORDER_CONTROLLER_H
#define ORDER_CONTROLLER_H
#include <sfix/sfix.h>

void handle_order(int fd[2], SFIX_KeyValue pairs[256]);

#endif
