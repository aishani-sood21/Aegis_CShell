#ifndef SHELL_EXECUTOR_H
#define SHELL_EXECUTOR_H

#include "headers.h"


// Structure to hold redirection information
typedef struct {
    char *input_file;
    char *output_file;
    int append_mode; // 0 for >, 1 for >>
} redirection_t;

// Function declarations for shell_redirection.c
void parse_redirections(char **args, int *argc, redirection_t *redir);
int setup_redirections(redirection_t *redir);

// Function declarations for shell_pipeline.c
int count_pipes(char **args);
void split_by_pipes(char **args, char ***commands, int num_commands);
int execute_piped_commands(char **args);

// Function declarations for shell_executor.c
char** extract_first_cmd_group(char **args, int *new_argc);
int execute_single_command(char **args);
int execute_command_with_pipes_and_redirection(char **args);
int execute_sequential_commands(char **args);

#endif // SHELL_EXECUTOR_H