#ifndef HEADERS_H
#define HEADERS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pwd.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include "hop.h"
#include "reveal.h"
#include "parse.h"
#include "log.h"
#include <fcntl.h>
#include <sys/wait.h>


// constants
#define SHELL_MAX_INPUT 1024
#define MAX_ARGS 64

// global variables (if needed)
extern char longcommand[SHELL_MAX_INPUT];
extern int total;

// setup
void setup();

void setup_prompt_home();

// prompt.c
void prompt();

// input.c
int takeinput(char *input);

// process.c
//void handleProcess(int sig);

// command.c
//int is_valid_command(const char *input);
void execute_command(char* input, int bg);

#endif
