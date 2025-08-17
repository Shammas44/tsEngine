#ifndef RESET_CONTROLLER_H
#define RESET_CONTROLLER_H
#include <sfix/sfix.h>

void handle_reset(int fd[2], SFIX_KeyValue pairs[256]);

#endif
