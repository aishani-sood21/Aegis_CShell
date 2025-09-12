#include "ShellE.h"
#include "jobs.h"
#include "signals.h"

// Main function to execute commands with redirection and pipes
char** extract_first_cmd_group(char **args, int *new_argc) {
    int i = 0;
    *new_argc = 0;
    
    // Count args until we hit ; & or &&
    while (args[i] != NULL) {
        if (strcmp(args[i], ";") == 0 || 
            strcmp(args[i], "&") == 0 || 
            strcmp(args[i], "&&") == 0) {
            break;
        }
        (*new_argc)++;
        i++;
    }
    
    // If no operators found, return original args
    if (args[i] == NULL) {
        return args;
    }
    
    // Create new array with just first group
    char **first_group = malloc((*new_argc + 1) * sizeof(char*));
    for (int j = 0; j < *new_argc; j++) {
        first_group[j] = args[j];
    }
    first_group[*new_argc] = NULL;
    
    return first_group;
}

// Function to execute a single command with redirections

int execute_single_command(char **args) {
    if (args[0] == NULL) return 0;

    // === Built-ins ===
    if (strcmp(args[0], "exit") == 0) {
        printf("Goodbye!\n");
        exit(0);
    } else if (strcmp(args[0], "hop") == 0) {
        int argc = 0;
        while (args[argc] != NULL) argc++;
        hopComm(argc, args);
        return 0;
    } else if (strcmp(args[0], "reveal") == 0) {
        int argc = 0;
        while (args[argc] != NULL) argc++;
        reveal_command(argc, args);
        return 0;
    } else if (strcmp(args[0], "activities") == 0) {
        activites_command();
        return 0;
    } else if (strcmp(args[0], "ping") == 0) {
        int argc = 0;
        while (args[argc] != NULL) argc++;
        ping_command(argc, args);
        return 0;
    } else if (strcmp(args[0], "log") == 0) {
        int argc = 0;
        while (args[argc] != NULL) argc++;
        myhistory(argc-1, &args[1]);
        return 0;


    } else if (strcmp(args[0], "cd") == 0) {
        if (args[1] != NULL) {
            if (chdir(args[1]) != 0) {
                perror("cd");
                return 1;
            }
        } else {
            chdir(getenv("HOME"));
        }
        return 0;
    }

    // === External command ===
    redirection_t redir = {0};
    int argc = 0;
    while (args[argc] != NULL) argc++;
    parse_redirections(args, &argc, &redir);

    // Check if background (&)
    int bg = 0;
    if (argc > 0 && strcmp(args[argc - 1], "&") == 0) {
        args[argc - 1] = NULL;
        bg = 1;
        argc--;
    }
    int saved_stdin = dup(STDIN_FILENO);
    int saved_stdout = dup(STDOUT_FILENO);


   pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        dup2(saved_stdin, STDIN_FILENO);
        dup2(saved_stdout, STDOUT_FILENO);
        close(saved_stdin);
        close(saved_stdout);
        return 1;
    }

    if (pid == 0) {
        // --- CHILD process ---

         
        // Put child in its own process group
        setpgid(0, 0);

        // Restore default signals in child
        signal(SIGINT, SIG_DFL);
        signal(SIGTSTP, SIG_DFL);

        if (redir.input_file) {
            int fd_in = open(redir.input_file, O_RDONLY);
            dup2(fd_in, STDIN_FILENO);
            close(fd_in);
        }
        



    // Handle output redirection (>) or (>>)
        if (redir.output_file) {
            int open_flags = O_WRONLY | O_CREAT;
            if (redir.append_mode) {
                open_flags |= O_APPEND;
            } else {
                open_flags |= O_TRUNC;
            }

            int fd_out = open(redir.output_file, open_flags, 0644);
            if (fd_out == -1) {
                perror("open output file");
                exit(1);
            }
    
            dup2(fd_out, STDOUT_FILENO);
            close(fd_out);
        }

        if (!bg) {
            // Give terminal control to child (foreground only)
            tcsetpgrp(STDIN_FILENO, getpid());
        }

        // Execute command
        if (execvp(args[0], args) == -1) {
            fprintf(stderr, "%s: Command not found!\n", args[0]);
            exit(127); // 127 = command not found
        }
    } 
    else {
        // --- PARENT process ---
        setpgid(pid, pid);   // Set child’s process group
        if (!bg) {
            // Foreground execution
            fg_pgid = pid;

            // Ignore only TTIN/TOU so tcsetpgrp doesn’t stop us
            signal(SIGTTOU, SIG_IGN);
            signal(SIGTTIN, SIG_IGN);

            // Pass terminal control to child
            tcsetpgrp(STDIN_FILENO, pid);

            // Add job entry
            jobs[job_count].pid = pid;
            jobs[job_count].job_num = job_count + 1;
            snprintf(jobs[job_count].command,
                     sizeof(jobs[job_count].command), "%s", args[0]);
            jobs[job_count].state = RUNNING;
            job_count++;

            // Wait until job finishes or stops (Ctrl-Z)
            int status;
            waitpid(pid, &status, WUNTRACED);
            // RESTORE ORIGINAL stdin/stdout
           
            if (WIFEXITED(status) || WIFSIGNALED(status)) {
                // Remove finished job
                for (int i = 0; i < job_count; i++) {
                    if (jobs[i].pid == pid) {
                        for (int j = i; j < job_count - 1; j++) {
                            jobs[j] = jobs[j + 1];
                        }
                        job_count--;
                        break;
                    }
                }
            } else if (WIFSTOPPED(status)) {
                // Mark as stopped
                for (int i = 0; i < job_count; i++) {
                    if (jobs[i].pid == pid) {
                        jobs[i].state = STOPPED;
                        printf("\n[%d] Stopped\t%s\n",
                               jobs[i].job_num, jobs[i].command);
                        fflush(stdout);
                        break;
                    }
                }
            }

            // Restore terminal control to shell
            tcsetpgrp(STDIN_FILENO, getpgrp());
            signal(SIGTTOU, SIG_DFL);
            signal(SIGTTIN, SIG_DFL);
            fg_pgid = -1;

            // RESTORE ORIGINAL stdin/stdout
            dup2(saved_stdin, STDIN_FILENO);
            dup2(saved_stdout, STDOUT_FILENO);
            close(saved_stdin);
            close(saved_stdout);


            // If execvp failed
            if (WIFEXITED(status) && WEXITSTATUS(status) == 127) {
                return 127;
            }

            return WEXITSTATUS(status);
        } 
        else {
            // Background execution
            jobs[job_count].pid = pid;
            jobs[job_count].job_num = job_count + 1;
            snprintf(jobs[job_count].command,
                     sizeof(jobs[job_count].command), "%s", args[0]);
            jobs[job_count].state = RUNNING;
            job_count++;

            printf("[%d] %d\n", jobs[job_count - 1].job_num, pid);
            fflush(stdout);
        }
    }

    return 0;
}


int execute_command_with_pipes_and_redirection(char **args) {
    if (args[0] == NULL) {
        return 0; // Empty command
    }
    
    // // Extract only the first command group (ignore everything after ; & &&)
    // int first_group_argc;
    // char **first_group = extract_first_cmd_group(args, &first_group_argc);
    
    int result;
    
    // Check if there are pipes in the first group
    if (count_pipes(args) > 0) {
        result = execute_piped_commands(args);
    } else {
        result = execute_single_command(args);
    }
    
    // // Free allocated memory if we created a new array
    // if (first_group != args) {
    //     free(first_group);
    // }
    
    return result;
}


// Enhanced sequential command execution with && support
int execute_sequential_commands(char **args) {
    int i = 0, start = 0, last_status = 0;
    int should_continue = 1; // For && logic

    while (args[i] != NULL && should_continue) {
        // Find the next operator
        if (strcmp(args[i], ";") == 0 || strcmp(args[i], "&&") == 0) {
            char *operator = strdup(args[i]); // Save operator type
            args[i] = NULL;  // Terminate current command
            
            // Check if current command group has background (&) at the end
            int cmd_argc = 0;
            while (args[start + cmd_argc] != NULL) cmd_argc++;
            
            int is_background = 0;
            if (cmd_argc > 0 && strcmp(args[start + cmd_argc - 1], "&") == 0) {
                args[start + cmd_argc - 1] = NULL; // Remove "&"
                is_background = 1;
            }
            
            // Execute the command group
            // if (is_background) {
            //     execute_bg_jobs(&args[start]);
            //     last_status = 0; // Background jobs don't affect && logic
            // } else {
            //     last_status = execute_command_with_pipes_and_redirection(&args[start]);
            // }

            last_status = execute_command_with_pipes_and_redirection(&args[start]);
            
            // Handle && logic
            if (strcmp(operator, "&&") == 0 && last_status != 0) {
                should_continue = 0; // Stop execution on failure
            }
            
            free(operator);
            start = i + 1;
        }
        i++;
    }

    // Handle last group (if any and should continue)
    if (args[start] != NULL && should_continue) {
        int cmd_argc = 0;
        while (args[start + cmd_argc] != NULL) cmd_argc++;

        int is_background = 0;
        if (cmd_argc > 0 && strcmp(args[start + cmd_argc - 1], "&") == 0) {
            args[start + cmd_argc - 1] = NULL;
            is_background = 1;
        }

        if (is_background) {
            execute_bg_jobs(&args[start]);
        } else {
            last_status = execute_command_with_pipes_and_redirection(&args[start]);
        }
    }

    return last_status;
}
