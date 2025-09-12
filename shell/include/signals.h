#ifndef SIGNALS_H
#define SIGNALS_H

#include <sys/types.h>
#include "headers.h"

extern pid_t fg_pgid;

void setup_signal_handlers();
int ping_command(int argc, char* argv[]);
void check_and_handle_eof();

#endif
