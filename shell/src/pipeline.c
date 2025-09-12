#include "ShellE.h"


// counts the number of pipes in the command

int count_pipes(char **args){
    int count=0;
    for(int i=0;args[i]!=NULL;i++){
        if(strcmp(args[i], "|")==0){
            count++;
        }
    }
    return count;
}


// splits the args into separate commands based on pipes
void split_by_pipes(char **args, char ***commands, int num_commands){
    int cmd_index=0;
    int arg_index=0;

    // Allocate memory for each command
    for(int i=0;i<num_commands;i++) {
        commands[i] = malloc(100 * sizeof(char*)); // Assuming max 100 args per command
    }

    for(int i=0;args[i]!=NULL;i++){
        if(strcmp(args[i], "|")==0){
            commands[cmd_index][arg_index]=NULL;
            cmd_index++;
            arg_index=0;
        }else{
            commands[cmd_index][arg_index]=args[i];
            arg_index++;
        }
    }
    commands[cmd_index][arg_index]=NULL;
}




int execute_piped_commands(char **args) {
    int num_pipes = count_pipes(args);
    int num_commands = num_pipes + 1;
    
    // Split commands by pipes
    char ***commands = malloc(num_commands * sizeof(char**));
    split_by_pipes(args, commands, num_commands);
    
    // Create pipes
    int pipes[num_pipes][2];
    for (int i = 0; i < num_pipes; i++) {
        if (pipe(pipes[i]) == -1) {
            perror("pipe");
            return -1;
        }
    }
    
    pid_t pids[num_commands];
    
    // Fork and execute each command
    for (int i = 0; i < num_commands; i++) {
        // Parse redirections for each command
        redirection_t redir;
        int argc = 0;
        while (commands[i][argc] != NULL) argc++;
        parse_redirections(commands[i], &argc, &redir);
        
        pids[i] = fork();
        
        if (pids[i] == 0) {
            // Child process
            
            // Setup input redirection or pipe input
            if (i == 0) {
                // First command - only input redirection
                if (redir.input_file) {
                    int input_fd = open(redir.input_file, O_RDONLY);
                    if (input_fd == -1) {
                        printf("No such file or directory\n");
                        exit(1);
                    }
                    dup2(input_fd, STDIN_FILENO);
                    close(input_fd);
                }
            } else {
                // Not first command - read from previous pipe
                dup2(pipes[i-1][0], STDIN_FILENO);
            }
            
            // Setup output redirection or pipe output
            if (i == num_commands - 1) {
                // Last command - only output redirection
                if (redir.output_file) {
                    int output_fd;
                    if (redir.append_mode) {
                        output_fd = open(redir.output_file, O_WRONLY | O_CREAT | O_APPEND, 0644);
                    } else {
                        output_fd = open(redir.output_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
                    }
                    
                    if (output_fd == -1) {
                        perror("open");
                        exit(1);
                    }
                    
                    dup2(output_fd, STDOUT_FILENO);
                    close(output_fd);
                }
            } else {
                // Not last command - write to next pipe
                dup2(pipes[i][1], STDOUT_FILENO);
            }
            
            // Close all pipe file descriptors
            for (int j = 0; j < num_pipes; j++) {
                close(pipes[j][0]);
                close(pipes[j][1]);
            }
            
            // Execute the command
            execvp(commands[i][0], commands[i]);
            perror("execvp");
            exit(1);
        } else if (pids[i] == -1) {
            perror("fork");
            return -1;
        }
    }
    
    // Parent process: close all pipe file descriptors
    for (int i = 0; i < num_pipes; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
    
    // Wait for all child processes
    int overall_status = 0;
    for (int i = 0; i < num_commands; i++) {
        int status;
        waitpid(pids[i], &status, 0);
        if (WEXITSTATUS(status) != 0) {
            overall_status = WEXITSTATUS(status);
        }
    }
    
    // Free allocated memory
    for (int i = 0; i < num_commands; i++) {
        free(commands[i]);
    }
    free(commands);
    
    return overall_status;
}
